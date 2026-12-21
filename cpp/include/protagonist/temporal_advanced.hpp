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
    for (const auto& entry : timeline.entries()) {
        const auto& p = entry.second;
        out << entry.first << ' ' << p.K << ' ' << p.L << ' ' << p.alpha << ' ' << p.beta << '\n';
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
        const State expected_anchor=state_at(parent_id,anchor_time);
        if (max_abs_error(expected_anchor,anchor_state)>1e-9)
            throw std::invalid_argument("branch anchor must match the parent trajectory at anchor_time");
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

    std::vector<State> recompute_interval(const std::string& id, std::int64_t from_time,
                                         std::int64_t to_time) const {
        const auto& branch=at(id);
        State s=branch.anchor_state;
        std::int64_t t=branch.anchor_time;
        std::vector<State> result;
        const auto distance = [](std::int64_t a, std::int64_t b) {
            return a > b ? static_cast<std::uint64_t>(a) - static_cast<std::uint64_t>(b) :
                           static_cast<std::uint64_t>(b) - static_cast<std::uint64_t>(a);
        };
        const auto anchor_to_start=distance(branch.anchor_time,from_time);
        const auto interval_length=distance(from_time,to_time);
        if (anchor_to_start>1000000ULL || interval_length>1000000ULL-anchor_to_start)
            throw std::length_error("total recompute path exceeds one million steps");
        while(t<from_time) { s=forward(s,branch.parameters.at(t)); ++t; }
        while(t>from_time) { s=inverse(s,branch.parameters.at(t-1)); --t; }
        result.push_back(s);
        while(t<to_time) { s=forward(s,branch.parameters.at(t)); ++t; result.push_back(s); }
        while(t>to_time) { s=inverse(s,branch.parameters.at(t-1)); --t; result.push_back(s); }
        return result;
    }

    State state_at(const std::string& id, std::int64_t target_time) const {
        const auto& branch=at(id);
        return recompute_interval(id,branch.anchor_time,target_time).back();
    }

    State set_parameter_and_recompute(const std::string& id, std::int64_t boundary,
                                      const Params& params, std::int64_t target_time) {
        auto& current=at(id);
        if (boundary<current.anchor_time)
            throw std::invalid_argument("cannot edit a boundary before the branch anchor; fork from an earlier known state");
        TemporalBranchGraph trial=*this;
        trial.at(id).parameters.set(boundary,params);
        const State result=trial.state_at(id,target_time);
        at(id).parameters.set(boundary,params);
        return result;
    }

    std::string serialize() const {
        std::ostringstream out;
        out << "PROTAGONIST_TEMPORAL_BRANCH_GRAPH\n1\n" << branches_.size() << '\n'
            << std::setprecision(std::numeric_limits<double>::max_digits10);
        std::vector<const TemporalBranch*> pending;
        std::vector<const TemporalBranch*> ordered;
        for (const auto& item : branches_) pending.push_back(&item.second);
        while (!pending.empty()) {
            bool progressed=false;
            for (auto it=pending.begin(); it!=pending.end();) {
                const auto* b=*it;
                bool parent_ready=b->parent_id.empty();
                for (const auto* ready : ordered) if (ready->id==b->parent_id) parent_ready=true;
                if (parent_ready) { ordered.push_back(b); it=pending.erase(it); progressed=true; }
                else ++it;
            }
            if (!progressed) throw std::logic_error("branch graph contains unresolved ancestry");
        }
        for (const auto* b : ordered) {
            out << std::quoted(b->id) << ' ' << std::quoted(b->parent_id) << ' ' << b->anchor_time;
            for (double v : b->anchor_state) out << ' ' << v;
            out << ' ' << b->parameters.size() << '\n';
            for (const auto& entry : b->parameters.entries()) {
                const auto& p=entry.second;
                out << entry.first << ' ' << p.K << ' ' << p.L << ' ' << p.alpha << ' ' << p.beta << '\n';
            }
        }
        return out.str();
    }

    static TemporalBranchGraph deserialize(const std::string& data) {
        std::istringstream in(data);
        std::string magic; int version=0; std::size_t count=0;
        if (!(in>>magic) || magic!="PROTAGONIST_TEMPORAL_BRANCH_GRAPH") throw std::runtime_error("invalid branch graph magic");
        if (!(in>>version) || version!=1) throw std::runtime_error("unsupported branch graph version");
        if (!(in>>count) || count>100000U) throw std::runtime_error("invalid branch graph count");
        TemporalBranchGraph graph;
        for(std::size_t i=0;i<count;++i) {
            std::string id,parent; std::int64_t time{}; State state{}; std::size_t n=0;
            if (!(in>>std::quoted(id)>>std::quoted(parent)>>time>>state[0]>>state[1]>>state[2]>>state[3]>>n) || n>1000000U)
                throw std::runtime_error("malformed branch graph record");
            validate(state);
            ParameterTimeline timeline;
            for(std::size_t j=0;j<n;++j) {
                std::int64_t boundary{}; Params p{};
                if(!(in>>boundary>>p.K>>p.L>>p.alpha>>p.beta)) throw std::runtime_error("truncated branch parameter data");
                if(timeline.contains(boundary)) throw std::runtime_error("duplicate branch parameter boundary");
                timeline.set(boundary,p);
            }
            if(parent.empty()) graph.create_root(id,state,time,std::move(timeline));
            else {
                (void)graph.at(parent);
                if (graph.branches_.count(id)) throw std::runtime_error("duplicate branch id");
                graph.branches_.emplace(id,TemporalBranch{id,parent,state,time,std::move(timeline)});
            }
        }
        std::string trailing; if(in>>trailing) throw std::runtime_error("unexpected trailing branch graph data");
        return graph;
    }
private:
    std::map<std::string,TemporalBranch> branches_;
};

} // namespace protagonist
