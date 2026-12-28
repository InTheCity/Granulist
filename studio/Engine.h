#pragma once
#include "Performance.h"
#include "Tuning.h"
#include <complex>
#include <memory>
namespace studio {
using drift::Sample;
using drift::Stereo;
using drift::clamp;
constexpr float tau=6.28318530718f;
inline float frac(float x){return x-std::floor(x);}
inline float ratio(float x){return std::exp2(x/12.f);}
inline float hz(float note){return 440*ratio(note-69);}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float sine(float phase){
 static const auto lut=[](){std::array<float,4097> a{};for(int i=0;i<=4096;i++)a[i]=std::sin(i*tau/4096);return a;}();
 float x=frac(phase)*4096;int i=std::min(4095,int(x));return mix(lut[i],lut[i+1],x-i);
}
constexpr int bands=16, points=32;
struct Frame {
 float table[257]{};
 float freq[bands]{},mag[bands]{},harm[bands]{},rms=0;
};
struct Sound: Sample {
 std::vector<Frame> frames;
 float root=60;
 forge::Estimate analysis,hint;
 float oscillatorLevel=.18f;
 int suggested()const{return hint.pc>=0?hint.pc:(analysis.usable()?analysis.pc:-1);}
 float correction(int pc)const{return analysis.pc==pc&&analysis.confidence>.46f?float(std::round(analysis.cents)):0;}
 void scan(){
  analyse();
  analysis=forge::detect(l,r,rate);
  auto levels=energy;
  std::nth_element(levels.begin(),levels.begin()+levels.size()*3/4,levels.end());
  oscillatorLevel=clamp(levels[levels.size()*3/4]*1.65f,.018f,.34f);
  constexpr int n=2048;
  using C=std::complex<float>;
  std::array<C,n> a{};
  float votes[128]{};
  frames.resize(energy.size());
  for(int i=0;i<int(frames.size());i++){
   auto& f=frames[i];f.rms=energy[i];
   float base=float(rate)/std::max(period[i],1.f);
   if(confidence[i]>.55f)votes[std::clamp(int(69.5f+12*std::log2(base/440)),0,127)]+=confidence[i]*energy[i];
   int mid=int((i+.5)*l.size()/frames.size());
   float len=clamp(period[i],8,float(l.size()-1));
   for(int j=0;j<256;j++){
    float t=j/256.f;
    auto u=at(mid+len*t),v=at(mid+len*(t-1));
    f.table[j]=mix(.6f*u.l+.4f*u.r,.6f*v.l+.4f*v.r,drift::smooth(t));
   }
   f.table[256]=f.table[0];
   for(int j=0;j<n;j++){
    int k=std::clamp(mid+j-n/2,0,int(l.size())-1);
    a[j]=(.65f*l[k]+.35f*r[k])*(.5f-.5f*std::cos(tau*j/n));
   }
   for(int j=1,k=0;j<n;j++){
    int bit=n/2;while(k&bit){k^=bit;bit>>=1;}k^=bit;if(j<k)std::swap(a[j],a[k]);
   }
   for(int len=2;len<=n;len*=2){
    C step=std::polar(1.f,-tau/len);
    for(int j=0;j<n;j+=len){C w=1;for(int k=0;k<len/2;k++){
     C u=a[j+k],v=a[j+k+len/2]*w;a[j+k]=u+v;a[j+k+len/2]=u-v;w*=step;
    }}
   }
   float m[n/2+1];for(int j=0;j<=n/2;j++)m[j]=std::abs(a[j])*(4.f/n);
   for(int j=1;j<n/2;j++){
    if(m[j]<=m[j-1]||m[j]<m[j+1])continue;
    float peak=(j+.5f*(m[j-1]-m[j+1])/(m[j-1]+m[j+1]-2*m[j]-1e-10f))*float(rate)/n;
    int b=std::clamp(int(2*std::log2(peak/55)),0,15);
    if(m[j]>f.mag[b]){f.mag[b]=m[j];f.freq[b]=peak;}
   }
   for(int j=0;j<bands;j++){
    int k=int(base*(j+1)*n/rate+.5);
    if(k>0&&k<n/2)f.harm[j]=std::max({m[k-1],m[k],m[k+1]});
   }
  }
  auto best=std::max_element(votes,votes+128);if(*best>0)root=float(best-votes);
 }
};
enum Param {
 Engine,Level,Pan,Root,Tune,Lo,Hi,Enable,
 Atk,Dec,Sus,Rel,Velocity,KeyTrack,Fine,ReleaseOnly,
 Pos,Size,Rate,Spray,Reverse,Spread,Jitter,Shape,
 Travel,Speed,Depth,Seek,Start,End,Inertia,Offset,
 Link,Donor,Amount,Timbre,Stretch,Detune,Resonance,Noise,
 Lfo,Wave,Sync,Pulses,Steps,Chance,Chaos,Phase,
 Routes,Curve=Routes+24,Mask=Curve+points,BandRate=Mask+bands,BandPitch=BandRate+bands,Hybrid=BandPitch+bands,OscType,Unison,Air,Drift,Swirl,Oct,TableMix,Original,SourceError,Solo,Count
};
enum LaneVoiceParam { LocalVoice, LocalBlend, LocalTone, LocalShape, LocalMotion, LocalWidth, LocalRatio, LocalAlgo, LocalFeedback, LocalCount };
enum Master {
 Volume,Voices,Glide,Bend,Wheel,Cents,Pressure,Slide,
 Filter,Cutoff,Q,Drive,Fold,Crush,Comb,Feedback,
 Chorus,Delay,Shimmer,Freeze,Room,Decay,Width,Order,
 X,Y,Morph,Variation,Seed,Lock,Octave,Legato,
 Knobs,Scenes=Knobs+8,MotionTime=Scenes+32,MotionRun,PathX,PathY=PathX+64,Insert=PathY+64,Wow=Insert+8,ShiftWet,Formant,Imprint,Phaser,Diffusion,SplitDrive,Rotate,
 Wobble,PitchShift,Vowel,IRPos,IRSource,Sweep,DiffuseTail,Post,BlendXY,TargetKey,AutoTune,Bloom,BloomTime,Pin,PinPosition=Pin+4,Touch=PinPosition+4,TouchPosition=Touch+4,RecipeGain=TouchPosition+4,
 PlayFeel,ChangeTime,Finder,FindX,FindY,FindWidth,FindHeight,ColourXY,
 SeekMotion,SeekSeconds,SeekRange,SeekGlide,HomeOn,HomeX,HomeY,HomeWidth,HomeHold,HomeTravel,HomeEdge,SeekMix,
 WidthLaw,WidthAmount,WidthSpeed,ClickKeys,ProbeWidth,ProbeEnter,ProbeExit,SeekBright,
 SeekSync,ProbeOn,ProbeX,ProbeY,MouseGate,Mosaic,Spectra,SpectraPair,TileMode,GlassMode,ReturnUnit,ReturnFire,TileBypass,GlassBypass,SeekFade,
 VoiceModel,VoiceDepth,VoiceColour,VoiceShape,VoiceDrift,VoiceRate,VoiceWidth,VoiceBody,
 ScrubGlide,ScrubFade,MatchStyle,Enhanced,Living,LifeTime,LocalStart,Total=LocalStart+4*LocalCount
};
#include "Seeker.h"
struct Patch {float layer[4][Count]{},main[Total]{};};
struct Expression {float bend=0,pressure=0,slide=.5f,wheel=0;};
struct Grain {double pos=0,inc=0;float pan=0,phase=1,step=0;int bank=0;double regionLo=0,regionSpan=0;};
struct PadOscillator {
 float phase[4]{},low[4]{},scan=0,driftPhase=0,frequency=0,proportion=0;
 float octave=1,ratioL=1,ratioR=1,bright=0,width=0,toneMix=0;
 bool started=false;
 // Polynomial bandlimited step for free-running saw and pulse.
 static float blep(float t,float dt){
  if(t<dt){float q=t/dt;return q+q-q*q-1;}
  if(t>1-dt){float q=(t-1)/dt;return q*q+q+q+1;}
  return 0;
 }
 void setup(const float* p,float hzBase,float sr,drift::RNG& random){
  if(!started){
   started=true;
   for(auto& x:phase)x=random.unit();
   driftPhase=random.unit();proportion=p[Hybrid];
   frequency=hzBase*ratio(12*p[Oct])/sr;
  }
  octave=ratio(12*p[Oct]);
  driftPhase=frac(driftPhase+(32/sr)*(.023f+.18f*p[Drift]));
  float bend=p[Drift]*.07f*sine(driftPhase);
  ratioL=ratio(-p[Unison]*.01f+bend);
  ratioR=ratio(p[Unison]*.01f+bend*.83f);
  width=clamp(p[Spread]);toneMix=clamp(p[TableMix]);
  bright=clamp(.024f+.77f*p[Air]*p[Air]*(1+.53f*sine(driftPhase+.23f)*p[Swirl]),.01f,.99f);
 }
 Stereo next(const Sound& sample,const float* p,float pos,float hzBase,float sr,float fm){
  float target=hzBase*octave/sr;
  frequency+=.008f*(target-frequency);
  proportion+=.004f*(p[Hybrid]-proportion);
  if(proportion<.00001f&&p[Hybrid]==0)return {};
  float time=pos*(sample.frames.size()-1);
  if(!primed){scan=time;primed=true;}
  scan+=.0016f*(time-scan);
  int a=std::clamp(int(scan),0,int(sample.frames.size())-1),b=std::min(a+1,int(sample.frames.size())-1);
  float samples[4];
  for(int j=0;j<4;j++){
   float u=j<2?(j?ratioR:ratioL):1.f;
   float freq=frequency*u*(j==3?.5f:1.f)*fm;
   float dt=clamp(std::abs(freq),.000001f,.48f);
   float t=phase[j]=frac(phase[j]+std::copysign(dt,freq));
   float body=sine(t);
   if(j!=3){
    switch(int(p[OscType])){
     case 0:body=.64f*body+.24f*sine(2*t)*clamp((.245f-dt)*40)+.12f*sine(3*t)*clamp((.165f-dt)*40);break;
     case 1:body=2*t-1-blep(t,dt);break;
     case 2:body=.73f*((t<.5f?1.f:-1.f)+blep(t,dt)-blep(frac(t+.5f),dt));break;
     case 3:body=1-4*std::abs(.5f-t);break;
     default:break;
    }
    if(toneMix>0){
     float k=t*256;int i=std::min(255,int(k));
     auto at=[&](const Frame& frame){return mix(frame.table[i],frame.table[i+1],k-i);};
     float wave=mix(at(sample.frames[a]),at(sample.frames[b]),scan-a);
     float wavemix=toneMix*clamp((.16f-dt)*8);
     body=mix(body,clamp(wave/sample.oscillatorLevel,-1.7f,1.7f),wavemix);
    }
   }
   float v=body*clamp((.48f-dt)*14);
   low[j]+=bright*(v-low[j]);samples[j]=low[j];
  }
  float centre=.55f*samples[2]+.23f*samples[3]+.38f*(samples[0]+samples[1]);
  float side=.36f*width*(samples[0]-samples[1]);
  return Stereo{centre+side,centre-side}*(sample.oscillatorLevel*1.25f);
 }
 bool primed=false;
};
#include "Textures.h"
#include "Voicing.h"
#include "Voices31.h"
struct Layer {
 MosaicCloud tiles;
 PadOscillator pad;
 PadVoice timbre;
 LaneSynth local;
 drift::RNG oscillatorRng;
 Grain grains[24];
 float scanPos[bands]{},smoothInc[bands]{};
 float osc[bands]{},amp[bands]{},inc[bands]{},target[bands]{},memory[bands]{},quad[bands]{};
 float levelSmooth=0,panSmooth=0;
 float env=0,release=0,age=0,clock=0,position=0,velocity=0,walk=0,random=0,lfo=0,cycle=0;
 float last=0,follow=0,tone=0,pan=0,gain=0,hzNote=0,pitch=1,win=0,blend=0;
 float p[Count]{};
 float attackLimit=10,releaseLimit=20,decayLimit=10,sustainLimit=1;
 bool seeking=false;
 drift::RNG tileRng;
 unsigned emissions=0;
 float mosaic=0;
 float tile(const Sound& s,float anchor){
  const auto phase=emissions++%4;
  if(mosaic<=0||emissions==1)return anchor;
  const float radius=std::max(.005f,.5f*p[Spray]);
  const float lo=seeking?p[Start]:std::max(p[Start],position-radius);
  const float hi=seeking?p[End]:std::min(p[End],position+radius);
  // The original MonoCloud cycle. Keep analysis and random draws local to this cloud.
  return drift::descriptorAnchor(s,drift::Slot{},anchor,mosaic,.5f,tileRng,lo,hi,
                                 phase==0||phase==3?11:13);
 }
 void articulation(int feel,bool handoff,float seconds){
  if(handoff)attackLimit=.66f*seconds;
  if(feel==3){attackLimit=.11f;releaseLimit=1.1f;}
  if(feel==4){attackLimit=.009f;releaseLimit=.27f;}
  if(feel==5){attackLimit=.004f;decayLimit=.42f;sustainLimit=.18f;releaseLimit=.19f;}
 }
 int frame=0,mode=-1;
 drift::RNG rng;
 void control(const Sound& s,const Sound* donor,const float* config,const float* global,const float* macros,
              Expression e,float note,float vel,float sr,float bpm,float dt,float explore,int chord,const SeekWindow* region=nullptr,int lane=0,bool snap=false){
  std::copy_n(config,Count,p);mosaic=global[TileBypass]?0:global[Mosaic];tiles.style=int(global[TileMode]);
  p[Atk]=std::min(attackLimit,p[Atk]);p[Dec]=std::min(decayLimit,p[Dec]);p[Sus]=std::min(sustainLimit,p[Sus]);
  if(global[ColourXY]){
   p[Hybrid]=mix(p[Hybrid],1.f,macros[0]);p[Hybrid]*=1-macros[1];
   p[TableMix]=mix(p[TableMix],1.f,macros[2]);
   p[Air]=mix(p[Air],1.f,macros[3]);p[Timbre]=mix(p[Timbre],1.f,macros[3]);
   p[Air]*=1-.88f*macros[4];p[Timbre]*=1-.85f*macros[4];
   p[Spray]=mix(p[Spray],.55f,macros[5]);p[Spread]=mix(p[Spread],1.f,macros[5]);
   p[Pos]=mix(p[Pos],.82f,macros[6]);p[Depth]*=1-macros[6];
   p[Unison]=mix(p[Unison],24.f,macros[7]);
  }
  bool wasSeeking=seeking;seeking=region!=nullptr;
  if(wasSeeking!=seeking)clock=0;
  if(seeking){
   float lo=p[Start],span=std::max(.0001f,p[End]-lo),w=region->width;
   float size=std::min(w,span);
   p[Start]=lo+clamp(region->x-.5f*size-lo,0,span-size);
   p[End]=p[Start]+size;explore=region->edge?0.f:.5f;
  }
  float speed=p[Speed]*(p[Sync]?bpm/60:1);
  if(explore<0)cycle+=dt*speed;
  lfo=frac(lfo+dt*p[Lfo]*(p[Sync]?bpm/60:1));
  float t=frac(lfo+p[Phase]),path=frac(cycle+p[Offset]);
  int step=int(t*p[Steps]);
  if(age==0||step!=int(frac(t-dt*p[Lfo]*(p[Sync]?bpm/60:1))*p[Steps])){
   random=rng.unit()<=p[Chance]?rng.bipolar():0;
   walk=clamp(walk+random*p[Chaos],-1,1);
  }
  float wave[]={sine(t),1-4*std::abs(t-.5f),2*t-1,t<.5f?1.f:-1.f,random,walk,
   (step*int(p[Pulses]))%std::max(1,int(p[Steps]))<p[Pulses]&&random!=0?1.f:0.f,p[Curve+std::min(31,int(t*32))]*2-1};
  float mod[]={wave[int(p[Wave])],env,vel,e.pressure,e.slide*2-1,e.wheel,random,walk,follow,
   (note-60)/60,float(chord-1)/8,macros[0],macros[1],macros[2],macros[3],macros[4],macros[5],macros[6],macros[7]};
  constexpr int destinations[]={Pos,Size,Rate,Spray,Reverse,Spread,Jitter,Shape,Level,Pan,Tune,Timbre,Stretch,Resonance,Noise,Amount,Depth,Detune};
  constexpr float ranges[]={1,450,90,1,1,1,12,1,1,2,24,1,2,1,1,1,1,1};
  for(int i=Routes;i<Curve;i+=3){
   int d=int(p[i+1]);p[destinations[d]]+=mod[int(p[i])]*ranges[d]*p[i+2];
  }
  if(region&&region->scatter)p[Spray]=p[End]-p[Start];
  float x=path*31;int k=std::min(30,int(x));
  float traj[]={0.f,path,1-path,.5f-.5f*sine(path+.25f),mix(p[Curve+k],p[Curve+k+1],x-k),walk,random,
                clamp(cycle),1-std::exp(-6*cycle)*std::cos(cycle*12)};
  float start=p[Start],end=std::max(start+.0001f,p[End]);p[End]=end;
  float wanted=clamp(p[Pos]+traj[int(p[Travel])]*p[Depth]+e.wheel*global[Wheel]+(e.slide-.5f)*global[Slide]+global[Variation]*random*.2f);
  if(explore>=0)wanted=explore;
  wanted=mix(start,end,wanted);
  int count=int(s.frames.size());
  frame=std::min(count-1,int(wanted*count));
  if(explore<0&&(p[Seek]||p[Engine]==7)){
   float best=-1e9f;int winner=frame;
   for(int j=std::max(0,frame-12);j<=std::min(count-1,frame+12);j++){
    if(j<float(count)*start-1||j>float(count)*end)continue;
    float scores[]={0,s.confidence[j],1-s.confidence[j],s.bright[j],1-s.bright[j],s.onset[j],s.energy[j]};
    float score=scores[p[Engine]==7?5:int(p[Seek])]-.013f*std::abs(j-frame);
    if(score>best){best=score;winner=j;}
   }
   wanted=clamp((winner+.5f)/count,start,end);
  }
  if(explore>=0){velocity=0;p[Inertia]=0;}
  if(age==0||snap)position=wanted;
  velocity+=(wanted-position)*clamp(dt/(.001f+p[Inertia]*.14f));
  velocity*=.1f+.78f*p[Inertia];
  position=clamp(p[Inertia]==0?wanted:position+velocity,start,end);
  if(snap){
   win=position*(count-1);pad.scan=win;
   for(auto& x:scanPos)x=position;
  }
  frame=std::min(count-1,int(position*count));
  float shift=(note-p[Root])*p[KeyTrack]+p[Tune]+p[Fine]*.01f+e.bend*global[Bend]+global[Octave]*12;
  pitch=ratio(shift);
  int pc=int(p[Original])-1;
  float source=pc<0?p[Root]:p[Root]-float(forge::closest(pc,int(p[Root])%12))+.01f*p[SourceError];
  hzNote=hz(source+shift);
  local.advance(global,lane,dt,float(oscillatorRng.x>>8)/16777216.f);
  if(local.life>0){
   hzNote*=ratio(.048f*local.life*local.slow);
   p[Timbre]=clamp(p[Timbre]+.14f*local.life*local.slow);
   p[Pan]+=local.life*.13f*local.sway;
   p[Unison]=clamp(p[Unison]+local.life*2.4f*local.breath,0,35);
   p[TableMix]=clamp(p[TableMix]+.13f*local.life*local.sway);
   p[Air]=clamp(p[Air]+.11f*local.life*local.slow);
  }
  pad.setup(p,hzNote,sr,oscillatorRng);
  timbre.control(s.frames[frame],global,p,pad,sr,global[Enhanced]?global+LocalStart+lane*LocalCount:nullptr);
  local.control(s.frames[frame],global,p,lane,hzNote,sr,pad);
  gain=clamp(p[Level],0,2)*mix(1,vel,p[Velocity])*(1+global[Pressure]*e.pressure);
  pan=clamp(p[Pan],-1,1);
  blend=clamp(p[Amount]);
  if(mode!=int(p[Engine])){for(auto& a:osc)a=0;for(auto& a:incState)a=0;mode=int(p[Engine]);clock=0;for(auto& g:grains)g.phase=1;}
  if(mode>=1&&mode<=5&&mode!=2){
   
   const Frame& b=donor?donor->frames[std::min(int(donor->frames.size())-1,int(position*donor->frames.size()))]:s.frames[frame];
   for(int j=0;j<bands;j++){
    if(age==0)scanPos[j]=position;
    if(explore>=0||p[BandRate+j]==1)scanPos[j]=position;
    else scanPos[j]=start+(end-start)*frac((scanPos[j]-start)/(end-start)+dt*speed*p[BandRate+j]);
    const Frame& a=s.frames[std::min(count-1,int(scanPos[j]*count))];
    float freq=hzNote*(j+1);
    float strength=a.harm[j];
    if(mode==1||mode==4){
     freq=a.freq[j]*pitch;strength=a.mag[j];
     if(mode==4)freq=mix(freq,hzNote*std::max(1.f,std::round(freq/hzNote)),clamp(p[Timbre]));
    }
    if(mode==5){freq=hzNote*(j+1)*std::sqrt(1+.04f*clamp(p[Timbre])*j*j);strength=.45f/(1+j*.5f);}
    if(p[Link]==4)strength=mix(strength,b.mag[j],blend);
    if(p[Link]==5)strength=mix(strength,b.harm[j],blend);
    freq*=ratio(p[BandPitch+j])*std::pow(float(j+1),clamp(p[Stretch],.25f,3.f)-1)*ratio(p[Detune]*.01f*(j%2?1:-1));
    if(freq>sr*.46f||freq<12){strength=0;freq=0;}
    inc[j]=freq/sr;
    if(!smoothInc[j])smoothInc[j]=inc[j];
    target[j]=strength*p[Mask+j]*std::exp2((clamp(p[Timbre])-.5f)*j*.3f);
    if(mode==5){memory[j]=sine(inc[j]+.25f);quad[j]=sine(inc[j]);}
   }
  }
 }
 Stereo render(const Sound& s,float sr,bool released,float other){
  age+=1/sr;
  if(released)env=std::max(0.f,env-release);
  else env=age<p[Atk]?age/p[Atk]:mix(1,p[Sus],clamp((age-p[Atk])/p[Dec]));
  int n=int(s.l.size());Stereo out{};
  float fm=p[Link]==3?clamp(1+other*blend*5,-4,6):1;
  if(mode==0||mode>=6||mode==5){
   if((clock-=1)<=0){
    clock=sr/clamp(p[Rate],.25f,180.f);
    for(auto& g:grains)if(g.phase>=1){
     float jitter=rng.bipolar()*p[Jitter];
     g.inc=pitch*s.rate/sr*ratio(jitter)*(rng.unit()<p[Reverse]?-1:1);
     g.bank=drift::kernels().bank(g.inc);
     float length=sr*.001f*clamp(p[Size],4,1000);
     if(mode==6){g.inc*=ratio(std::round(rng.bipolar()*2)*12);g.bank=drift::kernels().bank(g.inc);length*=.25f+.75f*rng.unit();clock*=.12f+.88f*rng.unit();}
     if(mode==7||mode==5)length=std::min(length,.09f*sr);
     g.step=1/length;g.phase=0;g.pan=rng.bipolar()*clamp(p[Spread]);
     float rawCentre=position+rng.bipolar()*clamp(p[Spray])*.5f;
     g.pos=(tiles.style==3?tile(s,rawCentre):rawCentre)*n;
     // Each grain completes inside the region where it was born, even during a drag.
     g.regionLo=seeking?p[Start]*n:0;g.regionSpan=seeking?std::max(1.,double(p[End]*n)-g.regionLo):0;
     if(mode!=7)g.pos-=length*g.inc*.5;
     break;
    }
   }
   float power=0;double low=p[Start]*n,span=std::max(1.,double(p[End]*n-low));
   for(auto& g:grains)if(g.phase<1){
    float w=sine(.5f*g.phase);w=mix(w*w,std::min(1.f,w*6),clamp(p[Shape]));
    if(mode==7)w=std::min(1.f,g.phase*100)*(1-g.phase)*(1-g.phase);
     double xf=std::min(.008*s.rate,.17*span);
    auto v=g.regionSpan>0?s.loop(g.pos-g.regionLo,g.regionLo,g.regionSpan,std::min(.008*s.rate,.17*g.regionSpan),g.bank):s.loop(g.pos-low,low,span,xf,g.bank);
    out.l+=v.l*w*(1-g.pan);out.r+=v.r*w*(1+g.pan);power+=w*w;
    g.phase+=g.step;g.pos+=g.inc*fm;
   }
   out=out*(1/std::sqrt(std::max(1.f,power)));
  }
  if(mode==2){
   float index=position*(s.frames.size()-1);
   if(age<=1.01f/sr)win=index;
   win+=clamp(280.f/sr)*(index-win);
   int j=std::clamp(int(win),0,int(s.frames.size())-1);
   osc[0]=frac(osc[0]+std::min(.46f,hzNote/sr)*fm);
   float phase=256*osc[0];int k=std::min(255,int(phase));
   auto read=[&](const Frame& f){return mix(f.table[k],f.table[k+1],phase-k);};
   float wave=mix(read(s.frames[j]),read(s.frames[std::min(j+1,int(s.frames.size())-1)]),win-j);
   out={wave,wave};
  }else if(mode>=1&&mode<=5&&mode!=2){
   float sum=0,exc=(out.l+out.r)*.5f;
   for(int j=0;j<bands;j++){
    amp[j]+=.003f*(target[j]-amp[j]);
    if(mode==5){
     float damp=.96f+.03985f*clamp(p[Resonance]);
     float y=osc[j]*memory[j]-incState[j]*quad[j];
     incState[j]=damp*(osc[j]*quad[j]+incState[j]*memory[j]);
     osc[j]=damp*y+.045f*exc;
     sum+=amp[j]*osc[j];
    }else{smoothInc[j]+=.005f*(inc[j]-smoothInc[j]);osc[j]=frac(osc[j]+smoothInc[j]*fm);sum+=amp[j]*sine(osc[j]);}
   }
   out={sum,sum};
  }
  auto synth=pad.next(s,p,position,hzNote,sr,fm);
  if(timbre.running&&pad.proportion>.00001f)synth=timbre.process(synth,s,pad,fm,age);
  if(pad.proportion>.00001f)synth=local.process(synth,s,pad,fm);
  out=out*sine(.25f*(1-pad.proportion))+synth*sine(.25f*pad.proportion);
  if(mosaic>0||tiles.depth>0)
   out=tiles.process(out,s,sr,pitch,position,p,seeking,tiles.style==3?0:mosaic);
  if(p[Link]==1)out=out*mix(1,other*3,blend);
  if(p[Link]==2)out=out*mix(1,clamp(std::abs(other)*5),blend);
  if(p[Link]==6)out=out+Stereo{other,other}*(blend*std::exp(-age*32));
  if(p[Link]==7)out=out*(1-blend*clamp(std::abs(other)*6));
  float dust=rng.bipolar()*clamp(p[Noise])*s.energy[frame];
  float bright=.008f+.992f*clamp(p[Timbre])*clamp(p[Timbre]);
  tone+=bright*(out.l+dust-tone);right+=bright*(out.r+dust-right);
  last=(tone+right)*.5f*env;follow+=.002f*(clamp(std::abs(last)*5)-follow);
  if(age<=1.01f/sr){levelSmooth=gain;panSmooth=pan;}
  levelSmooth+=.012f*(gain-levelSmooth);panSmooth+=.012f*(pan-panSmooth);
  return {tone*levelSmooth*env*(1-panSmooth),right*levelSmooth*env*(1+panSmooth)};
 }
 float incState[bands]{},right=0;
};
// One outgoing reader per lane, active only across discontinuous moves.
// Neither the recorder nor the host gets a second stream of interpolated gestures.
struct ScrubReader {
 Layer outgoing;
 float x=-1,lastTarget=-1,remaining=0,step=0;
 bool resetRead=false;
 float update(float target,Layer& current,const float* cfg,float glide,float fade,float rate){
  resetRead=false;
  if(glide<=0){x=lastTarget=target;return target;}
  float region=std::max(.0001f,cfg[End]-cfg[Start]);
  float here=clamp((current.position-cfg[Start])/region);
  bool touch=target>=0;
  bool enter=touch&&x<0,leave=!touch&&x>=0;
  bool jump=touch&&(enter?std::abs(target-here)>.035f:std::abs(target-lastTarget)>.165f);
  if(current.age>0&&(leave||jump)){
   // Finish an in-flight handoff before accepting a new discontinuity.
   if(remaining>0)return x;
   outgoing=current;remaining=1;step=1/(rate*std::max(.008f,fade));
   current.velocity=0;resetRead=true;
   // Old grains keep playing in the outgoing reader. Start incoming
   // grains only at the new destination, without traversing the gap.
   current.clock=0;
   for(auto& grain:current.grains)grain.phase=1;
   current.tiles.reset();
   x=target;
  }else if(enter)x=current.age==0?target:here;
  lastTarget=target;
  if(touch)x=Seeker::follow(x,target,32.f/rate,glide);
  else x=-1;
  return x;
 }
 Stereo blend(Stereo incoming,const Sound& source,float rate,bool up,float link,const Layer& live){
  if(remaining<=0)return incoming;
  outgoing.release=live.release;
  Stereo a=outgoing.render(source,rate,up,link);
  float f=drift::smooth(remaining);
  remaining=std::max(0.f,remaining-step);
  return a*f+incoming*(1-f);
 }
};
struct Voice {
 ScrubReader scrub[4];
 Layer layer[4],away[4],normal[4];
 // Keep the outgoing readers alive during the handover. Reverse in place
 // on a second toggle, with no new note, envelope or effect-rack reset.
 double seekMix=0;
 bool dual=false;
 float coherence=0,pathEnergy=0;
 void startFade(bool entering){
  dual=true;coherence=pathEnergy=0;
  for(int i=0;i<4;i++){
   normal[i]=layer[i];
   auto& incoming=entering?layer[i]:normal[i];
   for(auto& grain:incoming.grains)grain.phase=1;
   incoming.tiles.reset();incoming.clock=0;
   incoming.velocity=0;
  }
 }
 void finishFade(){
  if(seekMix<=0)for(int i=0;i<4;i++)layer[i]=normal[i];
  dual=false;
 }

 Seeker seeker;
 bool mouse=false,awayReady=false;
 float hand[4]{},alt[4]{},dest[4]{},altDest[4]{};
 int key=-1,ch=0;
 bool up=false,held=false;
 float fade=1,fadeStep=0;
 void handoff(float seconds,float rate){
  if(!fadeStep)fadeStep=1/(rate*seconds);
 }
 float note=0,vel=0,pressure=0;
 uint64_t stamp=0,born=0;
 Stereo last{};
};
#include "ColourRack.h"
#include "Bloom.h"
struct Rack {
 BloomTank tank;
 ColourRack inserts;
 drift::SpaceRack space;
 std::vector<Stereo> line;
 int ix=0,skip=0;
 float phase=0,cut=0,volume=-1;
 Stereo lo{},bp{},held{},prev{},hp{};
 void prepare(float sr){volume=-1;tank.prepare(sr);inserts.prepare(sr);space.prepare(sr);line.assign(int(sr*2),{});ix=0;lo=bp=held=prev=hp={};}
 Stereo process(Stereo v,const float* g,float sr){
  if(!g[Post])v=inserts.process(v,g,sr);
  auto dirt=[&](float x){
   if(g[Drive]>0)x=std::tanh(x*(1+12*g[Drive]));
   if(g[Fold]>0)x=mix(x,sine(x*(.25f+g[Fold])),g[Fold]);
   return x;
  };
  auto filter=[&](float x,float& low,float& band){
   float k=2-1.93f*g[Q],b=(band+cut*(x-low))/(1+cut*(cut+k));
   float l=low+cut*b;band=2*b-band;low=2*l-low;
   return g[Filter]==1?l:g[Filter]==2?b:g[Filter]==3?x-l-k*b:g[Filter]==4?x-k*b:x;
  };
  if(g[Order]==0)v={dirt(v.l),dirt(v.r)};
  v={filter(v.l,lo.l,bp.l),filter(v.r,lo.r,bp.r)};
  if(g[Order]!=0)v={dirt(v.l),dirt(v.r)};
  if(--skip<=0){held=v;skip=1+int(g[Crush]*31);}
  v=held;
  int n=int(line.size());
  auto tap=[&](float sec){return line[(ix+n-int(sr*sec))%n];};
  phase=frac(phase+.32f/sr);
  Stereo c=tap(.0073f),a=tap(.018f+.004f*sine(phase)),b=tap(.021f+.005f*sine(phase+.4f));
  auto room=tap(.071f)+tap(.091f)*.65f+tap(.113f)*.4f;
  auto echo=c*g[Comb]+room*(g[Room]*.42f);
  line[ix]={std::tanh(v.l+echo.r*(.18f+.24f*g[Feedback])+.1f*g[Decay]*room.r),
            std::tanh(v.r+echo.l*(.18f+.24f*g[Feedback])+.1f*g[Decay]*room.l)};
  ix=(ix+1)%n;
  v+=echo+Stereo{a.l,b.r}*(g[Chorus]*.75f);
  v=space.process(v,g[Freeze],g[Shimmer],g[Delay]);
  v=tank.tick(v,g[Bloom]);
  if(g[Post])v=inserts.process(v,g,sr);
  float mid=(v.l+v.r)*.5f,side=(v.l-v.r)*.5f*g[Width];
  Stereo next{mid+side,mid-side};
  hp=next+prev*(-1)+hp*.998f;prev=next;
  float targetGain=g[Volume]*g[RecipeGain];
  if(volume<0)volume=targetGain;
  volume+=.01f*(targetGain-volume);
  return {drift::softLimit(hp.l*volume),drift::softLimit(hp.r*volume)};
 }
};
// One stereo analysis bus for the instrument. Each lane is rendered only once.
struct SpectraBus {
 std::unique_ptr<drift::SpectralMemory> memory;
 float amount=0;
 int partner[4]{};
 bool paired=false;
 int style=0;
 float sourcePower=0,sidePower=0,wetPower=0,sideGain=1,wetGain=1,link=0,activity=0;
 float smoothing=.001f,tracking=.001f,join=0;
 Stereo previousSide{},fromSide{};

 void prepare(float sr){
  memory=std::make_unique<drift::SpectralMemory>();memory->prepare(sr);amount=0;
  smoothing=1-std::exp(-1/(.045f*sr));tracking=1-std::exp(-1/(.018f*sr));
 }
 void route(const Patch& p,const Sound* const* sounds,bool solo){
  int prev[4];std::copy_n(partner,4,prev);
  style=int(p.main[GlassMode]);int choice=int(p.main[SpectraPair]);
  bool use[4];int first=-1;
  for(int i=0;i<4;i++){
   use[i]=sounds[i]&&p.layer[i][Enable]&&(!solo||p.layer[i][Solo]);
   if(use[i]&&first<0)first=i;
  }
  paired=false;
  for(int i=0;i<4;i++){
   partner[i]=-1;
   if(!use[i]||choice==5)continue;
   if(choice){if(use[choice-1])partner[i]=choice-1;}
   else for(int j=1;j<4;j++){
    int next=(i+j)%4;
    if(use[next]){partner[i]=next;break;}
   }
   paired|=partner[i]>=0;
  }
  // With no spatial source mix, use the second available recording as the imprint.
  if(!choice&&first>=0&&!p.main[Finder]&&!p.main[BlendXY])
   for(int i=0;i<4;i++)if(use[i])partner[i]=partner[first];
  if(!std::equal(prev,prev+4,partner)&&amount>0&&style!=2){
   join=1;fromSide=previousSide;
  }
 }
 Stereo process(Stereo dry,Stereo side,float target,float sr){
  if(!amount&&target>0){
   memory->reset();sourcePower=sidePower=wetPower=link=activity=0;
   sideGain=wetGain=1;join=0;previousSide={};
  }
  amount+=clamp(target-amount,-50/sr,50/sr);
  if(amount<=0){amount=activity=0;return dry;}
  if(style!=2){
   if(join>0){
    float f=drift::smooth(join);side=side*(1-f)+fromSide*f;join-=1/(.009f*sr);
   }
   previousSide=side;
   // Follow the actual sound of the partner, including partials absent in
   // the carrier. Do not turn silence or noise-floor sources into loud pads.
   auto power=[](Stereo x){return .5f*(x.l*x.l+x.r*x.r);};
   sourcePower+=tracking*(power(dry)-sourcePower);
   sidePower+=tracking*(power(side)-sidePower);
   float match=std::sqrt(sourcePower/(sidePower+1.e-9f));
   sideGain+=smoothing*(clamp(match,0.f,1.8f)-sideGain);
   float goal=paired?clamp(sidePower*1.e7f)*clamp(sourcePower*1.e7f):0.f;
   link+=tracking*(goal-link);
   Stereo donor=side*sideGain;
   float cross=amount*link;
   // A short spectral trail remains tied to a moving target. Prism also
   // moves a copy up one octave. The phase-vocoder never freezes its input.
   float pitchShift=style==1?2.f:1.f;
   float hold=mix(.75f,.43f,link)*amount;
   auto z=memory->tick(dry.l,dry.r,pitchShift,hold,cross,.38f*amount,true,
                       donor.l,donor.r,paired,.84f*cross,style==1?.25f:0.f);
   Stereo spectral{z[0],z[1]};
   wetPower+=tracking*(power(spectral)-wetPower);
   wetGain+=smoothing*(clamp(std::sqrt(sourcePower/(wetPower+1.e-9f)),.6f,2.6f)-wetGain);
   float ready=clamp((float(memory->frameCount())-4.f)/4.f);
   // Retain dry attack during FFT warm-up.
   float send=style==1?.30f:.84f;
   float balance=send*cross;
   float wash=amount*ready*(style==1?.87f:mix(.92f,.49f,link));
   Stereo wet=spectral*(wetGain*sine(.25f*wash));
   float focus=sine(.25f*(1-wash));
   wet+=donor*(focus*sine(.25f*balance));
   activity=std::max(activity*.999f,std::abs(wet.l)+std::abs(wet.r));
   return dry*(focus*sine(.25f*(1-balance)))+wet;
  }
  // Full travel stays live. The legacy processor's freeze threshold is .995.
  auto wet=memory->tick(dry.l,dry.r,1.f,paired?.52f*amount:std::min(.99f,amount),
                        paired?amount:0.f,0,true,side.l,side.r,paired,paired?.72f*amount:0.f);
  float f=.78f*amount*clamp((float(memory->frameCount())-4.f)/4.f);
  activity=std::max(activity*.999f,f*(std::abs(wet[0])+std::abs(wet[1])));
  return dry*(1-f)+Stereo{wet[0],wet[1]}*f;
 }
};
struct Synth {
 SpectraBus spectra;
 Patch patch;
 Rack rack;
 Voice voice[32];
 Expression exp[17]{};
 bool pedal[17]{};
 const Sound* sound[4]{};
 float sr=48000,bpm=120,macros[8]{},explore[4]{-1,-1,-1,-1};
 int tick=0;
 float normalWeight[4]{1,1,1,1},normalGoal[4]{1,1,1,1};
 float weights[4]{1,1,1,1},want[4]{1,1,1,1};
 float motionPhase=0,actualX=0,actualY=0;
 uint64_t stamp=0,framesPlayed=0;
 Stereo tail{};
 void prepare(float rate){
  sr=rate;spectra.prepare(sr);rack.prepare(sr);(void)sine(0);(void)drift::kernels();panic();
 }
 void panic(){spectra.amount=spectra.activity=0;for(auto& v:voice)v.key=-1;for(auto& e:exp)e={};for(auto& p:pedal)p=false;tail={};tick=0;}
 bool adaptive()const{return patch.main[PlayFeel]==1||patch.main[PlayFeel]==2;}
 void release(Voice& v){
  if(v.up)return;
  v.up=true;
  if(adaptive())for(auto& newer:voice)
   if(newer.key>=0&&!newer.up&&newer.stamp>v.stamp&&newer.born-v.born>uint64_t(.08f*sr)){v.handoff(patch.main[ChangeTime],sr);break;}
  for(int i=0;i<4;i++){
   auto& l=v.layer[i];l.release=l.env/(sr*std::min(l.releaseLimit,patch.layer[i][Rel]));
   if(patch.layer[i][ReleaseOnly]){l.age=0;l.env=1;l.release=1/(sr*std::min(l.releaseLimit,patch.layer[i][Rel]));}
  }
  if(v.dual)for(int i=0;i<4;i++)v.normal[i].release=v.layer[i].release;
  if(v.awayReady)for(int i=0;i<4;i++)v.away[i].release=v.layer[i].release;
  tick=0;
 }
 void off(int key,int ch){
  for(auto& v:voice)if(v.key==key&&v.ch==ch){if((pedal[ch]||pedal[1])&&!(ch==0&&adaptive()))v.held=true;else release(v);}
 }
 void sustain(int ch,bool on){
  pedal[ch]=on;
  if(!on)for(auto& v:voice)if(v.key>=0&&v.held&&!pedal[1]&&!pedal[v.ch])release(v);
 }
 void replay(){
  for(auto& v:voice)if(v.key>=0&&!v.up)v.seeker.restart=true;
  tick=0;
 }
 void on(int key,int ch,float vel,bool mouse=false){
  auto g=patch.main;
  int cap=std::clamp(int(g[Voices]),1,32);
  int feel=int(g[PlayFeel]);bool handoff=false;
  if(adaptive())for(auto& prev:voice)if(prev.key>=0){
   if(prev.up||prev.ch==0||feel==2){
    prev.handoff(g[ChangeTime],sr);handoff=true;
   }else if(!prev.held&&framesPlayed-prev.born>uint64_t(.08f*sr))handoff=true;
  }
  Voice* pick=voice;
  for(int i=0;i<cap;i++){
   auto& v=voice[i];
   if(v.key<0){pick=&v;break;}
   if((v.up&&!pick->up)||(v.up==pick->up&&v.stamp<pick->stamp))pick=&v;
  }
  Voice& v=*pick;
  if(cap==1&&g[Legato]&&!adaptive()&&v.key>=0&&!v.up&&v.mouse==mouse){v.key=key;v.ch=ch;v.vel=vel;v.held=false;if(g[Finder]&&g[HomeOn])v.seeker.restart=true;tick=0;return;}
  if(v.key>=0)tail+=v.last;
  float old=v.key<0?float(key):v.note;
  v=Voice{};v.note=g[Glide]?old:float(key);v.key=key;v.ch=ch;v.vel=vel;v.stamp=++stamp;v.born=framesPlayed;
  v.mouse=mouse;v.seeker.instant=mouse&&g[ProbeOn];v.seeker.rng.x=1+uint32_t(stamp)*747u;
  for(auto& l:v.layer){l.articulation(feel,handoff,g[ChangeTime]);if(mouse){l.attackLimit=.024f;l.releaseLimit=.23f;}}
  for(int i=0;i<4;i++)v.layer[i].rng.x=1+uint32_t(g[Seed])+113*i+key*31+uint32_t(g[Lock]?0:stamp*57);
  for(int i=0;i<4;i++)v.layer[i].oscillatorRng.x=v.layer[i].rng.x^0x8b9f2199u;
  for(auto& l:v.layer){
   l.tileRng.x=l.rng.x^0x56b61f3du;
   l.tiles.random.x=l.rng.x^0x5b8d2633u;
  }
  tick=0;
 }
 Stereo next(){
  auto g=patch.main;
  int cap=int(g[Voices]),chord=0;
  if(!tick){
   for(int i=0;i<32;i++){
    if(i>=cap&&voice[i].key>=0){tail+=voice[i].last;voice[i].key=-1;}
    if(voice[i].key>=0&&!voice[i].up)chord++;
   }
   rack.tank.update(g[BloomTime],sr);
   rack.inserts.setup(g,sr,sound[int(g[IRSource])]);
   rack.cut=std::tan(3.14159f*std::min(.45f,g[Cutoff]/sr));
   actualX=g[X];actualY=g[Y];
   if(g[MotionRun]){
    float f=64*motionPhase;int ix=std::min(63,int(f)),nx=(ix+1)%64;
    actualX=mix(g[PathX+ix],g[PathX+nx],f-ix);
    actualY=mix(g[PathY+ix],g[PathY+nx],f-ix);
    motionPhase=frac(motionPhase+32/(sr*g[MotionTime]));
   }else motionPhase=0;
   bool solo=false;for(int i=0;i<4;i++)if(sound[i]&&patch.layer[i][Solo])solo=true;
   spectra.route(patch,sound,solo);
   for(int i=0;i<4;i++){
    float x=(i&1)?actualX:1-actualX,y=(i&2)?actualY:1-actualY;
    want[i]=solo?(patch.layer[i][Solo]?1.f:0.f):(g[BlendXY]?std::sqrt(x*y):1.f);
    if(!patch.layer[i][Enable])want[i]=0;
    normalGoal[i]=want[i];
    if(g[Finder]){
     // Integrate vertical overlap in lane units. One lane high gives a constant-power transition.
     float h=clamp(g[FindHeight],1.f,4.f),centre=clamp(g[FindY]*3.f+.5f,h*.5f,4.f-h*.5f);
     float coverage=clamp(std::min(i+1.f,centre+.5f*h)-std::max(float(i),centre-.5f*h));
     want[i]=sound[i]&&patch.layer[i][Enable]&&(!solo||patch.layer[i][Solo])?std::sqrt(coverage/h):0;
    }
   }
   for(int j=0;j<8;j++){
    auto a=g+Scenes+j;
    macros[j]=mix(g[Knobs+j],mix(mix(a[0],a[8],actualX),mix(a[16],a[24],actualX),actualY),g[Morph]);
   }
  }
  for(int i=0;i<4;i++){
   weights[i]+=std::min(1.f,350.f/sr)*(want[i]-weights[i]);
   normalWeight[i]+=std::min(1.f,350.f/sr)*(normalGoal[i]-normalWeight[i]);
  }
  const float spectralDepth=g[GlassBypass]?0:g[Spectra];
  const bool effect=spectralDepth>0||spectra.amount>0;
  Stereo imprint{};
  Stereo mixdown=tail;tail=tail*.988f;
  for(int k=0;k<cap;k++){
   Voice& v=voice[k];if(v.key<0)continue;
   if(!tick){
    v.note+=clamp(float(v.key)-v.note,-384/(sr*g[Glide]+.001f),384/(sr*g[Glide]+.001f));
    Expression e=exp[v.ch];if(v.ch!=1){e.bend+=exp[1].bend*2/g[Bend];e.wheel=std::max(e.wheel,exp[1].wheel);}
    e.pressure=std::max(v.pressure,e.pressure);
    auto& seek=v.seeker;
    bool fresh=framesPlayed==v.born;
    const bool requested=g[Finder]>.5f;
    if(fresh)v.seekMix=requested?1.:0.;
    if(v.dual&&v.seekMix==(requested?1.:0.))v.finishFade();
    if(!v.dual&&requested!=(v.seekMix>0))v.startFade(requested);
    bool firstWindow=!seek.primed;
    if(g[Finder]||g[ProbeOn]||seek.probing||seek.primed){
     int idx=std::clamp(int(g[FindY]*3+.5f),0,3);
     seek.age=double(framesPlayed-v.born)/sr;
     seek.update(g,patch.layer[idx]+Curve,sound[idx],v.vel,32/sr,sr,bpm,fresh,v.mouse,v.dual&&!requested);
    }
    bool primeAway=seek.probing&&!v.awayReady;
    if(primeAway){
     for(int i=0;i<4;i++){
      v.away[i]=v.layer[i];auto& l=v.away[i];
      for(auto& grain:l.grains)grain.phase=1;
      l.tiles.reset();l.tiles.random.x^=0x7ac8a391u;l.clock=0;l.seeking=false;l.rng.x^=0xd1b54a35u;
     }
    }
    v.awayReady=seek.probing;
    bool anySolo=false;for(int i=0;i<4;i++)if(sound[i]&&patch.layer[i][Solo])anySolo=true;
    float power=0,altPower=0;
    for(int i=0;i<4;i++){
     bool audible=sound[i]&&patch.layer[i][Enable]&&(!anySolo||patch.layer[i][Solo]);
     v.dest[i]=audible&&seek.primed?seek.main.gain(i):0;
     v.altDest[i]=audible&&seek.probing?seek.probe.gain(i):0;
     power+=v.dest[i]*v.dest[i];altPower+=v.altDest[i]*v.altDest[i];
    }
    // Cross an empty middle row without dropping a travelling pad to silence.
    if(seek.travelling&&seek.main.height<=1.0001f){
     int first=-1,last=-1;float row=seek.main.y*3;
     for(int i=0;i<4;i++)if(sound[i]&&patch.layer[i][Enable]&&(!anySolo||patch.layer[i][Solo])){
      if(i<=row)first=i;
      if(i>=row&&last<0)last=i;
     }
     if(first>=0&&last>first+1){
      float f=(row-first)/(last-first);
      v.dest[first]=std::sqrt(1-f);v.dest[last]=std::sqrt(f);power=1;
     }
    }
    if(seek.primed||seek.probing)for(int i=0;i<4;i++){
     if(power>0)v.dest[i]/=std::sqrt(power);
     if(altPower>0)v.altDest[i]/=std::sqrt(altPower);
     if(firstWindow)v.hand[i]=v.dest[i];
     if(primeAway)v.alt[i]=v.altDest[i];
    }
    for(int i=0;i<4;i++){
     auto p=patch.layer[i];
     if(sound[i]&&(p[Enable]||weights[i]>.0001f)){
      auto& read=v.scrub[i];
      auto process=[&](Layer& layer,const SeekWindow* window){
       float touch=window?-1:read.update(explore[i],layer,p,g[ScrubGlide],g[ScrubFade],sr);
       layer.control(*sound[i],sound[int(p[Donor])],p,g,macros,e,v.note+g[Cents]*.01f,v.vel,sr,bpm,32/sr,touch,chord,window,i,!window&&read.resetRead);
      };
      if(!v.dual&&seek.primed){read.x=read.lastTarget=-1;read.remaining=0;}
      process(v.layer[i],seek.primed?&seek.main:nullptr);
      if(v.dual)process(v.normal[i],nullptr);
      if(seek.probing)v.away[i].control(*sound[i],sound[int(p[Donor])],p,g,macros,e,v.note+g[Cents]*.01f,v.vel,sr,bpm,32/sr,-1,chord,&seek.probe,i);
     }
    }
   }
   Stereo lanes[4]{},away[4]{},sum{},excursion{},bed[4]{},baseMix{};bool alive=false;auto& seek=v.seeker;
   for(int i=0;i<4;i++){
    auto& l=v.layer[i];auto p=l.p;
    if(!sound[i]||(!patch.layer[i][Enable]&&weights[i]<.0001f)||v.key<p[Lo]||v.key>p[Hi]||(!v.up&&p[ReleaseOnly]))continue;
    if(v.up&&l.env<=0)continue;
    alive=true;
    if(seek.primed)v.hand[i]+=std::min(1.f,350.f/sr)*(v.dest[i]-v.hand[i]);
    if(seek.probing){
     v.alt[i]+=std::min(1.f,350.f/sr)*(v.altDest[i]-v.alt[i]);
     away[i]=v.away[i].render(*sound[i],sr,v.up,(sound[int(p[Donor])]&&patch.layer[int(p[Donor])][Enable]?v.away[int(p[Donor])].last:0));excursion+=away[i]*v.alt[i];
    }
    if(v.dual){
     int donor=int(p[Donor]);
     bed[i]=v.normal[i].render(*sound[i],sr,v.up,sound[donor]&&patch.layer[donor][Enable]?v.normal[donor].last:0);
    }
    lanes[i]=l.render(*sound[i],sr,v.up,(sound[int(p[Donor])]&&patch.layer[int(p[Donor])][Enable]?v.layer[int(p[Donor])].last:0));
    if(v.scrub[i].remaining>0){
     auto& main=v.dual?bed[i]:lanes[i];
     auto& reader=v.dual?v.normal[i]:l;
     int donor=int(p[Donor]);
     main=v.scrub[i].blend(main,*sound[i],sr,v.up,sound[donor]&&patch.layer[donor][Enable]?v.layer[donor].last:0,reader);
    }
    if(v.dual)baseMix+=bed[i]*normalWeight[i];
    sum+=lanes[i]*(seek.primed?v.hand[i]:weights[i]);
   }
   if(seek.probing){
    seek.depth=clamp(seek.depth+seek.step);
    float f=drift::smooth(seek.depth);
    sum=sum*(1-f)+excursion*f;
   }
   float seekerGain=1,baseGain=0;
   if(v.dual){
    double step=1./(sr*std::max(.015f,g[SeekFade]));
    v.seekMix=std::clamp(v.seekMix+(g[Finder]?step:-step),0.,1.);
    // A shared oscillator is coherent across both paths. Compensate
    // only for the power dip of unrelated audio during the crossfade.
    float dot=2*(baseMix.l*sum.l+baseMix.r*sum.r);
    float power=baseMix.l*baseMix.l+baseMix.r*baseMix.r+sum.l*sum.l+sum.r*sum.r;
    v.coherence+=(dot-v.coherence)*(60/sr);
    v.pathEnergy+=(power-v.pathEnergy)*(60/sr);
    float f=drift::smooth(float(v.seekMix));
    float related=clamp(v.coherence/(v.pathEnergy+1.e-10f));
    float gain=1/std::sqrt(1-2*f*(1-f)*(1-related));
    baseGain=(1-f)*gain;seekerGain=f*gain;
    sum=baseMix*baseGain+sum*seekerGain;
   }
   if(!alive&&v.up)v.key=-1;
   if(v.fadeStep>0){
    v.fade=std::max(0.f,v.fade-v.fadeStep);sum=sum*drift::smooth(v.fade);
    if(v.fade<=0)v.key=-1;
   }
   if(effect&&spectra.paired){
    float f=seek.probing?drift::smooth(seek.depth):0;
    float divisor[4]{};
    if(spectra.style!=2)for(int i=0;i<4;i++){
     int j=spectra.partner[i];if(j<0)continue;
     float w=seek.primed?v.hand[i]:weights[i];
     divisor[j]+=w*(1-f)+v.alt[i]*f;
    }
    for(int i=0;i<4;i++){
     int j=spectra.partner[i];if(j<0)continue;
     float a=seek.primed?v.hand[i]:weights[i];
     auto source=lanes[j]*(a*(1-f))+away[j]*(v.alt[i]*f);
     if(v.dual)source=source*seekerGain+bed[j]*(normalWeight[i]*baseGain);
     imprint+=source*(drift::smooth(v.fade)/std::max(1.f,divisor[j]));
    }
   }
   v.last=sum;mixdown+=sum;
  }
  ++framesPlayed;tick=(tick+1)%32;
  if(effect)mixdown=spectra.process(mixdown,imprint,spectralDepth,sr);
  return rack.process(mixdown,g,sr);
 }
};
}
