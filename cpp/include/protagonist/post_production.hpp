#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace protagonist::post {

enum class Interpolation : std::uint8_t { Step=0, Linear=1 };
enum class MidiKind : std::uint8_t { NoteOn=0, NoteOff=1, ControlChange=2, PitchBend=3 };

// One document-wide integer clock. Audio sample positions are exact in this clock
// only when ticks_per_second is divisible by the asset sample rate. Converters
// must otherwise apply and record an explicit rounding policy.
struct TimelineClock {
    std::uint32_t ticks_per_second{};
    void validate() const {
        if(ticks_per_second==0) throw std::invalid_argument("timeline clock rate must be positive");
    }
};
struct Asset {
    std::string id;
    std::string source_uri;
    std::uint32_t sample_rate{};
    std::uint16_t channels{};
    std::uint64_t frame_count{};
};
struct AudioRegion {
    std::string id;
    std::string asset_id;
    std::int64_t timeline_start_tick{};
    std::uint64_t source_start_frame{};
    std::uint64_t frame_count{};
};
struct AutomationPoint {
    std::int64_t tick{};
    double value{};
};
struct AutomationLane {
    std::string id;
    std::string target;
    Interpolation interpolation{Interpolation::Linear};
    std::vector<AutomationPoint> points;
};
struct MidiEvent {
    std::int64_t tick{};
    std::uint64_t sequence{};
    MidiKind kind{MidiKind::NoteOn};
    std::uint8_t channel{1}; // MIDI channels are represented as 1..16.
    std::uint8_t data1{};
    std::uint16_t data2{}; // Allows full-range pitch-bend representation.
};
struct SourceProvenance {
    std::string document_id;
    std::string source_asset_id;
    std::string source_digest; // Opaque caller-supplied digest; not verified here.
};
struct GeneratedAutomation {
    std::string id;
    std::string branch_id;
    std::string processor_id;
    std::string processor_version;
    std::string target;
    Interpolation interpolation{Interpolation::Linear};
    std::vector<AutomationPoint> points;
    SourceProvenance provenance;
};

struct Document {
    std::string id;
    TimelineClock clock;
    std::vector<Asset> assets;
    std::vector<AudioRegion> audio_regions;
    std::vector<AutomationLane> automation;
    std::vector<MidiEvent> midi;
    void validate() const {
        clock.validate();
        if(id.empty()) throw std::invalid_argument("document id is required");
        std::unordered_set<std::string> asset_ids, region_ids, lane_ids;
        for(const auto&a:assets){
            if(a.id.empty()||a.source_uri.empty()||a.sample_rate==0||a.channels==0||a.frame_count==0)
                throw std::invalid_argument("invalid source asset metadata");
            if(!asset_ids.insert(a.id).second) throw std::invalid_argument("duplicate asset id");
        }
        for(const auto&r:audio_regions){
            if(r.id.empty()||!region_ids.insert(r.id).second||asset_ids.count(r.asset_id)==0||r.frame_count==0)
                throw std::invalid_argument("invalid audio region or missing source asset");
            const auto it=std::find_if(assets.begin(),assets.end(),[&](const Asset&a){return a.id==r.asset_id;});
            if(r.source_start_frame>it->frame_count||r.frame_count>it->frame_count-r.source_start_frame)
                throw std::invalid_argument("audio region exceeds source asset bounds");
        }
        for(const auto&lane:automation){
            if(lane.id.empty()||lane.target.empty()||!lane_ids.insert(lane.id).second)
                throw std::invalid_argument("invalid or duplicate automation lane");
            if(lane.interpolation!=Interpolation::Step&&lane.interpolation!=Interpolation::Linear)
                throw std::invalid_argument("unknown automation interpolation");
            for(std::size_t i=0;i<lane.points.size();++i){
                if(!std::isfinite(lane.points[i].value)) throw std::invalid_argument("automation value must be finite");
                if(i&&lane.points[i].tick<=lane.points[i-1].tick)
                    throw std::invalid_argument("automation ticks must be strictly increasing");
            }
        }
        for(std::size_t i=0;i<midi.size();++i){
            const auto&e=midi[i];
            if(e.kind!=MidiKind::NoteOn&&e.kind!=MidiKind::NoteOff&&e.kind!=MidiKind::ControlChange&&e.kind!=MidiKind::PitchBend)
                throw std::invalid_argument("unknown MIDI event kind");
            if(e.channel<1||e.channel>16) throw std::invalid_argument("MIDI channel must be 1..16");
            if(e.kind==MidiKind::PitchBend){if(e.data2>16383)throw std::invalid_argument("pitch bend must be 14-bit");}
            else if(e.data1>127||e.data2>127) throw std::invalid_argument("MIDI data byte out of range");
            if(i&&(e.tick<midi[i-1].tick||(e.tick==midi[i-1].tick&&e.sequence<=midi[i-1].sequence)))
                throw std::invalid_argument("MIDI events must be ordered by tick and unique sequence at each tick");
        }
    }
};

// Generated data is a new artifact. The source Document is passed as const and
// never mutated by this layer. Audio rendering and DAW-specific serialization
// are deliberately outside this neutral timeline contract.
inline void validate_generated(const GeneratedAutomation& lane) {
    if(lane.id.empty()||lane.branch_id.empty()||lane.processor_id.empty()||
       lane.processor_version.empty()||lane.target.empty()||lane.provenance.document_id.empty())
        throw std::invalid_argument("generated automation requires identity and provenance");
    if(lane.interpolation!=Interpolation::Step&&lane.interpolation!=Interpolation::Linear)
        throw std::invalid_argument("unknown generated automation interpolation");
    for(std::size_t i=0;i<lane.points.size();++i){
        if(!std::isfinite(lane.points[i].value)) throw std::invalid_argument("generated automation must be finite");
        if(i&&lane.points[i].tick<=lane.points[i-1].tick)
            throw std::invalid_argument("generated automation ticks must be strictly increasing");
    }
}
} // namespace protagonist::post
