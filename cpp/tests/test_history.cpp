#include "protagonist/history.hpp"
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
namespace {
void require(bool condition, const std::string& message) { if (!condition) throw std::runtime_error(message); }
void test_undo_redo_snapshot() {
 const protagonist::State initial{0.1,-0.2,0.3,-0.4}; protagonist::History h(initial);
 const protagonist::Params p1{0.12,-0.08,0.3,-0.2}, p2{-0.05,0.07,-0.1,0.4};
 h.apply(p1); const auto after_one=h.state(); h.apply(p2); const auto after_two=h.state();
 require(h.size()==2&&h.cursor()==2,"two records should be committed"); h.undo();
 require(protagonist::max_abs_error(h.state(),after_one)==0.0,"undo must restore the exact recorded before-state"); h.redo();
 require(protagonist::max_abs_error(h.state(),after_two)==0.0,"redo must restore the exact recorded after-state");
}
void test_replay_recomputation() {
 protagonist::History h({0.015,-0.02,0.01,0.005});
 for(int i=0;i<80;++i) {
  const double n=static_cast<double>(i);
  h.apply({0.01*std::sin(n*0.13),0.012*std::cos(n*0.07),
           0.2*std::sin(n*0.03),0.18*std::cos(n*0.05)});
 }
 const auto at_end=h.state();
 h.undo(); h.undo();
 const auto at_cursor=h.state();
 require(protagonist::max_abs_error(h.replay(h.cursor()),at_cursor)==0.0,
         "replay through current cursor must reproduce the recorded state");
 require(protagonist::max_abs_error(h.replay(h.size()),at_end)==0.0,
         "full replay must reproduce the recorded final state");
 require(protagonist::max_abs_error(h.state(),at_cursor)==0.0,
         "replay must not mutate the history cursor state");
 bool bad_cursor=false;
 try {(void)h.replay(h.size()+1);} catch(const std::out_of_range&) {bad_cursor=true;}
 require(bad_cursor,"replay must reject cursor beyond history size");
}
void test_fork_is_independent() {
 protagonist::History parent(protagonist::State{0.01,0.02,-0.03,0.04});
 parent.apply(protagonist::Params{0.1,0.2,0.3,0.4}); parent.apply(protagonist::Params{-0.1,0.05,0.2,-0.3});
 auto child=parent.fork(); const auto fork_state=parent.state(); child.apply(protagonist::Params{0.02,-0.04,0.1,0.2});
 require(parent.size()==2&&parent.cursor()==2,"child append mutates parent");
 require(protagonist::max_abs_error(child.state(),fork_state)>1e-8,"child should evolve independently");
}
void test_append_after_undo_discards_future() {
 protagonist::History h(protagonist::State{}); h.apply(protagonist::Params{0.1,0.1,0.1,0.1});
 h.apply(protagonist::Params{0.2,0.2,0.2,0.2}); h.undo(); h.apply(protagonist::Params{-0.3,0.1,-0.2,0.3});
 require(h.size()==2&&h.cursor()==2&&!h.can_redo(),"append after undo should replace future");
}
void test_bounds_and_reset() {
 protagonist::History h(protagonist::State{}); bool undo_bad=false, record_bad=false;
 try {h.undo();} catch(const std::out_of_range&) {undo_bad=true;}
 try {(void)h.record(0);} catch(const std::out_of_range&) {record_bad=true;}
 require(undo_bad&&record_bad,"invalid history access must throw");
 const protagonist::State replacement{1,2,3,4}; h.apply(protagonist::Params{}); h.reset(replacement);
 require(h.size()==0&&h.cursor()==0&&protagonist::max_abs_error(h.state(),replacement)==0,"reset failed");
}
void test_fork_at_mid_cursor() {
    protagonist::History parent(protagonist::State{0.02, -0.01, 0.03, -0.02});
    const protagonist::Params a{0.02, -0.03, 0.1, -0.2};
    const protagonist::Params b{-0.04, 0.01, -0.15, 0.12};
    const protagonist::Params c{0.01, 0.02, 0.07, 0.09};
    parent.apply(a); parent.apply(b); parent.apply(c);
    const auto parent_end = parent.state();
    parent.undo();
    const auto fork_point = parent.state();
    protagonist::History child = parent.fork();
    require(child.cursor() == 2 && child.size() == 2 && !child.can_redo(),
            "fork should copy only the current prefix, not parent's future");
    require(parent.can_redo(), "fork must not erase parent's redo future");
    child.apply(protagonist::Params{0.05, -0.02, 0.2, -0.1});
    require(protagonist::max_abs_error(child.state(), fork_point) > 1e-8,
            "child should branch from the exact fork point");
    parent.redo();
    require(protagonist::max_abs_error(parent.state(), parent_end) < 1e-12,
            "parent redo future must remain intact after fork");
}
void test_seeded_random_histories() {
    std::mt19937_64 rng(991827);
    std::uniform_real_distribution<double> state_dist(-0.02, 0.02);
    std::uniform_real_distribution<double> small_param(-0.025, 0.025);
    std::uniform_real_distribution<double> phase_dist(-0.4, 0.4);
    for (int trial = 0; trial < 24; ++trial) {
        const protagonist::State initial{state_dist(rng), state_dist(rng), state_dist(rng), state_dist(rng)};
        protagonist::History history(initial);
        protagonist::State expected = initial;
        for (int step = 0; step < 120; ++step) {
            const protagonist::Params p{small_param(rng), small_param(rng), phase_dist(rng), phase_dist(rng)};
            expected = protagonist::forward(expected, p);
            history.apply(p);
            require(protagonist::max_abs_error(history.state(), expected) < 1e-12,
                    "seeded randomized history forward state mismatch");
        }
        for (int step = 0; step < 120; ++step) history.undo();
        require(protagonist::max_abs_error(history.state(), initial) < 2e-8,
                "seeded randomized history undo reconstruction exceeds tolerance");
        for (int step = 0; step < 120; ++step) history.redo();
        require(protagonist::max_abs_error(history.state(), expected) < 1e-12,
                "seeded randomized history redo reconstruction mismatch");
    }
}
void test_long_snapshot_reversal_and_replay() {
 const protagonist::State initial{0.001,-0.002,0.003,-0.004}; protagonist::History h(initial); auto expected=initial;
 for(int i=0;i<400;++i) { const double t=static_cast<double>(i);
  const protagonist::Params p{0.004*std::sin(t*0.11),0.003*std::cos(t*0.09),0.15*std::sin(t*0.03),0.12*std::cos(t*0.05)};
  expected=protagonist::forward(expected,p); h.apply(p);
  require(protagonist::max_abs_error(h.state(),expected)<1e-12,"history differs from sequential evaluation");
  require(protagonist::max_abs_error(h.record(static_cast<std::size_t>(i)).after,expected)<1e-12,"record after-state mismatch");
 }
 const auto final_state=h.state(); for(int i=0;i<400;++i) h.undo();
 require(protagonist::max_abs_error(h.state(),initial)<1e-9,"400-step undo initial reconstruction");
 for(int i=0;i<400;++i) h.redo();
 require(protagonist::max_abs_error(h.state(),final_state)<1e-12,"400-step redo final reconstruction");
}
}
int main(){try{test_undo_redo_snapshot();test_replay_recomputation();test_fork_is_independent();test_append_after_undo_discards_future();test_bounds_and_reset();test_fork_at_mid_cursor();test_seeded_random_histories();test_long_snapshot_reversal_and_replay();std::cout<<"PASS: 8 history test groups\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
