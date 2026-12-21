#pragma once
#include "protagonist/module.hpp"
#include "protagonist/rcs01.hpp"
#include "protagonist/rcs02.hpp"
#include <array>
#include <memory>

namespace protagonist {
inline DynamicState to_dynamic_state(const State& s){return {s[0],s[1],s[2],s[3]};}
inline State from_dynamic_state(const DynamicState& s){if(s.size()!=4)throw std::invalid_argument("RCS module requires four state coordinates");return {s[0],s[1],s[2],s[3]};}
inline Params from_dynamic_params(const DynamicParameters& p){if(p.size()!=4)throw std::invalid_argument("RCS module requires K,L,alpha,beta");return {p[0],p[1],p[2],p[3]};}
inline FunctionModule make_rcs01_module(){
 ModuleContract c{"RCS-01","1.0",4,4,true,true,false,"",{"x","y","z","w"},{"K","L","alpha","beta"}};
 return FunctionModule(c,[](const DynamicState&s,const DynamicParameters&p){return to_dynamic_state(forward(from_dynamic_state(s),from_dynamic_params(p)));},[](const DynamicState&s,const DynamicParameters&p){return to_dynamic_state(inverse(from_dynamic_state(s),from_dynamic_params(p)));});
}
inline FunctionModule make_rcs02_module(){
 ModuleContract c{"RCS-02","1.0",4,4,true,true,true,"canonical-x-z-y-w-v1",{"x","y","z","w"},{"K","L","alpha","beta"}};
 return FunctionModule(c,[](const DynamicState&s,const DynamicParameters&p){return to_dynamic_state(rcs02_forward(from_dynamic_state(s),from_dynamic_params(p)));},[](const DynamicState&s,const DynamicParameters&p){return to_dynamic_state(rcs02_inverse(from_dynamic_state(s),from_dynamic_params(p)));});
}
} // namespace protagonist
