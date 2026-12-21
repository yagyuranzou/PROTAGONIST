#pragma once

#include "protagonist/history.hpp"

#include <cmath>
#include <iomanip>
#include <istream>
#include <limits>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace protagonist {
namespace checkpoint_detail {

inline std::string token(std::istream& input, const char* field) {
    std::string value;
    if (!(input >> value)) throw std::runtime_error(std::string("checkpoint truncated while reading ") + field);
    return value;
}

inline double number(std::istream& input, const char* field) {
    const std::string value = token(input, field);
    std::size_t used = 0;
    double parsed = 0.0;
    try { parsed = std::stod(value, &used); }
    catch (...) { throw std::runtime_error(std::string("invalid numeric field: ") + field); }
    if (used != value.size() || !std::isfinite(parsed))
        throw std::runtime_error(std::string("invalid finite numeric field: ") + field);
    return parsed;
}

inline std::size_t count(std::istream& input, const char* field) {
    const std::string value = token(input, field);
    std::size_t used = 0;
    unsigned long long parsed = 0;
    try { parsed = std::stoull(value, &used); }
    catch (...) { throw std::runtime_error(std::string("invalid integer field: ") + field); }
    if (used != value.size() || parsed > 1000000ULL ||
        parsed > static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max()))
        throw std::runtime_error(std::string("out-of-range integer field: ") + field);
    return static_cast<std::size_t>(parsed);
}

inline State read_state(std::istream& input, const char* field) {
    State value{};
    for (double& item : value) item = number(input, field);
    return value;
}

inline Params read_params(std::istream& input) {
    return Params{number(input, "K"), number(input, "L"),
                  number(input, "alpha"), number(input, "beta")};
}

} // namespace checkpoint_detail

// Stable, dependency-free text format. Values use max_digits10 for round-trip
// double serialization. Import validates the entire history before returning.
inline void write_checkpoint(std::ostream& output, const History& history) {
    output << "PROTAGONIST_RCS01_CHECKPOINT\n1\n"
           << history.cursor() << ' ' << history.size() << '\n'
           << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (double value : history.initial_state()) output << value << ' ';
    output << '\n';
    for (double value : history.state()) output << value << ' ';
    output << '\n';
    for (const auto& entry : history.records()) {
        output << entry.params.K << ' ' << entry.params.L << ' '
               << entry.params.alpha << ' ' << entry.params.beta << ' ';
        for (double value : entry.before) output << value << ' ';
        for (double value : entry.after) output << value << ' ';
        output << '\n';
    }
    if (!output) throw std::runtime_error("failed to write checkpoint");
}

inline History read_checkpoint(std::istream& input) {
    using namespace checkpoint_detail;
    if (token(input, "magic") != "PROTAGONIST_RCS01_CHECKPOINT")
        throw std::runtime_error("checkpoint magic mismatch");
    if (token(input, "version") != "1")
        throw std::runtime_error("unsupported checkpoint version");
    const std::size_t cursor = count(input, "cursor");
    const std::size_t size = count(input, "history size");
    if (cursor > size) throw std::runtime_error("checkpoint cursor exceeds history size");
    const State initial = read_state(input, "initial state");
    const State current = read_state(input, "current state");
    std::vector<History::Record> records;
    records.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        const Params params = read_params(input);
        const State before = read_state(input, "record before-state");
        const State after = read_state(input, "record after-state");
        records.push_back(History::Record{params, before, after});
    }
    std::string extra;
    if (input >> extra) throw std::runtime_error("checkpoint contains trailing data");
    return History::restore(initial, records, cursor, current);
}

} // namespace protagonist
