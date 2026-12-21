#include "protagonist/history.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void test_undo_redo_snapshot() {
    const protagonist::State initial{0.1, -0.2, 0.3, -0.4};
    protagonist::History history(initial);
    const protagonist::Params p1{0.12, -0.08, 0.3, -0.2};
    const protagonist::Params p2{-0.05, 0.07, -0.1, 0.4};
    history.apply(p1);
    const auto after_one = history.state();
    history.apply(p2);
    const auto after_two = history.state();

    require(history.size() == 2 && history.cursor() == 2, "two records should be committed");
    history.undo();
    require(protagonist::max_abs_error(history.state(), after_one) < 1e-12,
            "undo must restore prior state using stored parameter snapshot");
    history.redo();
    require(protagonist::max_abs_error(history.state(), after_two) < 1e-12,
            "redo must reproduce state using stored parameter snapshot");
}

void test_fork_is_independent() {
    const protagonist::State initial{0.01, 0.02, -0.03, 0.04};
    protagonist::History parent(initial);
    parent.apply(protagonist::Params{0.1, 0.2, 0.3, 0.4});
    parent.apply(protagonist::Params{-0.1, 0.05, 0.2, -0.3});
    const auto fork_state = parent.state();
    protagonist::History child = parent.fork();

    child.apply(protagonist::Params{0.02, -0.04, 0.1, 0.2});
    require(parent.size() == 2 && parent.cursor() == 2,
            "child append must not mutate parent history");
    require(protagonist::max_abs_error(child.state(), fork_state) > 1e-8,
            "child should evolve independently after fork");
}

void test_append_after_undo_discards_future() {
    protagonist::History history(protagonist::State{0.0, 0.0, 0.0, 0.0});
    history.apply(protagonist::Params{0.1, 0.1, 0.1, 0.1});
    history.apply(protagonist::Params{0.2, 0.2, 0.2, 0.2});
    history.undo();
    history.apply(protagonist::Params{-0.3, 0.1, -0.2, 0.3});
    require(history.size() == 2 && history.cursor() == 2 && !history.can_redo(),
            "new append after undo should replace abandoned future");
}

void test_bounds_and_reset() {
    protagonist::History history(protagonist::State{});
    bool undo_rejected = false;
    bool record_rejected = false;
    try { history.undo(); } catch (const std::out_of_range&) { undo_rejected = true; }
    try { (void)history.record(0); } catch (const std::out_of_range&) { record_rejected = true; }
    require(undo_rejected && record_rejected, "invalid history access should throw");

    const protagonist::State replacement{1.0, 2.0, 3.0, 4.0};
    history.apply(protagonist::Params{});
    history.reset(replacement);
    require(history.size() == 0 && history.cursor() == 0 &&
            protagonist::max_abs_error(history.state(), replacement) == 0.0,
            "reset should clear records and install validated state");
}

void test_long_snapshot_reversal_and_replay() {
    const protagonist::State initial{0.001, -0.002, 0.003, -0.004};
    protagonist::History history(initial);
    protagonist::State expected = initial;

    for (int i = 0; i < 400; ++i) {
        const double t = static_cast<double>(i);
        const protagonist::Params p{
            0.004 * std::sin(t * 0.11),
            0.003 * std::cos(t * 0.09),
            0.15 * std::sin(t * 0.03),
            0.12 * std::cos(t * 0.05)
        };
        expected = protagonist::forward(expected, p);
        history.apply(p);
        require(protagonist::max_abs_error(history.state(), expected) < 1e-12,
                "history state should match sequential RCS-01 evaluation");
        const auto& entry = history.record(static_cast<std::size_t>(i));
        require(protagonist::max_abs_error(entry.after, expected) < 1e-12,
                "record should retain the computed after-state");
    }

    const protagonist::State final_state = history.state();
    for (int i = 0; i < 400; ++i) history.undo();
    require(protagonist::max_abs_error(history.state(), initial) < 1e-9,
            "400-step undo should reconstruct initial state within tolerance");

    for (int i = 0; i < 400; ++i) history.redo();
    require(protagonist::max_abs_error(history.state(), final_state) < 1e-12,
            "400-step redo should reconstruct final state within tolerance");
}
}

int main() {
    try {
        test_undo_redo_snapshot();
        test_fork_is_independent();
        test_append_after_undo_discards_future();
        test_bounds_and_reset();
        test_long_snapshot_reversal_and_replay();
        std::cout << "PASS: 5 history test groups\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
