#include "protagonist/rcs02.hpp"
#include <iostream>
#include <stdexcept>
int main() {
  using namespace protagonist;
  const Params p{0.73,-0.41,0.32,-0.27};
  const State s{0.4,-0.2,0.8,0.1};
  if (max_abs_error(s,rcs02_inverse(rcs02_forward(s,p),p))>2e-12) throw std::runtime_error("RCS-02 forward/inverse");
  const State e{-0.7,0.9,1.2,-0.4};
  if (max_abs_error(e,rcs02_forward(rcs02_inverse(e,p),p))>2e-12) throw std::runtime_error("RCS-02 inverse/forward");
  bool rejected=false; try { (void)rcs02_forward(State{0.0,NAN,0.0,0.0},p); } catch(const std::invalid_argument&) { rejected=true; }
  if (!rejected) throw std::runtime_error("RCS-02 finite input validation");
  std::cout << "PASS: RCS-02 canonical map smoke tests\n";
}
