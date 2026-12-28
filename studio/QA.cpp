#include "../Source/Controls.h"
#include <iostream>
#include <chrono>
#include <cstdlib>
using namespace studio;
void check(bool ok){if(!ok){std::cerr<<"DSP validation failed\n";std::exit(1);}}
int main(){
 auto a=std::make_unique<Synth>();auto& s=*a;s.prepare(48000);
 Sound sound;sound.rate=48000;
 for(int i=0;i<96000;i++){
  float t=i/48000.f,x=.29f*sine(220*t)+.15f*sine(443*t)+.12f*sine(877*t)*std::exp(-15*frac(t*3));
  sound.l.push_back(x);sound.r.push_back(x*.82f);
 }
 sound.scan();
 auto d=specs();
 for(int i=0;i<4;i++)for(int j=0;j<Count;j++)s.patch.layer[i][j]=d[i*Count+j].value;
 for(int i=0;i<Total;i++)s.patch.main[i]=d[4*Count+i].value;
 s.sound[0]=&sound;
 s.patch.main[Bloom]=0;
 auto render=[&](int samples){
  double energy=0;
  for(int j=0;j<samples;j++){
   auto z=s.next();check(std::isfinite(z.l+z.r)&&std::abs(z.l)<=1&&std::abs(z.r)<=1);energy+=z.l*z.l+z.r*z.r;
  }
  return std::sqrt(energy/(2*samples));
 };
 s.patch.layer[0][Hybrid]=0; for(int i=0;i<8;i++){
  s.panic();s.patch.layer[0][Engine]=float(i);s.on(60,1,.8f);
  auto level=render(48000);std::cout<<"mode "<<i<<" rms "<<level<<std::endl;check(level>.00001);
  s.off(60,1);render(5*48000);check(render(4096)<.0001);
 }
 s.patch.layer[0][Hybrid]=.32f;for(int i=0;i<4;i++){s.sound[i]=&sound;s.patch.layer[i][Engine]=float(i);}
 s.patch.main[BlendXY]=1;
 for(int i=0;i<4;i++){
  s.panic();s.patch.main[X]=float(i%2);s.patch.main[Y]=float(i/2);
  s.on(60,1,.7f);check(render(4096)>.0001);
  for(int k=0;k<4;k++)check(std::abs(s.weights[k]-(i==k?1.f:0.f))<.0001f);
 }
 s.patch.main[BlendXY]=0;
 {
  auto g=s.patch.main;
  check(!g[Mosaic]&&!g[Spectra]);
  Layer test;test.seeking=true;test.p[Start]=.31f;test.p[End]=.52f;test.mosaic=1;
  check(test.tile(sound,.44f)==.44f);
  for(int i=0;i<32;i++){float at=test.tile(sound,.44f);check(at>=.31f&&at<=.52f);}
  s.panic();g[Mosaic]=1;g[Spectra]=1;g[Finder]=1;
  s.on(60,1,.8f);check(render(24000)>.0001);
  for(int i=0;i<4;i++)check(s.spectra.partner[i]==(i+1)%4);
  s.patch.layer[1][Enable]=0;render(128);check(s.spectra.partner[0]==2);
  g[SpectraPair]=2;render(128);check(!s.spectra.paired);
  g[SpectraPair]=4;render(128);check(s.spectra.partner[0]==3);
  g[SpectraPair]=5;render(128);check(!s.spectra.paired);
  s.patch.layer[1][Enable]=1;g[Finder]=g[Mosaic]=g[Spectra]=g[SpectraPair]=0;
  render(2048);check(s.spectra.amount==0);
 }
 // Test landing against the voice clock, independent of both smoothing knobs.
 for(float rate:{44100.f,48000.f,96000.f})for(int unit=0;unit<3;unit++)for(int mouse=0;mouse<2;mouse++){
  Patch copy=s.patch;auto g=copy.main;
  g[Finder]=g[HomeOn]=1;g[HomeHold]=.125f;g[HomeTravel]=.75f;
  g[SeekGlide]=1.5f;g[SeekMix]=2;g[ReturnUnit]=float(unit);
  g[HomeX]=.18f;g[HomeY]=0;g[FindX]=.85f;g[FindY]=1;
  g[SeekMotion]=3;g[WidthLaw]=1;g[FindWidth]=.19f;
  double expected=.875*(unit==1?.5:unit==2?8.:1.);
  Seeker r;
  for(int i=0;i<rate*(expected+.002);i+=32){
   r.age=i/double(rate);
   r.update(g,copy.layer[0]+Curve,&sound,.8f,32/rate,rate,120,i==0,mouse!=0);
   check(r.age>=expected-.000001||!r.arrived);
   if(r.arrived)break;
  }
  check(r.arrived&&std::abs(r.landedAt-expected)<=32/rate+.000001);
  check(std::abs(r.main.x-.85f)<.0001f&&std::abs(r.main.y-1)<.0001f);
  r.restart=true;r.age+=.1;r.update(g,copy.layer[0]+Curve,&sound,.8f,32/rate,rate,120,false,mouse!=0);
  check(!r.arrived&&r.atStart&&std::abs(r.main.x-.18f)<.0001f);
 }
 {
  auto g=s.patch.main;
  s.panic();g[Finder]=0;g[SeekFade]=.35f;s.on(60,1,.9f);render(12000);
  auto& voice=s.voice[0];auto stamp=voice.stamp;
  g[Finder]=1;render(8400);check(std::abs(voice.seekMix-.5)<.003);
  g[Finder]=0;render(4200);check(std::abs(voice.seekMix-.25)<.003);
  g[Finder]=1;render(14400);check(voice.seekMix==1&&!voice.dual);
  for(int mode=0;mode<=3;mode++){
   g[VoiceModel]=float(mode);g[Finder]=1-g[Finder];check(render(19000)>.0001);
   check(!voice.dual&&voice.stamp==stamp);
  }
  g[Finder]=0;g[VoiceModel]=0;s.off(60,1);render(5*48000);check(voice.key<0);
  std::cout<<"Passed Seeker reversals and all voice models on a held note"<<std::endl;
 }
 {
  auto original=s.patch;auto g=s.patch.main;
  s.panic();s.patch.layer[0][Solo]=1;s.patch.layer[0][Hybrid]=1;
  g[Enhanced]=1;g[Living]=.74f;g[Finder]=0;g[HomeOn]=0;s.on(62,1,.88f);
  for(int id=1;id<=10;id++){
   g[LocalStart]=float(id);check(render(36000)>.00001);
   check(s.voice[0].key==62);
  }
  for(int j=0;j<4;j++){g[LocalStart+LocalAlgo]=float(j);check(render(22000)>.00001);}
  s.patch.layer[0][Hybrid]=0;s.patch.layer[0][Engine]=2;
  auto& r=s.voice[0].scrub[0];g[ScrubGlide]=.12f;g[ScrubFade]=.085f;
  s.explore[0]=.2f;render(6000);check(std::abs(r.x-.2f)<.01f);
  s.explore[0]=.3f;render(5760);check(r.x>.255f&&r.x<.27f);
  s.explore[0]=.91f;render(512);check(r.remaining>.8f&&r.x>.89f);
  s.explore[0]=-1;render(11000);check(r.x<0&&r.remaining==0);
  g[ScrubGlide]=0;s.explore[0]=.23f;render(64);check(r.x==.23f);
  s.explore[0]=-1;s.patch=original;s.panic();
  std::cout<<"Ten lane models, four FM paths, glide, jump, rapid release and Direct passed"<<std::endl;
 }
 for(int cap:{4,8,16,32}){
  s.panic();s.patch.main[Voices]=float(cap);
  for(int i=0;i<cap;i++)s.on(48+i,i%16+1,.7f);
  auto start=std::chrono::steady_clock::now();
  check(render(24000)>.0001);
  std::cout<<cap<<" x 4 real time ratio "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()*2<<std::endl;
 }
}
