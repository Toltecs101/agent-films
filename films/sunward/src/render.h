// Sunward | perspective correct floating-origin software renderer
#pragma once
#include "common.h"
#include <cstring>
#include <string>
#include <array>
#include <cstdlib>
#include <omp.h>
#include <chrono>
using std::min;using std::max;using std::vector;
float sq(float x){return x*x;}
float p4(float x){return sq(sq(x));}
float p8(float x){return sq(p4(x));}
float p16(float x){return sq(p8(x));}
float frac(float x){return x-floorf(x);}
V vmax(V a,float m){return {max(a.x,m),max(a.y,m),max(a.z,m)};}
V vmin(V a,float m){return {min(a.x,m),min(a.y,m),min(a.z,m)};}
float mx(V v){return max(max(v.x,v.y),v.z);}
struct Rng{unsigned s;float f(){s=s*1664525u+1013904223u;return (s>>8)*(1.f/16777216.f);}float r(){return f()*2-1;}};
unsigned ihash(unsigned a){a^=a>>16;a*=0x7feb352d;a^=a>>15;a*=0x846ca68b;a^=a>>16;return a;}
struct Ray{
 V eye,R,U,F;float f; V at;
 void set(V origin,V target,float roll,float fl){
  eye=origin;at=target;F=norm(at-eye);V right=norm(cross(F,V(0,1,0)));V up=cross(right,F);
  R=right*cosf(roll)+up*sinf(roll);U=cross(R,F);f=fl;
 }
};
struct Hit{V n;int i;};
struct LightDot{V a,b,c;float r;};
struct Spot{V p,c;float power,r;};
struct Frame{
 int w,h,n;Ray cam; float t;
 vector<Hit> hits;vector<float> z;vector<M> mats;vector<V> pix;
 vector<LightDot> dots;vector<Spot> lights;
 V offset,light,flash,solarP,ro,solDir;
 float reveal,fog,rad,air,solarR,cloud,fly;
 int tris;
 void init(int W,int H){w=W;h=H;n=w*h;
 hits.resize(n);pix.resize(n);z.resize(n);mats.reserve(150000);}
 void reset(float sec){t=sec;offset=0;tris=0;dots.clear();lights.clear();mats.clear();std::fill(z.begin(),z.end(),0.f);}
 V screen(V a) const{V d=a-cam.eye;return V(dot(d,cam.R),-dot(d,cam.U),dot(d,cam.F));}
 V project(V v)const{float iz=1/v.z;return {w*.5f+v.x*cam.f*iz,h*.5f+v.y*cam.f*iz,iz};}
 V ray(float x,float y)const{return cam.F+(cam.R*(x-w*.5f)-cam.U*(y-h*.5f))/cam.f;}
};
thread_local Frame fr;
constexpr float nearClip=.025f;
bool visible(V c,float r){V a=fr.screen(c+fr.offset);return a.z>-r&&fabsf(a.x)<a.z*fr.w*.5f/fr.cam.f+r*1.45f&&fabsf(a.y)<a.z*fr.h*.5f/fr.cam.f+r*1.45f;}
float pixelSize(V c,float size){return size*fr.cam.f/max(nearClip,dot(c+fr.offset-fr.cam.eye,fr.cam.F));}
static inline void raster(V a,V b,V c,V na,V nb,V nc,M m){
 a=fr.project(a);b=fr.project(b);c=fr.project(c);
 float l=min(a.x,min(b.x,c.x)),r=max(a.x,max(b.x,c.x)),top=min(a.y,min(b.y,c.y)),bottom=max(a.y,max(b.y,c.y));
 if(l>=fr.w||r<0||top>=fr.h||bottom<0)return;
 int x0=max(0,int(ceilf(l-.5f))),x1=min(fr.w-1,int(floorf(r-.5f))),y0=max(0,int(ceilf(top-.5f))),y1=min(fr.h-1,int(floorf(bottom-.5f)));if(x0>x1||y0>y1)return;
 float dx1=b.x-a.x,dy1=b.y-a.y,dx2=c.x-a.x,dy2=c.y-a.y;
 float det=dx1*dy2-dy1*dx2;
 if(fabsf(det)<1.e-6f)return;
 float id=1.f/det;float ux=dy2*id,uy=-dx2*id,vx=-dy1*id,vy=dx1*id;
 int mi=fr.mats.size();fr.mats.push_back(m);
 na*=a.z;nb=nb*b.z-na;nc=nc*c.z-na;
 b.z-=a.z;c.z-=a.z;
 for(int y=y0;y<=y1;++y){
  float Y=y+.5f-a.y,u0=uy*Y,v0=vy*Y;
  int o=y*fr.w;
  for(int x=x0;x<=x1;++x){float X=x+.5f-a.x;
   float u=ux*X+u0,v=vx*X+v0;
   if((u>=-.00003f)&(v>=-.00003f)&(u+v<=1.00003f)){
    float d=a.z+b.z*u+c.z*v;
    if(d<=fr.z[o+x])continue;
    fr.z[o+x]=d;
    fr.hits[o+x]={na+nb*u+nc*v,mi};
   }
  }
 }
}
void tri(V a,V b,V c,V na,V nb,V nc,M m){
 ++fr.tris;a=fr.screen(a+fr.offset);b=fr.screen(b+fr.offset);c=fr.screen(c+fr.offset);
 if(min(a.z,min(b.z,c.z))>=nearClip){raster(a,b,c,na,nb,nc,m);return;}
 if(max(a.z,max(b.z,c.z))<nearClip)return;
 V ps[]={a,b,c},ns[]={na,nb,nc},op[5],on[5];int k=0;
 for(int i=0;i<3;i++){int j=(i+1)%3;bool I=ps[i].z>nearClip,J=ps[j].z>nearClip;
  if(I){op[k]=ps[i];on[k++]=ns[i];}
  if(I!=J){float f=(nearClip-ps[i].z)/(ps[j].z-ps[i].z);op[k]=mix(ps[i],ps[j],f);on[k++]=mix(ns[i],ns[j],f);}}
 for(int i=2;i<k;i++)raster(op[0],op[i-1],op[i],on[0],on[i-1],on[i],m);
}
void tri(V a,V b,V c,M m){V n=norm(cross(b-a,c-a));tri(a,b,c,n,n,n,m);}
void tube(V a,V b,float r,M m,int n){
 V d=norm(b-a),s=norm(cross(d,fabsf(d.y)<.94f?V(0,1,0):V(1,0,0))),u=cross(s,d),q=s;
 for(int i=1;i<=n;i++){float h=TAU*i/n;V p=cosf(h)*s+sinf(h)*u;quad(a+q*r,a+p*r,b+p*r,b+q*r,q,p,p,q,m);q=p;}
}
void ball(V c,V r,M m,int n){
 V a[256],b[256],ns[256];n=min(n,255);
 for(int j=0;j<=n;j++){a[j]=c+V(0,-r.y,0);b[j]=V(0,-1,0);float q=j*TAU/n;ns[j]=V(cosf(q),0,sinf(q));}
 for(int i=1;i<=n/2;i++){float d=(i*1.f/(n/2)-.5f)*PI;
 V prev,preN,old,oldN;for(int j=0;j<=n;++j){
  V v=ns[j]*cosf(d)+V(0,sinf(d),0),p=c+r*v,normal=norm(V(v.x/r.x,v.y/r.y,v.z/r.z));
  if(j)quad(old,a[j],p,prev,oldN,b[j],normal,preN,m);
  old=a[j];oldN=b[j];a[j]=prev=p;b[j]=preN=normal;
 }}
}
void box(V c,V r,M m){
 r*=.5f;V a[8];for(int i=0;i<8;i++)a[i]=c+V(i&1?r.x:-r.x,i&2?r.y:-r.y,i&4?r.z:-r.z);
 for(int i=0;i<3;i++){int j=1<<i,k=1<<((i+1)%3);for(int p:{0,7})quad(a[p],a[p^j],a[p^j^k],a[p^k],m);}
}
void spark(V center,float radius,V color){if(visible(center,radius))fr.dots.push_back({center+fr.offset,center+fr.offset,color,radius});}
void streak(V a,V b,float radius,V color){fr.dots.push_back({a+fr.offset,b+fr.offset,color,radius});}
void drawDots(){
 for(auto &l:fr.dots){V a=fr.screen(l.a),b=fr.screen(l.b);
 if(min(a.z,b.z)<nearClip)continue;
 a=fr.project(a);b=fr.project(b);
 float r0=fr.cam.f*l.r*a.z,rad=max(.98f,r0);
 if(rad>fr.w*3)continue;
 int x0=max(0,(int)(min(a.x,b.x)-rad)),x1=min(fr.w-1,(int)(max(a.x,b.x)+rad));
 int y0=max(0,(int)(min(a.y,b.y)-rad)),y1=min(fr.h-1,(int)(max(a.y,b.y)+rad));
 if(x0>x1||y0>y1)continue;
 V color=l.c*min(1.f,r0/rad);V ab=b-a;float ll=1.f/(ab.x*ab.x+ab.y*ab.y+1.e-6f),inv=1/sq(rad);
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
  float X=x+.5f-a.x,Y=y+.5f-a.y;float f=sat((X*ab.x+Y*ab.y)*ll);
  int i=y*fr.w+x;if(fr.z[i]>a.z+ab.z*f+l.r*.2f*a.z*a.z)continue;
  float h=(sq(X-f*ab.x)+sq(Y-f*ab.y))*inv;if(h<1)fr.pix[i]+=color*sq(1-h);
 }
 }
}
