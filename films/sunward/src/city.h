// Sunward • Aurelia. Plan, architecture, river engineering, and skyrail.
// All geometry derives from a stable street address, independent of camera order.
#pragma once
#include "common.h"
namespace aurelia {
using U = unsigned int;
inline U stir(U a){
    a ^= a >> 16; a *= 0x7feb352d; a ^= a >> 15; a *= 0x846ca68b; return a ^ (a>>16);
}
inline float unit(U addr,int key) { return (stir(addr+U(key)*0x9e3779b9u)>>8)*(1.f/16777216); }
constexpr float tau=6.28318530718f;
constexpr float street=-150;
constexpr float block=72;
struct Address {
    float x,z,w,d,h;
    int type, finish;
    U seed;
    bool landmark;
};
inline Address plan(int i,int j){
    U s=stir(U(i)*73939133u+U(j)*19349663u);
    float x=(i+(i>=0?.81f:.19f))*block;
    float z=(j+.5f)*block;
    float r=sqrtf(x*x+z*z);
    // Clusters of development split by a river and a chain of public sky plazas.
    float density=.5f+.24f*cosf(.016f*z+.003f*x)+.26f*sinf(.010f*x-.007f*z);
    float depth=1.f/(1.f+r*r/1250000.f);
    float mass=unit(s,3);
    float h=37.f+depth*(47+130*mass*mass+60*density+140*(unit(s,5)>.93f));
    float w=26+unit(s,6)*23;
    float d=26+unit(s,7)*23;
    int typ=int(unit(s,8)*6);
    int coat=int(unit(s,9)*7);
    x+=(unit(s,1)-.5f)*12.f;
    z+=(unit(s,2)-.5f)*12.f;
    bool flag=false;
    auto set=[&](float H,float W,float D,int T,int C, bool important=true) {
        h=H; w=W; d=D; typ=T; coat=C; flag=important;
    };
    if (i==-1 && j==-1) set(108,40,36,2,0,false);
    if (i==0 && j==-1) set(212,35,45,3,5);
    if (i==-1 && j==-2) set(217,42,42,1,2);
    if (i==0 && j==-2) set(128,40,47,5,4,false);
    if (i==-1 && j==-3) set(172,38,43,2,1);
    if (i==0 && j==-3) set(147,38,48,0,0);
    if (i==-1 && j==-4) set(245,46,40,4,6);
    if (i==0 && j==-4) set(88,35,32,2,2,false);
    // Open a band of sunset around the first pose. The tall spires flank the helm.
    if (i==1 && j==-5) set(184,47,47,2,4);
    if (i==1 && j==-3) set(214,35,34,1,0);
    if (i==2 && j==-4) set(343,45,45,3,4);
    if (i==-1 && j==-7) set(243,45,39,1,2);
    if (i==-2 && j==-7) set(342,48,48,3,0);
    if (i==2 && j==-1) set(309,42,51,4,6);
    if (i==-3 && j==1) set(326,50,45,1,2);
    if (i==0 && j==0) set(106,37,37,2,1,false);
    if (i==-1 && j==0) set(195,36,43,5,6);
    if (i==0 && j==1) set(260,44,44,4,1);
    if (i==-1 && j==2) set(304,47,46,3,2);
    if (i==0 && j==3) set(218,46,47,5,0);
    if (i==-2 && j==4) set(350,48,41,0,4);
    return {x,z,w,d,h,typ,coat,s,flag};
}
inline float fract(float x){return x-floorf(x);}
inline V glazing(V p,V n,V v,M m){
    float nv=dot(n,v);
    V r=n*(nv*2)-v;
    float dist=sqrtf(dot(p,p));
    float detail=1-smooth(520,1220,dist);
    float fine=1-smooth(180,490,dist);
    float u=(p.x*n.z-p.z*n.x)*.397f;
    float f=(p.y-street)*.265f;
    int c=int(floorf(u)),row=int(floorf(f));
    U wall=U(m.color.x*65535.f)*317;
    float shade=unit(c+wall,46);
    U seed=U(c)*42953+U(row)*19759+wall;
    float pane=unit(seed,9);
    float g=fract(f),q=fract(u);
    // Very shallow variation in pane angle breaks up the horizon reflected
    // in the upper storeys. The horizon shape itself follows the reflected ray.
    float tilt=(shade-.5f)*.046f+(pane-.5f)*.019f*fine+(g-.5f)*.021f;
    float height=r.y+tilt;
    float k=(p.x+p.z*.37f)*.037f+r.x*10.4f+r.z*4.4f+12;
    float skyline=unit(int(floorf(k)),67)*.24f-.07f;
    float sky=smooth(-.056f,.015f,height-skyline);
    float facing=sat(-.45f*r.x+.22f*r.y-.87f*r.z);
    float warm=facing*facing;
    float edge=1.f-fabsf(nv);
    float broad=sat(1.f-fabsf(height-.095f)*2.2f);
    float shine=warm*warm; shine*=shine; shine*=shine;
    V rose=mix(V(.69f,.43f,.53f),V(1.22f,.8f,.47f),warm);
    V half=mix(V(.115f,.265f,.52f),rose,broad*broad);
    V high=half+V(.65f,.37f,.18f)*shine;
    V low=mix(V(.045f,.064f,.164f),V(.12f,.24f,.396f),sat(.67f+height))*(.78f+.26f*shade);
    float rim=sat(.22f+.54f*edge+.48f*sky);
    V col=mix(m.color,mix(low,high,sky),rim);
    col=col*(.72f+.21f*shade+.14f*pane)+m.color*.12f;
    float aa=.015f+.00023f*dist;
    float window=smooth(.14f-aa,.14f+aa,g)*(1-smooth(.93f-aa,.93f+aa,g));
    float divider=smooth(.056f-aa,.056f+aa,fabsf(q-.5f)-.39f);
    // Inset floor plates, thin brass reveals and shadow under each soffit.
    V band=mix(m.color*.4f+V(.03f,.032f,.052f),col,.17f);
    float open=mix(.79f,window,detail)*(1.f-.69f*divider*fine);
    col=mix(band,col,open);
    float station=unit(U(int(floorf(u*.25f)))+U(row)*1943+wall,801);
    float occ=station+.30f*pane+.13f*unit(U(row)+wall,36);
    if (occ>1.04f) {
        float li=sat((occ-1.04f)*9.f)*open*detail;
        V lamp=unit(seed,5)>.85f?V(.51f,.81f,1.03f):V(1.15f,.69f+.24f*pane,.37f+.16f*pane);
        float slats=smooth(.22f,.32f,g+.17f*pane-.13f*fract(q*3));
        float blind=1-.38f*smooth(.92f-pane*.61f,.97f-pane*.61f,g);
        float recessed=sat(1-fabsf(g-.757f)*10)*sat(3.f-6.f*fabsf(q-.5f));
        float depth=(1.f-.42f*(1-slats))*blind+.34f*recessed;
        col=mix(col,lamp*mix(.93f,depth,fine),li*(.56f+.33f*pane));
    }
    if(fine>0){
        col*=1.f-.26f*fine*sat((g-.68f)*3.25f)*window;
        float frame=sat(1-fabsf(g-.13f)*17)+sat(1-fabsf(q-.081f)*23);
        col+=V(.102f,.081f,.064f)*(frame*fine);
    }
    return col;
}
struct Building{
    Address a;
    V cam;
    int lod;
    M glass,metal,trim,steel,lit,dark;
    int n;
    V path[16];
    Building(Address A,V eye,int L):a(A),cam(eye),lod(L){
        static const int panes[]={0x1c435d,0x133753,0x18617a,0x3f405e,0x344c77,0x6d4252,0x194771};
        static const int frames[]={0x71838f,0xbba584,0x83adba,0xd49266,0x968b91,0xd4a275,0x6b87a0};
        glass=M(rgb(panes[a.finish])*(.7f+.5f*unit(a.seed,47)),.44f,0,.3f,10);
        metal=M(frames[a.finish],.48f,.03f,.33f);
        trim=M(0xe2ac63,.61f,.17f,.28f);
        dark=M(0x192138,.23f,.05f,.54f);
        steel=M(0x37415a,.32f,.05f,.46f);
        lit=M((a.finish==0 || a.finish==5)?0x78eeff:0xffb458,.05f,1.24f);
        float w=a.w*.5f,d=a.d*.5f;
        n=8;
        float bevel=(a.type==0 || a.type==2)?.155f:.31f;
        if(a.type==3 || a.type==4){
            n=(lod>0?16:8);
            for(int i=0;i<n;++i){
                float v=tau*(i+.5f)/n;
                path[i]=V(cosf(v)*w,0,sinf(v)*d);
            }
        }else{
            float W=w*(1-bevel),D=d*(1-bevel);
            path[0]={w,0,D}; path[1]={W,0,d}; path[2]={-W,0,d}; path[3]={-w,0,D};
            path[4]={-w,0,-D}; path[5]={-W,0,-d}; path[6]={W,0,-d}; path[7]={w,0,-D};
        }
    }
    V base(float h){return V(a.x,street+h,a.z);}
    V pt(int i,float h,float s){return base(h)+path[i%n]*s;}
    void volume(float h,float H,float s,float S,M m,bool cap=true){
        V cen=base(H);
        for(int i=0;i<n;i++){
            V x=pt(i,h,s),y=pt(i+1,h,s),u=pt(i+1,H,S),v=pt(i,H,S);
            V normal=cross(v-x,y-x);
            if(dot(cam-x,normal)>0) quad(x,v,u,y,m);
            if(cap && cam.y>cen.y) tri(v,cen,u,steel);
        }
    }
    void band(float y,float s,float h,M m){
        volume(y,y+h,s,s,m,false);
    }
    void strap(V p,V q,V ex,float w,M m){
        ex=norm(ex)*(.5f*w);quad(p-ex,p+ex,q+ex,q-ex,m);
    }
    void floors(float bottom,float top,float s,float S,int /*tier*/){
        volume(bottom,top,s,S,glass);
        if(lod==0) return;
        float dh=top-bottom;
        if(lod>1) {
            int belts=std::max(1,int(dh/(a.type==2?14:32)));
            for(int r=1;r<belts;r++){
                float k=float(r)/belts;
                band(bottom+dh*k,mix(s,S,k)+.02f,1.17f,steel);
                if(r%3==0 && lod>2) band(bottom+dh*k+.96f,mix(s,S,k)+.023f,.39f,lit);
            }
        }
        band(top-1.52f,S+.026f,1.52f,metal);
        if(a.landmark || lod>1) band(top-2.14f,S+.024f,.59f,lit);
        if (lod<2) return;
        for(int i=0;i<n;i++){
            V b=pt(i,bottom,s+.012f),e=pt(i+1,bottom,s+.012f);
            V t=pt(i,top,S+.012f),p=pt(i+1,top,S+.012f);
            V edge=e-b;
            if(dot(cam-b,cross(t-b,edge))<=0) continue;
            int fins=(a.type==3 || a.type==4)?1:std::max(1,int(len(edge)/(lod>2?4.5f:6.f)));
            for(int f=0;f<fins;f++){
                float k=float(f)/fins;
                V lo=mix(b,e,k),hi=mix(t,p,k);
                float width=(f==0?.77f:.32f);
                strap(lo,hi,edge,width,f==0?metal:steel);
                if (f==0 && a.landmark) strap(lo+.8f*norm(edge),hi+.8f*norm(p-t),edge,.31f,lit);
            }
            if((a.type==5 || a.type==1) && len(edge)>8.f){
                int spans=std::max(1,int(dh/30));
                for(int j=0;j<spans;j++){
                    float q=float(j)/spans,r=float(j+1)/spans;
                    V ql=mix(b,t,q),qr=mix(e,p,q),rl=mix(b,t,r),rr=mix(e,p,r);
                    V shift=norm(cross(t-b,edge))*.23f;
                    strap(ql+shift,rr+shift,edge,.85f,metal);
                    strap(qr+shift,rl+shift,edge,.85f,metal);
                }
            }
        }
    }
    void crown(){
        float h=a.h, w=a.w, d=a.d;
        V top=base(h);
        if(a.type==1 || a.type==3) {
            float H=a.h*.132f;
            volume(h,h+H*.49f,.37f,.205f,metal);
            volume(h+H*.49f,h+H*.77f,.205f,.062f,trim);
            tube(top+V(0,H*.68f,0),top+V(0,H*1.3f,0),.52f,steel,5);
            if(lod>0) {
                for(int k=0;k<4;k++)band(h+.07f*H*k,.407f-.025f*k,.54f,lit);
                int count=(a.type==1?8:12);
                for(int i=0;i<count;i++) {
                    float turn=tau*i/count;
                    V ray(cosf(turn),0,sinf(turn)),side(-ray.z,0,ray.x);
                    V lo=top+ray*(w*.29f)-V(0,3,0);
                    V hi=top+ray*(w*.07f)+V(0,H*(i%2?.72f:.54f),0);
                    strap(lo,hi,side,1.8f,trim);
                    strap(lo+.1f*ray,hi+.1f*ray,side,.77f,lit);
                }
                spark(top+V(0,H*1.29f,0),2.f,V(1.35f,.12f,.08f));
            }
        } else if(a.type==4) {
            // Open coronet, like two intersecting meridians of an armillary sphere.
            float R=w*.355f;
            V hub=top+V(0,R*.97f,0);
            int seg=lod==0?12:24;
            for(int k=0;k<(lod?2:1);k++){
                float angle=.49f+k*1.38f;
                V side(cosf(angle),0,sinf(angle));
                auto moon=[&](int i){float t=tau*i/seg;return side*sinf(t)+V(0,cosf(t),0);};
                for(int i=0;i<seg;i++){
                    V r=moon(i),s=moon(i+1);
                    quad(hub+r*R,hub+s*R,hub+s*(R-1.9f),hub+r*(R-1.9f),trim);
                    if(lod>0)quad(hub+r*(R-1.9f),hub+s*(R-1.9f),hub+s*(R-2.54f),hub+r*(R-2.54f),lit);
                }
            }
            tube(top,top+V(0,R*1.52f,0),.89f,metal,5);
            if(lod>0){ ball(hub,V(R*.18f),lit,8);spark(hub,R*.53f,V(.91f,.47f,.13f)); }
        } else if(a.type==0 || a.type==5) {
            for(int i:{-1,1}){
                float H=unit(a.seed,i+35)*.08f*a.h+7;
                V x=V(i*w*.33f,0,-.28f*d);
                V lo=top+x,hi=lo+V(0,H,0);
                box((lo+hi)*.5f,{1.62f,H,1.65f},metal);
                if(lod>0) tube(hi,hi+V(0,5,0),.36f,lit,4);
            }
        }
        if(lod>0 && cam.y>top.y){
            float strip=(a.type==3 || a.type==1)?.43f:a.type==0?.77f:a.type==2?.82f:.92f;
            if(lod>1) {
                for(int i=0;i<n;i++) {
                    V p=pt(i,h+.82f,strip),q=pt(i+1,h+.82f,strip);
                    strap(p,q,V(0,1,0),.47f,metal);
                    V drop(0,.82f,0);
                    strap(p,p-drop,q-p,.35f,metal);
                    strap((p+q)*.5f,(p+q)*.5f-drop,q-p,.35f,metal);
                }
                if(a.type!=1 && a.type!=3) {
                    V site=top+V(-w*.13f,.36f,-d*.085f);
                    box(site,{w*.38f,.93f,d*.47f},dark);
                    for(int k=0;k<5;k++){
                        V pl=site+V(-w*.14f+k*w*.07f,.57f,0);
                        box(pl,{w*.051f,.26f,d*.42f},glass);
                    }
                    V mast=top+V(.25f*w,0,-d*.22f);
                    tube(mast,mast+V(0,8.14f,0),.22f,metal,5);
                    tube(mast+V(0,7,0),mast+V(0,8.25f,0),.26f,lit,5);
                    for(int k=0;k<3;k++){
                        box(mast+V(0,3.3f+k*1.38f,0),{2.6f,.28f,.35f},metal);
                    }
                }
            }
            for(int i=0;i<(lod>1?5:2);i++){
                float rise=1+unit(a.seed,164+i)*3.f;
                V p=top+V((unit(a.seed,98+i)-.5f)*w*.54f,rise*.5f,(unit(a.seed,130+i)-.5f)*d*.52f);
                box(p,{3.2f,rise,4.4f},i%2?dark:metal);
                if(lod>1){
                    box(p+V(0,rise*.5f,0),{3.44f,.31f,4.63f},metal);
                    box(p+V(0,rise*.5f+.22f,0),{2.41f,.32f,3.33f},dark);
                }
            }
        }
    }
    void draw(){
        float h=a.h;
        switch(a.type){
        case 0:
            floors(0,.78f*h,1,.96f,0); floors(.78f*h,h,.79f,.79f,1);break;
        case 1:
            floors(0,.61f*h,1.,.97f,0); floors(.61f*h,.83f*h,.82f,.82f,1);
            floors(.83f*h,.935f*h,.679f,.679f,2); floors(.935f*h,h,.54f,.47f,3);break;
        case 2:
            floors(0,.42f*h,1.03f,1.03f,0); floors(.42f*h,.89f*h,.93f,.93f,1); floors(.89f*h,h,.84f,.84f,2);break;
        case 3:
            floors(0,.72f*h,.92f,.85f,0); floors(.72f*h,.93f*h,.85f,.59f,1); floors(.93f*h,h,.56f,.48f,2);break;
        case 4:
            floors(0,.65f*h,.97f,.81f,0); floors(.65f*h,.91f*h,.79f,.9f,1);
            floors(.91f*h,h,.99f,.96f,2);break;
        default:
            floors(0,h,.98f,.96f,0);
        }
        crown();
        if (lod>0 && visible(base(18),54)){
            float u=a.x>0?1:-1;
            float w=mix(9.f,15.f,unit(a.seed,22));
            float high=11+unit(a.seed,21)*37;
            V annex=base(high*.5f)+V(u*(a.w*.5f+w*.28f),0,0);
            box(annex,{w,high,a.d*.66f},glass);
            box(annex+V(0,high*.5f,0),{w+1,1.6f,a.d*.66f+1},metal);
            box(base(4),{57,8,57},steel);
            box(base(8),{58,1.13f,58},metal);
        }
    }
};

// Skyrail. Each crossing has four load paths along the cantilever and
// two separately paced trains. A full orbital period repeats at 48 s.
inline void crossing(float z, float h, float t, int count){
    M rail(0x324060,.2f,.07f), alloy(0x9fb7c6,.46f,.12f),
      copper(0xc07840,.6f,.19f), lights(0xffb166,.1f,1.23f),
      lane(0x57dffc,.06f,1.1f), car(0xf2dbc0,.28f,.08f);
    if(!visible({0,h,z},438)) return;
    for(int i=-6;i<6;i++){
        float x=block*(i+.5f);
        if(!visible({x,h,z},48))continue;
        box({x,h,z},{block,2.2f,9.6f},rail);
        for (float side:{-1.f,1.f}){
            box({x,h+1,z+side*4.8f},{block,.68f,.5f},lights);
            box({x,h+1.3f,z+side*2},{block,.52f,2.65f},alloy);
        }
        if (fabsf(x)>36){
            box({x,(h+street)*.5f,z},{3.2f,h-street,4.5f},rail);
            for(float side:{-1.f,1.f})tube({x,h-13,z},{x+side*9,h-1,z},.85f,alloy,5);
        }
    }
    if(visible({0,h+10,z},62)){
        for(float side:{-1.f,1.f}){
            auto arch=[&](float x){return V(x,h+30*(1-x*x*.000625f),z+side*5.7f);};
            for(int i=-10;i<10;i++){
                V a=arch(i*4), b=arch((i+1)*4);
                tube(a,b,1.02f,copper,6);
                tube(a+V(0,.95f,0),b+V(0,.95f,0),.32f,lights,4);
                if(i%2==0 && i>-10)tube(a,V(a.x,h,a.z),.24f,alloy,4);
            }
            for(float sign:{-1.f,1.f}){
                float x=sign*40;
                box({x,.5f*(street+h),z+side*5.4f},{4,h-street,3.3f},alloy);
            }
        }
    }
    for(float dir:{-1.f,1.f}){
        float front=dir*864*(fract(t/24.f+.41f+.17f*count+.093f*dir)-.5f);
        for(int i=0;i<5;i++){
            float x=front-dir*(i*12);
            V pos(x,h+3.1f,z+2*dir);
            if(fabsf(x)>426 || !visible(pos,8))continue;
            box(pos,{11.6f,2.85f,3.42f},car);
            box(pos+V(0,.14f,0),{11.84f,1.28f,3.56f},lane);
            box(pos+V(0,1.46f,0),{7.4f,.49f,2.33f},rail);
            if(i==0){
                spark(pos+V(6.1f*dir,0,0),3,V(.87f,.85f,.54f));
            }
        }
    }
}
inline void boulevard(float t){
    M pier(0x1a2944,.25f,.05f),road(0x17223a,.14f,.08f),tile(0x365073,.14f,.18f),
      laneway(0xf19a58,.1f,.95f),blue(0x80e9ff,.1f,1.1f);
    for(int j=-14;j<14;j++){
        float z=(j+.5f)*block;
        if(!visible({0,street,z},60))continue;
        for(int i:{-1,1}){
            box({i*26.f,street-1,z},{11,3,block},pier);
            box({i*20.6f,street+.44f,z},{.88f,.73f,block},laneway);
            for (int k=0;k<6;k++){
                float f=fract(unit(79+k+47*j,i)+t*i*(5.f/48));
                V p(i*(24.25f+3.1f*(k%2)),street+1,z+block*(f-.5f));
                box(p,{1.51f,1,3.77f},k%3==0?tile:road);
                box(p+V(0,.45f,1.9f*i),{1.49f,.45f,.39f},i>0?blue:laneway);
            }
        }
        V a(-21,street-1.2f,z-block*.5f), b=a+V(42,0,0), r(0,0,block);
        quad(a,b,b+r,a+r,M(0x226187,.61f,.34f,.2f));
        for(int i=0;i<67;i++){
            V off(1+unit(919*i+j,5)*38,0,unit(933*i+j,3)*block);
            float u=unit(71*i+j,29);
            V p=a+off+V(0,.18f,.64f*sinf(t*(tau/4)+u*50));
            V spec=mix(V(.15f,.48f,.66f),V(.94f,.67f,.43f),u*u);
            tri(p,p+V(.48f+.67f*u,0,.38f),p+V(2.9f*u+.65f,0,0),M(spec,.08f,.90f));
        }
    }
    // Tile the city plane rather than projecting near-clipped primitives
    // thousands of metres wide. This also avoids subpixel depth cancellation.
    for(int j=-22;j<22;j++)for (int i=-22;i<22;i++){
        float x=(i+.5f)*block,z=(j+.5f)*block;
        if(!visible({x,street,z},52))continue;
        V a(i*block,street-2,j*block),b=a+V(block,0,0),r(0,0,block);
        quad(a,a+r,b+r,b,road);
        if (abs(j)<13 && abs(i)<12){
            float dx=(i+(i>=0?.31f:.69f))*block;
            V aa(dx-5,street-1.2f,j*block),bb=aa+V(10,0,0);
            quad(aa,aa+r,bb+r,bb,tile);
            for (float dir:{-1.f,1.f}){
                V c(dx+dir*3.8f,street-.83f,j*block),d=c+V(.53f,0,0);
                quad(c,c+r,d+r,d,dir>0?laneway:blue);
            }
            if(abs(i)>0 && i!=-1) {
                V p(i*block,street-.74f,j*block-5),q=p+V(block,0,0),s(0,0,10);
                quad(p,p+s,q+s,q,tile);
                V stripe(0,.17f,4.6f),ll=p+stripe,rr=q+stripe;
                quad(ll,ll+s*.064f,rr+s*.064f,rr,laneway);
            }
        }
    }
}
inline void draw(float t,V camera){
    for(int i=-19;i<19;i++)for(int j=-19;j<19;j++){
        auto a=plan(i,j);
        float radius=a.h*.61f+24;
        V ctr(a.x,street+a.h*.555f,a.z);
        if(!visible(ctr,radius))continue;
        float dist=len(camera-ctr);
        if(dist>1780+a.h*.5f)continue;
        if(dist<660){
            float slice=a.h*.24f;
            bool on=false;
            float R=sqrtf(slice*slice*.25f+47*47);
            for(int s=0;s<5;s++) {
                if(visible({a.x,street+slice*(s+.5f),a.z},R)){on=true;break;}
            }
            if(!on)continue;
        }
        float local=sqrtf(a.x*a.x+a.z*a.z);
        int level=(local<278?3:local<436?2:local<655?1:0);
        if (dist>960)level=0;
        if (dist>750)level=std::min(level,1);
        if (dist>590)level=std::min(level,2);
        if(level==0) {
            M pane(rgb(0x36547e)*(.67f+unit(a.seed,6)*.71f),.25f,.08f,.46f,10);
            box({a.x,street+a.h*.5f,a.z},{a.w,a.h,a.d},pane);
            if(a.type==1 || a.type==3)
                box({a.x,street+a.h*1.063f,a.z},{a.w*.22f,a.h*.126f,a.d*.22f},M(0x806574,.26f,.09f));
        } else {
            Building(a,camera,level).draw();
        }
    }
    boulevard(t);
    crossing(-72,-59,t,0);
    crossing(-216,-77,t,1);
    crossing(144,-87,t,2);
    crossing(360,-69,t,3);
}
} // namespace aurelia
inline void city(float t,V camera){aurelia::draw(t,camera);}
inline V facade(V pos,V normal,V view,M mat){return aurelia::glazing(pos,normal,view,mat);}
