#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Factory.h"
#include "LiveCapture.h"
#include "AudioTake.h"
#include <fstream>
#include <filesystem>
namespace studio {
using namespace juce;
using State=AudioProcessorValueTreeState;
static const auto schema=specs();
static String pid(int k){return "studio"+String(k);}
static State::ParameterLayout layout(){
 State::ParameterLayout list;
 for(int k=0;k<all;k++){
  auto& d=schema[k];String name=(k<4*Count?String(k/Count+1)+" ":"Main ")+String(d.name);
  ParameterID id{pid(k),1};
  if(d.items.empty()){
   NormalisableRange<float> range(d.lo,d.hi,d.step);
   if(d.hi>=8&&d.lo>=0&&d.step==0)range.skew=.4f;
   list.add(std::make_unique<AudioParameterFloat>(id,name,range,d.value));
  }else{
   StringArray choices;for(auto& item:d.items)choices.add(String(item));
   list.add(std::make_unique<AudioParameterChoice>(id,name,choices,int(d.value)));
  }
 }
 return list;
}
struct Instrument final: AudioProcessor {
 State state;
 std::atomic<float>* raw[all]{};
 std::shared_ptr<Sound> samples[4];
 String paths[4];
 std::atomic<float> cursor[4],peak{0};
 std::atomic<int> selection{-1};
 std::atomic<bool> applying{false};
 std::unique_ptr<LiveCapture> live;
 File lastTake;
 float loggedTempo=-1;
 bool initialNotes=false;
 std::atomic<int> changeStamp{0};
 int previousStamp=0;
 Stereo lastOutput{},joinFrom{};
 float join=0;
 bool startLive(File parent){
  if(live||getSampleRate()<8000)return false;
  auto f=parent.getNonexistentChildFile("Forge "+Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S"),"",false);
  if(!f.createDirectory().wasOk())return false;
  auto fresh=std::make_unique<LiveCapture>();
  if(!fresh->start(std::filesystem::u8path(f.getFullPathName().toStdString()),getSampleRate(),schema))return false;
  lastTake=f;
  {const ScopedLock guard(getCallbackLock());loggedTempo=-1;initialNotes=true;live=std::move(fresh);}
  return true;
 }
 bool stopLive(){
  std::unique_ptr<LiveCapture> closing;
  {const ScopedLock guard(getCallbackLock());closing=std::move(live);}
  if(!closing)return true;
  for(int i=0;i<16;i++){unsigned char end[]={static_cast<unsigned char>(176+i),123,0};closing->message(end,3,0);}
  closing->finish();return !closing->fault&&!closing->overflow;
 }
 void applySound(const Patch& design,int id,int style=-1,float hand=.48f,int edition=-1){
  applying=true;
  for(int i=0;i<all;i++){
   if(!(i<4*Count?recipeLayer(i%Count):recipeMaster(i-4*Count)))continue;
   float target=i<4*Count?design.layer[i/Count][i%Count]:design.main[i-4*Count];
   if(std::abs(raw[i]->load()-target)>.000001f)set(i,target);
  }
  if(style>=0&&raw[4*Count+MatchStyle]->load()>.5f){
   set(4*Count+PlayFeel,float(style));set(4*Count+ChangeTime,hand);
  }
  if(edition>=0)set(4*Count+Enhanced,float(edition));
  selection=id;++changeStamp;applying=false;
 }
 void selectSound(int index){
  index=std::clamp(index,0,soundCount-1);
  applySound(soundDesign(index,schema,true),index,arrangement[index].feel,handoffFor(index));
 }
 
 std::atomic<int> active{0};
 std::atomic<bool> hold{false};
 int held=-1;
 bool mouseDownLast=false;int tapRemaining=0;
 bool audition=false;
 std::atomic<bool> previewing{false},keyDown{false};
 std::atomic<int> lastFire{0};
 std::atomic<float> trip{-1},tileEnergy{0},glassEnergy{0};
 std::atomic<int> partner{-1};
 std::atomic<bool> tapped{false};
 std::atomic<float> seekBlend{0},actualProbeX{0},actualProbeY{0};
 std::atomic<float> seekX{0},seekY{0},seekW{0},seekH{1},depth{0};
 void stopMouse(int offset){
  audition=false;previewing=false;tapRemaining=0;
  for(auto& v:synth.voice)if(v.key>=0&&v.mouse&&!v.up){
   if(live){unsigned char m[]={143,static_cast<unsigned char>(v.key),0};live->message(m,3,offset);}
   synth.release(v);
  }
 }
 MidiKeyboardState keyboard;
 Synth synth;
 drift::AudioTake take;
 std::atomic<float> motionX{0},motionY{0};
 Instrument():AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)),state(*this,nullptr,"GranulistForge",layout()){
  for(int i=0;i<all;i++)raw[i]=state.getRawParameterValue(pid(i));
  for(int i=0;i<4;i++){cursor[i]=0;}
 }
 int anchor()const{return 60+int(raw[4*Count+TargetKey]->load());}
 bool match(int i,bool infer){
  int base=Count*i;
  std::shared_ptr<Sound> sound;{const ScopedLock guard(getCallbackLock());sound=samples[i];}
  if(!sound)return false;
  int pc=int(raw[base+Original]->load())-1;
  if(infer||pc<0)pc=sound->suggested();
  if(pc<0)return false;
  int key=anchor();
  float cents=sound->correction(pc);
  set(base+Original,float(pc+1));set(base+Root,float(key));
  set(base+Tune,float(forge::closest(pc,key%12)));
  set(base+SourceError,cents);set(base+Fine,-cents);
  return true;
 }
 bool load(int i,File file,bool recall=false){
  AudioFormatManager fm;fm.registerBasicFormats();
  std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(file));
  if(!reader||reader->sampleRate<8000||reader->sampleRate>384000||reader->lengthInSamples<64||reader->lengthInSamples>std::min(600*reader->sampleRate,64000000.))return false;
  int n=int(reader->lengthInSamples);AudioBuffer<float> buffer(2,n);
  if(!reader->read(&buffer,0,n,0,true,true))return false;
  auto s=std::make_shared<Sound>();s->rate=reader->sampleRate;
  s->l.resize(n);s->r.resize(n);
  for(int j=0;j<n;j++){
   auto clean=[](float f){return std::isfinite(f)?clamp(f,-8,8):0.f;};
   s->l[j]=clean(buffer.getSample(0,j));s->r[j]=clean(buffer.getSample(reader->numChannels>1?1:0,j));
  }
  s->scan();s->hint=forge::fileHint(file.getFileNameWithoutExtension().toStdString(),s->analysis.pc);
  install(i,s,file.getFullPathName());
  if(!recall){
   int base=i*Count,pc=s->suggested();
   set(base+Original,float(pc+1));set(base+Tune,0);set(base+Fine,0);set(base+SourceError,pc<0?0:s->correction(pc));
   set(base+Root,float(anchor()));set(base+Solo,0);set(base+Enable,1);
   if(raw[4*Count+AutoTune]->load()>.5f)match(i,true);
   else if(pc>=0)set(base+Root,float(60+pc));
  }
  return true;
 }
 void install(int i,std::shared_ptr<Sound> s,String path){
  {const ScopedLock lock(getCallbackLock());samples[i].swap(s);paths[i]=path;synth.sound[i]=samples[i].get();synth.panic();held=-1;}
 }
 void set(int index,float v){
  auto param=state.getParameter(pid(index));param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(v));param->endChangeGesture();
 }
 void prepareToPlay(double rate,int)override{if(live&&live->rate!=uint32_t(rate))stopLive();lastOutput={};join=0;lastFire=int(raw[4*Count+ReturnFire]->load());audition=false;previewing=false;tapRemaining=0;take.finish();held=-1;synth.prepare(float(rate));keyboard.reset();}
 void releaseResources()override{take.finish();synth.panic();held=-1;}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void event(const MidiMessage& m,int offset){
  int ch=m.getChannel();auto& e=synth.exp[ch];
  if(m.isNoteOn()){
   stopMouse(offset);
   if(held>=0&&synth.adaptive()){
    if(live){
     unsigned char old[]={143,static_cast<unsigned char>(held),0};
     unsigned char next[]={159,static_cast<unsigned char>(m.getNoteNumber()),m.getVelocity()};
     live->message(old,3,offset);live->message(next,3,offset);
    }
    synth.off(held,0);held=m.getNoteNumber();synth.on(held,0,m.getFloatVelocity());
   }else synth.on(m.getNoteNumber(),ch,m.getFloatVelocity());
  }
  else if(m.isNoteOff())synth.off(m.getNoteNumber(),ch);
  else if(m.isAllNotesOff()||m.isAllSoundOff()){synth.panic();hold=false;held=-1;}
  else if(m.isPitchWheel())e.bend=(m.getPitchWheelValue()-8192)/8192.f;
  else if(m.isChannelPressure())e.pressure=m.getChannelPressureValue()/127.f;
  else if(m.isAftertouch()){for(auto& v:synth.voice)if(v.key==m.getNoteNumber()&&v.ch==ch)v.pressure=m.getAfterTouchValue()/127.f;}
  else if(m.isController()){
   float val=m.getControllerValue()/127.f;
   if(m.getControllerNumber()==74)e.slide=val;
   if(m.getControllerNumber()==1)e.wheel=val;
   if(m.getControllerNumber()==64)synth.sustain(ch,val>=.5f);
  }
 }
 void processBlock(AudioBuffer<float>& buf,MidiBuffer& midi)override{
  ScopedNoDenormals noDenormals;buf.clear();if(buf.getNumChannels()<2)return;
  if(!applying||synth.patch.main[Voices]<1){
  for(int i=0;i<4;i++){
   for(int j=0;j<Count;j++)synth.patch.layer[i][j]=raw[i*Count+j]->load();

  }
  for(int j=0;j<Total;j++)synth.patch.main[j]=raw[4*Count+j]->load();
  auto g=synth.patch.main;
  for(int i=0;i<4;i++)synth.explore[i]=g[Touch+i]>.5f?g[TouchPosition+i]:g[Pin+i]>.5f?g[PinPosition+i]:-1;
  if(previousStamp!=changeStamp.load()){previousStamp=changeStamp.load();join=1;joinFrom=lastOutput;}
  }
  if(live){
   live->params(synth.patch);
   if(initialNotes){
    live->change(all+1,held>=0?1.f:0.f);
    for(auto& v:synth.voice)if(v.key>=0&&!v.up){
     unsigned char msg[]={static_cast<unsigned char>(144+(v.ch?v.ch-1:15)),static_cast<unsigned char>(v.key),static_cast<unsigned char>(std::clamp(int(v.vel*127),1,127))};
     live->message(msg,3,0);
    }
    initialNotes=false;
   }
  }
  auto perf=synth.patch.main;
  bool pressed=perf[Finder]&&perf[MouseGate]&&!perf[ClickKeys];
  bool click=tapped.exchange(false);
  bool timed=perf[Finder]&&perf[HomeOn];
  int edge=int(perf[ReturnFire]);
  int oldEdge=lastFire.exchange(edge);
  bool run=timed&&oldEdge>=0&&oldEdge!=edge;
  bool hit=(pressed&&!mouseDownLast)||(click&&perf[Finder]&&!perf[ClickKeys]);
  if(audition&&timed&&hit){
   // Keep the timed preview alive while dragging or exploring. A new
   // destination sends a separate Replay edge, a grip edit does not.
   if(run)synth.replay();
   hit=run=false;
  }
  if(audition&&(!timed||hold.load()||run)){
   stopMouse(0);
   if(run)run=false; // Stop button for an unaccompanied timed audition
  }
  if(!audition&&((!pressed&&tapRemaining<=0)||hold.load()||!perf[Finder]||perf[ClickKeys]))stopMouse(0);
  bool playing=hold.load();
  for(auto& v:synth.voice)if(v.key>=0&&!v.up&&!v.mouse)playing=true;
  if(run&&playing)synth.replay();
  if((hit||run)&&!playing){
   stopMouse(0);
   int key=anchor();synth.on(key,0,.82f,true);
   audition=timed&&(run||!perf[ProbeOn]);previewing=audition;
   tapRemaining=audition?0:int(.145f*synth.sr);
   if(live){unsigned char m[]={159,static_cast<unsigned char>(key),104};live->message(m,3,0);}
  }
  if(audition){
   bool done=true;
   for(auto& v:synth.voice)if(v.key>=0&&v.mouse&&!v.up){
    auto& route=v.seeker;
    if(!route.arrived||route.age-route.landedAt<.35||pressed||route.probing||perf[ProbeOn])done=false;
   }
   if(done)stopMouse(0);
  }
  mouseDownLast=pressed;
  int desired=hold.load()?(synth.adaptive()&&held>=0?held:anchor()):-1;
  if(desired!=held){
   if(live){
    live->change(all+1,desired>=0?1.f:0.f);
    if(held>=0){unsigned char m[]={143,static_cast<unsigned char>(held),0};live->message(m,3,0);}
    if(desired>=0){unsigned char m[]={159,static_cast<unsigned char>(desired),104};live->message(m,3,0);}
   }
   if(held>=0)synth.off(held,0);
   if(desired>=0)synth.on(desired,0,.82f);
   held=desired;
  }
  if(auto play=getPlayHead())if(auto info=play->getPosition())if(auto tempo=info->getBpm())synth.bpm=clamp(float(*tempo),10,500);
  if(live&&loggedTempo!=synth.bpm){loggedTempo=synth.bpm;live->change(all,loggedTempo);}
  keyboard.processNextMidiBuffer(midi,0,buf.getNumSamples(),true);
  auto it=midi.begin();float top=0;
  auto left=buf.getWritePointer(0),right=buf.getWritePointer(1);
  for(int j=0;j<buf.getNumSamples();j++){
   while(it!=midi.end()&&(*it).samplePosition<=j){auto metadata=*it;if(live)live->message(metadata.data,metadata.numBytes,j);event(metadata.getMessage(),j);++it;}
   if(tapRemaining>0&&--tapRemaining==0&&!pressed)stopMouse(j);
   auto z=synth.next();
   if(join>0){float f=drift::smooth(join);z=z*(1-f)+joinFrom*f;join-=1.f/(.014f*synth.sr);}
   lastOutput=z;left[j]=z.l;right[j]=z.r;top=std::max(top,std::max(std::abs(z.l),std::abs(z.r)));
  }
  if(live)live->capture(left,right,buf.getNumSamples());
  take.capture(left,right,size_t(buf.getNumSamples()));motionX=synth.actualX;motionY=synth.actualY;
  midi.clear();peak=std::max(top,peak.load()*.9f);
  bool heldKey=false;int count=0;uint64_t latest=0;float mixDepth=0,level=0,progress=-1;int donor=-1;
  for(auto& v:synth.voice)if(v.key>=0){

   count++;mixDepth=std::max(mixDepth,v.seeker.depth);
   heldKey|=!v.up&&!v.mouse;float strength=0;int selected=-1;
   for(int i=0;i<4;i++){
    float other=v.seeker.probing?drift::smooth(v.seeker.depth):0;
    float lane=(v.seeker.primed?v.hand[i]:synth.weights[i])*(1-other);
    float probe=v.alt[i]*other;
    if(lane+probe>strength&&synth.sound[i]){strength=lane+probe;selected=i;}
    level=std::max(level,(lane*v.layer[i].tiles.energy+probe*v.away[i].tiles.energy)*v.layer[i].env);
   }
   if(v.stamp>latest){
    seekBlend=float(v.seekMix);actualProbeX=v.seeker.probe.x;actualProbeY=v.seeker.probe.y;
    for(int i=0;i<4;i++)cursor[i]=v.dual?v.normal[i].position:v.layer[i].position;
    latest=v.stamp;auto& a=v.seeker.main;seekX=a.x;seekY=a.y;seekW=a.width;seekH=a.height;
    progress=v.seeker.wasReturn?(v.seeker.atStart?-2.f:v.seeker.progress):-1;
    donor=selected<0?-1:synth.spectra.partner[selected];
   }
  }
  depth=mixDepth;active=count;keyDown=heldKey;trip=progress;partner=donor;
  tileEnergy=level;glassEnergy=synth.spectra.activity;
 }
 void getStateInformation(MemoryBlock& data)override{
  auto t=state.copyState();t.setProperty("factoryIndex",selection.load(),nullptr);{const ScopedLock lock(getCallbackLock());for(int i=0;i<4;i++)t.setProperty("file"+String(i),paths[i],nullptr);}
  if(auto xml=t.createXml())copyXmlToBinary(*xml,data);
 }
 void setStateInformation(const void* data,int n)override{
  auto xml=getXmlFromBinary(data,n);if(!xml||!xml->hasTagName("GranulistForge"))return;
  auto t=ValueTree::fromXml(*xml);selection=std::clamp(int(t.getProperty("factoryIndex",-1)),-1,soundCount-1);
  for(auto child:t){
   auto id=child.getProperty("id").toString();
   if(id==pid(4*Count+MouseGate)||id==pid(4*Count+ProbeOn))child.setProperty("value",0.f,nullptr);
  }
  // Sessions predating the extra controls must load dry even over a wet session.
  for(int k:{Mosaic,Spectra,SpectraPair}){
   auto id=pid(4*Count+k);
   if(!t.getChildWithProperty("id",id).isValid()){
    ValueTree param("PARAM");param.setProperty("id",id,nullptr);param.setProperty("value",0.f,nullptr);
    t.appendChild(param,nullptr);
   }
  }
  // Existing sessions keep their 2.6 character when either effect was active.
  auto prior=[&](int k){return float(t.getChildWithProperty("id",pid(4*Count+k)).getProperty("value",0.f));};
  for(int k:{TileMode,GlassMode,ReturnUnit,ReturnFire,TileBypass,GlassBypass}){
   auto id=pid(4*Count+k);
   if(!t.getChildWithProperty("id",id).isValid()){
    ValueTree param("PARAM");param.setProperty("id",id,nullptr);
    float old=k==TileMode&&prior(Mosaic)>0?3.f:k==GlassMode&&prior(Spectra)>0?2.f:0.f;
    param.setProperty("value",old,nullptr);t.appendChild(param,nullptr);
   }
  }
  // Pre-3.1 sessions keep direct scrubbing, global voices and the user's playing style.
  bool pre31=!t.getChildWithProperty("id",pid(4*Count+Enhanced)).isValid();
  Patch upgraded{};
  if(pre31&&selection.load()>=0)orchestrate(upgraded,selection.load());
  for(int k=SeekFade;k<Total;k++){
   auto id=pid(4*Count+k);
   if(!t.getChildWithProperty("id",id).isValid()){
    ValueTree param("PARAM");param.setProperty("id",id,nullptr);
    float fallback=schema[4*Count+k].value;
    if(pre31&&(k==ScrubGlide||k==MatchStyle||k==Enhanced))fallback=0;
    if(pre31&&k>=Living&&selection.load()>=0)fallback=upgraded.main[k];
    param.setProperty("value",fallback,nullptr);t.appendChild(param,nullptr);
   }
  }
  lastFire=int(prior(ReturnFire));
  tapped=false;mouseDownLast=false;
  state.replaceState(t);
  for(int i=0;i<4;i++){
   String path=t["file"+String(i)].toString();
   if(!File::isAbsolutePath(path)||!load(i,File(path),true))install(i,{},path);
  }
 }
 const String getName()const override{return "Drift Granulist Forge";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 bool supportsMPE()const override{return true;}
 double getTailLengthSeconds()const override{return 32;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
};
static Colour ink(0xff101315),panel(0xff1b2023),line(0xff374147),white(0xffebeeeb),mute(0xffa8b2b6);
static Colour accents[]={Colour(0xff7ee0ca),Colour(0xffffbe80),Colour(0xff96bcff),Colour(0xffd8a9fa)};
struct Skin: LookAndFeel_V4 {
 Skin(){
  setColour(TextButton::buttonColourId,Colour(0xff262d31));setColour(TextButton::textColourOffId,white);
  setColour(ComboBox::backgroundColourId,ink);setColour(ComboBox::outlineColourId,line);
  setColour(PopupMenu::backgroundColourId,panel);setColour(PopupMenu::textColourId,white);
  setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
 }
 void drawButtonBackground(Graphics& g,Button& b,const Colour& colour,bool over,bool down)override{
  auto rect=b.getLocalBounds().toFloat().reduced(.5f);
  g.setColour(colour.brighter(down?.17f:over?.09f:0.f));g.fillRoundedRectangle(rect,4);
  g.setColour(line.withAlpha(.55f));g.drawRoundedRectangle(rect,4,1);
 }
 Font getTextButtonFont(TextButton&,int)override{return Font(FontOptions(13.f));}
 Font getComboBoxFont(ComboBox&)override{return Font(FontOptions(13.f));}
 void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float t,float a,float b,Slider& s)override{
  float cx=x+w*.5f,cy=y+h*.5f,r=std::min(w,h)*.45f;
  auto c=s.findColour(Slider::rotarySliderFillColourId);
  for(int i=0;i<2;i++){
   Path p;p.addCentredArc(cx,cy,r,r,0,a,i?mix(a,b,t):b,true);
   g.setColour(i?c:line);g.strokePath(p,PathStrokeType(3,PathStrokeType::curved,PathStrokeType::rounded));
  }
  r-=4;g.setGradientFill(ColourGradient(Colour(0xff404e52),cx,cy-r,ink,cx,cy+r,false));g.fillEllipse(cx-r,cy-r,2*r,2*r);
  g.setColour(c.withAlpha(.20f));g.drawEllipse(cx-r,cy-r,2*r,2*r,1.f);
  g.setColour(c.withAlpha(.65f));g.fillEllipse(cx-1.5f,cy-1.5f,3.f,3.f);
  float ang=mix(a,b,t);g.setColour(white);g.drawLine(cx+.45f*r*std::sin(ang),cy-.45f*r*std::cos(ang),cx+.9f*r*std::sin(ang),cy-.9f*r*std::cos(ang),2);
 }
};
struct Field: Component {
 Slider dial;ComboBox box;
 std::unique_ptr<State::SliderAttachment> slider;
 std::unique_ptr<State::ComboBoxAttachment> choice;
 String name;
 Field(){addChildComponent(dial);addChildComponent(box);}
 void bind(Instrument& processor,int index,Colour c){
  slider.reset();choice.reset();box.clear(dontSendNotification);
  setVisible(index>=0);if(index<0)return;
  auto& d=schema[index];name=String(d.name);
  bool rotary=d.items.empty();dial.setVisible(rotary);box.setVisible(!rotary);
  if(rotary){
   dial.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);dial.setTextBoxStyle(Slider::TextBoxBelow,false,86,18);
   dial.setColour(Slider::rotarySliderFillColourId,c);
   slider=std::make_unique<State::SliderAttachment>(processor.state,pid(index),dial);
   int precision=d.step?0:d.hi>=100?1:3;
   dial.valueFromTextFunction=nullptr;
   dial.textFromValueFunction=[precision](double v){
    if(std::abs(v)<.0005)v=0;
    String t(v,precision);
    return precision?t.trimCharactersAtEnd("0").trimCharactersAtEnd("."):t;
   };
   dial.updateText();
   dial.setDoubleClickReturnValue(true,d.value);
  }else{
   int j=1;for(auto& item:d.items)box.addItem(String(item),j++);
   choice=std::make_unique<State::ComboBoxAttachment>(processor.state,pid(index),box);
  }
  repaint();
 }
 void resized()override{dial.setBounds(0,18,getWidth(),getHeight()-19);box.setBounds(4,getHeight()/2-7,getWidth()-8,29);}
 void paint(Graphics& g)override{
  g.setColour(mute);g.setFont(13.f);g.drawText(name,0,1,getWidth(),17,Justification::centred);
 }
};
#include "Browser.h"
#include "VoicePanel.h"
struct Strip {
 TextButton file,leave,muteButton,solo,match,pin;
 ComboBox note;
 Slider tune,fine,hybrid,level;
 std::unique_ptr<State::SliderAttachment> sliders[4];
 Rectangle<int> rect,wave;
};
struct Editor final: AudioProcessorEditor, FileDragAndDropTarget,private Timer {
 Instrument& proc;Skin skin;
 int slot=0,page=0,drag=-1;
 int lastMode=-1,maskView=0,previous=-1;
 TextButton xySources;
 bool drawing=false;
 SoundShelf shelf{proc};
 TextButton browse,editionButton,styleMode;
 VoicePanel31 voicesPanel{proc};
 Slider scrubTime,jumpTime;
 std::unique_ptr<State::SliderAttachment> scrubLink,jumpLink;
 int lastEdition=-1;
 void browseSounds(bool open){
  shelf.setVisible(open);
  if(open){shelf.refresh(false);shelf.reveal(shown);shelf.toFront(false);}
  browse.setButtonText(open?"Back to edit":"Browse 200");
  browse.setColour(TextButton::buttonColourId,open?accents[0]:Colour(0xff244039));
  browse.setColour(TextButton::textColourOffId,open?ink:accents[0]);
 }
 ComboBox bank,patchName;
 TextButton previousSound,nextSound,savePatch,openPatch;
 int shown=-2;String customTitle;
 static constexpr int base=4*Count;
 void showIndex(int n){
  if(shelf.isVisible())shelf.reveal(n);
  shown=n;int group=n<0?0:n/10;
  bank.setSelectedId(group+1,dontSendNotification);patchName.clear(dontSendNotification);
  for(int i=group*10;i<group*10+10;i++)patchName.addItem(String(i+1).paddedLeft('0',3)+"   "+String(factory[i].title),i+1);
  patchName.setTextWhenNothingSelected(customTitle.isEmpty()?"Choose a preset":customTitle);
  patchName.setSelectedId(n+1,dontSendNotification);
 }
 void pick(int index){
  int n=(index+soundCount)%soundCount;customTitle.clear();proc.selectSound(n);showIndex(n);status.clear();
 }
 void saveDesign(){
  chooser=std::make_unique<FileChooser>("Save Forge recipe",File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("My Pad.forge"),"*.forge");
  Component::SafePointer<Editor> safe(this);
  chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting,[safe](const FileChooser& fc){
   if(!safe||fc.getResult()==File())return;
   XmlElement design("ForgeRecipe");design.setAttribute("version",1);
   design.setAttribute("style",int(safe->value(base+PlayFeel)));
   design.setAttribute("handoff",double(safe->value(base+ChangeTime)));
   design.setAttribute("enhanced",int(safe->value(base+Enhanced)));
   for(int i=0;i<all;i++)if(i<4*Count?recipeLayer(i%Count):recipeMaster(i-4*Count))
    design.setAttribute(pid(i),double(safe->value(i)));
   safe->tell(design.writeTo(fc.getResult().withFileExtension("forge"))?"Recipe saved":"Could not save recipe");
  });
 }
 void loadDesign(){
  chooser=std::make_unique<FileChooser>("Open Forge recipe",File(),"*.forge");
  Component::SafePointer<Editor> safe(this);
  chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[safe](const FileChooser& fc){
   if(!safe||fc.getResult()==File())return;
   auto x=XmlDocument::parse(fc.getResult());
   if(!x||!x->hasTagName("ForgeRecipe")||x->getIntAttribute("version")!=1){safe->tell("Invalid recipe");return;}
   Patch p{};
   for(int i=0;i<all;i++){
    if(!(i<4*Count?recipeLayer(i%Count):recipeMaster(i-4*Count)))continue;
    auto& d=schema[i];float v=float(x->getDoubleAttribute(pid(i),d.value));
    if(!std::isfinite(v)||v<d.lo||v>d.hi){safe->tell("Invalid recipe value");return;}
    if(d.step==1)v=std::round(v);
    if(i<4*Count)p.layer[i/Count][i%Count]=v;else p.main[i-4*Count]=v;
   }
   int feel=x->getIntAttribute("style",-1),edition=x->getIntAttribute("enhanced",0);
   float seconds=float(x->getDoubleAttribute("handoff",.48));
   if(feel< -1||feel>5||edition<0||edition>1||!std::isfinite(seconds)||seconds<.045f||seconds>3){safe->tell("Invalid play settings");return;}
   safe->proc.applySound(p,-1,feel,seconds,edition);safe->customTitle=fc.getResult().getFileNameWithoutExtension();safe->showIndex(-1);
  });
 }
 void pinLane(int i){
  if(value(base+Pin+i)>.5f){proc.set(base+Pin+i,0);return;}
  float x=proc.active.load()?clamp((proc.cursor[i].load()-startOf(i))/spanOf(i)):value(i*Count+Pos);
  proc.set(base+PinPosition+i,x);proc.set(base+Pin+i,1);
 }
 int touchLane=-1;
 void touch(int i,float x){
  if(i!=touchLane){endTouch();touchLane=i;proc.state.getParameter(pid(base+TouchPosition+i))->beginChangeGesture();}
  auto* param=proc.state.getParameter(pid(base+TouchPosition+i));
  param->setValueNotifyingHost(param->convertTo0to1(x));
  if(value(base+Touch+i)<.5f)proc.set(base+Touch+i,1);
 }
 void endTouch(){
  if(touchLane<0)return;
  proc.set(base+Touch+touchLane,0);proc.state.getParameter(pid(base+TouchPosition+touchLane))->endChangeGesture();touchLane=-1;
 }
 
 std::vector<Point<float>> gesture;
 ComboBox bandMenu;
 bool inserts=false;
 TextButton rackPage;
 TextButton capture,exportTake,loop,record;
 Slider duration;
 std::unique_ptr<State::SliderAttachment> timeBinding;
 Strip rows[4];
 TextButton tabs[10],store[4],reset,matchAll,autoLoad,hold,balanceButton;
 ComboBox key,styles;
 Slider seekFade;
 ComboBox voiceMenu,laneVoice[4];
 std::unique_ptr<State::ComboBoxAttachment> laneAttachment[4];
 int boundModel=-1;
 int padModel()const{
  if(value(base+Enhanced)<.5f)return 0;
  return int(value(base+LocalStart+slot*LocalCount));
 }
 TextButton detail;
 bool voicing=false;
 std::unique_ptr<State::SliderAttachment> fadeLink;
 std::unique_ptr<State::ComboBoxAttachment> voiceLink;
 TextButton finder,colourPad,homeSwitch,seekEdit;
 ComboBox motionMenu,widthMenu,clickMenu,pairMenu;
 Slider tiles,glass,waitTime,travelTime;
 ComboBox tileStyle,glassStyle,units;
 TextButton replay,tilePower,glassPower;
 std::unique_ptr<State::SliderAttachment> waitLink,travelLink;
 std::unique_ptr<State::ComboBoxAttachment> tileStyleLink,glassStyleLink,unitsLink;
 int lastUnit=-1;
 std::unique_ptr<State::SliderAttachment> tileLink,glassLink;
 std::unique_ptr<State::ComboBoxAttachment> pairLink;
 std::unique_ptr<State::ComboBoxAttachment> motionLink,widthLink,clickLink;
 bool probing=false,editingHome=false,mouseGate=false;
 float homeGrab=0,homeLeft=0,homeRight=0;
 int homeHit=0;
 void startMouse(){
  if(!mouseGate&&value(base+ClickKeys)<.5f){
   mouseGate=true;
   const ScopedLock lock(proc.getCallbackLock());
   proc.set(base+MouseGate,1);proc.tapped=true;
  }
 }
 float sourceAt(float y){
  int lo=-1,hi=-1;
  for(int i=0;i<4;i++){
   if(!source(i)||value(i*Count+Enable)<.5f)continue;
   auto w=rows[i].wave;
   if(y>=w.getY()&&y<=w.getBottom())return i/3.f;
   if(y>w.getBottom())lo=i;else if(hi<0)hi=i;
  }
  if(lo<0)return std::max(0,hi)/3.f;
  if(hi<0)return lo/3.f;
  float t=clamp((y-rows[lo].wave.getBottom())/std::max(1,rows[hi].wave.getY()-rows[lo].wave.getBottom()));
  return mix(float(lo),float(hi),t)/3.f;
 }
 void moveProbe(const MouseEvent& e){
  auto r=rows[0].wave;
  motionParam(ProbeX,clamp((e.position.x-r.getX())/r.getWidth()));
  motionParam(ProbeY,sourceAt(e.position.y));repaint();
 }
 void startProbe(const MouseEvent& e){
  if(boxDrag||editingHome)finishMove();
  probing=true;gestureFor(ProbeOn,ProbeY,true);moveProbe(e);motionParam(ProbeOn,1);startMouse();
 }
 void moveHome(const MouseEvent& e){
  auto r=rows[0].wave;float x=clamp((e.position.x-r.getX())/r.getWidth());
  float width=value(base+HomeWidth),centre=value(base+HomeX);
  if(homeHit==1||homeHit==2){
   float fixed=homeHit==1?homeRight:homeLeft;
   centre=(fixed+x)*.5f;width=clamp(std::abs(x-fixed),.001f,1);
  }else if(homeHit==3)width=clamp(homeRight-homeLeft+2*(x-homeGrab),.001f,1);
  else{centre=x-homeGrab;motionParam(HomeY,sourceAt(e.position.y));}
  motionParam(HomeWidth,width);motionParam(HomeX,clamp(centre,width*.5f,1-width*.5f));repaint();
 }
 void beginHome(const MouseEvent& e,float lanePos){
  auto r=rows[0].wave;float x=clamp((e.position.x-r.getX())/r.getWidth());
  auto win=drift::liveRegion(value(base+HomeX),value(base+HomeWidth));
  homeLeft=win.lo;homeRight=win.hi;homeGrab=0;homeHit=0;
  if(e.mods.isCtrlDown()){homeHit=3;homeGrab=x;}
  else if(std::abs(lanePos-value(base+HomeY))<.12f){
   auto h=drift::hitRegionWindow(win.lo*r.getWidth(),win.hi*r.getWidth(),x*r.getWidth());
   if(h==drift::RegionHit::Left)homeHit=1;
   if(h==drift::RegionHit::Right)homeHit=2;
   if(h==drift::RegionHit::Move)homeGrab=x-(win.lo+win.hi)*.5f;
  }
  editingHome=true;gestureFor(HomeX,HomeWidth,true);moveHome(e);
 }
 Slider change;
 std::unique_ptr<State::ComboBoxAttachment> styleLink;
 std::unique_ptr<State::SliderAttachment> changeLink;
 int boxDrag=0;
 float grabX=0,grabY=0,leftEdge=0,rightEdge=0,upper=0,lower=0;
 bool xyDrag=false;
 void motionParam(int k,float x){
  auto p=proc.state.getParameter(pid(base+k));
  p->setValueNotifyingHost(p->convertTo0to1(x));
 }
 void gestureFor(int first,int last,bool start){
  for(int k=first;k<=last;k++){
   auto p=proc.state.getParameter(pid(base+k));
   if(start)p->beginChangeGesture();else p->endChangeGesture();
  }
 }
 void finishMove(){
  if(mouseGate){proc.set(base+MouseGate,0);mouseGate=false;}
  if(probing){motionParam(ProbeOn,0);gestureFor(ProbeOn,ProbeY,false);probing=false;}
  if(editingHome){gestureFor(HomeX,HomeWidth,false);editingHome=false;}
  if(boxDrag)gestureFor(FindX,FindHeight,false);
  if(xyDrag)gestureFor(X,Y,false);
  if(boxDrag)gripCursor(0);
  boxDrag=0;xyDrag=false;
 }
 void toneSetup(){
  bool empty=true;
  for(int j=0;j<32;j++)if(value(base+Scenes+j)!=0)empty=false;
  if(empty){
   constexpr float initial[4][8]={
    {0,.68f,0,0,.7f,.12f,0,0},{.88f,0,.14f,.72f,0,0,0,.32f},
    {0,.83f,0,0,.18f,.86f,.6f,0},{.61f,0,.98f,.35f,0,.28f,.45f,.67f}};
   for(int i=0;i<4;i++)for(int j=0;j<8;j++)proc.set(base+Scenes+i*8+j,initial[i][j]);
  }
  if(value(base+ColourXY)<.5f)proc.set(base+ColourXY,1);
 }
 void wakeXY(){
  if(value(base+BlendXY)>.5f&&value(base+ColourXY)<.5f)return;
  bool empty=true;for(int k=0;k<32;k++)if(value(base+Scenes+k)!=0)empty=false;
  if(empty||value(base+Morph)<.0001f)toneSetup();
  if(value(base+Morph)<.0001f)proc.set(base+Morph,1);
 }
 Rectangle<float> windowBox(){
  auto r=rows[0].wave;
  float w=value(base+FindWidth),h=value(base+FindHeight);
  float x=clamp(value(base+FindX)-w*.5f,0,1-w);
  float y=clamp(.5f+3*value(base+FindY)-h*.5f,0,4-h);
  return {r.getX()+x*r.getWidth(),r.getCentreY()+(y-.5f)*laneHeight+4,
          w*r.getWidth(),h*laneHeight-8};
 }
 // Hit-test the exact box we draw, including the shorter Return target.
 Rectangle<float> paintedTarget(){
  auto b=windowBox();
  return value(base+HomeOn)>.5f?b.withTrimmedTop((laneHeight-8)*.5f+1):b;
 }
 struct Grips{float left,right,mid;};
 Grips grips(Rectangle<float> b){
  auto r=rows[0].wave;
  float c=clamp(b.getCentreX(),r.getX()+19.f,r.getRight()-19.f);
  return {std::max(float(r.getX()),std::min(b.getX(),c-25)),
          std::min(float(r.getRight()),std::max(b.getRight(),c+25)),c};
 }
 int hitTarget(Point<float> q){
  auto b=paintedTarget();auto a=grips(b);
  if(q.x<a.left-11||q.x>a.right+11||q.y<b.getY()-9||q.y>b.getBottom()+9)return 0;
  const float dx=std::abs(q.x-a.mid),dy=std::abs(q.y-b.getCentreY());
  if(dx<=10&&dy<=7)return 1;
  if(dx<=16){
   if(std::abs(q.y-b.getY())<=8)return 4;
   if(std::abs(q.y-b.getBottom())<=8)return 5;
  }
  if(dy<=std::max(14.f,b.getHeight()*.5f)){
   if(std::abs(q.x-a.left)<=10)return 2;
   if(std::abs(q.x-a.right)<=10)return 3;
  }
  return b.expanded(0,3).contains(q)||(dy<=12&&q.x>=a.left&&q.x<=a.right)?1:0;
 }
 int hoverGrip=0;
 bool inWaves(Point<float> q){
  auto w=rows[0].wave;
  return value(base+Finder)>.5f&&q.x>=w.getX()-7&&q.x<=w.getRight()+7&&q.y>=rows[0].rect.getY()-4&&q.y<top;
 }
 void gripCursor(int hit){
  if(hoverGrip==hit)return;
  hoverGrip=hit;
  auto cursorType=hit==1?MouseCursor::DraggingHandCursor:
                  hit==2||hit==3||hit==7?MouseCursor::LeftRightResizeCursor:
                  hit==4||hit==5?MouseCursor::UpDownResizeCursor:MouseCursor::NormalCursor;
  setMouseCursor(MouseCursor(cursorType));repaint();
 }
 void mouseMove(const MouseEvent& e)override{
  if(!boxDrag)gripCursor(inWaves(e.position)?hitTarget(e.position):0);
 }
 void mouseExit(const MouseEvent&)override{if(!boxDrag)gripCursor(0);}
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel)override{
  if(!boxDrag&&!probing&&!editingHome&&inWaves(e.position)&&hitTarget(e.position)){
   if(wheel.isInertial||wheel.deltaY==0)return;
   float w=clamp(value(base+FindWidth)*std::exp2(clamp(wheel.deltaY*2.f,-1.f,1.f)),.01f,1.f);
   float centre=(windowBox().getCentreX()-rows[0].wave.getX())/rows[0].wave.getWidth();
   proc.set(base+FindWidth,w);proc.set(base+FindX,clamp(centre,w*.5f,1-w*.5f));
   repaint();return;
  }
  Component::mouseWheelMove(e,wheel);
 }
 bool grabbed=false;
 float origX=0,origY=0,origWidth=0,origHeight=0;
 void beginBox(const MouseEvent& e){
  auto b=windowBox();auto q=e.position;
  int hit=hitTarget(q);
  grabbed=hit==1;
  boxDrag=e.mods.isCtrlDown()?7:e.mods.isShiftDown()?6:hit?hit:1;
  grabX=q.x;grabY=q.y;
  auto r=rows[0].wave;
  origWidth=value(base+FindWidth);origHeight=value(base+FindHeight);
  origX=(b.getCentreX()-r.getX())/r.getWidth();
  origY=.5f+(b.getCentreY()-r.getCentreY())/laneHeight;
  leftEdge=origX-origWidth*.5f;rightEdge=origX+origWidth*.5f;
  upper=origY-origHeight*.5f;lower=origY+origHeight*.5f;
  gripCursor(boxDrag);
  gestureFor(FindX,FindHeight,true);
  if((boxDrag==1&&!grabbed)||boxDrag==6)moveBox(e);
  // An empty-space placement starts another trip on held notes. Grabbing
  // or resizing an existing box is always a continuous edit.
  if(boxDrag==1&&!grabbed&&value(base+HomeOn)>.5f&&(proc.hold.load()||proc.keyDown.load()||proc.previewing.load()))
   proc.set(base+ReturnFire,1-value(base+ReturnFire));
  startMouse();
 }
 void moveBox(const MouseEvent& e){
  auto r=rows[0].wave;
  auto norm=[&](float x){return clamp((x-r.getX())/r.getWidth());};
  auto laneY=[&](float y){return clamp(.5f+(y-r.getCentreY())/laneHeight,0,4);};
  float w=origWidth,h=origHeight,x=origX,y=origY;
  const float dx=(e.position.x-grabX)/r.getWidth(),dy=(e.position.y-grabY)/laneHeight;
  // Relative resizing preserves the opposite edge and the pickup offset.
  if(boxDrag==2){w=clamp(origWidth-dx,.01f,std::max(.01f,rightEdge));x=rightEdge-.5f*w;}
  if(boxDrag==3){w=clamp(origWidth+dx,.01f,std::max(.01f,1-leftEdge));x=leftEdge+.5f*w;}
  if(boxDrag==4){h=clamp(origHeight-dy,1,std::max(1.f,lower));y=lower-h*.5f;}
  if(boxDrag==5){h=clamp(origHeight+dy,1,std::max(1.f,4-upper));y=upper+h*.5f;}
  if(boxDrag==7)w=clamp(origWidth+2*dx,.01f,1.f);
  if(boxDrag==1){
   if(grabbed&&std::abs(e.position.x-grabX)<2&&std::abs(e.position.y-grabY)<2)return;
   if(value(base+SeekMotion)>0)proc.set(base+SeekMotion,0);
   x=grabbed?origX+dx:norm(e.position.x);
   if(!grabbed)y=h<=1.001f?.5f+3*sourceAt(e.position.y):laneY(e.position.y);
   else{
    y=origY+(std::abs(e.position.y-grabY)<=3?0.f:dy);
    if(h<=1.001f&&std::abs(y-.5f-std::round(y-.5f))<.06f&&std::abs(dy)>.06f)y=.5f+std::round(y-.5f);
   }
  }
  if(boxDrag==6){
   float a=norm(grabX),b=norm(e.position.x);
   w=clamp(std::abs(b-a),.01f,1.f);x=(a+b)*.5f;
   float start=laneY(grabY),end=laneY(e.position.y);
   h=clamp(std::abs(end-start),1.f,4.f);y=(start+end)*.5f;
   if(h<=1)y=std::floor(std::min(3.999f,start))+.5f;
  }
  if(boxDrag!=4&&boxDrag!=5){
   if(boxDrag!=1)motionParam(FindWidth,w);
   motionParam(FindX,clamp(x,.5f*w,1-.5f*w));
  }
  if(boxDrag==1||boxDrag==4||boxDrag==5||boxDrag==6){
   if(boxDrag!=1)motionParam(FindHeight,h);
   motionParam(FindY,(clamp(y,.5f*h,4-.5f*h)-.5f)/3);
  }
  repaint();
 }
 std::unique_ptr<State::ComboBoxAttachment> targetAttachment;
 int top=0,rh=0,laneHeight=0;
 int moving=-1,handle=-1;
 bool audition=false;
 
 Rectangle<int> banner;
 double statusUntil=0;
 void tell(String t){status=t;statusUntil=Time::getMillisecondCounterHiRes()+5500;}
 std::shared_ptr<Sound> source(int i){
  const ScopedLock guard(proc.getCallbackLock());return proc.samples[i];
 }
 void choose(int i){slot=i;status.clear();bind();}
 void browseSource(int i){
  choose(i);
  chooser=std::make_unique<FileChooser>("Load audio",File(),"*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
  Component::SafePointer<Editor> safe(this);
  chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::canSelectMultipleItems,[safe,i](const FileChooser& fc){
   if(!safe)return;
   auto files=fc.getResults();int start=files.size()==4?0:i;
   for(int j=0;j<files.size()&&start+j<4;j++)safe->openFile(files[j],start+j);
  });
 }
 void align(){
  int count=0,missing=0,minor=0,major=0;
  for(int i=0;i<4;i++)if(auto s=source(i)){
   if(proc.match(i,false))count++;else missing++;
   int quality=s->hint.pc>=0?s->hint.quality:s->analysis.quality;
   minor+=quality==1;major+=quality==2;
  }
  String message=String(count)+" matched to "+String(forge::names[proc.anchor()%12])+" on MIDI "+String(proc.anchor());
  if(missing)message+="   /   Set source note on "+String(missing)+" uncertain file(s)";
  if(minor&&major)message+="   /   Mixed major and minor chords remain mixed";
  tell(message);
 }
 Field fields[24];
 MidiKeyboardComponent keys;
 std::unique_ptr<FileChooser> chooser;
 Rectangle<int> plot;
 String status;
 Editor(Instrument& p):AudioProcessorEditor(p),proc(p),keys(p.keyboard,MidiKeyboardComponent::horizontalKeyboard){
  setLookAndFeel(&skin);
  auto button=[&](TextButton& b,String t,std::function<void()> fn){b.setButtonText(t);b.onClick=fn;addAndMakeVisible(b);};
  button(editionButton,"Enhanced",[this]{proc.set(base+Enhanced,1-value(base+Enhanced));updateStrips();});
  button(styleMode,"Follow preset",[this]{
   bool follow=value(base+MatchStyle)<.5f;proc.set(base+MatchStyle,float(follow));
   if(follow&&shown>=0){proc.set(base+PlayFeel,float(arrangement[shown].feel));proc.set(base+ChangeTime,handoffFor(shown));}
   updateStrips();
  });
  button(xySources,"Blend sources",[this]{proc.set(4*Count+BlendXY,1-value(4*Count+BlendXY));});
  button(rackPage,"Inserts",[this]{inserts=!inserts;bind();});
  button(capture,"REC LIVE",[this]{
   if(proc.live){bool ok=proc.stopLive();tell(ok?"Saved stereo WAV, MIDI and performance log in Takes":"Recording incomplete. Check folder and disk space.");}
   else{
    auto dir=File::getSpecialLocation(File::userMusicDirectory).getChildFile("Forge Takes");
    tell(proc.startLive(dir)?"Recording starts on the next audio block":"Recording unavailable. Check audio engine and Music folder.");
   }
  });
  button(exportTake,"Takes",[this]{if(proc.lastTake.isDirectory())proc.lastTake.revealToUser();else File::getSpecialLocation(File::userMusicDirectory).getChildFile("Forge Takes").revealToUser();});
  for(int i=0;i<soundCount/10;i++)bank.addItem(String(families[i]),i+1);
  addAndMakeVisible(bank);addAndMakeVisible(patchName);
  bank.onChange=[this]{if(bank.getSelectedId())pick((bank.getSelectedId()-1)*10);};
  patchName.onChange=[this]{if(patchName.getSelectedId())pick(patchName.getSelectedId()-1);};
  button(previousSound,"<",[this]{pick(shown<0?soundCount-1:shown-1);});
  button(nextSound,">",[this]{pick(shown+1);});
  button(savePatch,"Save",[this]{saveDesign();});button(openPatch,"Open",[this]{loadDesign();});
  showIndex(proc.selection.load());
  bandMenu.addItemList({"Gain","Scan rate","Pitch"},1);bandMenu.setSelectedId(1,dontSendNotification);
  bandMenu.onChange=[this]{maskView=bandMenu.getSelectedId()-1;repaint();};addChildComponent(bandMenu);
  button(record,"Trace XY",[this]{drawing=!drawing;gesture.clear();proc.set(4*Count+MotionRun,0);record.setButtonText(drawing?"Draw now":"Trace XY");});
  button(loop,"Loop",[this]{if(value(base+MotionRun)<.5f)wakeXY();proc.set(4*Count+MotionRun,1-value(4*Count+MotionRun));});
  duration.setSliderStyle(Slider::LinearHorizontal);duration.setTextBoxStyle(Slider::TextBoxRight,false,66,22);duration.setTextValueSuffix(" s");
  timeBinding=std::make_unique<State::SliderAttachment>(proc.state,pid(4*Count+MotionTime),duration);addChildComponent(duration);
  duration.textFromValueFunction=[](double seconds){return String(seconds,2)+" s";};duration.updateText();
  button(balanceButton,"Balance",[this]{balance();});
  button(matchAll,"Match all",[this]{align();});
  button(hold,"Hold",[this]{proc.hold=!proc.hold.load();});
  button(autoLoad,"Auto",[this]{proc.set(4*Count+AutoTune,1-value(4*Count+AutoTune));});
  for(int j=0;j<12;j++)key.addItem(String(forge::names[j]),j+1);
  targetAttachment=std::make_unique<State::ComboBoxAttachment>(proc.state,pid(4*Count+TargetKey),key);
  key.onChange=[this]{
   int index=key.getSelectedId()-1;
   if(index<0)return;
   if(index!=int(value(4*Count+TargetKey)))proc.set(4*Count+TargetKey,float(index));
   if(value(4*Count+AutoTune)>.5f)align();
  };
  addAndMakeVisible(key);
  int item=1;for(auto& mode:schema[base+PlayFeel].items)styles.addItem(String(mode),item++);
  addAndMakeVisible(styles);styleLink=std::make_unique<State::ComboBoxAttachment>(proc.state,pid(base+PlayFeel),styles);
  change.setSliderStyle(Slider::LinearHorizontal);change.setTextBoxStyle(Slider::TextBoxRight,false,59,23);
  changeLink=std::make_unique<State::SliderAttachment>(proc.state,pid(base+ChangeTime),change);
  change.textFromValueFunction=[](double sec){return String(sec,3)+" s";};change.updateText();addAndMakeVisible(change);
  auto menu=[&](ComboBox& box,int id,auto& link){
   int i=1;for(auto& t:schema[base+id].items)box.addItem(String(t),i++);
   addAndMakeVisible(box);link=std::make_unique<State::ComboBoxAttachment>(proc.state,pid(base+id),box);
  };
  menu(motionMenu,SeekMotion,motionLink);menu(widthMenu,WidthLaw,widthLink);menu(clickMenu,ClickKeys,clickLink);
  menu(voiceMenu,VoiceModel,voiceLink);
  for(int i=0;i<4;i++){
   menu(laneVoice[i],LocalStart+i*LocalCount,laneAttachment[i]);
   laneVoice[i].setColour(ComboBox::textColourId,accents[i]);
  }
  button(detail,"Shape synth",[this]{
   if(boundModel==1&&!voicing)page=9;
   else voicing=!voicing;
   bind();
  });
  menu(pairMenu,SpectraPair,pairLink);
  menu(tileStyle,TileMode,tileStyleLink);menu(glassStyle,GlassMode,glassStyleLink);
  menu(units,ReturnUnit,unitsLink);
  button(replay,"Replay",[this]{proc.set(base+ReturnFire,1-value(base+ReturnFire));});
  auto horizontal=[&](Slider& slider,int id,Colour col,auto& link,bool percent){
   slider.setName(String(schema[base+id].name));
   slider.setSliderStyle(Slider::LinearHorizontal);
   slider.setTextBoxStyle(Slider::TextBoxRight,false,percent?46:52,23);
   slider.setColour(Slider::trackColourId,col.withAlpha(.8f));
   slider.setColour(Slider::thumbColourId,col);
   slider.setColour(Slider::backgroundColourId,line);
   slider.setColour(Slider::textBoxTextColourId,white);
   slider.setColour(Slider::textBoxBackgroundColourId,ink);
   addAndMakeVisible(slider);
   link=std::make_unique<State::SliderAttachment>(proc.state,pid(base+id),slider);
   if(percent){
    slider.textFromValueFunction=[](double v){return String(roundToInt(100*v))+"%";};
    slider.valueFromTextFunction=[](const String& t){return t.getDoubleValue()*.01;};
   }else{
    slider.textFromValueFunction=[this](double v){
     int unitsIndex=int(value(base+ReturnUnit));
     return String(v*(unitsIndex==2?8:1),3).trimCharactersAtEnd("0").trimCharactersAtEnd(".")+(unitsIndex==1?" b":" s");
    };
    slider.valueFromTextFunction=[this](const String& t){return t.getDoubleValue()/(value(base+ReturnUnit)==2?8.:1.);};
   }
   slider.setDoubleClickReturnValue(true,schema[base+id].value);slider.updateText();
  };
  horizontal(seekFade,SeekFade,accents[0],fadeLink,false);
  seekFade.textFromValueFunction=[](double v){return String(v,v<.1?3:2)+" s";};
  seekFade.valueFromTextFunction=[](const String& t){return t.getDoubleValue();};
  seekFade.updateText();seekFade.setTooltip("Time to crossfade in or out of Seeker on sounding notes.");
  horizontal(scrubTime,ScrubGlide,accents[0],scrubLink,false);
  horizontal(jumpTime,ScrubFade,accents[2],jumpLink,false);
  for(auto* slider:{&scrubTime,&jumpTime}){
   slider->setTextBoxStyle(Slider::TextBoxRight,false,65,23);
   slider->textFromValueFunction=[](double v){
    if(v<=.00001)return String("Direct");
    if(v<1)return String(roundToInt(v*1000))+" ms";
    return String(v,2)+" s";
   };
   slider->valueFromTextFunction=[](const String& text){
    auto t=text.trim();return t.getDoubleValue()*(t.endsWithIgnoreCase("ms")||!t.endsWithIgnoreCase("s")?.001:1.);
   };slider->updateText();
  }
  horizontal(tiles,Mosaic,accents[1],tileLink,true);
  horizontal(glass,Spectra,accents[3],glassLink,true);
  horizontal(waitTime,HomeHold,Colour(0xffff928b),waitLink,false);
  horizontal(travelTime,HomeTravel,accents[1],travelLink,false);
  auto powerButton=[&](TextButton& control,Slider& amount,String title,int id,int bypass){
   button(control,title,[this,id,bypass,title]{
    bool first=value(base+id)<=0;
    bool enable=first||value(base+bypass)>.5f;
    if(first)proc.set(base+id,.75f);
    proc.set(base+bypass,enable?0.f:1.f);
    tell(title+(enable?" on":" bypassed"));updateStrips();
   });
   amount.onDragStart=[this,bypass]{if(value(base+bypass)>.5f)proc.set(base+bypass,0);};
  };
  powerButton(tilePower,tiles,"Mosaic",Mosaic,TileBypass);
  powerButton(glassPower,glass,"Spectra",Spectra,GlassBypass);
  tiles.setTooltip("Blend in overlapping fragments from inside each box. Double-click for off.");
  glass.setTooltip("Turn toward the other sound, or use Prism for an octave above. Double-click for off.");
  pairMenu.setTooltip("Auto follows the next enabled lane. Choose a fixed partner or Classic for memory alone.");
  waitTime.setTooltip("Time spent at START before moving. Type a value or drag.");
  travelTime.setTooltip("Time from START to TARGET. Independent of grain glide and lane glide.");
  replay.setTooltip("Repeat the journey on held notes or preview it once. Press Stop to end a preview.");
  button(homeSwitch,"Return",[this]{proc.set(base+HomeOn,1-value(base+HomeOn));updateStrips();repaint();});
  button(seekEdit,"Settings",[this]{page=8;bind();});
  button(finder,"Seeker",[this]{
   bool enable=value(base+Finder)<.5f;
   proc.set(base+Finder,enable?1:0);
   if(enable){
    if(!source(std::clamp(int(value(base+FindY)*3+.5f),0,3)))
     for(int i=0;i<4;i++)if(source(i)){proc.set(base+FindY,i/3.f);break;}
    tell("Left-click to play. Hold right to explore, then release to return.");
   }else{finishMove();status.clear();}
   updateStrips();repaint();
  });
  button(colourPad,"Tone XY",[this]{
   if(value(base+ColourXY)>.5f){proc.set(base+ColourXY,0);proc.set(base+Morph,0);}
   else{toneSetup();proc.set(base+Morph,1);}
  });
  for(int i=0;i<4;i++){
   auto& r=rows[i];int b=i*Count;
   button(r.pin,"Pin",[this,i]{choose(i);pinLane(i);});
   button(r.file,"Load",[this,i]{browseSource(i);});
   button(r.leave,"x",[this,i]{proc.install(i,{},{});proc.set(i*Count+Solo,0);proc.set(i*Count+Original,0);choose(i);});
   button(r.muteButton,"M",[this,b]{proc.set(b+Enable,1-value(b+Enable));});
   button(r.solo,"S",[this,b]{proc.set(b+Solo,1-value(b+Solo));if(value(b+Solo))proc.set(b+Enable,1);});
   button(r.match,"Match",[this,i]{if(!proc.match(i,false))tell("Choose the original note for this recording first");else tell("Matched source "+String(i+1)+" to "+String(forge::names[proc.anchor()%12]));});
   r.note.addItem("?",1);for(int j=0;j<12;j++)r.note.addItem(String(forge::names[j]),j+2);
   r.note.setSelectedId(int(value(b+Original))+1,dontSendNotification);
   r.note.onChange=[this,i,b]{
    int choice=rows[i].note.getSelectedId()-1;proc.set(b+Original,float(choice));proc.set(b+SourceError,0);
    if(choice>0&&source(i))proc.match(i,false);
   };addAndMakeVisible(r.note);
   int n=0;
   auto slider=[&](Slider& control,int param,bool signedValue){
    addAndMakeVisible(control);control.setSliderStyle(Slider::LinearHorizontal);
    control.setTextBoxStyle(Slider::TextBoxRight,false,46,21);
    control.setColour(Slider::trackColourId,accents[i].withAlpha(.7f));
    control.setColour(Slider::thumbColourId,accents[i]);
    control.setColour(Slider::backgroundColourId,line);
    r.sliders[n++]=std::make_unique<State::SliderAttachment>(proc.state,pid(b+param),control);
    control.textFromValueFunction=[signedValue](double v){
     if(signedValue)return String(v>=.5?"+":"")+String(int(std::round(v)));
     return String(int(std::round(100*v)))+"%";
    };
    control.valueFromTextFunction=[signedValue](const String& text){return text.getDoubleValue()*(signedValue?1.:.01);};
    control.setDoubleClickReturnValue(true,signedValue?0:schema[b+param].value);control.updateText();
   };
   slider(r.tune,Tune,true);slider(r.fine,Fine,true);slider(r.hybrid,Hybrid,false);slider(r.level,Level,false);
   button(store[i],"Save "+String(i+1),[this,i]{toneSetup();for(int j=0;j<8;j++)proc.set(4*Count+Scenes+i*8+j,value(4*Count+Knobs+j));tell("Stored macros in corner "+String(i+1));});
  }
  String names[]={"PAD","GRAINS","MOTION","SPECTRUM","MODULATE","PROCESS","PERFORM","PLAY","SEEKER","VOICES"};
  for(int i=0;i<10;i++)button(tabs[i],names[i],[this,i]{page=i;status.clear();bind();});
  button(reset,"Reset row",[this]{int base=slot*Count+(page==3?Mask+16*maskView:Curve);for(int i=0;i<(page==3?16:32);i++)proc.set(base+i,schema[base+i].value);});
  for(auto& f:fields)addAndMakeVisible(f);
  for(int i=0;i<8;i++)fields[i].dial.onDragStart=[this]{
   if(page==6&&value(base+ColourXY)>.5f)proc.set(base+Morph,0);
  };
  fields[10].dial.onDragStart=[this]{if(page==6)toneSetup();};
  for(int i=8;i<=9;i++)fields[i].dial.onDragStart=[this]{
   if(page==6){proc.set(base+MotionRun,0);wakeXY();}
  };
  keys.setAvailableRange(24,108);keys.setLowestVisibleKey(36);keys.setKeyWidth(19);
  addChildComponent(voicesPanel);addChildComponent(shelf);
  shelf.dismiss=[this]{browseSounds(false);};
  shelf.choose=[this](int n){pick(n);};
  button(browse,"Browse 200",[this]{browseSounds(!shelf.isVisible());});
  browseSounds(false);
  addAndMakeVisible(keys);bind();setResizable(true,true);setResizeLimits(1100,814,1920,1294);setSize(1240,942);startTimerHz(25);
 }
 ~Editor()override{finishMove();endTouch();if(!proc.live)proc.hold=false;setLookAndFeel(nullptr);}
 void timerCallback()override{
  if((probing||editingHome||boxDrag)&&value(base+Finder)<.5f)finishMove();
  if(hoverGrip&&value(base+Finder)<.5f)gripCursor(0);
  if(probing&&!ModifierKeys::getCurrentModifiersRealtime().isRightButtonDown())finishMove();
  if((boxDrag||editingHome)&&!ModifierKeys::getCurrentModifiersRealtime().isLeftButtonDown())finishMove();
  if(page==6){
   bool tone=value(base+ColourXY)>.5f;
   const char* labels[]={"Synth","Sample","Table","Light","Shade","Scatter","Scan","Width"};
   for(int i=0;i<8;i++)fields[i].name=tone?String(labels[i]):String("Macro ")+String(i+1);
  }
  int mode=int(value(slot*Count+Engine));
  if(page==0&&boundModel!=padModel())bind();
  if(lastMode!=mode){lastMode=mode;updateFields();}
  bool blend=value(4*Count+BlendXY)>.5f;
  xySources.setButtonText(blend?"Blend on":"Blend sources");
  if(statusUntil>0&&Time::getMillisecondCounterHiRes()>statusUntil){status.clear();statusUntil=0;}
  updateStrips();
  xySources.setColour(TextButton::textColourOffId,blend?accents[slot]:white);
  if(shown!=proc.selection.load())showIndex(proc.selection.load());
  if(proc.live){
   int sec=int(proc.live->aw.load()/proc.live->rate);
   capture.setButtonText(proc.live->fault||proc.live->overflow?"ERROR Stop":"Stop "+String(sec/60)+":"+String(sec%60).paddedLeft('0',2));
  }else capture.setButtonText("REC LIVE");
  capture.setColour(TextButton::buttonColourId,proc.live?Colour(0xff9e3633):Colour(0xff262d31));
  loop.setButtonText(value(4*Count+MotionRun)?"Stop loop":"Loop");repaint();
 }
 float value(int i)const{return proc.raw[i]->load();}
 void balance(){
  int loaded=0;
  for(int i=0;i<4;i++)if(auto s=source(i)){
   // Guard against bringing silence or low-level noise up to full scale.
   float gain=clamp(.102f/std::max(.018f,s->oscillatorLevel),.12f,1.18f);
   proc.set(i*Count+Level,gain);loaded++;
  }
  tell(loaded?"Matched typical levels. Use the Level sliders to finish the blend.":"Load at least one recording first.");
 }
 void updateStrips(){
  auto light=[](TextButton& b,bool lit,Colour c){
   b.setColour(TextButton::buttonColourId,lit?c:Colour(0xff262d31));
   b.setColour(TextButton::textColourOffId,lit?ink:white);
  };
  for(auto& row:rows)row.pin.setEnabled(value(base+Finder)<.5f);
  bool enabledSeek=value(base+Finder)>.5f;
  light(finder,enabledSeek,accents[1]);finder.setButtonText(enabledSeek?"Seeker ON":"Seeker OFF");
  light(tilePower,value(base+Mosaic)>0&&!value(base+TileBypass),accents[1]);
  light(glassPower,value(base+Spectra)>0&&!value(base+GlassBypass),accents[3]);
  tiles.setAlpha(value(base+TileBypass)?.5f:1.f);glass.setAlpha(value(base+GlassBypass)?.5f:1.f);
  light(homeSwitch,value(base+HomeOn)>.5f,Colour(0xffff928b));
  for(auto* b:{&motionMenu,&widthMenu,&clickMenu})b->setVisible(enabledSeek);
  scrubTime.setVisible(!enabledSeek);jumpTime.setVisible(!enabledSeek);
  bool follow=value(base+MatchStyle)>.5f,enhanced=value(base+Enhanced)>.5f;
  light(styleMode,follow,accents[2]);styleMode.setButtonText(follow?"Follow preset":"Style locked");
  light(editionButton,enhanced,accents[1]);editionButton.setButtonText(enhanced?"Enhanced":"Original");
  if(lastEdition!=int(enhanced)){lastEdition=int(enhanced);shelf.refresh(false);shelf.reveal(shown);}
  if(page==9)voicesPanel.sync();
  bool timed=enabledSeek&&value(base+HomeOn)>.5f;
  homeSwitch.setVisible(enabledSeek);seekEdit.setVisible(enabledSeek&&!timed);
  waitTime.setVisible(timed);travelTime.setVisible(timed);units.setVisible(timed);replay.setVisible(timed);
  if(lastUnit!=int(value(base+ReturnUnit))){
   lastUnit=int(value(base+ReturnUnit));waitTime.updateText();travelTime.updateText();
   if(page==8){fields[12].dial.updateText();fields[13].dial.updateText();}
  }
  replay.setButtonText(proc.previewing.load()?"Stop":"Replay");
  light(replay,proc.previewing.load(),Colour(0xffff928b));
  light(colourPad,value(base+ColourXY)>.5f,accents[2]);
  bool adaptive=value(base+PlayFeel)==1||value(base+PlayFeel)==2;
  change.setVisible(adaptive);
  light(hold,proc.hold.load(),accents[0]);
  bool matchNew=value(4*Count+AutoTune)>.5f;
  autoLoad.setButtonText(matchNew?"Auto on":"Auto off");light(autoLoad,matchNew,accents[0]);
  for(int i=0;i<4;i++){
   auto& r=rows[i];int b=i*Count;
   light(r.pin,value(base+Pin+i)>.5f,accents[i]);
   light(r.muteButton,!value(b+Enable),Colour(0xffee917a));
   light(r.solo,value(b+Solo)>.5f,accents[i]);
   r.note.setSelectedId(1+int(value(b+Original)),dontSendNotification);
   r.file.setButtonText(source(i)?"Replace":"Load");
  }
 }
 void updateFields(){
  int mode=int(value(slot*Count+Engine));
  bool grains=mode==0||mode>=5,partials=mode==1||mode==3||mode==4||mode==5;
  for(int i=0;i<24;i++){
   bool relevant=true;
   if(page==0&&!voicing&&(i==19||i==20))relevant=grains;
   if(page==1&&i>0&&i<8)relevant=grains&&!(mode==7&&i==7);
   if((page==1||page==3)&&i>=8&&i<=15){
    if(i==12||i==13)relevant=partials;
    if(i==14)relevant=mode==5;
   }
   fields[i].setAlpha(relevant?1.f:.36f);
  }
 }
 bool graph()const{return page==2||page==3||page==6;}
 void bind(){
  Colour c=accents[slot];
  for(auto& s:store)s.setVisible(page==6);
  voicesPanel.setVisible(page==9);
  for(int i=0;i<10;i++){
   tabs[i].setColour(TextButton::textColourOffId,i==page?ink:mute);
   tabs[i].setColour(TextButton::buttonColourId,i==page?c:panel);
  }
  boundModel=padModel();
  detail.setVisible(page==0);voiceMenu.setVisible(page==0&&boundModel==0);
  for(int i=0;i<4;i++)laneVoice[i].setVisible(page==0&&i==slot&&boundModel>0);
  detail.setButtonText(voicing?"Layer controls":boundModel==1?"Voice rack":"Shape synth");
  colourPad.setVisible(page==6);xySources.setVisible(page==6);rackPage.setVisible(page==5);rackPage.setButtonText(inserts?"Master":"Inserts");
  bandMenu.setVisible(page==3);record.setVisible(page==6);loop.setVisible(page==6);duration.setVisible(page==6);
  reset.setVisible(page==2||page==3);reset.setButtonText(page==2?"Reset path":"Reset mask");
  int g=4*Count,b=slot*Count;
  int groups[][3]={{b+Hybrid,b+Atk,b},{b+Pos,b+Link,b+Travel},{b+Travel,b+Lfo,-1},{b,b+Link,-1},{b+Routes,b+Routes+8,b+Routes+16},{g+Filter,g+Chorus,g},{g+Knobs,g+X,-1},{b,b+Atk,g},{g+FindX,g+HomeOn,g+WidthLaw}};
  int padEnd[]={Engine,Depth,Speed,Size,Rate,Spread,0,0};
  int amp[]={Atk,Dec,Sus,Rel,Velocity,Pan,Travel,Spray};
  int sourceRow[]={Engine,Root,Tune,Fine,Lo,Hi,KeyTrack,ReleaseOnly};
  for(int i=0;i<24;i++){
   if(page==9){fields[i].bind(proc,-1,c);continue;}
   int j=groups[page][i/8]+i%8;
   if(page==8){
    constexpr int seekControls[]={FindX,FindY,FindWidth,FindHeight,SeekMotion,SeekSeconds,SeekRange,SeekGlide,
     HomeOn,HomeX,HomeY,HomeWidth,HomeHold,HomeTravel,HomeEdge,SeekMix,
     WidthLaw,WidthAmount,WidthSpeed,SeekSync,ProbeWidth,ProbeEnter,ProbeExit,SeekBright};
    j=g+seekControls[i];
   }
   if(page==0&&i>=8)j=b+(i<16?amp[i-8]:padEnd[i-16]);
   if(page==0&&i>=22)j=g+(i==22?Bloom:BloomTime);
   if(page==0&&voicing&&i>=16){
    j=i==23?g+Bloom:g+VoiceDepth+i-16;
    if(boundModel>1){
     int start=g+LocalStart+slot*LocalCount;
     int map[]={start+LocalBlend,start+LocalTone,start+LocalShape,start+LocalMotion,g+VoiceRate,start+LocalWidth,g+VoiceBody,g+Bloom};
     j=map[i-16];
    }else if(boundModel==1){
     int map[]={b+Engine,b+Depth,b+Speed,b+Size,b+Rate,b+Spread,g+Bloom,g+BloomTime};
     j=map[i-16];
    }
   }
   if((page==7||page==3)&&i<8)j=b+sourceRow[i];
   if(page==4)j=b+Routes+3*(i%8)+i/8;
   if(page==5&&inserts)j=g+Insert+i;
   if(page==7&&i>=13)if(i<=15)j=i==13?b+Pan:i==14?g+RecipeGain:b+Spread;
   fields[i].bind(proc,graph()&&i>=16?-1:j,c);
   if(j==b+Travel&&!graph())fields[i].name="Lane motion";
   if(page==0&&voicing&&boundModel>1&&i>=16){
    const char* shapes[]={"","","Pulse","Formant","Ratios","Detune","Stretch","Free pitch","Bend","Vowel","Balance"};
    const char* names[]={"Lane blend","Tone",shapes[boundModel],"Motion","Motion Hz","Width","Foundation","Bloom"};
    fields[i].name=String(names[i-16]);
   }
   if(page==8&&(i==12||i==13)){
    auto& dial=fields[i].dial;
    dial.textFromValueFunction=waitTime.textFromValueFunction;
    dial.valueFromTextFunction=waitTime.valueFromTextFunction;dial.updateText();
   }
   if(page==6&&i<8&&value(base+ColourXY)>.5f){
    const char* labels[]={"Synth","Sample","Table","Light","Shade","Scatter","Scan","Width"};
    fields[i].name=String(labels[i]);
   }
  }
  updateFields();updateStrips();resized();repaint();
 }
 void resized()override{
  int w=getWidth(),h=getHeight();if(!w||!h)return;
  bank.setBounds(17,53,175,28);previousSound.setBounds(201,53,30,28);patchName.setBounds(235,53,221,28);nextSound.setBounds(460,53,30,28);
  change.setBounds(w-323,53,155,28);
  seekFade.setBounds(582,53,std::clamp(w-979,120,196),28);
  finder.setBounds(23,93,104,26);homeSwitch.setBounds(134,93,70,26);
  motionMenu.setBounds(211,93,138,26);widthMenu.setBounds(356,93,111,26);
  clickMenu.setBounds(474,93,108,26);seekEdit.setBounds(w-113,93,90,26);
  const int span=(w-877)/2;
  waitTime.setBounds(627,93,span,26);travelTime.setBounds(687+span,93,span,26);
  units.setBounds(w-181,93,87,26);replay.setBounds(w-87,93,64,26);
  savePatch.setBounds(w-155,53,65,28);openPatch.setBounds(w-86,53,69,28);
  laneHeight=std::clamp((h-468)/5,65,110);
  int info=std::clamp(w/6,187,238),right=std::clamp(w*38/100,411,590);
  int afterWave=w-18-right;
  for(int i=0;i<4;i++){
   auto& r=rows[i];int y=128+i*laneHeight;
   r.rect={16,y,w-32,laneHeight-4};
   r.wave={info+20,y+7,afterWave-info-34,laneHeight-18};
   int cy=y+laneHeight-33;
   r.file.setBounds(26,cy,56,23);r.muteButton.setBounds(85,cy,22,23);
   r.solo.setBounds(110,cy,22,23);r.pin.setBounds(135,cy,34,23);r.leave.setBounds(172,cy,21,23);
   int x=afterWave,pair=(right-88)/2,high=y+(laneHeight-4)/2;
   r.note.setBounds(x,high-25,67,24);r.match.setBounds(x,high+3,67,23);
   r.tune.setBounds(x+108,high-26,pair-34,24);r.fine.setBounds(x+108,high+2,pair-34,24);
   r.hybrid.setBounds(x+pair+118,high-26,pair-43,24);r.level.setBounds(x+pair+118,high+2,pair-43,24);
  }
  top=171+4*laneHeight;
  int deck=top-34,centre=w/2-36;
  tilePower.setBounds(23,deck,71,26);glassPower.setBounds(centre+3,deck,71,26);
  tiles.setBounds(99,deck,centre-244,26);
  tileStyle.setBounds(centre-135,deck,115,26);
  glass.setBounds(centre+77,deck,w-centre-378,26);
  glassStyle.setBounds(w-291,deck,116,26);pairMenu.setBounds(w-168,deck,100,26);
  int extra=std::min((w-1100)/8,21),hx=w-695-6*extra;
  browse.setBounds(169,13,92+extra,29);editionButton.setBounds(266+extra,13,91+extra,29);
  key.setBounds(hx,13,58+extra,29);matchAll.setBounds(hx+63+extra,13,68+extra,29);
  autoLoad.setBounds(hx+136+2*extra,13,61+extra,29);hold.setBounds(hx+203+3*extra,13,52+extra,29);
  styles.setBounds(hx+260+4*extra,13,111+extra,29);
  styleMode.setBounds(hx+376+5*extra,13,98+extra,29);
  capture.setBounds(w-216,13,78,29);exportTake.setBounds(w-133,13,55,29);
  scrubTime.setBounds(246,93,std::clamp(w/5,180,302),26);
  jumpTime.setBounds(scrubTime.getRight()+99,93,std::clamp(w/6,167,269),26);
  for(int i=0;i<10;i++)tabs[i].setBounds(16+(w-32)*i/10,top,(w-32)/10-3,29);
  voicesPanel.setBounds(16,top+32,w-32,h-91-top);
  int y=top+35;
  balanceButton.setVisible(page==0);balanceButton.setBounds(w-107,y,85,25);
  for(auto& box:laneVoice)box.setBounds(w-365,y,126,25);
  voiceMenu.setBounds(w-365,y,126,25);detail.setBounds(w-231,y,116,25);
  for(int i=0;i<4;i++)store[i].setBounds(w-322+76*i,y,72,24);
  xySources.setBounds(416,y,110,24);colourPad.setBounds(532,y,87,24);
  rackPage.setBounds(w-122,y,104,24);
  bandMenu.setBounds(w-414,y,120,24);record.setBounds(18,y,94,24);loop.setBounds(116,y,82,24);
  duration.setBounds(205,y,198,24);reset.setBounds(w-287,y,115,24);
  int start=top+67;rh=(h-58-start)/3;
  plot={18,start,w-36,rh-6};
  for(int i=0;i<24;i++)fields[i].setBounds(18+(w-36)*(i%8)/8,start+rh*(i/8+int(graph()))+2,(w-36)/8-2,rh-7);
  shelf.setBounds(14,top,w-28,h-59-top);

  keys.setBounds(17,h-55,w-34,46);
 }
 bool isInterestedInFileDrag(const StringArray& files)override{return !files.isEmpty();}
 void openFile(File f,int i){
  if(!proc.load(i,f)){tell("Could not read "+f.getFileName()+". Use an audio file under ten minutes.");return;}
  auto s=source(i);
  if(s&&s->suggested()<0)tell("Uncertain pitch. Select the source note to tune recording "+String(i+1)+".");
  else tell("Loaded "+f.getFileName());
  updateStrips();repaint();
 }
 int lane(Point<int> point)const{for(int i=0;i<4;i++)if(rows[i].rect.contains(point))return i;return -1;}
 void filesDropped(const StringArray& files,int x,int y)override{
  int first=lane({x,y});if(first<0||files.size()>=4)first=0;
  choose(first);
  for(int i=0;i<files.size()&&first+i<4;i++)openFile(File(files[i]),first+i);
 }
 float startOf(int i)const{return value(i*Count+Start);}
 float spanOf(int i)const{return std::max(.0001f,value(i*Count+End)-startOf(i));}
 float localX(int i,int x)const{
  auto w=rows[i].wave;return clamp((float(x-w.getX())/w.getWidth()-startOf(i))/spanOf(i));
 }
 void mouseDoubleClick(const MouseEvent& e)override{
  int i=lane(e.getPosition());
  if(i>=0&&value(base+Finder)>.5f&&rows[i].wave.contains(e.getPosition()))return;
  if(i>=0&&!e.mods.isRightButtonDown())browseSource(i);
 }
 void mouseDown(const MouseEvent& e)override{
  if(inWaves(e.position)){
   if(e.mods.isRightButtonDown()){startProbe(e);return;}
   if(!e.mods.isLeftButtonDown())return;
   int row=std::clamp((e.y-rows[0].rect.getY())/laneHeight,0,3);
   if(value(base+HomeOn)>.5f&&e.y<rows[row].wave.getCentreY()&&!e.mods.isShiftDown()&&!hitTarget(e.position)){
    beginHome(e,sourceAt(e.position.y));return;
   }
   beginBox(e);return;
  }
  if(page==6&&plot.contains(e.getPosition())){
   if(value(base+MotionRun)>.5f)proc.set(base+MotionRun,0);
   wakeXY();xyDrag=true;gestureFor(X,Y,true);
  }
  int i=lane(e.getPosition());
  if(i>=0){
   choose(i);
   if(!rows[i].wave.contains(e.getPosition()))return;
   if(!source(i)){browseSource(i);return;}
   moving=i;audition=e.mods.isRightButtonDown();
   int b=i*Count;
   float here=localX(i,e.x),dest=clamp(value(b+Pos)+value(b+Depth));
   handle=e.mods.isShiftDown()||std::abs(here-dest)<.025f?1:0;
   mouseDrag(e);return;
  }
  if(graph()&&plot.contains(e.getPosition())){drag=slot;mouseDrag(e);}
 }
 void mouseDrag(const MouseEvent& e)override{
  if(probing){if(e.mods.isRightButtonDown())moveProbe(e);else finishMove();return;}
  if((boxDrag||editingHome)&&e.mods.isRightButtonDown()){startProbe(e);return;}
  if(editingHome){moveHome(e);return;}
  if(boxDrag){moveBox(e);return;}
  if(moving>=0){
   int i=moving;
   if(audition){
    int j=lane(e.getPosition());
    if(j>=0&&j!=moving&&source(j)){endTouch();moving=j;i=j;}
    touch(i,localX(i,e.x));return;
   }
   float x=localX(i,e.x);int b=i*Count;
   if(value(base+Pin+i)>.5f){proc.set(base+PinPosition+i,x);return;}
   if(handle==1){proc.set(b+Depth,x-value(b+Pos));if(value(b+Travel)==0)proc.set(b+Travel,3);}
   else{float end=clamp(value(b+Pos)+value(b+Depth));proc.set(b+Pos,x);proc.set(b+Depth,end-x);}
   return;
  }
  if(drag<0)return;
  float x=clamp(float(e.x-plot.getX())/plot.getWidth()),y=1-clamp(float(e.y-plot.getY())/plot.getHeight());
  if(page!=6&&e.mods.isRightButtonDown())touch(drag,x);
  else if(page==6){if(drawing)gesture.emplace_back(x,1-y);motionParam(X,x);motionParam(Y,1-y);}
  else if(page==2||page==3){int n=page==2?32:16,index=std::min(n-1,int(n*x)),base=drag*Count+(page==2?Curve:Mask+16*maskView);
   if(previous<0)previous=index;
   float from=value(base+previous),to=page==2?y:maskView==0?2*y:maskView==1?std::round((4*y-2)*20)/20:std::round(48*y-24);
   for(int j=std::min(previous,index);j<=std::max(previous,index);j++)proc.set(base+j,previous==index?to:mix(from,to,float(j-previous)/(index-previous)));
   previous=index;}
  else proc.set(drag*Count+Pos,x);
 }
 void mouseUp(const MouseEvent&)override{finishMove();endTouch();moving=-1;drag=-1;previous=-1;
  if(drawing&&page==6&&!gesture.empty()){
   for(int i=0;i<64;i++){
    auto v=gesture[(gesture.size()-1)*i/63];
    proc.set(4*Count+PathX+i,v.x);proc.set(4*Count+PathY+i,v.y);
   }
   proc.set(4*Count+MotionRun,1);drawing=false;record.setButtonText("Trace XY");
  }
 }
 void paint(Graphics& g)override{
  int w=getWidth();Colour c=accents[slot];g.fillAll(ink);
  auto label=[&](String t,int x,int y,int width,float size,Colour color){
   g.setColour(color);g.setFont(size);g.drawText(t,x,y,width,23,Justification::centredLeft,true);
  };
  // The soft aperture is clipped to the waveform and sits below all grips.
  auto playhead=[&](Rectangle<float> box,Rectangle<float> clip,Colour hue,float strength){
   if(strength<.004f||box.isEmpty())return;
   Graphics::ScopedSaveState save(g);g.reduceClipRegion(clip.toNearestInt());
   float x=box.getCentreX(),y=box.getY(),height=box.getHeight();
   float radius=std::clamp(.4f*box.getWidth(),9.f,33.f);
   Colour bright=hue.interpolatedWith(white,.55f);
   ColourGradient light(hue.withAlpha(0.f),x-radius,y,hue.withAlpha(0.f),x+radius,y,false);
   light.addColour(.37,hue.withAlpha(.16f*strength));
   light.addColour(.5,bright.withAlpha(.49f*strength));
   light.addColour(.63,hue.withAlpha(.16f*strength));
   g.setGradientFill(light);g.fillRect(x-radius,y,radius*2,height);
   for(int side:{-1,1}){
    float edge=side<0?y:y+height;
    Path cap;cap.startNewSubPath(x-7,edge);cap.lineTo(x+7,edge);
    cap.lineTo(x+2,edge-side*6);cap.lineTo(x-2,edge-side*6);cap.closeSubPath();
    g.setColour(ink.withAlpha(.9f*strength));g.strokePath(cap,PathStrokeType(2.f));
    g.setColour(bright.withAlpha(strength));g.fillPath(cap);
   }
   g.setColour(ink.withAlpha(.55f*strength));g.fillRoundedRectangle(x-2,y+5,4,height-10,2);
   g.setColour(bright.withAlpha(strength));g.fillRoundedRectangle(x-.8f,y+4,1.6f,height-8,.8f);
   float cy=box.getCentreY();
   g.setColour(ink.withAlpha(strength));g.fillEllipse(x-4.5f,cy-4.5f,9,9);
   g.setColour(hue.withAlpha(strength));g.drawEllipse(x-4,cy-4,8,8,1.6f);
   g.setColour(white.withAlpha(strength));g.fillEllipse(x-1.65f,cy-1.65f,3.3f,3.3f);
  };
  bool seekOn=value(base+Finder)>.5f;
  const float activeMix=proc.active.load()?clamp(proc.seekBlend.load()):(seekOn?1.f:0.f);

  String hint=shown>=0?String(factory[shown].character):String("200 sounds   /   Browse");
  g.setColour(Colour(0xff202729));g.fillRoundedRectangle(16.f,88.f,float(w-32),36.f,5.f);
  if(seekOn){
   bool home=value(base+HomeOn)>.5f;
   if(home){
    label("Wait",592,94,34,13,Colour(0xffff928b));
    label("Travel",waitTime.getRight()+9,94,49,13,accents[1]);
    float f=proc.trip.load();
    if(f>=0||f==-2){
     int len=w-612;
     g.setColour(line);g.fillRect(593,120,len,3);
     g.setColour(f==-2?Colour(0xffff928b):accents[1]);g.fillRect(593,120,std::max(3,int(len*clamp(f))),3);
    }
   }else label(value(base+ProbeOn)>.5f?"EXPLORE    /    Release to return":"Drag target to move     Right-drag to explore",599,94,w-722,13,white);
  }else{
   label("Scrub glide",150,94,89,13,accents[0]);
   label("Jump fade",scrubTime.getRight()+18,94,78,13,accents[2]);
   int hintX=jumpTime.getRight()+18;
   label("Right-drag to surf    /    Release to return",hintX,94,w-hintX-22,13,mute);
  }
  {
   int y=top-34,m=w/2-36;
   g.setColour(Colour(0xff202729));g.fillRoundedRectangle(16.f,float(y-5),float(w-32),36.f,5);
   g.setColour(line);g.fillRect(m-6,y+2,1,22);

   int donor=proc.partner.load();
   label(value(base+Spectra)<=0||value(base+GlassBypass)?"Off":donor<0?"Self":"L"+String(donor+1),w-59,y+1,40,12,accents[3]);
   auto meter=[&](Slider& slider,float power,Colour tint){
    int x=slider.getX()+8,width=slider.getWidth()-62;
    g.setColour(line);g.fillRect(x,y+26,width,2);
    g.setColour(tint);g.fillRect(x,y+26,int(clamp(std::sqrt(power*3))*width),2);
   };
   meter(tiles,proc.tileEnergy.load(),accents[1]);meter(glass,proc.glassEnergy.load(),accents[3]);
  }
  label("Seeker fade",501,55,80,13,accents[0]);
  int hintStart=seekFade.getRight()+12,hintWidth=w-hintStart-(change.isVisible()?397:169);
  if(hintWidth>142)label(hint,hintStart,55,hintWidth,13,mute);
  if(change.isVisible())label("Handoff",w-388,55,64,13,white);
  for(int j=0;j<4;j++){
   int h=std::array<int,4>{10,23,17,8}[j];
   g.setColour(accents[j]);g.fillRoundedRectangle(float(18+5*j),27.f-h*.5f,3.f,float(h),1.5f);
  }
  label("DRIFT GRANULIST",47,9,145,11,mute);
  g.setFont(Font(FontOptions(18.f,Font::bold)));g.setColour(white);
  g.drawText("FORGE",46,23,82,20,Justification::centredLeft);
  g.setColour(accents[1].withAlpha(.14f));g.fillRoundedRectangle(120.f,24.f,39.f,18.f,4.f);
  label("3.1",130,21,28,13,accents[1]);
  label("ROOT",key.getX()-41,16,40,12,mute);
  g.setColour(line);g.fillRect(w-70,25,53,5);g.setColour(c);g.fillRect(w-70,25,int(53*clamp(proc.peak.load())),5);
  for(int i=0;i<4;i++){
   auto& r=rows[i];int b=i*Count;auto col=accents[i];
   bool enabled=value(b+Enable)>.5f;
   auto box=r.rect,wave=r.wave;
   int y=box.getY(),x=wave.getX(),pw=wave.getWidth(),mid=wave.getCentreY(),half=wave.getHeight()/2;
   g.setColour(i==slot?panel.interpolatedWith(col,.062f):panel);g.fillRoundedRectangle(box.toFloat(),6);
   g.setColour(col.withAlpha(i==slot?1.f:.32f));g.fillRoundedRectangle(16.f,float(y+5),3.f,float(box.getHeight()-10),1.5f);
   g.setColour(ink);g.fillRoundedRectangle(wave.toFloat(),4);
   int right=r.note.getX(),pair=(w-18-right-88)/2;
   label("st",right+81,mid-25,25,13,mute);label("ct",right+81,mid+3,25,13,mute);
   label("Synth",right+pair+77,mid-25,45,12,mute);label("Level",right+pair+77,mid+3,45,12,mute);
   String path;std::shared_ptr<Sound> sample;
   {const ScopedLock guard(proc.getCallbackLock());sample=proc.samples[i];path=proc.paths[i];}
   String title=path.isEmpty()?String("Empty source"):File(path).getFileNameWithoutExtension();
   label(title,29,y+1,x-36,14,i==slot?col:white);
   if(!sample){
    label(path.isEmpty()?"Drop WAV or MP3":"File missing   /   Replace to relink",x+13,mid-12,pw-26,14,mute);
    if(laneHeight>=76)label("LOAD AUDIO",29,y+21,x-40,11,mute);
    continue;
   }
   auto est=sample->analysis;
   auto noteName=[](forge::Estimate e){
    if(e.pc<0)return String("Unknown");
    return String(forge::names[e.pc])+(e.quality==1?" min":e.quality==2?" maj":"");
   };
   String detect="Audio "+noteName(est)+(est.pc>=0&&!est.usable()?"?":"");
   if(sample->hint.pc>=0)detect+="   /   Tag "+noteName(sample->hint);
   else if(est.pc>=0)detect+="   /   "+String(int(std::round(est.cents)))+" ct";
   if(laneHeight>=76)label(detect,29,y+21,x-38,11,mute);
   float begin=startOf(i),span=spanOf(i);
   float peak=*std::max_element(sample->displayPeaks.begin(),sample->displayPeaks.end());
   float scale=(half-2)/std::max(.00001f,peak);
   for(int j=0;j<pw;j++){
    float high=std::min(float(half-1),scale*sample->displayPeak(j,pw));
    g.setColour(col.withAlpha(enabled&&j>=pw*begin&&j<=pw*(begin+span)?.70f:.14f));
    g.drawVerticalLine(x+j,mid-high,mid+1+high);
   }
   if(proc.active.load()&&enabled&&activeMix<1){
    float at=x+proc.cursor[i].load()*(pw-1);
    playhead({at-29,float(wave.getY()),58.f,float(wave.getHeight())},wave.toFloat(),col,1-activeMix);
   }
   if(seekOn)continue;
   auto coord=[&](float v){return x+int((pw-1)*(begin+span*clamp(v)));};
   int start=coord(value(b+Pos)),dest=coord(value(b+Pos)+value(b+Depth));
   int a=std::min(start,dest),z=std::max(start,dest);
   g.setColour(col.withAlpha(.105f));g.fillRect(a,wave.getY(),z-a,wave.getHeight());
   auto marker=[&](int at,Colour tip,bool upper){
    g.setColour(tip);g.fillRect(at-1,wave.getY(),2,wave.getHeight());
    g.fillRoundedRectangle(float(at-4),float(upper?wave.getY():wave.getBottom()-6),9.f,6.f,1.f);
   };
   marker(start,Colour(0xff70f7b5),true);marker(dest,Colour(0xffff847e),false);
   if(value(base+Pin+i)>.5f){
    int px=coord(value(base+PinPosition+i));
    g.setColour(col);g.fillRect(px-2,wave.getY(),4,wave.getHeight());g.fillEllipse(float(px-6),float(mid-6),12.f,12.f);
   }
   if(laneHeight<76){g.setColour(ink.withAlpha(.85f));g.fillRect(x+2,wave.getY(),153,18);label(detect,x+6,wave.getY()-2,148,11,white);}
  }
  if(seekOn||activeMix>.001f){
   auto r=rows[0].wave;
   auto regionBox=[&](float x,float y,float width,float height){
    auto bounds=drift::liveRegion(x,width);
    return Rectangle<float>(r.getX()+r.getWidth()*bounds.lo,r.getCentreY()+(3*y-.5f*height)*laneHeight+4,
                            std::max(2.f,width*r.getWidth()),height*laneHeight-8);
   };
   auto show=[&](Rectangle<float> box,Colour tint,String name,float opacity){
    g.setColour(tint.withAlpha(.14f*opacity));g.fillRoundedRectangle(box,4);
    g.setColour(tint.withAlpha(opacity));g.drawRoundedRectangle(box,4,2);
    for(float edge:{box.getX(),box.getRight()})g.fillRoundedRectangle(edge-2,box.getCentreY()-8,4,16,2);
    if(box.getWidth()>56){
     g.setColour(ink.withAlpha(.83f));g.fillRoundedRectangle(box.getX()+3,box.getY()+2,box.getWidth()-6,17,3);
     label(name,int(box.getX())+7,int(box.getY())-1,int(box.getWidth())-12,11,tint);
    }
   };
   auto clip=r.getUnion(rows[3].wave).toFloat().expanded(0,4);
   float away=clamp(proc.depth.load());
   if(proc.active.load()&&proc.seekW.load()>0){
    auto actual=regionBox(proc.seekX.load(),proc.seekY.load(),proc.seekW.load(),proc.seekH.load());
    playhead(actual,clip,Colour(0xff74f1d7),activeMix*(1-.69f*away));
   }
   if(seekOn){
   bool home=value(base+HomeOn)>.5f;
   auto box=paintedTarget();
   if(home){
    auto a=regionBox(value(base+HomeX),value(base+HomeY),value(base+HomeWidth),1);
    show(a.withHeight(a.getHeight()*.5f-1),Colour(0xffff928b),"START",1);
   }
   auto a=grips(box);
   int hot=boxDrag?boxDrag:hoverGrip;
   auto amber=accents[1];
   g.setColour(amber.withAlpha(hot?.27f:.15f));g.fillRoundedRectangle(box,4);
   g.setColour(amber);g.drawRoundedRectangle(box,4,2);
   float mid=box.getCentreY();
   auto grip=[&](int id,float x,float y,float width,float height){
    g.setColour(ink);g.fillRoundedRectangle(x-width/2-1,y-height/2-1,width+2,height+2,4);
    g.setColour(hot==id?white:amber);g.fillRoundedRectangle(x-width/2,y-height/2,width,height,3);
   };
   if(box.getWidth()<50){
    g.setColour(amber);g.drawHorizontalLine(int(mid),a.left,a.right);
   }
   grip(2,a.left,mid,9,20);grip(3,a.right,mid,9,20);
   grip(4,a.mid,box.getY(),23,6);grip(5,a.mid,box.getBottom(),23,6);
   float chip=box.getWidth()>=96?76.f:21.f;
   g.setColour(hot==1?amber:ink);g.fillRoundedRectangle(a.mid-chip*.5f,mid-9,chip,18,4);
   g.setColour(hot==1?ink:amber);
   float dots=a.mid-chip*.5f+8;
   for(int k=0;k<2;k++)for(int n=0;n<3;n++)g.fillEllipse(dots+k*4-1,mid-5+n*4,2.f,2.f);
   if(chip>30)label("TARGET",int(dots+10),int(mid-11),55,11,hot==1?ink:amber);
   float amt=std::max(away,value(base+ProbeOn));
   if(amt>.001f){
    auto probe=regionBox(value(base+ProbeX),value(base+ProbeY),value(base+ProbeWidth),1);
    show(probe,Colour(0xffdab6ff),"EXPLORE",amt);
    if(away>.001f)playhead(regionBox(proc.actualProbeX.load(),proc.actualProbeY.load(),value(base+ProbeWidth),1),
                           clip,accents[3],away);
   }
   }
  }
  if(page==9)return;
  String hints[]={"Pin and drag to stay in place   /   Right-drag to explore","Grain controls follow the engine. Link adds a second source.","Draw a path and select Draw under Travel or Wave.","Paint partial gain, motion or pitch.","Each column routes a source to a target. Negative depth inverts the effect.","Spectral hold sustains the output. Pin stops a waveform.","","Layer range, velocity and tracking   /   Global voices and expression","Turn on Seeker above the waveforms to play regions."};
  int mode=int(value(slot*Count+Engine));
  if(page==3&&(mode==0||mode==2||mode>5))hints[page]="Choose Spectral, Additive, Resynthesis or Modal to use this mask.";
  if(page==5&&inserts)hints[5]="Set processing order above. Mix controls stay in their labelled positions.";
  if(page==0&&!seekOn){
   const char* tips[]={"Pin and drag to stay in place   /   Right-drag to explore","Smart fade shortens old tails. Hold follows the last key.","Solo flow hands the sound to the newest key. Hold latches it.","Soft keys  /  110 ms attack and 1.1 s release limits","Synth keys  /  9 ms attack and 270 ms release limits","Pluck  /  Fast attack, short decay and a light sustain"};
   hints[page]=String(tips[int(value(base+PlayFeel))]);
  }
  if(seekOn)hints[page]=value(base+HomeOn)>.5f?"Edit START above and TARGET below. New notes travel from start to target.":"Drag TARGET to move. Drag grips or scroll to resize. Shift-drag to draw. Right-drag to explore.";
  if(seekOn&&value(base+HomeOn)>.5f){
   float f=proc.trip.load();
   String phase=f==-2?"Waiting at START":f<0?"Click Replay to hear the trip":f>=1?"At TARGET":"Travelling  "+String(int(f*100))+"%";
   hints[page]=phase+"     /     START above, TARGET below. Drag grips to resize.";
  }
  if(value(base+Mosaic)>0&&value(base+TileMode)==3)
   hints[page]="2.6 grains only affects grain engines. Choose Weave to use Mosaic on every source.";
  if(page==0&&voicing){
   const char* tips[]={"Choose Ensemble, Harmonics or Silk FM to shape the synth across all four lanes.",
    "Five oscillators   /   Contour blends saw and pulse. Movement changes detune and pulse width.",
    "Ten partials   /   Contour moves the emphasis through the recording’s harmonics.",
    "Two modulators   /   Contour blends ratios 2 and 3. Brilliance sets FM depth."};
   hints[0]=String(tips[int(value(base+VoiceModel))]);
  }
  if(page==0&&value(base+Enhanced)>.5f&&value(base+LocalStart+slot*LocalCount)>0){
   int id=int(value(base+LocalStart+slot*LocalCount));
   hints[0]="Lane "+String(slot+1)+"   /   "+String(schema[base+LocalStart].items[id])+
    (id==10?"     FM routing, ratio and feedback in VOICES":id==1?"     Classic uses the top row. More choices in VOICES":"     Shape synth edits this lane. VOICES shows all four.");
  }
  if(seekOn&&(hoverGrip||boxDrag)){
   int id=boxDrag?boxDrag:hoverGrip;
   hints[page]=String(id==1?"Move target":id==4||id==5?"Resize height":"Resize width")+"   /   "+String(value(base+FindWidth)*100,1)+"%   /   "+String(value(base+FindHeight),2)+" lanes   /   Wheel adjusts width";
  }
  if(page==6)label(seekOn?"Seeker controls sources":value(base+ColourXY)>.5f?"Tone / Morph sets depth":"Drag XY to morph",628,top+36,w-957,13,mute);
  else{
   String title="Source "+String(slot+1);
   {const ScopedLock guard(proc.getCallbackLock());if(proc.paths[slot].isNotEmpty())title=File(proc.paths[slot]).getFileNameWithoutExtension();}
   label(page==5?"MASTER":page==8?"SEEKER":title,20,top+36,163,13,c);
   label(status.isEmpty()?hints[page]:status,190,top+36,w-(page==3?614:page==2?490:page==0?570:380),13,mute);
  }
  for(int j=int(graph());j<3;j++){g.setColour(panel);g.fillRoundedRectangle(17.f,float(top+67+j*rh),float(w-34),float(rh-4),6);}
  if(!graph())return;
  g.setColour(panel);g.fillRoundedRectangle(plot.toFloat(),6);
  int x=plot.getX(),y=plot.getY(),pw=plot.getWidth(),ph=plot.getHeight();
  for(int i=1;i<16;i++){g.setColour(line);g.drawVerticalLine(x+i*pw/16,float(y),float(y+ph));}
  if(page==2||page==3){
   int n=page==2?32:16;
   for(int i=0;i<n;i++){
    float v=value(slot*Count+(page==2?Curve:Mask+16*maskView)+i);
    float h=(page==2?v:maskView==0?v*.5f:maskView==1?(v+2)*.25f:(v+24)/48)*ph;
    if(page==3)label(String(v,maskView==2?0:2),x+i*pw/n+5,y+ph-25,pw/n,12,white);
    g.setColour(c.withAlpha(.55f));g.fillRect(float(x+i*pw/n),y+ph-h,float(pw/n-3),h);
    g.setColour(c);g.fillRect(float(x+i*pw/n),y+ph-h,float(pw/n-3),2.f);
   }
   g.setColour(white.withAlpha(.45f));g.drawHorizontalLine(y+ph/2,float(x),float(x+pw));
  }else if(page==6){
   for(int i=0;i<4;i++)label(String(i+1),x+9+(pw-28)*(i%2),y+3+(ph-29)*(i/2),22,16,c);
   bool run=value(4*Count+MotionRun)>.5f;
   if(run){g.setColour(c.withAlpha(.5f));Path route;for(int i=0;i<64;i++){float ax=x+pw*value(4*Count+PathX+i),ay=y+ph*value(4*Count+PathY+i);if(i)route.lineTo(ax,ay);else route.startNewSubPath(ax,ay);}g.strokePath(route,PathStrokeType(1.5f));}
   if(value(base+BlendXY)<.5f){
    const char* toneNames[]={"Dark grain","Bright synth","Scatter","Wave cloud"};
    for(int i=0;i<4;i++){
     String caption=toneNames[i];
     bool edited=false;for(int k=0;k<8;k++)if(value(base+Scenes+i*8+k)!=0)edited=true;
     if(edited)caption="Corner "+String(i+1);
     label(caption,x+32+(pw-216)*(i%2),y+3+(ph-29)*(i/2),155,13,mute);
    }
   }
   if(value(4*Count+BlendXY)>.5f){
    for(int i=0;i<4;i++){
     String caption;
     {const ScopedLock guard(proc.getCallbackLock());caption=proc.samples[i]?File(proc.paths[i]).getFileNameWithoutExtension():String("Empty");}
     label(caption,x+32+(pw-270)*(i%2),y+3+(ph-29)*(i/2),215,13,mute);
    }
   }
   float xx=x+pw*(run?proc.motionX.load():value(4*Count+X)),yy=y+ph*(run?proc.motionY.load():value(4*Count+Y));
   g.setColour(c);g.drawLine(xx,float(y),xx,float(y+ph));g.drawLine(float(x),yy,float(x+pw),yy);g.fillEllipse(xx-6,yy-6,12,12);
  }
 }
};
AudioProcessorEditor* Instrument::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new studio::Instrument();}
