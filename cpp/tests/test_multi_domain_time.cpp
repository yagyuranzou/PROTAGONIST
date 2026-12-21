#include "protagonist/multi_domain_time.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace protagonist::time;

template<class F> bool throws(F&& f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    const Rational normalized(6, -8);
    assert(normalized == Rational(-3, 4));
    assert(Rational(1, 3) + Rational(1, 6) == Rational(1, 2));
    assert(Rational(-5, 4) - Rational(1, 4) == Rational(-3, 2));
    assert(Rational(3, 7) * Rational(14, 9) == Rational(2, 3));
    assert(Rational(3, 7) / Rational(9, 14) == Rational(2, 3));
    assert(throws([] { (void)Rational(1, 0); }));
    assert(throws([] { (void)(Rational(std::numeric_limits<std::int64_t>::max()) + Rational(1)); }));

    assert(audio_frame_to_seconds(48000, 48000) == Rational(1));
    assert(native_units_to_seconds(960, 0, Rational(1, 960)) == Rational(1));
    assert(throws([] { (void)native_units_to_seconds(1, 0, Rational(0)); }));
    assert(throws([] { (void)native_units_to_seconds(1, 0, Rational(-1, 10)); }));
    assert(audio_frame_to_seconds(96000, 48000, 48000, Rational(3, 2)) == Rational(5, 2));
    assert(throws([] { (void)audio_frame_to_seconds(1, 0); }));

    TempoMap tempo(480, {
        {0, 500000, 0},
        {480, 1000000, 1}
    });
    assert(tempo.tick_to_seconds(0) == Rational(0));
    assert(tempo.tick_to_seconds(480) == Rational(1, 2));
    assert(tempo.tick_to_seconds(960) == Rational(3, 2));

    TempoMap same_tick(480, {
        {0, 500000, 0},
        {0, 400000, 1}
    });
    assert(same_tick.tick_to_seconds(480) == Rational(2, 5));
    assert(throws([] { (void)TempoMap(0, {}); }));
    assert(throws([] { (void)TempoMap(480, {{480, 0, 0}}); }));
    assert(throws([] { (void)TempoMap(480, {{10, 500000, 1}, {10, 400000, 0}}); }));

    const auto exact = to_timeline_ticks(Rational(1, 2), 1000,
        RoundingMode::NearestTiesAway, true, "audio-A");
    assert(exact.quality == MappingQuality::Exact);
    assert(exact.quantized_tick == 500);
    assert(exact.quantization_error == Rational(0));

    const auto quantized = to_timeline_ticks(Rational(1, 3), 1000,
        RoundingMode::NearestTiesAway, false, "midi-A");
    assert(quantized.quality == MappingQuality::Quantized);
    assert(quantized.quantized_tick == 333);
    assert(quantized.quantization_error == Rational(-1, 3000));
    assert(throws([] {
        (void)to_timeline_ticks(Rational(1, 3), 1000,
            RoundingMode::TowardZero, true);
    }));
    assert(round_rational(Rational(-5, 2), RoundingMode::Floor) == -3);
    assert(round_rational(Rational(-5, 2), RoundingMode::Ceil) == -2);
    assert(round_rational(Rational(5, 2), RoundingMode::NearestTiesAway) == 3);

    TemporalStateDescriptor state;
    state.state_id = "state-1";
    state.document_id = "doc-1";
    state.time_origin_id = "origin-1";
    state.document_time = Rational(3, 2);
    state.branch_id = "branch-1";
    state.module_id = "RCS-02";
    state.module_version = "1";
    state.parameter_snapshot_id = "params-1";
    state.native_positions.push_back({Domain::AudioFrame, "audio-A", 72000, 48000});
    state.native_positions.push_back({Domain::MidiTick, "midi-A", 960, 480});
    validate_temporal_state(state);
    validate_synchronization_anchors({
        {"audio-A", {Domain::AudioFrame, "audio-A", 48000, 48000}, Rational(1), MappingQuality::Exact},
        {"midi-A", {Domain::MidiTick, "midi-A", 960, 480}, Rational(1), MappingQuality::Exact}
    });
    assert(throws([] {
        validate_synchronization_anchors({
            {"audio-A", {Domain::AudioFrame, "audio-A", 48000, 48000}, Rational(1), MappingQuality::Quantized}
        }, true);
    }));
    assert(throws([] {
        validate_synchronization_anchors({
            {"audio-A", {Domain::AudioFrame, "other-source", 48000, 48000}, Rational(1), MappingQuality::Exact}
        });
    }));
    assert(throws([] {
        validate_synchronization_anchors({
            {"audio-A", {Domain::AudioFrame, "audio-A", -1, 48000}, Rational(1), MappingQuality::Exact}
        });
    }));
    assert(throws([] {
        validate_synchronization_anchors({
            {"midi-A", {Domain::MidiTick, "midi-A", -1, 480}, Rational(1), MappingQuality::Exact}
        });
    }));
    assert(throws([] {
        validate_synchronization_anchors({
            {"audio-A", {Domain::AudioFrame, "audio-A", 1, 0}, Rational(1), MappingQuality::Exact}
        });
    }));

    auto invalid = state;
    invalid.parameter_snapshot_id.clear();
    assert(throws([&] { validate_temporal_state(invalid); }));
    auto negative_frame = state;
    negative_frame.native_positions[0].position = -1;
    assert(throws([&] { validate_temporal_state(negative_frame); }));
    auto negative_tick = state;
    negative_tick.native_positions[1].position = -1;
    assert(throws([&] { validate_temporal_state(negative_tick); }));

    std::cout << "Phase 07 multi-domain time tests passed\n";
    return 0;
}
