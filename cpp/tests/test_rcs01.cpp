#include "protagonist/rcs01.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using protagonist::Params;
using protagonist::State;

namespace {
int tests_run = 0;

void require(bool condition, const std::string& message) {
    ++tests_run;
    if (!condition) throw std::runtime_error(message);
}

using Matrix = std::array<std::array<double, 4>, 4>;

Matrix jacobian(const State& at, const Params& params, double h) {
    Matrix result{};
    for (std::size_t col = 0; col < 4; ++col) {
        State plus = at;
        State minus = at;
        plus[col] += h;
        minus[col] -= h;
        const State fp = protagonist::forward(plus, params);
        const State fm = protagonist::forward(minus, params);
        for (std::size_t row = 0; row < 4; ++row) {
            result[row][col] = (fp[row] - fm[row]) / (2.0 * h);
        }
    }
    return result;
}

double determinant(Matrix matrix) {
    double det = 1.0;
    for (std::size_t col = 0; col < 4; ++col) {
        std::size_t pivot = col;
        for (std::size_t row = col + 1; row < 4; ++row) {
            if (std::abs(matrix[row][col]) > std::abs(matrix[pivot][col])) pivot = row;
        }
        if (std::abs(matrix[pivot][col]) < 1e-14) return 0.0;
        if (pivot != col) {
            std::swap(matrix[pivot], matrix[col]);
            det = -det;
        }
        const double diagonal = matrix[col][col];
        det *= diagonal;
        for (std::size_t row = col + 1; row < 4; ++row) {
            const double factor = matrix[row][col] / diagonal;
            for (std::size_t k = col + 1; k < 4; ++k) {
                matrix[row][k] -= factor * matrix[col][k];
            }
        }
    }
    return det;
}

void test_round_trip_random() {
    std::mt19937_64 rng(1001);
    std::uniform_real_distribution<double> state_dist(-5.0, 5.0);
    const Params p{0.73, -0.41, 0.32, -0.27};
    double worst = 0.0;
    for (int i = 0; i < 5000; ++i) {
        const State initial{state_dist(rng), state_dist(rng), state_dist(rng), state_dist(rng)};
        const State restored = protagonist::inverse(protagonist::forward(initial, p), p);
        worst = std::max(worst, protagonist::max_abs_error(initial, restored));
    }
    require(worst < 2e-12, "5000 random forward/inverse round trips; worst error=" + std::to_string(worst));
}

void test_inverse_then_forward_random() {
    std::mt19937_64 rng(2002);
    std::uniform_real_distribution<double> state_dist(-4.0, 4.0);
    const Params p{-0.18, 0.29, -0.45, 0.12};
    double worst = 0.0;
    for (int i = 0; i < 3000; ++i) {
        const State endpoint{state_dist(rng), state_dist(rng), state_dist(rng), state_dist(rng)};
        const State restored = protagonist::forward(protagonist::inverse(endpoint, p), p);
        worst = std::max(worst, protagonist::max_abs_error(endpoint, restored));
    }
    require(worst < 2e-12, "3000 random inverse/forward round trips; worst error=" + std::to_string(worst));
}

void test_jacobian_determinant() {
    const Params p{0.73, -0.41, 0.32, -0.27};
    const std::array<State, 3> samples{{
        State{0.1, 0.2, 0.3, 0.4},
        State{-2.1, 1.7, 0.8, -3.2},
        State{4.0, -4.0, 2.0, -2.0}
    }};
    double worst = 0.0;
    for (const auto& sample : samples) {
        worst = std::max(worst, std::abs(determinant(jacobian(sample, p, 2e-6)) - 1.0));
    }
    require(worst < 2e-5, "finite-difference Jacobian determinant differs from 1; worst error=" + std::to_string(worst));
}

void test_parameter_history_reverse() {
    // Small bounded parameters make this trajectory suitable for a stable long-history round-trip test.
    const State initial{0.01, -0.02, 0.015, 0.005};
    std::vector<Params> history;
    history.reserve(600);
    State state = initial;
    for (int i = 0; i < 600; ++i) {
        const double t = static_cast<double>(i);
        const Params p{0.015 * std::sin(t * 0.07), 0.012 * std::cos(t * 0.05),
                       0.2 * std::sin(t * 0.03), 0.18 * std::cos(t * 0.04)};
        history.push_back(p); // Store the complete per-step parameter snapshot.
        state = protagonist::forward(state, p);
    }
    for (auto it = history.rbegin(); it != history.rend(); ++it) {
        state = protagonist::inverse(state, *it); // Reverse parameter order exactly.
    }
    const double history_error = protagonist::max_abs_error(initial, state);
    require(history_error < 1e-9, "600-step changing-parameter history error exceeds 1e-9");
}

void test_invalid_inputs_rejected() {
    bool state_rejected = false;
    bool params_rejected = false;
    try {
        (void)protagonist::forward(State{0.0, std::nan(""), 0.0, 0.0}, Params{});
    } catch (const std::invalid_argument&) { state_rejected = true; }
    try {
        (void)protagonist::forward(State{}, Params{0.0, 0.0, std::numeric_limits<double>::infinity(), 0.0});
    } catch (const std::invalid_argument&) { params_rejected = true; }
    require(state_rejected && params_rejected, "non-finite state and parameter inputs must be rejected");
}

void test_long_run_finite() {
    const Params p{0.002, -0.0015, 0.08, -0.06};
    State state{1e-4, -2e-4, 1.5e-4, 5e-5};
    bool finite = true;
    for (int i = 0; i < 10000; ++i) {
        state = protagonist::forward(state, p);
        if (!protagonist::is_finite(state)) { finite = false; break; }
    }
    require(finite, "10,000-step trajectory should remain finite for this test profile");
}
}

int main() {
    try {
        test_round_trip_random();
        test_inverse_then_forward_random();
        test_jacobian_determinant();
        test_parameter_history_reverse();
        test_invalid_inputs_rejected();
        test_long_run_finite();
        std::cout << "PASS: " << tests_run << " test groups\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << tests_run << " test groups: " << error.what() << '\n';
        return 1;
    }
}
