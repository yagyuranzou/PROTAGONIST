#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace protagonist::midi {

using Byte = std::uint8_t;

struct Event {
    std::int64_t tick{};
    std::uint64_t sequence{};
    // Complete event bytes with explicit status (running status is expanded).
    std::vector<Byte> bytes;
};

struct Sequence {
    std::uint16_t format{};
    std::uint16_t ppq{};
    std::vector<std::vector<Event>> tracks;
};

namespace detail {
inline std::uint16_t read_u16(const std::vector<Byte>& b, std::size_t p) {
    if (p + 2 > b.size()) throw std::invalid_argument("truncated SMF uint16");
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[p]) << 8U) | b[p + 1]);
}
inline std::uint32_t read_u32(const std::vector<Byte>& b, std::size_t p) {
    if (p + 4 > b.size()) throw std::invalid_argument("truncated SMF uint32");
    return (static_cast<std::uint32_t>(b[p]) << 24U) |
           (static_cast<std::uint32_t>(b[p + 1]) << 16U) |
           (static_cast<std::uint32_t>(b[p + 2]) << 8U) | b[p + 3];
}
inline void put_u16(std::vector<Byte>& b, std::uint16_t v) {
    b.push_back(static_cast<Byte>(v >> 8U)); b.push_back(static_cast<Byte>(v));
}
inline void put_u32(std::vector<Byte>& b, std::uint32_t v) {
    b.push_back(static_cast<Byte>(v >> 24U)); b.push_back(static_cast<Byte>(v >> 16U));
    b.push_back(static_cast<Byte>(v >> 8U)); b.push_back(static_cast<Byte>(v));
}
inline std::uint32_t read_vlq(const std::vector<Byte>& b, std::size_t& p, std::size_t end) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        if (p >= end) throw std::invalid_argument("truncated SMF variable-length quantity");
        const Byte byte = b[p++];
        if (value > 0x0fffffffU >> 7U) throw std::overflow_error("SMF VLQ overflow");
        value = (value << 7U) | static_cast<std::uint32_t>(byte & 0x7fU);
        if ((byte & 0x80U) == 0) return value;
    }
    throw std::invalid_argument("SMF VLQ exceeds four bytes");
}
inline void put_vlq(std::vector<Byte>& b, std::uint32_t value) {
    if (value > 0x0fffffffU) throw std::overflow_error("SMF delta exceeds VLQ range");
    Byte bytes[4]{}; int count = 1;
    bytes[3] = static_cast<Byte>(value & 0x7fU);
    while ((value >>= 7U) != 0) bytes[3 - count++] = static_cast<Byte>((value & 0x7fU) | 0x80U);
    for (int i = 4 - count; i < 4; ++i) b.push_back(bytes[i]);
}
inline std::size_t data_length(Byte status) {
    if (status >= 0x80U && status <= 0xefU) {
        const Byte kind = static_cast<Byte>(status & 0xf0U);
        return (kind == 0xc0U || kind == 0xd0U) ? 1U : 2U;
    }
    throw std::invalid_argument("unsupported or malformed MIDI event status");
}
} // namespace detail

// Parse Standard MIDI File format 0/1, PPQ division only. Event payloads are
// retained byte-for-byte; running status is expanded for canonical serialization.
inline Sequence parse_smf(const std::vector<Byte>& bytes) {
    if (bytes.size() < 14 || std::string(bytes.begin(), bytes.begin() + 4) != "MThd")
        throw std::invalid_argument("missing SMF header");
    const auto header_length = detail::read_u32(bytes, 4);
    if (header_length < 6 || 8U + header_length > bytes.size())
        throw std::invalid_argument("invalid SMF header length");
    Sequence result;
    result.format = detail::read_u16(bytes, 8);
    const auto track_count = detail::read_u16(bytes, 10);
    const auto division = detail::read_u16(bytes, 12);
    if (result.format > 1 || track_count == 0 || (result.format == 0 && track_count != 1))
        throw std::invalid_argument("unsupported SMF format or track count");
    if ((division & 0x8000U) != 0 || division == 0)
        throw std::invalid_argument("SMF SMPTE or zero division is unsupported; PPQ required");
    result.ppq = division;
    std::size_t cursor = 8U + header_length;
    result.tracks.reserve(track_count);
    for (std::uint16_t track_index = 0; track_index < track_count; ++track_index) {
        if (cursor + 8 > bytes.size() || std::string(bytes.begin() + static_cast<std::ptrdiff_t>(cursor),
            bytes.begin() + static_cast<std::ptrdiff_t>(cursor + 4)) != "MTrk")
            throw std::invalid_argument("missing SMF track chunk");
        const auto length = detail::read_u32(bytes, cursor + 4);
        cursor += 8;
        if (length > bytes.size() - cursor) throw std::invalid_argument("truncated SMF track");
        const auto end = cursor + length;
        std::vector<Event> track;
        std::int64_t tick = 0;
        Byte running_status = 0;
        std::uint64_t sequence = 0;
        while (cursor < end) {
            const auto delta = detail::read_vlq(bytes, cursor, end);
            if (delta > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max() - tick))
                throw std::overflow_error("SMF absolute tick overflow");
            tick += static_cast<std::int64_t>(delta);
            if (cursor >= end) throw std::invalid_argument("missing SMF event");
            Byte status = bytes[cursor];
            Event event; event.tick = tick; event.sequence = sequence++;
            if (status < 0x80U) {
                if (running_status < 0x80U || running_status > 0xefU)
                    throw std::invalid_argument("SMF data byte without running status");
                status = running_status;
                event.bytes.push_back(status);
                const auto n = detail::data_length(status);
                for (std::size_t i = 0; i < n; ++i) {
                    if (cursor >= end || bytes[cursor] >= 0x80U)
                        throw std::invalid_argument("malformed running-status event");
                    event.bytes.push_back(bytes[cursor++]);
                }
            } else if (status == 0xffU) {
                ++cursor;
                if (cursor >= end) throw std::invalid_argument("truncated SMF meta event");
                event.bytes.push_back(0xffU); event.bytes.push_back(bytes[cursor++]);
                const auto n = detail::read_vlq(bytes, cursor, end);
                detail::put_vlq(event.bytes, n);
                if (n > end - cursor) throw std::invalid_argument("truncated SMF meta payload");
                event.bytes.insert(event.bytes.end(), bytes.begin() + static_cast<std::ptrdiff_t>(cursor),
                    bytes.begin() + static_cast<std::ptrdiff_t>(cursor + n));
                cursor += n; running_status = 0;
            } else if (status == 0xf0U || status == 0xf7U) {
                ++cursor; event.bytes.push_back(status);
                const auto n = detail::read_vlq(bytes, cursor, end);
                detail::put_vlq(event.bytes, n);
                if (n > end - cursor) throw std::invalid_argument("truncated SMF sysex payload");
                event.bytes.insert(event.bytes.end(), bytes.begin() + static_cast<std::ptrdiff_t>(cursor),
                    bytes.begin() + static_cast<std::ptrdiff_t>(cursor + n));
                cursor += n; running_status = 0;
            } else {
                running_status = status;
                event.bytes.push_back(status); ++cursor;
                const auto n = detail::data_length(status);
                for (std::size_t i = 0; i < n; ++i) {
                    if (cursor >= end || bytes[cursor] >= 0x80U)
                        throw std::invalid_argument("truncated MIDI channel event");
                    event.bytes.push_back(bytes[cursor++]);
                }
            }
            track.push_back(std::move(event));
        }
        result.tracks.push_back(std::move(track));
        cursor = end;
    }
    if (cursor != bytes.size()) throw std::invalid_argument("unexpected trailing bytes after SMF tracks");
    return result;
}

struct TempoEvent {
    std::int64_t tick{};
    std::uint64_t sequence{};
    std::uint32_t microseconds_per_quarter{};
};

// Extract tempo meta events from a selected track, preserving that track's
// source order. Cross-track same-tick ordering is intentionally not guessed.
inline std::vector<TempoEvent> extract_tempo_events(const std::vector<Event>& track) {
    std::vector<TempoEvent> tempos;
    for (const auto& event : track) {
        if (event.bytes.size() < 2 || event.bytes[0] != 0xffU || event.bytes[1] != 0x51U)
            continue;
        std::size_t cursor = 2;
        const auto length = detail::read_vlq(event.bytes, cursor, event.bytes.size());
        if (length != 3 || cursor + 3 > event.bytes.size())
            throw std::invalid_argument("MIDI tempo meta event must contain exactly three data bytes");
        const auto tempo = (static_cast<std::uint32_t>(event.bytes[cursor]) << 16U) |
                           (static_cast<std::uint32_t>(event.bytes[cursor + 1]) << 8U) |
                           static_cast<std::uint32_t>(event.bytes[cursor + 2]);
        if (tempo == 0) throw std::invalid_argument("MIDI tempo must be positive");
        tempos.push_back({event.tick, event.sequence, tempo});
    }
    return tempos;
}

inline std::vector<Byte> serialize_smf(const Sequence& sequence) {
    if (sequence.format > 1 || sequence.tracks.empty() ||
        (sequence.format == 0 && sequence.tracks.size() != 1) ||
        sequence.tracks.size() > std::numeric_limits<std::uint16_t>::max() ||
        sequence.ppq == 0 || sequence.ppq > 0x7fffU)
        throw std::invalid_argument("invalid SMF sequence metadata");
    std::vector<Byte> out;
    out.insert(out.end(), {'M','T','h','d'}); detail::put_u32(out, 6);
    detail::put_u16(out, sequence.format);
    detail::put_u16(out, static_cast<std::uint16_t>(sequence.tracks.size()));
    detail::put_u16(out, sequence.ppq);
    for (const auto& source_track : sequence.tracks) {
        auto events = source_track;
        std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) {
            return a.tick < b.tick || (a.tick == b.tick && a.sequence < b.sequence);
        });
        std::vector<Byte> payload;
        std::int64_t previous_tick = 0;
        bool has_eot = false;
        for (const auto& event : events) {
            if (event.tick < previous_tick || event.tick < 0)
                throw std::invalid_argument("SMF events must have nonnegative ordered ticks");
            const auto delta = event.tick - previous_tick;
            if (delta > 0x0fffffffLL) throw std::overflow_error("SMF delta exceeds VLQ range");
            if (event.bytes.empty()) throw std::invalid_argument("empty SMF event payload");
            detail::put_vlq(payload, static_cast<std::uint32_t>(delta));
            payload.insert(payload.end(), event.bytes.begin(), event.bytes.end());
            previous_tick = event.tick;
            if (event.bytes.size() >= 3 && event.bytes[0] == 0xffU &&
                event.bytes[1] == 0x2fU && event.bytes[2] == 0x00U) has_eot = true;
        }
        if (!has_eot) { detail::put_vlq(payload, 0); payload.insert(payload.end(), {0xffU,0x2fU,0x00U}); }
        if (payload.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::overflow_error("SMF track payload too large");
        out.insert(out.end(), {'M','T','r','k'});
        detail::put_u32(out, static_cast<std::uint32_t>(payload.size()));
        out.insert(out.end(), payload.begin(), payload.end());
    }
    return out;
}

} // namespace protagonist::midi
