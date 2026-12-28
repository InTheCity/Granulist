// Modulated eight-line diffuse return for sustained material.
// An orthogonal Hadamard network keeps the maximum loop gain below one.
struct BloomTank {
 struct Line {
  std::vector<float> data;
  int index=0;
  float phase=0,increment=0,delay=0,feedback=0,lp=0,dc=0;
 };
 Line lines[8];
 float smoothWet=0,tilt=0,dcCut=0,depth=0,length=-1;
 void prepare(float sr){
  constexpr float times[]={.04113f,.04879f,.05381f,.06143f,.06731f,.07277f,.07941f,.08761f};
  for(int i=0;i<8;i++){
   auto& l=lines[i];l.delay=sr*times[i];l.data.assign(int(sr*.1f)+8,0.f);
   l.index=0;l.phase=i*.121f;l.increment=(.071f+.01873f*i)/sr;l.lp=l.dc=0;
  }
  smoothWet=0;length=-1;depth=sr*.00072f;
  tilt=1-std::exp(-tau*5350.f/sr);dcCut=1-std::exp(-tau*115.f/sr);
 }
 void update(float seconds,float sr){
  if(length==seconds)return;
  length=seconds;
  for(auto& l:lines)l.feedback=std::exp(-6.90776f*l.delay/(sr*seconds));
 }
 Stereo tick(Stereo in,float wet){
  smoothWet+=.0015f*(wet-smoothWet);
  if(wet==0&&smoothWet<1.e-6f)smoothWet=0;
  float taps[8];
  for(int i=0;i<8;i++){
   auto& l=lines[i];l.phase=frac(l.phase+l.increment);
   float distance=l.delay+depth*sine(l.phase);
   int d=int(distance),n=int(l.data.size()),k=l.index-d;if(k<0)k+=n;
   float x=mix(l.data[k],l.data[k?k-1:n-1],distance-d);
   l.lp+=tilt*(x-l.lp);l.dc+=dcCut*(l.lp-l.dc);
   taps[i]=l.lp-.74f*l.dc;
  }
  Stereo out{taps[0]-taps[2]+taps[5]+taps[7],taps[1]-taps[3]-taps[4]+taps[6]};
  for(int size=1;size<8;size*=2)for(int start=0;start<8;start+=2*size)for(int j=start;j<start+size;j++){
   float a=taps[j],b=taps[j+size];taps[j]=a+b;taps[j+size]=a-b;
  }
  for(int i=0;i<8;i++){
   auto& l=lines[i];
   float x=(i%2?in.r:in.l)*((i==2||i==5||i==6)?-.32f:.32f);
   float val=x+.35355339f*l.feedback*taps[i];
   l.data[l.index]=drift::softLimit(val);if(++l.index>=int(l.data.size()))l.index=0;
  }
  return in*(1-.4f*smoothWet)+out*(smoothWet*.65f);
 }
};
