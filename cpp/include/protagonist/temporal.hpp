#pragma once
#include "protagonist/rcs01.hpp"
#include <cstdint>
#include <limits>
#include <stdexcept>
namespace protagonist {
enum class TemporalDirection { TowardFuture, TowardPast };

// The parameter snapshot belongs to the crossed boundary:
// t -> t+1 uses Theta_t; t -> t-1 also uses Theta_(t-1).
class TemporalState {
public:
    explicit TemporalState(const State& state, std::int64_t time = 0)
        : state_(state), time_(time) { validate(state_); }

    const State& state() const noexcept { return state_; }
    std::int64_t time() const noexcept { return time_; }

    const State& step(TemporalDirection direction, const Params& boundary_params) {
        validate(boundary_params);
        if (direction == TemporalDirection::TowardFuture) {
            if (time_ == std::numeric_limits<std::int64_t>::max())
                throw std::overflow_error("temporal position overflow toward future");
            state_ = forward(state_, boundary_params);
            ++time_;
            return state_;
        }
        if (direction == TemporalDirection::TowardPast) {
            if (time_ == std::numeric_limits<std::int64_t>::min())
                throw std::overflow_error("temporal position overflow toward past");
            state_ = inverse(state_, boundary_params);
            --time_;
            return state_;
        }
        throw std::invalid_argument("unknown temporal direction");
    }
private:
    State state_;
    std::int64_t time_;
};
} // namespace protagonist
