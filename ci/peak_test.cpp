#include "../DriftGranulist/Source/GranulistDSP.h"
#include <cassert>
int main(){
 drift::Sample sample;
 sample.l.resize(480001);
 sample.r.resize(sample.l.size());
 sample.r[121373]=-.89f;
 sample.l.back()=.76f;
 sample.analyse();
 for(int width:{1,800,1143,1920,4096,5000}){
  float peak=0;
  for(int x=0;x<width;++x)peak=std::max(peak,sample.displayPeak(x,width));
  assert(peak==.89f);
  if(width>1)assert(sample.displayPeak(width-1,width)==.76f);
 }
 sample.r.clear();
 sample.l.assign(100,0);
 sample.l.front()=.45f;
 sample.analyse();
 assert(sample.displayPeak(0,1)==.45f);
}
