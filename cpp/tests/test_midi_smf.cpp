#include "protagonist/midi_smf.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace protagonist::midi;

template<class F> bool throws(F&& f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    // Format 0, PPQ=480; note-on followed by a running-status note-off-like
    // channel event, then End-of-Track. The parser expands running status.
    const std::vector<Byte> fixture = {
        'M','T','h','d', 0,0,0,6, 0,0, 0,1, 1,0xe0,
        'M','T','r','k', 0,0,0,11,
        0,0x90,0x3c,0x64, 0x60,0x3c,0, 0,0xff,0x2f,0
    };
    const auto parsed = parse_smf(fixture);
    assert(parsed.format == 0 && parsed.ppq == 480 && parsed.tracks.size() == 1);
    assert(parsed.tracks[0].size() == 3);
    assert(parsed.tracks[0][0].tick == 0);
    assert(parsed.tracks[0][1].tick == 96);
    assert(parsed.tracks[0][1].bytes == std::vector<Byte>({0x90,0x3c,0}));
    assert(parsed.tracks[0][2].bytes == std::vector<Byte>({0xff,0x2f,0}));

    const auto encoded = serialize_smf(parsed);
    const auto roundtrip = parse_smf(encoded);
    assert(roundtrip.format == parsed.format && roundtrip.ppq == parsed.ppq);
    assert(roundtrip.tracks.size() == parsed.tracks.size());
    assert(roundtrip.tracks[0].size() == parsed.tracks[0].size());
    for (std::size_t i = 0; i < parsed.tracks[0].size(); ++i) {
        assert(roundtrip.tracks[0][i].tick == parsed.tracks[0][i].tick);
        assert(roundtrip.tracks[0][i].bytes == parsed.tracks[0][i].bytes);
    }

    const std::vector<Event> tempo_track = {
        {0, 0, {0xff,0x51,0x03,0x07,0xa1,0x20}},
        {480, 1, {0xff,0x51,0x03,0x0f,0x42,0x40}}
    };
    const auto tempos = extract_tempo_events(tempo_track);
    assert(tempos.size() == 2);
    assert(tempos[0].tick == 0 && tempos[0].microseconds_per_quarter == 500000);
    assert(tempos[1].tick == 480 && tempos[1].microseconds_per_quarter == 1000000);
    assert(throws([] {
        (void)extract_tempo_events(std::vector<Event>{{0,0,{0xff,0x51,0x02,0x01,0x02}}});
    }));
    assert(throws([] {
        (void)extract_tempo_events(std::vector<Event>{{0,0,{0xff,0x51,0x03,0x00,0x00,0x00}}});
    }));

    assert(throws([] { (void)parse_smf({}); }));
    auto smpte = fixture;
    smpte[12] = 0xe7; smpte[13] = 0x28;
    assert(throws([&] { (void)parse_smf(smpte); }));
    assert(throws([] { (void)serialize_smf(Sequence{0,0,{std::vector<Event>{}}}); }));

    std::cout << "MIDI SMF adapter tests passed\n";
    return 0;
}
