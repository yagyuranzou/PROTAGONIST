#include "protagonist/module.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
int main(){
 using namespace protagonist;
 ModuleContract c1{"shift","1.0",2,1,true,false,false,"",{}, {}};
 FunctionModule a(c1,[](const DynamicState&s,const DynamicParameters&p){return DynamicState{s[0]+p[0],s[1]};},[](const DynamicState&s,const DynamicParameters&p){return DynamicState{s[0]-p[0],s[1]};});
 ModuleContract c2{"swap","1.0",2,0,true,false,false,"",{}, {}};
 FunctionModule b(c2,[](const DynamicState&s,const DynamicParameters&){return DynamicState{s[1],s[0]};},[](const DynamicState&s,const DynamicParameters&){return DynamicState{s[1],s[0]};});
 ModuleChain chain({{&a,{2.0}},{&b,{}}});
 const DynamicState x{1.0,3.0}; const auto y=chain.forward(x); const auto z=chain.inverse(y);
 if(std::abs(z[0]-x[0])>1e-12 || std::abs(z[1]-x[1])>1e-12) throw std::runtime_error("module chain inverse order");
 bool rejected=false; try { ModuleChain bad({{&a,{}}}); } catch(const std::invalid_argument&){rejected=true;} if(!rejected) throw std::runtime_error("parameter schema validation");
 std::cout<<"PASS: generic module contract and composition\n";
}
