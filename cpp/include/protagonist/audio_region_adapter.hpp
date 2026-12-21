#pragma once

#include "protagonist/multi_domain_time.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace protagonist::time::adapters {

struct NativeAudioRegion {
    std::string source_id;
    std::int64_t start_frame{};
    std::int64_t length_frames{};
    std::uint32_t sample_rate{};
};

struct CanonicalAudioRegion {
    std::string source_id;
    std::int64_t source_start_frame{};
    std::int64_t source_length_frames{};
    std::int64_t source_origin_frame{};
    std::uint32_t sample_rate{};
    Rational document_start_seconds{};
    Rational document_end_seconds{};
    Rational document_placement{};
};

struct ExportedAudioRegion {
    std::string source_id;
    std::int64_t start_frame{};
    std::int64_t length_frames{};
    MappingQuality start_quality{MappingQuality::Unsupported};
    MappingQuality end_quality{MappingQuality::Unsupported};
    Rational exact_start_frame{};
    Rational exact_end_frame{};
    Rational start_quantization_error{};
    Rational end_quantization_error{};
    RoundingMode rounding{RoundingMode::TowardZero};
};

inline CanonicalAudioRegion import_audio_region(
    const NativeAudioRegion& source,
    std::int64_t source_origin_frame = 0,
    Rational document_placement = Rational{}) {
    if (source.source_id.empty())
        throw std::invalid_argument("audio region source identity is required");
    if (source.sample_rate == 0)
        throw std::invalid_argument("audio region sample rate must be positive");
    if (source.start_frame < 0 || source.length_frames <= 0)
        throw std::invalid_argument("audio region start must be nonnegative and length positive");
    const auto end_frame = Rational::checked_add(source.start_frame, source.length_frames);
    const auto start = audio_frame_to_seconds(source.start_frame, source.sample_rate,
                                             source_origin_frame, document_placement);
    const auto end = audio_frame_to_seconds(end_frame, source.sample_rate,
                                            source_origin_frame, document_placement);
    if (end <= start)
        throw std::invalid_argument("audio region canonical end must follow start");
    return {source.source_id, source.start_frame, source.length_frames, source_origin_frame,
            source.sample_rate, start, end, document_placement};
}

inline ExportedAudioRegion export_audio_region(
    const CanonicalAudioRegion& source,
    bool require_exact = true,
    RoundingMode rounding = RoundingMode::TowardZero) {
    if (source.source_id.empty())
        throw std::invalid_argument("audio region source identity is required");
    if (source.sample_rate == 0)
        throw std::invalid_argument("audio region sample rate must be positive");
    if (source.document_end_seconds <= source.document_start_seconds)
        throw std::invalid_argument("audio region canonical end must follow start");

    const Rational rate(static_cast<std::int64_t>(source.sample_rate), 1);
    const auto exact_start = Rational(source.source_origin_frame, 1) +
        (source.document_start_seconds - source.document_placement) * rate;
    const auto exact_end = Rational(source.source_origin_frame, 1) +
        (source.document_end_seconds - source.document_placement) * rate;
    const bool start_exact = exact_start.denominator() == 1;
    const bool end_exact = exact_end.denominator() == 1;
    if (require_exact && (!start_exact || !end_exact))
        throw std::invalid_argument("audio region boundaries are not exactly representable in source frames");

    const auto start = start_exact ? exact_start.numerator() : round_rational(exact_start, rounding);
    const auto end = end_exact ? exact_end.numerator() : round_rational(exact_end, rounding);
    if (start < 0 || end <= start)
        throw std::invalid_argument("audio region export has invalid or collapsed frame bounds");
    const auto length = Rational::checked_sub(end, start);
    if (length <= 0)
        throw std::invalid_argument("audio region export length must be positive");

    return {source.source_id, start, length,
            start_exact ? MappingQuality::Exact : MappingQuality::Quantized,
            end_exact ? MappingQuality::Exact : MappingQuality::Quantized,
            exact_start, exact_end, Rational(start, 1) - exact_start,
            Rational(end, 1) - exact_end, rounding};
}

} // namespace protagonist::time::adapters
