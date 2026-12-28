#include "../Source/Studio.cpp"
#include <iostream>
int main(int argc,char** argv){
 juce::ScopedJuceInitialiser_GUI gui;
 auto dir=juce::File::getCurrentWorkingDirectory().getChildFile(argc>1?argv[1]:"preview");dir.createDirectory();
 auto p=std::make_unique<studio::Instrument>();p->prepareToPlay(48000,256);
 auto file=dir.getChildFile("fixture.wav");file.deleteFile();
 juce::AudioBuffer<float> audio(2,48000);
 for(int i=0;i<48000;i++)for(int j=0;j<2;j++)audio.setSample(j,i,.3f*studio::sine(i*220.f/48000)*(.6f+.4f*studio::sine(i*3.f/48000)));
 {juce::WavAudioFormat format;auto stream=file.createOutputStream();
 std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.release(),48000,2,24,{},0));
 if(!writer||!writer->writeFromAudioSampleBuffer(audio,0,48000))return 2;}
 if(!p->load(0,file))return 3;
 p->set(studio::Engine,3);
 juce::MemoryBlock state;p->getStateInformation(state);p->set(studio::Engine,1);p->setStateInformation(state.getData(),int(state.getSize()));
 if(p->raw[studio::Engine]->load()!=3||!p->samples[0])return 4;
 juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,60,.85f),17);
 if(!p->take.start(48000,2))return 7;
 p->processBlock(audio,midi);p->take.finish();
 if(!p->take.ready()||p->take.count()!=48000)return 8;
 if(!(audio.getMagnitude(0,48000)>.0001f)||audio.getMagnitude(0,17)!=0)return 5;
 auto ui=std::make_unique<studio::Editor>(*p);
 for(int i=0;i<7;i++){
  ui->page=i;ui->bind();
  auto image=ui->createComponentSnapshot(ui->getLocalBounds());
  auto output=dir.getChildFile("Studio-"+juce::String(i)+".png").createOutputStream();
  if(!output||!juce::PNGImageFormat().writeImageToStream(image,*output))return 6;
 }
 return 0;
}
