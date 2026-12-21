#include "protagonist/audio_region_adapter.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace protagonist::time;
using namespace protagonist::time::adapters;

template<class F> bool throws(F&& f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    const NativeAudioRegion native{"audio-A", 48000, 96000, 48000};
    const auto imported = import_audio_region(native, 48000, Rational(3));
    assert(imported.document_start_seconds == Rational(3));
    assert(imported.document_end_seconds == Rational(5));
    assert(imported.source_origin_frame == 48000);

    const auto exported = export_audio_region(imported, true);
    assert(exported.start_frame == 48000);
    assert(exported.length_frames == 96000);
    assert(exported.start_quality == MappingQuality::Exact);
    assert(exported.end_quality == MappingQuality::Exact);
    assert(exported.start_quantization_error == Rational(0));

    auto fractional = imported;
    fractional.document_start_seconds = Rational(3001,1000);
    assert(throws([&] { (void)export_audio_region(fractional, true); }));
    const auto quantized = export_audio_region(fractional, false, RoundingMode::NearestTiesAway);
    assert(quantized.start_quality == MappingQuality::Quantized);

    assert(throws([] { (void)import_audio_region(NativeAudioRegion{"",0,1,48000}); }));
    assert(throws([] { (void)import_audio_region(NativeAudioRegion{"a",0,0,48000}); }));
    assert(throws([] { (void)import_audio_region(NativeAudioRegion{"a",0,1,0}); }));
    auto collapsed = imported;
    collapsed.document_end_seconds = collapsed.document_start_seconds;
    assert(throws([&] { (void)export_audio_region(collapsed); }));

    std::cout << "Phase 07 audio region adapter tests passed\n";
    return 0;
}
