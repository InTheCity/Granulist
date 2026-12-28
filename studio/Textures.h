#pragma once
// Included in studio after Sound and Grain. These readers run independently
// of the recipe engine and never consume its random sequence.
struct MosaicCloud {
 Grain piece[4];
 drift::RNG random;
 int nextPiece=0,wait=0,style=0;
 unsigned count=0;
 float depth=0,anchor=0,energy=0;
 float dryPower=0,wetPower=0,trim=.63f;
 void reset(){
  for(auto& g:piece)g.phase=1;
  wait=nextPiece=0;count=0;depth=energy=dryPower=wetPower=0;trim=.63f;
 }
 void launch(const Sound& s,float sr,float pitch,float centre,const float* p,bool boxed){
  // Visit non-adjacent quarters. Pick an onset or a coherent tone inside
  // that quarter so long, sustained samples don't collapse to one anchor.
  static constexpr int order[]={0,2,1,3,2,0,3,1};
  int step=int(count++%8);
  const float radius=std::max(.055f,.5f*clamp(p[Spray]));
  const float lo=boxed?p[Start]:std::max(p[Start],centre-radius);
  const float hi=boxed?p[End]:std::min(p[End],centre+radius);
  const float quarter=(hi-lo)*.25f;
  float left=std::min(hi,lo+order[step]*quarter),right=std::min(hi,left+quarter);
  float seed=left+quarter*(.2f+.6f*random.unit());
  anchor=drift::descriptorAnchor(s,drift::Slot{},seed,1,.5f,random,left,right,
                                 step%4==0||step%4==3?11:13);
  auto& g=piece[nextPiece];nextPiece=(nextPiece+1)%4;
  // The Rate and Size controls set the scale while the overlap stays bounded.
  float hop=clamp(.48f/clamp(p[Rate],1,80)+.00009f*clamp(p[Size],4,1000),.033f,.112f);
  wait=std::max(1,int(sr*hop));
  float duration=wait*(2.6f+.64f*random.unit());
  float oct=(step%2==0||style==0)?1.f:style==1?2.f:.5f;
  g.inc=pitch*s.rate/sr*oct*(random.unit()<clamp(p[Reverse])?-1.:1.);
  g.bank=drift::kernels().bank(g.inc);
  g.phase=0;g.step=1/duration;
  g.pan=(step%2?1:-1)*(.24f+.49f*clamp(p[Spread]));
  g.regionLo=lo*s.l.size();g.regionSpan=std::max(1.,double(hi-lo)*s.l.size());
  g.pos=anchor*s.l.size()-g.inc*duration*.5;
 }
 Stereo process(Stereo input,const Sound& s,float sr,float pitch,float pos,const float* p,bool boxed,float amount){
  if(depth<=0&&amount<=0)return input;
  depth+=clamp(amount-depth,-38.f/sr,38.f/sr);
  if(depth<=0){reset();return input;}
  if(--wait<=0)launch(s,sr,pitch,pos,p,boxed);
  Stereo pieces{};
  float power=0;
  for(auto& g:piece)if(g.phase<1){
   double xf=std::min(.005*s.rate,g.regionSpan*.14);
   auto z=s.loop(g.pos-g.regionLo,g.regionLo,g.regionSpan,xf,g.bank);
   float w=sine(g.phase*.5f);w*=w;
   pieces.l+=z.l*w*(1-g.pan);pieces.r+=z.r*w*(1+g.pan);
   power+=w*w;g.pos+=g.inc;g.phase+=g.step;
  }
  // Keep the attack until a window opens. Retain a bed of the original pad.
  float f=depth*clamp(power*2);
  float gain=.85f/std::sqrt(std::max(.6f,power));
  // Keep a quiet oscillator recipe from jumping in level when the recording
  // is much louder. Measure the signal before the shared voice envelope.
  float speed=12.f/sr;
  dryPower+=speed*(input.l*input.l+input.r*input.r-dryPower);
  wetPower+=speed*((pieces.l*pieces.l+pieces.r*pieces.r)*gain*gain-wetPower);
  trim+=speed*(clamp(std::sqrt((dryPower+1.e-10f)/(wetPower+1.e-9f)),.21f,1.42f)-trim);
  gain*=.91f*trim;
  float dry=sine(.25f*(1-.79f*f)),wet=sine(.25f*.84f*f)*gain;
  energy=std::max(energy*.999f,wet*(std::abs(pieces.l)+std::abs(pieces.r)));
  return input*dry+pieces*wet;
 }
};
