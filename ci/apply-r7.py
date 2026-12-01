from pathlib import Path
root=Path('DriftGranulist')
p=root/'Source/Plugin.cpp'
s=p.read_text(encoding='utf-8')
def change(a,b):
 global s
 assert s.count(a)==1, (a,s.count(a))
 s=s.replace(a,b)
change('class Timeline final:public Component{','class Timeline final:public Component,public SettableTooltipClient{')
change('Timeline(Processor& pr):p(pr){}','Timeline(Processor& pr):p(pr){setTooltip("Click any cell to toggle its engine on/off. Right-click or Shift-click to select without changing it. Click a bar number to select the bar.");}')
change('if(ev.x>=cell(b,e).getRight()-23||ev.mods.isAltDown())','if(!ev.mods.isPopupMenu()&&!ev.mods.isShiftDown())')
change('SELECT CELL TO EDIT  /  CLICK RIGHT EDGE TO ENABLE','CLICK CELL: ON/OFF  /  SHIFT-CLICK: EDIT')
change('TextButton engineOn{"ENGINE ON"};','TextButton engineOn{"ENGINE ON"}, randomParams{"RANDOMIZE"}, routeHelp{"? HELP"}; std::array<float,drift::P> randomPrevious{}; int randomBar=-1,randomEngine=-1;')
change(' void refreshLink(){',''' void showRandomMenu(){
  PopupMenu menu;menu.addSectionHeader("BAR "+String(bar+1)+" / "+engineNames[selected]);menu.addItem(1,"Subtle variation (keep pitch)");menu.addItem(2,"New texture (keep pitch)");menu.addItem(3,"Full synthesis randomization");menu.addSeparator();menu.addItem(4,"Reset synthesis defaults");menu.addItem(5,"Undo last randomization",randomBar==bar&&randomEngine==selected);
  const int b=bar,e=selected; Component::SafePointer<Editor> safe(this);
  menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&randomParams),[safe,b,e](int result){if(auto* self=safe.getComponent())self->applyRandom(b,e,result);});
 }
 void applyRandom(int b,int e,int action){
  if(action<1||action>5)return;auto& rng=Random::getSystemRandom();
  if(action==5){if(randomBar!=b||randomEngine!=e)return;for(int j=0;j<drift::P;++j)p.set(beid(b,e,id("p",j)),randomPrevious[j]);randomBar=randomEngine=-1;return;}
  randomBar=b;randomEngine=e;for(int j=0;j<drift::P;++j){auto key=beid(b,e,id("p",j));float old=p.v(key);randomPrevious[j]=old;float v=old;
   if(action==4)v=synthesisDefaults[e][j];else if(j!=3||action==3){float u=rng.nextFloat();if(action==1)v=old+(u-.5f)*.30f;else if(action==2)v=.15f+.70f*u;else v=u;}
   p.set(key,std::clamp(v,0.f,1.f));}
 }
 void showRoutingHelp(){
  AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Routing / how it works",
   "Each bar has its own connections. Rows are SENDERS, columns are RECEIVERS. Select a square or use the FROM and TO menus. Both engines must be enabled in the playing formula.\\n\\n"
   "AUDIO: feeds the sender's processed sound into the receiver as additional grain material. To process only the sender, deselect all INPUTS on the receiving engine. MAIN controls whether an engine is also heard directly.\\n\\n"
   "EVENT: probability that a grain trigger from the sender triggers the receiver.\\n"
   "MOD: uses the sender's signal level to influence the receiver's synthesis pitch.\\n"
   "CONDITION: receiver produces new grains only while the sender exceeds a signal threshold. Zero disables this condition.\\n\\n"
   "Example: enable A and E in one bar. Load a sample into A, choose A to E, raise AUDIO, clear E's INPUTS and turn A's MAIN off if you only want to hear E.\\n\\n"
   "Self-routing audio is supported only by F / Recursion. Other links can also affect their own engine. Formula A and B share the same bar parameters and routing.");
 }
 void refreshLink(){''')
change('for(auto k:{"audio","event","mod","condition"})addKnob(link,blid(bar,a,b,k),String(k).toUpperCase(),accents[a]);resized();','''const char* labels[]={"AUDIO FEED","EVENT CHANCE","PITCH MOD","LEVEL GATE"};const char* desc[]={"Feed sender audio into receiver as grain material. 0 = no audio feed. Self audio only works for F.","Chance that a sender trigger starts a receiver event. 0 = no extra triggers.","Sender signal level influences receiver synthesis pitch. 0 = no modulation.","Require sender signal level above threshold before receiver can emit new grains. 0 = no condition."};int i=0;for(auto k:{"audio","event","mod","condition"}){addKnob(link,blid(bar,a,b,k),labels[i],accents[a]);link.back()->s.setTooltip(desc[i]);++i;}link[0]->setEnabled(a!=b||a==5);resized();''')
change('addAndMakeVisible(engineOn);','''addAndMakeVisible(engineOn);addAndMakeVisible(randomParams);addAndMakeVisible(routeHelp);randomParams.setTooltip("Randomize synthesis parameters for this engine and bar only. Includes pitch-preserving options, reset and undo. Sources, mix, timing and routing stay unchanged.");randomParams.onClick=[this]{showRandomMenu();};routeHelp.setTooltip("Open step-by-step routing instructions");routeHelp.onClick=[this]{showRoutingHelp();};''')
change('combo(from,engineNames);combo(to,engineNames);','''StringArray senders,receivers;for(auto n:engineNames){senders.add("FROM "+n);receivers.add("TO "+n);}combo(from,senders);combo(to,receivers);from.setTooltip("Sender: engine supplying audio, triggers or modulation");to.setTooltip("Receiver: engine being affected");''')
change('sy.removeFromTop(19);pe.removeFromTop(19);','randomParams.setBounds(sy.removeFromTop(19).removeFromRight(122).reduced(1));pe.removeFromTop(19);')
change('linkLabel.setBounds(lh.removeFromLeft(125));','routeHelp.setBounds(lh.removeFromRight(65).reduced(2));linkLabel.setBounds(lh.removeFromLeft(125));')
change(' /  R6"',' /  R7"')
p.write_text(s,encoding='utf-8')
p=root/'CMakeLists.txt';s=p.read_text();assert 'VERSION 0.3.7' in s;p.write_text(s.replace('VERSION 0.3.7','VERSION 0.3.8'))
p=root/'Tests/editor_preview.cpp';p.write_text(p.read_text().replace('Granulist-R6-','Granulist-R7-'))
print('R7 UI patch applied')
