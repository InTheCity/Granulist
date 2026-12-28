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
 for(int cap:{4,8,16,32}){
  s.panic();s.patch.main[Voices]=float(cap);
  for(int i=0;i<cap;i++)s.on(48+i,i%16+1,.7f);
  auto start=std::chrono::steady_clock::now();
  check(render(24000)>.0001);
  std::cout<<cap<<" x 4 real time ratio "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()*2<<std::endl;
 }
}
