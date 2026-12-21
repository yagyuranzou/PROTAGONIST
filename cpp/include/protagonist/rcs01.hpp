#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace protagonist {

using State = std::array<double, 4>; // Coordinate order: x, y, z, w

struct Params {
    double K{};
    double L{};
    double alpha{};
    double beta{};
};

inline bool is_finite(const State& state) noexcept {
    for (const double value : state) {
        if (!std::isfinite(value)) return false;
    }
    return true;
}

inline bool is_finite(const Params& params) noexcept {
    return std::isfinite(params.K) && std::isfinite(params.L) &&
           std::isfinite(params.alpha) && std::isfinite(params.beta);
}

inline void validate(const State& state) {
    if (!is_finite(state)) {
        throw std::invalid_argument("RCS-01 state must contain four finite values");
    }
}

inline void validate(const Params& params) {
    if (!is_finite(params)) {
        throw std::invalid_argument("RCS-01 parameters must be finite");
    }
}

// RCS-01 forward map: execute A -> B -> C -> D.
// This is the baseline reversible map; no clamping or normalization is applied.
inline State forward(const State& state, const Params& params) {
    validate(state);
    validate(params);

    const double x = state[0];
    const double y = state[1];
    const double z = state[2];
    const double w = state[3];

    const double y1 = y + params.K * std::sin(x + params.alpha * z); // A
    const double x1 = x + y1;                                        // B
    const double w1 = w + params.L * std::sin(z + params.beta * x1); // C
    const double z1 = z + w1;                                        // D

    const State result{x1, y1, z1, w1};
    validate(result);
    return result;
}

// RCS-01 inverse map: execute D^-1 -> C^-1 -> B^-1 -> A^-1.
inline State inverse(const State& state, const Params& params) {
    validate(state);
    validate(params);

    const double x1 = state[0];
    const double y1 = state[1];
    const double z1 = state[2];
    const double w1 = state[3];

    const double z0 = z1 - w1;                                       // D^-1
    const double w0 = w1 - params.L * std::sin(z0 + params.beta * x1); // C^-1
    const double x0 = x1 - y1;                                       // B^-1
    const double y0 = y1 - params.K * std::sin(x0 + params.alpha * z0); // A^-1

    const State result{x0, y0, z0, w0};
    validate(result);
    return result;
}

inline double max_abs_error(const State& lhs, const State& rhs) noexcept {
    double error = 0.0;
    for (std::size_t i = 0; i < lhs.size(); ++i) {
        error = std::max(error, std::abs(lhs[i] - rhs[i]));
    }
    return error;
}

} // namespace protagonist
