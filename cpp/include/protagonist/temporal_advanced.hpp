#pragma once

#include "protagonist/temporal_engine.hpp"

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace protagonist {

// Pure scheduler: a snapshot is a function of (seed, boundary), never call order.
class DeterministicScheduler {
public:
    explicit DeterministicScheduler(std::uint64_t seed = 1) : seed_(seed) {}
    std::uint64_t seed() const noexcept { return seed_; }

    Params at(std::int64_t boundary) const {
        // Integer mixing is specified independently from the floating-point map.
        std::uint64_t x = seed_ ^ static_cast<std::uint64_t>(boundary);
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30U)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27U)) * 0x94d049bb133111ebULL;
        x ^= x >> 31U;
        const double u = static_cast<double>(x >> 11U) * (1.0 / 9007199254740992.0);
        const double v = static_cast<double>((x * 0x9e3779b97f4a7c15ULL) >> 11U) *
                         (1.0 / 9007199254740992.0);
        const double t = static_cast<double>(boundary);
        Params p{0.5 * (2.0*u-1.0), 0.5 * (2.0*v-1.0),
                 0.75 * std::sin(t*0.013 + u*6.283185307179586),
                 0.75 * std::cos(t*0.017 + v*6.283185307179586)};
        validate(p);
        return p;
    }
private:
    std::uint64_t seed_;
};

inline std::string serialize_parameter_timeline(const ParameterTimeline& timeline,
                                                 std::int64_t time_origin = 0) {
    std::ostringstream out;
    out << "PROTAGONIST_PARAMETER_TIMELINE\n1\n" << time_origin << '\n'
        << timeline.size() << '\n' << std::setprecision(std::numeric_limits<double>::max_digits10);
    if (!timeline.empty()) {
        for (auto b = timeline.first_boundary();;) {
            if (timeline.contains(b)) {
                const auto& p = timeline.at(b);
                out << b << ' ' << p.K << ' ' << p.L << ' ' << p.alpha << ' ' << p.beta << '\n';
            }
            if (b == timeline.last_boundary()) break;
            if (b == std::numeric_limits<std::int64_t>::max()) break;
            ++b;
        }
    }
    return out.str();
}

struct LoadedParameterTimeline {
    ParameterTimeline timeline;
    std::int64_t time_origin{};
};

inline LoadedParameterTimeline deserialize_parameter_timeline(const std::string& data) {
    std::istringstream in(data);
    std::string magic;
    int version = 0;
    std::int64_t origin = 0;
    std::size_t count = 0;
    if (!(in >> magic) || magic != "PROTAGONIST_PARAMETER_TIMELINE")
        throw std::runtime_error("invalid parameter timeline magic");
    if (!(in >> version) || version != 1) throw std::runtime_error("unsupported parameter timeline version");
    if (!(in >> origin >> count) || count > 1000000U)
        throw std::runtime_error("invalid parameter timeline header or excessive entry count");
    ParameterTimeline timeline;
    for (std::size_t i=0; i<count; ++i) {
        std::int64_t boundary{};
        Params p{};
        if (!(in >> boundary >> p.K >> p.L >> p.alpha >> p.beta))
            throw std::runtime_error("truncated parameter timeline entry");
        if (timeline.contains(boundary)) throw std::runtime_error("duplicate parameter boundary");
        validate(p);
        timeline.set(boundary,p);
    }
    std::string trailing;
    if (in >> trailing) throw std::runtime_error("unexpected trailing parameter timeline data");
    return {std::move(timeline),origin};
}

struct TemporalBranch {
    std::string id;
    std::string parent_id;
    State anchor_state{};
    std::int64_t anchor_time{};
    ParameterTimeline parameters;
};

class TemporalBranchGraph {
public:
    void create_root(std::string id, const State& state, std::int64_t time,
                     ParameterTimeline parameters) {
        if (id.empty() || branches_.count(id)) throw std::invalid_argument("branch id must be unique and non-empty");
        validate(state);
        branches_.emplace(id, TemporalBranch{id,"",state,time,std::move(parameters)});
    }

    void fork(std::string child_id, const std::string& parent_id,
              const State& anchor_state, std::int64_t anchor_time) {
        if (child_id.empty() || branches_.count(child_id)) throw std::invalid_argument("branch id must be unique and non-empty");
        const auto& parent = at(parent_id);
        validate(anchor_state);
        branches_.emplace(child_id, TemporalBranch{child_id,parent_id,anchor_state,anchor_time,parent.parameters});
    }

    TemporalBranch& at(const std::string& id) {
        auto it=branches_.find(id); if(it==branches_.end()) throw std::out_of_range("unknown temporal branch");
        return it->second;
    }
    const TemporalBranch& at(const std::string& id) const {
        auto it=branches_.find(id); if(it==branches_.end()) throw std::out_of_range("unknown temporal branch");
        return it->second;
    }
    std::size_t size() const noexcept { return branches_.size(); }

    State state_at(const std::string& id, std::int64_t target_time) const {
        const auto& branch=at(id);
        State s=branch.anchor_state;
        std::int64_t t=branch.anchor_time;
        while(t<target_time) {
            s=forward(s,branch.parameters.at(t));
            if(t==std::numeric_limits<std::int64_t>::max()) throw std::overflow_error("time overflow");
            ++t;
        }
        while(t>target_time) {
            if(t==std::numeric_limits<std::int64_t>::min()) throw std::overflow_error("time underflow");
            s=inverse(s,branch.parameters.at(t-1));
            --t;
        }
        return s;
    }

    void set_parameter_and_recompute(const std::string& id, std::int64_t boundary,
                                     const Params& params, std::int64_t target_time) {
        auto& branch=at(id);
        branch.parameters.set(boundary,params);
        // Recompute is explicit and returns no cached future state: callers ask state_at().
        (void)target_time;
    }
private:
    std::map<std::string,TemporalBranch> branches_;
};

} // namespace protagonist
