#pragma once
#include "protagonist/post_production.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace protagonist::post {

enum class MergeMode : std::uint8_t { None=0, Add=1, Multiply=2, Average=3 };

struct RoutingNode {
    std::string id;
    std::string processor_id;
    std::string processor_version;
    std::vector<std::string> inputs; // source-lane IDs or upstream node IDs
    MergeMode merge{MergeMode::None};
    std::string output_lane_id;
    std::string output_target;
    Interpolation output_interpolation{Interpolation::Linear};
    std::function<double(double)> transform;
};

using LaneSources = std::unordered_map<std::string, AutomationLane>;
using RoutingOutputs = std::map<std::string, AutomationLane>;

class ModulationRoutingGraph {
public:
    explicit ModulationRoutingGraph(std::vector<RoutingNode> nodes) : nodes_(std::move(nodes)) { validate(); }

    RoutingOutputs render_offline(const LaneSources& sources) const {
        for (const auto& item : sources) {
            validate_lane(item.second);
            if (item.first!=item.second.id) throw std::invalid_argument("source map key must match automation lane id");
        }
        RoutingOutputs outputs;
        std::unordered_map<std::string, const RoutingNode*> by_id;
        for (const auto& node : nodes_) by_id.emplace(node.id, &node);
        for (const auto& item : sources)
            if (by_id.count(item.first)) throw std::invalid_argument("source lane ID collides with routing node ID");
        for (const auto& node : nodes_)
            for (const auto& item : sources)
                if (node.output_lane_id==item.first) throw std::invalid_argument("routing output lane ID collides with source lane ID");
        std::set<std::string> pending;
        for (const auto& node : nodes_) pending.insert(node.id);
        while (!pending.empty()) {
            bool progressed=false;
            for (auto it=pending.begin(); it!=pending.end();) {
                const auto& node=*by_id.at(*it);
                bool ready=true;
                for (const auto& input : node.inputs)
                    if (by_id.count(input) && outputs.count(input)==0) { ready=false; break; }
                if (!ready) { ++it; continue; }
                std::vector<AutomationLane> inputs;
                inputs.reserve(node.inputs.size());
                for (const auto& input : node.inputs) {
                    auto produced=outputs.find(input);
                    if (produced!=outputs.end()) inputs.push_back(produced->second);
                    else {
                        auto source=sources.find(input);
                        if (source==sources.end()) throw std::invalid_argument("routing source lane not found: "+input);
                        inputs.push_back(source->second);
                    }
                }
                AutomationLane merged=merge(inputs,node.merge);
                AutomationLane output;
                output.id=node.output_lane_id;
                output.target=node.output_target;
                output.interpolation=node.output_interpolation;
                output.points.reserve(merged.points.size());
                for (const auto& point : merged.points) {
                    const double value=node.transform(point.value);
                    if (!std::isfinite(value)) throw std::runtime_error("routing processor produced non-finite automation");
                    output.points.push_back({point.tick,value});
                }
                validate_lane(output);
                outputs.emplace(node.id,std::move(output));
                it=pending.erase(it);
                progressed=true;
            }
            if (!progressed) throw std::logic_error("routing graph has unresolved dependency or cycle");
        }
        return outputs;
    }

    const std::vector<RoutingNode>& nodes() const noexcept { return nodes_; }

private:
    static void validate_lane(const AutomationLane& lane) {
        if (lane.id.empty() || lane.target.empty()) throw std::invalid_argument("routing lane requires id and target");
        if (lane.interpolation!=Interpolation::Step && lane.interpolation!=Interpolation::Linear)
            throw std::invalid_argument("unknown routing interpolation");
        for (std::size_t i=0;i<lane.points.size();++i) {
            if (!std::isfinite(lane.points[i].value)) throw std::invalid_argument("routing lane value must be finite");
            if (i && lane.points[i].tick<=lane.points[i-1].tick)
                throw std::invalid_argument("routing lane ticks must be strictly increasing");
        }
    }

    static AutomationLane merge(const std::vector<AutomationLane>& lanes, MergeMode mode) {
        if (lanes.empty()) throw std::invalid_argument("routing node has no input lanes");
        if (lanes.size()==1) {
            if (mode!=MergeMode::None) throw std::invalid_argument("merge mode requires at least two input lanes");
            return lanes.front();
        }
        if (mode==MergeMode::None) throw std::invalid_argument("multiple inputs require an explicit merge mode");
        if (mode!=MergeMode::Add && mode!=MergeMode::Multiply && mode!=MergeMode::Average)
            throw std::invalid_argument("unknown routing merge mode");
        const auto& first=lanes.front();
        for (const auto& lane:lanes) {
            validate_lane(lane);
            if (lane.target!=first.target || lane.interpolation!=first.interpolation ||
                lane.points.size()!=first.points.size())
                throw std::invalid_argument("parallel lanes require matching target, interpolation and point count");
            for (std::size_t i=0;i<first.points.size();++i)
                if (lane.points[i].tick!=first.points[i].tick)
                    throw std::invalid_argument("parallel lanes require exact matching timeline ticks");
        }
        AutomationLane result=first;
        result.id="__merged__";
        for (std::size_t i=0;i<result.points.size();++i) {
            double value=mode==MergeMode::Multiply?1.0:0.0;
            for (const auto& lane:lanes) {
                if (mode==MergeMode::Multiply) value*=lane.points[i].value;
                else value+=lane.points[i].value;
            }
            if (mode==MergeMode::Average) value/=static_cast<double>(lanes.size());
            if (!std::isfinite(value)) throw std::runtime_error("routing merge produced non-finite value");
            result.points[i].value=value;
        }
        return result;
    }

    void validate() const {
        std::set<std::string> ids, outputs;
        for (const auto& node:nodes_) {
            if (node.id.empty() || node.processor_id.empty() || node.processor_version.empty() ||
                node.output_lane_id.empty() || node.output_target.empty() || !node.transform || node.inputs.empty())
                throw std::invalid_argument("routing node is missing identity, input or processor");
            if (!ids.insert(node.id).second) throw std::invalid_argument("duplicate routing node id");
            if (!outputs.insert(node.output_lane_id).second) throw std::invalid_argument("duplicate routing output lane id");
            if (node.merge!=MergeMode::None && node.merge!=MergeMode::Add &&
                node.merge!=MergeMode::Multiply && node.merge!=MergeMode::Average)
                throw std::invalid_argument("unknown routing merge mode");
            if (node.inputs.size()>1 && node.merge==MergeMode::None)
                throw std::invalid_argument("multiple routing inputs require an explicit merge mode");
            if (node.inputs.size()==1 && node.merge!=MergeMode::None)
                throw std::invalid_argument("merge mode requires multiple routing inputs");
        }
        for (const auto& node:nodes_)
            for (const auto& input:node.inputs)
                if (ids.count(input) && input==node.id) throw std::invalid_argument("routing node cannot depend on itself");
        // A cycle is detected at render time as well, but reject cycles independent of source availability.
        std::unordered_map<std::string,std::vector<std::string>> deps;
        for (const auto& node:nodes_)
            for (const auto& input:node.inputs) if(ids.count(input)) deps[node.id].push_back(input);
        std::set<std::string> visiting,done;
        std::function<void(const std::string&)> visit=[&](const std::string& id){
            if(visiting.count(id)) throw std::invalid_argument("routing graph contains a cycle");
            if(done.count(id)) return;
            visiting.insert(id);
            for(const auto& dep:deps[id]) visit(dep);
            visiting.erase(id);done.insert(id);
        };
        for(const auto& node:nodes_) visit(node.id);
    }
    std::vector<RoutingNode> nodes_;
};

} // namespace protagonist::post
