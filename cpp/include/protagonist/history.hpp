#pragma once

#include "protagonist/rcs01.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace protagonist {

class History {
public:
    struct Record {
        Params params;
        State before;
        State after;
    };

    explicit History(const State& initial_state)
        : initial_state_(initial_state), state_(initial_state) {
        validate(state_);
    }

    const State& initial_state() const noexcept { return initial_state_; }
    const State& state() const noexcept { return state_; }
    const std::vector<Record>& records() const noexcept { return records_; }
    std::size_t size() const noexcept { return records_.size(); }
    std::size_t cursor() const noexcept { return cursor_; }
    bool can_undo() const noexcept { return cursor_ > 0; }
    bool can_redo() const noexcept { return cursor_ < records_.size(); }

    const Record& record(std::size_t index) const {
        if (index >= records_.size()) throw std::out_of_range("history record index out of range");
        return records_[index];
    }

    // Recompute from the root using recorded parameter snapshots; does not mutate the cursor.
    State replay(std::size_t through_cursor) const {
        if (through_cursor > records_.size())
            throw std::out_of_range("replay cursor exceeds history size");
        State replayed = initial_state_;
        for (std::size_t i = 0; i < through_cursor; ++i)
            replayed = forward(replayed, records_[i].params);
        return replayed;
    }

    const State& apply(const Params& params) {
        validate(params);
        const State next = forward(state_, params);
        if (cursor_ < records_.size()) {
            records_.erase(records_.begin() + static_cast<std::ptrdiff_t>(cursor_), records_.end());
        }
        records_.push_back(Record{params, state_, next});
        state_ = next;
        ++cursor_;
        return state_;
    }

    const State& undo() {
        if (!can_undo()) throw std::out_of_range("history has no transition to undo");
        const Record& entry = records_[cursor_ - 1];
        // Timeline undo restores the recorded snapshot. Numerical inversion is tested separately.
        state_ = entry.before;
        --cursor_;
        return state_;
    }

    const State& redo() {
        if (!can_redo()) throw std::out_of_range("history has no transition to redo");
        const Record& entry = records_[cursor_];
        // Timeline redo restores the recorded snapshot; replay recomputation is a separate operation.
        state_ = entry.after;
        ++cursor_;
        return state_;
    }

    History fork() const {
        History child(initial_state_);
        child.records_.assign(records_.begin(),
                              records_.begin() + static_cast<std::ptrdiff_t>(cursor_));
        child.cursor_ = cursor_;
        child.state_ = state_;
        return child;
    }

    void reset(const State& initial_state) {
        validate(initial_state);
        initial_state_ = initial_state;
        state_ = initial_state;
        records_.clear();
        cursor_ = 0;
    }

    static History restore(const State& initial_state,
                           const std::vector<Record>& records,
                           std::size_t cursor,
                           const State& saved_state) {
        validate(initial_state);
        validate(saved_state);
        if (cursor > records.size()) throw std::invalid_argument("checkpoint cursor exceeds history size");

        constexpr double tolerance = 1e-10;
        State expected = initial_state;
        State expected_at_cursor = initial_state;
        for (std::size_t i = 0; i < records.size(); ++i) {
            const Record& entry = records[i];
            validate(entry.params);
            validate(entry.before);
            validate(entry.after);
            if (max_abs_error(expected, entry.before) > tolerance)
                throw std::invalid_argument("checkpoint history chain has a before-state mismatch");
            expected = forward(expected, entry.params);
            if (max_abs_error(expected, entry.after) > tolerance)
                throw std::invalid_argument("checkpoint history chain has an after-state mismatch");
            if (i + 1 == cursor) expected_at_cursor = expected;
        }
        if (cursor == 0) expected_at_cursor = initial_state;
        if (max_abs_error(expected_at_cursor, saved_state) > tolerance)
            throw std::invalid_argument("checkpoint current state does not match its cursor");

        History restored(initial_state);
        restored.records_ = records;
        restored.cursor_ = cursor;
        restored.state_ = saved_state;
        return restored;
    }

private:
    State initial_state_;
    State state_;
    std::vector<Record> records_;
    std::size_t cursor_{0};
};

} // namespace protagonist
