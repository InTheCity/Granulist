from pathlib import Path
root=Path('DriftGranulist')
p=root/'Source/StudioPresets.h';s=p.read_text();assert s.endswith('}\n');s=s[:-2]+r'''
inline const StudioPreset& arrangementSeed(int index){
 static const std::array<StudioPreset,8> legacy{{
 {"Slow Glass","Phase and spectral clouds",studioPresets[0].first,studioPresets[14].first,{0,0,0,0,.55f,.18f,0}},
 {"Flocking Particles","Evolving swarm",studioPresets[3].first},
 {"Felt Strings","Pulsar and phase",studioPresets[6].first,studioPresets[0].first,{0,0,0,0,.25f,0,0}},
 {"Cut-up Memory","Mosaic fragments",studioPresets[9].first},
 {"Afterimage","Phase and recursion",studioPresets[1].first,studioPresets[15].first,{0,0,0,0,.68f,.15f,0}},
 {"Spectral Drift","Spectral clouds",studioPresets[12].first},
 {"Dust and Space","Swarm and mosaic",studioPresets[4].first,studioPresets[11].first,{0,0,0,0,0,.48f,.25f}},
 {"Long Shadow","Pulsar, spectra and recursion",studioPresets[6].first,studioPresets[14].first,{0,0,0,0,.48f,.22f,0}}
 }};return index<24?studioPresets.at(size_t(index)):legacy.at(size_t(index-24));
}
constexpr int arrangementRecipeCount=32;
inline std::array<Segment,8> makeStudioArrangement(int index,const std::array<Segment,8>& before,int loadedMask){
 const auto& seed=arrangementSeed(index);int anchor=seed.first.engine,partner=seed.second.engine;
 static constexpr int companions[6][5]={{4,5,2,1,3},{3,0,5,4,2},{0,4,5,3,1},{1,4,0,5,2},{0,2,5,1,3},{4,0,1,2,3}};
 static constexpr float motion[8]={0,.28f,.55f,.78f,.40f,1.f,.66f,.18f};
 std::array<int,S> available{};int count=0;for(int i=0;i<S;++i)if(loadedMask&(1<<i))available[count++]=i;
 std::array<Segment,8> result{};
 for(int b=0;b<8;++b){auto& z=result[b];int offset=index%3;
  for(int e=0;e<N;++e){const auto& v=studioPresets[e*3].first;z.engines[e].p=v.controls;for(int j=0;j<P;++j)if(!randomAllowed(e,j))z.engines[e].p[j]=before[b].engines[e].p[j];z.engines[e].send=before[b].engines[e].send;z.engines[e].gain=v.gain;z.timing[e]={v.mode,v.division,v.density,v.complexity,v.swing};z.sourceMode[e]=v.sourceMode;z.sources[e]=255;}
  auto putVoice=[&](const StudioVoice& v,int role){int e=v.engine;auto& en=z.engines[e];auto& target=studioPresets[e*3+(offset+1+(b>=4?1:0))%3].first;float blend=motion[b]*(role==0?.30f:.22f);for(int j=0;j<P;++j)if(randomAllowed(e,j))en.p[j]=clamp(v.controls[j]+blend*(target.controls[j]-v.controls[j]));en.gain=clamp(v.gain*(.84f+.16f*motion[b])*(role==0?1.f:role==1?.84f:.53f));en.pan=clamp(v.pan+(role==1?-.16f:role==2?.18f:0.f),-1.f,1.f);z.timing[e]={v.mode,v.division,v.density,v.complexity,v.swing};z.sourceMode[e]=v.sourceMode;if(count>1){int first=(b+role+offset)%count;z.sources[e]=1<<available[first];if(v.sourceMode==2)z.sources[e]|=1<<available[(first+1)%count];}};
  int extra=companions[anchor][(b/2+offset)%5];if(index==31)extra=5;if(extra==partner)extra=companions[anchor][(b/2+offset+1)%5];
  bool paired=partner>=0&&(seed.serial||(b!=2&&b!=4&&b!=7)),addExtra=b>0&&b<7;
  putVoice(seed.first,0);int mask=1<<anchor;
  if(paired){putVoice(seed.second,1);mask|=1<<partner;auto l=seed.link;l.resynth*=.78f+.22f*motion[b];l.texture*=.75f+.25f*motion[b];z.links[anchor][partner]=l;if(seed.serial){z.sources[partner]=0;z.engines[anchor].main=false;z.engines[partner].gain=seed.second.gain;}}
  if(addExtra&&extra!=anchor&&!(paired&&extra==partner)){putVoice(studioPresets[extra*3+(offset+(b==5?2:0))%3].first,2);mask|=1<<extra;auto& l=z.links[seed.serial?partner:anchor][extra];l.texture=.12f+.36f*motion[b];if(b==3||b==5)l.resynth=.12f+.22f*motion[b];if(b==2||b==6)l.duck=.20f+.16f*motion[b];}
  z.primary=mask;z.alternate=mask;if(addExtra&&(mask&(1<<extra))&&extra!=partner)z.alternate=mask&~(1<<extra);z.alternateChance=z.alternate==mask?0.f:(b==5?.10f:.22f);
 }
 return result;
}
}
''';p.write_bytes(s.encode())
p=root/'Source/Plugin.cpp';s=p.read_text();start=s.index(' void applyCuratedRecipe(');end=s.index(' void showRoutingHelp()',start)
s=s[:start]+r''' void applyStudioRecipe(int /*z*/,bool /*formulaB*/,int n){
  if(n==9){AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Arrangement recipes","Each recipe writes all eight bars: both formulas, source selection, texture, timing, mix and internal routing. Your 1/2/4/8-bar loop length is preserved. Expanding reveals the rest of the recipe. Loaded files, trim, pitch and external sends stay unchanged. One Undo restores all eight bars. Keys mode plays the selected bar.");return;}
  int index=n>=100?n-100:n>=1&&n<=8?23+n:-1;if(index<0||index>=drift::arrangementRecipeCount)return;
  std::array<drift::Segment,8> before{};int loaded=0;for(int i=0;i<8;++i)if(p.samples[i].load())loaded|=1<<i;
  for(int b=0;b<8;++b)for(int e=0;e<6;++e){before[b].engines[e].send=int(p.v(beid(b,e,"send")));for(int j=0;j<drift::P;++j)before[b].engines[e].p[j]=p.v(beid(b,e,id("p",j)));}
  auto sequence=drift::makeStudioArrangement(index,before,loaded);RandomStep edits;auto put=[&](String key,float value){float old=p.v(key);if(std::abs(old-value)>1.e-6f)edits.push_back({key,old,value});};
  for(int b=0;b<8;++b){const auto& z=sequence[b];put(bid(b,"primary"),float(z.primary));put(bid(b,"alternate"),float(z.alternate));put(bid(b,"chance"),z.alternateChance);put(bid(b,"vary"),z.varyEachCycle?1.f:0.f);
   for(int e=0;e<6;++e){auto k=[&](String key){return beid(b,e,key);};const auto& en=z.engines[e];const auto& t=z.timing[e];for(int j=0;j<drift::P;++j)if(drift::randomAllowed(e,j))put(k(id("p",j)),en.p[j]);put(k("gain"),en.gain);put(k("pan"),en.pan);put(k("main"),en.main?1.f:0.f);put(k("sources"),float(z.sources[e]));put(k("sourceMode"),float(z.sourceMode[e]));put(k("mode"),float(t.mode));put(k("division"),float(t.division));put(k("density"),t.density);put(k("complexity"),t.complexity);put(k("swing"),t.swing);put(k("variation"),z.variation[e]);
    for(int d=0;d<6;++d){const auto& l=z.links[e][d];put(blid(b,e,d,"audio"),l.audio);put(blid(b,e,d,"event"),l.event);put(blid(b,e,d,"mod"),l.mod);put(blid(b,e,d,"condition"),l.condition);put(blid(b,e,d,"resynth"),l.resynth);put(blid(b,e,d,"texture"),l.texture);put(blid(b,e,d,"duck"),l.duck);}}
  }commitRandom(std::move(edits));selected=drift::arrangementSeed(index).first.engine;refreshEngine();refreshLink();timeline.repaint();recipeButton.setTooltip(String(drift::arrangementSeed(index).name)+" / eight-bar arrangement. Loop length unchanged. Undo restores all bars.");repaint();
 }
'''+s[end:]
s=s.replace('m.addSectionHeader("BAR "+String(bar+1)+" / TEXTURE RECIPES");','m.addSectionHeader("FULL ARRANGEMENT / 8 BARS");').replace('Curated texture recipes for the selected bar. Preserves pitch and source files; Undo restores the prior patch.','Full eight-bar arrangements. Loop length unchanged. Undo restores all bars.').replace('inputsLabel.setText("INPUTS",','inputsLabel.setText("SOURCES",').replace(' / R12',' / R13').replace(' /  R12',' /  R13');p.write_bytes(s.encode())
p=root/'Tests/editor_preview.cpp';s=p.read_text();start=s.index('  auto key=beid(0,0,"p3");');end=s.index('  ed->applyRoutePreset(',start)
s=s[:start]+r'''  auto key=beid(0,0,"p3");p.set(key,.63f);auto oldPath=p.path(0);float pitch=p.v(key);
  auto snapshot=[&]{std::vector<float> values;for(auto* param:p.getParameters())values.push_back(param->getValue());return values;};
  auto same=[](const std::vector<float>& a,const std::vector<float>& b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();++i)if(std::abs(a[i]-b[i])>1.e-6f)return false;return true;};
  for(int index=0;index<drift::arrangementRecipeCount;++index){p.set("length",2);auto old=snapshot();ed->applyStudioRecipe(0,false,index<24?100+index:index-23);auto next=snapshot();if(next==old||p.v("length")!=2||p.v(key)!=pitch||p.path(0)!=oldPath)return false;
   std::array<int,8> masks{};for(int b=0;b<8;++b){masks[b]=int(p.v(bid(b,"primary")));if(!masks[b]||!int(p.v(bid(b,"alternate"))))return false;}if(std::all_of(masks.begin(),masks.end(),[&](int m){return m==masks[0];}))return false;
   p.set("length",0);p.set("length",3);for(int b=0;b<8;++b)if(p.v(bid(b,"primary"))!=masks[b])return false;p.set("length",2);if(!same(snapshot(),next))return false;
   ed->undoRedo(false);if(!same(snapshot(),old))return false;ed->undoRedo(true);if(!same(snapshot(),next))return false;ed->undoRedo(false);if(!same(snapshot(),old))return false;
  }
'''+s[end:];s=s.replace('32 recipes and serial/parallel patching: pitch, file and other-bar preservation; undo passed.','32 eight-bar arrangements, loop length, pitch/file preservation and complete undo/redo passed.').replace('Granulist-R12-','Granulist-R13-');p.write_bytes(s.encode())
p=root/'CMakeLists.txt';s=p.read_text().replace('VERSION 0.3.13','VERSION 0.3.14');s+='\nadd_executable(granulist_arrangement_recipes Tests/arrangement_recipes.cpp)\nadd_test(NAME dsp_arrangement_recipes COMMAND granulist_arrangement_recipes)\n';p.write_bytes(s.encode())
p=root/'Tests/arrangement_recipes.cpp';p.write_bytes(r'''#include "../Source/StudioPresets.h"
#include <iostream>
#include <set>
#include <cstdlib>
#include <memory>
using namespace drift;
static void check(bool ok,const char* msg){if(!ok){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){std::array<Segment,8> before{};for(int b=0;b<8;++b)for(int e=0;e<N;++e){before[b].engines[e].send=(e+b)%5;for(int j=0;j<P;++j)before[b].engines[e].p[j]=.21f+.05f*b+.01f*j;}
 for(int i=0;i<arrangementRecipeCount;++i)for(int loaded:{0,1,0x85,255}){auto a=makeStudioArrangement(i,before,loaded);std::set<int> masks;for(int b=0;b<8;++b){auto& z=a[b];masks.insert(z.primary);check(z.primary&&z.alternate,"empty formula");for(int e=0;e<N;++e){auto& en=z.engines[e];check(en.send==before[b].engines[e].send,"send changed");for(int j=0;j<P;++j)if(!randomAllowed(e,j))check(en.p[j]==before[b].engines[e].p[j],"pitch changed");if(loaded&&(z.primary&(1<<e))&&z.sources[e])check(z.sources[e]&loaded,"no loaded source");for(int d=0;d<N;++d){auto l=z.links[e][d];if(l.resynth||l.texture||l.duck)check((z.primary&(1<<e))&&(z.primary&(1<<d)),"orphan route");}}}check(masks.size()>1,"identical engine masks");}
 constexpr int sr=12000;constexpr double bpm=240.;constexpr int barSamples=sr;std::array<Sample,S> samples;for(int j=0;j<S;++j){auto& s=samples[j];s.rate=sr;s.l.resize(sr*2);s.r.resize(sr*2);for(int n=0;n<sr*2;++n){float t=float(n)/sr;s.l[n]=.32f*std::sin(float(2*pi*(110+j*23)*t))+.17f*std::sin(float(2*pi*(220+j*31)*t));s.r[n]=.85f*s.l[n];}s.analyse();}
 auto d=std::make_unique<DSP>();d->prepare(sr);Config c;c.arrangement=true;c.bars=8;for(int i=0;i<S;++i){c.slots[i].sample=&samples[i];c.slots[i].beats=8;}for(auto& z:before)for(auto& en:z.engines){en.p[3]=.5f;en.send=0;}for(int i=0;i<arrangementRecipeCount;++i){c.segments=makeStudioArrangement(i,before,255);d->begin(c,false,0);d->begin(c,true,0);for(int b=0;b<8;++b){double energy=0;for(int j=0;j<barSamples;++j){int n=b*barSamples+j;double ppq=n*bpm/(60.*sr);if(n%256==0)d->begin(c,true,ppq);auto v=d->process(c,bpm,ppq)[0];check(std::isfinite(v.l)&&std::isfinite(v.r),"nonfinite");energy+=v.l*v.l+v.r*v.r;}if(energy/barSamples<1.e-8){std::cerr<<"Silent: "<<i<<" bar "<<b<<'\n';return 2;}}}std::cout<<"32 arrangements / 256 bars rendered; 128 structural configurations passed.\n";}
'''.encode());print('R13: full arrangement recipes applied')
