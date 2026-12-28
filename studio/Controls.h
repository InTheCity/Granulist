#pragma once
#include "Engine.h"
#include <string>
#include <sstream>
namespace studio {
struct Spec {
 std::string name;
 float lo=0,hi=1,value=0,step=0;
 std::vector<std::string> items;
 Spec(std::string s="",float v=0,float a=0,float b=1,float q=0):name(s),lo(a),hi(b),value(v),step(q){}
 Spec(std::string s,const char* list,int v=0):name(s),value(float(v)),step(1){
  std::istringstream in(list);std::string entry;
  while(std::getline(in,entry,'|'))items.push_back(entry);
  hi=float(items.size()-1);
 }
};
constexpr int all=4*Count+Total;
inline std::array<Spec,all> specs(){
 const char* toggle="Off|On";
 std::array<Spec,all> out;
 for(int i=0;i<4;i++){
  Spec base[]={
   {"Engine","Granular|Spectral|Wavetable|Additive|Resynthesis|Modal|Particle|Transient"},
   {"Level",.75f,0,1.5f},{"Pan",0,-1,1},{"Anchor",60,0,127,1},{"Tune",0,-48,48,1},{"Low key",0,0,127,1},{"High key",127,0,127,1},{"Layer",toggle,1},
   {"Attack s",.012f,.001f,8},{"Decay s",.4f,.001f,8},{"Sustain",.85f},{"Release s",.65f,.003f,15},{"Velocity",.7f},{"Tracking",1,0,2},{"Fine ct",0,-100,100},{"On release",toggle},
   {"Position",.18f},{"Size ms",145,4,1000},{"Rate Hz",21,.25f,160},{"Spray",.04f},{"Reverse",0.f},{"Spread",.35f},{"Pitch rnd",.04f,0,24},{"Window",.16f},
   {"Travel","Stay|Forward|Reverse|Bounce|Draw|Walk|Random|Once|Spring"},{"Speed",.16f,.001f,16},{"Distance",.65f,-1,1},{"Seek","Free|Tonal|Noise|Bright|Dark|Attacks|Loud"},{"Trim in",0.f,0,.999f},{"Trim out",1,.001f,1},{"Inertia",.04f},{"Offset",0.f},
   {"Link","None|Ring|AM|FM|Spectrum|Harmonics|Attack|Duck"},{"From","1|2|3|4",i?i-1:1},{"Amount",.6f},{"Colour",.65f},{"Stretch",1,.25f,3},{"Detune ct",0,-100,100},{"Resonance",.87f},{"Dust",0.f},
   {"LFO rate",.4f,.01f,40},{"Wave","Sine|Triangle|Saw|Pulse|Hold|Walk|Euclidean|Draw"},{"Beat sync",toggle},{"Pulses",5,1,32,1},{"Steps",16,1,32,1},{"Probability",1},{"Chaos",.35f},{"Phase",0.f}
  };
  static_assert(sizeof(base)/sizeof(Spec)==Routes);
  auto p=out.data()+i*Count;std::copy_n(base,Routes,p);
  p[Hybrid]=Spec("Synth mix",.32f+.065f*i);
  p[OscType]=Spec("Oscillator","Velvet|Saw|Pulse|Triangle|Sine",i==2?3:0);
  p[Unison]=Spec("Unison ct",6.f+i,0,35);
  p[Air]=Spec("Air",.43f);
  p[Drift]=Spec("Drift",.33f);
  p[Swirl]=Spec("Breath",.57f);
  p[Oct]=Spec("Synth oct",0,-2,2,1);
  p[TableMix]=Spec("Wave blend",.2f);
  p[Original]=Spec("Source note","Unknown|C|C#|D|D#|E|F|F#|G|G#|A|A#|B");
  p[SourceError]=Spec("Drift ct",0,-50,50);
  p[Solo]=Spec("Solo",toggle);
  p[Level].value=.53f;
  p[Pan].value=std::array<float,4>{-.17f,.17f,-.32f,.32f}[i];
  p[Atk].value=.66f+.29f*i;p[Dec].value=1.5f;p[Sus].value=.86f;
  p[Rel].value=3.8f+.32f*i;p[Travel].value=3;
  p[Speed].value=1.f/(13.f+4.f*i);p[Offset].value=.0f;
  p[Depth].value=.69f;p[Pos].value=.13f;p[Size].value=315;
  p[Rate].value=13;p[Spread].value=.69f;p[Spray].value=.065f;p[Jitter].value=.075f;
  for(int j=0;j<8;j++){
   auto n=std::to_string(j+1);
   p[Routes+j*3]=Spec("Source "+n,"LFO|Envelope|Velocity|Pressure|Slide|Wheel|Random|Walk|Follower|Key|Chord|Macro 1|Macro 2|Macro 3|Macro 4|Macro 5|Macro 6|Macro 7|Macro 8",11+j);
   p[Routes+j*3+1]=Spec("Target "+n,"Position|Size|Rate|Spray|Reverse|Spread|Jitter|Window|Level|Pan|Tune|Colour|Stretch|Resonance|Dust|Link|Distance|Detune",std::array<int,8>{0,1,2,3,4,5,11,8}[j]);
   p[Routes+j*3+2]=Spec("Depth "+n,.65f,-1,1);
  }
  for(int j=0;j<points;j++)p[Curve+j]=Spec("Path "+std::to_string(j+1),j/31.f);
  for(int j=0;j<bands;j++){
   p[BandRate+j]=Spec("Scan "+std::to_string(j+1),1,-2,2);
   p[BandPitch+j]=Spec("Shift "+std::to_string(j+1),0,-24,24,1);
  }
  for(int j=0;j<bands;j++)p[Mask+j]=Spec("Band "+std::to_string(j+1),1,0,2);
 }
 Spec global[]={
  {"Output",.55f,0,2},{"Voices",8,1,32,1},{"Glide s",0,0,3},{"Bend st",2,1,96,1},{"Wheel",.5f,-1,1},{"Tuning ct",0,-100,100},{"Pressure",.45f,-1,1},{"Slide",.5f,-1,1},
  {"Filter","Bypass|Low pass|Band pass|High pass|Notch"},{"Cutoff Hz",6000,25,20000},{"Resonance",.15f},{"Drive",0.f},{"Fold",0.f},{"Crush",0.f},{"Comb",0.f},{"Feedback",.3f},
  {"Chorus",0.f},{"Delay",0.f},{"Shimmer",0.f},{"Spectral hold",0.f},{"Room",0.f},{"Tail",.25f},{"Width",1,0,2},{"Order","Drive first|Filter first"},
  {"X",.5f},{"Y",.5f},{"Morph",0.f},{"Mutation",0.f},{"Seed",42,1,9999,1},{"Repeat",toggle},{"Octave",0,-4,4,1},{"Legato",toggle}
 };
 static_assert(sizeof(global)/sizeof(Spec)==Knobs);
 auto p=out.data()+4*Count;std::copy_n(global,Knobs,p);
 for(int j=0;j<40;j++)p[Knobs+j]=Spec((j<8?"Macro ":std::string("Scene ")+std::to_string(j/8)+" / ")+std::to_string(j%8+1),0.f);
 p[MotionTime]=Spec("Loop seconds",8,.2f,240);
 p[MotionRun]=Spec("Loop XY",toggle);
 for(int i=0;i<64;i++){
  p[PathX+i]=Spec("Gesture X "+std::to_string(i),.5f+.45f*sine(i/64.f));
  p[PathY+i]=Spec("Gesture Y "+std::to_string(i),.5f+.45f*sine(i/64.f+.25f));
 }
 for(int i=0;i<8;i++)p[Insert+i]=Spec("Slot "+std::to_string(i+1),"Tape|Pitch|Formant|Imprint|Phaser|Diffuse|Split drive|Rotate|Empty",i);
 Spec effects[]={
  {"Tape",0.f},{"Pitch",0.f},{"Formant",0.f},{"Imprint",0.f},{"Phaser",0.f},{"Diffuse",0.f},{"Split drive",0.f},{"Rotate",0.f},
  {"Wow Hz",.45f,.1f,6},{"Pitch st",12,-24,24},{"Vowel",.35f},{"IR position",.1f},{"IR source","1|2|3|4"},{"Sweep Hz",.3f,.01f,10},{"Diffuse tail",.72f},{"Inserts","Pre|Post"}
 };
 std::copy_n(effects,16,p+Wow);
 p[TargetKey]=Spec("Target root","C|C#|D|D#|E|F|F#|G|G#|A|A#|B");
 p[AutoTune]=Spec("Match new files",toggle,1);
 p[Volume].value=.52f;
 p[Bloom]=Spec("Bloom",.235f);
 p[BloomTime]=Spec("Bloom s",4.6f,.35f,14.f);
 p[BlendXY]=Spec("XY sources",toggle);
 for(int i=0;i<4;i++){
  std::string lane=" "+std::to_string(i+1);
  p[Pin+i]=Spec("Pin"+lane,toggle);p[PinPosition+i]=Spec("Pinned position"+lane,.5f);
  p[Touch+i]=Spec("Explore"+lane,toggle);p[TouchPosition+i]=Spec("Explore position"+lane,.5f);
 }
 p[RecipeGain]=Spec("Patch gain",1,0,2);
 p[PlayFeel]=Spec("Play style","Drone|Smart fade|Solo flow|Soft keys|Synth keys|Pluck");
 p[ChangeTime]=Spec("Handoff s",.48f,.045f,3.f);
 p[Finder]=Spec("Seeker",toggle);
 p[FindX]=Spec("Seeker X",.3f);p[FindY]=Spec("Seeker Y",0.f);
 p[FindWidth]=Spec("Seeker width",.2f,.01f,1.f);p[FindHeight]=Spec("Seeker lanes",1,1,4);
 p[ColourXY]=Spec("XY tone",toggle);
 p[SeekMotion]=Spec("Movement","Manual|One shot|Forward loop|Ping pong|Reverse once|Region jumps|Smooth roam|Full loop|Scatter|Drawn path|Transient seek|Brightness seek|Harmonic seek");
 p[SeekSeconds]=Spec("Cycle",8,.05f,120);p[SeekRange]=Spec("Motion range",1.f);
 p[SeekGlide]=Spec("Grain glide s",.12f,0,1.5f);p[SeekMix]=Spec("Lane glide s",.09f,0,2);
 p[HomeOn]=Spec("Return",toggle);p[HomeX]=Spec("Start X",.18f);p[HomeY]=Spec("Start lane",0.f);
 p[HomeWidth]=Spec("Start width",.16f,.001f,1);p[HomeHold]=Spec("Start wait",.35f,0,10);
 p[HomeTravel]=Spec("To target",.65f,.005f,8);p[HomeEdge]=Spec("Start from","Centre|Left edge");
 p[WidthLaw]=Spec("Width mode","Fixed|Breathe|Random|Envelope|Triangle|Beat pulse|Velocity|Macro 6");
 p[WidthAmount]=Spec("Width depth",.65f);p[WidthSpeed]=Spec("Width Hz",.5f,.01f,10);
 p[ClickKeys]=Spec("Mouse play","Click plays|Keys only");
 p[ProbeWidth]=Spec("Explore width",.12f,.001f,1);p[ProbeEnter]=Spec("Enter s",.25f,.015f,3);
 p[ProbeExit]=Spec("Back s",.6f,.015f,5);p[SeekBright]=Spec("Brightness",.5f);
 p[SeekSync]=Spec("Cycle unit","Seconds|Beats");
 p[ProbeOn]=Spec("Explore active",toggle);p[ProbeX]=Spec("Explore X",.5f);
 p[ProbeY]=Spec("Explore Y",0.f);p[MouseGate]=Spec("Mouse gate",toggle);
 p[Mosaic]=Spec("Mosaic",0.f);p[Spectra]=Spec("Spectra",0.f);
 p[SpectraPair]=Spec("Spectra source","Auto pair|Lane 1|Lane 2|Lane 3|Lane 4|Classic");
 p[TileMode]=Spec("Mosaic style","Weave|High tiles|Low tiles|2.6 grains");
 p[GlassMode]=Spec("Spectra style","Morph|Prism|2.6 imprint");
 p[ReturnUnit]=Spec("Return timing","Seconds|Beats|Slow x8");
 p[ReturnFire]=Spec("Replay trip",toggle);
 p[TileBypass]=Spec("Bypass Mosaic",toggle);p[GlassBypass]=Spec("Bypass Spectra",toggle);
 p[SeekFade]=Spec("Seeker fade",.7f,.015f,8);
 p[VoiceModel]=Spec("Synth voice","Classic|Ensemble|Harmonics|Silk FM");
 p[VoiceDepth]=Spec("Voice blend",.78f);p[VoiceColour]=Spec("Brilliance",.52f);
 p[VoiceShape]=Spec("Contour",.46f);p[VoiceDrift]=Spec("Movement",.42f);
 p[VoiceRate]=Spec("Motion Hz",.17f,.01f,3);
 p[VoiceWidth]=Spec("Stereo",.78f);p[VoiceBody]=Spec("Foundation",.32f);
 p[ScrubGlide]=Spec("Scrub glide",.12f,0,5);
 p[ScrubFade]=Spec("Jump fade",.085f,.008f,.6f);
 p[MatchStyle]=Spec("Play style recall","Lock style|Follow preset",1);
 p[Enhanced]=Spec("Voicing edition","Original|Enhanced",1);
 p[Living]=Spec("Living",0.f);p[LifeTime]=Spec("Life cycle",57.f,8.f,240.f);
 for(int lane=0;lane<4;lane++){
  auto v=p+LocalStart+lane*LocalCount;auto id="Lane "+std::to_string(lane+1)+" ";
  v[LocalVoice]=Spec(id+"voice","Main|Classic|Ensemble|Harmonics|Silk FM|Cloud|Resonance|Spectral DNA|Phase|Organic|Deep FM");
  v[LocalBlend]=Spec(id+"blend",.86f);v[LocalTone]=Spec(id+"tone",.5f);
  v[LocalShape]=Spec(id+"shape",.46f);v[LocalMotion]=Spec(id+"motion",.44f);
  v[LocalWidth]=Spec(id+"width",.74f);v[LocalRatio]=Spec(id+"FM ratio",2,.25f,8);
  v[LocalAlgo]=Spec(id+"FM path","Cascade|Parallel|Split|Folded",0);
  v[LocalFeedback]=Spec(id+"feedback",.21f);
 }
 return out;
}
}
