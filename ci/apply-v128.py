"""Apply waveform improvements after the verified V1.2.7 editor."""
from pathlib import Path

root = Path("DriftGranulist")
def edit(file, old, new):
    path = root / file
    data = path.read_text(encoding="utf8")
    assert data.count(old) == 1, (file,old[:48])
    path.write_text(data.replace(old,new),encoding="utf8")

dsp = 'Source/GranulistDSP.h'
cpp = 'Source/Plugin.cpp'
edit(dsp,' SampleStamp use;', ''' SampleStamp use;
 // Built during the existing offline scan. No audio reads on repaint.
 std::array<float,4096> displayPeaks{};
 float displayPeak(int column, int width) const {
  const size_t n = displayPeaks.size();
  const auto first = size_t(column)*n/width;
  const auto last = std::max(first+1, size_t(column+1)*n/width);
  return *std::max_element(displayPeaks.begin()+first,displayPeaks.begin()+last);
 }''')
edit(dsp,'void analyse(){const int n=', 'void analyse(){displayPeaks.fill(0);const int n=')
edit(dsp,'energyL+=l[i]*l[i];','''
    auto& peak = displayPeaks[i*displayPeaks.size()/l.size()];
    peak = std::max(peak,std::max(std::abs(l[i]),std::abs(right)));
    energyL+=l[i]*l[i];''')
edit(cpp,'std::array<float,1024> peaks{};', 'bool fineTrim=false;')
def line(prefix, replacement):
    old, = [s for s in (root/cpp).read_text(encoding="utf8").splitlines() if s.startswith(prefix)]
    edit(cpp,old,replacement)
line(' void updatePeaks(',''' void updatePeaks(const std::shared_ptr<const drift::Sample>& s){
  if(s && s==cached.lock())return;
  cached=s;
  waveformCache=Image();
 }''')
line('  auto heightAt=', '''  auto heightAt=[&](int x){
   return std::min(1.f,s->displayPeak(x,wave.getWidth()))*wave.getHeight()*.43f;
  };''')
edit(cpp,'dragLo=a;dragHi=b;dragOrigin=q;', 'dragLo=a;dragHi=b;dragOrigin=q;fineTrim=e.mods.isShiftDown();')
edit(cpp,'if(hit!=drift::RegionHit::Left&&hit!=drift::RegionHit::Right)dragOrigin=', 'if(!fineTrim&&hit!=drift::RegionHit::Left&&hit!=drift::RegionHit::Right)dragOrigin=')
edit(cpp,'if(drag>=11){float d=x-dragOrigin;', 'if(drag>=11){float d=(x-dragOrigin)*(fineTrim?.1f:1.f);')
edit(cpp,'  // Grain marks follow', '''  // Actual window spans in file time, including trim and extraction bounds.
  if(getWidth()>=790){
   Graphics::ScopedSaveState state(g);
   g.setFont(Font(FontOptions(11.f,Font::bold)));
   int right=getWidth()-90;
   const double seconds=double(s->l.size())/s->rate;
   auto span=[&](String label,Colour colour,auto window,float lo,float hi){
    const double duration=(window.hi-window.lo)*(hi-lo)*seconds;
    auto value=duration<1.?String(duration*1000.,1)+" ms":String(duration,3)+" s";
    g.setColour(colour);
    g.drawText(label+"  "+value,right-148,4,144,15,Justification::centredRight);
    right-=150;
   };
   if(exploring || p.liveExplore.load()>.001f)
    span("EXPLORE",Colour(0xffc49af7),drift::liveRegion(p.v("explorePosition"),p.v("exploreWidth")),a,b);
   if(active&&showTarget)
    span(returnOn()?"DEST":"WINDOW",Colour(returnOn()?0xffff777b:0xff8be4e9),targetWindow(),rlo,rhi);
   if(returnOn())span("START",Colour(0xff50ef86),returnWindow(),rlo,rhi);
  }
  // Grain marks follow''')
edit(cpp,'g.drawFittedText("TRIM  "+String(a*','g.drawFittedText(String(drag>=11&&fineTrim?"FINE  1/10   ":"TRIM  ")+String(a*')
edit('CMakeLists.txt','VERSION 1.2.7','VERSION 1.2.8')
edit('Source/MonoEditor.h','DRIFTSIGNAL   /   1.2.7','DRIFTSIGNAL   /   1.2.8')
edit('README.txt','DRIFT GRANULIST V1.2.7','DRIFT GRANULIST V1.2.8')
edit('README.txt','Hover instruction popups removed. All controls and sound processing unchanged.',
     'Shift-drag the trim lane for 10x finer movement. The sample header shows window durations and pointer time. Right-click Explore remains available.')
edit(cpp,'  // Grain marks follow','''  // A time probe in the header leaves the waveform and mouse routing clear.
  const auto probe=getMouseXYRelative();
  if(isMouseOver() && wave.contains(probe) && getWidth()>=960){
   Graphics::ScopedSaveState state(g);
   const double t=double(probe.x-wave.getX())/wave.getWidth()*s->l.size()/s->rate;
   g.setColour(sourceColour.withAlpha(.55f));
   g.drawVerticalLine(probe.x,float(wave.getY()),float(wave.getBottom()));
   g.setColour(sourceColour);
   g.setFont(Font(FontOptions(11.f,Font::bold)));
   g.drawText("AT  "+String(t,3)+" s",205,4,122,15,Justification::centredLeft);
  }
  // Grain marks follow''')
