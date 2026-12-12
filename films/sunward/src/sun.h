#pragma once
#include "common.h"

// SUNWARD | The veiled star. All distances in units of apparent solar radius.
namespace SunwardPlasma {
static constexpr int N=1024, W=4096,H=768;
static float field[N*N],photosphere[N*N],arcs[W*H];
inline float square(float a){return a*a;}
inline float pos(float a){return std::max(0.f,a);}
inline unsigned smear(unsigned x){
    x^=x>>16; x*=0x7feb352d; x^=x>>15; x*=0x846ca68b; return x^(x>>16);
}
inline float h2(int x,int y,int mask) {
    return float(smear((x&mask)+(y&mask)*31991u)>>8)*0x1p-24f;
}
inline float noise(float x,float y,int period) {
    int i=int(x),j=int(y);
    float u=smooth(0,1,x-i),v=smooth(0,1,y-j);
    int k=period-1;
    return mix(mix(h2(i,j,k),h2(i+1,j,k),u),mix(h2(i,j+1,k),h2(i+1,j+1,k),u),v);
}
inline float tex(const float *f,float x,float y) {
    int ix=(int)floorf(x),iy=(int)floorf(y);
    x-=ix;y-=iy;
    int a=(ix&(N-1)), b=(ix+1)&(N-1), c=(iy&(N-1))*N,d=((iy+1)&(N-1))*N;
    return mix(mix(f[a+c],f[b+c],x),mix(f[a+d],f[b+d],x),y);
}
inline float f(float x,float y){return tex(field,x,y);}
inline float ribbons(float a,float y) {
    int i=(int)floorf(a);a-=i;
    int j=(int)y;y-=j;
    int r=(i&(W-1)),s=((i+1)&(W-1));
    const float *p=arcs+j*W;
    return mix(mix(p[r],p[s],a),mix(p[r+W],p[s+W],a),y);
}
// Paint families of hot magnetic loops, pointed at their footpoints. Vary
// crosswind, plasma density and spread continuously along individual lines.
inline void prominences() {
    unsigned n=77431;auto random=[&](){return (smear(++n)>>8)*0x1p-24f;};
    for(int family=0; family<193; ++family) {
        float a=random()*W,r=.024f+.155f*square(random()),lean=(random()-.5f)*1.2f;
        if(family<7) {
            a=(family+random()*.72f)*W/7.f;
            r=.135f+.245f*square(random());
        }
        float half=r*(.23f+random()*.53f);
        float br=(family<7?.041f:.043f)*(.64f+random()*.80f);
        int lines=family<7?540:67;
        for(int i=0; i<lines; ++i) {
            float d=random()-.5f;
            float C=a+half*650*(random()-.5f)*.14f;
            float ht=r*(1+(.74f*d+.12f*(random()-.5f)));
            float width=half*(1+(.82f*d+.10f*(random()-.5f)));
            float bend=lean+(random()-.5f)*.12f;
            float value=br*(.05f+square(random())*1.3f);
            float start=32*random();
            int points=std::max(36,int(ht*5700));
            float k=start;
            for(int p=0;p<points;p++) {
                float phi=PI*float(p)/points;
                float sn=sinf(phi),cs=cosf(phi);
                float loft=ht*sn*(1+.27f*cs*lean);
                float u=C+(.88f+.16f*sn)*cs*width*650.f+loft*650.f*bend;
                float v=loft*H+.049f*H;
                float w=value*(1.1f+.5f*cosf(k)+.17f*cosf(k*3.17f));
                k+=.006f;
                int x=int(floorf(u))&(W-1),x1=(x+1)&(W-1), y=int(v);
                float fx=u-floorf(u),fy=v-y;
                float *ptr=arcs+y*W;
                ptr[x]+=(1-fx)*(1-fy)*w;
                ptr[x1]+=fx*(1-fy)*w;
                ptr[x+W]+=(1-fx)*fy*w;
                ptr[x1+W]+=fx*fy*w;
            }
        }
    }
    // Ejected particulate grains stretched along the local plasma stream.
    for(int i=0;i<3600;i++){
        int x=int(random()*W),y=int((.05f+.79f*square(random()))*H);
        float a=random(); a=(.08f+a*a*.92f)*(.85f-y*.0008f);
        float *p=arcs+y*W+x;
        p[0]+=a;p[W]+=.6f*a;p[2*W]+=.12f*a;p[-W]+=.28f*a;
    }
    for(float &x:arcs) x=x/(1+.85f*x);
}

inline void make() {
    static bool done=false;if(done)return;
    done=true;
    for(int j=0;j<N;j++)for(int i=0;i<N;i++) {
        float value=0,amp=.81f;
        for(int k=8;k<=1024;k*=2) {
            value+=amp*(noise((i+.37f)*k/N,(j+.24f)*k/N,k)-.5f);
            amp*=.714f;
        }
        field[j*N+i]=value;
    }
    // The surface is made from field-aligned ridges and granulation. Distort
    // a low-frequency flow twice, preserving both bright crests and dark lanes.
    for(int j=0;j<N;j++)for(int i=0;i<N;i++) {
        float a=f(i,j),b=f(j+257,i-81);
        float u=i+54*a,v=j+49*b;
        float c=f(u+235,v+480),d=f(v+507,u+183);
        float X=u+19*c,Y=v+17*d;
        float ridge=f(X,Y);
        float whorl=f(X*2+64,Y*2+250);
        float gran=f(X*8,Y*8);
        float plasma=.48f+.37f*ridge+.17f*whorl+.23f*a-.22f*b+.11f*gran;
        plasma+=.19f/(1+square(32*(.14f+whorl+.35f*ridge)))+
                .125f/(1+square(19*(.11f+ridge-.17f*gran)))+
                .135f/(1+square(13*(.16f+gran)));
        photosphere[j*N+i]=plasma;
    }
    prominences();
}
inline float angle(float x,float y) {
    float a=fabsf(x),b=fabsf(y);
    float z=std::min(a,b)/std::max(a,b),q=z*z;
    float p=z*(.999866f+q*(-.3302995f+q*(.180141f+q*(-.085133f+q*.0208351f))));
    p=(a<b?PI*.5f-p:p);
    if(x<0)p=PI-p;
    return (y<0?-p:p)*(W/TAU);
}
inline V ray(float x,float y,float t,V bg) {
    float r2=x*x+y*y;
    if(r2>5.29f)return bg;
    float r=sqrtf(r2);
    float fire=smooth(25.45f,32.9f,t),collapse=smooth(32.6f,35.55f,t);
    float impact=smooth(25.f,25.58f,t)*smooth(26.8f,25.6f,t);
    float clock=t-17.f+collapse*2.5f;
    float time=clock*18;
    // A wave travels from the point of contact up the impounded star.
    float py=y+1.10f-.094f*x;
    float wave=fire*2.14f-.14f+.30f*smooth(25.08f,25.63f,t);
    float u=x,v=y;
    float s=0;
    V col=bg;
    if(r<1.009f) {
        float z=sqrtf(pos(1-r2));
        float sc=457.f/(1.f+.65f*z);
        float d=f(x*196+time*.48f,y*196-time*.77f);
        u=x*sc+time*.63f+15*d;
        v=y*sc-time*.27f+13*f(y*214+time*.42f,x*214-time*.49f);
        s=tex(photosphere,u,v)+.095f*f(2*u+time,2*v-time);
        float distance=py-wave-.41f*(s-.5f)+.21f*x*x-.27f*pos(x)*smooth(26.f,27.f,t);
        float on=smooth(.12f,-.17f,distance);
        float flare=1/(1+square(17*distance))*smooth(25.2f,25.55f,t)*smooth(33.7f,32.f,t);
        float rim=1/(1+pos((1-r)*15));
        // Violet-black ash shell, cardinal sheen near the limb.
        V dark=V(.018f,.024f,.073f)+V(.19f,.035f,.077f)*s*s*(.55f+rim*.55f)+
               V(.32f,.048f,.05f)*rim*rim+V(.041f,.057f,.19f)*rim*pos(y-.3f*x);
        float flux=pos(.91f*s+.087f+.04f*z+.38f*flare);
        V lit(.69f+.75f*flux, .048f+1.11f*flux, .033f+.62f*flux*flux*flux);
        lit+=V(.54f,.44f,.23f)*(flare+.5f*rim*rim);
        col=mix(dark,lit,on)+V(1,.43f,.06f)*flare*.61f;
    }
    if(r<.83f) return col;
    float h=r-1, out=pos(h);
    float a=angle(x,y)+clock*12;
    float wb=f(a*.25f-time*.31f,192*h-time*.53f);
    float shafts=pos(.45f+f(a+wb*12,h*45-time*.48f));
    float haze=smooth(1.28f,.74f,out)*(.92f-.36f*collapse);
    float glow=1/(1+square(8.f*out));
    float glowv=(glow*.62f+(.14f+shafts*shafts*.49f)/(1+square(2.9f*out)))*haze;
    float ignition=smooth(.62f,-.44f,py-wave);
    V mist=V(.97f,.162f+.22f*ignition,.068f+.08f*ignition)*glowv;
    if(h>.7f)return bg+mist;
    float wa=f(a*.5f+308,time*-.81f+218*h);
    float wc=f(a*1.0f+wa*5,393*h-time*1.6f);
    float pl=.38f*wa+.74f*wb+.24f*wc;
    float irregular=.009f*wc+.003f*wa;
    float dense=h+irregular;
    float coverage=smooth(-.009f,.002f,dense);
    float spike=0;
    if(h>-.055f&&h<.7f) {
        float yy=(h+.049f+.017f*wa+.008f*wc+out*(wa*.11f+wb*.12f))*H;
        float xx=a+wa*24+wc*5+out*wb*47;
        if(yy>0&&yy<H-1)spike=ribbons(xx,yy);
    }
    float light=pos(.72f+pl);
    float inner=1/(1+square(63.f*dense));
    float torch=pos(1+f(a*2+wa*9,h*57-time*.86f)*1.3f);
    float fur=1/(1+square(18.f*out/(.36f+light*light)));
    float fireline=spike*(.49f+.50f*torch)*smooth(-.051f,-.013f,h);
    float edge=inner*(1.28f+.97f*light);
    float strands=fur*coverage*(.075f+light*light*.95f)*torch;
    float spark=edge+strands+fireline*1.8f;
    // A travelling highlight along the eclipse, deliberately asymmetrical.
    float sx=x-.55f*sinf(clock*.41f),sy=y+1.f-.161f*square(sinf(clock*.41f));
    float flare=(1.f+.78f*impact)/(1+square(sx*14)+square(sy*16));
    float incandescent=smooth(-.17f,-.02f,h)*(.80f+.32f*ignition+.25f*impact);
    spark=(spark+.9f*flare)*incandescent;
    V red=mist*coverage+V(1,.319f,.027f)*spark;
    red+=V(.12f,.29f,.31f)*pos(spark-.57f);
    red+=V(.03f,.22f,.08f)*(ignition*spark);
    red+=V(.48f,.43f,.39f)*(flare*incandescent);
    red+=V(.23f,.047f,.025f)*smooth(-.17f,.003f,h)*smooth(.028f,0.f,h)*light;
    V c=col+mix(mist,red,smooth(.7f,.55f,h));
    return {std::min(c.x,3.f),std::min(c.y,3.f),std::min(c.z,3.f)};
}
} // namespace
inline void initSolar(){SunwardPlasma::make();}
inline V solar(float x,float y,float t,V bg){return SunwardPlasma::ray(x,y,t,bg);}
