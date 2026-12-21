#pragma once
#include "protagonist/rcs01.hpp"
#include "protagonist/rcs02.hpp"
#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace protagonist {
enum class EventDirection { Red, Blue };
struct ModuleStep { std::string module_id,module_version; Params params{}; };
struct CoreEvent {
 std::string id,parent_event_id,root_id,module_id,module_version,numeric_profile;
 Params params{}; std::vector<ModuleStep> chain; EventDirection direction{EventDirection::Red};
 std::int64_t boundary{},time_before{},time_after{}; State input_state{},output_state{};
};
struct EventRoot { std::string id; State initial_state{}; std::int64_t initial_time{}; };
struct EventBranch { std::string id,root_id,head_event_id; };

class EventStore {
public:
 void create_root(const std::string& id,const State& initial,std::int64_t time=0){
  if(id.empty()||roots_.count(id)||branches_.count(id)) throw std::invalid_argument("root ID must be unique and non-empty");
  validate(initial); roots_.emplace(id,EventRoot{id,initial,time}); branches_.emplace(id,EventBranch{id,id, {}});
 }
 void fork(const std::string& child,const std::string& parent,const std::string& cursor_event={}){
  if(child.empty()||branches_.count(child)||roots_.count(child)) throw std::invalid_argument("branch ID must be unique and non-empty");
  const auto& source=branch(parent);
  if(!cursor_event.empty()){auto selected=events_.find(cursor_event);if(selected==events_.end()||selected->second.root_id!=source.root_id)throw std::invalid_argument("fork cursor must be an existing event in the same root graph");}
  branches_.emplace(child,EventBranch{child,source.root_id,cursor_event});
 }
 void checkout(const std::string& branch_id,const std::string& event_id={}) {
  auto& b=branch(branch_id);
  if(event_id.empty()){ b.head_event_id.clear(); return; }
  const auto selected=events_.find(event_id);
  if(selected==events_.end()||selected->second.root_id!=b.root_id)throw std::invalid_argument("checkout target must belong to the same root event graph");
  b.head_event_id=event_id;
 }
 const CoreEvent& append(const std::string& branch_id,const std::string& event_id,const std::string& module_id,const std::string& module_version,const Params& params,EventDirection direction,const std::string& numeric_profile="double-v1"){
  auto& b=branch(branch_id); if(event_id.empty()||events_.count(event_id)) throw std::invalid_argument("event ID must be unique and non-empty");
  if(module_version.empty()||numeric_profile.empty()) throw std::invalid_argument("module version and numeric profile are required");
  validate_module_version(module_id,module_version);
  validate(params); const auto [state,time]=replay_head(b);
  std::int64_t boundary{},after{}; if(direction==EventDirection::Red){if(time==std::numeric_limits<std::int64_t>::max())throw std::overflow_error("event time overflow");boundary=time;after=time+1;}else{if(time==std::numeric_limits<std::int64_t>::min())throw std::overflow_error("event time underflow");boundary=time-1;after=time-1;}
  const State output=apply(module_id,state,params,direction);
  CoreEvent e;e.id=event_id;e.parent_event_id=b.head_event_id;e.root_id=b.root_id;e.module_id=module_id;e.module_version=module_version;e.numeric_profile=numeric_profile;e.params=params;e.direction=direction;e.boundary=boundary;e.time_before=time;e.time_after=after;e.input_state=state;e.output_state=output;
  auto inserted=events_.emplace(event_id,std::move(e)); b.head_event_id=event_id; return inserted.first->second;
 }
 const CoreEvent& append_chain(const std::string& branch_id,const std::string& event_id,const std::vector<ModuleStep>& steps,EventDirection direction,const std::string& numeric_profile="double-v1"){
  auto& b=branch(branch_id);if(event_id.empty()||events_.count(event_id))throw std::invalid_argument("event ID must be unique and non-empty");
  if(numeric_profile.empty())throw std::invalid_argument("numeric profile is required");
  validate_chain_steps(steps);
  const auto [state,time]=replay_head(b);std::int64_t boundary{},after{};
  if(direction==EventDirection::Red){if(time==std::numeric_limits<std::int64_t>::max())throw std::overflow_error("event time overflow");boundary=time;after=time+1;}
  else{if(time==std::numeric_limits<std::int64_t>::min())throw std::overflow_error("event time underflow");boundary=time-1;after=time-1;}
  const State output=apply_chain(steps,state,direction);
  CoreEvent e;e.id=event_id;e.parent_event_id=b.head_event_id;e.root_id=b.root_id;e.module_id="MODULE-CHAIN";e.module_version="1.0";e.numeric_profile=numeric_profile;e.chain=steps;e.direction=direction;e.boundary=boundary;e.time_before=time;e.time_after=after;e.input_state=state;e.output_state=output;
  auto inserted=events_.emplace(event_id,std::move(e));b.head_event_id=event_id;return inserted.first->second;
 }
 State replay(const std::string& branch_id) const { return replay_head(branch(branch_id)).first; }
 std::int64_t time(const std::string& branch_id) const { return replay_head(branch(branch_id)).second; }
 const std::map<std::string,CoreEvent>& events() const noexcept{return events_;}
 const std::map<std::string,EventBranch>& branches() const noexcept{return branches_;}

 std::string serialize() const {
  std::ostringstream o;
  o << "PROTAGONIST_EVENT_STORE" << static_cast<char>(10) << 2 << static_cast<char>(10);
  o << roots_.size() << ' ' << branches_.size() << ' ' << events_.size() << static_cast<char>(10);
  o << std::setprecision(std::numeric_limits<double>::max_digits10);
  for(const auto& p:roots_){const auto&r=p.second;o<<std::quoted(r.id)<<' '<<r.initial_time;for(double v:r.initial_state)o<<' '<<v;o<<static_cast<char>(10);}
  for(const auto& p:branches_){const auto&b=p.second;o<<std::quoted(b.id)<<' '<<std::quoted(b.root_id)<<' '<<std::quoted(b.head_event_id)<<static_cast<char>(10);}
  for(const auto& p:events_){const auto&e=p.second;o<<std::quoted(e.id)<<' '<<std::quoted(e.parent_event_id)<<' '<<std::quoted(e.root_id)<<' '<<std::quoted(e.module_id)<<' '<<std::quoted(e.module_version)<<' '<<std::quoted(e.numeric_profile)<<' '<<(e.direction==EventDirection::Red?0:1)<<' '<<e.boundary<<' '<<e.time_before<<' '<<e.time_after<<' '<<e.params.K<<' '<<e.params.L<<' '<<e.params.alpha<<' '<<e.params.beta<<' '<<e.chain.size();for(const auto& step:e.chain)o<<' '<<std::quoted(step.module_id)<<' '<<std::quoted(step.module_version)<<' '<<step.params.K<<' '<<step.params.L<<' '<<step.params.alpha<<' '<<step.params.beta;for(double v:e.input_state)o<<' '<<v;for(double v:e.output_state)o<<' '<<v;o<<static_cast<char>(10);}
  return o.str();
 }
 static EventStore deserialize(const std::string& data){
  std::istringstream in(data); std::string magic;int version=0;std::size_t nr=0,nb=0,ne=0;
  if(!(in>>magic)||magic!="PROTAGONIST_EVENT_STORE")throw std::runtime_error("event store magic mismatch");
  if(!(in>>version)||(version!=1&&version!=2))throw std::runtime_error("unsupported event store version");
  if(!(in>>nr>>nb>>ne)||nr>100000U||nb>100000U||ne>1000000U)throw std::runtime_error("invalid event store counts");
  EventStore out;
  for(std::size_t i=0;i<nr;++i){EventRoot r; if(!(in>>std::quoted(r.id)>>r.initial_time>>r.initial_state[0]>>r.initial_state[1]>>r.initial_state[2]>>r.initial_state[3]))throw std::runtime_error("truncated event root");validate(r.initial_state);if(r.id.empty()||out.roots_.count(r.id))throw std::runtime_error("duplicate event root");out.roots_.emplace(r.id,r);}
  for(std::size_t i=0;i<nb;++i){EventBranch b;if(!(in>>std::quoted(b.id)>>std::quoted(b.root_id)>>std::quoted(b.head_event_id)))throw std::runtime_error("truncated event branch");if(!out.roots_.count(b.root_id)||b.id.empty()||out.branches_.count(b.id))throw std::runtime_error("invalid event branch");out.branches_.emplace(b.id,b);}
  for(std::size_t i=0;i<ne;++i){CoreEvent e;int dir=0;std::size_t chain_count=0;if(!(in>>std::quoted(e.id)>>std::quoted(e.parent_event_id)>>std::quoted(e.root_id)>>std::quoted(e.module_id)>>std::quoted(e.module_version)>>std::quoted(e.numeric_profile)>>dir>>e.boundary>>e.time_before>>e.time_after>>e.params.K>>e.params.L>>e.params.alpha>>e.params.beta))throw std::runtime_error("truncated event record");if(dir!=0&&dir!=1)throw std::runtime_error("invalid event direction");e.direction=dir==0?EventDirection::Red:EventDirection::Blue;if(version>=2){if(!(in>>chain_count)||chain_count>256U)throw std::runtime_error("invalid module chain count");for(std::size_t j=0;j<chain_count;++j){ModuleStep step;if(!(in>>std::quoted(step.module_id)>>std::quoted(step.module_version)>>step.params.K>>step.params.L>>step.params.alpha>>step.params.beta))throw std::runtime_error("truncated module chain step");e.chain.push_back(step);}}for(double&v:e.input_state)if(!(in>>v))throw std::runtime_error("truncated event input state");for(double&v:e.output_state)if(!(in>>v))throw std::runtime_error("truncated event output state");validate(e.params);validate(e.input_state);validate(e.output_state);if(e.id.empty()||e.module_id.empty()||e.module_version.empty()||e.numeric_profile.empty()||!out.roots_.count(e.root_id)||out.events_.count(e.id))throw std::runtime_error("invalid or duplicate event record");out.events_.emplace(e.id,e);}
  std::string extra;if(in>>extra)throw std::runtime_error("trailing event store data");
  out.validate_graph(); return out;
 }
private:
 const EventBranch& branch(const std::string&id)const{auto i=branches_.find(id);if(i==branches_.end())throw std::out_of_range("unknown event branch");return i->second;}
 EventBranch& branch(const std::string&id){auto i=branches_.find(id);if(i==branches_.end())throw std::out_of_range("unknown event branch");return i->second;}
 static State apply(const std::string& module,const State&s,const Params&p,EventDirection d){if(module=="RCS-01")return d==EventDirection::Red?forward(s,p):inverse(s,p);if(module=="RCS-02")return d==EventDirection::Red?rcs02_forward(s,p):rcs02_inverse(s,p);throw std::invalid_argument("unsupported event module ID");}
 static void validate_chain_steps(const std::vector<ModuleStep>&steps){if(steps.empty()||steps.size()>256U)throw std::invalid_argument("module chain must contain 1..256 steps");for(const auto&step:steps){validate_module_version(step.module_id,step.module_version);validate(step.params);}}
 static State apply_chain(const std::vector<ModuleStep>&steps,const State&input,EventDirection direction){State state=input;if(direction==EventDirection::Red){for(const auto&step:steps)state=apply(step.module_id,state,step.params,EventDirection::Red);}else{for(auto it=steps.rbegin();it!=steps.rend();++it)state=apply(it->module_id,state,it->params,EventDirection::Blue);}return state;}
 static State apply_event(const CoreEvent&e){if(e.module_id=="MODULE-CHAIN"){validate_chain_steps(e.chain);return apply_chain(e.chain,e.input_state,e.direction);}if(!e.chain.empty())throw std::runtime_error("simple event cannot contain module chain steps");return apply(e.module_id,e.input_state,e.params,e.direction);}
 std::vector<std::string> path_to_head(const EventBranch&b)const{std::vector<std::string> path;std::set<std::string> seen;std::string id=b.head_event_id;while(!id.empty()){if(!seen.insert(id).second)throw std::runtime_error("event ancestry cycle detected");auto i=events_.find(id);if(i==events_.end())throw std::runtime_error("branch references missing event");if(i->second.root_id!=b.root_id)throw std::runtime_error("event ancestry crosses root");path.push_back(id);id=i->second.parent_event_id;}std::reverse(path.begin(),path.end());return path;}
 std::pair<State,std::int64_t> replay_head(const EventBranch&b)const{auto r=roots_.find(b.root_id);if(r==roots_.end())throw std::runtime_error("branch root missing");State s=r->second.initial_state;std::int64_t t=r->second.initial_time;for(const auto&id:path_to_head(b)){const auto&e=events_.at(id);if(e.time_before!=t||max_abs_error(e.input_state,s)>1e-10)throw std::runtime_error("event chain input/time mismatch");if(e.direction==EventDirection::Red&&t==std::numeric_limits<std::int64_t>::max())throw std::runtime_error("event time overflow");if(e.direction==EventDirection::Blue&&t==std::numeric_limits<std::int64_t>::min())throw std::runtime_error("event time underflow");const auto expected_boundary=e.direction==EventDirection::Red?t:t-1;const auto expected_after=e.direction==EventDirection::Red?t+1:t-1;if(e.boundary!=expected_boundary||e.time_after!=expected_after)throw std::runtime_error("event boundary/time-after mismatch");validate_module_version(e.module_id,e.module_version);s=apply_event(e);if(max_abs_error(s,e.output_state)>1e-10)throw std::runtime_error("event chain output mismatch");t=e.time_after;}return {s,t};}
 static void validate_module_version(const std::string& id,const std::string& version){if((id=="RCS-01"||id=="RCS-02"||id=="MODULE-CHAIN")&&version=="1.0")return;throw std::invalid_argument("unsupported event module ID/version");}
 void validate_graph()const{
  std::map<std::string,int> colors;
  for(const auto& item:events_){
   std::string id=item.first;std::vector<std::string> chain;
   while(!id.empty()){auto color=colors.find(id);if(color!=colors.end()){if(color->second==1)throw std::runtime_error("event ancestry cycle detected");break;}auto current=events_.find(id);if(current==events_.end())throw std::runtime_error("event parent is missing");colors[id]=1;chain.push_back(id);id=current->second.parent_event_id;}
   for(const auto& node:chain)colors[node]=2;
  }
  for(const auto& item:events_){
   const auto& e=item.second;validate_module_version(e.module_id,e.module_version);validate(e.params);validate(e.input_state);validate(e.output_state);
   if(!e.parent_event_id.empty()){auto parent=events_.find(e.parent_event_id);if(parent==events_.end()||parent->second.root_id!=e.root_id)throw std::runtime_error("event parent missing or cross-root");if(parent->second.time_after!=e.time_before||max_abs_error(parent->second.output_state,e.input_state)>1e-10)throw std::runtime_error("event parent chain mismatch");}
   else{const auto& root=roots_.at(e.root_id);if(e.time_before!=root.initial_time||max_abs_error(e.input_state,root.initial_state)>1e-10)throw std::runtime_error("root event mismatch");}
   if(e.direction==EventDirection::Red&&e.time_before==std::numeric_limits<std::int64_t>::max())throw std::runtime_error("event time overflow");
   if(e.direction==EventDirection::Blue&&e.time_before==std::numeric_limits<std::int64_t>::min())throw std::runtime_error("event time underflow");
   const auto expected_boundary=e.direction==EventDirection::Red?e.time_before:e.time_before-1;
   const auto expected_after=e.direction==EventDirection::Red?e.time_before+1:e.time_before-1;
   if(e.boundary!=expected_boundary||e.time_after!=expected_after)throw std::runtime_error("event boundary/time-after mismatch");
   const State calculated=apply_event(e);
   if(max_abs_error(calculated,e.output_state)>1e-10)throw std::runtime_error("event output does not match its recorded map");
  }
  for(const auto& item:branches_)(void)replay_head(item.second);
 }
 std::map<std::string,EventRoot> roots_;std::map<std::string,EventBranch> branches_;std::map<std::string,CoreEvent> events_;
};
} // namespace protagonist
