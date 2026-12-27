#include "camera_math.h"
#include <cassert>
#include <cstdio>
#include <random>
int main(){
 using namespace camera_math;
 assert(NormalScale(128)==2097152);
 assert(NormalScale(0)==2097152);
 assert(NormalScale(512)==8372224);
 assert(Delta(5,NormalScale(128))==10485760);
 assert(Delta(-5,NormalScale(128))==-10485760);
 assert(ClampPitch(0x3fffffff,1<<20)==0x40000000);
 assert(ClampPitch(-0x2fffffff,-(1<<20))==-0x30000000);
 assert(ClampPitch(0,-100)==-100);
 int32_t scale=0; assert(ScopeScale(0,0,1920,1080,128,scale)&&scale==0x40000);
 assert(!ScopeScale(1,0,0,0,128,scale));
 std::mt19937 r(123);
 for(int i=0;i<10000;++i){
  int32_t x=int32_t(r()%1001)-500, y=int32_t(r()%1001)-500;
  int32_t w=1920, h=1080, sensitivity=128+int32_t(r()%384);
  int32_t a=x<0?-x:x,b=y<0?-y:y;
  int64_t q=(int64_t(a>b?x:y)*131072)/(a>b?w:h);
  int64_t reference=((((q*q)/65536)*(sensitivity*128))/65536)*32+262144;
  assert(ScopeScale(x,y,w,h,sensitivity,scale)&&scale==reference);
  int32_t ns=NormalScale(sensitivity);
  assert(uint32_t(Delta(x,ns))==uint32_t(int64_t(x)*ns));
 }
 printf("10,000 scope and normal sensitivity cases passed; pitch limits passed.\n");
}
