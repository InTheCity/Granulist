#pragma once
#include "MonoCloud.h"
#include "LiveKeys.h"
namespace drift {
// Per-note clouds own their envelopes, grain clocks and Return paths.
class Quartet {
 struct Voice {
  MonoCloud a,b,ea,eb;
  SourceMorph mix;
  LiveKeys::Note key;
  uint64_t order=0;
  float wheel=0;
  Stereo previous{},residue{};
  float fade=0;
  bool audition=false;
  void clear(){
   a.reset();b.reset();ea.reset();eb.reset();
   key={};order=0;audition=false;previous=residue={};fade=0;
  }
  void note(int n,int root,float bend,bool trigger){
   for(auto* cloud:{&a,&b,&ea,&eb})
    cloud->setNote(n,key.velocity,root,bend,trigger);
  }
 };
 std::array<Voice,4> voices;
 double rate=48000;
public:
 void prepare(double sr){
  rate=sr;
  for(auto& v:voices){
   for(auto* cloud:{&v.a,&v.b,&v.ea,&v.eb})cloud->prepare(sr);
   v.mix.prepare(sr);v.clear();
  }
 }
 void reset(){for(auto& v:voices)v.clear();}
 void update(const LiveKeys& keys,LiveKeys::Note fallback,int root,
             const std::array<float,16>& bends,const std::array<float,16>& wheels,
             const MonoCloudParams& p,bool second,float target){
  auto notes=keys.newestFour();
  if(!notes[0].first && fallback.number>=0)notes[0]={UINT64_MAX,fallback};
  for(auto& v:voices)if(v.order){
   bool found=false;
   for(auto& k:notes)if(k.first==v.order && k.second.number==v.key.number && k.second.channel==v.key.channel)found=true;
   if(!found){v.note(-1,root,0,false);v.order=0;}
  }
  for(auto& k:notes)if(k.first){
   Voice* pick=nullptr;
   for(auto& v:voices)if(v.order==k.first)pick=&v;
   bool fresh=!pick;
   if(fresh){
    for(auto& v:voices)if(!v.order){
     pick=&v;
     if(!v.a.sounding()&&!v.b.sounding())break;
    }
    if(!pick)continue;
    auto last=pick->previous;
    pick->clear();pick->residue=last;pick->fade=1;
    pick->order=k.first;pick->key=k.second;
    pick->mix.prepare(rate);
    pick->mix.noteOn(p.returnEnabled,true,p.source.sample!=nullptr,second,target,p.returnHold);
   }
   int ch=pick->key.channel;
   pick->wheel=ch<0?0:wheels[ch]*p.amp.wheelPosition;
   pick->note(pick->key.number,root,ch<0?0:bends[ch],fresh);
  }
 }
 int count()const{int n=0;for(auto& v:voices)n+=v.order!=0;return n;}
 void stamp(uint64_t epoch){
  for(auto& v:voices)for(auto* c:{&v.a,&v.b,&v.ea,&v.eb})c->stampSamples(epoch);
 }
 Stereo render(MonoCloudParams& a,MonoCloudParams& b,MonoCloudParams& ea,MonoCloudParams& eb,
               float base,float target,float seconds,float explore,float blend){
  Stereo sum{};
  float oldA=a.position,oldB=b.position;
  b.ppq=ea.ppq=eb.ppq=a.ppq;
  for(auto& v:voices){
   if(!v.order&&!v.a.sounding()&&!v.b.sounding()){
    if(v.key.number>=0)v.clear();
    continue;
   }
   a.position=b.position=clamp(base+v.wheel);
   v.mix.next(a.source.sample!=nullptr,b.source.sample!=nullptr,a.returnEnabled,target,seconds);
   auto out=v.mix.mix(v.a.process(a),v.b.process(b));
   if(explore>0){
    if(!v.audition){
     v.ea.reset();v.eb.reset();
     v.ea.inheritPerformance(v.a);v.eb.inheritPerformance(v.b);v.audition=true;
    }
    float t=smooth(explore),u=smooth(blend);
    out=out*(1-t)+(v.ea.process(ea)*(1-u)+v.eb.process(eb)*u)*t;
   }else if(v.audition){v.ea.reset();v.eb.reset();v.audition=false;}
   if(v.fade>0){
    out+=v.residue*v.fade;
    v.fade=std::max(0.f,v.fade-float(1./(.004*rate)));
   }
   v.previous=out;
   sum+=out;
  }
  a.position=oldA;b.position=oldB;
  return sum*.5f;
 }
};

class SpaceRack {
 struct Line {
  std::vector<float> data;
  size_t pos=0,valid=0;
  float tone=0;
  void clear(){pos=valid=0;tone=0;}
  void prepare(double length){data.assign(std::max(1,int(length)),0);clear();}
  float read()const{return valid<data.size()?0:data[pos];}
  void write(float x){data[pos]=x;if(++pos==data.size())pos=0;if(valid<data.size())++valid;}
 };
 Line room[4],echo[2];
 SpectralMemory freeze,octave;
 float wet[3]{},step=0,damping=0;
public:
 void prepare(double sr){
  freeze.prepare(sr);octave.prepare(sr);
  step=float(1/(sr*.045));damping=float(1-std::exp(-2*pi*4300/sr));
  double times[]={.0437,.0571,.0673,.0797};
  for(int i=0;i<4;++i)room[i].prepare(times[i]*sr);
  echo[0].prepare(.193*sr);echo[1].prepare(.257*sr);
  for(auto& w:wet)w=0;
 }
 Stereo process(Stereo dry,float hold,float shine,float delay){
  if(hold==0&&shine==0&&delay==0&&wet[0]==0&&wet[1]==0&&wet[2]==0)return dry;
  float targets[]={hold,shine,delay};
  for(int i=0;i<3;++i){
   float d=targets[i]-wet[i];
   if(std::abs(d)<=step){
    if(wet[i]>0&&targets[i]==0){
     if(i==0)freeze.reset();
     if(i==1){octave.reset();for(auto& line:room)line.clear();}
     if(i==2)for(auto& line:echo)line.clear();
    }
    wet[i]=targets[i];
   }else wet[i]+=d>0?step:-step;
  }
  auto out=dry;
  if(wet[0]>0){
   auto f=freeze.tick(dry.l,dry.r,1,1,0,.04f,true);
   out+=Stereo{f[0],f[1]}*(wet[0]*.65f);
  }
  if(wet[1]>0){
   auto up=octave.tick(out.l,out.r,2,0,.04f,.14f,true);
   float x=out.l+.47f*up[0],y=out.r+.47f*up[1],total=0;
   for(auto& line:room){line.tone+=damping*(line.read()-line.tone);total+=line.tone;}
   float send[]={x,y,-y,x};
   for(int i=0;i<4;++i)room[i].write(.26f*send[i]+.85f*(.5f*total-room[i].tone));
   out+=Stereo{room[0].tone+room[2].tone,room[1].tone-room[3].tone}*wet[1];
  }
  if(wet[2]>0){
   float l=echo[0].read(),r=echo[1].read();
   echo[0].write(out.l+.27f*r);echo[1].write(out.r+.27f*l);
   out+=Stereo{l,r}*(.26f*wet[2]);
  }
  return out;
 }
};
}
