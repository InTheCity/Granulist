#pragma once
// An optional second oscillator bank. Reuse the tuned phases of the primary
// oscillator so key tracking, pitch bend, glide and octave stay in agreement.
struct PadVoice {
 float amount[3]{},target[3]{},outer[2]{},outerRatio[2]{1,1};
 float lfo=0,mod=0,mod2=0,travel=0,brightness=0,shape=0,motion=0,width=0,body=0;
 float wanted[5]{},harmonics[10]{},levels[10]{},filterL=0,filterR=0;
 float ease=0,slew=0;
 bool ready=false,running=false;
 void control(const Frame& frame,const float* g,const float* p,const PadOscillator& pad,float sr,const float* local){
  int id=local?int(local[LocalVoice]):0;
  int model=id==0?int(g[VoiceModel]):id<=4?id-1:0;
  if(!model&&!running)return;
  for(int i=0;i<3;i++)target[i]=model==i+1?clamp((id?local[LocalBlend]:g[VoiceDepth])):0;
  wanted[0]=(id?local[LocalTone]:g[VoiceColour]);wanted[1]=(id?local[LocalShape]:g[VoiceShape]);wanted[2]=(id?local[LocalMotion]:g[VoiceDrift]);
  wanted[3]=(id?local[LocalWidth]:g[VoiceWidth]);wanted[4]=g[VoiceBody];
  ease=1-std::exp(-1/(.021f*sr));slew=1-std::exp(-1/(.012f*sr));
  if(!ready){
   lfo=pad.driftPhase;outer[0]=frac(pad.phase[0]+.19f);outer[1]=frac(pad.phase[1]+.37f);
   brightness=wanted[0];shape=wanted[1];motion=wanted[2];width=wanted[3];body=wanted[4];
   ready=true;
  }
  running=true;
  lfo=frac(lfo+32*g[VoiceRate]/sr);
  float a=sine(lfo),b=sine(2*lfo+.17f);
  travel=.68f*a+.32f*b;
  float detune=(4.f+.53f*p[Unison])+motion*(4+3*a);
  outerRatio[0]=ratio(-.01f*detune);
  outerRatio[1]=ratio(.01f*(detune+motion*1.7f*b));
  if(model==2||amount[1]>.0001f){
   // Follow the recording's partial strengths, with an independent
   // moving formant and a fallback spectrum for weakly pitched frames.
   float peak=.0001f;
   for(int i=0;i<10;i++)peak=std::max(peak,frame.harm[i]);
   float centre=1+7*shape+motion*1.7f*travel;
   float total=0;
   for(int i=0;i<10;i++){
    float distance=(i-centre)*.73f;
    float resonant=1/(1+distance*distance);
    float level=std::sqrt(clamp(frame.harm[i]/peak));
    float tilt=1/(1+i*(1.25f-1.13f*brightness));
    levels[i]=(i==0?.88f:(.16f+.66f*level+1.21f*resonant)*tilt);
    total+=levels[i]*levels[i];
   }
   float norm=.63f/std::sqrt(total);
   for(auto& x:levels)x*=norm;
  }
 }
 Stereo process(Stereo original,const Sound& sample,const PadOscillator& pad,float fm,float age){
  if(!running)return original;
  float sum=0;
  for(int j=0;j<3;j++){
   amount[j]+=ease*(target[j]-amount[j]);
   if(std::abs(target[j]-amount[j])<.00001f)amount[j]=target[j];
   sum+=amount[j];
  }
  if(sum<=0){running=ready=false;return original;}
  brightness+=slew*(wanted[0]-brightness);shape+=slew*(wanted[1]-shape);
  motion+=slew*(wanted[2]-motion);width+=slew*(wanted[3]-width);body+=slew*(wanted[4]-body);
  mod+=slew*(motion*travel-mod);
  mod2+=slew*(motion*sine(lfo+.27f)-mod2);
  float d=pad.frequency*fm,dt=std::abs(d),mono=0,side=0;
  for(int j=0;j<2;j++)outer[j]=frac(outer[j]+d*outerRatio[j]);
  if(amount[0]>0){
   // Five detuned oscillators. The moving pulse is DC compensated.
   float core=0,image=0;
   for(int j=0;j<5;j++){
    float t=j<3?pad.phase[j]:outer[j-3];
    float step=clamp(dt*(j<3?(j==0?pad.ratioL:j==1?pad.ratioR:1.f):outerRatio[j-3]),.000001f,.48f);
    float pulseWidth=clamp(.46f+.19f*mod+.09f*mod2*(j%2?1:-1),.17f,.78f);
    float edge=PadOscillator::blep(t,step);
    float saw=2*t-1-edge;
    float pulse=2*((t<pulseWidth?1.f:0.f)-pulseWidth)+edge-PadOscillator::blep(frac(t-pulseWidth),step);
    float bright=mix(saw,-.7f*pulse,shape);
    float wave=mix(-sine(t),bright,.30f+.7f*brightness)*clamp((.48f-step)*12);
    core+=wave*(j==2?.34f:.29f);
    image+=wave*(j==2?0:j%2?.22f:-.22f);
   }
   mono+=.91f*core*amount[0];side+=.91f*image*amount[0];
  }
  if(amount[1]>0){
   float total=0,image=0;
   for(int i=0;i<10;i++){
    harmonics[i]+=slew*(levels[i]-harmonics[i]);
    float h=float(i+1);
    float amp=harmonics[i]*clamp((.475f-h*dt)*19.f);
    float x=amp*sine(pad.phase[2]*h+.035f*i*mod);
    total+=x;
    if(i)image+=x*(i%2?.62f:-.62f);
   }
   mono+=amount[1]*total;side+=amount[1]*image;
  }
  if(amount[2]>0){
   // Parallel second/third harmonic modulators with a slowly closing
   // index envelope. Reduce modulation before sidebands reach Nyquist.
   float index=(.035f+.34f*brightness)*(.47f+.38f/(1+.8f*age)+.33f*mod)*clamp((.16f-dt)*9);
   float pair[2];
   for(int j=0;j<2;j++){
    float t=pad.phase[j];
    float shift=mix(sine(2*t+.1f*mod2),sine(3*t-.12f*mod),shape);
    pair[j]=sine(t+shift*index);
   }
   mono+=.7f*amount[2]*(.42f*(pair[0]+pair[1])+.23f*sine(pad.phase[2]));
   side+=amount[2]*.252f*(pair[0]-pair[1]);
  }
  float edge=clamp((.48f-dt)*16);
  float mid=mono*(1-.28f*body)*edge+sum*.48f*body*sine(pad.phase[3])*clamp((.48f-dt*.5f)*16);
  float stereo=side*width*edge;
  float colour=clamp(pad.bright*(.56f+1.7f*brightness),.018f,.99f);
  filterL+=colour*(mid+stereo-filterL);filterR+=colour*(mid-stereo-filterR);
  float gain=1+.24f*sum*(1-sum);
  return (original*(1-sum)+Stereo{filterL,filterR}*(sample.oscillatorLevel*1.25f))*gain;
 }
};
