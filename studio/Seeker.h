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
 double age=0;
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
 void update(const float* g,const float* path,const Sample* s,float vel,float dt,float sr,float bpm,bool newVoice,bool mouse){
  bool enabled=g[Finder]>.5f;
  int mode=int(g[SeekMotion]);
  float hold=enabled&&g[HomeOn]&&!mouse?g[HomeHold]:0;
  float t=std::max(0.f,float(age)-hold),period=std::max(.05f,g[SeekSeconds]);
  float seconds=g[SeekSync]?t*bpm/60.f:t;
  float phase=seconds/period;
  bool returning=enabled&&g[HomeOn]&&!mouse;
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
   atStart=returning&&age<hold;
   if(returning){
    float f=drift::smooth(clamp(t/std::max(.005f,g[HomeTravel])));
    next.x=mix(g[HomeX],next.x,f);next.width=mix(g[HomeWidth],next.width,f);
    next.y=mix(g[HomeY],next.y,f);next.height=mix(1,next.height,f);
    next.edge=g[HomeEdge]&&(atStart||newVoice);
   }
   next.bound();
   if(!primed||atStart)main=next;
   else{
    main.x=follow(main.x,next.x,dt,g[SeekGlide]);main.width=follow(main.width,next.width,dt,g[SeekGlide]);
    main.y=follow(main.y,next.y,dt,g[SeekMix]);main.height=follow(main.height,next.height,dt,g[SeekMix]);
    main.edge=next.edge;main.scatter=next.scatter;main.bound();
   }
  }
  primed=enabled;
  bool down=g[ProbeOn]>.5f;
  bool priority=returning&&age<std::max(.07f,hold);
  if(down){
   SeekWindow goal{g[ProbeX],g[ProbeY],g[ProbeWidth],1};goal.bound();
   if(!probing)probe=goal;
   else{
    probe.x=follow(probe.x,goal.x,dt,g[SeekGlide]*.3f);
    probe.y=follow(probe.y,goal.y,dt,g[SeekMix]*.45f);
    probe.width=goal.width;probe.bound();
   }
  }
  if(newVoice&&mouse&&down)depth=1;
  probing=down||depth>0;
  step=(down&&!priority?1.f/std::max(.005f,g[ProbeEnter]):-1.f/std::max(.005f,g[ProbeExit]))/sr;
 }
};
