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
 for(int i=0;i<8;i++){
  ui->page=i;ui->bind();
  auto image=ui->createComponentSnapshot(ui->getLocalBounds());
  auto output=dir.getChildFile("Forge-"+juce::String(i)+".png").createOutputStream();
  if(!output||!juce::PNGImageFormat().writeImageToStream(image,*output)){std::cerr<<"Forge check failed at line "<<__LINE__<<" see return code"<<std::endl;return 6;}
 }
 return 0;
}
