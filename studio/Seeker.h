#pragma once
// Included in namespace studio after the parameter and sample definitions.
// Position and width are in full waveform coordinates. The reader clamps
// the region separately to the trim of each layer.
struct SeekWindow {
 float x=.5f,y=0,width=.12f,height=1;
 bool edge=false,scatter=false;
 float gain(int i)const{
  float c=clamp(y*3+.5f,height*.5f,4-height*.5f);
  float area=clamp(std::min(i+1.f,c+.5f*height)-std::max(float(i),c-.5f*height));
  return std::sqrt(area/height);
 }
 void bound(){
  width=clamp(width,.001f,1);height=clamp(height,1,4);
  x=clamp(x,width*.5f,1-width*.5f);y=clamp(y,(height-1)/6,1-(height-1)/6);
 }
};
struct Seeker {
 SeekWindow main,probe;
 float depth=0,step=0;
 bool primed=false,probing=false,atStart=false;
 double age=0,lastAge=0,waited=0,journey=0,landedAt=0;
 bool restart=false,travelling=false,arrived=false,wasReturn=false,instant=false;
 float progress=0;
 // Integrate time along each note, including host tempo changes and short MIDI blocks.
 // A finished trip cannot rewind when the player edits the duration.
 void advance(const float* g,bool returning,float bpm,bool fresh){
  double delta=std::max(0.,age-lastAge);lastAge=age;
  bool begin=returning&&(restart||!wasReturn||fresh);
  restart=false;wasReturn=returning;
  if(begin||!returning){
   waited=journey=progress=0;arrived=false;landedAt=age;delta=0;
   atStart=returning;travelling=returning;
  }
  if(!returning||arrived){travelling=false;return;}
  double units=delta*(g[ReturnUnit]==1?bpm/60.:g[ReturnUnit]==2?.125:1.);
  if(atStart){
   double left=std::max(0.,double(g[HomeHold])-waited);
   waited+=std::min(left,units);
   atStart=units+1.e-7<left;
   units=std::max(0.,units-left);
  }
  if(!atStart)journey+=units/std::max(.005,double(g[HomeTravel]));
  if(journey>=1.-1.e-7){journey=1;arrived=true;landedAt=age;}
  progress=float(journey);
 }
 int randomTick=-1;
 float random=.5f;
 drift::RNG rng;
 static float follow(float a,float b,float dt,float time){
  if(time<=0||std::abs(b-a)<.00001f)return b;
  return a+(b-a)*float(-std::expm1(-dt/time));
 }
 static float feature(const Sample* s,int mode,float pos,float radius,float target){
  if(!s||s->energy.empty())return pos;
  int n=int(s->energy.size()),mid=int(pos*(n-1)),len=std::max(1,int(radius*n));
  float score=-100;int best=mid;
  for(int j=std::max(0,mid-len);j<std::min(n,mid+len+1);j+=std::max(1,len/40)){
   float v=mode==10?s->onset[j]:mode==11?1-std::abs(s->bright[j]-target):s->confidence[j];
   v-=.22f*std::abs(j-mid)/len;
   if(v>score){best=j;score=v;}
  }
  return (best+.5f)/n;
 }
 void update(const float* g,const float* path,const Sample* s,float vel,float dt,float sr,float bpm,bool newVoice,bool mouse,bool fadingOut=false){
  bool enabled=g[Finder]>.5f||fadingOut;
  int mode=int(g[SeekMotion]);
  bool returning=enabled&&g[HomeOn]&&!(mouse&&instant);
  advance(g,returning,bpm,newVoice);
  float t=returning?float(arrived?age-landedAt:0.):float(age);
  float period=std::max(.05f,g[SeekSeconds]);
  float seconds=g[SeekSync]?t*bpm/60.f:t;
  float phase=seconds/period;

  if(enabled){
   SeekWindow next{g[FindX],g[FindY],g[FindWidth],g[FindHeight]};
   if(mode>=1&&mode<=7)next.x=mix(next.x,drift::sourceMotionPosition(next.x,mode+1,seconds,period),g[SeekRange]);
   if(mode==8)next.scatter=true;
   if(mode==9){
    float f=frac(phase)*31;int k=std::min(30,int(f));
    next.x=mix(next.x,mix(path[k],path[k+1],f-k),g[SeekRange]);
   }
   if(mode>=10)next.x=feature(s,mode,next.x,.25f*g[SeekRange],g[SeekBright]);
   drift::ExtractionRegion r;r.width=next.width;r.widthMode=int(g[WidthLaw])+1;r.depth=g[WidthAmount];r.rate=g[WidthSpeed];
   int block=int(t*r.rate);
   if(randomTick!=block){randomTick=block;random=rng.unit();}
   next.width=drift::regionWidth(r,t,t*bpm/60,4,vel,g[Knobs+5],random,false);
   if(travelling){
    // Let motion and width modulation start only after reaching the drawn box.
    next={g[FindX],g[FindY],g[FindWidth],g[FindHeight]};next.bound();
    SeekWindow home{g[HomeX],g[HomeY],g[HomeWidth],1};home.bound();
    float f=drift::smooth(progress);
    if(!arrived){
     next.x=mix(home.x,next.x,f);next.width=mix(home.width,next.width,f);
     next.y=mix(home.y,next.y,f);next.height=mix(1,next.height,f);
     next.edge=g[HomeEdge]&&(atStart||progress==0);
    }
   }
   next.bound();
   if(!primed||travelling)main=next;
   else{
    main.x=follow(main.x,next.x,dt,g[SeekGlide]);main.width=follow(main.width,next.width,dt,g[SeekGlide]);
    main.y=follow(main.y,next.y,dt,g[SeekMix]);main.height=follow(main.height,next.height,dt,g[SeekMix]);
    main.edge=next.edge;main.scatter=next.scatter;main.bound();
   }
  }
  primed=enabled;
  bool down=g[ProbeOn]>.5f;
  bool priority=returning&&(atStart||age<.07);
  if(down){
   SeekWindow goal{g[ProbeX],g[ProbeY],g[ProbeWidth],1};goal.bound();
   if(!probing)probe=goal;
   else{
    probe.x=follow(probe.x,goal.x,dt,g[SeekGlide]*.3f);
    probe.y=follow(probe.y,goal.y,dt,g[SeekMix]*.45f);
    probe.width=goal.width;probe.bound();
   }
  }
  if(newVoice&&mouse&&down&&instant)depth=1;
  probing=down||depth>0;
  step=(down&&!priority?1.f/std::max(.005f,g[ProbeEnter]):-1.f/std::max(.005f,g[ProbeExit]))/sr;
 }
};
