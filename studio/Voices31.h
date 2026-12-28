#pragma once
// Additional per-reader oscillators. All state is owned by the playing note.
// Filter and oscillator histories survive navigation, morphs and Seeker handovers.
struct VoiceColour31 {
 int kind=0,algorithm=0;
 float phase[16]{},delta[16]{},amp[16]{},goal[16]{},dest[16]{},pan[16]{};
 float real[10]{},imag[10]{},cosine[10]{},sinus[10]{};
 float tone=.5f,shape=.5f,motion=0,width=0,feed=0,depth=0,weight=0;
 float colourGoal=0,shapeGoal=0,movementGoal=0,widthGoal=0,feedGoal=0;
 float slew=0,rise=0,activity=0,pulse=0,air=0,prior=0,fb=0,modulation=0,ampMod=0;
 float ratioFM=2,ratioGoal=2,srScale=1,sub=0,low=0,energy=0;
 drift::RNG noise;
 void start(int id,const float* knobs,float seed){
  *this=VoiceColour31{};kind=id;algorithm=int(knobs[LocalAlgo]);
  noise.x=1u+uint32_t(seed*16777216.f);
  for(int k=0;k<16;k++){
   phase[k]=noise.unit();pan[k]=k?(k%2?1.f:-1.f)*(.35f+.65f*noise.unit()):0.f;
  }
  tone=knobs[LocalTone];shape=knobs[LocalShape];width=knobs[LocalWidth];ratioFM=knobs[LocalRatio];
 }
 void set(const Frame& f,const float* knobs,const float* g,const float* p,float freq,float rate,
          float life,float sway,float slow,float breath,bool first){
  srScale=48000.f/rate;
  slew=1-std::exp(-1.f/(.019f*rate));rise=1-std::exp(-1.f/(.045f*rate));
  depth=knobs[LocalBlend];ratioGoal=knobs[LocalRatio];
  float moving=knobs[LocalMotion];
  colourGoal=clamp(knobs[LocalTone]+.21f*life*slow+.08f*moving*breath);
  shapeGoal=clamp(knobs[LocalShape]+.19f*life*sway+.09f*moving*breath);
  widthGoal=clamp(knobs[LocalWidth]+.19f*life*sway);
  movementGoal=.56f*moving*breath+.38f*life*slow;
  feedGoal=knobs[LocalFeedback];sub=.19f*g[VoiceBody];
  if(kind==5){
   // Eleven free-running oscillators. Three groups at different detunes move independently.
   for(int k=0;k<11;k++){
    float d=k==0?0.f:(k%2?1.f:-1.f)*((k+1)/2)*.2f;
    float cents=d*(1.2f+1.17f*p[Unison]+13*shapeGoal)+
     moving*(1.6f*breath*sine(k*.413f)+2*sway*sine(k*.271f));
    dest[k]=ratio(.01f*cents);if(first)delta[k]=dest[k];
   }
  }else if(kind==6){
   // A bank of damped modes driven by a bow and by small impulses. Stretch
   // interpolates between a harmonic string and a struck, inharmonic plate.
   constexpr float plate[]={1.f,1.506f,2.318f,2.921f,4.12f,5.43f,6.84f,8.22f,10.38f,13.61f};
   for(int k=0;k<10;k++){
    float h=mix(float(k+1),plate[k],shapeGoal);
    float step=std::min(.47f,freq*h);
    float decay=(1.4f+3.5f*(1-moving)+.65f*k)/rate;
    float rad=std::exp(-decay);
    cosine[k]=rad*sine(step+.25f);sinus[k]=rad*sine(step);
    goal[k]=clamp((.47f-step)*50)/(1+k*(1.06f-.92f*colourGoal));
    if(first){real[k]=.24f*goal[k];amp[k]=goal[k];}
   }
  }else if(kind==7){
   // Recover the source's harmonic envelope and strongest band peaks independently.
   // The Shape control gradually releases the partials from the harmonic grid.
   float peak=.00001f,mag=.00001f,root=0,best=0;
   for(int k=0;k<16;k++){
    peak=std::max(peak,f.harm[k]);mag=std::max(mag,f.mag[k]);
    if(f.mag[k]>best&&f.freq[k]>=42&&f.freq[k]<=1300){root=f.freq[k];best=f.mag[k];}
   }
   float total=.0001f;
   for(int k=0;k<16;k++){
    float h=float(k+1),offset=0,score=0;
    if(root>0)for(int l=0;l<16;l++){
     float deviation=f.freq[l]/root-h;
     if(std::abs(deviation)<.49f&&f.mag[l]>score){offset=deviation;score=f.mag[l];}
    }
    dest[k]=h+(k?offset*shapeGoal:0);
    float level=mix(f.harm[k]/peak,score/mag,shapeGoal);
    float tilt=1/(1+.28f*k*(1-colourGoal));
    goal[k]=(std::sqrt(clamp(level))+(k==0?.26f:0))*tilt*clamp((.475f-freq*dest[k])*18);
    total+=goal[k]*goal[k];
   }
   float norm=.77f/std::sqrt(total);
   for(int k=0;k<16;k++){
    goal[k]*=norm;
    if(first){delta[k]=dest[k];amp[k]=goal[k];}
   }
  }else if(kind==9){
   // Breath resonances have fixed formants instead of tracking the played pitch.
   for(int k=0;k<3;k++){
    float centre=k==0?280+560*shapeGoal:k==1?960+1100*(1-shapeGoal):2380+1350*colourGoal;
    float rad=std::exp(-(k+1)*395.f/rate);
    cosine[k]=rad*sine(.25f+centre/rate);sinus[k]=rad*sine(centre/rate);
   }
  }
 }
 Stereo tick(const PadOscillator& pad,float fm){
  float d=pad.frequency*fm,dt=std::abs(d),mid=0,side=0;
  tone+=slew*(colourGoal-tone);shape+=slew*(shapeGoal-shape);
  motion+=slew*(movementGoal-motion);width+=slew*(widthGoal-width);
  feed+=slew*(feedGoal-feed);
  float t=pad.phase[2];
  if(kind==5){
   for(int k=0;k<11;k++){
    delta[k]+=rise*(dest[k]-delta[k]);
    float step=clamp(dt*delta[k],.00001f,.48f);
    float x=phase[k]=frac(phase[k]+d*delta[k]);
    float tri=1-4*std::abs(.5f-x);
    float saw=2*x-1-PadOscillator::blep(x,step);
    float wave=mix(tri,saw,tone)*clamp((.475f-step)*14);
    mid+=wave*(k?.196f:.36f);side+=wave*pan[k]*.21f;
   }
  }else if(kind==6){
   float exc=noise.bipolar()*.0048f*std::sqrt(srScale)*(.64f+.5f*motion);
   if(t<prior&&fm>0)exc+=std::min(.035f,.000028f*srScale/std::max(.0001f,dt));
   prior=t;
   for(int k=0;k<10;k++){
    amp[k]+=slew*(goal[k]-amp[k]);
    float y=real[k]*cosine[k]-imag[k]*sinus[k];
    imag[k]=imag[k]*cosine[k]+real[k]*sinus[k];
    real[k]=y+exc;
    float v=amp[k]*imag[k];
    mid+=v;side+=v*pan[k];
   }
   mid=.34f*sine(t)+.86f*mid;side*=.92f;
  }else if(kind==7){
   for(int k=0;k<16;k++){
    amp[k]+=rise*(goal[k]-amp[k]);delta[k]+=rise*(dest[k]-delta[k]);
    phase[k]=frac(phase[k]+d*delta[k]);
    float v=sine(phase[k])*amp[k]*clamp((.48f-dt*delta[k])*24);
    mid+=v;side+=v*pan[k];
   }
  }else if(kind==8){
   // Two warped cosine cycles with opposite bends. Ease out the warp above the keyboard.
   for(int k=0;k<2;k++){
    float x=pad.phase[k],bend=(.05f+.41f*shape+.028f*motion*(k?1:-1))*clamp((.16f-dt)*9);
    float split=clamp(.5f-bend,.045f,.955f);
    float warped=x<split?.5f*x/split:.5f+.5f*(x-split)/(1-split);
    float a=sine(warped+.25f);
    // Correct DC on the secondary, phase-modulated carrier.
    float b=sine(x+.19f*tone*sine(2*x)*clamp((.12f-dt)*12));
    float v=mix(a,b,.72f*tone);
    mid+=v*.45f;side+=v*(k?.32f:-.32f);
   }
  }else if(kind==9){
   float n=noise.bipolar();
   air+=std::min(.8f,(.021f+.12f*tone)*srScale)*(n-air);
   float airBand=0;
   for(int k=0;k<3;k++){
    float y=real[k]*cosine[k]-imag[k]*sinus[k];
    imag[k]=imag[k]*cosine[k]+real[k]*sinus[k];real[k]=y+n*.056f*srScale;
    airBand+=imag[k]*(k==0?.6f:k==1?.42f:.29f);
   }
   float turbulence=clamp(.16f+.75f*tone+.21f*motion);
   float breath=.023f*air*turbulence;
   float source=sine(t+breath)+(.13f+.55f*shape)*sine(2*t+breath)*clamp((.24f-dt)*18);
   mid=.59f*source*(.87f+.16f*motion)+turbulence*.58f*airBand;
   side=.26f*turbulence*(imag[1]-imag[0])+.12f*(sine(pad.phase[1])-sine(pad.phase[0]));
  }else if(kind==10){
   ratioFM+=rise*(ratioGoal-ratioFM);
   float r=ratioFM;
   phase[0]=frac(phase[0]+d*r);
   phase[1]=frac(phase[1]+d*(1+r*.5f));
   phase[2]=frac(phase[2]+d*(2+r));
   float amount=(.035f+.49f*tone)*(.86f+.32f*motion)*clamp((.465f-dt*(r+2))*4);
   float m3=sine(phase[2]+fb*feed*.195f);
   fb=.5f*(m3+fb);
   float m2=sine(phase[1]+amount*(algorithm==1?0:m3));
   float m1=sine(phase[0]+amount*(algorithm==0?m2:algorithm==3?m3:0));
   float a=0,b=0;
   switch(algorithm){
    case 0:a=sine(t+amount*m1);b=sine(t+amount*(m1+.19f*m2));break;
    case 1:a=sine(t+amount*mix(m1,m2,shape));b=sine(t+amount*mix(m1,m3,shape));break;
    case 2:a=sine(pad.phase[0]+amount*m1);b=sine(pad.phase[1]+amount*m2);break;
    default:a=sine(t+amount*m1);b=sine(t+amount*m2+.17f*amount*a);break;
   }
   mid=.84f*mix(a,b,.18f+.64f*shape);side=.29f*(a-b);
  }
  mid=mix(mid,sine(pad.phase[3]),sub);
  constexpr float trim[]={1.18f,1.f,.78f,1.44f,1.f,.69f};
  float edge=clamp((.48f-dt)*20)*trim[kind-5];
  return Stereo{mid+side*width,mid-side*width}*edge;
 }
};
struct LaneSynth {
 VoiceColour31 voices[2];
 float life=0,slow=0,sway=0,breath=0;
 double phase=0,phaseB=0,phaseC=0;
 bool seeded=false;
 int active=0;
 void advance(const float* g,int lane,float dt,float seed){
  if(!seeded){phase=seed;phaseB=frac(seed*3.79f+.29f*lane);phaseC=frac(seed*7.03f);seeded=true;}
  life+=clamp(dt*7)*((g[Enhanced]?g[Living]:0)-life);
  if((!g[Enhanced]||g[Living]==0)&&life<.00001f)life=0;
  if(life==0&&(!g[Enhanced]||g[LocalStart+lane*LocalCount]<5))return;
  double step=dt/std::max(8.f,g[LifeTime]);
  phase+=step*(1+.11*lane);phaseB+=step*(.618+.053*lane);
  phaseC+=dt*(.047+.024*lane+.76*g[VoiceRate]);
  phase-=int(phase);phaseB-=int(phaseB);phaseC-=int(phaseC);
  slow=.63f*sine(float(phase))+.37f*sine(float(phaseB));
  sway=.71f*sine(float(phaseB)+.29f)+.29f*sine(float(phase)*2+.18f);
  breath=.69f*sine(float(phaseC))+.31f*sine(float(phaseC)*2+.1f);
 }
 void control(const Frame& f,const float* g,const float* p,int lane,float hzBase,float sr,const PadOscillator& pad){
  auto knobs=g+LocalStart+lane*LocalCount;
  int id=g[Enhanced]?int(knobs[LocalVoice]):0;
  if(id<5&&!voices[0].kind&&!voices[1].kind)return;
  for(auto& v:voices)v.depth=0;
  if(id<5)return;
  int algorithm=id==10?int(knobs[LocalAlgo]):0;
  auto same=[&](VoiceColour31& v){return v.kind==id&&(id!=10||v.algorithm==algorithm);};
  if(!same(voices[active]))active=1-active;
  auto& v=voices[active];
  bool fresh=!same(v);
  if(fresh){
   if(v.weight>.002f){active=1-active;voices[active].depth=knobs[LocalBlend];return;}
   v.start(id,knobs,pad.driftPhase);
  }
  v.set(f,knobs,g,p,hzBase*pad.octave/sr,sr,life,sway,slow,breath,fresh);
 }
 Stereo process(Stereo original,const Sound& s,const PadOscillator& pad,float fm){
  if(!voices[0].kind&&!voices[1].kind)return original;
  Stereo mixout{};float sum=0;
  for(auto& v:voices)if(v.kind){
   v.weight+=v.slew*(v.depth-v.weight);
   if(!v.depth&&v.weight<.00001f){v.kind=0;v.weight=0;continue;}
   mixout+=v.tick(pad,fm)*v.weight;sum+=v.weight;
  }
  return original*(1-clamp(sum))+mixout*(s.oscillatorLevel*1.25f/std::max(1.f,sum));
 }
};
