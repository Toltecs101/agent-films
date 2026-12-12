// Sunward | 1 unit = planet radius. Atlas centered at the observer-facing pole.
#pragma once
#include "common.h"
#include <cstdlib>
#include <cstring>
namespace sunward_globe{
using Bytes=unsigned char __attribute__((vector_size (8)));
using Samples=float __attribute__((vector_size (32)));
inline int n=0,detail=0;
inline std::vector<Bytes> atlas;
inline Samples fetch(int i){
 return __builtin_convertvector(atlas[i],Samples);
}
inline Samples lookup(float x,float y,int n,int base=0){
 x=std::min(n-1.001f,std::max(0.f,n*(.5f+x/2.88f)-.5f));
 y=std::min(n-1.001f,std::max(0.f,n*(.5f+y/2.88f)-.5f));
 int i=base+int(x)+int(y)*n;
 x-=int(x);y-=int(y);
 auto a=fetch(i),b=fetch(i+1),c=fetch(i+n),d=fetch(i+n+1);
 return ((a+(b-a)*x)*(1.f-y)+(c+(d-c)*x)*y)*(1.f/255.f);
}
}
inline void initPlanet(const char* path="globe.dat"){
 using namespace sunward_globe;
 FILE* f=fopen(path,"rb");
 if(!f||fread(&n,sizeof(n),1,f)!=1||n<16||n>16384){
  fprintf(stderr,"Build world.cpp and run ./world to generate globe.dat\n");std::exit(2);
 }
 atlas.reserve(n*n+(n/2)*(n/2));
 atlas.resize(n*n);
 if(fread(atlas.data(),sizeof(Bytes),n*n,f)!=size_t(n*n))std::exit(2);
 detail=0;
 if(fread(&detail,sizeof(detail),1,f)==1 && detail>0 && detail<=n){
  atlas.resize(n*n+detail*detail);
  if(fread(atlas.data()+n*n,sizeof(Bytes),detail*detail,f)!=size_t(detail*detail))std::exit(2);
 }else detail=0;
 fclose(f);
}
inline V planet(V ro,V rd,V sun,V space,float t){
 float b=-dot(ro,rd);
 if(b<=0)return space;
 float h=1-dot(ro,ro)+b*b;
 if(h<-.215f)return space;
 // A narrow electrical blue line inside the wider atmospheric scatter.
 if(h<0){
  float mu=dot(ro,sun)+b*dot(rd,sun);
  float light=smooth(-.32f,.39f,mu);
  float m=1.f/(1.f-h*52.f),q=1.f/(1.f-h*12.f);
  V fog=mix(V(.11f,.31f,.86f),V(.21f,.71f,1.06f),light);
  return mix(space,space*(1.f-m*m)+((fog*(m*.90f+q*q*.23f)+V(.71f,.94f,1.f)*(m*m*m*1.02f))*(.27f+.73f*light))*smooth(-.215f,-.101f,h),smooth(0.f,.16f,b));
 }
 float v=sqrtf(h);
 V p=ro+rd*(b-v);
 float mu=dot(p,sun);
 float f=sqrtf(2.f/std::max(.02f,1.f+p.y));
 using namespace sunward_globe;
 float r=(p.x*p.x+p.z*p.z)*f*f;
 auto tex=lookup(p.x*f,p.z*f,n);
 if(r<.0077f && detail>0){
  auto tile=lookup(p.x*f*16.f,p.z*f*16.f,detail,n*n);
  tex+=(tile-tex)*smooth(.0077f,.002f,r);
 }
 V land(tex[0],tex[1],tex[2]);
 float wet=tex[3],cloud=tex[4],cl=tex[5],city=tex[6],grain=tex[7];
 float day=smooth(-.095f,.34f,mu),night=smooth(.068f,-.16f,mu);
 float illum=sqrtf(sat(.073f+mu*1.24f))*(.48f+.52f*day);
 float sunset=smooth(-.133f,.011f,mu)*smooth(.31f,.035f,mu);
 V lit=mix(V(1.03f,1.04f,1.f),V(1.62f,.64f,.44f),sunset);
 V ground=land*lit*illum;
 float spec=sat(dot(rd,sun)+2*v*mu);
 spec*=spec;spec*=spec;spec*=spec;spec*=spec;spec*=spec;
 float flash=(.47f*spec+1.08f*spec*spec*spec*spec)*wet*day;
 ground+=V(1,.89f,.68f)*flash;
 V dark=V(.011f,.026f,.079f)+land*V(.084f,.118f,.19f);
 dark+=V(1.86f,.98f,.35f)*city*(.8f+.4f*grain);
 ground+=dark*(.055f+.945f*night);
 V vapor=V(.97f,1.f,1.07f)*lit*(cl*(illum*1.20f+.04f)) + V(.012f,.04f,.104f)*night;
 V color=mix(ground,vapor,cloud*.98f);
 color+=V(.131f,.235f,.36f)*(illum*(.23f+.77f*(1-v))*(1-.6f*cloud));
 color+=V(1.025f,.41f,.15f)*(sunset*(.131f+.254f*cloud));
 float a=1-v;
 float light=smooth(-.32f,.39f,mu);
 V mist=mix(V(.18f,.22f,.60f),V(.33f,.69f,1.12f),light);
 color=mix(color,mist,(a*a*a*.83f)*(.32f+.68f*light));
 float limb=1.f/(1.f+60.f*h);
 color+=V(.756f,1.f,1.32f)*((.3f+.70f*light)*limb*limb);
 return color;
}
