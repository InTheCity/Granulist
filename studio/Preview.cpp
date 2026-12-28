#include "../Source/Studio.cpp"
#include <iostream>
// Open the staged Windows VST3 twice. Apply identical synthetic-source state
// and compare real host parameter automation on an already sounding note.
static int checkStagedPlugin(juce::File bundle,const juce::MemoryBlock& recipe){
 using namespace juce;
 std::cout<<"Loading staged VST3 "<<bundle.getFullPathName().toStdString()<<std::endl;
 VST3PluginFormat format;
 OwnedArray<PluginDescription> list;
 format.findAllTypesForFile(list,bundle.getFullPathName());
 if(list.isEmpty()){std::cerr<<"No staged VST3"<<std::endl;return 60;}
 XmlElement hostState("VST3PluginState");
 hostState.createNewChildElement("IComponent")->addTextElement(recipe.toBase64Encoding());
 MemoryBlock blob;AudioProcessor::copyXmlToBinary(hostState,blob);
 constexpr double rate=48000.;
 constexpr int size=256;
 for(auto control:{"Main Mosaic","Main Spectra","Main Synth voice","Main Voicing edition","Main Lane 1 voice"}){
  std::unique_ptr<AudioPluginInstance> plugs[2];
  String error;
  for(auto& plug:plugs){
   plug=format.createInstanceFromDescription(*list[0],rate,size,error);
   if(!plug){std::cerr<<error.toStdString()<<std::endl;return 61;}
   plug->setStateInformation(blob.getData(),int(blob.getSize()));
   if(String(control)=="Main Lane 1 voice"){
    for(auto* hostParam:plug->getParameters()){
     if(hostParam->getName(128)=="Main Voicing edition")hostParam->setValueNotifyingHost(1);
     if(hostParam->getName(128)=="Main Lane 1 voice")hostParam->setValueNotifyingHost(0);
    }
   }
   plug->prepareToPlay(rate,size);
  }
  AudioProcessorParameter* param=nullptr;
  for(auto* candidate:plugs[1]->getParameters())if(candidate->getName(128)==String(control))param=candidate;
  if(!param){std::cerr<<"No host parameter for "<<control<<std::endl;return 62;}
  double xy=0,xx=0,yy=0,early=0,post=0;
  AudioBuffer<float> ref(2,size),actual(2,size);
  for(int block=0;block<700;block++){
   if(block==150||block==430){
    param->beginChangeGesture();param->setValueNotifyingHost(block==150?.85f:0.f);param->endChangeGesture();
   }
   for(int k=0;k<2;k++){
    auto& buf=k?actual:ref;buf.clear();MidiBuffer midi;
    if(!block)midi.addEvent(MidiMessage::noteOn(1,65,.82f),3);
    plugs[k]->processBlock(buf,midi);
   }
   for(int j=0;j<size;j++){
    double x=ref.getSample(0,j),y=actual.getSample(0,j);
    if(!std::isfinite(x+y))return 63;
    if(block<150)early+=(x-y)*(x-y);
    if(block>=210&&block<430){xx+=x*x;yy+=y*y;xy+=x*y;}
    if(block>550)post+=(x-y)*(x-y);
   }
  }
  for(auto& plug:plugs)plug->releaseResources();
  std::cout<<"Staged VST3 "<<control<<" initial difference "<<early<<", RMS dry "<<std::sqrt(xx/(220*size))
           <<", wet "<<std::sqrt(yy/(220*size))<<", correlation "<<xy/std::sqrt(xx*yy)<<", post FX difference "<<post<<std::endl;
  if(!(early<.0001&&xx>1.e-6&&yy>1.e-6&&std::abs(xy)<.97*std::sqrt(xx*yy)))return 64;
 }
 return 0;
}

int main(int argc,char** argv){
 juce::ScopedJuceInitialiser_GUI gui;
 auto dir=juce::File::getCurrentWorkingDirectory().getChildFile(argc>1?argv[1]:"preview");dir.createDirectory();
 auto p=std::make_unique<studio::Instrument>();p->setRateAndBufferSizeDetails(48000,256);p->prepareToPlay(48000,256);
 p->set(studio::Count*4+studio::TargetKey,5);
 const char* names[]={"Low strings_Fm.wav","Vowel layers_Cm.wav","Brass wash_Gm.wav","Glass harmonics_Am.wav"};
 int notes[]={53,48,55,57};
 juce::AudioBuffer<float> audio(2,96000);
 for(int k=0;k<4;k++){
  auto file=dir.getChildFile(names[k]);file.deleteFile();
  for(int i=0;i<96000;i++){
   float t=i/48000.f,sum=0;
   for(int offset:{0,3,7})sum+=.13f*studio::sine(studio::hz(float(notes[k]+offset))*t);
   float x=sum*(.55f+.28f*studio::sine(t*(1+k*.38f))+.15f*studio::sine(t*(2.78f+k*.44f)));
   for(int j=0;j<2;j++)audio.setSample(j,i,x);
  }
  {juce::WavAudioFormat format;auto stream=file.createOutputStream();
   std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.release(),48000,2,24,{},0));
   if(!writer||!writer->writeFromAudioSampleBuffer(audio,0,96000)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 2;}}
  if(!p->load(k,file)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 3;}
  if(p->samples[k]->analysis.pc!=notes[k]%12||p->samples[k]->analysis.quality!=1){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 9;}
  if(int(p->raw[k*studio::Count+studio::Tune]->load())!=forge::closest(notes[k]%12,5)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 10;}
 }
 p->set(4*studio::Count+studio::Enhanced,0);
 p->set(studio::Fine,7);
 for(int i=0;i<studio::soundCount;i++){
  p->selectSound(i);
  if(int(p->raw[4*studio::Count+studio::PlayFeel]->load())!=studio::arrangement[i].feel)return 80;
  for(int lane=0;lane<4;lane++)if(int(p->raw[4*studio::Count+studio::LocalStart+lane*studio::LocalCount]->load())!=studio::arrangementVoice(i,lane))return 81;
  for(int j=0;j<i;j++)if(juce::String(studio::factory[j].title)==studio::factory[i].title)return 79;
  if(i>=100&&p->raw[4*studio::Count+studio::VoiceModel]->load()!=studio::designs[i-100].model)return 70;
  if(p->raw[studio::Count+studio::Tune]->load()!=5||std::abs(p->raw[studio::Fine]->load()-7)>.01){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 11;}
 }
 juce::MemoryBlock lastPatch;p->getStateInformation(lastPatch);
 p->selectSound(0);p->setStateInformation(lastPatch.getData(),int(lastPatch.getSize()));
 if(p->selection.load()!=199||p->raw[4*studio::Count+studio::VoiceModel]->load()!=1)return 71;
 std::cout<<"200 patches, preserved tuning and patch 200 state recall passed"<<std::endl;
 p->selectSound(0);
 p->set(4*studio::Count+studio::Pin+1,1);
 p->set(4*studio::Count+studio::PinPosition+1,.39f);
 juce::MemoryBlock state;p->getStateInformation(state);p->set(studio::Fine,1);p->setStateInformation(state.getData(),int(state.getSize()));
 if(std::abs(p->raw[studio::Fine]->load()-7)>.01||!p->samples[3]){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 4;}
 juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,65,.85f),17);
 if(!p->startLive(dir)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 12;}
 if(!p->take.start(48000,3)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 7;}
 p->processBlock(audio,midi);p->take.finish();
 if(!p->stopLive()){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 13;}
 if(p->lastTake.getChildFile("Audio-1.wav").getSize()!=44+96000*6||p->lastTake.getChildFile("Notes.mid").getSize()<34||p->lastTake.getChildFile("Performance.csv").getSize()<1000){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 14;}
 if(p->selection!=0||std::abs(p->cursor[1].load()-.39f)>.001f){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 15;}
 if(!p->take.ready()||p->take.count()!=96000){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 8;}
 if(!(audio.getMagnitude(0,96000)>.0001f)||audio.getMagnitude(0,17)!=0){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 5;}
 auto ui=std::make_unique<studio::Editor>(*p);
 using namespace studio;
 constexpr int b=4*studio::Count;
 p->set(b+PlayFeel,1);p->set(b+Finder,1);p->set(b+FindWidth,.29f);p->set(b+FindX,.57f);p->set(b+FindY,.48f);
 ui->wakeXY();
 if(p->raw[b+ColourXY]->load()<.5f||p->raw[b+Morph]->load()<.99f)return 16;
 p->set(b+X,.28f);p->set(b+Y,.6f);
 p->set(b+Mosaic,.74f);p->set(b+Spectra,.58f);p->set(b+SpectraPair,3);
 juce::MemoryBlock recall;p->getStateInformation(recall);p->set(b+FindWidth,.09f);p->set(b+SpectraPair,0);p->set(b+Mosaic,0);p->set(b+Spectra,0);p->setStateInformation(recall.getData(),int(recall.getSize()));
 if(std::abs(p->raw[b+FindWidth]->load()-.29f)>.001f||p->raw[b+PlayFeel]->load()!=1)return 17;
 if(p->raw[b+SpectraPair]->load()!=3||std::abs(p->raw[b+Mosaic]->load()-.74f)>.001f||std::abs(p->raw[b+Spectra]->load()-.58f)>.001f)return 39;
 p->set(b+SpectraPair,0);
 juce::MidiBuffer notesIn;notesIn.addEvent(juce::MidiMessage::noteOn(1,65,.86f),0);
 p->processBlock(audio,notesIn);
 if(std::abs(p->cursor[1].load()-.57f)>.002f||p->synth.weights[1]<.5f||p->synth.weights[2]<.5f)return 18;
 // Use real JUCE mouse events on the same four-row editor shipped in the plug-in.
 auto pointer=[&](int row,float x,float y,int mods){
  auto w=ui->rows[row].wave;
  juce::Point<float> point(w.getX()+w.getWidth()*x,w.getY()+w.getHeight()*y);
  auto now=juce::Time::getCurrentTime();
  return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),point,juce::ModifierKeys(mods),1.f,0.f,0.f,0.f,0.f,ui.get(),ui.get(),now,point,now,1,false);
 };
 auto left=juce::ModifierKeys::leftButtonModifier,right=juce::ModifierKeys::rightButtonModifier;
 auto act=[&](int blocks){
  juce::AudioBuffer<float> shortAudio(2,256);juce::MidiBuffer empty;
  for(int block=0;block<blocks;block++)p->processBlock(shortAudio,empty);
 };
 auto target=pointer(2,.76f,.78f,left);
 ui->mouseDown(target);ui->mouseUp(target);
 auto val=[&](int k){return p->raw[b+k]->load();};
 if(std::abs(val(FindX)-.76f)>.01||std::abs(val(FindY)-2.f/3)>.01){std::cerr<<"Target failed";return 19;}
 p->set(b+HomeOn,1);
 auto home=pointer(0,.31f,.21f,left);ui->mouseDown(home);ui->mouseUp(home);
 if(std::abs(val(HomeX)-.31f)>.01||std::abs(val(FindX)-.76f)>.01){std::cerr<<"Start failed";return 20;}
 auto away=pointer(1,.42f,.65f,right),far=pointer(3,.56f,.72f,right);
 ui->mouseDown(away);act(64);ui->mouseDrag(far);act(48);
 if(val(ProbeY)<.99f||p->depth.load()<.95f||std::abs(val(FindX)-.76f)>.01){std::cerr<<"Explore failed";return 21;}
 p->set(b+VoiceModel,1);ui->detail.onClick();
 if(!ui->voicing||ui->fields[16].name!="Voice blend")return 65;
 for(int i=0;i<10;i++){
  if(i==1){
   ui->mouseUp(far);act(140);
   if(p->depth.load()>.001f||val(ProbeOn)>.5f||std::abs(val(FindX)-.76f)>.01){std::cerr<<"Release failed";return 22;}
   p->set(b+Finder,0);act(64);
   if(std::abs(p->seekBlend.load()-.51238f)>.008f)return 66;
   p->set(b+Finder,1);act(32);
   if(std::abs(p->seekBlend.load()-.75619f)>.008f)return 67;
   p->set(b+Finder,0);act(160);
   if(p->seekBlend.load()>.0001f||p->synth.voice[0].dual)return 68;
   std::cout<<"Passed mid-fade reversal in both directions"<<std::endl;
  }
  if(i==8){p->set(b+Finder,1);act(156);}
  if(i==9){p->set(b+VoiceModel,0);ui->voicing=false;}
  ui->page=i==9?0:i;ui->bind();
  auto image=ui->createComponentSnapshot(ui->getLocalBounds());
  auto output=dir.getChildFile("Forge-"+juce::String(i)+".png").createOutputStream();
  if(!output||!juce::PNGImageFormat().writeImageToStream(image,*output)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 6;}
 }
 ui->browse.onClick();
 auto& shelf=ui->shelf;
 if(!shelf.isVisible()||shelf.results.size()!=100)return 72;
 shelf.collection.setSelectedId(4,juce::sendNotificationSync);
 if(shelf.results.size()!=40)return 73;
 shelf.model.setSelectedId(4,juce::sendNotificationSync);
 for(auto n:shelf.results)if(n<160||studio::designs[n-100].model!=2)return 74;
 shelf.model.setSelectedId(1,juce::sendNotificationSync);
 shelf.collection.setSelectedId(2,juce::sendNotificationSync);
 shelf.toggle(100);shelf.stars.onClick();
 if(shelf.results.size()!=1||shelf.results.front()!=100)return 75;
 shelf.stars.onClick();shelf.choose(100);
 ui->previousSound.onClick();if(ui->shown!=99)return 76;
 ui->nextSound.onClick();if(ui->shown!=100)return 77;
 shelf.toggle(102);shelf.toggle(107);
 ui->voicing=true;ui->bind();
 for(int i=10;i<=11;i++){
  if(i==11)shelf.dismiss();
  auto image=ui->createComponentSnapshot(ui->getLocalBounds());
  auto output=dir.getChildFile("Forge-"+juce::String(i)+".png").createOutputStream();
  if(!output||!juce::PNGImageFormat().writeImageToStream(image,*output))return 78;
 }
 std::cout<<"Browser filters, favourites and cross-bank navigation passed"<<std::endl;
 ui->editionButton.onClick();ui->styleMode.onClick();
 if(val(Enhanced)!=1||val(MatchStyle)!=0)return 82;
 p->set(b+PlayFeel,3);p->set(b+ChangeTime,.3f);ui->pick(124);
 if(val(PlayFeel)!=3||std::abs(val(ChangeTime)-.3f)>.001)return 83;
 ui->styleMode.onClick();
 if(val(PlayFeel)!=arrangement[124].feel||val(MatchStyle)!=1)return 84;
 shelf.model.setSelectedId(11,juce::sendNotificationSync);
 if(shelf.results.empty())return 85;
 for(auto n:shelf.results)if(!shelf.hasModel(n,9))return 86;
 shelf.model.setSelectedId(1,juce::sendNotificationSync);
 p->set(b+Finder,0);ui->pick(110);ui->tabs[9].onClick();
 for(int i=12;i<=14;i++){
  if(i==13)ui->setSize(1100,814);
  if(i==14){ui->setSize(1240,942);ui->browseSounds(true);}
  ui->updateStrips();
  if(!ui->voicesPanel.lanes[0].routing.isVisible()||!ui->scrubTime.isVisible()||ui->editionButton.getRight()>ui->key.getX()-40)return 87;
  auto image=ui->createComponentSnapshot(ui->getLocalBounds());
  auto output=dir.getChildFile("Forge-"+juce::String(i)+".png").createOutputStream();
  if(!output||!juce::PNGImageFormat().writeImageToStream(image,*output))return 88;
 }
 ui->browseSounds(false);ui->tabs[0].onClick();ui->choose(0);
 if(ui->boundModel!=10||!ui->laneVoice[0].isVisible()||ui->fields[16].name!="Lane blend")return 90;
 auto savedTone=val(LocalStart+LocalTone);
 ui->fields[17].dial.setValue(.27,juce::sendNotificationSync);
 if(std::abs(val(LocalStart+LocalTone)-.27f)>.001f)return 91;
 p->set(b+LocalStart+LocalTone,savedTone);
 auto picture=ui->createComponentSnapshot(ui->getLocalBounds());
 auto panelFile=dir.getChildFile("Forge-15.png").createOutputStream();
 if(!panelFile||!juce::PNGImageFormat().writeImageToStream(picture,*panelFile))return 92;
 panelFile.reset();
 // Play an actual lane drag through the editor and undo it on mouse release.
 p->synth.panic();ui->pick(124);p->set(2*studio::Count+Hybrid,0);
 p->set(2*studio::Count+Level,1.5f);p->set(b+PlayFeel,3);
 p->set(b+ScrubGlide,.12f);p->set(b+ScrubFade,.085f);
 juce::MidiBuffer heldKey;heldKey.addEvent(juce::MidiMessage::noteOn(1,48,.8f),0);
 juce::AudioBuffer<float> firstBlock(2,256);p->processBlock(firstBlock,heldKey);
 auto touchA=pointer(2,.21f,.54f,right),touchB=pointer(2,.31f,.54f,right);
 ui->mouseDown(touchA);act(32);ui->mouseDrag(touchB);act(22);
 auto& scrub=p->synth.voice[0].scrub[2];
 if(val(Touch+2)<.5f||scrub.x<.25f||scrub.x>.30f)return 93;
 auto touchC=pointer(2,.86f,.54f,right);ui->mouseDrag(touchC);act(2);
 if(scrub.remaining<.7f||scrub.x<.8f)return 94;
 ui->mouseUp(touchC);act(46);
 if(val(Touch+2)>.5f||scrub.remaining>0||scrub.x>=0)return 95;
 std::cout<<"Passed real mouse scrub, jump and release on Quiet Mouths and per-lane Pad editing"<<std::endl;
 juce::MidiBuffer lift;lift.addEvent(juce::MidiMessage::noteOff(1,48),0);
 p->processBlock(firstBlock,lift);p->set(b+Finder,1);
 ui->editionButton.onClick();ui->pick(0);
 p->set(b+PlayFeel,1);
 std::cout<<"Style lock, Follow preset, 800 lane voices, Deep FM filter and minimum layout passed"<<std::endl;
 p->synth.panic();
 // A click with Return off keeps the original momentary gate.
 p->set(b+HomeOn,0);ui->mouseDown(target);act(28);
 if(!p->active.load()){std::cerr<<"Mouse gate failed";return 23;}
 ui->mouseUp(target);act(96);
 if(p->active.load()){std::cerr<<"Mouse release failed";return 24;}
 // Return is timed even when Click plays is our only source of notes.
 p->set(b+HomeOn,1);p->set(b+HomeHold,.125f);p->set(b+HomeTravel,.5f);
 p->set(b+SeekGlide,1.5f);p->set(b+SeekMix,2);p->set(b+SeekMotion,0);
 ui->updateStrips();
 ui->mouseDown(target);ui->mouseUp(target);act(16);
 if(!p->previewing.load()||std::abs(p->seekX.load()-val(HomeX))>.001f)return 40;
 act(54);
 if(std::abs(p->trip.load()-.5f)>.02f)return 41;
 act(48);
 if(std::abs(p->seekX.load()-val(FindX))>.001f||p->trip.load()!=1)return 42;
 act(158);
 if(p->active.load()||p->previewing.load())return 43;
 p->hold=true;act(140);
 auto stamp=p->synth.stamp;
 ui->replay.onClick();act(12);
 if(p->synth.stamp!=stamp||std::abs(p->seekX.load()-val(HomeX))>.001f)return 44;
 act(120);if(p->trip.load()!=1)return 45;
 p->hold=false;act(1);p->synth.panic();
 ui->replay.onClick();act(20);if(!p->previewing.load())return 46;
 auto previewStamp=p->synth.stamp;
 ui->mouseDown(away);act(52);
 if(p->synth.stamp!=previewStamp||p->trip.load()<.4f||p->depth.load()<.25f)return 55;
 ui->mouseUp(away);act(8);
 ui->replay.onClick();act(60);if(p->previewing.load()||p->active.load())return 47;
 std::cout<<"Passed mouse travel, timed arrival, Hold replay and Stop"<<std::endl;
 std::cout<<"Passed target, start, right-drag, return and pointer gate checks"<<std::endl;
 // Verify the grips in editor coordinates, including a five-pixel window.
 p->set(b+ClickKeys,1);
 auto at=[&](float x,float y){
  auto r=ui->rows[0].wave;
  return pointer(0,(x-r.getX())/r.getWidth(),(y-r.getY())/r.getHeight(),left);
 };
 for(int width:{1100,1240,1920})for(int split:{0,1}){
  ui->setSize(width,width==1100?814:942);
  p->set(b+HomeOn,float(split));p->set(b+FindHeight,1);p->set(b+FindY,1.f/3);
  for(float span:{.01f,.05f,.29f,1.f}){
   p->set(b+FindX,.5f);p->set(b+FindWidth,span);
   auto box=ui->paintedTarget();auto handles=ui->grips(box);
   float x=handles.mid,y=box.getCentreY();
   if(ui->hitTarget({x,y})!=1||ui->hitTarget({handles.left,y})!=2||ui->hitTarget({handles.right,y})!=3
      ||ui->hitTarget({x,box.getY()})!=4||ui->hitTarget({x,box.getBottom()})!=5)return 25;
   if(span==1)continue;
   auto grab=at(handles.right-5,y);ui->mouseDown(grab);
   if(ui->boxDrag!=3||std::abs(val(FindWidth)-span)>.0001f)return 26;
   auto dragRight=at(handles.right+21,y);ui->mouseDrag(dragRight);ui->mouseUp(dragRight);
   auto grown=ui->paintedTarget();
   if(std::abs(grown.getX()-box.getX())>.1f||std::abs(grown.getRight()-box.getRight()-26)>.1f)return 27;
   auto pick=at(grown.getCentreX(),y);ui->mouseDown(pick);
   if(ui->boxDrag!=1)return 28;
   auto slide=at(grown.getCentreX()+28,y+2);ui->mouseDrag(slide);ui->mouseUp(slide);
   auto moved=ui->paintedTarget();
   if(std::abs(moved.getX()-grown.getX()-28)>.1f||std::abs(moved.getY()-box.getY())>.1f)return 29;
   auto edge=at(moved.getCentreX(),moved.getY()+2);ui->mouseDown(edge);
   if(ui->boxDrag!=4)return 30;
   auto pull=at(moved.getCentreX(),moved.getY()-19);ui->mouseDrag(pull);ui->mouseUp(pull);
   auto taller=ui->paintedTarget();
   if(std::abs(taller.getBottom()-moved.getBottom())>.1f||std::abs(taller.getHeight()-moved.getHeight()-21)>.1f)return 31;
   auto middle=at(taller.getCentreX(),taller.getCentreY());
   juce::MouseWheelDetails wheel{};wheel.deltaY=.12f;
   ui->mouseWheelMove(middle,wheel);
   if(ui->paintedTarget().getWidth()<=taller.getWidth())return 32;
   p->set(b+FindHeight,1);p->set(b+FindY,1.f/3);
  }
 }
 std::cout<<"Passed grip hit zones, anchored resize, move, wheel and Return checks at three editor sizes"<<std::endl;
 // Compare the actual slider mouse path through APVTS and processBlock
 // against a simultaneous unedited instance. Use a pure oscillator recipe
 // to guard against Mosaic silently disappearing on non-granular voices.
 for(int id:{Mosaic,Spectra}){
  auto dry=std::make_unique<studio::Instrument>(),wet=std::make_unique<studio::Instrument>();
  for(auto* test:{dry.get(),wet.get()}){
   test->setRateAndBufferSizeDetails(48000,256);test->prepareToPlay(48000,256);
   test->set(b+Enhanced,0);test->set(b+MatchStyle,0);test->selectSound(0);
   for(int lane=0;lane<2;lane++){
    test->install(lane,p->samples[lane],"");
    test->set(lane*studio::Count+Engine,2);
    test->set(lane*studio::Count+Hybrid,1);
   }
   test->set(b+Finder,1);test->set(b+FindY,0);
  }
  auto editor=std::make_unique<studio::Editor>(*wet);
  auto& slider=id==Mosaic?editor->tiles:editor->glass;
  auto slide=[&](juce::Slider& control,float f){
   auto stampNow=juce::Time::getCurrentTime();
   juce::Point<float> start(10,control.getHeight()*.5f);
   auto event=[&](float x,bool down,bool moved){
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),{x,start.y},juce::ModifierKeys(down?left:0),1.f,0.f,0.f,0.f,0.f,&control,&control,stampNow,start,stampNow,1,moved);
   };
   float end=(control.getWidth()-52)*f;
   control.mouseDown(event(10,true,false));control.mouseDrag(event(end,true,true));control.mouseUp(event(end,false,true));
  };
  for(int w:{1100,1240,1920}){
   editor->setSize(w,w==1100?814:942);
   wet->set(b+HomeOn,1);editor->updateStrips();
   if(!editor->travelTime.isVisible()||editor->waitTime.getRight()>=editor->travelTime.getX()||
      editor->travelTime.getRight()>=editor->units.getX()||editor->glass.getRight()>=editor->glassStyle.getX())return 48;
   slide(editor->seekFade,.72f);
   if(wet->raw[b+SeekFade]->load()<=1)return 69;
   slide(editor->travelTime,.72f);if(wet->raw[b+HomeTravel]->load()<=1)return 49;
  }
  wet->set(b+HomeOn,0);
  juce::AudioBuffer<float> ref(2,256),result(2,256);
  double xx=0,yy=0,xy=0;
  for(int block=0;block<430;block++){
   juce::MidiBuffer m1,m2;
   if(!block){auto msg=juce::MidiMessage::noteOn(1,65,.82f);m1.addEvent(msg,0);m2.addEvent(msg,0);}
   if(block==140){
    slide(slider,.83f);
    std::cout<<"Mouse parameter "<<id<<" = "<<wet->raw[b+id]->load()<<std::endl;
    if(wet->raw[b+id]->load()<.65f)return 50;
   }
   dry->processBlock(ref,m1);wet->processBlock(result,m2);
   for(int j=0;j<256;j++){
    double x=ref.getSample(0,j),y=result.getSample(0,j);
    if(block<140&&std::abs(x-y)>1.e-6)return 51;
    if(block>=210){xx+=x*x;yy+=y*y;xy+=x*y;}
   }
  }
  std::cout<<"Held-note dry vs slider correlation "<<xy/std::sqrt(xx*yy)<<std::endl;
  if(!(xx>1.e-7&&yy>1.e-7&&std::abs(xy)<.97*std::sqrt(xx*yy)))return 52;
  auto& power=id==Mosaic?editor->tilePower:editor->glassPower;
  float stored=wet->raw[b+id]->load();
  power.onClick();
  juce::MidiBuffer empty;
  for(int k=0;k<80;k++)wet->processBlock(result,empty);
  if(wet->synth.spectra.amount!=0||wet->synth.voice[0].layer[0].tiles.depth!=0)return 56;
  power.onClick();
  for(int k=0;k<30;k++)wet->processBlock(result,empty);
  if(wet->raw[b+id]->load()!=stored)return 57;
  auto restored=id==Mosaic?wet->synth.voice[0].layer[0].tiles.depth:wet->synth.spectra.amount;
  if(std::abs(restored-stored)>.001f)return 58;
  std::cout<<"Passed held-note bypass and restore "<<id<<std::endl;
  auto xml=juce::AudioProcessor::getXmlFromBinary(recall.getData(),int(recall.getSize()));
  if(!xml)return 53;
  auto old=juce::ValueTree::fromXml(*xml);
  for(int k:{TileMode,GlassMode,ReturnUnit,ReturnFire})
   old.removeChild(old.getChildWithProperty("id",pid(b+k)),nullptr);
  juce::MemoryBlock oldState;
  juce::AudioProcessor::copyXmlToBinary(*old.createXml(),oldState);
  wet->setStateInformation(oldState.getData(),int(oldState.getSize()));
  if(wet->raw[b+TileMode]->load()!=3||wet->raw[b+GlassMode]->load()!=2)return 54;
 }
 std::cout<<"Passed real mouse changes to Mosaic, Spectra and Travel, DSP response and migration"<<std::endl;
 {
  auto xml=juce::AudioProcessor::getXmlFromBinary(state.getData(),int(state.getSize()));
  auto oldTree=juce::ValueTree::fromXml(*xml);
  for(int k=ScrubGlide;k<Total;k++)
   oldTree.removeChild(oldTree.getChildWithProperty("id",pid(b+k)),nullptr);
  juce::MemoryBlock blob;juce::AudioProcessor::copyXmlToBinary(*oldTree.createXml(),blob);
  p->setStateInformation(blob.getData(),int(blob.getSize()));
  if(val(Enhanced)!=0||val(MatchStyle)!=0||val(ScrubGlide)!=0||val(LocalStart)!=arrangementVoice(0,0))return 89;
  std::cout<<"Legacy 3.0 project defaults passed"<<std::endl;
 }
 if(argc>=3){
  p->setStateInformation(state.getData(),int(state.getSize()));
  p->set(b+Finder,1);p->set(b+HomeOn,0);p->set(b+FindY,0);
  p->set(b+Mosaic,0);p->set(b+Spectra,0);
  for(int lane=0;lane<4;lane++){
   p->set(lane*studio::Count+Engine,2);
   p->set(lane*studio::Count+Hybrid,1);
  }
  juce::MemoryBlock preset;p->getStateInformation(preset);
  return checkStagedPlugin(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]),preset);
 }
 return 0;
}
