#include "../DriftGranulist/Source/Performance.h"
#include <cassert>
#include <iostream>
#include <cstring>
using namespace drift;
int main(){
 for(int sr:{44100,48000,96000}){
  auto fx=std::make_unique<SpaceRack>();
  fx->prepare(sr);
  for(int mode=0;mode<3;++mode){
   double tail=0;
   for(int i=0;i<sr;++i){
    float x=i<sr/3?.25f*std::sin(2*pi*440*i/sr):0;
    Stereo dry{x,-x*.6f};
    if(i==0){auto y=fx->process(dry,0,0,0);assert(!memcmp(&dry,&y,sizeof dry));}
    auto y=fx->process(dry,mode==0,mode==1,mode==2);
    assert(std::isfinite(y.l+y.r)&&std::abs(y.l)<2);
    if(i>sr/2)tail+=y.l*y.l+y.r*y.r;
   }
   std::cout<<sr<<" mode "<<mode<<" tail "<<tail<<std::endl;
   assert(tail>.0001);
   for(int i=0;i<sr/10;++i)fx->process({},0,0,0);
   auto y=fx->process({},0,0,0);assert(!y.l&&!y.r);
  }
 }
 auto q=std::make_unique<Quartet>();q->prepare(48000);
 LiveKeys keys;std::array<float,16> controls{};
 Sample s;s.l.resize(96000);
 for(int i=0;i<96000;++i)s.l[i]=.3f*std::sin(2*pi*220*i/48000);
 s.analyse();
 MonoCloudParams a,b,e,f;a.source.sample=&s;a.amp.enabled=true;a.amp.sustain=1;e=a;
 auto update=[&]{q->update(keys,keys.current(),60,controls,controls,a,false,0);};
 auto render=[&]{double energy=0;for(int i=0;i<24000;++i){auto y=q->render(a,b,e,f,.5f,0,1,0,0);energy+=y.l*y.l;}assert(energy>.01);};
 for(int n:{60,64,67,72,76}){keys.on(0,n,.8f);update();render();}
 assert(q->count()==4);keys.sustain(0,true);keys.off(0,76);keys.off(0,72);update();assert(q->count()==4);
 keys.sustain(0,false);update();assert(q->count()==3);render();
 keys.allOff(0);update();assert(!q->count());std::cout<<"Quartet passed\n";
}
