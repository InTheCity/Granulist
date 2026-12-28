#pragma once
#include "Controls.h"
#include <thread>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <cstring>
#include <iomanip>

namespace studio {
// One audio-thread producer. File creation, conversion, and flushing run off the audio thread.
struct LiveCapture {
 struct Change{uint64_t frame;int key;float value;};
 static constexpr size_t capacity=1<<20,events=1<<17;
 std::vector<Stereo> audio;
 std::vector<Change> moves;
 std::atomic<uint64_t> aw{0},ar{0},ew{0},er{0};
 std::atomic<bool> done{false},fault{false};
 std::atomic<int> overflow{0};
 std::thread worker;
 std::filesystem::path path;
 std::ofstream wave,csv,midi;
 uint32_t fileFrames=0,rate=0,part=0;
 uint64_t lastMidi=0;
 float previous[all]{};
 bool first=true;
 const std::array<Spec,all>* details=nullptr;
 ~LiveCapture(){finish();}
 void finish(){done=true;if(worker.joinable())worker.join();}
 static void put(std::ostream& stream,uint32_t v,int n,bool big=false){
  for(int j=0;j<n;j++)stream.put(char(v>>(8*(big?n-1-j:j))));
 }
 void header(){
  auto bytes=fileFrames*6u;wave.seekp(0);wave.write("RIFF",4);put(wave,36+bytes,4);
  wave.write("WAVEfmt ",8);put(wave,16,4);put(wave,1,2);put(wave,2,2);
  put(wave,rate,4);put(wave,rate*6,4);put(wave,6,2);put(wave,24,2);
  wave.write("data",4);put(wave,bytes,4);wave.seekp(0,std::ios::end);wave.flush();
 }
 void openPart(){
  fileFrames=0;std::string name="Audio-"+std::to_string(++part)+".wav";
  wave.open(path/name,std::ios::binary);header();
 }
 void delta(uint64_t frame){
  uint64_t time=frame*1000/rate;
  uint32_t d=uint32_t(time-lastMidi);lastMidi=time;
  for(int shift=21;shift>0;shift-=7)if(d>>shift)midi.put(char(128|((d>>shift)&127)));
  midi.put(char(d&127));
 }
 bool start(std::filesystem::path folder,double hz,const std::array<Spec,all>& db){
  if(hz<8000||hz>384000||worker.joinable())return false;
  details=&db;path=folder;rate=uint32_t(std::round(hz));
  try{
   audio.resize(capacity);moves.resize(events);
   openPart();csv.open(path/"Performance.csv");midi.open(path/"Notes.mid",std::ios::binary);
   if(!wave||!csv||!midi)return false;
   csv<<"sample,seconds,parameter_id,scope,name,value\n"<<std::setprecision(10);
   midi.write("MThd",4);put(midi,6,4,true);put(midi,0,2);put(midi,1,2,true);put(midi,500,2,true);
   midi.write("MTrk",4);put(midi,0,4,true);
   unsigned char tempo[]={0,255,81,3,7,161,32};
   midi.write(reinterpret_cast<const char*>(tempo),7);
   worker=std::thread([this]{try{drain();}catch(...){fault=true;}});
   return true;
  }catch(...){return false;}
 }
 void change(int id,float value,int offset=0){
  if(fault||done)return;
  auto index=ew.load(std::memory_order_relaxed);
  if(index-er.load(std::memory_order_acquire)>=events){overflow=1;return;}
  moves[index%events]={aw.load(std::memory_order_relaxed)+uint64_t(offset),id,value};
  ew.store(index+1,std::memory_order_release);
 }
 void message(const unsigned char* bytes,int n,int offset){
  if(n<1||n>3||bytes[0]>=240||bytes[0]<128)return;
  int code=int(bytes[0])|(n>=2?int(bytes[1])<<8:0)|(n==3?int(bytes[2])<<16:0);
  change(-n,float(code),offset);
 }
 void params(const Patch& p){
  for(int i=0;i<all;i++){
   float v=i<4*Count?p.layer[i/Count][i%Count]:p.main[i-4*Count];
   if(first||v!=previous[i]){change(i,v);previous[i]=v;}
  }
  first=false;
 }
 void capture(const float* l,const float* r,int n){
  if(fault||done)return;
  auto index=aw.load(std::memory_order_relaxed);
  if(index+size_t(n)-ar.load(std::memory_order_acquire)>capacity){overflow=2;fault=true;return;}
  for(int j=0;j<n;j++)audio[(index+j)%capacity]={l[j],r[j]};
  aw.store(index+n,std::memory_order_release);
 }
 void writeEvent(const Change& x){
  if(x.key<0){
   delta(x.frame);put(midi,uint32_t(x.value),-x.key);return;
  }
  csv<<x.frame<<','<<double(x.frame)/rate<<',';
  if(x.key>=all){csv<<",Global,"<<(x.key==all?"BPM":"Hold")<<','<<x.value<<'\n';return;}
  csv<<"studio"<<x.key<<',';
  if(x.key<4*Count)csv<<"Source "<<1+x.key/Count;else csv<<"Global";
  csv<<','<<(*details)[x.key].name<<','<<x.value<<'\n';
 }
 void drain(){
  std::array<unsigned char,4096*6> bytes{};
  uint64_t lastFlush=0;
  while(true){
   auto a=ar.load(),e=er.load();
   auto end=aw.load(std::memory_order_acquire),endE=ew.load(std::memory_order_acquire);
   if(done&&a==aw.load()&&e==ew.load())break;
   if(end==a&&e==endE){std::this_thread::sleep_for(std::chrono::milliseconds(5));continue;}
   auto stop=std::min(e+4096,endE);
   for(;e<stop;e++)writeEvent(moves[e%events]);er.store(e,std::memory_order_release);
   size_t n=size_t(std::min<uint64_t>(end-a,4096));
   if(n){
    if(fileFrames+n>268435456u){header();wave.close();openPart();}
    auto dst=bytes.data();
    for(size_t j=0;j<n;j++){
     auto v=audio[(a+j)%capacity];
     for(float x:{v.l,v.r}){
      uint32_t pcm=uint32_t(int32_t(std::lround(clamp(x,-1.f,1.f)*8388607.f)));
      *dst++=uint8_t(pcm);*dst++=uint8_t(pcm>>8);*dst++=uint8_t(pcm>>16);
     }
    }
    wave.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(n*6));
    fileFrames+=uint32_t(n);ar.store(a+n,std::memory_order_release);
    if(a+n-lastFlush>=rate){header();csv.flush();midi.flush();lastFlush=a+n;}
   }
   if(!wave||!csv||!midi){fault=true;break;}
  }
  header();delta(std::max(aw.load(),(lastMidi*rate+999)/1000));midi.put(char(255));midi.put(47);midi.put(0);
  auto len=uint32_t(std::streamoff(midi.tellp())-22);midi.seekp(18);put(midi,len,4,true);
  midi.close();wave.close();csv.close();if(!wave||!csv||!midi)fault=true;
 }
};
}
