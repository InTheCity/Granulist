// Stereo insert chain. Each processor has its own state so order changes preserve tails.
struct ColourRack {
 struct Buffer {
  std::vector<Stereo> data;
  int head=0;
  void prepare(float sr){data.assign(int(sr*.25f)+256,{});head=0;}
  void put(Stereo v){if(++head>=int(data.size()))head=0;data[head]=v;}
  Stereo read(float lag)const{
   int i=int(lag),a=head-i;if(a<0)a+=int(data.size());
   return data[a]*(1-lag+i)+data[a?a-1:int(data.size())-1]*(lag-i);
  }
 } tape,shift,ir,scatter;
 float wobble=0,ph=0,phase=0;
 Stereo band[3]{},low[3]{},smooth{},ap[6]{};
 float coeff[3]{},impulse[128]{};
 void prepare(float sr){
  tape.prepare(sr);shift.prepare(sr);ir.prepare(sr);scatter.prepare(sr);
  for(int i=0;i<3;i++)low[i]=band[i]={};
  for(auto& v:ap)v={};
  smooth={};
 }
 void setup(const float* g,float sr,const Sound* s){
  float vowels[][3]={{730,1090,2440},{530,1840,2480},{270,2290,3010},{570,840,2410},{300,870,2240}};
  int t=std::min(3,int(g[Vowel]*4));
  for(int k=0;k<3;k++)coeff[k]=std::tan(3.14159f*mix(vowels[t][k],vowels[t+1][k],4*g[Vowel]-t)/sr);
  if(s&&g[Imprint]>0){
   int n=int(s->l.size()),start=int(g[IRPos]*(n-1));float energy=.00001f;
   for(int i=0;i<128;i++){
    int j=(start+i)%n;
    impulse[i]=(.5f*s->l[j]+.5f*s->r[j])*(1-i/128.f);energy+=impulse[i]*impulse[i];
   }
   float scale=.4f/std::sqrt(energy);
   for(auto& v:impulse)v*=scale;
  }else if(!s)for(auto& v:impulse)v=0;
 }
 Stereo insert(int i,Stereo x,const float* g,float sr){
  float wet=g[Wow+i];if(!wet)return x;
  Stereo result{};
  if(i==0){
   tape.put(x);wobble=frac(wobble+g[Wobble]/sr);
   float lag=sr*(.006f+.002f*sine(wobble)+.0002f*sine(wobble*19));
   result=tape.read(lag);
  }else if(i==1){
   shift.put(x);ph=frac(ph+(1-ratio(g[PitchShift]))/(sr*.056f));
   float w=sine(ph*.5f);w*=w;
   result=shift.read(2+ph*sr*.056f)*w+shift.read(2+frac(ph+.5f)*sr*.056f)*(1-w);
  }else if(i==2){
   for(int k=0;k<3;k++){
    float c=coeff[k],q=.12f;
    Stereo b=(band[k]+(x+low[k]*(-1))*c)*(1/(1+c*(c+q)));
    auto l=low[k]+b*c;band[k]=b*2+band[k]*(-1);low[k]=l*2+low[k]*(-1);
    result+=b*(.32f-.055f*k);
   }
  }else if(i==3){
   ir.put(x);for(int j=0;j<128;j++)result+=ir.read(float(j))*impulse[j];
  }else if(i==4){
   phase=frac(phase+g[Sweep]/sr);
   float f=.52f+.45f*sine(phase);result=x;
   for(auto& cell:ap){auto y=cell+result*(-f);cell=result+y*f;result=y;}
   result=(result+x)*.55f;
  }else if(i==5){
   auto a=scatter.read(.0337f*sr),b=scatter.read(.0451f*sr);
   result={a.l+b.r,a.r-b.l};result=result*.66f;
   scatter.put(x+result*(.7f*g[DiffuseTail]));
  }else if(i==6){
   smooth=smooth*.966f+x*.034f;auto hi=x+smooth*(-1);
   result={std::tanh(smooth.l*3)*.62f+std::tanh(hi.l*5)*.42f,std::tanh(smooth.r*3)*.62f+std::tanh(hi.r*5)*.42f};
  }else result={x.r,-x.l};
  return x*(1-wet)+result*wet;
 }
 Stereo process(Stereo v,const float* g,float sr){
  int visited=0;
  for(int k=0;k<8;k++){
   int i=int(g[Insert+k]);
   if(i<8&&!(visited&(1<<i))){v=insert(i,v,g,sr);visited|=1<<i;}
  }
  return v;
 }
};
