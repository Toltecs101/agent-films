// Sunward | author the planet as a deterministic equal-area surface atlas.
// g++ -std=c++17 -O3 -ffast-math -march=native -fopenmp world.cpp -o world && ./world
#include "common.h"
#include <cstdlib>
#include <cstring>
namespace globe_make{
struct P {
 float x,z;
 P(float a=0,float b=0):x(a),z(b){}
 P operator+(P p)const{return {x+p.x,z+p.z};}
 P operator-(P p)const{return {x-p.x,z-p.z};}
 P operator*(float k)const{return {x*k,z*k};}
 float len2()const{return x*x+z*z;}
};
inline float sq(float a){return a*a;}
inline float hash(uint32_t h){
 h=(h^(h>>16))*0x7feb352d; h=(h^(h>>15))*0x846ca68b; h=h^(h>>16);
 return float(int32_t(h))*(1.f/2147483648.f);
}
inline float ease(float t){return t*t*(3-2*t);}
inline float noise(P p){
 float i=floorf(p.x),j=floorf(p.z);
 uint32_t x=729013,y=504302003,h=uint32_t(int(i))*x+uint32_t(int(j))*y;
 float u=ease(p.x-i),v=ease(p.z-j);
 return mix(mix(hash(h),hash(h+x),u),mix(hash(h+y),hash(h+y+x),u),v);
}
inline P next(P p){return {p.x*1.73f-p.z*1.17f+.011f,p.x*1.17f+p.z*1.73f+55.74f};}
inline float field(P p,int n=6,float k=.53f){
 float sum=0,w=1;
 for(int i=0;i<n;i++){sum+=noise(p)*w;p=next(p);w*=k;}
 return sum;
}
inline P bend(P p,int n=4){return {field(p,n),field(p+P(13.52,77.17),n)};}
inline float ridge(P p){
 float sum=0,w=1;
 for(int i=0;i<6;i++){
  float t=1-fabsf(noise(p)); t*=t;
  sum+=t*w;w*=.42f*(1.f+t*.43f);p=next(p);
 }
 return sum;
}
inline float whirl(P& uv, P q, P c, float r, float k){
 P d=q-c;
 float u=d.len2()/(r*r), theta=k*std::max(0.f,(1-u*.24f)/(1+u*1.2f));
 float a=sinf(theta),b=cosf(theta)-1;
 uv=uv+P(d.x*b-d.z*a,d.z*b+d.x*a);
 return u;
}
inline float cloud(P p){
 // Long jet stream fronts, island-scale vortices, broken cloud streets.
 P q=p+bend(p*71,4)*.0022f;
 P uv=q;
 float cyclone=whirl(uv,q,{.275,.226},.167,5.4);
 float typhoon=whirl(uv,q,{-.467,-.305},.137,-4.6);
 whirl(uv,q,{-.294,.336},.119,3.8);
 whirl(uv,q,{.07,-.166},.09,-3.7);
 whirl(uv,q,{.695,-.373},.224,3.55);
 whirl(uv,q,{-.023,.814},.315,-3.45);
 whirl(uv,q,{-.907,.015},.194,-4.8);
 whirl(uv,q,{.294,-.839},.315,3.84);
 float eye=sqrtf(std::min(cyclone,typhoon));
 P b=uv+bend(uv*11.f,4)*.024f + bend(p*37.f,4)*.008f;
 P s={11*b.x+3*b.z,32*b.z-3*b.x};
 float clouds=field(s+P(22.31,25.6),6,.66f)*.81f + field(p*47.f,5,.62f)*.40f;
 float veil=field({uv.x*12.f,uv.z*80.f},5,.58f);
 float macro=field(uv*4.8f+P(15.75,26.2),3);
 float front=fabsf(field({6*uv.x,9.6f*uv.z},5));
 float cover=clouds*.56f+macro*.35f-front*.32f+.125f;
 cover+=smooth(.92,.06,eye)*.79f+smooth(.25,.085,eye)*.33f;
 float density=smooth(-.12,.97,cover);
 density+=smooth(-.4,1.1,veil)*smooth(.25,.04,front)*.24f;
 float cirrus=smooth(.39f,1.68f,field(p*50.f,5,.63f));
 density+=.24f*cirrus*smooth(.17f,.56f,macro);
 return sat(density)*smooth(.016,.057,eye);
}
inline float continental(P p){
 P q=p+bend(p*3.75f,6)*.041f;
 float h=field(q*4.4f+P(131.627,27.75),10,.595f)*.73f;
 float arc=smooth(.88,.10,(q-P(-.23,.195)).len2()*3.3f);
 float shelf=smooth(.72,.10,(q-P(.52,-.28)).len2()*5.f);
 return h+arc*.435f+shelf*.33f-.314f;
}
struct Height{float land,mountain;};
inline Height terrain(P p){
 float h=continental(p);
 if(h<=-.02f) return {h,0};
 P u=p+bend(p*22.f,3)*.007f;
 float m=ridge(u*27.f+P(.24,3.f))*.6f;
 float r=smooth(.45,0,fabsf(field(p*6.71f+P(3,1),4)));
 return {h,m*mix(.18f,1.f,r)*smooth(.0,.38,h)};
}
inline float town(P p,float altitude,float mountain){
 // Power follows natural harbours, valley floors, and long filaments.
 float coast=smooth(.35,.03,altitude);
 float net=field(p*48.f+P(123.6,421.3),4);
 float rural=field(p*8.f+P(0,17),3);
 float fine=noise(p*736);
 float highway=fabsf(field(p*66.f,4));
 float dist=net+.47f*rural+.395f*coast-.77f;
 float density=smooth(-.29,.51,dist);
 float route=smooth(.122,0,highway)*smooth(-.63,.13,dist)*.465f;
 float settlement=smooth(.34,1.02,fine)*smooth(-1,.1,dist);
 float light=.32f*density+(.54f+fine*.86f)*density+.92f*route+settlement*.56f;
 light*=smooth(.43,.076,mountain);
 return sat(light);
}
inline uint8_t byte(float a){return uint8_t(sat(a)*255.f+.5f);}
struct Pixel{uint8_t r,g,b,water,cloud,relief,city,sparkle;};
int make(int N,const char* path,float zoom=1){
 int size=N*N;
 std::vector<Height> land(size);
 std::vector<float> clouds(size);
 std::vector<Pixel> map(size);
 float step=2.88f/(zoom*N);
 #pragma omp parallel for schedule(dynamic,16)
 for(int j=0;j<N;j++)for(int i=0;i<N;i++){
  P p((i+.5f-N*.5f)*step,(j+.5f-N*.5f)*step);
  int k=j*N+i;
  if(p.len2()>2.15f) continue;
  land[k]=terrain(p);clouds[k]=cloud(p);
  if(zoom>1){
   float density=clouds[k];
   float breakup=field(p*1280.f,4,.62f);
   float curl=field({p.x*690.f,p.z*1250.f},4,.64f);
   clouds[k]=sat(density+((.17f*breakup+.11f*curl)*smooth(.0f,.32f,density)));
   land[k].mountain+=.035f*field(p*960.f,4,.63f)*smooth(.0f,.2f,land[k].land);
  }
 }
 #pragma omp parallel for schedule(dynamic,32)
 for(int j=0;j<N;j++)for(int i=0;i<N;i++){
  P p((i+.5f-N*.5f)*step,(j+.5f-N*.5f)*step);
  if(p.len2()>2.15f) continue;
  int k=j*N+i;
  auto index=[&](int a,int b){return std::max(0,std::min(size-1,a+N*b+k));};
  float h=land[k].land,m=land[k].mountain;
  float shade=(land[index(1,-1)].mountain-land[index(-1,1)].mountain);
  float hashy=hash(uint32_t(k));
  float surf=noise(p*243.f);
  V c;float water=0,city=0;
  if(h<0.f){
   float shallow=smooth(-.34f,0.f,h);
   float reef=smooth(-.102f,.0f,h);
   c=mix(rgb(0x06265c),rgb(0x07639a),shallow*shallow);
   c=mix(c,rgb(0x18d8cd),reef*reef);
   c+=V(.025,.09,.112)*(noise(p*12.f)*.54f+.34f*surf*shallow);
   water=.56f+.22f*surf+.22f*hashy;
  }else{
   float climate=field(p*4.31f+P(2.57f,31.48f),6);
   float forest=.49f+.4f*field(p*18.32f+P(1,8.5),5,.67f);
   V green=mix(rgb(0x174e43),rgb(0x7ca047),sat(forest));
   V ochre=mix(rgb(0xc18b55),rgb(0xffd69b),sat(.39f+forest*.45f));
   c=mix(green,ochre,smooth(-.27f,.51f,climate));
   c=mix(c,rgb(0xa39b85),smooth(.12,.51,m)*.78f);
   c=mix(c,rgb(0xeaf6f3),smooth(.44,.75,m));
   c=mix(c,rgb(0xe2cf9b),.27f*smooth(.053f,0,h));
   c*=.90f+.09f*surf+.061f*hashy+std::max(-.38f,std::min(.44f,shade*1.7f));
   city=town(p,h,m);
  }
  float d=clouds[k];
  float a=clouds[index(-1,1)],b=clouds[index(-2,4)];
  if(zoom>1) b=.47f*b+.28f*clouds[index(-5,9)]+.25f*clouds[index(-10,17)];
  float slope=(clouds[index(1,-1)]-a)*.23f;
  float cloudlight=sat(.85f+slope+.115f*d+.037f*hashy-.17f*b);
  c*=1.f-.36f*b-.12f*a;
  map[k]={byte(c.x),byte(c.y),byte(c.z),byte(water),byte(d),byte(cloudlight),byte(city),byte(.5f+.5f*hashy)};
 }
 FILE* f=fopen(path,zoom>1?"ab":"wb");if(!f)return 1;
 fwrite(&N,sizeof(N),1,f);fwrite(map.data(),sizeof(Pixel),size,f);fclose(f);
 return 0;
}
}
int main(int argc,char** argv){
 const char* path=argc>2?argv[2]:"globe.dat";
 int n=argc>1?atoi(argv[1]):4096;
 if(globe_make::make(n,path))return 1;
 return globe_make::make(n/2,path,16);
}
