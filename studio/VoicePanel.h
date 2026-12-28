#pragma once
// Included within namespace studio. The four rows use the same colours as the waveforms.
struct VoicePanel31 final : Component {
 Instrument& instrument;
 static constexpr int base=4*Count;
 struct Lane {
  ComboBox model,routing;
  Slider fader[7];
  std::unique_ptr<State::SliderAttachment> slider[7];
  std::unique_ptr<State::ComboBoxAttachment> voice,path;
 };
 Lane lanes[4];
 Slider living,period,rate;
 TextButton reset;
 std::unique_ptr<State::SliderAttachment> intensity,length,tempo;
 explicit VoicePanel31(Instrument& a):instrument(a){
  auto addChoice=[this](ComboBox& menu,int id,auto& attachment){
   int num=1;for(const auto& item:schema[base+id].items)menu.addItem(String(item),num++);
   addAndMakeVisible(menu);
   attachment=std::make_unique<State::ComboBoxAttachment>(instrument.state,pid(base+id),menu);
  };
  auto addSlider=[this](Slider& s,int id,Colour c,auto& attachment,int format){
   addAndMakeVisible(s);s.setSliderStyle(Slider::LinearHorizontal);
   s.setTextBoxStyle(Slider::TextBoxRight,false,format?51:44,22);
   s.setColour(Slider::trackColourId,c.withAlpha(.78f));s.setColour(Slider::thumbColourId,c);
   s.setColour(Slider::backgroundColourId,line);s.setColour(Slider::textBoxTextColourId,white);
   s.setColour(Slider::textBoxBackgroundColourId,ink);
   s.setName(String(schema[base+id].name));
   attachment=std::make_unique<State::SliderAttachment>(instrument.state,pid(base+id),s);
   s.setDoubleClickReturnValue(true,schema[base+id].value);
   s.textFromValueFunction=[format](double v){
    if(format==1)return String(v,3).trimCharactersAtEnd("0").trimCharactersAtEnd(".")+"x";
    if(format==2)return String(roundToInt(v))+" s";
    if(format==3)return String(v,2);
    return String(roundToInt(v*100))+"%";
   };
   s.valueFromTextFunction=[format](const String& t){return t.getDoubleValue()/(format?1.:100.);};
   s.updateText();
  };
  for(int i=0;i<4;i++){
   auto& l=lanes[i];int start=LocalStart+i*LocalCount;
   addChoice(l.model,start+LocalVoice,l.voice);addChoice(l.routing,start+LocalAlgo,l.path);
   l.model.setColour(ComboBox::textColourId,accents[i]);
   for(int j=0;j<7;j++)addSlider(l.fader[j],start+(j<6?LocalBlend+j:LocalFeedback),accents[i],l.slider[j],j==5?1:0);
  }
  addSlider(living,Living,accents[0],intensity,0);
  addSlider(period,LifeTime,accents[2],length,2);
  addSlider(rate,VoiceRate,accents[3],tempo,3);
  addAndMakeVisible(reset);reset.setButtonText("All to Main");
  reset.onClick=[this]{
   for(int i=0;i<4;i++)instrument.set(base+LocalStart+i*LocalCount,0);
  };
 }
 int model(int i)const{return int(instrument.raw[base+LocalStart+i*LocalCount]->load());}
 void sync(){
  bool on=instrument.raw[base+Enhanced]->load()>.5f;
  living.setEnabled(on);period.setEnabled(on);reset.setEnabled(on);
  for(int i=0;i<4;i++){
   auto& l=lanes[i];int id=model(i);
   l.model.setEnabled(on);l.routing.setVisible(id==10);l.routing.setEnabled(on);
   for(int j=0;j<7;j++){
    l.fader[j].setVisible((j<5&&id>1)||(j>=5&&id==10));l.fader[j].setEnabled(on);
   }
  }
  repaint();
 }
 int column()const{return (getWidth()-200)/8;}
 int rowH()const{return (getHeight()-46)/4;}
 void resized()override{
  int w=getWidth(),size=(w-461)/3;
  living.setBounds(171,8,size,27);period.setBounds(247+size,8,size,27);rate.setBounds(345+2*size,8,size,27);
  reset.setBounds(w-108,8,101,27);
  for(int i=0;i<4;i++){
   int cy=46+rowH()*i+rowH()/2;
   auto& l=lanes[i];l.model.setBounds(32,cy-12,148,28);
   for(int j=0;j<7;j++){
    int col=j<5?j:j+1;
    l.fader[j].setBounds(192+col*column(),cy-3,column()-6,25);
   }
   l.routing.setBounds(192+5*column(),cy-4,column()-6,26);
  }
 }
 void paint(Graphics& g)override{
  int w=getWidth(),size=(w-461)/3;
  auto text=[&](String t,int x,int y,int width,Colour tint,float font=13.f){
   g.setFont(font);g.setColour(tint);g.drawText(t,x,y,width,18,Justification::centredLeft);
  };
  g.fillAll(ink);
  bool on=instrument.raw[base+Enhanced]->load()>.5f;
  text(on?"VOICE RACK":"ORIGINAL",10,12,102,on?white:accents[1],14.f);
  text("Living",124,12,46,accents[0]);text("Cycle",196+size,12,49,accents[2]);text("Motion Hz",263+size*2,12,80,accents[3]);
  const char* shape[]={"","", "Pulse","Formant","Ratios","Detune","Stretch","Free pitch","Bend","Vowel","Balance"};
  const char* info[]={"Uses the voice on Pad","Classic oscillators and the recording's wavetable","Five saw and pulse oscillators","Ten harmonics from the recording","Two parallel modulators","Eleven drifting oscillators","Bowed string to metal plate","Sample peaks between harmonics","Two warped wave cycles","Voiced breath and friction",""};
  for(int i=0;i<4;i++){
   int y=46+i*rowH(),cy=y+rowH()/2,id=model(i);
   g.setColour(panel.interpolatedWith(accents[i],.021f));g.fillRoundedRectangle(0.f,float(y),float(w),float(rowH()-4),6);
   g.setColour(accents[i]);g.fillRoundedRectangle(1.f,float(y+7),3.f,float(rowH()-18),1.5f);
   text(String(i+1),14,cy-8,17,accents[i],15);
   if(id<=1){
    text(on?String(info[id]):"Switch Original to Enhanced above to hear and edit independent voices.",199,cy-9,w-217,mute);
    continue;
   }
   const char* labels[]={"Blend","Tone",shape[id],"Motion","Width","FM path","Ratio","Feedback"};
   for(int j=0;j<(id==10?8:5);j++)
    text(labels[j],197+j*column(),cy-23,column()-9,j==2?accents[i]:mute);
   if(id!=10){
    int x=202+5*column();
    text(on?String(info[id]):"Bypassed in Original",x,cy-11,w-x-8,on?mute:accents[1]);
   }
  }
 }
};
