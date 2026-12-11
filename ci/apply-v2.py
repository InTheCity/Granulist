from pathlib import Path
root=Path('DriftGranulist')
src=root/'Source'
def edit(file,old,new):
 path=src/file
 s=path.read_text(encoding='utf8')
 assert s.count(old)==1,old
 path.write_text(s.replace(old,new),encoding='utf8')
def region(file,start,end,new):
 s=(src/file).read_text(encoding='utf8')
 i=s.index(start)
 edit(file,s[i:s.index(end,i)],new)
def plug(old,new):edit('Plugin.cpp',old,new)
def ui(old,new):edit('MonoEditor.h',old,new)
def rack(old,new):edit('Performance.h',old,new)
def spec(old,new):edit('SpectralMemory.h',old,new)
# Keep the ADSR running when a source is absent, without processing silent FFTs.
edit('MonoCloud.h','  bool returned=p.returnEnabled','''  if(!p.source.sample&&!lastSample&&!activeGrains()){
   pendingReturn=false; age+=1./sr;return {};
  }
  bool returned=p.returnEnabled''')
# Explicit complex arithmetic allows the compiler to vectorise butterfly pairs.
spec('C t=w*x[j+k+n/2],a=x[j+k];', '''auto z=x[j+k+n/2];
   C t(w.real()*z.real()-w.imag()*z.imag(),w.real()*z.imag()+w.imag()*z.real()),a=x[j+k];''')
spec('float ph=locked+diffusion*principal','float ph=diffusion==0?locked:locked+diffusion*principal')
spec('int nearest=0;for(int q=0;q<count;++q)', 'int nearest=0;if(cross||c.morphActivity>.0001f)for(int q=0;q<count;++q)')
spec('float near=(c.scratch','float near=blur==0?0:(c.scratch')
spec('int j=k+int(std::lround(peak*(ratio-1.f)))','int j=k+(ratio==1.f?0:int(std::lround(peak*(ratio-1.f))))')
# Avoid repeated FFT analysis of a locked spectrum in the dedicated freeze bus.
spec('  for(int i=0;i<F;++i)c.work[i]=C(c.input', '''  const bool lockedFrame=holdOnly && c.held && feed && memory>=.995f && !cross;
  if(!lockedFrame){
  for(int i=0;i<F;++i)c.work[i]=C(c.input''')
spec('  fft(c.work,false);','  fft(c.work,false);\n  }')
spec('for(auto& v:c.input)frameEnergy+=','if(!lockedFrame&&memory>=.995f)for(auto& v:c.input)frameEnergy+=')
spec('for(int k=0;k<K;++k){float m=std::abs(c.work[k]),a=', '''for(int k=0;k<K;++k){
   if(lockedFrame){c.phase[k]=principal(c.phase[k]+c.freq[k]*ratio);c.scratch[k]=c.mag[k];continue;}
   float m=std::abs(c.work[k]),a=''')
spec(' void prepare(double sr){rate=sr;', ' bool holdOnly=false;\n void prepare(double sr){rate=sr;')
rack('freeze.prepare(sr);octave.prepare(sr);','freeze.prepare(sr);freeze.holdOnly=true;octave.prepare(sr);')
rack(' int count()const{',''' int grains()const{
  int n=0;for(const auto& v:voices)n+=v.a.activeGrains()+v.b.activeGrains()+v.ea.activeGrains()+v.eb.activeGrains();
  return n;
 }
 const MonoCloud& front(int slot)const{
  auto* top=&voices.front();
  for(const auto& v:voices)if(v.order>top->order)top=&v;
  return slot==0?top->a:slot==1?top->b:slot==2?top->ea:top->eb;
 }
 void resume(MonoCloud& a,MonoCloud& b,MonoCloud& ea,MonoCloud& eb){
  a.reset();b.reset();ea.reset();eb.reset();
  a.inheritPerformance(front(0));b.inheritPerformance(front(1));
  ea.inheritPerformance(front(2));eb.inheritPerformance(front(3));
 }
 int count()const{''')
plug('  const float voiceStep=', '''  if(!poly&&polyMix>=1.f)quartet->resume(mono,mono2,exploreCloud,exploreCloud2);
  const float voiceStep=''')
plug('auto out=mono.process(c);','const bool shadow=poly&&polyMix>=1.f;auto out=shadow?drift::Stereo{}:mono.process(c);')
plug('auto other=mono2.process(c2);','auto other=shadow?drift::Stereo{}:mono2.process(c2);')
plug('auto a=exploreCloud.process(e1),b=exploreCloud2.process(e2);','auto a=shadow?drift::Stereo{}:exploreCloud.process(e1),b=shadow?drift::Stereo{}:exploreCloud2.process(e2);')
plug('liveGrains.store(mono.activeGrains()', 'liveGrains.store(poly?quartet->grains():mono.activeGrains()')
plug('if(sample)(slot==0?mono:', 'if(sample)(poly?quartet->front(slot):slot==0?mono:')
plug('liveLength.store(mono.actualLength());liveRate.store(mono.actualRate());','liveLength.store((poly?quartet->front(0):mono).actualLength());liveRate.store((poly?quartet->front(0):mono).actualRate());')
# Avoid full-window redraw of keys, lamps and rotors on each timer tick.
ui('nullptr);repaint();rec.setButtonText','nullptr);repaint(grainGraph);repaint(morphGuide);repaint(exploreGuide);rec.setButtonText')
# Editor V2. Preserve the narrow embedded SlotView geometry used in compact hosts.
region('Plugin.cpp','    static void rail(', '    static void screen(','''    static void rail(Graphics& g,Rectangle<float> r){
        g.fillAll(Colour(0xff0d1114));
        g.setGradientFill(ColourGradient(Colour(0xff30363a),0,0,Colour(0xff181d21),0,60,false));
        g.fillRect(r.removeFromTop(60));
    }
    static void well(Graphics& g,Rectangle<float> r,float radius=3){
        const float edge=std::min(3.f,radius);
        ColourGradient plate(Colour(0xff30363a),0,r.getY(),Colour(0xff1d2226),0,r.getBottom(),false);
        plate.addColour(.22,Colour(0xff282f33));
        g.setGradientFill(plate);g.fillRoundedRectangle(r,edge);
        g.setColour(Colour(0xff111619));g.drawRoundedRectangle(r.reduced(.5f),edge,1);
        g.setColour(Colours::white.withAlpha(.16f));g.drawLine(r.getX()+2,r.getY()+1,r.getRight()-2,r.getY()+1,.85f);
    }
    static Font type(float height,bool bold=false){
        return Font(FontOptions(height,bold?Font::bold:Font::plain)).withExtraKerningFactor(bold?.045f:.012f);
    }
    Font getLabelFont(Label& label)override{
        if(dynamic_cast<Slider*>(label.getParentComponent()))return type(13.f,true);
        return label.getFont();
    }
''')
plug('0xff061217','0xff080d11')
plug('0xff102a32','0xff101a20')
plug('0xff0b1c23','0xff0c1419')
region('Plugin.cpp','   // Match the Dynamics action-label',' void drawLinearSlider','''   if(name=="LOAD")name="LOAD";
   if(name=="REC AUDIO")name="REC";
   if(name=="X")name=String::charToString(0x00d7);
   auto bounds=b.getLocalBounds().reduced(3,1);
   if(name=="REC"||name=="STOP"){
    g.setColour(Colour(0xffff785f));g.fillEllipse(float(bounds.getCentreX()-24),float(bounds.getCentreY()-3),6,6);
    bounds.removeFromLeft(10);
   }
   g.setColour((b.getToggleState()?teal:text).withAlpha(b.isEnabled()?1.f:.4f));
   g.setFont(type(name.length()==1?15.f:11.8f,true));
   g.drawFittedText(name,bounds,Justification::centred,1,.8f);
 }
''')
region('Plugin.cpp','  const auto thumb=Rectangle<float>(9.f','    static const Image& machinedRotor()', '''  auto thumb=Rectangle<float>(12.f,13.f).withCentre(Point<float>(v,cy));
  g.setColour(Colours::black.withAlpha(.72f));g.fillRoundedRectangle(thumb.expanded(1).translated(0,1),2);
  ColourGradient cap(Colour(0xff929da1),0,cy-6,Colour(0xff30383e),0,cy+6,false);
  cap.addColour(.23,Colour(0xff59646c));cap.addColour(.65,Colour(0xff40474d));
  g.setGradientFill(cap);g.fillRoundedRectangle(thumb,2);
  g.setColour(Colour(0xff14181c));g.fillRect(v-1.6f,cy-5,3.2f,10.f);
  g.setColour(accent);g.fillRect(v-.7f,cy-4.6f,1.4f,9.2f);
 }
''')
plug('const float size=float(std::min(w,h)),r=size*.337f','const float size=float(std::min(w,h)),r=size*.345f')
plug('const float a=r*.43f,b=r*.85f,th=std::max(1.f,r*.048f);','''const float a=r*.38f,b=r*.90f,th=std::max(1.1f,r*.059f);
        auto rim=faceRect.reduced(r*.18f);
        ColourGradient face(Colour(0xff596166),cx-r*.3f,cy-r,Colour(0xff1a1e22),cx+r*.5f,cy+r,false);
        face.addColour(.38,Colour(0xff383f45));
        face.addColour(.83,Colour(0xff22282d));g.setGradientFill(face);g.fillEllipse(rim);
        g.setColour(Colours::white.withAlpha(.105f));g.drawEllipse(rim.reduced(.5f),.9f);
        for(int i=0;i<5;++i){
         g.setColour(accent.withMultipliedAlpha(.075f));g.fillEllipse(Rectangle<float>(float(i+3)*small,float(i+3)*small).withCentre({cx+dx*rr,cy+dy*rr}));
        }''')
plug('label.setFont(Font(FontOptions(12.f)))','label.setFont(GranulistLook::type(12.4f,true))')
plug('label.setFont(Font(FontOptions(11.f)))','label.setFont(GranulistLook::type(12.4f))')
plug('label.setColour(Label::textColourId,Colour(0xffb3c2c5))','label.setColour(Label::textColourId,Colour(0xffdae0e1))')
plug('placeTitle(r.removeFromTop(20),true)','placeTitle(r.removeFromTop(17),true)')
plug('return getLocalBounds().reduced(8).withTrimmedTop(32).withTrimmedBottom(66);','''if(getWidth()<780)return getLocalBounds().reduced(8).withTrimmedTop(32).withTrimmedBottom(66);
  return getLocalBounds().reduced(8).withTrimmedLeft(182).withTrimmedTop(18).withTrimmedBottom(20);''')
plug('auto b=r.removeFromBottom(24);clearButton', '''if(getWidth()>=780){
   auto side=r.removeFromLeft(171).reduced(3,1);
   auto buttons=side.removeFromBottom(26);
   clearButton.setBounds(buttons.removeFromRight(23));
   loadButton.setBounds(buttons.removeFromLeft(54));resetTrim.setBounds(buttons);
   editButton.setVisible(false);
   auto gainRow=side.removeFromBottom(24);
   volumeLabel.setText("VOL",dontSendNotification);
   volumeLabel.setBounds(gainRow.removeFromLeft(32));mixGain.setBounds(gainRow);
   return;
  }
  volumeLabel.setText("VOLUME",dontSendNotification);
  auto b=r.removeFromBottom(24);clearButton''')
region('Plugin.cpp','g.setColour(Colour(0xffb3c2c5));g.setFont(Font(FontOptions(11.f)));g.drawText(index==0?', 'auto wave=waveBounds();GranulistLook::screen', '''auto tint=Colour(index==0?0xff8be4e9:0xffffb646);
  if(getWidth()>=780){
   g.setColour(tint);g.fillRect(2,4,3,getHeight()-8);
   g.setFont(GranulistLook::type(26.f,true));g.drawText(index?"B":"A",14,7,29,29,Justification::centredLeft);
   g.setFont(GranulistLook::type(12.f,true));g.drawText(index?"MORPH":"PRIMARY",44,9,130,24,Justification::centredLeft);
   g.setColour(Colour(0xffdee3e6));g.setFont(GranulistLook::type(14));
   g.drawFittedText(name.isEmpty()?"No sample":File(name).getFileNameWithoutExtension(),14,37,158,getHeight()-98,Justification::centredLeft,2,.8f);
  }
  ''')
plug('g.drawText(hover?"Release to load":missing?', '''g.setColour(tint.withAlpha(.18f));
   for(int k=0;k<80;++k){
    int px=wave.getX()+wave.getWidth()*k/80;
    if(std::abs(px-wave.getCentreX())>124)
     g.drawVerticalLine(px,float(wave.getCentreY()-(k%5==0?4:1)),float(wave.getCentreY()+(k%5==0?4:1)));
   }
   g.setColour(missing?GranulistLook::brass:tint);
   g.drawText(hover?"Release to load":missing?''')
plug('index==1?"Drop optional morph sample here":"Drop audio to begin"','index==1?"Drop a second sample to morph":"Drop a sample here"')
# Layout and typography
ui('source.pollExplore();','repaint(voicePanel.reduced(9).removeFromTop(75));source.pollExplore();')
ui('setSize(1200,1144)','setSize(1240,1080)')
ui('auto r=getLocalBounds().reduced(14);auto header=r.removeFromTop(44);','auto r=getLocalBounds().reduced(12);auto header=r.removeFromTop(42);')
ui('takeMeter.setBounds(header.removeFromRight(190)', 'takeMeter.setBounds(header.removeFromRight(std::clamp(getWidth()-800,100,190))')
ui('r.removeFromTop(5);\n  keysUI','r.removeFromTop(10);\n  keysUI')
ui('const int bridgeHeight=50','const int bridgeHeight=46')
ui('intensityPanel=r.removeFromTop(110);auto fxr=intensityPanel.reduced(10,5);fxr.removeFromTop(18);','''intensityPanel=r.removeFromBottom(112);auto fxr=intensityPanel.reduced(9,5);fxr.removeFromLeft(104);''')
ui('auto fxArea=intensityPanel.reduced(12,5).withTrimmedTop(18);','auto fxArea=intensityPanel.reduced(9,5).withTrimmedLeft(104);')
ui('reduced(4,1));r.removeFromTop(8);\n  auto fxArea','reduced(4,1));r.removeFromBottom(8);\n  auto fxArea')
ui('auto v=voicePanel.reduced(10);v.removeFromTop(24);','auto v=voicePanel.reduced(10);v.removeFromTop(82);')
ui('std::max(55,int(c.getHeight()*.24f))','std::max(58,int(c.getHeight()*.22f))')
ui('c.getHeight()-91','c.getHeight()-105')
ui('std::clamp(int(c.getHeight()*.50f),90,std::max(90','std::clamp(int(c.getHeight()*.54f),82,std::max(82')
ui('for(int i=0;i<8;++i){add(intensity,id("intensity",i),engineNames[i]);}', '''const uint32 colours[]={0xff87d9df,0xff90bac7,0xff77c6d2,0xffffb646,0xffc49af7,0xff82cabb,0xffed9c80,0xff94a7e3};
  for(int i=0;i<8;++i){add(intensity,id("intensity",i),engineNames[i]);intensity[i]->s.setColour(Slider::rotarySliderFillColourId,Colour(colours[i]));}''')
ui('add(amp,kv.first,kv.second,true);','''add(amp,kv.first,kv.second,true);
  for(int j=0;j<4;++j)amp[j]->s.setColour(Slider::trackColourId,GranulistLook::brass);''')
ui('std::clamp(getWidth()-800,100,190)','std::clamp(getWidth()-760,140,190)')
ui('header.removeFromRight(100).reduced(2,8));takeMeter','header.removeFromRight(76).reduced(2,8));takeMeter')
region('MonoEditor.h','  // Same orange five-bar','  // The bridge is', '''  using Look=GranulistLook;
  // A printed granular signal mark beside a tightly spaced logotype.
  for(int i=0;i<13;++i){
   const int extent[]={0,1,2,3,2,1,1,2,3,4,3,1,0};
   for(int j=-extent[i];j<=extent[i];++j){
    g.setColour(Look::orange.withAlpha(1.f-.11f*std::abs(j)));
    g.fillRect(17+i*3,29+j*4,2,3);
   }
  }
  g.setColour(Look::text);
  g.setFont(Font(FontOptions(27.f,Font::bold)).withExtraKerningFactor(-.035f));
  g.drawText("Granulist",69,5,118,31,Justification::centredLeft);
  g.setColour(Look::orange);g.drawText("2",180,5,26,31,Justification::centredLeft);
  g.setFont(Look::type(10.5f,true));g.setColour(Look::fine);
  g.drawText("D R I F T S I G N A L",71,35,145,16,Justification::centredLeft);
  for(auto q:{wavePanel,corePanel,voicePanel,intensityPanel})Look::well(g,q.toFloat(),3);
  auto caption=[&](String title,Rectangle<int> bounds,Colour accent){
   g.setColour(accent);g.fillRect(bounds.getX(),bounds.getCentreY()-5,3,10);
   g.setColour(Look::text);g.setFont(Look::type(12.5f,true));
   g.drawFittedText(title,bounds.withTrimmedLeft(10),Justification::centredLeft,1);
  };
  caption("SOURCES",wavePanel.reduced(12).removeFromTop(23),Look::teal);
  auto strip=intensityPanel.reduced(10,5);
  auto legend=strip.removeFromLeft(102);
  const bool space=rackButton.getToggleState();
  caption(space?"SPACE":"TEXTURES",legend.withTrimmedTop(6).removeFromTop(19),space?Colour(0xffc49af7):Look::brass);
  // Thin printed wave contours in the end plate.
  for(int k=0;k<9;++k){
   Path trace;
   for(int i=0;i<82;++i){
    float t=i/81.f,xx=legend.getX()+i+3.f;
    float yy=legend.getCentreY()+k*3.f-5.f+std::sin(t*10.f+.27f*k)*std::sin(t*3.14159f)*12.f;
    if(i)trace.lineTo(xx,yy);else trace.startNewSubPath(xx,yy);
   }
   g.setColour((space?Colour(0xffc49af7):Look::brass).withAlpha(.27f+.045f*k));
   g.strokePath(trace,PathStrokeType(.85f));
  }
  for(int i=0;i<(space?3:8);++i){
   int x=strip.getX()+i*strip.getWidth()/(space?3:8);
   g.setColour(Colour(0xff151a1d));g.drawVerticalLine(x,strip.getY()+5,strip.getBottom()-5);
   g.setColour(Colours::white.withAlpha(.08f));g.drawVerticalLine(x+1,strip.getY()+5,strip.getBottom()-5);
  }
  auto v=voicePanel.reduced(12);
  caption("AMPLITUDE",v.removeFromTop(20),Look::brass);
  auto env=v.removeFromTop(54).toFloat();Look::screen(g,env);
  env.reduce(8,7);
  float A=std::sqrt(p.v("ampAttack")),D=std::sqrt(p.v("ampDecay")),R=std::sqrt(p.v("ampRelease")),S=p.v("ampSustain");
  float unit=env.getWidth()/(A+D+R+1.5f);
  float xs[]={env.getX(),env.getX()+unit*(A+.12f),env.getX()+unit*(A+D+.24f),env.getRight()-unit*(R+.12f),env.getRight()};
  float ys[]={env.getBottom(),env.getY(),env.getBottom()-S*env.getHeight(),env.getBottom()-S*env.getHeight(),env.getBottom()};
  Path curve;curve.startNewSubPath(xs[0],ys[0]);
  for(int i=1;i<5;++i)curve.lineTo(xs[i],ys[i]);
  g.setGradientFill(ColourGradient(Look::brass.withAlpha(.3f),0,env.getY(),Look::brass.withAlpha(.015f),0,env.getBottom(),false));g.fillPath(curve);
  g.setColour(Look::brass);g.strokePath(curve,PathStrokeType(1.4f));
  for(int i=1;i<4;++i)g.fillEllipse(xs[i]-2,ys[i]-2,4,4);
''')
region('MonoEditor.h','  auto guide=morphGuide','  g.setColour(GranulistLook::fine.withAlpha(.13f))','''  auto guide=morphGuide.reduced(6,1);
  auto readout=guide.removeFromTop(19);
  g.setFont(Look::type(11.5f,true));g.setColour(dual?Look::text:neutral);
  g.drawText(dual?"DRAG BETWEEN SOURCES":"LOAD B TO MORPH",readout,Justification::centred);
  auto bar=guide.toFloat().reduced(24,7);
  float mix=dual?drift::clamp(p.liveMorph.load()):0.f;
  g.setGradientFill(ColourGradient(blue.withAlpha(dual?.85f:.22f),bar.getX(),0,amber.withAlpha(dual?.85f:.22f),bar.getRight(),0,false));
  g.fillRoundedRectangle(bar,2);
  g.setColour(blue);g.drawText("A",guide,Justification::centredLeft);
  g.setColour(amber);g.drawText("B",guide,Justification::centredRight);
  if(dual){g.setColour(Look::text);g.fillRoundedRectangle(bar.getX()+mix*bar.getWidth()-2,bar.getCentreY()-6,4,12,1);}
''')
ui('g.setColour(Colour(0xffb3c2c5));g.drawText("GRAIN OVERLAP"', 'g.setFont(Look::type(12.f,true));g.setColour(Look::teal);g.drawText("GRAIN OVERLAP"')
ui('g.setColour(Colour(i%2==0?0xff8be4e9:0xffffb646).withAlpha(.85f));g.strokePath(path,PathStrokeType(1.1f));','''auto hue=Colour(i%2==0?0xff8be4e9:0xffffb646);
   g.setGradientFill(ColourGradient(hue.withAlpha(.18f),0,graph.getY(),hue.withAlpha(.015f),0,graph.getBottom(),false));g.fillPath(path);
   g.setColour(hue.withAlpha(.91f));g.strokePath(path,PathStrokeType(1.25f));''')
edit('../CMakeLists.txt','VERSION 1.3.0','VERSION 2.0.0')
edit('../README.txt','DRIFT GRANULIST V1.3.0','DRIFT GRANULIST V2.0.0')
t=root/'Tests/editor_preview.cpp'
t.write_text(t.read_text(encoding='utf8').replace("Granulist-V1.3.0","Granulist-V2.0.0").replace("Granulist-V1.2.4","Granulist-V2.0.0"),encoding='utf8')
# Keep fader labels close to their tracks. Reserve full source height at 1100 px.
ui('amp[i++]->setBounds(row.removeFromLeft(row.getWidth()/(2-j)).reduced(3,3))','amp[i++]->setBounds(row.removeFromLeft(row.getWidth()/(2-j)).reduced(4,3).withSizeKeepingCentre(std::max(1,(voicePanel.getWidth()-20)/2-10),std::min(52,row.getHeight()-6)))')
ui('Look::type(10.5f,true)','Look::type(11.f,true)')
plug('GranulistLook::type(12.4f))','GranulistLook::type(13.2f))')
plug('label.setFont(GranulistLook::type(12.4f,true))','label.setFont(GranulistLook::type(12.8f,true))')
plug('auto label=r.removeFromRight(104);','auto label=r.removeFromRight(std::min(96,r.getWidth()-42));')
