#include "protagonist/temporal.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
namespace {
void require(bool ok,const std::string& msg){if(!ok)throw std::runtime_error(msg);}
void test_constant_parameter_traversal(){
 const protagonist::State initial{0.12,-0.07,0.03,0.09};
 const protagonist::Params p{0.31,-0.22,0.17,-0.13};
 protagonist::TemporalState timeline(initial,-4); const auto origin=timeline.state();
 for(int i=0;i<25;++i) timeline.step(protagonist::TemporalDirection::TowardFuture,p);
 require(timeline.time()==21,"future traversal time index");
 for(int i=0;i<25;++i) timeline.step(protagonist::TemporalDirection::TowardPast,p);
 require(timeline.time()==-4,"past traversal time index");
 require(protagonist::max_abs_error(timeline.state(),origin)<2e-12,"constant-parameter round trip");
}
void test_varying_boundary_parameters(){
 const protagonist::State initial{0.001,-0.002,0.003,-0.004};
 std::vector<protagonist::Params> schedule; auto expected=initial;
 for(int i=0;i<300;++i){const double t=static_cast<double>(i);
  protagonist::Params p{0.012*std::sin(t*0.07),0.009*std::cos(t*0.05),
   0.2*std::sin(t*0.03),0.18*std::cos(t*0.04)};
  schedule.push_back(p); expected=protagonist::forward(expected,p);
 }
 protagonist::TemporalState timeline(initial);
 for(const auto& p:schedule) timeline.step(protagonist::TemporalDirection::TowardFuture,p);
 require(timeline.time()==300,"time-varying future time index");
 require(protagonist::max_abs_error(timeline.state(),expected)<1e-12,"forward schedule mismatch");
 for(auto it=schedule.rbegin();it!=schedule.rend();++it)
  timeline.step(protagonist::TemporalDirection::TowardPast,*it);
 require(timeline.time()==0,"time-varying past time index");
 require(protagonist::max_abs_error(timeline.state(),initial)<1e-9,"reverse must use matching boundary snapshots");
}
void test_direction_switching(){
 const protagonist::Params a{0.1,-0.05,0.2,-0.1},b{-0.03,0.08,-0.15,0.12};
 protagonist::TemporalState timeline({0.2,0.1,-0.1,0.05},10); const auto start=timeline.state();
 timeline.step(protagonist::TemporalDirection::TowardFuture,a);
 timeline.step(protagonist::TemporalDirection::TowardFuture,b);
 timeline.step(protagonist::TemporalDirection::TowardPast,b);
 timeline.step(protagonist::TemporalDirection::TowardPast,a);
 require(timeline.time()==10,"direction can change at an intermediate state");
 require(protagonist::max_abs_error(timeline.state(),start)<1e-12,"direction-switching round trip");
}
}
int main(){try{test_constant_parameter_traversal();test_varying_boundary_parameters();test_direction_switching();
 std::cout<<"PASS: 3 temporal-direction test groups\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
