#pragma once
#include "render.h"
#include "hero.h"
#include "city.h"
#include "sky.h"
#include "world.h"
#include "sun.h"
float pulse(float t,float a,float b,float c,float d){return smooth(a,b,t)*(1-smooth(c,d,t));}
float bump(float t,float a,float b){return p4(sinf(PI*sat((t-a)/(b-a))));}
struct Key {float s,v[7];};
// orbit azimuth, elevation, distance, aim y, aim z, roll, focal scaled to aperture height
const Key keys[]={
{0,{-.29,-.045,.783,.632,.075,-.075,1.01}},
{1,{-.182,-.043,.806,.615,.072,-.041,1.025}},
{2.6,{.23,-.10,1.52,.443,.045,.04,1.08}},
{4.1,{.35,-.062,3.41,.09,0,.08,.95}},
{5.8,{.024,.10,5.53,.193,0,0,.835}},
{6.6,{-.16,.14,5.9,.18,0,-.055,.88}},
{7.25,{-.36,.09,4,.062,0,-.128,.93}},
{7.9,{-.54,-.10,3.95,.08,0,-.18,.908}},
{9.5,{-1.40,-.12,2.77,.19,0,-.24,.844}},
{11.65,{-2.42,.454,4.95,.246,0,-.175,.831}},
{13.4,{-3.91,.956,5.41,.13,0,.154,.76}},
{15.4,{-5.93,.898,4.33,.132,0,.28,.751}},
{16.65,{-6.72,.63,3.42,.20,0,.18,.83}},
{18,{-7.82,.207,3.56,.31,0,-.105,.878}},
{19.65,{-9.066,-.152,5.16,.735,0,-.16,.84}},
{21.5,{-9.4248,-.042,6.52,1.133,0,-.046,.825}},
{23,{-9.62,-.083,5.41,1.01,0,.11,.871}},
{24.8,{-9.523,-.079,3.86,.821,0,.057,.872}},
{25.55,{-9.444,-.035,3.688,.846,0,.039,.93}},
{26.8,{-9.34,.063,7.96,1.45,0,-.076,.767}},
{28.6,{-9.146,.036,9.24,1.51,0,-.191,.748}},
{30.8,{-9.41,.047,7.15,1.3,0,.017,.786}},
{32.4,{-9.64,.127,5.91,1.31,0,.199,.79}},
{33.55,{-9.98,.246,4.79,1.175,.54,.272,.80}},
{34.6,{-10.654,.299,3.24,.785,.496,.197,.846}},
{35.6,{-11.444,.157,2.27,.645,.282,.07,.95}},
{37,{-11.927,.039,1.835,.602,.202,-.058,.987}},
{38.8,{-12.608,.184,1.718,.581,.168,-.07,.945}},
{40.4,{-13.12,.511,3.354,.304,.188,.016,.855}},
{41.97,{-13.22,1.077,5.859,.18,.027,.157,.733}},
{43.41,{-12.71,1.22,6.31,.085,0,.144,.759}},
{44.61,{-12.13,.36,2.557,.376,.131,.037,.906}},
{45.63,{-12.274,.039,1.001,.511,.112,-.037,.972}},
{47,{-12.751,-.012,.92,.581,.076,-.074,1.02}},
{48,{-.29-4*PI,-.045,.783,.632,.075,-.075,1.01}}
};
float spline(float t,int j){
 int n=sizeof(keys)/sizeof(keys[0])-1,k=0;while(k<n-1&&keys[k+1].s<t)k++;
 auto sl=[j](int i){return (keys[i+1].v[j]-keys[i].v[j])/(keys[i+1].s-keys[i].s);};
 auto tangent=[&](int i){if(!i||i==n)return 0.f;float a=sl(i-1),b=sl(i);return a*b<=0.f?0.f:2.f*a*b/(a+b);};
 float h=keys[k+1].s-keys[k].s,u=sat((t-keys[k].s)/h);
 return mix(keys[k].v[j],keys[k+1].v[j],u*u*(3-2*u))+u*(1-u)*h*(tangent(k)*(1-u)-tangent(k+1)*u);
}
thread_local float alt;
void direction(float t){
 float a=spline(t,0),b=spline(t,1),d=spline(t,2);
 V center(0,spline(t,3),spline(t,4));
 float shake=bump(t,25.23,26.52)+.45*bump(t,7.15,8.46);
 V pos=ry(rx(V(0,0,d),-b),a);
 center+=V(sinf(t*38),cosf(t*42),0)*(.007*shake*d);
 fr.cam.set(center+pos,center,spline(t,5)+.021f*shake*cosf(t*27),fr.h*spline(t,6));
 fr.air=pulse(t,11.45,14.4,42.915,45.63);
 fr.cloud=bump(t,10.34,14.97)+bump(t,42.84,45.8);
 float rising=max(0.f,min(t-7.34f,(46.65f-t)*1.978f));
 alt=(.125f*sinf(t*TAU*12/48)+3.f*pulse(t,1,7.7,45.31,47.58)+8.3*sq(rising)+2.2f*sq(rising)*rising);
 fr.ro=V(0,1.024f+.55f*pulse(t,12.42,16.13,16.13,19.9)+.118f*pulse(t,30.64,35.35,39.82,41.2)+.938f*pulse(t,39,42.35,42.35,44.5),0);
 fr.solDir=norm(V(-.38,.238+.469*smooth(32,42,t),.88));
 fr.light=norm(mix(V(-.59,.73,.375),V(.56,.65,.585),fr.air));
 float k=smooth(31.2,35.5,t);
 float sunZ=24.f*powf(.034f,k);
 fr.solarP=mix(V(0,.807+sunZ*(.40f-.119f*smooth(19,25.5,t)),sunZ),heroStar(t),k*k);
 fr.solarR=mix(sunZ*(.267f+.044f*smooth(19,26,t)-.078f*smooth(26,32.6,t)),.104f,k*k)-.013f*smooth(36.55,39,t)-.034f*smooth(41.3,45.48,t);
 fr.reveal=pulse(t,16,18,45.05,45.54);
 fr.fog=.00128f+.0012f*smooth(40,800,alt);
 fr.flash=V(1,.475,.15)*(.45f+.55f*smooth(25.3,25.7,t));
 fr.fly=pulse(t,7.28,8.2,13.3,16.8)+pulse(t,42.1,43.2,44.3,46.5);
 if(fr.reveal>.001){
  float grip=smooth(32,36,t);fr.lights.push_back({fr.solarP,V(1,.56,.195),.46f+.92f*grip,fr.solarR*(1.94f+1.22f*grip)});
 }
}
