#include "protagonist/event_store.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
int main(){using namespace protagonist;EventStore store;State root{0.1,0.2,0.3,0.4};Params p{0.1,0.2,0.3,0.4};store.create_root("root",root,0);store.append("root","e1","RCS-01","1.0",p,EventDirection::Red);store.append("root","e2","RCS-01","1.0",p,EventDirection::Red);store.fork("branch-B","root","e1");store.append("branch-B","e3","RCS-02","1.0",p,EventDirection::Red);if(store.time("branch-B")!=2)throw std::runtime_error("fork branch time");
 store.checkout("root","e1");if(store.time("root")!=1)throw std::runtime_error("event cursor checkout to ancestor");store.checkout("root","e2");if(store.time("root")!=2)throw std::runtime_error("event cursor checkout to descendant");store.checkout("root","e1");store.append("root","e4","RCS-01","1.0",p,EventDirection::Red);EventStore loaded=EventStore::deserialize(store.serialize());if(max_abs_error(loaded.replay("root"),store.replay("root"))>1e-12)throw std::runtime_error("event store round trip");if(loaded.branches().size()!=2||loaded.events().size()!=4||loaded.events().count("e2")!=1)throw std::runtime_error("event store structure and retained abandoned future");
 loaded.append("root","e5","RCS-01","1.0",p,EventDirection::Blue);if(loaded.time("root")!=1)throw std::runtime_error("BLUE event moves to past");
 bool bad=false;try{loaded.fork("bad","branch-B","e2");}catch(const std::invalid_argument&){bad=true;}if(!bad)throw std::runtime_error("fork cursor ancestry validation");
 std::cout<<"PASS: immutable event store, branching, replay, persistence\n";}
