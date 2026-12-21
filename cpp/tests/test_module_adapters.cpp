#include "protagonist/module_adapters.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
int main(){using namespace protagonist;auto a=make_rcs01_module();auto b=make_rcs02_module();DynamicParameters p{0.2,-0.3,0.4,-0.5};ModuleChain chain({{&a,p},{&b,p}});DynamicState x{0.1,0.2,0.3,0.4};auto y=chain.forward(x);auto z=chain.inverse(y);for(std::size_t i=0;i<4;++i)if(std::abs(x[i]-z[i])>2e-12)throw std::runtime_error("RCS-01/RCS-02 composed adapter inverse");bool mismatch=false;try{ModuleChain bad({{&b,p},{&a,p}});}catch(const std::invalid_argument&){mismatch=true;}if(!mismatch)throw std::runtime_error("symplectic structure mismatch should be rejected when adjacent symplectic claims conflict");std::cout<<"PASS: RCS adapters and module chain\n";}
