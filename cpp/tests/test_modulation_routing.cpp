#include "protagonist/modulation_routing.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace protagonist::post;
template<class F> void rejects(F f,const char* m){bool ok=false;try{f();}catch(const std::exception&){ok=true;}if(!ok)throw std::runtime_error(m);}
int main(){try{
 AutomationLane source{"source","filter.cutoff",Interpolation::Linear,{{0,0.2},{100,0.4},{200,0.6}}};
 LaneSources sources{{"source",source}};
 // Serial: source -> scale -> offset.
 ModulationRoutingGraph serial({
  {"scale","scale","1",{"source"},MergeMode::None,"scaled","filter.cutoff",Interpolation::Linear,[](double x){return x*2.0;}},
  {"offset","offset","1",{"scale"},MergeMode::None,"serial-out","filter.cutoff",Interpolation::Linear,[](double x){return x+0.1;}}
 });
 const auto serial_out=serial.render_offline(sources);
 if(std::abs(serial_out.at("offset").points[1].value-0.9)>1e-12)throw std::runtime_error("serial routing output mismatch");
 // Parallel: two independent branches consume the same immutable source.
 ModulationRoutingGraph parallel({
  {"up","gain","1",{"source"},MergeMode::None,"up-lane","filter.cutoff",Interpolation::Linear,[](double x){return x*2.0;}},
  {"down","attenuate","1",{"source"},MergeMode::None,"down-lane","filter.cutoff",Interpolation::Linear,[](double x){return x*0.5;}}
 });
 const auto parallel_out=parallel.render_offline(sources);
 if(std::abs(parallel_out.at("up").points[1].value-0.8)>1e-12 ||
    std::abs(parallel_out.at("down").points[1].value-0.2)>1e-12 ||
    std::abs(source.points[1].value-0.4)>1e-12)throw std::runtime_error("parallel branch or source immutability failed");
 // Hybrid: parallel branches -> explicit average merge -> serial post-stage.
 ModulationRoutingGraph hybrid({
  {"branch-a","gain","1",{"source"},MergeMode::None,"a","filter.cutoff",Interpolation::Linear,[](double x){return x*2.0;}},
  {"branch-b","bias","1",{"source"},MergeMode::None,"b","filter.cutoff",Interpolation::Linear,[](double x){return x+0.2;}},
  {"merge","average","1",{"branch-a","branch-b"},MergeMode::Average,"joined","filter.cutoff",Interpolation::Linear,[](double x){return x;}},
  {"post","post","1",{"merge"},MergeMode::None,"final","filter.cutoff",Interpolation::Linear,[](double x){return x*0.5;}}
 });
 const auto hybrid_out=hybrid.render_offline(sources);
 if(std::abs(hybrid_out.at("post").points[1].value-0.35)>1e-12)throw std::runtime_error("hybrid routing merge mismatch");
 rejects([&]{ModulationRoutingGraph bad({{"a","p","1",{"b"},MergeMode::None,"a-out","x",Interpolation::Linear,[](double x){return x;}},{"b","p","1",{"a"},MergeMode::None,"b-out","x",Interpolation::Linear,[](double x){return x;}}});},"cycle accepted");
 rejects([&]{ModulationRoutingGraph bad({{"join","p","1",{"source","other"},MergeMode::None,"out","x",Interpolation::Linear,[](double x){return x;}}});},"implicit parallel merge accepted");
 LaneSources mismatched{{"one",source},{"two",AutomationLane{"two","filter.cutoff",Interpolation::Linear,{{0,1.0},{101,2.0}}}}};
 ModulationRoutingGraph needs_match({{"join","p","1",{"one","two"},MergeMode::Add,"out","filter.cutoff",Interpolation::Linear,[](double x){return x;}}});
 rejects([&]{needs_match.render_offline(mismatched);},"unaligned merge accepted");
 std::cout<<"PASS: offline serial/parallel/hybrid modulation routing tests\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
