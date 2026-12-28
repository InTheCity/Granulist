#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Controls.h"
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
  auto& d=schema[k];String name=(k<4*Count?String::charToString('A'+k/Count)+" ":"Main ")+String(d.name);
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
 std::atomic<float> explore[4],cursor[4],peak{0};
 std::atomic<int> active{0};
 MidiKeyboardState keyboard;
 Synth synth;
 drift::AudioTake take;
 std::atomic<float> motionX{0},motionY{0};
 Instrument():AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)),state(*this,nullptr,"GranulistStudio",layout()){
  for(int i=0;i<all;i++)raw[i]=state.getRawParameterValue(pid(i));
  for(int i=0;i<4;i++){explore[i]=-1;cursor[i]=0;}
 }
 bool load(int i,File file){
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
  s->scan();install(i,s,file.getFullPathName());return true;
 }
 void install(int i,std::shared_ptr<Sound> s,String path){
  {const ScopedLock lock(getCallbackLock());samples[i].swap(s);paths[i]=path;synth.sound[i]=samples[i].get();synth.panic();}
 }
 void set(int index,float v){
  auto param=state.getParameter(pid(index));param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(v));param->endChangeGesture();
 }
 void prepareToPlay(double rate,int)override{take.finish();synth.prepare(float(rate));keyboard.reset();}
 void releaseResources()override{take.finish();synth.panic();}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void event(const MidiMessage& m){
  int ch=m.getChannel();auto& e=synth.exp[ch];
  if(m.isNoteOn())synth.on(m.getNoteNumber(),ch,m.getFloatVelocity());
  else if(m.isNoteOff())synth.off(m.getNoteNumber(),ch);
  else if(m.isAllNotesOff()||m.isAllSoundOff())synth.panic();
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
  for(int i=0;i<4;i++){
   for(int j=0;j<Count;j++)synth.patch.layer[i][j]=raw[i*Count+j]->load();
   synth.explore[i]=explore[i].load();
  }
  for(int j=0;j<Total;j++)synth.patch.main[j]=raw[4*Count+j]->load();
  if(auto play=getPlayHead())if(auto info=play->getPosition())if(auto tempo=info->getBpm())synth.bpm=clamp(float(*tempo),10,500);
  keyboard.processNextMidiBuffer(midi,0,buf.getNumSamples(),true);
  auto it=midi.begin();float top=0;
  auto left=buf.getWritePointer(0),right=buf.getWritePointer(1);
  for(int j=0;j<buf.getNumSamples();j++){
   while(it!=midi.end()&&(*it).samplePosition<=j){event((*it).getMessage());++it;}
   auto z=synth.next();left[j]=z.l;right[j]=z.r;top=std::max(top,std::max(std::abs(z.l),std::abs(z.r)));
  }
  take.capture(left,right,size_t(buf.getNumSamples()));motionX=synth.actualX;motionY=synth.actualY;
  midi.clear();peak=std::max(top,peak.load()*.9f);
  int count=0;for(auto& v:synth.voice)if(v.key>=0){if(!count)for(int i=0;i<4;i++)cursor[i]=v.layer[i].position;count++;}active=count;
 }
 void getStateInformation(MemoryBlock& data)override{
  auto t=state.copyState();{const ScopedLock lock(getCallbackLock());for(int i=0;i<4;i++)t.setProperty("file"+String(i),paths[i],nullptr);}
  if(auto xml=t.createXml())copyXmlToBinary(*xml,data);
 }
 void setStateInformation(const void* data,int n)override{
  auto xml=getXmlFromBinary(data,n);if(!xml||!xml->hasTagName("GranulistStudio"))return;
  auto t=ValueTree::fromXml(*xml);state.replaceState(t);
  for(int i=0;i<4;i++){
   String path=t["file"+String(i)].toString();
   if(!File::isAbsolutePath(path)||!load(i,File(path)))install(i,{},path);
  }
 }
 const String getName()const override{return "Drift Granulist Studio";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 bool supportsMPE()const override{return true;}
 double getTailLengthSeconds()const override{return 20;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
};
static Colour ink(0xff111416),panel(0xff1c2124),line(0xff354044),white(0xffe2e7e6),mute(0xff98a7ab);
static Colour accents[]={Colour(0xff76ddc2),Colour(0xfff4b479),Colour(0xff8abfff),Colour(0xffcca2fc)};
struct Skin: LookAndFeel_V4 {
 Skin(){
  setColour(TextButton::buttonColourId,panel);setColour(TextButton::textColourOffId,white);
  setColour(ComboBox::backgroundColourId,ink);setColour(ComboBox::outlineColourId,line);
  setColour(PopupMenu::backgroundColourId,panel);setColour(PopupMenu::textColourId,white);
  setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
 }
 void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float t,float a,float b,Slider& s)override{
  float cx=x+w*.5f,cy=y+h*.5f,r=std::min(w,h)*.45f;
  auto c=s.findColour(Slider::rotarySliderFillColourId);
  for(int i=0;i<2;i++){
   Path p;p.addCentredArc(cx,cy,r,r,0,a,i?mix(a,b,t):b,true);
   g.setColour(i?c:line);g.strokePath(p,PathStrokeType(3,PathStrokeType::curved,PathStrokeType::rounded));
  }
  r-=4;g.setGradientFill(ColourGradient(Colour(0xff50585a),cx,cy-r,ink,cx,cy+r,false));g.fillEllipse(cx-r,cy-r,2*r,2*r);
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
struct Editor final: AudioProcessorEditor, FileDragAndDropTarget,private Timer {
 Instrument& proc;Skin skin;
 int slot=0,page=0,drag=-1;
 int lastMode=-1,maskView=0,previous=-1;
 TextButton xySources;
 bool drawing=false;
 bool saved=false;
 std::vector<Point<float>> gesture;
 ComboBox bandMenu,starter;
 bool inserts=false;
 TextButton rackPage;
 TextButton capture,exportTake,loop,record;
 Slider duration;
 std::unique_ptr<State::SliderAttachment> timeBinding;
 TextButton layers[4],tabs[7],load,clear,detect,store[4],reset;
 Field fields[24];
 MidiKeyboardComponent keys;
 std::unique_ptr<FileChooser> chooser;
 Rectangle<int> plot;
 String status;
 Editor(Instrument& p):AudioProcessorEditor(p),proc(p),keys(p.keyboard,MidiKeyboardComponent::horizontalKeyboard){
  setLookAndFeel(&skin);
  auto button=[&](TextButton& b,String t,std::function<void()> fn){b.setButtonText(t);b.onClick=fn;addAndMakeVisible(b);};
  button(xySources,"Blend A-D",[this]{proc.set(4*Count+BlendXY,1-value(4*Count+BlendXY));});
  button(rackPage,"Inserts",[this]{inserts=!inserts;bind();});
  button(capture,"REC AUDIO",[this]{
   if(proc.take.active())proc.take.stop();
   else if(!proc.take.ready()||saved){saved=false;if(!proc.take.start(proc.getSampleRate(),120))status="Start the audio engine before recording";}
  });
  button(exportTake,"Save WAV",[this]{
   if(!proc.take.ready())return;
   chooser=std::make_unique<FileChooser>("Export stereo 24-bit WAV",File::getSpecialLocation(File::userMusicDirectory).getChildFile("Granulist.wav"),"*.wav");
   Component::SafePointer<Editor> safe(this);chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting,[safe](const FileChooser& fc){
    if(!safe||fc.getResult()==File())return;
    File dest=fc.getResult().withFileExtension("wav");
    TemporaryFile tmp(dest);bool ok=false;
    {std::ofstream stream(std::filesystem::u8path(tmp.getFile().getFullPathName().toStdString()),std::ios::binary);
     ok=safe->proc.take.writeWave(stream);stream.close();ok=ok&&stream.good();}
    if(ok&&tmp.overwriteTargetFileWithTemporary()){
     safe->proc.take.releaseExportedStorage();safe->saved=true;safe->status="Recorded WAV saved";
    }else safe->status="WAV export failed";
   });
  });
  bandMenu.addItemList({"Gain","Scan rate","Pitch"},1);bandMenu.setSelectedId(1,dontSendNotification);
  bandMenu.onChange=[this]{maskView=bandMenu.getSelectedId()-1;repaint();};addChildComponent(bandMenu);
  starter.addItemList({"Soft cloud","Glass keys","Bass pulse","Scatter","Bowed metal","Slow bloom","Tape swarm","Dry attacks"},1);
  starter.setTextWhenNothingSelected("Layer recipes");starter.onChange=[this]{int n=starter.getSelectedId();if(n)recipe(n);starter.setSelectedId(0,dontSendNotification);};addAndMakeVisible(starter);
  button(record,"Trace XY",[this]{drawing=!drawing;gesture.clear();proc.set(4*Count+MotionRun,0);record.setButtonText(drawing?"Draw now":"Trace XY");});
  button(loop,"Loop",[this]{proc.set(4*Count+MotionRun,1-value(4*Count+MotionRun));});
  duration.setSliderStyle(Slider::LinearHorizontal);duration.setTextBoxStyle(Slider::TextBoxRight,false,66,22);duration.setTextValueSuffix(" s");
  timeBinding=std::make_unique<State::SliderAttachment>(proc.state,pid(4*Count+MotionTime),duration);addChildComponent(duration);
  duration.textFromValueFunction=[](double seconds){return String(seconds,2)+" s";};duration.updateText();
  for(int i=0;i<4;i++){
   auto letter=String::charToString('A'+i);
   button(layers[i],letter,[this,i]{slot=i;status.clear();bind();});
   button(store[i],"Save "+letter,[this,i]{for(int j=0;j<8;j++)proc.set(4*Count+Scenes+i*8+j,value(4*Count+Knobs+j));status="Stored macros in corner "+String::charToString('A'+i);});
  }
  String names[]={"SOURCE","ENGINE","MOTION","SPECTRUM","MODULATE","PROCESS","PERFORM"};
  for(int i=0;i<7;i++)button(tabs[i],names[i],[this,i]{page=i;status.clear();bind();});
  button(load,"Load audio",[this]{
   chooser=std::make_unique<FileChooser>("Load sample",File(),"*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
   Component::SafePointer<Editor> safe(this);chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[safe](const FileChooser& fc){
    if(safe!=nullptr&&fc.getResult().existsAsFile())safe->openFile(fc.getResult(),safe->slot);
   });
  });
  button(clear,"Clear",[this]{proc.install(slot,{},{});status.clear();});
  button(detect,"Set root",[this]{const ScopedLock lock(proc.getCallbackLock());if(auto s=proc.samples[slot])proc.set(slot*Count+Root,s->root);});
  button(reset,"Reset row",[this]{int base=slot*Count+(page==3?Mask+16*maskView:Curve);for(int i=0;i<(page==3?16:32);i++)proc.set(base+i,schema[base+i].value);});
  for(auto& f:fields)addAndMakeVisible(f);
  keys.setAvailableRange(24,108);keys.setLowestVisibleKey(36);keys.setKeyWidth(19);
  addAndMakeVisible(keys);bind();setResizable(true,true);setResizeLimits(980,720,1700,1120);setSize(1140,804);startTimerHz(25);
 }
 ~Editor()override{for(auto& e:proc.explore)e=-1;setLookAndFeel(nullptr);}
 void recipe(int n){
  int base=slot*Count;
  auto set=[&](int i,float v){proc.set(base+i,v);};
  for(int i=Atk;i<Count;i++)set(i,schema[base+i].value);
  int modes[]={0,3,2,6,5,4,1,7};set(Engine,float(modes[n-1]));
  if(n==1){set(Atk,.5f);set(Rel,3);set(Size,315);set(Travel,3);set(Spread,.75f);}
  if(n==2){set(Dec,1.6f);set(Sus,.08f);set(Stretch,1.025f);set(Timbre,.93f);set(Detune,9);}
  if(n==3){set(Seek,1);set(Timbre,.38f);set(Wave,3);set(Sync,1);set(Lfo,2);set(Routes,0);set(Routes+1,8);set(Routes+2,.53f);}
  if(n==4){set(Spray,.6f);set(Rate,60);set(Reverse,.5f);set(Spread,.9f);set(Travel,5);}
  if(n==5){set(Resonance,.98f);set(Atk,.18f);set(Timbre,.78f);set(Rel,2);set(Travel,3);}
  if(n==6){set(Travel,7);set(Speed,.08f);set(Atk,1);set(Rel,4);set(Timbre,.9f);set(Detune,13);}
  if(n==7){set(Travel,3);set(Stretch,.91f);set(Detune,22);set(Noise,.18f);for(int i=8;i<16;i++)set(BandRate+i,-.5f);}
  if(n==8){set(Atk,.002f);set(Dec,.18f);set(Sus,0);set(Rel,.12f);set(Rate,5);set(Timbre,.88f);}
  status="Layer recipe applied   /   Edit or automate any control";
 }
 void timerCallback()override{
  int mode=int(value(slot*Count+Engine));
  if(lastMode!=mode){lastMode=mode;updateFields();}
  bool blend=value(4*Count+BlendXY)>.5f;
  xySources.setButtonText(blend?"A-D blend on":"Blend A-D");
  xySources.setColour(TextButton::textColourOffId,blend?accents[slot]:white);
  if(proc.take.ready()&&proc.take.storageBytes()==0)saved=true;
  capture.setEnabled(!proc.take.ready()||saved);capture.setButtonText(proc.take.active()?"STOP":"REC AUDIO");
  exportTake.setEnabled(proc.take.ready()&&!saved);
  loop.setButtonText(value(4*Count+MotionRun)?"Stop loop":"Loop");repaint();
 }
 float value(int i)const{return proc.raw[i]->load();}
 void updateFields(){
  int mode=int(value(slot*Count+Engine));
  bool grains=mode==0||mode>=5,partials=mode==1||mode==3||mode==4||mode==5;
  for(int i=0;i<24;i++){
   bool relevant=true;
   if(i>16&&page<3)relevant=grains&&!(mode==7&&i==23);
   if(page==1||page==3){
    if(i==12||i==13)relevant=partials;
    if(i==14)relevant=mode==5;
   }
   fields[i].setAlpha(relevant?1.f:.38f);
  }
 }
 void bind(){
  Colour c=accents[slot];
  for(int i=0;i<4;i++){
   layers[i].setColour(TextButton::buttonColourId,i==slot?c:panel);
   layers[i].setColour(TextButton::textColourOffId,i==slot?ink:white);
   store[i].setVisible(page==6);
  }
  for(int i=0;i<7;i++){tabs[i].setColour(TextButton::textColourOffId,i==page?c:mute);tabs[i].setColour(TextButton::buttonColourId,i==page?line:panel);}
  xySources.setVisible(page==6);
  rackPage.setVisible(page==5);rackPage.setButtonText(inserts?"Master":"Inserts");
  bandMenu.setVisible(page==3);record.setVisible(page==6);loop.setVisible(page==6);duration.setVisible(page==6);
  reset.setVisible(page==2||page==3);reset.setButtonText(page==2?"Reset path":"Reset mask");
  int g=4*Count,b=slot*Count;
  int rows[][3]={{b,b+Atk,b+Pos},{b,b+Link,b+Pos},{b+Travel,b+Lfo,b+Pos},{b,b+Link,b+Travel},{b+Routes,b+Routes+8,b+Routes+16},{g+Filter,g+Chorus,g},{g+Knobs,g+X,g}};
  for(int i=0;i<24;i++){
   int j=page==4?b+Routes+3*(i%8)+i/8:rows[page][i/8]+i%8;
   if(page==5&&inserts)j=g+Insert+i;
   fields[i].bind(proc,j,c);
  }
  updateFields();
  repaint();
 }
 void resized()override{
  int w=getWidth(),h=getHeight();
  for(int i=0;i<4;i++){layers[i].setBounds(24+i*42,62,38,30);store[i].setBounds(w-340+78*i,104,74,24);}
  starter.setBounds(w-488,15,142,29);capture.setBounds(w-700,15,104,29);exportTake.setBounds(w-590,15,91,29);
  if(w<1160){capture.setBounds(402,15,86,29);exportTake.setBounds(493,15,81,29);starter.setBounds(580,15,134,29);}
  xySources.setBounds(426,104,118,24);
  rackPage.setBounds(w-135,104,111,24);
  bandMenu.setBounds(w-270,104,126,24);record.setBounds(25,104,94,24);loop.setBounds(125,104,84,24);duration.setBounds(215,104,198,24);
  load.setBounds(206,62,108,30);clear.setBounds(322,62,68,30);detect.setBounds(398,62,88,30);reset.setBounds(w-135,104,111,24);
  for(int i=0;i<7;i++)tabs[i].setBounds(24+(w-48)*i/7,280,(w-48)/7-4,30);
  plot={25,137,w-50,126};int rh=(h-398)/3;
  for(int i=0;i<24;i++)fields[i].setBounds(24+(w-48)*(i%8)/8,321+rh*(i/8),(w-48)/8-2,rh-3);
  keys.setBounds(24,h-66,w-48,54);
 }
 bool isInterestedInFileDrag(const StringArray& files)override{return !files.isEmpty();}
 void openFile(File f,int i){status=proc.load(i,f)?String():"Unable to read file. Check format and length.";}
 void filesDropped(const StringArray& files,int,int)override{for(int i=0;i<files.size()&&slot+i<4;i++)openFile(File(files[i]),slot+i);}
 void mouseDown(const MouseEvent& e)override{if(plot.contains(e.getPosition())){drag=slot;mouseDrag(e);}}
 void mouseDrag(const MouseEvent& e)override{
  if(drag<0)return;
  float x=clamp(float(e.x-plot.getX())/plot.getWidth()),y=1-clamp(float(e.y-plot.getY())/plot.getHeight());
  if(e.mods.isRightButtonDown())proc.explore[drag]=x;
  else if(page==6){if(drawing)gesture.emplace_back(x,1-y);proc.set(4*Count+X,x);proc.set(4*Count+Y,1-y);}
  else if(page==2||page==3){int n=page==2?32:16,index=std::min(n-1,int(n*x)),base=drag*Count+(page==2?Curve:Mask+16*maskView);
   if(previous<0)previous=index;
   float from=value(base+previous),to=page==2?y:maskView==0?2*y:maskView==1?std::round((4*y-2)*20)/20:std::round(48*y-24);
   for(int j=std::min(previous,index);j<=std::max(previous,index);j++)proc.set(base+j,previous==index?to:mix(from,to,float(j-previous)/(index-previous)));
   previous=index;}
  else proc.set(drag*Count+Pos,x);
 }
 void mouseUp(const MouseEvent&)override{if(drag>=0)proc.explore[drag]=-1;drag=-1;previous=-1;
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
  label("DRIFT   /   GRANULIST",24,18,270,22,white);label("STUDIO     2.1",284,19,175,14,c);
  if(w>=1060)label(String(proc.active.load())+(proc.active.load()==1?"   VOICE":"   VOICES"),w-330,18,105,13,mute);
  g.setColour(line);g.fillRect(w-220,27,196,5);g.setColour(c);g.fillRect(w-220,27,int(196*clamp(proc.peak.load())),5);
  std::shared_ptr<Sound> s;String path;
  {const ScopedLock lock(proc.getCallbackLock());s=proc.samples[slot];path=proc.paths[slot];}
  String file=s?File(path).getFileName()+"    /    "+String(s->l.size()/s->rate,2)+" s    /    Root estimate "+String(int(s->root)):path.isEmpty()?"Drop up to four samples here":"Missing audio   /   "+path;
  label(file,504,65,w-530,15,white);
  String hints[]={"Drag to set position     /     Right-drag to explore temporarily","Link uses the selected donor within each voice","Draw a path below     /     Select Draw under Travel or Wave","Paint partial gains     /     Spectral, Additive, Resynthesis and Modal","Each column is one route     /     Negative depth inverts modulation","Stereo master     /     Raise Freeze during playback to hold a spectrum","Store macros at A, B, C, D     /     Raise Morph and drag below"};
  int mode=int(value(slot*Count+Engine));
  if(page<=3)hints[page]=String(schema[Engine].items[size_t(mode)]).toUpperCase()+"     /     "+hints[page];
  if(page==3&&(mode==0||mode==2||mode>5))hints[page]="Mask inactive   /   Choose Spectral, Additive, Resynthesis or Modal";
  if(page==5&&inserts)hints[5]="Set slot order above   /   Each effect runs once   /   Mix controls stay in their labelled positions";
  if(page==6)label("Morph blends macros",559,104,w-900,13,mute);
  else label(status.isEmpty()?hints[page]:status,25,104,w-360,13,mute);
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
   for(int i=0;i<4;i++)label(String::charToString('A'+i),x+9+(pw-28)*(i%2),y+3+(ph-29)*(i/2),22,16,c);
   bool run=value(4*Count+MotionRun)>.5f;
   if(run){g.setColour(c.withAlpha(.5f));Path route;for(int i=0;i<64;i++){float ax=x+pw*value(4*Count+PathX+i),ay=y+ph*value(4*Count+PathY+i);if(i)route.lineTo(ax,ay);else route.startNewSubPath(ax,ay);}g.strokePath(route,PathStrokeType(1.5f));}
   if(value(4*Count+BlendXY)>.5f){
    for(int i=0;i<4;i++){
     String caption;
     {const ScopedLock guard(proc.getCallbackLock());caption=proc.samples[i]?File(proc.paths[i]).getFileNameWithoutExtension():String("Empty");}
     label(caption,x+32+(pw-270)*(i%2),y+3+(ph-29)*(i/2),215,13,mute);
    }
   }
   float xx=x+pw*(run?proc.motionX.load():value(4*Count+X)),yy=y+ph*(run?proc.motionY.load():value(4*Count+Y));
   g.setColour(c);g.drawLine(xx,float(y),xx,float(y+ph));g.drawLine(float(x),yy,float(x+pw),yy);g.fillEllipse(xx-6,yy-6,12,12);
  }else if(s){
   float begin=value(slot*Count+Start),end=value(slot*Count+End);
   g.setColour(c.withAlpha(.05f));g.fillRect(x+int(begin*pw),y,std::max(0,int((end-begin)*pw)),ph);
   for(int i=0;i<pw;i++){
    float height=std::min(60.f,60*s->displayPeak(i,pw));
    g.setColour(c.withAlpha(i>=begin*pw&&i<=end*pw?.72f:.17f));g.drawVerticalLine(x+i,y+63-height,y+64+height);
   }
   g.setColour(white);g.drawVerticalLine(x+int(value(slot*Count+Pos)*pw),float(y),float(y+ph));
   if(proc.active.load()){g.setColour(c);g.fillRect(x+int(proc.cursor[slot].load()*pw),y,3,ph);}
  }else label("Drop audio   /   WAV    AIFF    FLAC    MP3    OGG",x+32,y+50,pw-64,18,c);
  for(int j=0;j<3;j++){g.setColour(panel);g.fillRoundedRectangle(24.f,float(319+j*((getHeight()-398)/3)),float(w-48),float((getHeight()-398)/3-3),7);}
 }
};
AudioProcessorEditor* Instrument::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new studio::Instrument();}
