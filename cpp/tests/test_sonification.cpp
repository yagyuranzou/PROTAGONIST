#include "protagonist/sonification.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
int main(){
 using namespace protagonist;
 StateControlRanges r{{20,20000},{1,10000},{0,12},{0,1}};
 std::array<double,4> s{0.2,-0.5,1.0,-1.0};
 const auto c=map_state_to_audio(s,r); const auto back=inverse_audio_mapping(c,r);
 for(std::size_t i=0;i<4;++i) if(std::abs(s[i]-back[i])>1e-11) throw std::runtime_error("state/control mapping inverse");
 for(double x: {-3.0,-0.5,0.0,2.5}){const double y=map_tanh(x,{-1.0,1.0});if(std::abs(inverse_tanh_map(y,{-1.0,1.0})-x)>1e-11)throw std::runtime_error("tanh/atanh inverse");}
 bool endpoint=false;
 try{(void)inverse_sigmoid_map(20.0,{20,20000});}catch(const std::invalid_argument&){endpoint=true;}
 if(!endpoint) throw std::runtime_error("sigmoid endpoint must be rejected");
 bool saturation=false;
 try{(void)map_sigmoid(1000.0,{0.0,1.0});}catch(const std::range_error&){saturation=true;}
 if(!saturation) throw std::runtime_error("sigmoid saturation must be rejected");
 bool tanh_saturation=false;
 try{(void)map_tanh(-1000.0,{-1.0,1.0});}catch(const std::range_error&){tanh_saturation=true;}
 if(!tanh_saturation) throw std::runtime_error("tanh saturation must be rejected");
 FmOscillator a(48000.0,c),b(48000.0,c);
 for(int i=0;i<4096;++i){const double x=a.next_sample(),y=b.next_sample();if(x!=y||!std::isfinite(x))throw std::runtime_error("oscillator determinism/finite output");}
 bool transactional=false;
 try{a.set_control(AudioControl{-1.0,110.0,2.0,0.5});}catch(const std::invalid_argument&){transactional=true;}
 if(!transactional||a.next_sample()!=b.next_sample())throw std::runtime_error("oscillator control update must be transactional");
 std::cout << "PASS: RCS-05 mapping and FM oscillator tests" << static_cast<char>(10);
}
