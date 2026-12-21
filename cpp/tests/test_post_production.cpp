#include "protagonist/post_production.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace protagonist::post;
template<class F> void rejects(F f,const char* message){bool did=false;try{f();}catch(const std::invalid_argument&){did=true;}if(!did)throw std::runtime_error(message);}
int main(){try{
 Document d;d.id="session-A";d.clock={48000};
 d.assets.push_back({"asset-1","file:///source.wav",48000,2,480000});
 d.audio_regions.push_back({"region-1","asset-1",0,1200,24000});
 d.automation.push_back({"lane-1","filter.cutoff",Interpolation::Linear,{{0,120.0},{480,900.0},{960,420.0}}});
 d.midi.push_back({0,0,MidiKind::NoteOn,1,60,100});
 d.midi.push_back({240,1,MidiKind::ControlChange,1,74,90});
 d.midi.push_back({480,2,MidiKind::NoteOff,1,60,0});
 d.validate();
 const auto original_points=d.automation.front().points;
 GeneratedAutomation generated{"out-1","branch-blue","RCS-02","1.0","filter.cutoff",Interpolation::Linear,{{0,140.0},{480,760.0}},{"session-A","asset-1","sha256:opaque"}};
 validate_generated(generated);
 if(d.automation.front().points.size()!=original_points.size()||d.automation.front().points[1].value!=original_points[1].value)
  throw std::runtime_error("source automation was mutated");
 Document bad=d;bad.audio_regions[0].source_start_frame=479999;bad.audio_regions[0].frame_count=2;
 rejects([&]{bad.validate();},"out-of-bounds source region accepted");
 bad=d;bad.automation[0].points[2].tick=480;
 rejects([&]{bad.validate();},"non-monotonic automation accepted");
 bad=d;bad.automation[0].interpolation=static_cast<Interpolation>(99);
 rejects([&]{bad.validate();},"unknown automation interpolation accepted");
 bad=d;bad.midi[0].kind=static_cast<MidiKind>(99);
 rejects([&]{bad.validate();},"unknown MIDI event kind accepted");
 bad=d;bad.midi[1].channel=17;
 rejects([&]{bad.validate();},"invalid MIDI channel accepted");
 bad=d;bad.midi[1].tick=-1;
 rejects([&]{bad.validate();},"unordered MIDI events accepted");
 generated.points[1].value=std::numeric_limits<double>::infinity();
 rejects([&]{validate_generated(generated);},"non-finite generated automation accepted");
 std::cout<<"PASS: post-production timeline contract tests\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
