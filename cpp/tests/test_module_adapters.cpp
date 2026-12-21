#include "protagonist/module_adapters.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
int main(){using namespace protagonist;auto a=make_rcs01_module();auto b=make_rcs02_module();DynamicParameters p{0.2,-0.3,0.4,-0.5};ModuleChain chain({{&a,p},{&b,p}});DynamicState x{0.1,0.2,0.3,0.4};auto y=chain.forward(x);auto z=chain.inverse(y);for(std::size_t i=0;i<4;++i)if(std::abs(x[i]-z[i])>2e-12)throw std::runtime_error("RCS-01/RCS-02 composed adapter inverse");bool accepted=true;try{ModuleChain compatible({{&b,p},{&b,p}});}catch(const std::invalid_argument&){accepted=false;}if(!accepted)throw std::runtime_error("matching symplectic structures should compose");
 ModuleContract other_contract{"other-symplectic","1.0",4,0,true,true,true,"different-J",{"x","y","z","w"},{}};
 FunctionModule other(other_contract,[](const DynamicState&s,const DynamicParameters&){return s;},[](const DynamicState&s,const DynamicParameters&){return s;});
 bool incompatible=false;try{ModuleChain bad({{&b,p},{&other,{}}});}catch(const std::invalid_argument&){incompatible=true;}if(!incompatible)throw std::runtime_error("different canonical structures must be rejected");std::cout<<"PASS: RCS adapters and module chain\n";}
