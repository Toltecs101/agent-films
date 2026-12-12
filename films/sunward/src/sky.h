#pragma once
#include "render.h"
namespace firmament {
constexpr int N=1024;
inline float hsh(int x,int y,int z){return (ihash(538613u*x+1934383u*y+3399419u*z)>>8)*(1.f/16777216.f);}
inline float noise(V p){
 int i=floorf(p.x),j=floorf(p.y),k=floorf(p.z);
 float x=p.x-i,y=p.y-j,z=p.z-k;
 x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 auto n=[&](int a){return mix(mix(hsh(i,j,a),hsh(i+1,j,a),x),mix(hsh(i,j+1,a),hsh(i+1,j+1,a),x),y);};
 return mix(n(k),n(k+1),z);
}
float fb(V p,int o,float d=.5f){float v=0,w=1-d;for(int j=0;j<o;j++){v+=w*noise(p);w*=d;p=p*2.024f+V(12,17,19);}return v;}
V heavens(V d){
 V p=rz(rx(d,.66),-.47)*V(2.1,3.1,2.1)+V(7,13,17);
 float k=fb(p*1.27,5,.52);
 float density=fb(p+V(.91*k,1.6*k,1.35*k),8,.53);
 float gas=fb(p*2.41+V(density*2.0,k,k*3.15),8,.59);
 float fine=fb(p*9.7+V(2,k,-gas*1.24),6,.60);
 float mask=smooth(.36,.72,density)*(.42+.64*smooth(.26,.66,gas));
 float veins=sq(sat(1-abs(gas+.33f*density-.72f)*7.f));
 V C=mix(V(.11,.28,.68),V(.69,.135,.41),smooth(.30,.65,k));
 C=mix(C,V(.025,.63,.8),smooth(.55,.76,gas));
 V space=V(.015,.025,.09)+V(.042,.04,.106)*smooth(.23,.68,gas);
 space+=C*mask*(.44+fine*.38+veins*.31);
 space+=V(1,.68,.41)*sq(smooth(.48,.8,density))*smooth(.25,.75,fine)*(.42+veins);
 return space;
}
V sunset(V d){
 V sun=norm(V(-.45,.22,-.87));
 float u=1-sat(dot(d,sun));
 float h=sat(d.y),g=1.f/(1.f+u*8);
 V base=mix(V(.99,.591,.375),V(.85,.34,.55),smooth(-.035,.135,h));
 base=mix(base,V(.145,.415,.739),smooth(.03,.39,h));
 base=mix(base,V(.012,.096,.39),smooth(.31,1,h));
 base=mix(base,V(.11,.14,.32),smooth(.0,-.17,d.y));
 base+=V(.36,.276,.099)*(g*g);
 if(d.y>-.1f){
 V p=V(d.x, .264f, d.z)*2.1f/(.17f+h)+V(14,14,23);p.z*=.59;
 float n=fb(p,7,.54),s=fb(p+V(0,.089,-.07),6,.55);
 float den=smooth(.41,.655,n)*smooth(-.04,.095,d.y);
 V col=mix(V(.39,.266,.59),V(1.02,.602,.426),sat(.42f+3.8f*(s-n)+g*.5f));
 col+=V(.28,.185,.14)*(smooth(.56,.43,n)+g);
 base=mix(base,col,den*.92);
 }
 return base+V(1,.73,.38)*(.012f/(u+.005f)+1.1f*smooth(.002,.0016,u));
}
// Six gnomonic views, with a guard texel at edges.
V dir(int k,float x,float y){float s=k&1?-1.f:1.f;
 return norm(k<2?V(s,y,x):k<4?V(x,s,y):V(x,y,s));}
void generate(){
 std::vector<V> a(N*N);
 FILE *f=fopen("sky.bin","wb");
 for(int j=0;j<12;++j){
 #pragma omp parallel for num_threads(6)
 for(int i=0;i<N*N;++i){
 V d=dir(j%6,2.f*((i%N)-1)/(N-3)-1,2.f*((i/N)-1)/(N-3)-1);
 a[i]=j<6?sunset(d):heavens(d);
 }
 if(j>=6){
 Rng rng{unsigned(j*62)};
 for(int n=0;n<3950;n++){
  int x=rng.f()*(N-20)+10,y=rng.f()*(N-20)+10;
  float f=powf(rng.f(),6),r=.48+.88*sq(f);
  V c=mix(V(.43,.73,1),V(1,.78,.6),rng.f())*(.197+1.26*f);
  for(int v=-7;v<=7;v++)for(int u=-7;u<=7;u++)
    a[(y+v)*N+x+u]+=c*(expf(-1.45f*(u*u+v*v)/sq(r))+.086f*f*expf(-.099f*(u*u+v*v))+(f>.955f&&(u==0||v==0)?.16f/(1+.28f*(u*u+v*v)):0.f));
 }
 }
 fwrite(a.data(),sizeof(V),N*N,f);
 }
 fclose(f);
}
vector<V> sky;
void init(){FILE *f=fopen("sky.bin","rb");if(!f){generate();f=fopen("sky.bin","rb");}
 sky.resize(12*N*N);if(fread(sky.data(),sizeof(V),12*N*N,f)!=12*N*N)abort();fclose(f);}
struct Coord{int a;float u,v;};
inline Coord uv(V d){
 float ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z);
 int k;float x,y;
 if(ax>ay&&ax>az){k=d.x<0;x=d.z/ax;y=d.y/ax;}
 else if(ay>az){k=2+(d.y<0);x=d.x/ay;y=d.z/ay;}
 else{k=4+(d.z<0);x=d.x/az;y=d.y/az;}
 x=(x+1)*(.5f*(N-3))+1;y=(y+1)*(.5f*(N-3))+1;
 int i=(int)x,j=(int)y;
 return {k*N*N+j*N+i,x-i,y-j};
}
inline V sample(Coord u,int a){
 const V *p=sky.data()+u.a+a*6*N*N;
 return mix(mix(p[0],p[1],u.u),mix(p[N],p[N+1],u.u),u.v);
}
}
