#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace protagonist {
enum class AudioEventType : int { NoteOn=0, NoteOff=1, SetMasterGain=2, SetModulationIndex=3 };
struct AudioEvent { std::uint64_t id{}, sample_index{}; AudioEventType type{AudioEventType::NoteOn}; int note{}; double value{}; };

class AudioEventLog {
public:
 void append(const AudioEvent& e){
  if(e.id==0||ids_.count(e.id))throw std::invalid_argument("audio event ID must be unique and non-zero");
  if(!events_.empty()&&e.sample_index<events_.back().sample_index)throw std::invalid_argument("audio events must be appended in nondecreasing sample order");
  if(!std::isfinite(e.value))throw std::invalid_argument("audio event value must be finite");
  switch(e.type){case AudioEventType::NoteOn:if(e.note<0||e.note>127||e.value<0.0||e.value>1.0)throw std::invalid_argument("invalid note-on event");break;case AudioEventType::NoteOff:if(e.note<0||e.note>127)throw std::invalid_argument("invalid note-off event");break;case AudioEventType::SetMasterGain:if(e.value<0.0||e.value>1.0)throw std::invalid_argument("master gain must be in [0,1]");break;case AudioEventType::SetModulationIndex:if(e.value<0.0||e.value>20.0)throw std::invalid_argument("modulation index must be in [0,20]");break;default:throw std::invalid_argument("unknown audio event type");}
  ids_.insert(e.id);events_.push_back(e);
 }
 const std::vector<AudioEvent>& events()const noexcept{return events_;}
 std::string serialize()const{std::ostringstream o;o<<"PROTAGONIST_AUDIO_EVENT_LOG"<<static_cast<char>(10)<<1<<static_cast<char>(10)<<events_.size()<<static_cast<char>(10)<<std::setprecision(std::numeric_limits<double>::max_digits10);for(const auto&e:events_)o<<e.id<<' '<<e.sample_index<<' '<<static_cast<int>(e.type)<<' '<<e.note<<' '<<e.value<<static_cast<char>(10);return o.str();}
 static AudioEventLog deserialize(const std::string&data){std::istringstream in(data);std::string magic;int version=0;std::size_t count=0;if(!(in>>magic)||magic!="PROTAGONIST_AUDIO_EVENT_LOG")throw std::runtime_error("audio event log magic mismatch");if(!(in>>version)||version!=1)throw std::runtime_error("unsupported audio event log version");if(!(in>>count)||count>1000000U)throw std::runtime_error("invalid audio event count");AudioEventLog out;for(std::size_t i=0;i<count;++i){AudioEvent e;int type=0;if(!(in>>e.id>>e.sample_index>>type>>e.note>>e.value)||type<0||type>3)throw std::runtime_error("malformed audio event");e.type=static_cast<AudioEventType>(type);out.append(e);}std::string trailing;if(in>>trailing)throw std::runtime_error("trailing audio event data");return out;}
private:std::vector<AudioEvent>events_;std::set<std::uint64_t>ids_;
};

struct AdsrConfig { std::uint32_t attack_samples{64},decay_samples{256},release_samples{512};double sustain{0.7}; };
enum class EnvelopeStage { Idle,Attack,Decay,Sustain,Release };
class AdsrEnvelope {
public:
 explicit AdsrEnvelope(AdsrConfig c={}):config_(c){validate();}
 void note_on(){stage_=EnvelopeStage::Attack;counter_=0;level_=config_.attack_samples==0?1.0:0.0;}
 void note_off(){if(stage_!=EnvelopeStage::Idle&&stage_!=EnvelopeStage::Release){stage_=EnvelopeStage::Release;counter_=0;release_start_=level_;}}
 double tick(){switch(stage_){case EnvelopeStage::Idle:level_=0.0;break;case EnvelopeStage::Attack:if(config_.attack_samples==0){level_=1.0;stage_=EnvelopeStage::Decay;counter_=0;}else{++counter_;level_=static_cast<double>(counter_)/config_.attack_samples;if(counter_>=config_.attack_samples){level_=1.0;stage_=EnvelopeStage::Decay;counter_=0;}}break;case EnvelopeStage::Decay:if(config_.decay_samples==0){level_=config_.sustain;stage_=EnvelopeStage::Sustain;}else{++counter_;const double t=std::min(1.0,static_cast<double>(counter_)/config_.decay_samples);level_=1.0+(config_.sustain-1.0)*t;if(counter_>=config_.decay_samples){level_=config_.sustain;stage_=EnvelopeStage::Sustain;}}break;case EnvelopeStage::Sustain:level_=config_.sustain;break;case EnvelopeStage::Release:if(config_.release_samples==0){level_=0.0;stage_=EnvelopeStage::Idle;}else{++counter_;const double t=std::min(1.0,static_cast<double>(counter_)/config_.release_samples);level_=release_start_*(1.0-t);if(counter_>=config_.release_samples){level_=0.0;stage_=EnvelopeStage::Idle;}}break;}return level_;}
 bool active()const noexcept{return stage_!=EnvelopeStage::Idle;} EnvelopeStage stage()const noexcept{return stage_;} double level()const noexcept{return level_;}
private:void validate(){if(!std::isfinite(config_.sustain)||config_.sustain<0.0||config_.sustain>1.0)throw std::invalid_argument("ADSR sustain must be in [0,1]");}AdsrConfig config_;EnvelopeStage stage_{EnvelopeStage::Idle};std::uint32_t counter_{};double level_{},release_start_{};
};

enum class AudioWaveform { Sine, PolyBlepSaw, PolyBlepSquare };
class PolyphonicSoundEngine {
public:
 PolyphonicSoundEngine(double sample_rate,std::size_t polyphony=16,AdsrConfig adsr={},AudioWaveform waveform=AudioWaveform::Sine):sample_rate_(sample_rate),voices_(polyphony),adsr_(adsr),waveform_(waveform){if(!std::isfinite(sample_rate_)||sample_rate_<=0.0||polyphony==0||polyphony>256)throw std::invalid_argument("invalid sample rate or polyphony");for(auto&v:voices_)v.envelope=AdsrEnvelope(adsr_);build_filter();}
 std::vector<double> render_block(std::size_t count,const AudioEventLog&log){if(count>std::numeric_limits<std::uint64_t>::max()-sample_position_)throw std::overflow_error("audio sample position overflow");std::vector<double>out;out.reserve(count);for(std::size_t n=0;n<count;++n){process_events(log);double mixed=0.0;for(auto&v:voices_)if(v.active){const double env=v.envelope.tick();if(!v.envelope.active()){v.active=false;continue;}const double note_gain=v.velocity*env;for(int sub=0;sub<oversampling;++sub){v.carrier_phase=wrap(v.carrier_phase+two_pi*v.frequency/(sample_rate_*oversampling));v.mod_phase=wrap(v.mod_phase+two_pi*v.frequency/(sample_rate_*oversampling));const double phase=wrap(v.carrier_phase+modulation_index_*std::sin(v.mod_phase));const double cycles=wrap01(phase/two_pi);double delta=cycles-v.previous_cycles;if(delta>0.5)delta-=1.0;if(delta< -0.5)delta+=1.0;v.previous_cycles=cycles;const double sample=oscillator(cycles,delta)*note_gain;push_filter(sample);}}out.push_back(filter_output_*master_gain_); ++sample_position_;}return out;}
 void reset(){for(auto&v:voices_){v.active=false;v.envelope=AdsrEnvelope(adsr_);v.carrier_phase=v.mod_phase=v.previous_cycles=0.0;}sample_position_=0;event_cursor_=0;voice_age_=0;master_gain_=1.0;modulation_index_=0.0;filter_history_.fill(0.0);filter_write_=0;filter_output_=0.0;}
 std::uint64_t sample_position()const noexcept{return sample_position_;} std::size_t active_voices()const noexcept{std::size_t n=0;for(const auto&v:voices_)if(v.active)++n;return n;}
private:
 static constexpr int oversampling=4;static constexpr std::size_t filter_taps=33;static constexpr double two_pi=6.283185307179586476925286766559;
 struct Voice{bool active{};int note{};std::uint64_t age{};double frequency{},velocity{},carrier_phase{},mod_phase{},previous_cycles{};AdsrEnvelope envelope{};};
 static double wrap(double p){p=std::fmod(p,two_pi);return p<0.0?p+two_pi:p;}static double wrap01(double p){p-=std::floor(p);return p;}
 static double poly_blep(double t,double dt){if(dt<=0.0)return 0.0;if(t<dt){t/=dt;return t+t-t*t-1.0;}if(t>1.0-dt){t=(t-1.0)/dt;return t*t+t+t+1.0;}return 0.0;}
 double oscillator(double phase,double delta)const{if(waveform_==AudioWaveform::Sine)return std::sin(two_pi*phase);const double dt=std::min(0.49,std::max(1e-9,std::abs(delta)));const double direction=delta>=0.0?1.0:-1.0;if(waveform_==AudioWaveform::PolyBlepSaw)return 2.0*phase-1.0-direction*poly_blep(phase,dt);const double square=phase<0.5?1.0:-1.0;return square+direction*poly_blep(phase,dt)-direction*poly_blep(wrap01(phase+0.5),dt);}
 void build_filter(){double sum=0.0;const double fc=0.1125;const double mid=static_cast<double>(filter_taps-1)/2.0;for(std::size_t i=0;i<filter_taps;++i){const double x=static_cast<double>(i)-mid;const double sinc=x==0.0?2.0*fc:std::sin(two_pi*fc*x)/(3.14159265358979323846*x);const double w=0.42-0.5*std::cos(two_pi*static_cast<double>(i)/(filter_taps-1))+0.08*std::cos(2.0*two_pi*static_cast<double>(i)/(filter_taps-1));filter_coeff_[i]=sinc*w;sum+=filter_coeff_[i];}for(double&c:filter_coeff_)c/=sum;}
 void push_filter(double x){filter_history_[filter_write_]=x;double y=0.0;for(std::size_t k=0;k<filter_taps;++k){const std::size_t index=(filter_write_+filter_taps-k)%filter_taps;y+=filter_coeff_[k]*filter_history_[index];}filter_output_=y;filter_write_=(filter_write_+1)%filter_taps;}
 void process_events(const AudioEventLog&log){const auto&events=log.events();while(event_cursor_<events.size()&&events[event_cursor_].sample_index==sample_position_){const auto&e=events[event_cursor_];switch(e.type){case AudioEventType::NoteOn:note_on(e.note,e.value);break;case AudioEventType::NoteOff:note_off(e.note);break;case AudioEventType::SetMasterGain:master_gain_=e.value;break;case AudioEventType::SetModulationIndex:modulation_index_=e.value;break;}++event_cursor_;}if(event_cursor_<events.size()&&events[event_cursor_].sample_index<sample_position_)throw std::runtime_error("audio event arrived after its scheduled sample");}
 void note_on(int note,double velocity){const double frequency=440.0*std::pow(2.0,(static_cast<double>(note)-69.0)/12.0);if(frequency>=sample_rate_*0.5)throw std::invalid_argument("MIDI note frequency is at or above Nyquist");auto it=std::find_if(voices_.begin(),voices_.end(),[](const Voice&v){return !v.active;});if(it==voices_.end())it=std::min_element(voices_.begin(),voices_.end(),[](const Voice&a,const Voice&b){return a.age<b.age;});it->active=true;it->note=note;it->age=++voice_age_;it->frequency=frequency;it->velocity=velocity;it->carrier_phase=it->mod_phase=it->previous_cycles=0.0;it->envelope=AdsrEnvelope(adsr_);it->envelope.note_on();}
 void note_off(int note){for(auto&v:voices_)if(v.active&&v.note==note)v.envelope.note_off();}
 double sample_rate_;std::vector<Voice>voices_;AdsrConfig adsr_;AudioWaveform waveform_;double master_gain_{1.0},modulation_index_{};std::uint64_t sample_position_{},voice_age_{};std::size_t event_cursor_{};std::array<double,filter_taps>filter_coeff_{},filter_history_{};std::size_t filter_write_{};double filter_output_{};
};
} // namespace protagonist
