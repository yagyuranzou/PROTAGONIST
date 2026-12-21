#pragma once
#include <cmath>
#include <stdexcept>
#include <array>

namespace protagonist {
struct Range { double minimum{}, maximum{}; };
struct AudioControl { double carrier_hz{}, mod_hz{}, modulation_index{}, amplitude{}; };
inline void validate_range(const Range& r) { if(!std::isfinite(r.minimum)||!std::isfinite(r.maximum)||!(r.minimum<r.maximum)) throw std::invalid_argument("mapping range must be finite and increasing"); }
inline double sigmoid(double x) { if(!std::isfinite(x)) throw std::invalid_argument("sigmoid input must be finite"); if(x>=0.0){const double e=std::exp(-x);return 1.0/(1.0+e);} const double e=std::exp(x);return e/(1.0+e); }
inline double logit(double q) { if(!std::isfinite(q)||!(q>0.0&&q<1.0)) throw std::invalid_argument("logit domain is (0,1)"); return std::log(q/(1.0-q)); }
inline double map_sigmoid(double x,const Range& r) { validate_range(r); const double q=sigmoid(x); const double value=r.minimum+(r.maximum-r.minimum)*q; if(!(value>r.minimum&&value<r.maximum)) throw std::range_error("finite-precision sigmoid saturated at an endpoint"); return value; }
inline double inverse_sigmoid_map(double value,const Range& r) { validate_range(r); if(!std::isfinite(value)||!(value>r.minimum&&value<r.maximum)) throw std::invalid_argument("inverse sigmoid mapping excludes endpoints"); return logit((value-r.minimum)/(r.maximum-r.minimum)); }
inline double map_tanh(double x,const Range& r) { validate_range(r); if(!std::isfinite(x)) throw std::invalid_argument("tanh input must be finite"); const double q=std::tanh(x); const double value=r.minimum+(r.maximum-r.minimum)*(q+1.0)*0.5; if(!(value>r.minimum&&value<r.maximum)) throw std::range_error("finite-precision tanh saturated at an endpoint"); return value; }
inline double inverse_tanh_map(double value,const Range& r) { validate_range(r); if(!std::isfinite(value)||!(value>r.minimum&&value<r.maximum)) throw std::invalid_argument("inverse tanh mapping excludes endpoints"); const double q=2.0*(value-r.minimum)/(r.maximum-r.minimum)-1.0; if(!(q>-1.0&&q<1.0)) throw std::invalid_argument("inverse tanh mapping reached a finite-precision endpoint"); return std::atanh(q); }

struct StateControlRanges { Range carrier_hz, mod_hz, modulation_index, amplitude; };
inline AudioControl map_state_to_audio(const std::array<double,4>& state,const StateControlRanges& ranges) {
 for(double x:state) if(!std::isfinite(x)) throw std::invalid_argument("core state must be finite");
 return {map_sigmoid(state[0],ranges.carrier_hz),map_sigmoid(state[1],ranges.mod_hz),map_sigmoid(state[2],ranges.modulation_index),map_sigmoid(state[3],ranges.amplitude)};
}
inline std::array<double,4> inverse_audio_mapping(const AudioControl& c,const StateControlRanges& r) {
 return {inverse_sigmoid_map(c.carrier_hz,r.carrier_hz),inverse_sigmoid_map(c.mod_hz,r.mod_hz),inverse_sigmoid_map(c.modulation_index,r.modulation_index),inverse_sigmoid_map(c.amplitude,r.amplitude)};
}

class FmOscillator {
public:
 FmOscillator(double sample_rate,const AudioControl& c,double carrier_phase=0.0,double mod_phase=0.0):sample_rate_(sample_rate),control_(c),carrier_phase_(carrier_phase),mod_phase_(mod_phase){ validate(); }
 double next_sample(){ validate(); const double sample=control_.amplitude*std::sin(carrier_phase_+control_.modulation_index*std::sin(mod_phase_)); carrier_phase_=wrap(carrier_phase_+two_pi*control_.carrier_hz/sample_rate_); mod_phase_=wrap(mod_phase_+two_pi*control_.mod_hz/sample_rate_); if(!std::isfinite(sample)) throw std::runtime_error("non-finite oscillator sample"); return sample; }
 double carrier_phase() const noexcept{return carrier_phase_;} double mod_phase() const noexcept{return mod_phase_;}
 void set_control(const AudioControl& c){const AudioControl previous=control_;control_=c;try{validate();}catch(...){control_=previous;throw;}}
private:
 static constexpr double two_pi=6.283185307179586476925286766559;
 static double wrap(double p){return std::fmod(p,two_pi);}
 void validate() const { if(!std::isfinite(sample_rate_)||sample_rate_<=0.0) throw std::invalid_argument("sample rate must be positive and finite"); if(!std::isfinite(control_.carrier_hz)||control_.carrier_hz<0.0||control_.carrier_hz>=sample_rate_*0.5||!std::isfinite(control_.mod_hz)||control_.mod_hz<0.0||control_.mod_hz>=sample_rate_*0.5||!std::isfinite(control_.modulation_index)||!std::isfinite(control_.amplitude)||control_.amplitude<0.0||control_.amplitude>1.0||!std::isfinite(carrier_phase_)||!std::isfinite(mod_phase_)) throw std::invalid_argument("invalid FM oscillator controls"); }
 double sample_rate_; AudioControl control_; double carrier_phase_,mod_phase_;
};
} // namespace protagonist
