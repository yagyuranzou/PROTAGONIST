#include "protagonist/audio_engine.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
int main(){using namespace protagonist;
 AudioEventLog log;
 log.append({1,0,AudioEventType::NoteOn,69,0.8});
 log.append({2,0,AudioEventType::SetModulationIndex,0,2.0});
 log.append({3,256,AudioEventType::NoteOn,72,0.5});
 log.append({4,768,AudioEventType::NoteOff,69,0.0});
 log.append({5,1024,AudioEventType::NoteOff,72,0.0});
 log.append({6,1200,AudioEventType::SetMasterGain,0,0.8});
 const auto restored=AudioEventLog::deserialize(log.serialize());
 if(restored.events().size()!=log.events().size())throw std::runtime_error("audio event log persistence");
 AdsrConfig adsr{32,64,128,0.6};
 PolyphonicSoundEngine a(48000.0,8,adsr,AudioWaveform::PolyBlepSaw);
 PolyphonicSoundEngine b(48000.0,8,adsr,AudioWaveform::PolyBlepSaw);
 auto x=a.render_block(300,log);
 if(a.active_voices()!=2)throw std::runtime_error("polyphonic overlap");
 const auto tail=a.render_block(1748,log);x.insert(x.end(),tail.begin(),tail.end());
 const auto y=b.render_block(2048,restored);
 if(x.size()!=2048||x!=y)throw std::runtime_error("deterministic block-size independent render/replay");
 for(double v:x)if(!std::isfinite(v))throw std::runtime_error("non-finite rendered sample");
 if(a.active_voices()!=0||a.sample_position()!=2048)throw std::runtime_error("voice release/sample cursor");
 bool order_rejected=false;try{AudioEventLog bad;bad.append({1,10,AudioEventType::NoteOn,60,1.0});bad.append({2,9,AudioEventType::NoteOff,60,0.0});}catch(const std::invalid_argument&){order_rejected=true;}if(!order_rejected)throw std::runtime_error("audio event order validation");
 bool nyquist_rejected=false;try{AudioEventLog high;high.append({1,0,AudioEventType::NoteOn,127,1.0});PolyphonicSoundEngine low_rate(22050.0);(void)low_rate.render_block(1,high);if(low_rate.active_voices()!=0||low_rate.sample_position()!=0)throw std::runtime_error("failed note-on must not allocate a voice or advance time");}catch(const std::invalid_argument&){nyquist_rejected=true;}if(!nyquist_rejected)throw std::runtime_error("Nyquist note rejection");
 std::cout<<"PASS: RCS-05 polyphonic event-driven audio engine\n";
}
