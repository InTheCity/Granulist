#pragma once
#include <complex>
#include <array>
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>
#include <cctype>
namespace forge {
constexpr float circle=6.283185307179586f;
inline constexpr const char* names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
inline int closest(int from,int to){int n=(to-from+120)%12;return n>6?n-12:n;}
struct Estimate {
 int pc=-1,quality=0; // 0 single or unknown, 1 minor, 2 major
 float cents=0,confidence=0;
 bool usable()const{return pc>=0&&confidence>=.54f;}
};
// Accept whole tokens such as Fmin or Db_major. A lone letter can be a take label.
inline Estimate fileHint(std::string stem,int agreed=-1){
 for(auto& ch:stem)if(ch=='_'||ch=='-'||ch=='.'||ch=='('||ch==')')ch=' ';
 std::vector<std::string> words;
 for(size_t a=0;a<stem.size();){
  if(stem[a]==' '){++a;continue;}
  auto b=stem.find(' ',a);words.push_back(stem.substr(a,b-a));a=b==std::string::npos?stem.size():b;
 }
 Estimate weak;
 for(size_t i=0;i<words.size();i++){
  auto w=words[i];if(w.empty())continue;
  int pc=-1;
  for(int k=0;k<12;k++)if(names[k][1]==0&&names[k][0]==std::toupper((unsigned char)w[0]))pc=k;
  if(pc<0)continue;
  size_t j=1;
  if(w.size()>1&&(w[1]=='#'||w[1]=='b')){pc=(pc+(w[1]=='#'?1:11))%12;j++;}
  if(j==w.size()&&pc==agreed)weak={pc,0,0,.65f};
  std::string tail=w.substr(j);
  if(tail.empty()&&i+1<words.size())tail=words[i+1];
  if(tail=="M")return {pc,2,0,1};
  for(char& ch:tail)ch=char(std::tolower((unsigned char)ch));
  if(tail=="m"||tail=="min"||tail=="minor")return {pc,1,0,1};
  if(tail=="maj"||tail=="major")return {pc,2,0,1};
 }
 return weak;
}
// Analyse separated windows across the entire file. The FFT is never run in processBlock.
inline Estimate detect(const std::vector<float>& left,const std::vector<float>& right,double rate){
 const int length=int(left.size());if(length<rate*.09||rate<8000)return {};
 constexpr int N=8192;
 int stride=std::max(1,int(std::round(rate/12000.)));
 double fs=rate/stride;
 int width=std::min(N,length/stride);
 int windows=std::clamp(1+(length-width*stride)/std::max(1,int(rate*.26)),1,56);
 using C=std::complex<float>;
 std::vector<C> x(N);
 std::vector<float> spectrum(N/2+1),hann(width);
 for(int i=0;i<width;i++)hann[i]=.5f-.5f*std::cos(circle*i/(width-1));
 struct Peak{float f,amp;};
 double hist[12]{},bass[12]{},cRe[12]{},cIm[12]{},weight=0,concentration=0;
 for(int w=0;w<windows;w++){
  int start=int((length-width*stride)*double(w)/std::max(1,windows-1));
  std::fill(x.begin(),x.end(),C{});
  double sum=0;
  for(int j=0;j<width;j++){
   float s=0;for(int h=0;h<stride;h++){int k=start+j*stride+h;s+=left[k]*.62f+right[k]*.38f;}
   s*=hann[j]/stride;x[j]=s;sum+=s*s;
  }
  if(sum/width<1e-10)continue;
  for(int j=1,k=0;j<N;j++){
   int bit=N/2;while(k&bit){k^=bit;bit>>=1;}k^=bit;if(j<k)std::swap(x[j],x[k]);
  }
  for(int n=2;n<=N;n*=2){
   C delta=std::polar(1.f,-circle/n);
   for(int j=0;j<N;j+=n){
    C t=1;
    for(int k=0;k<n/2;k++){
     auto a=x[j+k],b=x[j+k+n/2]*t;
     x[j+k]=a+b;x[j+k+n/2]=a-b;t*=delta;
    }
   }
  }
  int first=std::max(2,int(33*N/fs)),last=std::min(N/2-2,int(1800*N/fs));
  float top=0;double total=0;
  for(int k=first-1;k<=last+1;k++){float a=std::abs(x[k]);spectrum[k]=a;total+=a*a;top=std::max(top,a);}
  if(top<.0001f)continue;
  std::vector<Peak> peaks;
  for(int k=first;k<=last;k++){
   float a=spectrum[k];if(a<top*.068f||a<=spectrum[k-1]||a<spectrum[k+1])continue;
   float u=std::log(std::max(1e-12f,spectrum[k-1])/a),v=std::log(std::max(1e-12f,spectrum[k+1])/a);
   float f=float((k+.5f*(u-v)/(u+v-1e-9f))*fs/N);
   peaks.push_back({f,a/top});
  }
  if(peaks.empty())continue;
  double local[12]{},real[12]{},imag[12]{},lows[12]{},normal=0;
  float bassHz=0;
  for(auto& pk:peaks){
   float pitch=69+12*std::log2(pk.f/440);
   int note=int(std::round(pitch)),pc=(note+120)%12;
   float v=std::pow(pk.amp,.82f)/(1+pk.f/1800.f);
   // Reduce upper partials whose lower fundamental is also present.
   for(auto& low:peaks){
    if(low.f>pk.f*.52f)break;
    float h=pk.f/low.f;
    if(h>8.05f||low.amp<pk.amp*.26f)continue;
    if(std::abs(h-std::round(h))<.011f*h){v*=.22f;break;}
   }
   if(!bassHz&&pk.amp>.23f){lows[pc]=1;bassHz=pk.f;}
   float radians=(pitch-note)*circle;
   local[pc]+=v;normal+=v;
   real[pc]+=v*std::cos(radians);imag[pc]+=v*std::sin(radians);
  }
  double wt=std::pow(sum/width,.23);
  weight+=wt;concentration+=wt*std::min(1.,double(top*top)*N/(total*width));
  for(int k=0;k<12;k++){
   hist[k]+=wt*local[k]/normal;bass[k]+=wt*lows[k];
   cRe[k]+=wt*real[k]/normal;cIm[k]+=wt*imag[k]/normal;
  }
 }
 if(weight<=0||concentration/weight<.045)return {};
 for(int k=0;k<12;k++){hist[k]/=weight;bass[k]/=weight;}
 int prime=int(std::max_element(hist,hist+12)-hist);
 float best=-1,second=-1;int winner=prime,quality=0;
 for(int root=0;root<12;root++){
  auto h=[&](int k){return float(hist[(root+k)%12]);};
  int third=h(3)>h(4)?3:4;
  float score=h(0)+.81f*h(third)+.78f*h(7)+.16f*float(bass[root])+.4f*std::min({h(0),h(third),h(7)});
  if(score>best){second=best;best=score;winner=root;quality=third==3?1:2;}
  else second=std::max(second,score);
 }
 auto strength=[&](int k){return float(hist[(winner+k)%12]);};
 bool chord=strength(0)>.105f&&strength(quality==1?3:4)>.095f&&strength(7)>.085f;
 if(!chord){winner=prime;quality=0;}
 float certainty=chord?std::clamp(.40f+.7f*(best-second)+.32f*(best-.5f),0.f,1.f):std::min(1.f,float(hist[prime]*1.28));
 double stability=std::hypot(cRe[winner],cIm[winner])/std::max(1e-12,weight*hist[winner]);
 if(stability<.45)certainty*=.65f;
 float cents=stability>.73?float(std::atan2(cIm[winner],cRe[winner])*100/circle):0;
 if(std::abs(cents)<1)cents=0;
 return {winner,quality,cents,certainty};
}
}
