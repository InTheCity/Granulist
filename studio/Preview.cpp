#include "../Source/Studio.cpp"
#include <iostream>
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
 p->set(studio::Fine,7);
 for(int i=0;i<100;i++){
  p->selectSound(i);
  if(p->raw[studio::Count+studio::Tune]->load()!=5||std::abs(p->raw[studio::Fine]->load()-7)>.01){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 11;}
 }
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
 for(int i=0;i<9;i++){
  if(i==1){
   ui->mouseUp(far);act(140);
   if(p->depth.load()>.001f||val(ProbeOn)>.5f||std::abs(val(FindX)-.76f)>.01){std::cerr<<"Release failed";return 22;}
   p->set(b+Finder,0);
  }
  if(i==8)p->set(b+Finder,1);
  ui->page=i;ui->bind();
  auto image=ui->createComponentSnapshot(ui->getLocalBounds());
  auto output=dir.getChildFile("Forge-"+juce::String(i)+".png").createOutputStream();
  if(!output||!juce::PNGImageFormat().writeImageToStream(image,*output)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 6;}
 }
 p->synth.panic();
 ui->mouseDown(target);act(28);
 if(!p->active.load()){std::cerr<<"Mouse gate failed";return 23;}
 ui->mouseUp(target);act(96);
 if(p->active.load()){std::cerr<<"Mouse release failed";return 24;}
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
 return 0;
}
