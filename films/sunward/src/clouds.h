#pragma once
// A stack of independently advected vapor decks, sampled in perspective.
namespace cloudscape {
constexpr int M=1536;
struct D{float a,b;};
D map[M*M];
void init(){
 using namespace firmament;
 #pragma omp parallel for num_threads(6)
 for(int i=0;i<M*M;i++){
   int x=i%M,y=i/M;
   float a=TAU*x/M,b=TAU*y/M;
   V p=V(cosf(a)*1.87f,sinf(a)*2.317f,sinf(b)*1.663f)+V(.884*cosf(b),.291f*sinf(b),1.772f*cosf(b));
   float k=fb(p,6,.539);
   float gas=fb(p+V(k*.97f,.63f*k,k*.34f)+V(22,0,19),7,.557f);
   map[i]={gas,0};
 }
 for(int i=0;i<M*M;i++){
   float light=0;
   for(int j:{5,13,28,71})light+=(map[(i+M*M-j*(M+1))%(M*M)].a-map[(i+M*M+j*(M+1))%(M*M)].a);
   map[i].b=light;
 }
}
inline D fetch(float x,float z){
 x=frac(x)*M;z=frac(z)*M;
 int i=x,j=z;float u=x-i,v=z-j;int k=i+1==M?0:i+1,l=j+1==M?0:j+1;
 D a=map[j*M+i],b=map[j*M+k],c=map[l*M+i],d=map[l*M+k];
 return {mix(mix(a.a,b.a,u),mix(c.a,d.a,u),v),mix(mix(a.b,b.b,u),mix(c.b,d.b,u),v)};
}
inline V veil(V c,V rd){
 float t=fr.t;
 float g=t<25?smooth(9.42,15.49,t):1-smooth(42.62,46.135,t);
 float level=(g-.49f)*3.1f;
 float fade=smooth(0,.336,g)*smooth(1,.68,g);
 float v=max(.061f,fabsf(rd.y));float light=sat(.52f-.38f*rd.x-.45f*rd.z);
 V warm=mix(V(.7,.267,.415),V(1.164,.793,.57),light);
 V cold=mix(V(.242,.068,.50),V(.10,.736,.976),light);
 float blue=smooth(-1,1,level);
 for(int k=0;k<4;k++){
  float at=(k-1.5f)*.319f;
  float offset=fabsf(at-level);
  float d=(.17f+offset)/(.29f+v);
  D smp=fetch(rd.x*d*.38+g*.226f+k*.779f,rd.z*d*.38f+g*.087f-.32f*k);
  float alpha=smooth(.343f+.087f*offset,.65f+.057f*offset,smp.a)*fade*smooth(1.72f,.16f,offset)*.96f;
  float edge=sat(.5f+1.565f*smp.b-.8f*(smp.a-.459f));
  V col=mix(mix(V(.31,.19,.41),warm,edge),mix(cold,V(.991,1.15,1.298),edge*.851f),blue);
  col+=V(.287,.236,.163)*sq(edge)*(.44+light*.56);
  float edgeSky=smooth(-.61f,.16f,rd.x*.77f+rd.z*.66f);
  V tint=mix(V(.983,.308,.211),V(.542,.086,.812),edgeSky);
  tint=mix(tint,V(.018,.817,.975),smooth(.27f,.64f,rd.x-.82f*rd.z));
  col=mix(col,tint,blue*.462f*(1-.78f*sq(edge)));
  if(t>40) {
    float warmSide=smooth(.095f,-.34f,rd.x+.28f*rd.z);
    V saffron=mix(V(.854,.158,.224),V(1.38,.814,.443),edge);
    col=mix(col,saffron,.73f*warmSide);
    // As the last bank parts, pick up the star on its sunward billows.
    float glint=pulse(t,44.04f,44.32f,44.52f,44.86f);
    V blade=mix(V(.213,.124,.665),V(1.357,.853,.207),smooth(.20f,.69f,edge));
    col=mix(col,blade,glint*(.348f+.212f*warmSide));
  }
  c=mix(c,col,alpha);
 }
 return c;
}
}
