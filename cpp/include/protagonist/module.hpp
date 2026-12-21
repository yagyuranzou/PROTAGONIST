#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace protagonist {
using DynamicState = std::vector<double>;
using DynamicParameters = std::vector<double>;

struct ModuleContract {
    std::string module_id;
    std::string version;
    std::size_t state_dimension{};
    std::size_t parameter_dimension{};
    bool bijective{};
    bool volume_preserving{};
    bool symplectic{};
    std::string symplectic_structure_id;
    std::vector<std::string> state_coordinate_names;
    std::vector<std::string> parameter_names;
};

class ReversibleModule {
public:
    virtual ~ReversibleModule() = default;
    virtual const ModuleContract& contract() const noexcept = 0;
    virtual DynamicState forward(const DynamicState&, const DynamicParameters&) const = 0;
    virtual DynamicState inverse(const DynamicState&, const DynamicParameters&) const = 0;
};

class FunctionModule final : public ReversibleModule {
public:
    using Map = std::function<DynamicState(const DynamicState&, const DynamicParameters&)>;
    FunctionModule(ModuleContract c, Map f, Map i) : contract_(std::move(c)), forward_(std::move(f)), inverse_(std::move(i)) {
        if (contract_.module_id.empty() || contract_.version.empty() || contract_.state_dimension==0 || !contract_.bijective || !forward_ || !inverse_)
            throw std::invalid_argument("invalid reversible module contract");
        if (contract_.symplectic && (!contract_.volume_preserving || contract_.state_dimension % 2 != 0))
            throw std::invalid_argument("symplectic module must be even-dimensional and volume-preserving");
        if (!contract_.state_coordinate_names.empty() && contract_.state_coordinate_names.size()!=contract_.state_dimension)
            throw std::invalid_argument("state coordinate schema dimension mismatch");
        if (!contract_.parameter_names.empty() && contract_.parameter_names.size()!=contract_.parameter_dimension)
            throw std::invalid_argument("parameter schema dimension mismatch");
        if (contract_.symplectic && contract_.symplectic_structure_id.empty())
            throw std::invalid_argument("symplectic module requires a structure identifier");
    }
    const ModuleContract& contract() const noexcept override { return contract_; }
    DynamicState forward(const DynamicState& s,const DynamicParameters& p) const override { validate(s,p); auto out=forward_(s,p); validate_state(out); return out; }
    DynamicState inverse(const DynamicState& s,const DynamicParameters& p) const override { validate(s,p); auto out=inverse_(s,p); validate_state(out); return out; }
private:
    void validate_state(const DynamicState& s) const { if(s.size()!=contract_.state_dimension) throw std::invalid_argument("module returned wrong state dimension"); for(double v:s) if(!std::isfinite(v)) throw std::invalid_argument("module returned non-finite state"); }
    void validate(const DynamicState& s,const DynamicParameters& p) const { validate_state(s); if(p.size()!=contract_.parameter_dimension) throw std::invalid_argument("module parameter dimension mismatch"); for(double v:p) if(!std::isfinite(v)) throw std::invalid_argument("module parameters must be finite"); }
    ModuleContract contract_; Map forward_; Map inverse_;
};

struct BoundModule { const ReversibleModule* module{}; DynamicParameters parameters; };

class ModuleChain {
public:
    explicit ModuleChain(std::vector<BoundModule> modules) : modules_(std::move(modules)) { validate_chain(); }
    DynamicState forward(DynamicState state) const { for(const auto& b:modules_) state=b.module->forward(state,b.parameters); return state; }
    DynamicState inverse(DynamicState state) const { for(auto it=modules_.rbegin();it!=modules_.rend();++it) state=it->module->inverse(state,it->parameters); return state; }
    const std::vector<BoundModule>& modules() const noexcept { return modules_; }
private:
    void validate_chain() const {
        if(modules_.empty()) throw std::invalid_argument("module chain cannot be empty");
        const ModuleContract* previous=nullptr;
        for(const auto& b:modules_) {
            if(!b.module) throw std::invalid_argument("null module in chain");
            const auto& c=b.module->contract();
            if(!c.bijective) throw std::invalid_argument("non-bijective module cannot enter reversible chain");
            if(b.parameters.size()!=c.parameter_dimension) throw std::invalid_argument("module parameter dimension mismatch");
            if(previous && previous->state_dimension!=c.state_dimension) throw std::invalid_argument("adjacent module state dimensions do not match");
            if(previous && !previous->state_coordinate_names.empty() && !c.state_coordinate_names.empty() && previous->state_coordinate_names!=c.state_coordinate_names) throw std::invalid_argument("adjacent module coordinate schemas do not match");
            if(previous && previous->symplectic && c.symplectic && previous->symplectic_structure_id!=c.symplectic_structure_id)
                throw std::invalid_argument("incompatible symplectic structures in module chain");
            previous=&c;
        }
    }
    std::vector<BoundModule> modules_;
};
} // namespace protagonist
