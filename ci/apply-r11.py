from pathlib import Path
import re
root=Path("DriftGranulist")
p=root/"Source/Plugin.cpp"
s=p.read_text(encoding="utf-8")
def change(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
# Actual keyboard fills its assigned panel, no unused white strip.
change('keysUI.setAvailableRange(36,84);keysUI.setKeyWidth(20.f);','keysUI.setAvailableRange(36,84);keysUI.setKeyWidth(20.f);')
s=re.sub(r'keyHelp\.setText\("[^"]*",dontSendNotification\);','keyHelp.setText("KEYS / MONO / ROOT",dontSendNotification);',s,count=1)
change('keysUI.setBounds(k.reduced(4,2));','''auto kb=k.reduced(4,2);keysUI.setKeyWidth(float(kb.getWidth())/29.f);keysUI.setBounds(kb);''')
# Explicit visibility for mode switches, including initial editor creation.
change('bool live=p.v("arrangement")<.5f;int keyboardHeight=live?62:0;','''bool live=p.v("arrangement")<.5f;keysUI.setVisible(live);keyHelp.setVisible(live);rootNote.setVisible(live);recordTake.setVisible(live);saveTake.setVisible(live);captureHelp.setVisible(live);takeLabel.setVisible(live);int keyboardHeight=live?64:0;''')
# Protect six readable rows even in compact mode; gain vertical space from padding
# and a smaller scope instead of shrinking text into illegibility.
change('std::max(195,int(h*.285))','std::max(236,int(h*.295))')
change('waveform=o.removeFromBottom(38).reduced(2,3);','waveform=o.removeFromBottom(25).reduced(2,2);')
change('withTrimmedTop(29).withTrimmedBottom(29)','withTrimmedTop(24).withTrimmedBottom(21)')
change('cell(b,e).reduced(5,2)','cell(b,e).reduced(4,1)')
change('cell(b,e).reduced(7,5).removeFromRight(12)','cell(b,e).reduced(6,2).removeFromRight(10)')
change('cell(b,5).withY(m.getBottom()+3).withHeight(22)','cell(b,5).withY(m.getBottom()+1).withHeight(16)')
change('std::max(216,int(h*.325))','std::max(210,int(h*.30))')
# Keep source controls legible in compact mode.
change('std::clamp(int(h*.16),112,155)','std::clamp(int(h*.14),104,138)')
# Insert compact two-row source controls (gain/pitch/beats and start/end).
anchor='for(size_t i=0;i<source.size();++i)source[i]->setBounds(s.removeFromLeft(s.getWidth()/int(source.size()-i)).reduced(2));'
assert s.count(anchor)==1
s=s.replace(anchor,'''auto upper=s.removeFromTop(s.getHeight()/2);for(int j:{0,1,4})if(j<int(source.size())){source[j]->setBounds(upper.removeFromLeft(upper.getWidth()/(j==0?3:j==1?2:1)).reduced(2,0));}for(int j:{2,3})if(j<int(source.size()))source[j]->setBounds(s.removeFromLeft(s.getWidth()/(4-j)).reduced(2,0));''')
# All five source controls switch to labeled horizontal sliders.
pattern=r'(for\(auto k:\{"gain","pitch","start","end","beats"\}\)addKnob\(source,id\(k,i\),String\(k\)\.toUpperCase\(\),[^;]+;)'
m=re.search(pattern,s);assert m
s=s[:m.start()]+m.group(0).replace(')addKnob(','){addKnob(')+'source.back()->useFader();}'+s[m.end():]
# Make routing state distinguish an absent connection from an inactive one.
start=s.index('routeStatus.setText(')
end=s.index(',dontSendNotification);',start)
s=s[:start]+'''float configured=0;for(auto k:{"resynth","texture","duck","event","audio","mod","condition"})configured=std::max(configured,p.v(blid(bar,a,b,k)));routeStatus.setText(configured<=.0001f?"NO CONNECTION / USE PATCH":!ready?"ENABLE BOTH ENGINES":p.liveBar.load()!=bar?"CONFIGURED / WAITING FOR PLAYBACK":level>.001f?"RESYNTH  "+String(Decibels::gainToDecibels(level),1)+" dB":p.v(blid(bar,a,b,"resynth"))>.001f?"RESYNTH / WAITING FOR GRAINS":"MODULATION / CONFIGURED"'''+s[end:]
# A curated, deterministic recipe library: sample-independent and pitch-safe.
change('routePreset{"PATCH"};','routePreset{"PATCH"},recipeButton{"RECIPES"};')
change("class Editor final:public AudioProcessorEditor,private Timer,public FileDragAndDropTarget{","class Editor final:public AudioProcessorEditor,private Timer,public FileDragAndDropTarget{\n friend struct StudioEditorTest;")
change(' void showRoutingHelp(){',''' void showRecipeMenu(){
  PopupMenu m;m.addSectionHeader("BAR "+String(bar+1)+" / TEXTURE RECIPES");
  m.addItem(1,"Slow glass / Phase + Spectra");
  m.addItem(2,"Flocking particles / Swarm");
  m.addItem(3,"Felt strings / Pulsar + Phase");
  m.addItem(4,"Cut-up memory / Mosaic");
  m.addItem(5,"Afterimage / Phase + Recursion");
  m.addItem(6,"Spectral drift / Spectra");
  m.addItem(7,"Dust and space / Swarm + Mosaic");
  m.addItem(8,"Long shadow / Pulsar + Spectra + Recursion");
  m.addSeparator();m.addItem(9,"About recipes...");
  int z=bar;bool formulaB=alt;Component::SafePointer<Editor> safe(this);
  m.showMenuAsync(PopupMenu::Options().withTargetComponent(&recipeButton),[safe,z,formulaB](int n){if(auto* self=safe.getComponent())self->applyStudioRecipe(z,formulaB,n);});
 }
 void applyStudioRecipe(int z,bool formulaB,int n){
  if(n==9){AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Texture recipes","Load one or more source files first. Recipes replace synthesis, mix and rhythmic settings in the selected bar only. They preserve sample files, source trim, pitch controls, and other bars. Both formulas share local engine settings. Existing connections in this bar are replaced; Undo restores the previous recipe and routing. These are starting points, not fixed sounds.");return;}
  if(n<1||n>8)return;
  struct Recipe{int mask;float length,scatter,overlap,activity;int routeFrom,routeTo;float resynth,texture,duck;};
  static const Recipe recipes[]={
   {17,.91f,.09f,.77f,.84f,0,4,.55f,.18f,0},
   {2,.82f,.73f,.68f,.91f,-1,-1,0,0,0},
   {5,.85f,.12f,.72f,.78f,0,2,.25f,0,0},
   {8,.55f,.27f,.44f,.83f,-1,-1,0,0,0},
   {33,.87f,.23f,.79f,.76f,0,5,.68f,.15f,0},
   {16,.96f,.17f,.82f,.88f,-1,-1,0,0,0},
   {10,.66f,.54f,.62f,.71f,1,3,0,.48f,.25f},
   {52,.94f,.21f,.81f,.73f,4,5,.48f,.22f,0}};
  const auto& r=recipes[n-1];RandomStep edits;
  auto put=[&](String key,float value){float old=p.v(key);if(std::abs(old-value)>1.e-6f)edits.push_back({key,old,value});};
  put(bid(z,formulaB?"alternate":"primary"),float(r.mask));
  int active=0;for(int e=0;e<6;++e)if(r.mask&(1<<e))++active;
  for(int e=0;e<6;++e){
   for(int d=0;d<6;++d)for(auto k:{"audio","event","mod","condition","resynth","texture","duck"}){
    float value=0;if(e==r.routeFrom&&d==r.routeTo){String t(k);if(t=="resynth")value=r.resynth;else if(t=="texture")value=r.texture;else if(t=="duck")value=r.duck;}put(blid(z,e,d,k),value);
   }
   if(!(r.mask&(1<<e)))continue;
   auto k=[&](String v){return beid(z,e,v);};
   for(int j=0;j<drift::P;++j)if(drift::randomAllowed(e,j)){
    float v=synthesisDefaults[e][j];if(j==0)v=r.length;else if(j==2)v=r.scatter;
    // Parameter four differs across engines; only apply overlap on actual overlap engines.
    if(j==4&&(e==0||e==5))v=r.overlap;if(j==1&&e==4)v=r.overlap;
    put(k(id("p",j)),v);
   }
   put(k("gain"),.7f/std::sqrt(float(active)));put(k("density"),r.activity);put(k("variation"),0);put(k("main"),1);put(k("mode"),0);put(k("division"),e==2?3:1);
   // Restore a usable source selection if the previous recipe was route-only.
   if(int(p.v(k("sources")))==0)put(k("sources"),255);
  }
  commitRandom(std::move(edits));if(z==bar){for(int e=0;e<6;++e)if(r.mask&(1<<e)){selected=e;break;}refreshEngine();refreshLink();}repaint();
 }
 void showRoutingHelp(){''')
change('addAndMakeVisible(routePreset);','addAndMakeVisible(routePreset);addAndMakeVisible(recipeButton);recipeButton.setTooltip("Curated texture recipes for the selected bar. Preserves pitch and source files; Undo restores the prior patch.");recipeButton.onClick=[this]{showRecipeMenu();};')
change('reseed.setBounds(tools.removeFromRight(91).reduced(2));','reseed.setBounds(tools.removeFromRight(91).reduced(2));recipeButton.setBounds(tools.removeFromRight(94).reduced(2));')
# Display human-readable percent on master and alternate chance after attachments.
change('chanceA=std::make_unique<AP::SliderAttachment>(p.state,bid(bar,"chance"),chance);','chanceA=std::make_unique<AP::SliderAttachment>(p.state,bid(bar,"chance"),chance);chance.textFromValueFunction=[](double v){return String(roundToInt(v*100))+"%";};chance.valueFromTextFunction=[](const String& t){return t.getDoubleValue()/100.;};chance.updateText();')
# Version and screenshot output names.
s=s.replace(' /  R10"',' /  R11"')
p.write_bytes(s.encode("utf-8"))
p=root/"CMakeLists.txt";s=p.read_text();s,n=re.subn(r'project\(DriftGranulist VERSION [0-9.]+', 'project(DriftGranulist VERSION 0.3.12',s,count=1);assert n==1;p.write_bytes(s.encode())
p=root/"Tests/editor_preview.cpp";s=p.read_text();s=re.sub(r'Granulist-R\d+-','Granulist-R11-',s)
# Test real editor geometry for keyboard and timeline at both supported sizes.
a='auto image=ed->createComponentSnapshot'
assert s.count(a)==1
s=s.replace(a,'''for(int i=0;i<ed->getNumChildComponents();++i){auto* c=ed->getChildComponent(i);if(auto* kb=dynamic_cast<MidiKeyboardComponent*>(c)){bool live=p->v("arrangement")<.5f;if(kb->isVisible()!=live)return false;if(live&&std::abs(kb->getKeyWidth()*29.f-kb->getWidth())>2.f)return false;}}auto image=ed->createComponentSnapshot''')
anchor='int main(int argc,char** argv){'
assert s.count(anchor)==1
s=s.replace(anchor,'''struct StudioEditorTest{
 static bool verify(Processor& p){
  p.set("arrangement",1);p.set("length",2);
  auto ed=std::make_unique<Editor>(p);
  auto key=beid(0,0,"p3");p.set(key,.63f);
  float pitch=p.v(key),other=p.v(bid(1,"primary")),oldMask=p.v(bid(0,"primary")),oldRoute=p.v(blid(0,0,1,"resynth"));
  auto oldPath=p.path(0);
  for(int n=1;n<=8;++n){ed->applyStudioRecipe(0,false,n);if(p.v(key)!=pitch||p.v(bid(1,"primary"))!=other||p.path(0)!=oldPath||p.v(bid(0,"primary"))==0)return false;ed->undoRedo(false);if(p.v(bid(0,"primary"))!=oldMask||p.v(blid(0,0,1,"resynth"))!=oldRoute||p.v(key)!=pitch)return false;}
  p.set(key,.5f);return true;
 }
};
int main(int argc,char** argv){''')
anchor='p->prepareToPlay(48000,512);p->set("arrangement",0);'
assert s.count(anchor)==1
s=s.replace(anchor,'if(!StudioEditorTest::verify(*p))return 16;std::cout<<"Eight recipes: pitch, file and other-bar preservation; undo passed.\\n";'+anchor)
p.write_bytes(s.encode())
print("R11 studio polish applied")
