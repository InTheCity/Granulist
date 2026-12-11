from pathlib import Path
from shutil import copyfile
root=Path("DriftGranulist")
src=root/"Source"
copyfile("ci/Performance.h",src/"Performance.h")
def edit(name,old,new):
    file=root/name
    s=file.read_text(encoding="utf8")
    assert s.count(old)==1,old
    file.write_text(s.replace(old,new),encoding="utf8")
def plug(old,new):edit("Source/Plugin.cpp",old,new)
def ui(old,new):edit("Source/MonoEditor.h",old,new)
edit("Source/LiveKeys.h"," Note current()const",''' auto newestFour()const{
  std::array<std::pair<uint64_t,Note>,4> result{};
  for(int c=0;c<16;++c)for(int i=0;i<128;++i){
   auto& k=keys[c][i];
   if(k.order<=result.back().first)continue;
   int j=3;
   while(j>0&&result[j-1].first<k.order){result[j]=result[j-1];--j;}
   result[j]={k.order,Note{i,k.velocity,c}};
  }
  return result;
 }
 Note current()const''')
plug('#include "LiveKeys.h"','#include "Performance.h"')
plug(" drift::Afterimage afterimage;",''' drift::Afterimage afterimage;
 std::unique_ptr<drift::Quartet> quartet;
 std::unique_ptr<drift::SpaceRack> space;
 std::atomic<float> *polyParam,*freezeParam,*shineParam,*delayParam;
 bool polyActive=false;''')
plug('String("Intensity ")+engineNames[i],0,1,0);\n  return l;', '''String("Intensity ")+engineNames[i],0,1,0);
  bo("polyFour","Four voices",false);
  f("iceMix","Spectral freeze",0,1,0);
  f("shineMix","Shimmer reverb",0,1,0);
  f("tapMix","Stereo delay",0,1,0);
  return l;''')
plug('formats.registerBasicFormats();cacheParams();','''formats.registerBasicFormats();cacheParams();
  polyParam=state.getRawParameterValue("polyFour");
  freezeParam=state.getRawParameterValue("iceMix");
  shineParam=state.getRawParameterValue("shineMix");
  delayParam=state.getRawParameterValue("tapMix");
  ''')
plug('audioPrepared.store(true);afterimage.prepare(sr);','''quartet=std::make_unique<drift::Quartet>();quartet->prepare(sr);
  space=std::make_unique<drift::SpaceRack>();space->prepare(sr);polyActive=false;
  audioPrepared.store(true);afterimage.prepare(sr);''')
plug('  auto updateNote=', '''  const bool poly=read(polyParam)>.5f;
  if(polyActive!=poly){quartet->reset();polyActive=poly;}
  const float ice=read(freezeParam),shine=read(shineParam),delay=read(delayParam);
  auto updateNote=''')
plug('heldNote=n.number;float vel=', '''heldNote=n.number;
   if(poly)quartet->update(keys,n,root,midiBend,midiWheel,c,second!=nullptr,blendTarget);
   float vel=''')
plug('   out=afterimage.process(','''   if(poly)out=quartet->render(c,c2,e1,e2,basePosition,blendTarget,morphSeconds,exploreAmount,exploreBlend);
   out=afterimage.process(''')
plug('   if(l)l[i]=out.l;', '''   out=space->process(out,ice,shine,delay);
   if(l)l[i]=out.l;''')
plug('voiceCount.store(heldNote>=0?1:0);','voiceCount.store(poly?quartet->count():(heldNote>=0?1:0));')
plug('mono.stampSamples(blockEpoch);','if(poly)quartet->stamp(blockEpoch);mono.stampSamples(blockEpoch);')
ui(' Processor& p;GranulistLook look;', ''' Processor& p;GranulistLook look;
 TextButton polyButton{"POLY 4"},rackButton{"SPACE"};
 std::unique_ptr<AP::ButtonAttachment> polyLink;
 std::vector<std::unique_ptr<Knob>> sends;
 ''')
ui('  setLookAndFeel(&look);','''  setLookAndFeel(&look);
  addAndMakeVisible(polyButton);addAndMakeVisible(rackButton);
  polyButton.setClickingTogglesState(true);
  polyLink=std::make_unique<AP::ButtonAttachment>(p.state,"polyFour",polyButton);
  rackButton.setClickingTogglesState(true);
  rackButton.onClick=[this]{
   bool open=rackButton.getToggleState();
   for(auto& k:intensity)k->setVisible(!open);
   for(auto& k:sends)k->setVisible(open);
   rackButton.setButtonText(open?"TEXTURES":"SPACE");
   repaint();
  };
  add(sends,"iceMix","SPECTRAL FREEZE");
  add(sends,"shineMix","SHIMMER REVERB");
  add(sends,"tapMix","STEREO DELAY");
  const uint32 shades[]={0xff8be4e9,0xffc49af7,0xffffb646};
  for(int i=0;i<3;++i){
   auto& dial=sends[i]->s;
   dial.setColour(Slider::rotarySliderFillColourId,Colour(shades[i]));
   dial.textFromValueFunction=[](double v){return v<=0?String("OFF"):String(v*100,1)+"%";};
   dial.valueFromTextFunction=[](const String& t){return t.getDoubleValue()/100.;};
   dial.updateText();sends[i]->setVisible(false);
  }
  ''')
ui('r.removeFromTop(5);\n  keysUI', '''rackButton.setBounds(header.removeFromRight(96).reduced(2,8));
  polyButton.setBounds(header.removeFromRight(84).reduced(2,8));r.removeFromTop(5);
  keysUI''')
ui('  voicePanel=r.removeFromRight', '''  auto fxArea=intensityPanel.reduced(12,5).withTrimmedTop(18);
  for(int i=0;i<3;++i)sends[i]->setBounds(fxArea.removeFromLeft(fxArea.getWidth()/(3-i)).reduced(4,1));
  voicePanel=r.removeFromRight''')
ui('  auto tiles=intensityPanel', '''  if(!rackButton.getToggleState()){
  auto tiles=intensityPanel''')
ui('  g.drawText("VOICE & ENVELOPE"', '''  }else{
   auto strip=intensityPanel.reduced(10,4);
   g.setColour(GranulistLook::text);
   g.drawText("SPACE    /    EFFECT RETURNS",strip.removeFromTop(16),Justification::centredLeft);
   for(int i=0;i<3;++i){
    auto tile=strip.removeFromLeft(strip.getWidth()/(3-i)).reduced(4,2).toFloat();
    auto tint=sends[i]->s.findColour(Slider::rotarySliderFillColourId);
    g.setGradientFill(ColourGradient(tint.withAlpha(.095f),0,tile.getY(),tint.withAlpha(.012f),0,tile.getBottom(),false));
    g.fillRoundedRectangle(tile,4);
    g.setColour(tint.withAlpha(.6f));g.fillRoundedRectangle(tile.getX()+8,tile.getY(),tile.getWidth()-16,1.5f,.75f);
   }
  }
  g.setColour(GranulistLook::text);
  g.drawText("VOICE & ENVELOPE"''')
plug('if(rho>.965f)luminance=22.f+42.f*directional;', '''if(rho>.982f)luminance=13.f+22.f*directional;
                else if(rho>.965f)luminance=47.f+138.f*spec;
                else if(rho>.915f)luminance=23.f+66.f*directional+10.f*std::cos(theta*96.f);''')
plug('luminance+=13.f*band;', '''luminance+=16.f*band-20.f*rho*rho;
                 if(rho>.81f)luminance+=36.f*(1.f-directional)-13.f;
                 if(rho>.78f&&rho<=.81f)luminance*=.55f;
                ''')
plug('g.setColour(Colours::black.withAlpha(.7f));g.fillEllipse(faceRect', '''for(int layer=4;layer>0;--layer){
         g.setColour(Colours::black.withAlpha(.105f));
         g.fillEllipse(faceRect.expanded(layer*small).translated(.6f*small,2.3f*small));
        }
        g.setColour(Colours::black.withAlpha(.7f));g.fillEllipse(faceRect''')
plug('fill.brighter(.055f),0,r.getY(),fill.darker(.12f)', 'fill.brighter(.11f),0,r.getY(),fill.darker(.21f)')
plug('  if(b.hasKeyboardFocus(false))', '''  if(enabled&&!down){
   g.setColour(Colours::white.withAlpha(.115f));
   g.drawLine(r.getX()+3,r.getY()+1,r.getRight()-3,r.getY()+1,.85f);
   g.setColour(Colours::black.withAlpha(.55f));
   g.drawLine(r.getX()+3,r.getBottom(),r.getRight()-3,r.getBottom(),1.f);
  }
  if(b.hasKeyboardFocus(false))''')
ui('DRIFTSIGNAL   /   1.2.8','DRIFTSIGNAL   /   1.3.0')
edit('CMakeLists.txt','VERSION 1.2.8','VERSION 1.3.0')
edit('README.txt','DRIFT GRANULIST V1.2.8','''DRIFT GRANULIST V1.3.0
POLY 4 enables four independent notes with reduced gain for chord headroom.
SPACE switches the texture row to three effect returns. TEXTURES switches back.
Raise Spectral Freeze during a sustained note to capture it. Turn fully down to clear it.
Shimmer adds an octave reverb. Delay adds quiet alternating stereo repeats.
All four additions default off. REC AUDIO includes the effects.''')
ui('source.pollExplore();','''if(!rackButton.getToggleState()){
   const bool wet=p.v("iceMix")>0||p.v("shineMix")>0||p.v("tapMix")>0;
   rackButton.setButtonText(wet?"SPACE ON":"SPACE");
  }
  source.pollExplore();''')
edit("Tests/editor_preview.cpp",'  auto image=ed->createComponentSnapshot(ed->getLocalBounds(),true,1.f);FileOutputStream out(dir.getChildFile("Granulist-V1.2.4-"+String(int(hz))', '''  if(hz==7.f){
   for(int j=0;j<ed->getNumChildComponents();++j)
    if(auto* button=dynamic_cast<TextButton*>(ed->getChildComponent(j)))
     if(button->getButtonText()=="SPACE")button->setToggleState(true,sendNotificationSync);
  }
  auto image=ed->createComponentSnapshot(ed->getLocalBounds(),true,1.f);FileOutputStream out(dir.getChildFile("Granulist-V1.3.0-"+String(int(hz))''')
plug(' bool polyActive=false;', ' float polyMix=0;')
plug('space->prepare(sr);polyActive=false;', 'space->prepare(sr);polyMix=0;')
plug('  if(polyActive!=poly){quartet->reset();polyActive=poly;}', '''  const float voiceStep=float(1./(.012*exploreRate));''')
plug('if(poly)quartet->update','if(poly||polyMix>0)quartet->update')
plug('   if(poly)out=quartet->render(c,c2,e1,e2,basePosition,blendTarget,morphSeconds,exploreAmount,exploreBlend);','''   if(poly||polyMix>0){
    polyMix=std::clamp(polyMix+(poly?voiceStep:-voiceStep),0.f,1.f);
    auto chord=quartet->render(c,c2,e1,e2,basePosition,blendTarget,morphSeconds,exploreAmount,exploreBlend);
    out=out*(1-polyMix)+chord*polyMix;
    if(!poly&&polyMix==0)quartet->reset();
   }''')
plug('if(poly)quartet->stamp','if(poly||polyMix>0)quartet->stamp')
edit("Tests/editor_preview.cpp",'liveCount<30||liveCount>80','liveCount!=84')
edit("Tests/editor_preview.cpp",' // Real knob attachment', ''' for(auto key:{"polyFour","iceMix","shineMix","tapMix"}){
  auto* param=p->state.getParameter(key);
  if(!param||!param->isAutomatable()||p->v(key)!=0.f)return 105;
 }
 // Real knob attachment''')
edit("Tests/editor_preview.cpp","Granulist-V1.2.4-Empty.png","Granulist-V1.3.0-Empty.png")
