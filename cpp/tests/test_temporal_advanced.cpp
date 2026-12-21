#include "protagonist/temporal_advanced.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace protagonist;
static void req(bool v,const char*m){if(!v)throw std::runtime_error(m);}
int main(){
 try {
  ParameterTimeline p; p.set(-2,{.1,.2,.3,.4}); p.set(0,{-.2,.4,.1,-.3}); p.set(4,{.7,-.1,.2,.6});
  const auto encoded=serialize_parameter_timeline(p,-9);
  const auto loaded=deserialize_parameter_timeline(encoded);
  req(loaded.time_origin==-9 && loaded.timeline.size()==3,"timeline round trip");
  req(loaded.timeline.at(4).K==.7,"double precision round trip");
  bool bad=false; try{(void)deserialize_parameter_timeline(encoded+"garbage");}catch(const std::runtime_error&){bad=true;}
  req(bad,"trailing data rejected");
  bad=false; try{(void)deserialize_parameter_timeline("PROTAGONIST_PARAMETER_TIMELINE\n2\n0\n0\n");}catch(const std::runtime_error&){bad=true;}
  req(bad,"unknown schema rejected");

  DeterministicScheduler scheduler(12345);
  for(std::int64_t t=-100;t<100;++t){
   const auto a=scheduler.at(t),b=scheduler.at(t);
   req(a.K==b.K&&a.L==b.L&&a.alpha==b.alpha&&a.beta==b.beta,"scheduler must be pure");
  }

  ParameterTimeline schedule;
  for(std::int64_t t=-20;t<21;++t)schedule.set(t,scheduler.at(t));
  const State origin{.1,-.2,.3,-.4};
  TemporalBranchGraph graph; graph.create_root("root",origin,0,schedule);
  const auto s10=graph.state_at("root",10);
  graph.fork("experiment-A","root",s10,10);
  req(graph.size()==2,"branch graph size");
  bool invalid_fork=false;
  try { graph.fork("bad-anchor","root",State{9,9,9,9},10); }
  catch(const std::invalid_argument&) { invalid_fork=true; }
  req(invalid_fork,"branch fork must validate its parent anchor");
  const auto original=graph.state_at("root",15);
  graph.at("experiment-A").parameters.set(12,{0,0,0,0});
  const auto changed=graph.state_at("experiment-A",15);
  req(max_abs_error(original,changed)>1e-10,"branch schedule must be independent");
  req(max_abs_error(original,graph.state_at("root",15))==0.0,"parent remains unchanged");
  const auto interval=graph.recompute_interval("root",3,7);
  req(interval.size()==5 && max_abs_error(interval.back(),graph.state_at("root",7))==0.0,"forward interval recomputation");
  const auto reverse_interval=graph.recompute_interval("root",7,3);
  req(reverse_interval.size()==5 && max_abs_error(reverse_interval.back(),graph.state_at("root",3))<1e-9,"reverse interval recomputation");
  bool recompute_failed=false;
  try { (void)graph.set_parameter_and_recompute("experiment-A",50,{.1,.2,.3,.4},22); }
  catch(const std::out_of_range&) { recompute_failed=true; }
  req(recompute_failed && !graph.at("experiment-A").parameters.contains(50),
      "failed recomputation must not commit a partial schedule edit");
  const auto restored_graph=TemporalBranchGraph::deserialize(graph.serialize());
  req(restored_graph.size()==2,"branch graph persistence");
  req(max_abs_error(restored_graph.state_at("root",15),original)==0.0,"branch graph trajectory round trip");
  req(max_abs_error(graph.state_at("root",0),origin)<1e-9,"arbitrary-time reverse navigation");
  std::cout<<"PASS: persistence, deterministic scheduler, branch graph, arbitrary-time navigation\n";
  return 0;
 } catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
