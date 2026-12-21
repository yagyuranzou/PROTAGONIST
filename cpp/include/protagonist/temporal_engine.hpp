#pragma once

#include "protagonist/temporal.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>

namespace protagonist {

// A parameter snapshot is attached to the discrete transition boundary
// between t and t+1. It is not attached to either endpoint alone.
class ParameterTimeline {
public:
    using Boundary = std::int64_t;

    void set(Boundary boundary, const Params& params) {
        validate(params);
        entries_[boundary] = params;
    }

    bool contains(Boundary boundary) const noexcept {
        return entries_.find(boundary) != entries_.end();
    }

    const Params& at(Boundary boundary) const {
        const auto it = entries_.find(boundary);
        if (it == entries_.end())
            throw std::out_of_range("missing parameter snapshot for temporal boundary");
        return it->second;
    }

    bool erase(Boundary boundary) {
        return entries_.erase(boundary) != 0;
    }

    std::size_t size() const noexcept { return entries_.size(); }
    const std::map<Boundary, Params>& entries() const noexcept { return entries_; }
    bool empty() const noexcept { return entries_.empty(); }

    Boundary first_boundary() const {
        if (entries_.empty()) throw std::out_of_range("parameter timeline is empty");
        return entries_.begin()->first;
    }

    Boundary last_boundary() const {
        if (entries_.empty()) throw std::out_of_range("parameter timeline is empty");
        return entries_.rbegin()->first;
    }

private:
    std::map<Boundary, Params> entries_;
};

// Couples the current mathematical state to the parameter timeline.
// The engine owns its timeline by value, so copying an engine creates an
// independent schedule suitable for experimenting with a separate branch.
class TemporalEngine {
public:
    explicit TemporalEngine(const State& initial_state,
                            std::int64_t initial_time = 0,
                            ParameterTimeline parameters = {})
        : temporal_(initial_state, initial_time),
          parameters_(std::move(parameters)) {}

    const State& state() const noexcept { return temporal_.state(); }
    std::int64_t time() const noexcept { return temporal_.time(); }

    const ParameterTimeline& parameters() const noexcept { return parameters_; }
    ParameterTimeline& parameters() noexcept { return parameters_; }

    const State& step(TemporalDirection direction) {
        const std::int64_t current = temporal_.time();
        if (direction == TemporalDirection::TowardFuture) {
            // The transition from t to t+1 is labelled by boundary t.
            const Params& p = parameters_.at(current);
            return temporal_.step(direction, p);
        }
        if (direction == TemporalDirection::TowardPast) {
            // The transition from t to t-1 is labelled by boundary t-1.
            if (current == std::numeric_limits<std::int64_t>::min())
                throw std::overflow_error("temporal position underflow toward past");
            const Params& p = parameters_.at(current - 1);
            return temporal_.step(direction, p);
        }
        throw std::invalid_argument("unknown temporal direction");
    }

private:
    TemporalState temporal_;
    ParameterTimeline parameters_;
};

} // namespace protagonist
