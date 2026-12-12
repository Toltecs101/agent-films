#pragma once
#include "direction.h"
#include "clouds.h"
inline float ao(int x,int y,float z){
 int i=y*fr.w+x;
 int r=(int)min(15.f,max(1.5f,.009f*fr.cam.f*z));
 if(x<r||x+r>=fr.w||y<r||y+r>=fr.h)return 1;
 float a=0;
 for(int o:{-r,r,-fr.w*r,fr.w*r}){
  float e=fr.z[i+o]/z-1;a+=sat(e*118-0.4f)*sat(1-e*3.25f);
 }
 return 1-.081f*a;
}
inline V surface(V p,V n,V v,M m,float z,int x,int y){
 float nv=dot(n,v);if(nv<0){n=-n;nv=-nv;}
 if(m.id>=10)return facade(p+V(0,alt,0),n,v,m);
 if(m.emit>=1)return m.color*m.emit;
 float rough=m.rough,k=m.metal;
 if(m.id>0&&z>.36){
  float u=dot(p,V(1,.253f,.61f)),w=dot(p,V(-.125f,1,.277f));
  float pat=sinf(2067*u)*sinf(1983*w);
  float f=sat((fr.cam.f*z-320)*.0012f);
  if(m.id==1){rough+=f*.078f*pat;m.color*=1+.038f*pat*f;}
  if(m.id==2||m.id==3){m.color*=1+.117f*pat*f;n=norm(n+V(.06,-.037,.014)*(f*pat));}
 }
 V ref=n*(nv*2)-v;
 V L=fr.light;float nl=dot(n,L),rl=sat(dot(ref,L));float rim=p4(1-nv);
 V c=m.color;
 float lev=ref.y+.082f*ref.z;
 V mapped=mix(V(.095,.093,.235),V(.537,.36,.407),smooth(-.52,-.11,lev));
 mapped=mix(mapped,V(1.19,.754,.375),smooth(-.12f,.06f,lev));
 mapped=mix(mapped,V(.228,.471,.867),smooth(.078,.46,lev));
 mapped+=V(.417,.407,.379)*smooth(.5,1,lev);
 float spec=p8(rl);spec=sq(spec)*mix(sq(p16(rl)),.73f,rough)+.58f*p16(p8(rl));
 float strip=smooth(.946,1.f,fabsf(ref.x))*smooth(-.45,.19,ref.y);
 float line=p8(sat(1-fabsf(lev-.115f)*1.34f));
 float trim=p8(sat(dot(ref,V(.695,.312,-.646))));
 float cool=p4(sat(dot(n,V(.802,.408,-.438))));
 float red=p4(sat(dot(n,V(-.723,.098,-.677))));
 V d=V(.236f,.277f,.434f)+V(.15f,.16f,.23f)*n.y+V(.84,.675,.45)*sat(.87f*nl+.11f);
 V col=c*d*(.97f-.37f*k)+mapped*(c*(k*.741f)+V(.06f+.16f*rim));
 col+=(V(1,.753,.471)*spec*1.84f+V(.91,.833,.763)*(strip+line*.81f)+V(.22,.716,1.421)*trim)*(V(.092f+.22f*rim)+c*k);
 col+=V(.091,.611,1.1)*cool*(.41+rim)+V(1,.279,.116)*red*(.47+rim);
 col+=rim*mix(V(1,.358,.156),V(.118,.621,.965),sat(.5f+n.x))*mix(.368f,.813f,k);
 if(z>.029f){
  for(auto &l:fr.lights){
    V delta=l.p-p;float r2=dot(delta,delta)+.00001f;V dr=delta/sqrtf(r2);
    float atten=l.power*sq(l.r)/(sq(l.r)+r2);
    float f=sat(dot(n,dr));float b=p8(sat(dot(ref,dr)));
    col+=l.c*(atten*(c*(1.1f*f+.125f)+V((.135f+.65f*k)*b+rim*.338f)));
  }
  col*=ao(x,y,z);
 }
 return mix(col,c,m.emit);
}
inline V back(V rd){
 auto u=firmament::uv(rd);
 V a,b;
 if(fr.air<1)a=firmament::sample(u,0);
 if(fr.air>0)b=planet(fr.ro,rd,fr.solDir,firmament::sample(u,1),fr.t);
 return mix(a,b,fr.air);
}
void shade(){
 V sun=fr.screen(fr.solarP),sp=fr.project(sun);
 float S=fr.cam.f*fr.solarR/max(nearClip,sun.z);
 float ir=1.f/S;
 bool real=fr.reveal>0&&sun.z>nearClip;
 const int w=fr.w;
 for(int y=0;y<fr.h;y++){
 for(int x=0;x<w;x++){
  int i=y*w+x;
  float z=fr.z[i]; V d=fr.ray(x+.5f,y+.5f),rd=norm(d);V c;
  if(z>0){
   V p=fr.cam.eye+d/z;Hit h=fr.hits[i];V n=norm(h.n);
   c=surface(p,n,-rd,fr.mats[h.i],z,x,y);
   if(z<.04){
     float a=fr.fog/z;
     V fogCol=mix(V(.296,.271,.555),V(1,.595,.451),smooth(-.301,.108,rd.y));
     fogCol=mix(fogCol,back(rd),smooth(.31,1.678,a)*.97f);
     c=mix(c,fogCol,sat(a/(1+a)+.24f*smooth(.25,1.7,a)));
     c=mix(c,back(rd),smooth(405,881,alt));
   }
  }else c=back(rd);
  if(z<.032f && ((fr.t>9.42f&&fr.t<15.49f)||(fr.t>42.62f&&fr.t<46.135f))) c=cloudscape::veil(c,rd);
  if(real){
   float sx=(x+.5f-sp.x)*ir,sy=(sp.y-y-.5f)*ir;
   float rr=sx*sx+sy*sy;
   if(rr<5.29f){
    float front=sun.z-fr.solarR*sqrtf(max(0.f,1.f-rr));
    if(front*z<1.f){
     V g=solar(sx,sy,fr.t,c);
     c=mix(c,g,fr.reveal*smooth(5.29f,4.45f,rr));
     if(rr<1&&fr.reveal>.8f)fr.z[i]=1.f/front;
    }
   }
  }
  fr.pix[i]=c;
 }
 }
}
