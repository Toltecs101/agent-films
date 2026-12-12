// SUNWARD • articulated ceremonial suit, sculpted in metres.
// y is up, chest faces +z. No accumulated pose or cloth state.
#pragma once
#include "common.h"
#include <array>
namespace sunward {
constexpr float PIh = 3.14159265359f, TAUh=PIh*2;
inline float sq(float x){return x*x;}
inline float unit(float x){return x<0?0:x>1?1:x;}
inline float rise(float a,float b,float t){float u=unit((t-a)/(b-a));return u*u*(3.f-2*u);}
inline float bell(float a,float b,float t){float u=unit((t-a)/(b-a));return 16*sq(u*(1-u));}
inline float patch(float a,float b,float c,float d,float t){return rise(a,b,t)*(1-rise(c,d,t));}
inline float ler(float a,float b,float t){return a+(b-a)*t;}
inline float pulse(float t,float k=1){return sinf(t*TAUh/48*k);}
inline V blend(V a,V b,float u){return a+(b-a)*u;}
inline V star(float t){
 V p=blend({0,.85,.635},{0,.56,.51},rise(35.5,38.8,t));
 p.y+=.011f*pulse(t,14)*bell(38,42,t);
 p=blend(p,{0,.47,.31},rise(40.5,43,t));
 return blend(p,{0,.43,.175},rise(43,45.5,t));
}
struct Gesture {
 float t,open,launch,soar,show,summon,strain,hold,close,rest,headPitch,headYaw,headTilt;
 Gesture(float t):t(t){
  open=patch(2.7,6.3,6.5,7.3,t);
  launch=patch(6.3,7.1,7.15,7.88,t);
  soar=patch(7.17,7.95,14.4,17.6,t);
  show=patch(15.5,18.1,18.2,21.5,t);
  summon=patch(16.5,21.4,31.5,35.5,t);
  strain=bell(21,31,t);
  hold=patch(31.5,35.5,45.4,47.8,t);
  close=rise(18,21,t)*(1-rise(44.7,47.4,t));
  rest=rise(45,47.8,t);
  headPitch=.10f-.21f*rise(.35f,2.4f,t)-.055f*open+.31f*launch-.65f*soar-.48f*patch(15.5,19,32.3,35.9,t)+.33f*patch(34,38.8,43.3,46.7,t)+.21f*rise(45.7,48,t)+.018f*pulse(t,8);
  headYaw=.21f*bell(.3,5.8,t)-.14f*bell(3,8,t)+.12f*bell(8,15,t)-.30f*bell(14,20,t)+.07f*bell(26,33,t)-.10f*bell(36,43,t)+.035f*pulse(t,4);
  headTilt=.026f*pulse(t,5)-.09f*show+.05f*launch;
 }
 V palm(int s)const{
  V p={s*(.36f+.009f*pulse(t+s,10)), -.088f+.018f*pulse(t,8),.13f+.024f*s};
  p=blend(p,{s*.785f,.32f+.048f*s,.15f},open);
  p=blend(p,{s*.257f,.245f,.25f},launch);
  p=blend(p,s<0? V{-.39,-.088,-.18}: V{.247,1.187,.15},soar);
  if(s>0)p.z+=.205f*bell(7.12,7.98,t);
  p=blend(p,{s*.63f,.41f+.097f*s,.30f},show);
  float wave=.014f*pulse(t+s,14)+strain*(.014f*pulse(t,31)+.004f*pulse(t,107));
  p=blend(p,{s*(.40f+wave+.105f*bell(21.3,24.9,t)),.99f+wave-.119f*bell(25.1,27.9,t),.48f-.13f*bell(25.1,27.9,t)},summon);
  float up=rise(42.8,45.2,t);
  V n=star(t)+V{s*(.113f-.027f*up),-.076f+.023f*up,.008f+.035f*up};
  p=blend(p,n,hold);
  return p;
 }
};
struct Suit {
 Gesture g;
 int lod;
 float t;
 const M gilt={0xFFC259,.88,0,.20,1}, copper={0xAC5C20,.72,0,.36,1}, shine={0xFFE189,.82,0,.17,1},
    lapis={0x142751,.49,0,.23,1}, jet={0x080D21,.31,0,.35,1}, ink={0x122551,.24,0,.52,2},
    navy={0x164993,.51,0,.25,1},pearl={0xF8F1DC,.35,0,.28,1}, shadow={0x263E72,.39,0,.38,2},
    linen={0xA91B32,.05,0,.61,3},red={0xE82725,.12,0,.4,3},
    teal={0x02EFFF,.1,1.65,.17},ice={0xBFFFFB,.1,1.75,.15};
 Suit(float t,int l):g(t),lod(l),t(t){}
 int n(int a,int b,int c){return lod==0?a:lod==1?b:c;}
 template<class F> void grid(int w,int h,M m,F f,bool inv=false,bool wrap=false){
  V last[130],mid[130],next[130],ln[130],mn[130];
  const float dx=1.f/w,dy=1.f/h;
  for(int j=-1;j<=h;j++){
   int v=std::min(h,j+1);
   for(int i=0;i<=w;i++)next[i]=f(i*dx,v*dy);
   if(j>=0){
    for(int i=0;i<=w;i++){
     V du=mid[i==w?(wrap?1:w):i+1]-mid[i==0?(wrap?w-1:0):i-1];
     V dv=next[i]-(j>0?last[i]:mid[i]);
     mn[i]=norm(cross(du,dv))*(inv?-1.f:1.f);
    }
    if(j>0)for(int i=0;i<w;i++)
      quad(last[i],last[i+1],mid[i+1],mid[i],ln[i],ln[i+1],mn[i+1],mn[i],m);
   }
   for(int i=0;i<=w;i++){if(j>=0){last[i]=mid[i];ln[i]=mn[i];} mid[i]=next[i];}
  }
 }
 template<class F> void braid(int k,float r,M m,F f,int res=0){
  V p=f(0);V last; V tangent,tgt;
  for(int i=0;i<=k;i++){
    V next=i<k?f(float(i+1)/k):p;
    V axis=norm(next-(i?last:p));
    V side=i?norm(tangent-axis*dot(tangent,axis)):norm(cross(axis,fabsf(axis.z)>.96f?V(0,1,0):V(0,0,1)));
    V top=cross(axis,side);
    V a=side;
    int div=res?res:n(3,4,6);
    if(i) {
     V b=tangent;
     for(int q=1;q<=div;q++){
      float ph=TAUh*q/div;
      V a2=side*cosf(ph)+top*sinf(ph),b2=tangent*cosf(ph)+tgt*sinf(ph);
      quad(last+b*r,last+b2*r,p+a2*r,p+a*r,b,b2,a2,a,m);
      a=a2;b=b2;
     }
    }
    last=p;p=next;tangent=side;tgt=top;
  }
 }
 struct Knot{float y,w,d,z;};
 template<int N> V profile(const Knot (&p)[N],float y){
   int k=0; while(k<N-2&&y>=p[k+1].y)k++;
   auto A=[](Knot a){return V{a.w,a.d,a.z};};
   int a=std::max(0,k-1),b=std::min(N-1,k+2);
   float h=p[k+1].y-p[k].y,u=unit((y-p[k].y)/h);
   V m0=(A(p[k+1])-A(p[a]))*(h/(p[k+1].y-p[a].y)),m1=(A(p[b])-A(p[k]))*(h/(p[b].y-p[k].y));
   return blend(A(p[k]),A(p[k+1]),sq(u)*(3-2*u))+(m0*(1-u)-m1*u)*(u*(1-u));
 }
 V face(float a,float y,float h){
   static const Knot prof[]={{.67,.008,.014,.079},{.68,.035,.05,.064},{.703,.065,.087,.033},
    {.735,.085,.105,.018},{.771,.098,.117,.012},{.81,.101,.119,.012},{.855,.104,.116,.014},{.89,.096,.104,.012},{.921,.076,.078,.012},{.94,.045,.045,.012},{.948,.004,.004,.012}};
   V d=profile(prof,y);float c=cosf(a),s=sinf(a);
   float front=std::max(c,0.f);
   float boost=.016f*bell(.698,.83,y)*expf(-21*sq(s))*front-.005f*bell(.763,.846,y)*sq(sinf(3*a))*front;
   V pos={(d.x+h)*s, y, d.z+(d.y+h)*c+boost};
   return V{0,.731,.015}+rz(ry(rx(pos-V{0,.765,.015},g.headPitch),g.headYaw),g.headTilt);
 }
 void mask(){
   grid(n(16,32,64),n(11,24,45),lapis,[&](float u,float v){return face(u*TAUh,.67f+.278f*v,0);},false,true);
   for(int s:{-1,1}){
    auto eye=[&](float u,float v,float pad,float h){
     float a=ler(.113f-pad*6,1.102f+pad*14,u);
     float y=.801f+.034f*u*u+.008f*u;
     float bul=powf(std::max(0.f,sinf(u*PIh)),.8f);
     return face(s*a,y+(.010f+pad)*(2*v-1)*bul-.001f*bul,h+.002f*bul*(1-sq(v*2-1)));
    };
    grid(n(7,16,31),n(2,5,9),gilt,[&](float u,float v){return eye(u,v,.009,.005);},s<0);
    grid(n(7,16,31),n(2,5,9),jet,[&](float u,float v){return eye(u,v,.005,.0062);},s<0);
    grid(n(7,16,31),n(2,4,8),teal,[&](float u,float v){return eye(u,v,.0,.0072);},s<0);
    grid(n(7,16,31),n(2,3,5),ice,[&](float u,float v){return eye(u,v,-.004,.008);},s<0);
    auto brow=[&](float u,float v,float h){
      float a=.011f+u*1.86f,y=.793f+.108f*powf(u,.53f)+.008f*sinf(PIh*u);
      return face(s*a,y+(.046f+.023f*cosf(PIh*u))*(1-u*.84f)*v,h+.005f*sinf(PIh*v));
    };
    grid(n(9,21,37),n(3,6,12),pearl,[&](float u,float v){return brow(u,v,.004);},s<0);
    for(float v:{.0f,1.f})braid(n(8,20,34),v?.0018:.0033,gilt,[&](float u){return brow(u,v,.005);});
    for(int k=0;k<3;k++){
      auto sweep=[&](float u,float v){
       float a=.161f+.11f*k+u*(1.88f+.14f*k)-.082f*v;
       float y=.772f-.024f*k+.027f*u+.078f*sq(sinf(u*1.49f));
       return face(a*s,y+(.013f-.001f*k)*v*(1-u)*(.09f+.91f*rise(.0f,.152f,u))+.005f*(1-u),.003f+.0028f*sinf(v*PIh));
      };
      grid(n(7,16,29),n(2,4,6),k==0?gilt:k==1?navy:copper,sweep,s<0);
      if(lod>0)braid(n(6,14,24),.00125,shine,[&](float u){return sweep(u,1);});
    }
    // The fluted goldwork shares the long curve of the white glass brow.
    if(lod)for(int j=0;j<3;j++){
      auto line=[&](float u){
        float v=.08f+.17f*j+.21f*u;
        return brow(.064f+.858f*u,v,.0045f);
      };
      braid(n(4,10,20),j?.00063f:.00115f,j?copper:gilt,line,n(3,3,4));
    }
    // Fine lattice under the cowl, with six engraved channels and flush pointed cheek borders.
    if(lod)for(int j=0;j<5;j++){
      auto vent=[&](float u){
        float a=.038f+.048f*j+.20f*u;
        float y=.773f-.071f*u+.009f*j*(1.f-.67f*u);
        return face(s*a,y,.00115f);
      };
      braid(n(5,7,12),.00094f,j==0?copper:lapis,vent,5);
    }
    // A small swept crest that breaks the temple outline when seen from the front.
    for(int j=0;j<3;j++){
      auto vane=[&](float u,float v){
        float q=1.18f+u*.635f;
        float y=.803f+.050f*(1-j)+.055f*u+.014f*u*u;
        float r=.0005f+.005f*sinf(PIh*u)+.030f*u+.0035f*sinf(v*PIh);
        V a=face(s*q,y+.033f*v*(1-u),r);
        return a+rz(ry(rx(V{s*.022f*u,.018f*u,-.124f*u},g.headPitch),g.headYaw),g.headTilt);
      };
      grid(n(5,9,16),n(2,3,5),j==0?pearl:j==1?gilt:navy,vane,s<0);
      braid(n(5,9,16),.0021,gilt,[&](float u){return vane(u,0);});
    }
    auto jaw=[&](float u,float v){float a=1.55f*u;return face(s*a,.682f+.10f*u*u+v*(.011f+.015f*u),.004f+.004f*sinf(v*PIh));};
    grid(n(6,14,24),n(2,5,7),pearl,jaw,s<0);
    braid(n(6,14,22),.0026,gilt,[&](float u){return jaw(u,1);});
    for(int j=0;j<(lod?4:2);j++){
     auto crest=[&](float u,float v){
       float a=(.22f*j+.02f)+u*(2.45f-.15f*j);
       return face(s*a,.864f+.054f*sinf(PIh*.84f*u)+.008f*j+.009f*v*(1-u),.003f+.002f*sinf(PIh*v));
     };
     grid(n(6,14,26),n(2,3,5),j==0?gilt:navy,crest,s<0);
    }
   }
   auto crown=[&](float u,float v){
     float y=.783f+.164f*v;
     return face((u*2-1)*(.014f+.17f*v+.084f*bell(.24f,.74f,v)),y,.011f+.008f*(1-fabsf(u*2-1)));
   };
   grid(n(4,6,12),n(8,18,36),gilt,crown);
   for(float edge:{.0f,1.f})braid(n(6,16,26),.0016,shine,[&](float u){return crown(edge,u);});
   // Inset cabochon and an enamel rim.
   grid(n(4,6,12),n(5,10,18),jet,[&](float u,float v){
     return face((u*2-1)*(.104f*(1-fabsf(2*v-1))),.835f+.062f*v,.0194f+.0026f*(1-fabsf(u*2-1)));
   });
   grid(n(4,6,12),n(5,10,18),teal,[&](float u,float v){
     return face((u*2-1)*(.085f*(1-fabsf(2*v-1))),.841f+.052f*v,.0224f+.005f*(1-fabsf(u*2-1)));
   });
 }
 V body(float a,float y,float h){
   static const Knot profileBody[]={{-.105,.064,.068,-.015},{-.07,.139,.106,-.018},{.02,.175,.123,-.008},{.139,.147,.105,0},
    {.231,.154,.107,0},{.338,.194,.125,.0},{.435,.225,.141,.002},{.51,.246,.133,0},{.562,.217,.115,0},{.608,.129,.094,-.016},{.646,.084,.077,-.013},{.76,.078,.074,.001}};
   V d=profile(profileBody,y);float c=cosf(a),s=sinf(a),front=std::max(c,0.f);
   float pec=.027f*bell(.345,.571,y)*sq(sinf(a*2.84f))+.017f*bell(.091,.378,y)*sq(sinf(a*4.55f))*(.80f+.2f*cosf(75*y));
   return {(d.x+h)*s,y,d.z+(d.y+h)*c+pec*front};
 }
 void chest(){
   // Radial neck ribbing.
   if(lod)for(int index=0;index<18;index++){
     float a=index*TAUh/18.f;
     braid(n(6,8,13),.0018f,shadow,[&](float v){return body(a+.25f*v,.603f+.126f*v,.0013f);},4);
   }
   grid(n(20,36,64),n(23,36,50),ink,[&](float u,float v){return body(u*TAUh,-.105f+.865f*v,.0);},false,true);
   for(int s:{-1,1}){
    for(int k=0;k<4;k++){
     auto feather=[&](float u,float v){
      float a=.14f+(1.4f-.106f*k)*u;
      float y=.487f-.049f*k+.112f*rise(.0f,1.2f,u)+.024f*sinf(PIh*u)+(.061f-.006f*k)*(1-u*.94f)*v;
      return body(s*a,y,.010f+.008f*sinf(v*PIh)+.003f*(4-k));
     };
     grid(n(8,16,27),n(2,4,6),k<2?pearl:k==2?navy:lapis,feather,s<0);
     braid(n(6,14,24),.004,gilt,[&](float u){return feather(u,0);});
    }
    for(int k=0;k<4;k++){
     auto ab=[&](float u,float v){
       float y=.281f-.065f*k+.041f*u+.057f*(1-u*.45f)*v;
       return body(s*(.034f+.71f*u),y,.003f+.010f*sinf(PIh*u)*sinf(PIh*v));
     };
     grid(n(6,12,17),n(3,6,8),k==0?shadow:ink,ab,s<0);
     if(lod)braid(n(5,10,16),.0017,copper,[&](float u){return ab(u,0);});
    }
    for(int j=0;j<3;j++){
     auto side=[&](float u,float v){
      return body(s*(.52f+.38f*u+.22f*j+.09f*v+.19f*sinf(u*PIh)),.338f-.301f*u,.004f+.003f*sinf(v*PIh));};
     grid(n(7,14,22),n(2,3,4),j==1?navy:gilt,side,s>0);
    }
   if(lod)for(int k=0;k<2;k++){
     braid(n(12,20,33),.0025f,k==1?copper:gilt,[&](float u){float U=.196f+.804f*u;return body(s*(.16f+1.28f*U),.483f-.043f*k+.113f*rise(0,1.2,U)+.024f*sinf(PIh*U)+.019f*(1-U),.028f);});
    }
   }
   auto collar=[&](float u,float v){float a=u*TAUh;return body(a,.522f+.055f*(1-cosf(a))+.088f*v+.018f*(1-cosf(a*2))*(1-v),.034f-.013f*v+.008f*sinf(v*PIh));};
   grid(n(16,26,48),n(4,7,11),linen,collar,false,true);
   braid(n(14,26,48),.004f,gilt,[&](float u){return collar(u,.033f);});
   for(int j=0;j<(lod?3:1);j++){
    float k=.11f+.22f*j;
    auto pleat=[&](float u,float v){return collar(u,k+.17f*v+.061f*sinf(PIh*4*u+1.9f*j))+V{sinf(TAUh*u),.45f,cosf(TAUh*u)}*(.007f*sinf(PIh*v));};
    grid(n(15,29,48),n(3,4,5),red,pleat,false,true);
   }
   braid(n(14,26,48),.005f,gilt,[&](float u){return collar(u,1);});
   auto ring=[&](float r,float z,float w,M m){
     braid(n(26,46,80),w,m,[&](float u){return V{r*cosf(u*TAUh),.43f+r*sinf(u*TAUh),z};},n(5,8,12));};
   ball({0,.43,.136},{.115,.115,.052},lapis,n(16,32,50));
   ring(.102,.177,.009,gilt);
   ring(.096,.184,.003,shine);
   ring(.086,.185,.005,copper);
   if(lod)ring(.107,.182,.0018,shine);
   if(lod)for(int k=0;k<32;k++){
     float a=k*TAUh/32;
     V d={cosf(a),sinf(a),0};
     tube(V{0,.43,.189}+d*.088,V{0,.43,.189}+d*(k%4?.102f:.112f),.0021f,k%4==0?teal:gilt,5);
   }
   for(int j=0;j<2;j++)grid(n(16,28,42),3,j?gilt:lapis,[&](float u,float v){
     float a=u*TAUh; return body(a,.042f-.031f*cosf(a)+.063f*v*(j?.23f:1.f),.009f+.004f*j+.003f*sinf(v*PIh));},false,true);
 }
 struct Bone{
  V a,b,d,x,z;
  Bone(V a,V b,V up={0,0,1}):a(a),b(b),d(norm(b-a)){
    z=norm(up-d*dot(d,up));x=cross(z,d);
  }
  V surface(float u,float v,float w,float h,float shift=0){
    return blend(a,b,v)+x*(w*sinf(u))+z*(h*cosf(u)+shift);
  }
 };
 void limb(V a,V b,int type,V front,int side){
   static const Knot profiles[][8]={
    // upper arm / bracer / thigh / boot
    {{-.12,.046,.044,0},{0,.085,.083,0},{.19,.094,.092,.0},{.36,.078,.084,.004},{.55,.073,.089,.006},{.72,.065,.08,0},{.91,.051,.06,.0},{1.08,.027,.03,0}},
    {{-.08,.036,.035,0},{.08,.054,.061,0},{.20,.064,.067,.0},{.33,.062,.063,.0},{.54,.053,.055,0},{.8,.039,.043,0},{1,.034,.031,.0},{1.07,.025,.025,0}},
    {{-.12,.046,.045,0},{.07,.091,.11,0},{.26,.098,.109,.005},{.44,.091,.103,.007},{.59,.082,.091,.004},{.76,.069,.07,.0},{.93,.061,.062,0},{1.076,.044,.041,0}},
    {{-.105,.034,.039,0},{.00,.065,.063,0},{.19,.065,.071,-.01},{.37,.072,.087,-.017},{.52,.069,.074,-.016},{.76,.049,.051,-.011},{.96,.045,.052,0},{1.09,.04,.046,0}}
   };
   Bone j(a,b,front);
   auto skin=[&](float ph,float v,float r){
    V v0=profile(profiles[type],v);
    return j.surface(ph,v,v0.x+r,v0.y+r,v0.z+.004f*sq(cosf(3*ph))*bell(.08,.87,v));
   };
   grid(n(12,18,26),n(9,12,16),type%2==0?ink:lapis,[&](float u,float v){return skin(u*TAUh,-.12f+v*1.2f,0);},true,true);
   auto pauldron=[&](float u,float v){
     float a=ler(-.82f,4.f,u);
     float w=.46f-.078f*cosf(a)+.076f*sinf(3*a);
     float y=ler(-.13f,w,v);
     float r=std::max(.005f,.018f+.011f*bell(.01f,1.f,v)-.011f*sq(v));
     return skin(side*a,y,r);
   };
   if(type==0){
     ball(a+V{side*.01f,.009,0},{.101,.09,.098},pearl,n(10,18,28));
     grid(n(11,22,32),n(5,9,14),pearl,pauldron,side>0);
     for(float y:{.80f,.975f})braid(n(11,18,32),.0054f,gilt,[&](float u){return pauldron(u,y);});
   }
   if(type==1||type==3){
     for(int k=0;k<3;k++){
      auto glove=[&](float u,float v){
        float a=(u-.5f)*4.35f;
        float start=.035f+.187f*k+.08f*fabsf(a);
        float end=.952f-.063f*fabsf(a)-.107f*fabsf(sinf(1.4f*a));
        float h=ler(start,end,v);
        return skin(side*a,h,.007f+.003f*k+.004f*sinf(v*PIh));
      };
      grid(n(8,13,21),n(4,6,11),k==0?pearl:k==1?navy:lapis,glove,side>0);
      braid(n(8,13,20),.0048f,gilt,[&](float u){return glove(u,0);});
     }
     auto band=[&](float u,float v){return skin(u*TAUh,.855f+.108f*v,.015f+.004f*sinf(v*PIh));};
     grid(n(10,18,25),4,gilt,band,true,true);
   }
   for(int k=0;k<2;k++){
    auto welt=[&](float u,float v){
      float a=side*(1.3f+.46f*sinf(PIh*1.2f*u)+.18f*k+.086f*v);
      return skin(a,u,.004f+(type%2?.012f:0.f)+.003f*sinf(PIh*v));
    };
    grid(n(6,9,14),n(2,3,4),k==0?gilt:navy,welt,side<0);
   }
 }
 void fingerSegment(V a,V b,float w,M m){
   V d=norm(b-a);
   tube(a,b,w,m,n(5,7,10));
   ball(b,{w,w,w},m,n(5,7,10));
   if(lod==2)tube(a+(b-a)*.25f,a+(b-a)*.45f,w+.00065f,gilt,8);
 }
 void hand(V p,V d,V normal,int s,float opening,float cup){
   V x=norm(cross(d,normal))*s;
   V y=norm(d),z=norm(cross(x,y))*s;
   grid(n(10,12,20),n(5,7,12),lapis,[&](float u,float v){
    float a=u*TAUh,h=(v*2-1)*1.53f;
    return p+x*(sinf(a)*cosf(h)*.054f)+y*(sinf(h)*.069f)+z*(cosf(a)*cosf(h)*.031f);
   },s<0,true);
   grid(n(5,9,13),n(3,4,6),gilt,[&](float u,float v){
    float a=(u-.5f)*2.6f,h=ler(-.83f,.75f,v);
    return p+x*(sinf(a)*cosf(h)*.055f)+y*(sinf(h)*.07f)-z*(cosf(a)*cosf(h)*.033f);
   },s>0);
   for(int k=0;k<4;k++){
     float lateral=(k-1.5f)*.0207f;
     float fingerSize=1.f-.08f*sq(k-1);
     V q=p+x*lateral+y*(.04f-.003f*sq(k-1));
     V fwd=norm(y+x*(lateral*10.3f*opening*(1-.45f*cup)));
     float curve=ler(1.11f,.098f+.035f*k+.36f*cup,opening);
     for(int j=0;j<3;j++){
       float h=curve*(.82f+j*1.06f);
       V end=q+(fwd*cosf(h)+z*sinf(h))*((j==0?.045f:j==1?.030f:.023f)*fingerSize);
       fingerSegment(q,end,(.0103f-.00095f*j)*(.93f+.07f*fingerSize),j==0?navy:ink);
       q=end;
     }
   }
   V q=p-x*.035f-y*.019f+z*.009f;
   V a=q+norm(-x*(.18f+.69f*opening)+y*.5f+z*.78f)*.049f;
   V b=a+norm(x*(.78f-1.03f*opening)+y*.88f+z*(.1f+.38f*opening))*.047f;
   fingerSegment(q,a,.014,lapis);fingerSegment(a,b,.012,ink);
 }
 void arm(int s){
   V shoulder={s*.236f,.505f,-.013f};
   V p=g.palm(s);
   float fly=g.soar*(s>0);
   V fingers=norm(blend(blend(blend(blend({.21f*s,-.81,.44},{s*.88f,-.16,.42},g.open),{0,.95,.1},fly),{.29f*s,.89f,-.23},g.summon),{-.38f*s,.44,.83},g.hold));
   if(s>0)fingers=norm(blend(fingers,{.08f,.10f,.994f},.41f*bell(7.19,7.85,t)));
   V normal=norm(blend(blend(blend({-s*.85f,.09,.24},{-.77f*s,.14,.19},g.open),{-.26f*s,.68,.83},g.summon),{-.73f*s,.89,.11},g.hold));
   V wrist=p-fingers*.054f;
   V direction=norm(wrist-shoulder);
   float dist=len(wrist-shoulder);
   V pole={s*.95f,-.64f,-.76f};
   if(s>0)pole=blend(pole,{1,.14,-.83},g.soar);
   V bend=norm(pole-direction*dot(direction,pole));
   float l1=.325f,l2=.296f;
   float l=(dist*dist+l1*l1-l2*l2)/(2*dist);
   float slack=l1*l1-l*l;
   V elbow=shoulder+direction*l+bend*sqrtf(.00016f+.5f*(slack+sqrtf(slack*slack+.000035f)));
   V ref=norm(V{.26f*s,.08f,1.f}+.35f*V{0,1,0}*g.hold+.48f*V{0,1,0}*bell(6.25,7.32,t));
   limb(shoulder,elbow,0,ref,s);
   ball(elbow,{.055,.058,.056},ink,n(8,13,20));
   limb(elbow,wrist,1,ref,s);
   ball(wrist,{.033,.036,.034},lapis,n(7,10,15));
   hand(p,fingers,normal,s,g.close,g.hold);
 }
 void leg(int s){
   float glide=.23f+.68f*g.soar+.45f*g.summon;
   float bend=.05f+glide*(s<0?.55f:.06f)+.56f*g.launch+.09f*pulse(t+s,6);
   float back=.1f+glide*(s<0?.87f:.23f)+.65f*g.launch+.05f*pulse(t+s,9);
   V hip={s*.089f,-.024,-.013};
   V knee=hip+norm({s*(.115f+.024f*pulse(t+s,10)),-cosf(bend),sinf(bend)})*.451f;
   V ankle=knee+norm({s*.078f,-cosf(back),-sinf(back)})*.438f;
   V front={s*.16f,0,1};
   limb(hip,knee,2,front,s);limb(knee,ankle,3,front,s);
   ball(knee+front*.036f,{.066,.084,.050},lapis,n(9,14,20));
   float toe=-.40f-.67f*glide;
   grid(n(10,15,22),n(7,10,15),lapis,[&](float u,float v){
     float a=u*TAUh,b=(v*2-1)*1.55f;
     V local={.057f*sinf(a)*cosf(b),.057f*cosf(a)*cosf(b)-.023f,.125f*sinf(b)+.06f};
     return ankle+ry(rx(local,-toe),s*.16f);
   },false,true);
 }
 void mantle(int s){
   float wind=.41f+.23f*g.open+.42f*g.summon+.61f*g.soar;
   auto cape=[&](float u,float v,float dh){
    float wave=.25f*pulse(t-v*1.24f,13)+.52f*pulse(t-v*1.45f,6);
    float width=.233f+(.38f+.31f*wind)*sinf(1.8f*v)+.23f*wind*wave*v;
    float fan=g.summon*rise(.0f,.86f,v);
    float x=s*(u*width*(1-.206f*fan)+(.026f+.17f*wind)*v*v+.30f*fan)+wave*(.48f-.282f*fan)*v;
    float phase=u*14+3.f*v+1.85f*pulse(t+s-v,11);
    float y=.596f-.055f*u-(1.68f-.37f*wind+.32f*sinf(PIh*u*.78f)+.13f*s*wave)*v;
    float z=-.108f-.154f*sinf(v*2.4f)-v*(.44f+wind*.67f+.41f*wave)+(.023f+.12f*v)*sinf(phase)+dh;
    y+=v*(.115f*wave+.064f*sinf(phase*1.52f));
    return V{x,y,z};
   };
// The tail insignia is woven into the same animated cloth surface.
   int silkW=n(16,28,44),silkH=n(17,28,43);
   grid(silkW,silkH,red,[&](float u,float v){return cape(u,v,0);},s>0);
   if(lod>0){
      for(int j=0;j<4;j++){
       auto plume=[&](float u,float v){
        float x=.035f+.88f*u;
        float y=.11f+j*.044f+.181f*(1-u)*(1-u)+.032f*v*(1-u);
        return cape(x,y,-.007f);
       };
       grid(n(8,25,37),n(2,5,8),j==0?shine:j==1?gilt:j==2?copper:gilt,plume,s<0);
      }
      auto shaft=[&](float u,float v){return cape(.065f+.24f*sq(v)+u*.079f*(1-v),.257f+.38f*v,-.010f);};
      grid(n(2,6,10),n(6,13,25),shine,shaft,s<0);
   }

   for(float edge:{0.f,.977f}){
    grid(n(2,3,4),silkH,gilt,[&](float u,float v){return cape(edge+u*.023f,v,.003f);},s>0);
    grid(n(2,3,4),silkH,gilt,[&](float u,float v){return cape(edge+u*.023f,v,-.006f);},s<0);
   }
   grid(n(18,28,46),n(2,3,4),gilt,[&](float u,float v){return cape(u,.975f+.012f*v,.0025f);},s>0);
 }
 void draw(){
    mask();chest();
    for(int s:{-1,1}){arm(s);leg(s);mantle(s);}
 }
};
}
inline void hero(float t,int lod){sunward::Suit(t,lod).draw();}
inline V heroPalm(float t,int sign){return sunward::Gesture(t).palm(sign);}
inline V heroStar(float t){return sunward::star(t);}
