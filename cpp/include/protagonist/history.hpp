#pragma once

#include "protagonist/rcs01.hpp"

#include <cstddef>
#include <vector>

namespace protagonist {

// In-memory deterministic history for RCS-01.
// Each transition owns the exact parameter snapshot used to create it.
// Appending after undo discards the abandoned future; fork() preserves a
// separate copy of the current prefix.
class History {
public:
    struct Record {
        Params params;
        State before;
        State after;
    };

    explicit History(const State& initial_state) : state_(initial_state) {
        validate(state_);
    }

    const State& state() const noexcept { return state_; }
    std::size_t size() const noexcept { return records_.size(); }
    std::size_t cursor() const noexcept { return cursor_; }
    bool can_undo() const noexcept { return cursor_ > 0; }
    bool can_redo() const noexcept { return cursor_ < records_.size(); }

    const Record& record(std::size_t index) const {
        if (index >= records_.size()) {
            throw std::out_of_range("history record index out of range");
        }
        return records_[index];
    }

    const State& apply(const Params& params) {
        validate(params);
        const State next = forward(state_, params);
        if (cursor_ < records_.size()) {
            records_.erase(records_.begin() + static_cast<std::ptrdiff_t>(cursor_),
                           records_.end());
        }
        records_.push_back(Record{params, state_, next});
        state_ = next;
        ++cursor_;
        return state_;
    }

    const State& undo() {
        if (!can_undo()) {
            throw std::out_of_range("history has no transition to undo");
        }
        const Record& entry = records_[cursor_ - 1];
        state_ = inverse(state_, entry.params);
        --cursor_;
        return state_;
    }

    const State& redo() {
        if (!can_redo()) {
            throw std::out_of_range("history has no transition to redo");
        }
        const Record& entry = records_[cursor_];
        state_ = forward(state_, entry.params);
        ++cursor_;
        return state_;
    }

    History fork() const {
        History child(state_);
        child.records_.assign(records_.begin(),
                              records_.begin() + static_cast<std::ptrdiff_t>(cursor_));
        child.cursor_ = cursor_;
        return child;
    }

    void reset(const State& initial_state) {
        validate(initial_state);
        state_ = initial_state;
        records_.clear();
        cursor_ = 0;
    }

private:
    State state_;
    std::vector<Record> records_;
    std::size_t cursor_{0};
};

} // namespace protagonist
