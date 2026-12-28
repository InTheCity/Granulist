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
   {"Level",.75f,0,1.5f},{"Pan",0,-1,1},{"Root",60,0,127,1},{"Tune",0,-48,48,1},{"Low key",0,0,127,1},{"High key",127,0,127,1},{"Layer",toggle,1},
   {"Attack s",.012f,.001f,8},{"Decay s",.4f,.001f,8},{"Sustain",.85f},{"Release s",.65f,.003f,15},{"Velocity",.7f},{"Tracking",1,0,2},{"Fine ct",0,-100,100},{"On release",toggle},
   {"Position",.18f},{"Size ms",145,4,1000},{"Rate Hz",21,.25f,160},{"Spray",.04f},{"Reverse",0.f},{"Spread",.35f},{"Pitch rnd",.04f,0,24},{"Window",.16f},
   {"Travel","Stay|Forward|Reverse|Bounce|Draw|Walk|Random|Once|Spring"},{"Speed",.16f,.001f,16},{"Distance",.65f,-1,1},{"Seek","Free|Tonal|Noise|Bright|Dark|Attacks|Loud"},{"Trim in",0.f,0,.999f},{"Trim out",1,.001f,1},{"Inertia",.04f},{"Offset",0.f},
   {"Link","None|Ring|AM|FM|Spectrum|Harmonics|Attack|Duck"},{"From","A|B|C|D",i?i-1:1},{"Amount",.6f},{"Colour",.65f},{"Stretch",1,.25f,3},{"Detune ct",0,-100,100},{"Resonance",.87f},{"Dust",0.f},
   {"LFO rate",.4f,.01f,40},{"Wave","Sine|Triangle|Saw|Pulse|Hold|Walk|Euclidean|Draw"},{"Beat sync",toggle},{"Pulses",5,1,32,1},{"Steps",16,1,32,1},{"Probability",1},{"Chaos",.35f},{"Phase",0.f}
  };
  static_assert(sizeof(base)/sizeof(Spec)==Routes);
  auto p=out.data()+i*Count;std::copy_n(base,Routes,p);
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
  {"Chorus",0.f},{"Delay",0.f},{"Shimmer",0.f},{"Freeze",0.f},{"Room",0.f},{"Tail",.25f},{"Width",1,0,2},{"Order","Drive first|Filter first"},
  {"X",.5f},{"Y",.5f},{"Morph",0.f},{"Mutation",0.f},{"Seed",42,1,9999,1},{"Repeat",toggle},{"Octave",0,-4,4,1},{"Legato",toggle}
 };
 static_assert(sizeof(global)/sizeof(Spec)==Knobs);
 auto p=out.data()+4*Count;std::copy_n(global,Knobs,p);
 for(int j=0;j<40;j++)p[Knobs+j]=Spec((j<8?"Macro ":std::string("Scene ")+char('A'+j/8-1)+" / ")+std::to_string(j%8+1),0.f);
 p[MotionTime]=Spec("Loop seconds",8,.2f,240);
 p[MotionRun]=Spec("Loop XY",toggle);
 for(int i=0;i<64;i++){
  p[PathX+i]=Spec("Gesture X "+std::to_string(i),.5f+.45f*sine(i/64.f));
  p[PathY+i]=Spec("Gesture Y "+std::to_string(i),.5f+.45f*sine(i/64.f+.25f));
 }
 for(int i=0;i<8;i++)p[Insert+i]=Spec("Slot "+std::to_string(i+1),"Tape|Pitch|Formant|Imprint|Phaser|Diffuse|Split drive|Rotate|Empty",i);
 Spec effects[]={
  {"Tape",0.f},{"Pitch",0.f},{"Formant",0.f},{"Imprint",0.f},{"Phaser",0.f},{"Diffuse",0.f},{"Split drive",0.f},{"Rotate",0.f},
  {"Wow Hz",.45f,.1f,6},{"Pitch st",12,-24,24},{"Vowel",.35f},{"IR position",.1f},{"IR source","A|B|C|D"},{"Sweep Hz",.3f,.01f,10},{"Diffuse tail",.72f},{"Inserts","Pre|Post"}
 };
 std::copy_n(effects,16,p+Wow);
 p[BlendXY]=Spec("XY sources",toggle);
 return out;
}
}
