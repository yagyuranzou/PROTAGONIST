#pragma once

#include "protagonist/multi_domain_time.hpp"
#include "protagonist/post_production.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace protagonist::time::adapters {

struct NativeAutomationPoint {
    std::int64_t native_position{};
    std::uint64_t sequence{};
    double value{};
};

struct NativeAutomationLane {
    std::string source_id;
    std::string target;
    post::Interpolation interpolation{post::Interpolation::Linear};
    std::vector<NativeAutomationPoint> points;
};

struct CanonicalAutomationPoint {
    Rational document_seconds{};
    std::uint64_t sequence{};
    double value{};
};

struct CanonicalAutomationLane {
    std::string source_id;
    std::string target;
    post::Interpolation interpolation{post::Interpolation::Linear};
    std::int64_t source_origin{};
    Rational seconds_per_unit{1};
    Rational document_placement{};
    std::vector<CanonicalAutomationPoint> points;
};

struct ExportedAutomationPoint {
    std::int64_t native_position{};
    std::uint64_t sequence{};
    double value{};
    MappingQuality quality{MappingQuality::Unsupported};
    Rational exact_native_position{};
    Rational quantization_error{};
    RoundingMode rounding{RoundingMode::TowardZero};
};

struct ExportedAutomationLane {
    std::string source_id;
    std::string target;
    post::Interpolation interpolation{post::Interpolation::Linear};
    std::vector<ExportedAutomationPoint> points;
};

inline void validate_interpolation(post::Interpolation interpolation) {
    if (interpolation != post::Interpolation::Step &&
        interpolation != post::Interpolation::Linear)
        throw std::invalid_argument("unsupported automation interpolation");
}

inline CanonicalAutomationLane import_automation(
    const NativeAutomationLane& source,
    std::int64_t source_origin,
    Rational seconds_per_unit,
    Rational document_placement = Rational{}) {
    if (source.source_id.empty() || source.target.empty())
        throw std::invalid_argument("automation source identity and target are required");
    if (seconds_per_unit <= Rational(0))
        throw std::invalid_argument("automation seconds-per-unit must be positive");
    validate_interpolation(source.interpolation);

    CanonicalAutomationLane output;
    output.source_id = source.source_id;
    output.target = source.target;
    output.interpolation = source.interpolation;
    output.source_origin = source_origin;
    output.seconds_per_unit = seconds_per_unit;
    output.document_placement = document_placement;
    output.points.reserve(source.points.size());

    for (std::size_t i = 0; i < source.points.size(); ++i) {
        const auto& point = source.points[i];
        if (!std::isfinite(point.value))
            throw std::invalid_argument("automation point value must be finite");
        if (i && (point.native_position <= source.points[i - 1].native_position ||
                   point.sequence <= source.points[i - 1].sequence))
            throw std::invalid_argument("native automation positions and sequence must increase");
        output.points.push_back({
            native_units_to_seconds(point.native_position, source_origin,
                                    seconds_per_unit, document_placement),
            point.sequence,
            point.value
        });
    }
    return output;
}

inline ExportedAutomationLane export_automation(
    const CanonicalAutomationLane& source,
    bool require_exact = true,
    RoundingMode rounding = RoundingMode::TowardZero) {
    if (source.source_id.empty() || source.target.empty())
        throw std::invalid_argument("automation source identity and target are required");
    if (source.seconds_per_unit <= Rational(0))
        throw std::invalid_argument("automation seconds-per-unit must be positive");
    validate_interpolation(source.interpolation);

    ExportedAutomationLane output;
    output.source_id = source.source_id;
    output.target = source.target;
    output.interpolation = source.interpolation;
    output.points.reserve(source.points.size());

    std::int64_t previous_native = std::numeric_limits<std::int64_t>::min();
    std::uint64_t previous_sequence = 0;
    Rational previous_time{};
    bool has_previous = false;

    for (const auto& point : source.points) {
        if (!std::isfinite(point.value))
            throw std::invalid_argument("automation point value must be finite");
        if (has_previous && (point.document_seconds <= previous_time ||
                             point.sequence <= previous_sequence))
            throw std::invalid_argument("canonical automation times and sequence must increase");
        const auto exact_native = Rational(source.source_origin, 1) +
            (point.document_seconds - source.document_placement) / source.seconds_per_unit;
        const bool exact = exact_native.denominator() == 1;
        if (require_exact && !exact)
            throw std::invalid_argument("automation point is not exactly representable in source time");
        const auto native = exact ? exact_native.numerator() : round_rational(exact_native, rounding);
        if (has_previous && native <= previous_native)
            throw std::invalid_argument("automation export quantization collapses or reorders points");
        output.points.push_back({
            native, point.sequence, point.value,
            exact ? MappingQuality::Exact : MappingQuality::Quantized,
            exact_native, Rational(native, 1) - exact_native, rounding
        });
        previous_native = native;
        previous_sequence = point.sequence;
        previous_time = point.document_seconds;
        has_previous = true;
    }
    return output;
}

} // namespace protagonist::time::adapters
