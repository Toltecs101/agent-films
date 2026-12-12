#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <vector>
const float PI=3.141592654f, TAU=2*PI;
struct V{
 float x,y,z;
 constexpr V(float a=0):x(a),y(a),z(a){}
 constexpr V(float a,float b,float c):x(a),y(b),z(c){}
 V operator-()const{return {-x,-y,-z};}
 V& operator+=(V b){x+=b.x;y+=b.y;z+=b.z;return *this;}
 V& operator-=(V b){x-=b.x;y-=b.y;z-=b.z;return *this;}
 V& operator*=(float f){x*=f;y*=f;z*=f;return *this;}
};
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
inline V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};}
inline V operator*(float b,V a){return a*b;}
inline V operator/(V a,float b){return a*(1.f/b);}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return sqrtf(dot(a,a));}
inline V norm(V a){return a*(1.f/sqrtf(dot(a,a)+1.e-20f));}
inline float sat(float x){return std::min(1.f,std::max(0.f,x));}
inline float smooth(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline V mix(V a,V b,float k){return a+(b-a)*k;}
inline float mix(float a,float b,float k){return a+(b-a)*k;}
inline V rgb(int c){return V(c>>16,(c>>8)&255,c&255)/255.f;}
inline V rx(V a,float r){float c=cosf(r),s=sinf(r);return {a.x,c*a.y-s*a.z,s*a.y+c*a.z};}
inline V ry(V a,float r){float c=cosf(r),s=sinf(r);return {c*a.x+s*a.z,a.y,c*a.z-s*a.x};}
inline V rz(V a,float r){float c=cosf(r),s=sinf(r);return {c*a.x-s*a.y,s*a.x+c*a.y,a.z};}
// display sRGB 0..1. metal=0..1. emit=0 diffuse, 1 unlit, >1 glow. rough=0..1.
struct M{
 V color;float metal,emit,rough;int id;
 M(V c=V(1),float m=0,float e=0,float r=.45f,int i=0):color(c),metal(m),emit(e),rough(r),id(i){}
 M(int c,float m=0,float e=0,float r=.45f,int i=0):M(rgb(c),m,e,r,i){}
};
void tri(V a,V b,V c,M mat); // two-sided flat
void tri(V a,V b,V c,V na,V nb,V nc,M mat); // smooth, normals outward
inline void quad(V a,V b,V c,V d,M mat){tri(a,b,c,mat);tri(c,d,a,mat);}
inline void quad(V a,V b,V c,V d,V na,V nb,V nc,V nd,M mat){tri(a,b,c,na,nb,nc,mat);tri(c,d,a,nc,nd,na,mat);}
void tube(V a,V b,float r,M m,int n=8); // open, smooth
void ball(V p,V radii,M m,int n=16); // n longitudes, n/2 latitudes
void box(V p,V fullSize,M m);
void spark(V center,float radius,V hdrColor); // soft additive blob, radius metres
bool visible(V center,float radius); // sphere frustum
float pixelSize(V center,float size); // apparent pixels at final render
