#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace protagonist::time {

class Rational {
public:
    Rational(std::int64_t numerator = 0, std::int64_t denominator = 1)
        : numerator_(numerator), denominator_(denominator) {
        normalize();
    }

    std::int64_t numerator() const noexcept { return numerator_; }
    std::int64_t denominator() const noexcept { return denominator_; }
    double as_double() const noexcept {
        return static_cast<double>(numerator_) / static_cast<double>(denominator_);
    }

    friend Rational operator+(const Rational& a, const Rational& b) {
        const auto common = std::gcd(a.denominator_, b.denominator_);
        const auto a_scale = b.denominator_ / common;
        const auto b_scale = a.denominator_ / common;
        const auto left = checked_mul(a.numerator_, a_scale);
        const auto right = checked_mul(b.numerator_, b_scale);
        return Rational(checked_add(left, right),
                        checked_mul(a.denominator_, a_scale));
    }

    friend Rational operator-(const Rational& a, const Rational& b) {
        if (b.numerator_ == std::numeric_limits<std::int64_t>::min())
            throw std::overflow_error("rational subtraction overflow");
        return a + Rational(-b.numerator_, b.denominator_);
    }

    friend Rational operator*(const Rational& a, const Rational& b) {
        const auto g1 = std::gcd(magnitude(a.numerator_), static_cast<std::uint64_t>(b.denominator_));
        const auto g2 = std::gcd(magnitude(b.numerator_), static_cast<std::uint64_t>(a.denominator_));
        const auto an = a.numerator_ / static_cast<std::int64_t>(g1);
        const auto bn = b.numerator_ / static_cast<std::int64_t>(g2);
        const auto ad = a.denominator_ / static_cast<std::int64_t>(g2);
        const auto bd = b.denominator_ / static_cast<std::int64_t>(g1);
        return Rational(checked_mul(an, bn), checked_mul(ad, bd));
    }

    friend Rational operator/(const Rational& a, const Rational& b) {
        if (b.numerator_ == 0) throw std::invalid_argument("division by zero rational");
        return a * Rational(b.denominator_, b.numerator_);
    }

    friend bool operator==(const Rational& a, const Rational& b) noexcept {
        return a.numerator_ == b.numerator_ && a.denominator_ == b.denominator_;
    }
    friend bool operator!=(const Rational& a, const Rational& b) noexcept { return !(a == b); }

    friend bool operator<(const Rational& a, const Rational& b) {
        const auto left = checked_mul(a.numerator_, b.denominator_);
        const auto right = checked_mul(b.numerator_, a.denominator_);
        return left < right;
    }
    friend bool operator>(const Rational& a, const Rational& b) { return b < a; }
    friend bool operator<=(const Rational& a, const Rational& b) { return !(b < a); }
    friend bool operator>=(const Rational& a, const Rational& b) { return !(a < b); }

    static std::int64_t checked_mul(std::int64_t a, std::int64_t b) {
        if (a == 0 || b == 0) return 0;
        if ((a == -1 && b == std::numeric_limits<std::int64_t>::min()) ||
            (b == -1 && a == std::numeric_limits<std::int64_t>::min()))
            throw std::overflow_error("integer multiplication overflow");
        if (a > 0) {
            if (b > 0 && a > std::numeric_limits<std::int64_t>::max() / b)
                throw std::overflow_error("integer multiplication overflow");
            if (b < 0 && b < std::numeric_limits<std::int64_t>::min() / a)
                throw std::overflow_error("integer multiplication overflow");
        } else {
            if (b > 0 && a < std::numeric_limits<std::int64_t>::min() / b)
                throw std::overflow_error("integer multiplication overflow");
            if (b < 0 && a < std::numeric_limits<std::int64_t>::max() / b)
                throw std::overflow_error("integer multiplication overflow");
        }
        return a * b;
    }

    static std::int64_t checked_add(std::int64_t a, std::int64_t b) {
        if ((b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) ||
            (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b))
            throw std::overflow_error("integer addition overflow");
        return a + b;
    }

    static std::int64_t checked_sub(std::int64_t a, std::int64_t b) {
        if ((b > 0 && a < std::numeric_limits<std::int64_t>::min() + b) ||
            (b < 0 && a > std::numeric_limits<std::int64_t>::max() + b))
            throw std::overflow_error("integer subtraction overflow");
        return a - b;
    }

private:
    static std::uint64_t magnitude(std::int64_t value) noexcept {
        return value < 0 ? static_cast<std::uint64_t>(-(value + 1)) + 1U
                         : static_cast<std::uint64_t>(value);
    }

    void normalize() {
        if (denominator_ == 0) throw std::invalid_argument("rational denominator must be nonzero");
        if (denominator_ < 0) {
            if (denominator_ == std::numeric_limits<std::int64_t>::min() ||
                numerator_ == std::numeric_limits<std::int64_t>::min())
                throw std::overflow_error("rational sign normalization overflow");
            denominator_ = -denominator_;
            numerator_ = -numerator_;
        }
        const auto divisor = std::gcd(magnitude(numerator_), static_cast<std::uint64_t>(denominator_));
        if (divisor > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            throw std::overflow_error("rational normalization overflow");
        const auto signed_divisor = static_cast<std::int64_t>(divisor);
        numerator_ /= signed_divisor;
        denominator_ /= signed_divisor;
    }

    std::int64_t numerator_{};
    std::int64_t denominator_{1};
};

enum class Domain : std::uint8_t { AudioFrame, MidiTick, AutomationNative, DocumentSeconds };
enum class MappingQuality : std::uint8_t { Exact, Quantized, Approximate, Unsupported };
enum class RoundingMode : std::uint8_t { TowardZero, Floor, Ceil, NearestTiesAway };

struct MappingRecord {
    MappingQuality quality{MappingQuality::Unsupported};
    Domain source_domain{Domain::DocumentSeconds};
    std::string source_id;
    std::int64_t source_position{};
    std::uint32_t source_rate_or_ppq{};
    Rational exact_document_seconds{};
    std::int64_t quantized_tick{};
    Rational quantization_error{};
    RoundingMode rounding{RoundingMode::TowardZero};
    bool has_quantized_tick{false};
};

struct NativePosition {
    Domain domain{Domain::DocumentSeconds};
    std::string source_id;
    std::int64_t position{};
    std::uint32_t rate_or_ppq{};
};

inline Rational native_units_to_seconds(std::int64_t position,
                                        std::int64_t source_origin,
                                        Rational seconds_per_unit,
                                        Rational document_placement = Rational{}) {
    if (seconds_per_unit <= Rational(0))
        throw std::invalid_argument("seconds-per-native-unit must be positive");
    const auto relative = Rational::checked_sub(position, source_origin);
    return document_placement + Rational(relative, 1) * seconds_per_unit;
}

inline Rational audio_frame_to_seconds(std::int64_t frame,
                                       std::uint32_t sample_rate,
                                       std::int64_t source_start_frame = 0,
                                       Rational document_placement = Rational{}) {
    if (sample_rate == 0) throw std::invalid_argument("audio sample rate must be positive");
    const auto relative = Rational::checked_sub(frame, source_start_frame);
    return document_placement + Rational(relative, static_cast<std::int64_t>(sample_rate));
}

struct TempoEvent {
    std::int64_t tick{};
    std::uint32_t microseconds_per_quarter{500000};
    std::uint64_t sequence{};
};

class TempoMap {
public:
    TempoMap(std::uint16_t ppq, std::vector<TempoEvent> events)
        : ppq_(ppq), events_(std::move(events)) {
        if (ppq_ == 0) throw std::invalid_argument("MIDI PPQ must be positive");
        for (std::size_t i = 0; i < events_.size(); ++i) {
            const auto& event = events_[i];
            if (event.tick < 0 || event.microseconds_per_quarter == 0)
                throw std::invalid_argument("invalid MIDI tempo event");
            if (i && (event.tick < events_[i - 1].tick ||
                (event.tick == events_[i - 1].tick &&
                 event.sequence <= events_[i - 1].sequence)))
                throw std::invalid_argument("tempo events must be ordered by tick and sequence");
        }
    }

    std::uint16_t ppq() const noexcept { return ppq_; }
    const std::vector<TempoEvent>& events() const noexcept { return events_; }

    Rational tick_to_seconds(std::int64_t target_tick) const {
        if (target_tick < 0) throw std::invalid_argument("MIDI tick must be nonnegative");
        std::int64_t cursor = 0;
        std::uint32_t tempo = 500000; // MIDI default tempo when no event is present.
        Rational elapsed{};
        for (std::size_t i = 0; i < events_.size();) {
            const auto tick = events_[i].tick;
            if (tick > target_tick) break;
            if (tick > cursor) {
                const auto delta = tick - cursor;
                elapsed = elapsed + Rational(
                    Rational::checked_mul(delta, static_cast<std::int64_t>(tempo)),
                    Rational::checked_mul(static_cast<std::int64_t>(ppq_), 1000000));
                cursor = tick;
            }
            // All same-tick events are retained in source order; the last tempo
            // event at that tick becomes effective for the following segment.
            while (i < events_.size() && events_[i].tick == tick) {
                tempo = events_[i].microseconds_per_quarter;
                ++i;
            }
        }
        if (target_tick > cursor) {
            const auto delta = target_tick - cursor;
            elapsed = elapsed + Rational(
                Rational::checked_mul(delta, static_cast<std::int64_t>(tempo)),
                Rational::checked_mul(static_cast<std::int64_t>(ppq_), 1000000));
        }
        return elapsed;
    }

private:
    std::uint16_t ppq_{};
    std::vector<TempoEvent> events_;
};

inline std::int64_t round_rational(const Rational& value, RoundingMode mode) {
    const auto n = value.numerator();
    const auto d = value.denominator();
    const auto q = n / d;
    const auto r = n % d;
    if (r == 0 || mode == RoundingMode::TowardZero) return q;
    if (mode == RoundingMode::Floor) return n < 0 ? q - 1 : q;
    if (mode == RoundingMode::Ceil) return n > 0 ? q + 1 : q;
    const auto twice_remainder = Rational::checked_mul(
        static_cast<std::int64_t>(r < 0 ? -r : r), 2);
    if (twice_remainder >= d) return Rational::checked_add(q, n < 0 ? -1 : 1);
    return q;
}

inline MappingRecord to_timeline_ticks(const Rational& document_seconds,
                                        std::uint32_t ticks_per_second,
                                        RoundingMode rounding,
                                        bool require_exact,
                                        std::string source_id = {}) {
    if (ticks_per_second == 0) throw std::invalid_argument("timeline ticks-per-second must be positive");
    const auto exact_ticks = document_seconds * Rational(static_cast<std::int64_t>(ticks_per_second), 1);
    const bool exact = exact_ticks.denominator() == 1;
    if (require_exact && !exact)
        throw std::invalid_argument("time cannot be represented exactly by Phase 05 TimelineClock");
    const auto tick = exact ? exact_ticks.numerator() : round_rational(exact_ticks, rounding);
    const auto represented_seconds = Rational(tick, static_cast<std::int64_t>(ticks_per_second));
    MappingRecord record;
    record.quality = exact ? MappingQuality::Exact : MappingQuality::Quantized;
    record.source_domain = Domain::DocumentSeconds;
    record.source_id = std::move(source_id);
    record.exact_document_seconds = document_seconds;
    record.quantized_tick = tick;
    record.quantization_error = represented_seconds - document_seconds;
    record.rounding = rounding;
    record.has_quantized_tick = true;
    return record;
}

struct TemporalStateDescriptor {
    std::string state_id;
    std::string document_id;
    std::string time_origin_id;
    Rational document_time{};
    std::string branch_id;
    std::string module_id;
    std::string module_version;
    std::string parameter_snapshot_id;
    std::vector<NativePosition> native_positions;
    MappingQuality mapping_quality{MappingQuality::Unsupported};
    std::string parent_state_id;
};

struct SynchronizationAnchor {
    std::string source_id;
    NativePosition native_position;
    Rational document_time{};
    MappingQuality quality{MappingQuality::Unsupported};
};

inline void validate_native_position(const NativePosition& position) {
    if (position.source_id.empty())
        throw std::invalid_argument("native position source ID is required");
    if (position.domain == Domain::AudioFrame) {
        if (position.position < 0)
            throw std::invalid_argument("audio source frame must be nonnegative");
        if (position.rate_or_ppq == 0)
            throw std::invalid_argument("audio native position requires sample rate");
    }
    if (position.domain == Domain::MidiTick) {
        if (position.position < 0)
            throw std::invalid_argument("MIDI tick must be nonnegative");
        if (position.rate_or_ppq == 0)
            throw std::invalid_argument("MIDI native position requires PPQ");
    }
}

inline void validate_synchronization_anchors(
    const std::vector<SynchronizationAnchor>& anchors,
    bool require_exact = true) {
    if (anchors.empty()) throw std::invalid_argument("synchronization set requires at least one anchor");
    for (const auto& anchor : anchors) {
        if (anchor.source_id.empty() || anchor.native_position.source_id.empty() ||
            anchor.source_id != anchor.native_position.source_id)
            throw std::invalid_argument("synchronization anchor source identity mismatch");
        validate_native_position(anchor.native_position);
        if (anchor.quality == MappingQuality::Unsupported)
            throw std::invalid_argument("unsupported source time cannot be synchronized");
        if (require_exact && anchor.quality != MappingQuality::Exact)
            throw std::invalid_argument("exact synchronization requested for non-exact mapping");
    }
}

inline void validate_temporal_state(const TemporalStateDescriptor& state) {
    if (state.state_id.empty() || state.document_id.empty() || state.time_origin_id.empty() ||
        state.branch_id.empty() || state.module_id.empty() || state.module_version.empty() ||
        state.parameter_snapshot_id.empty())
        throw std::invalid_argument("temporal state identity and parameter snapshot are required");
    for (const auto& position : state.native_positions)
        validate_native_position(position);
}

} // namespace protagonist::time
