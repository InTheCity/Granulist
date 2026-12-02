from pathlib import Path
root=Path('DriftGranulist')
def edit(name,pairs):
 p=root/name;s=p.read_text(encoding='utf-8')
 for a,b in pairs:
  assert s.count(a)==1,(name,a,s.count(a))
  s=s.replace(a,b)
 p.write_bytes(s.encode('utf-8'))
edit('Source/GranulistDSP.h',[('struct Slot {','''inline float sourceMorphWeight(int slot,float x,float y,float depth){
 x=clamp(x);y=clamp(y);depth=clamp(depth);int i=slot%4;
 return 1-depth+depth*std::sqrt((i&1?x:1-x)*(i&2?y:1-y));
}
struct Slot {''')])
edit('Source/Plugin.cpp',[
('std::atomic<float>* autoNote=nullptr;','std::atomic<float>* autoNote=nullptr;std::array<std::atomic<float>*,3> morphParams{};'),
('autoNote=q("autoNote");','autoNote=q("autoNote");morphParams={q("sourceMorphX"),q("sourceMorphY"),q("sourceMorphDepth")};'),
('||k.startsWith("auto");','||k.startsWith("auto")||k.startsWith("sourceMorph");'),
('f("wheelPosition","Wheel to position",-1,1,0);return l;','f("wheelPosition","Wheel to position",-1,1,0);f("sourceMorphX","Source morph X",0,1,.5f);f("sourceMorphY","Source morph Y",0,1,.5f);f("sourceMorphDepth","Source morph depth",0,1,0);return l;'),
('x.gain=read(z.gain);x.pitch=read(z.pitch);','x.gain=read(z.gain)*drift::sourceMorphWeight(s,read(morphParams[0]),read(morphParams[1]),read(morphParams[2]));x.pitch=read(z.pitch);'),
('||key.startsWith("auto"))','||key.startsWith("auto")||key.startsWith("sourceMorph"))'),
('else if(key.endsWith("pan"))','else if(key.endsWithIgnoreCase("pan"))')])
edit('Source/InstrumentEditor.h',[
('// Playable-only editor using existing R15 source and parameter components.','''class SourceMorphPad final:public Component,public SettableTooltipClient{
 Processor& p;bool dragging=false;int bank=0;
 Rectangle<float> field()const{return getLocalBounds().toFloat().reduced(8).withTrimmedTop(18);}
 void move(Point<float> q){auto a=field();if(a.isEmpty())return;float x=drift::clamp((q.x-a.getX())/a.getWidth()),y=drift::clamp((q.y-a.getY())/a.getHeight());p.state.getParameter("sourceMorphX")->setValueNotifyingHost(x);p.state.getParameter("sourceMorphY")->setValueNotifyingHost(y);repaint();}
 void finish(){if(dragging){for(auto k:{"sourceMorphX","sourceMorphY"})p.state.getParameter(k)->endChangeGesture();dragging=false;}}
public: explicit SourceMorphPad(Processor& pr):p(pr){setTooltip("Automatable source blend. Morph depth zero bypasses the pad. Both banks share the same corners.");}~SourceMorphPad()override{finish();}
 void setBank(int b){bank=b;repaint();}void mouseDown(const MouseEvent& e)override{finish();dragging=true;for(auto k:{"sourceMorphX","sourceMorphY"})p.state.getParameter(k)->beginChangeGesture();move(e.position);}void mouseDrag(const MouseEvent& e)override{if(dragging)move(e.position);}void mouseUp(const MouseEvent&)override{finish();}
 void paint(Graphics& g)override{auto a=field();g.setColour(Colour(0xffe9efea));g.fillRoundedRectangle(a,3);g.setColour(Colour(0xffa6b8b9));g.drawRoundedRectangle(a,3,1);g.setFont(Font(FontOptions(10.f,Font::bold)));g.setColour(Colour(0xff36505b));g.drawText("SOURCE MORPH",getLocalBounds().removeFromTop(19),Justification::centred);for(int i=1;i<4;++i){g.setColour(Colour(0xffa6b8b9).withAlpha(.45f));g.drawVerticalLine(int(a.getX()+a.getWidth()*i/4),a.getY(),a.getBottom());g.drawHorizontalLine(int(a.getY()+a.getHeight()*i/4),a.getX(),a.getRight());}float x=p.v("sourceMorphX"),y=p.v("sourceMorphY"),d=p.v("sourceMorphDepth");for(int i=0;i<4;++i){float cx=i&1?a.getRight()-9:a.getX()+9,cy=i&2?a.getBottom()-9:a.getY()+9;g.setColour(Colour(0xff397d9e).withAlpha(.15f+.7f*drift::sourceMorphWeight(i,x,y,d)));g.fillEllipse(cx-7,cy-7,14,14);g.setColour(Colour(0xff304b55));g.drawText(String(bank*4+i+1),Rectangle<float>(cx-8,cy-8,16,16).toNearestInt(),Justification::centred);}float px=a.getX()+x*a.getWidth(),py=a.getY()+y*a.getHeight();g.setColour(Colour(0xff397d9e));g.drawLine(px,a.getY(),px,a.getBottom(),.8f);g.drawLine(a.getX(),py,a.getRight(),py,.8f);g.setColour(Colour(0xfff7f8f2));g.fillEllipse(px-5,py-5,10,10);g.setColour(Colour(0xff397d9e));g.drawEllipse(px-5,py-5,10,10,1.6f);}
};'''),
('Processor& p;GranulistLook look;SourceInspector inspector;','Processor& p;GranulistLook look;SourceInspector inspector;SourceMorphPad morph;std::unique_ptr<Knob> morphDepth;TextButton bankButton{"SOURCES 1-4"};int bank=0;'),
('void drop(int i,const StringArray& fs){int n=i;for(auto& f:fs)if(n<8','void drop(int i,const StringArray& fs){int n=i;for(auto& f:fs)if(n<(i/4+1)*4'),
('slots[i]->repaint();}rec.setToggleState','slots[i]->repaint();}morph.repaint();rec.setToggleState'),
('inspector(pr),takeMeter(pr.take)','inspector(pr),morph(pr),takeMeter(pr.take)'),
('&modPage,&allLoaded,&cross,&hold})','&modPage,&allLoaded,&cross,&hold,&morph,&bankButton})'),
('voices.addItemList({"MONO"','morphDepth=std::make_unique<Knob>(p,"sourceMorphDepth","Morph depth",Colour(0xff397d9e));morphDepth->useFader();addAndMakeVisible(*morphDepth);bankButton.setTooltip("Four primary sources and optional second bank. All loaded sources remain audible.");bankButton.onClick=[this]{bank=1-bank;bankButton.setButtonText(bank?"SOURCES 5-8":"SOURCES 1-4");morph.setBank(bank);select(bank*4);};voices.addItemList({"MONO"'),
('auto sr=r.removeFromBottom(126);for(int i=0;i<8;++i)slots[i]->setBounds(sr.removeFromLeft(sr.getWidth()/(8-i)).reduced(2));','auto sr=r.removeFromBottom(134);for(int i=0;i<8;++i){bool show=i/4==bank;slots[i]->setVisible(show);inputs[i].setVisible(show);if(show)slots[i]->setBounds(sr.removeFromLeft(sr.getWidth()/(4-i%4)).reduced(3));else{slots[i]->setBounds(0,0,0,0);inputs[i].setBounds(0,0,0,0);}}'),
('relink.setBounds(sh.removeFromRight(90));auto controls=sp.removeFromRight(280);','relink.setBounds(sh.removeFromRight(90));bankButton.setBounds(sh.removeFromRight(125).reduced(2,0));auto blend=sp.removeFromRight(150).reduced(4);morphDepth->setBounds(blend.removeFromBottom(46));morph.setBounds(blend.reduced(1));auto controls=sp.removeFromRight(290);'),
('for(auto& b:inputs)b.setBounds(ass.removeFromLeft(29).reduced(1));','for(int i=bank*4;i<bank*4+4;++i)inputs[i].setBounds(ass.removeFromLeft(38).reduced(1));')])
edit('Tests/editor_preview.cpp',[
('k.s.setValue(.21,sendNotificationSync);','{Slider::ScopedDragNotification drag(k.s);k.s.setValue(.21,sendNotificationSync);}'),
('p->prepareToPlay(48000,512);AudioBuffer<float> audio(2,512);MidiBuffer midi;','p->setRateAndBufferSizeDetails(48000,512);p->prepareToPlay(48000,512);AudioBuffer<float> audio(2,512);MidiBuffer midi;'),
('if(listener.writes<1||listener.begin<1||listener.end!=listener.begin||std::abs(p->v(beid(0,0,"cloud0"))-.21f)>.001f)return false;','if(listener.writes<1||listener.begin<1||listener.end!=listener.begin||std::abs(p->v(beid(0,0,"cloud0"))-.21f)>.001f){std::cerr<<"Slider gestures "<<listener.writes<<" "<<listener.begin<<" "<<listener.end<<" pos="<<p->v(beid(0,0,"cloud0"))<<"\\n";return false;}'),
('if(both[0]<.001||both[1]<.001)return false;','if(both[0]<.001||both[1]<.001){std::cerr<<"Both frequencies "<<both[0]<<" "<<both[1]<<"\\n";return false;}'),
('gate->setValueNotifyingHost(0);for(int n=0;n<30;++n)','''for(auto k:{"sourceMorphX","sourceMorphY","sourceMorphDepth"})if(!p->state.getParameter(k)->isAutomatable())return false;
 gain->setValueNotifyingHost(gain->convertTo0to1(1));p->set("sourceMorphDepth",1);p->set("sourceMorphX",1);p->set("sourceMorphY",1);for(int n=0;n<35;++n)p->processBlock(audio,midi);auto corner=measure();if(corner[1]<.001||corner[0]>both[0]*.25){std::cerr<<"Morph corner "<<corner[0]<<" "<<corner[1]<<"\\n";return false;}p->set("sourceMorphDepth",0);
 gate->setValueNotifyingHost(0);for(int n=0;n<30;++n)''')])
p=root/'Tests/editor_preview.cpp';p.write_bytes(p.read_text().replace('Granulist-R17-','Granulist-R18-').encode())
edit('CMakeLists.txt',[('VERSION 0.4.2','VERSION 0.4.3')])
with (root/'CMakeLists.txt').open('a') as f:f.write('\nadd_executable(granulist_source_morph Tests/source_morph.cpp)\nadd_test(NAME dsp_source_morph COMMAND granulist_source_morph)\n')
(root/'Tests/source_morph.cpp').write_bytes(r'''#include "../Source/PolyKeys.h"
#include <complex>
#include <iostream>
#include <cstdlib>
using namespace drift;
void check(bool v,const char* m){if(!v){std::cerr<<m<<"\n";std::exit(1);}}
int main(){constexpr double sr=24000;std::array<Sample,4> s;std::array<double,4> hz{150,230,410,670};Config c;c.instrument.enabled=c.instrumentMix=c.independentCloud=c.arrangement=c.keyMode=c.keyGate=true;c.bars=1;auto& z=c.segments[0];z.primary=1;z.sources[0]=15;auto& e=z.engines[0];e.allSources=true;e.p={.55f,0,0,.5f,0,0,0,0,0,0};e.cloud={.4f,.8f,0,0,0,.5f,0};for(int j=0;j<4;++j){s[j].rate=sr;s[j].l.resize(24000);s[j].r.resize(24000);for(int i=0;i<24000;++i)s[j].l[i]=s[j].r[i]=.25f*std::sin(2*pi*hz[j]*i/sr);s[j].analyse();c.slots[j].sample=&s[j];}auto d=std::make_unique<DSP>();d->prepare(sr);double t=0;d->begin(c,false,t);auto render=[&](int n){std::array<std::complex<double>,4> a{};d->begin(c,true,t);for(int i=0;i<n;++i){auto v=d->process(c,120,t)[0];check(std::isfinite(v.l)&&std::isfinite(v.r),"finite output");for(int j=0;j<4;++j)a[j]+=double(v.l)*std::polar(1.,-2*pi*hz[j]*i/sr);t+=2/sr;}std::array<double,4> out{};for(int j=0;j<4;++j)out[j]=std::abs(a[j])/n;return out;};render(8000);auto base=render(12000);for(auto v:base)check(v>.001,"all four initially audible");for(int k=0;k<4;++k){for(int j=0;j<4;++j)c.slots[j].gain=sourceMorphWeight(j,float(k&1),float((k>>1)&1),1);render(6000);auto v=render(12000);std::cout<<"Corner "<<k+1<<":";for(int j=0;j<4;++j){std::cout<<" "<<v[j];check(j==k?v[j]>.001:v[j]<base[j]*.25,"corner selection via live gain");}std::cout<<"\n";}for(float x:{0.f,.23f,.5f,1.f})for(float y:{0.f,.31f,.5f,1.f}){float p=0;for(int j=0;j<4;++j){auto w=sourceMorphWeight(j,x,y,1);p+=w*w;check(sourceMorphWeight(j+4,x,y,1)==w,"legacy bank paired");check(sourceMorphWeight(j,x,y,0)==1,"bypass transparent");}check(std::abs(p-1)<1.e-6f,"equal power");}std::cout<<"Four sources, corner morph, equal power and transparent bypass passed.\n";}
'''.encode())
with (root/'INSTRUMENT.md').open('a',encoding='utf-8') as f:f.write('\n## R18 source morph\nFour primary source cards; SOURCES 1-4 switches to optional 5-8 bank. XY selects source 1/5, 2/6, 3/7 or 4/8 and blends between them. Depth zero bypasses the pad; full depth uses equal-power weights. Empty corners can be silent. X, Y and depth are DAW automation parameters.\n')
print('R18 applied')
edit('Source/GranulistDSP.h',[
('struct Slot {','''// Source motion uses note age, not beat position; the selected region remains the origin.
inline float sourceMotionPosition(float origin,int mode,double age,float seconds){
 origin=clamp(origin);double t=std::max(0.,age)/std::max(.05f,seconds);float f=float(t-std::floor(t));
 switch(mode){case 2:return origin+(1-origin)*float(std::min(1.,t));case 3:return origin+(1-origin)*f;case 4:{float ping=1-std::abs(2.f*float(t*.5-std::floor(t*.5))-1.f);return origin+(1-origin)*ping;}case 5:return origin*(1-float(std::min(1.,t)));default:return origin;}
}
struct Slot {'''),
('float positionOffset=0,pan=0;};','float positionOffset=0,pan=0;int motionMode=0;float motionSeconds=8;};'),
('double center=clamp(a[Position]+sl.positionOffset+.5f*a[Motion]*float(std::sin(2*pi*r.motionPhase)));','double center=sl.motionMode==0?clamp(a[Position]+sl.positionOffset+.5f*a[Motion]*float(std::sin(2*pi*r.motionPhase))):sourceMotionPosition(a[Position]+sl.positionOffset,sl.motionMode,double(samples)/sr,sl.motionSeconds);')])
edit('Source/Plugin.cpp',[
('std::atomic<float>* positionOffset;std::atomic<float>* pan;','std::atomic<float>* positionOffset;std::atomic<float>* pan;std::atomic<float>* motionMode;std::atomic<float>* motionSeconds;'),
('q(id("slotPan",i)),{}};','q(id("slotPan",i)),q(id("sourceMotion",i)),q(id("sourceMotionTime",i)),{}};'),
('||k.startsWith("sourceMorph");','||k.startsWith("sourceMorph")||k.startsWith("sourceMotion");'),
('f("sourceMorphDepth","Source morph depth",0,1,0);return l;','f("sourceMorphDepth","Source morph depth",0,1,0);for(int i=0;i<8;++i){auto n="Source "+String(i+1)+" ";ch(id("sourceMotion",i),n+"Motion",{"Layer motion","Fixed region","One shot","Forward loop","Ping pong","Reverse one shot"},0);f(id("sourceMotionTime",i),n+"Motion time",.05f,60,8,.01f);}return l;'),
('x.positionOffset=read(z.positionOffset);x.pan=read(z.pan);','x.positionOffset=read(z.positionOffset);x.pan=read(z.pan);x.motionMode=int(read(z.motionMode));x.motionSeconds=read(z.motionSeconds);'),
('||key.startsWith("sourceMorph"))','||key.startsWith("sourceMorph")||key.startsWith("sourceMotion"))'),
('else if(key.startsWith("pitch"))','else if(key.startsWith("sourceMotionTime")){s.textFromValueFunction=[](double v){return String(v,2)+" s";};s.valueFromTextFunction=[](const String& t){return t.getDoubleValue();};}\n else if(key.startsWith("pitch"))')])
edit('Source/InstrumentEditor.h',[
('ComboBox voices,target,patches;','ComboBox voices,target,patches,motionMode;std::unique_ptr<AP::ComboBoxAttachment> motionA;'),
('source.clear();for(auto k:{"gain","pitch","start","end","offset","slotPan"})','source.clear();motionA.reset();motionA=std::make_unique<AP::ComboBoxAttachment>(p.state,id("sourceMotion",i),motionMode);for(auto k:{"gain","pitch","start","end","offset","slotPan","sourceMotionTime"})'),
('String(k)=="slotPan"?"Source pan":String(k).toUpperCase(),true);resized();','String(k)=="slotPan"?"Source pan":String(k)=="sourceMotionTime"?"Sweep time":String(k).toUpperCase(),true);source.back()->s.setSkewFactorFromMidPoint(5);resized();'),
('&hold,&morph,&bankButton})','&hold,&morph,&bankButton,&motionMode})'),
('morphDepth=std::make_unique<Knob>','motionMode.addItemList({"Layer motion","Fixed region","One shot","Forward loop","Ping pong","Reverse one shot"},1);motionMode.setTooltip("Source motion starts at the selected position independently for every note. Sweep time is in seconds.");morphDepth=std::make_unique<Knob>'),
('bankButton.setBounds(sh.removeFromRight(125).reduced(2,0));','bankButton.setBounds(sh.removeFromRight(125).reduced(2,0));motionMode.setBounds(sh.removeFromRight(150).reduced(2,0));')])
edit('Tests/source_morph.cpp', [('std::cout<<"Four sources, corner morph, equal power and transparent bypass passed.\\n";','''for(int j=0;j<4;++j)c.slots[j].gain=1;auto& sl=c.slots[0];sl.motionMode=2;sl.motionSeconds=2;d->begin(c,false,0);t=0;render(12000);float first=d->sourceAnchor(0,0);render(24000);float later=d->sourceAnchor(0,0);check(later>first+.2f,"per-note source sweep changes actual position");render(36000);check(d->sourceAnchor(0,0)>.98f,"one shot holds end");check(std::abs(sourceMotionPosition(.2f,4,3.,2.f)-.6f)<.001f,"ping pong return");check(std::abs(sourceMotionPosition(.2f,3,2.5,2.f)-.4f)<.001f,"loop wrap");check(std::abs(sourceMotionPosition(.8f,5,1.,2.f)-.4f)<.001f,"reverse one shot");std::cout<<"Four sources, corner morph, equal power, transparent bypass and independent source motion passed.\\n";''')])
edit('Tests/editor_preview.cpp', [('p->set(id("offset",7),.24f);MemoryBlock saved;','p->set(id("offset",7),.24f);p->set("sourceMorphX",.37f);p->set(id("sourceMotion",7),4);p->set(id("sourceMotionTime",7),3.25f);MemoryBlock saved;'),('||q->v("autoGate")!=0)return false;','||q->v("autoGate")!=0||std::abs(q->v("sourceMorphX")-.37f)>.001f||q->v(id("sourceMotion",7))!=4||std::abs(q->v(id("sourceMotionTime",7))-3.25f)>.001f)return false;')])
with (root/'INSTRUMENT.md').open('a',encoding='utf-8') as f:f.write('\nEach sample now has a motion mode and sweep time: Layer motion (existing behavior), Fixed region, One shot, Forward loop, Ping pong, Reverse one shot. The sweep starts from the selected extraction position, and is retriggered by each note. One shots stop at their endpoint. Fixed region disables the layer motion oscillator, but still permits position automation and modulation.\n')
