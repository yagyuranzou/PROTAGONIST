#include "protagonist/temporal_engine.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

protagonist::ParameterTimeline make_schedule() {
    protagonist::ParameterTimeline timeline;
    for (std::int64_t t = -3; t < 197; ++t) {
        const double n = static_cast<double>(t);
        timeline.set(t, protagonist::Params{
            0.014 * std::sin(n * 0.071),
            0.011 * std::cos(n * 0.053),
            0.19 * std::sin(n * 0.037),
            0.16 * std::cos(n * 0.043)
        });
    }
    return timeline;
}

void test_boundary_indexing_both_directions() {
    const protagonist::State initial{0.01, -0.02, 0.03, -0.04};
    auto schedule = make_schedule();
    protagonist::TemporalEngine engine(initial, 0, schedule);
    auto expected = initial;

    for (std::int64_t t = 0; t < 180; ++t)
        expected = protagonist::forward(expected, schedule.at(t));

    for (int i = 0; i < 180; ++i)
        engine.step(protagonist::TemporalDirection::TowardFuture);
    require(engine.time() == 180, "future traversal must advance 180 boundaries");
    require(protagonist::max_abs_error(engine.state(), expected) < 1e-12,
            "engine must use parameter snapshot indexed by current boundary");

    for (int i = 0; i < 180; ++i)
        engine.step(protagonist::TemporalDirection::TowardPast);
    require(engine.time() == 0, "past traversal must return to starting time");
    require(protagonist::max_abs_error(engine.state(), initial) < 1e-9,
            "past traversal must consume boundary snapshots in reverse order");
}

void test_missing_boundary_is_non_mutating() {
    protagonist::TemporalEngine engine({0.1, 0.2, 0.3, 0.4}, 7);
    const auto before = engine.state();
    bool threw = false;
    try {
        engine.step(protagonist::TemporalDirection::TowardFuture);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    require(threw, "missing future boundary must be reported");
    require(engine.time() == 7, "missing boundary must not move temporal position");
    require(protagonist::max_abs_error(engine.state(), before) == 0.0,
            "missing boundary must not mutate state");

    threw = false;
    try {
        engine.step(protagonist::TemporalDirection::TowardPast);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    require(threw, "missing past boundary must be reported");
    require(engine.time() == 7, "missing past boundary must not move temporal position");
}

void test_direction_switch_and_schedule_fork() {
    protagonist::ParameterTimeline schedule;
    const protagonist::Params a{0.1, -0.04, 0.2, -0.1};
    const protagonist::Params b{-0.03, 0.07, -0.12, 0.09};
    schedule.set(20, a);
    schedule.set(21, b);
    protagonist::TemporalEngine original({0.2, 0.1, -0.1, 0.05}, 20, schedule);

    original.step(protagonist::TemporalDirection::TowardFuture);
    original.step(protagonist::TemporalDirection::TowardFuture);
    const auto future_state = original.state();

    auto branch = original; // independent state and parameter timeline copy
    branch.parameters().set(21, a);
    branch.step(protagonist::TemporalDirection::TowardPast);
    require(branch.time() == 21, "branch should move one boundary toward past");
    branch.step(protagonist::TemporalDirection::TowardPast);
    require(branch.time() == 20, "branch should reach its earlier temporal position");

    require(original.time() == 22, "editing copied schedule must not alter original position");
    require(protagonist::max_abs_error(original.state(), future_state) == 0.0,
            "editing copied schedule must not mutate original state");
    require(original.parameters().at(21).K == b.K,
            "editing copied schedule must not mutate original parameters");

    original.step(protagonist::TemporalDirection::TowardPast);
    require(original.time() == 21, "original must reverse using its own boundary snapshot");
    original.step(protagonist::TemporalDirection::TowardPast);
    require(original.time() == 20, "original must return to its initial position");
}

void test_timeline_validation_and_range() {
    protagonist::ParameterTimeline timeline;
    timeline.set(-5, protagonist::Params{0.1, 0.2, 0.3, 0.4});
    timeline.set(8, protagonist::Params{-0.1, -0.2, -0.3, -0.4});
    require(timeline.size() == 2, "timeline size");
    require(timeline.first_boundary() == -5, "first boundary");
    require(timeline.last_boundary() == 8, "last boundary");
    require(timeline.erase(-5), "erase existing boundary");
    require(!timeline.contains(-5), "erased boundary must be absent");
    bool threw = false;
    try {
        timeline.set(9, protagonist::Params{0.0, 0.0, INFINITY, 0.0});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "non-finite parameter snapshots must be rejected");
}
}

int main() {
    try {
        test_boundary_indexing_both_directions();
        test_missing_boundary_is_non_mutating();
        test_direction_switch_and_schedule_fork();
        test_timeline_validation_and_range();
        std::cout << "PASS: 4 temporal-parameter timeline test groups\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
