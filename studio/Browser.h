#pragma once
// Included inside namespace studio after the processor and colour definitions.
struct SoundShelf final : Component {
 TextEditor search;
 ComboBox collection,model;
 TextButton stars,back,forward,close;
 Instrument& instrument;
 std::function<void(int)> choose;
 std::function<void()> dismiss;
 std::vector<int> results;
 int offset=0,hover=-1;
 bool savedOnly=false;
 bool extended()const{return instrument.raw[4*Count+Enhanced]->load()>.5f;}
 int voiceIndex(int n,int i)const{
  int id=extended()?arrangementVoice(n,i):0;
  return id?id-1:n<100?0:designs[n-100].model;
 }
 String voice(int n,int i=0)const{return String(schema[4*Count+LocalStart].items[1+voiceIndex(n,i)]);}
 bool hasModel(int n,int modelId)const{
  for(int j=0;j<4;j++)if(voiceIndex(n,j)==modelId)return true;
  return false;
 }
 static Identifier flag(int n){return Identifier("favourite"+String(n));}
 bool saved(int n)const{return bool(instrument.state.state.getProperty(flag(n),false));}
 void toggle(int n){
  instrument.state.state.setProperty(flag(n),!saved(n),nullptr);
  instrument.updateHostDisplay(AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
  refresh(false);
 }
 explicit SoundShelf(Instrument& owner):instrument(owner){
  addAndMakeVisible(search);search.setTextToShowWhenEmpty("Search name, family or sound",mute);
  search.setColour(TextEditor::backgroundColourId,ink);search.setColour(TextEditor::textColourId,white);
  search.setColour(TextEditor::focusedOutlineColourId,accents[0]);
  search.setIndents(8,6);search.onTextChange=[this]{refresh();};
  search.onEscapeKey=[this]{dismiss();};
  search.onReturnKey=[this]{if(!results.empty())choose(results[offset]);};
  collection.addItemList({"All 200","101 - 200","101 - 160 Pads","161 - 200 Drones","001 - 100"},1);
  model.addItemList({"All voices","Classic","Ensemble","Harmonics","Silk FM","Cloud","Resonance","Spectral DNA","Phase","Organic","Deep FM"},1);
  for(auto* box:{&collection,&model}){
   addAndMakeVisible(*box);box->setSelectedId(1,dontSendNotification);box->onChange=[this]{refresh();};
  }
  collection.setSelectedId(2,dontSendNotification);
  for(auto* b:{&stars,&back,&forward,&close})addAndMakeVisible(*b);
  stars.setButtonText("Favourites");stars.onClick=[this]{savedOnly=!savedOnly;refresh();};
  back.setButtonText("<");forward.setButtonText(">");close.setButtonText("Close");
  back.onClick=[this]{turn(-10);};forward.onClick=[this]{turn(10);};close.onClick=[this]{dismiss();};
  refresh();
 }
 void turn(int delta){
  offset=std::clamp(offset+delta,0,std::max(0,(int(results.size())-1)/10*10));
  back.setEnabled(offset>0);forward.setEnabled(offset+10<int(results.size()));repaint();
 }
 void refresh(bool reset=true){
  auto query=search.getText().trim();int filter=collection.getSelectedId(),engine=model.getSelectedId()-2;
  results.clear();
  for(int n=0;n<soundCount;n++){
   if((filter==2&&n<100)||(filter==3&&(n<100||n>=160))||(filter==4&&n<160)||(filter==5&&n>=100))continue;
   if(engine>=0&&!hasModel(n,engine))continue;
   if(savedOnly&&!saved(n))continue;
   auto text=String(n+1).paddedLeft('0',3)+" "+String(factory[n].title)+" "+String(families[n/10])+" "+String(factory[n].character)+" "+String(schema[4*Count+PlayFeel].items[arrangement[n].feel]);
   for(int j=0;j<4;j++)text+=" "+voice(n,j);
   if(query.isEmpty()||text.containsIgnoreCase(query))results.push_back(n);
  }
  stars.setColour(TextButton::textColourOffId,savedOnly?ink:white);
  stars.setColour(TextButton::buttonColourId,savedOnly?accents[1]:line);
  if(reset)offset=0;
  turn(0);
 }
 void reveal(int n){
  auto it=std::find(results.begin(),results.end(),n);
  if(it!=results.end())offset=int(it-results.begin())/10*10;
  turn(0);
 }
 void resized()override{
  int w=getWidth();search.setBounds(10,8,w-756,30);
  collection.setBounds(w-738,8,147,30);model.setBounds(w-583,8,147,30);
  stars.setBounds(w-428,8,107,30);back.setBounds(w-304,8,34,30);forward.setBounds(w-135,8,34,30);
  close.setBounds(w-84,8,74,30);
 }
 Rectangle<int> tile(int i)const{
  int row=i%5,x=6+i/5*(getWidth()-12)/2,h=getHeight()-49;
  return {x+3,46+h*row/5,(getWidth()-12)/2-6,h*(row+1)/5-h*row/5-4};
 }
 int hit(Point<int> at)const{
  for(int i=0;i<10&&i+offset<int(results.size());i++)if(tile(i).contains(at))return i;
  return -1;
 }
 void mouseMove(const MouseEvent& e)override{hover=hit(e.getPosition());repaint();}
 void mouseExit(const MouseEvent&)override{hover=-1;repaint();}
 void mouseWheelMove(const MouseEvent&,const MouseWheelDetails& d)override{
  if(std::abs(d.deltaY)>.01f)turn(d.deltaY<0?10:-10);
 }
 void mouseDown(const MouseEvent& e)override{
  int i=hit(e.getPosition());if(i<0)return;
  int n=results[offset+i];
  if(e.x>=tile(i).getRight()-37)toggle(n);
  else {choose(n);if(e.getNumberOfClicks()>1)dismiss();}
 }
 void paint(Graphics& g)override{
  g.fillAll(Colour(0xff111719));
  int total=int(results.size());
  g.setFont(Font(FontOptions(14.f)));g.setColour(white);
  g.drawText(total?String(offset+1)+" - "+String(std::min(offset+10,total))+"  /  "+String(total):"0 matches",getWidth()-269,8,132,30,Justification::centred);
  if(!total)g.drawText("No matching sounds. Clear the search or change the filters.",getLocalBounds(),Justification::centred);
  for(int i=0;i<10&&offset+i<total;i++){
   int n=results[offset+i],chosen=0;
   for(int j=0;j<4;j++)if(voiceIndex(n,j)==model.getSelectedId()-2){chosen=j;break;}
   int v=voiceIndex(n,chosen);
   bool current=n==instrument.selection.load();
   auto r=tile(i);auto colour=v==0?mute:accents[(v-1)%4];
   int x=r.getX(),cy=r.getCentreY(),right=r.getRight();
   g.setColour(current?panel.interpolatedWith(colour,.16f):hover==i?line:panel);
   g.fillRoundedRectangle(r.toFloat(),5);
   if(current){g.setColour(colour);g.drawRoundedRectangle(r.toFloat().reduced(.7f),5,1.3f);}
   g.setColour(colour);g.fillRoundedRectangle(float(x+8),float(cy-10),3.f,20.f,1.5f);
   g.setFont(Font(FontOptions(13.f)));g.drawText(String(n+1).paddedLeft('0',3),x+17,cy-10,33,20,Justification::centredLeft);
   g.setColour(white);g.setFont(Font(FontOptions(15.f,Font::bold)));
   g.drawText(String(factory[n].title),x+54,cy-18,r.getWidth()-303,18,Justification::centredLeft);
   g.setFont(Font(FontOptions(12.5f)));g.setColour(mute);
   g.drawText(extended()?String(schema[4*Count+PlayFeel].items[arrangement[n].feel]):String(families[n/10]),right-243,cy-18,118,18,Justification::centredRight);
   g.drawText(String(factory[n].character),x+54,cy,r.getWidth()-185,17,Justification::centredLeft);
   g.setColour(colour.withAlpha(.10f));g.fillRoundedRectangle(float(right-116),float(cy-12),79.f,24.f,5.f);
   g.setColour(colour);g.drawFittedText(voice(n,chosen),right-116,cy-12,79,24,Justification::centred,1);
   Path star;star.addStar(Point<float>(float(right-19),float(cy)),5,4.4f,9.f);
   if(saved(n)){g.setColour(accents[1]);g.fillPath(star);}
   else {g.setColour(mute);g.strokePath(star,PathStrokeType(1.1f));}
  }
 }
};
