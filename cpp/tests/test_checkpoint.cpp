#include "protagonist/checkpoint.hpp"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void test_roundtrip_mid_cursor_preserves_redo() {
    const protagonist::State initial{0.1, -0.2, 0.3, -0.4};
    protagonist::History original(initial);
    original.apply({0.12, -0.08, 0.3, -0.2});
    original.apply({-0.05, 0.07, -0.1, 0.4});
    original.apply({0.03, 0.02, 0.5, -0.6});
    const auto final = original.state();
    original.undo();
    const auto cursor_state = original.state();

    std::stringstream stream;
    protagonist::write_checkpoint(stream, original);
    auto restored = protagonist::read_checkpoint(stream);
    require(restored.size() == 3 && restored.cursor() == 2 && restored.can_redo(),
            "mid-cursor checkpoint must preserve redo future");
    require(protagonist::max_abs_error(restored.state(), cursor_state) < 1e-12,
            "restored cursor state mismatch");
    restored.redo();
    require(protagonist::max_abs_error(restored.state(), final) < 1e-12,
            "restored redo result mismatch");
    restored.undo();
    restored.undo();
    restored.undo();
    require(protagonist::max_abs_error(restored.state(), initial) < 1e-9,
            "restored history must fully undo to origin");
}

void test_restore_then_continue() {
    protagonist::History history({0.01, 0.02, -0.03, 0.04});
    history.apply({0.1, 0.2, 0.3, 0.4});
    std::stringstream stream;
    protagonist::write_checkpoint(stream, history);
    auto restored = protagonist::read_checkpoint(stream);
    const protagonist::Params next{-0.2, 0.05, -0.1, 0.7};
    history.apply(next);
    restored.apply(next);
    require(protagonist::max_abs_error(history.state(), restored.state()) == 0.0,
            "restored engine must continue deterministically");
}

void expect_rejected(const std::string& data, const std::string& message) {
    std::stringstream stream(data);
    bool rejected = false;
    try { (void)protagonist::read_checkpoint(stream); }
    catch (const std::exception&) { rejected = true; }
    require(rejected, message);
}

void test_corrupt_and_unsupported_files_rejected() {
    expect_rejected("PROTAGONIST_RCS01_CHECKPOINT\n9\n0 0\n",
                    "unknown version must be rejected");
    expect_rejected("PROTAGONIST_RCS01_CHECKPOINT\n1\n0 1\n0 0 0 0\n",
                    "truncated checkpoint must be rejected");
    expect_rejected("PROTAGONIST_RCS01_CHECKPOINT\n1\n0 0\n0 0 0 0\n0 0 0 nan\n",
                    "non-finite state must be rejected");
    expect_rejected("PROTAGONIST_RCS01_CHECKPOINT\n1\n2 1\n0 0 0 0\n0 0 0 0\n",
                    "cursor beyond history size must be rejected");
}

void test_record_tampering_and_trailing_data_rejected() {
    protagonist::History history({0.1, 0.2, 0.3, 0.4});
    history.apply({0.1, -0.1, 0.2, -0.2});
    std::stringstream stream;
    protagonist::write_checkpoint(stream, history);
    std::string data = stream.str();
    const auto pos = data.find('\n', data.find('\n', data.find('\n', data.find('\n') + 1) + 1) + 1);
    (void)pos;
    const auto last = data.find_last_of('\n', data.size() - 2);
    require(last != std::string::npos, "test checkpoint layout");
    data.replace(last + 1, data.size() - last - 2, "999 999 999 999 999 999 999 999 999 999 999 999");
    expect_rejected(data, "tampered operation must be rejected");
    expect_rejected(stream.str() + "UNEXPECTED\n", "trailing data must be rejected");
}

} // namespace

int main() {
    try {
        test_roundtrip_mid_cursor_preserves_redo();
        test_restore_then_continue();
        test_corrupt_and_unsupported_files_rejected();
        test_record_tampering_and_trailing_data_rejected();
        std::cout << "PASS: 4 checkpoint test groups\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
