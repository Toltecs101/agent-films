#pragma once
// Primary feathers are two curved vanes folded about a metallic shaft.
V polar(float a){return {cosf(a),sinf(a),0};}
V cold(.09,.923,1.43),warm(1.8,.887,.212),sunlit(1.39,1.051,.554);
void ellipse(V o,V x,V y,float w,V c,float a=0,float lenA=TAU,int steps=90){
 auto point=[&](float v){return o+x*cosf(v)+y*sinf(v);};V prev=point(a);
 for(int i=1;i<=steps;++i){V q=point(a+lenA*i/steps);streak(prev,q,w,c);prev=q;}
}
void pin(V p,float size,V c){
 spark(p,size*2,c*1.5f);spark(p,size*6,c*.26f);
 streak(p-fr.cam.R*size*4,p+fr.cam.R*size*4,size*.4,c*.92f);
 streak(p-fr.cam.U*size*3,p+fr.cam.U*size*3,size*.28,c*.78f);
}
void lightBurst(V p,float rad,V c,float k,int count,float ang,float twist){
 for(int i=0;i<count;i++){
  float a=ang+i*TAU/count;
  V v=polar(a);
  float s=rad*((i%3)?1.147:1.39);
  streak(p+v*rad,p+polar(a+twist)*s,rad*(i%3?.011:.028),c*k);
 }
}
void core(float t){
 V center(0,.43,.183);
 float e=1-smooth(12,16,t)+smooth(43,45.17,t),period=TAU*t/48;
 float k=.808f+.192f*cosf(9*period)+.8f*bump(t,.08,1.92)+.56f*bump(t,44.5,46.41);
 float a=period*19+.48f*sinf(period*16);
 M plate(0x0e3764,.64,.12,.17,1);
 ball(center,{.081f,.081f,.012f},plate,48);
 for(int j=0;j<3;j++){
   float angle=(j==1?-a:a)+.235f*j;
   float rad=.056f+.01f*j;
   V anchor=center+V(0,0,.012f);
   ellipse(anchor,V(rad,0,0),V(0,rad,0),j==2?.002:.00126,(j==0?warm:cold)*(.29f+k*e*.73f),0,TAU,86);
   for(int i=0;i<19;i++){
    V v=polar(i*TAU/19+angle);
    if(j==0)streak(anchor+v*.035f,anchor+polar(i*TAU/19+angle+.226)*.054f,.0021f,warm*(.31f+k*e));
    if(j==1)streak(anchor+v*rad,anchor+v*(rad+.008f),.00164f,sunlit*(.45f+e));
   }
 }
 if(e>.001){
   V p=center+V(0,0,.017);
   ball(p,V(.042f,.042f,.022f)*sqrtf(e),M(V(1,.511,.043),0,1.625f*k),44);
   spark(p+V(0,0,.025),.05f,sunlit*e*1.51f);
   spark(p+V(0,0,.030),.153f,warm*(.257f*k*e));
   pin(p+V(0,0,.028),.012f,sunlit*(k*e));
   fr.lights.push_back({p+V(0,0,.111),V(1,.494,.111),e*(.75f+.61f*k),.145f});
 }
}
// The eight long outer remiges, a fan of secondaries and two rows of coverts.
void wings(float t){
 float gather=pulse(t,2.25,5.47,6.31,7.68);
 float jet=pulse(t,7.14,8.45,13.85,16.8);
 float ignite=pulse(t,18.4,22.5,23,24.5)*.46f;
 float spread=pulse(t,24.93,26.94,31.71,34.5);
 float birth=pulse(t,2.15,4.24,14.66,17.42)+pulse(t,18.35,21.74,32.83,35.14);
 float active=max(max(gather,jet),max(ignite,spread));
 if(birth<=.001)return;
 float opening=sat(gather+ignite+spread+.17f*jet);
 float power=bump(t,4.1,6.09)+bump(t,25.28,28.08)+.45f*spread;
 float sc=(.16f+.77f*opening+.73f*jet+.446f*spread)*birth;
 float beat=.064f*sinf(3.4*t)+.26f*bump(t,4.16,5.13)-.213f*bump(t,5.51,6.45)+.381f*bump(t,25.38,27.3)-.17f*bump(t,27.44,29.24);
 for(int s:{-1,1}){
  V root(s*.108,.395,-.156);
  float side=s;
  auto feather=[&](int row,int i,int count){
   float u=i*1.f/(count-1);
   float L=row==0?1:row==1?.705f:.458f;
   float fan=opening;
   float phi=-1.06f+fan*(1.049+beat)-.067f*jet;
   float ph=sinf(t*3.64f-u*2.23f+row*.46f);
   float curl=(1-.68f*u)*(.8f+ph*.139f);
   float delayed=powf(sat(birth*1.91f-.75f*u-row*.077f),.7f);
   float tipL=L*sc*delayed;
   if(tipL<.009)return;
   V p0( .104f+.328f*(1-u), .013f+.309f*(1-u),-.08f);
   V p1( .54f+.286f*(1-u), .31f+.382f*(1-u),-.175f-.099f*sinf(u*3.14f));
   float arch=1.45f-.51f*u+.214f*sinf(PI*u);
   V p2(arch,.655f-1.32f*u,-.286f-.236f*u);
   V p3(1.95f-.35f*u-.843f*u*u,1.51f-2.34f*u+.113f*ph,-.29f-.45f*u-.204f*ph);
   p3.x+=row*.079f;p3.y-=row*.067f;
   p3.z+=(u*.56f-.73f)*(1-opening)+.163f*row;
   p2.z+=.106f*row;
   p0.y-=row*.022f;p1.y-=row*.022f;p0.z+=row*.065f;p1.z+=row*.097f;
   float width=(.14f+.044f*u)*tipL;
   auto transform=[&](V p){p.y*=.509+.491*fan;p.y+=.1f*ph*p.x*(1-fan);p.z-=p.x*.516f*jet;
    p=rz(p,phi);p.x*=side;return root+p*tipL;};
   V start=transform(p0);
   V old[7],oldN[7];
   int n=18;
   for(int j=0;j<=n;j++){
    float v=j*1.f/n,h=1-v;V center=p0*h*h*h+p1*3.f*v*h*h+p2*3.f*v*v*h+p3*v*v*v;
    V tangent=norm((p1-p0)*h*h+(p2-p1)*(2.f*v*h)+(p3-p2)*v*v);
    V off=norm(cross(V(0,0,1),tangent));off.z=.15f+ph*.27f;
    V front=norm(cross(tangent,off));
    float W=width*powf(max(.0001f,4*v*h),.67f)*(.48f+v*.483f);
    const float cols[7]={-1,-.898,-.061,0,.078,.924,1};
    V pts[7],ns[7];
    for(int k=0;k<=6;k++){
     float x=cols[k];
     V Q=center+off*(W*x/tipL)+front*((.278f*(1-fabsf(x))-.24f*x*x)*W/tipL);
     pts[k]=transform(Q);
     V normal=rz(norm(front+off*(.538f*x+(x>0?.215f:-.215f))),phi);normal.x*=side;ns[k]=normal;
     if(j&&k){
      int c=k==1||k==6?0xe69231:k==3||k==4?0xffde7b:k==2?0x0d5088:0x0e88a8;
      if(row==1&&k==5)c=0x52d6db;
      if(row==2&&k==2)c=0xef8331;
      if(row==2&&k==5)c=0xffdb83;
      M mat(c,.64,.091+.076*power,.233f,1);
      if(k==4||k==3||k==1)mat=M(V(1.f,.582f,.191f),.45f,.6f+.642f*power);
      quad(old[k-1],old[k],pts[k],pts[k-1],oldN[k-1],oldN[k],ns[k],ns[k-1],mat);
     }
    }
    if(j){
     if(j>9){
      for(int l:{0,6})streak(old[l],pts[l],.0072f*sc,(l?warm:cold)*(.67f+power*.354f));
      if(row==0&&j%2==0)streak(pts[3],old[5],.0034f*sc,sunlit*.77f);
     }
     streak(old[3],pts[3],.011f*sc,(row==1?cold:warm)*(.606f+.48f*power));
    }
    for(int k=0;k<=6;k++){old[k]=pts[k];oldN[k]=ns[k];}
   }
   if(row==0){
    pin(old[3],(.012f+.015f*power)*sc,sunlit*(.696f+power*.54f));
    if(jet>.01)streak(old[3],old[3]+V(.054*s,-jet*(.54+.089*cosf(t*11+2*i)),-.26),.019f*sc,cold*jet);
   }
  };
  for(int row=0;row<3;row++){int n=12-row*2;for(int i=0;i<n;i++)feather(row,i,n);}
  ball(root,V(.097,.143,.081)*birth,M(0xe9982c,.8),16);
 }
}
void motes(float t){
 float a=TAU*t/48;
 Rng rng{922};
 float launch=pulse(t,6.95,7.79,13.3,16.61);
 float space=pulse(t,14,17,41.14,43.73);
 float storm=pulse(t,21,25.5,32.23,35.83);
 float wind=launch-pulse(t,42.25,43.55,44.56,46.52);
 for(int i=0;i<1260;i++){
  float r=.355f+sq(rng.f())*4.387f;
  float angle=TAU*rng.f()+a*(int(rng.f()*3)+1)+.247f*sinf(a*9);
  float speed=int(6+rng.f()*15);
  float h=frac(rng.f()+t*speed/48.f-9*smooth(7.13,16.81,t)+4*smooth(42.16,46.55,t));
  float gain=sat(sinf(h*PI)*4);
  float y=-3+6*h;
  V p(r*cosf(angle),y,r*sinf(angle));p+=V(.143f*sinf(a*16+angle*4),0,.121f*cosf(a*11+angle*5));
  float z=dot(p-fr.cam.eye,fr.cam.F),opacity=gain*smooth(.24,.67,z);
  float k=rng.f(),size=.0015f+sq(rng.f())*.0104f;
  V c=(k<.29f?cold:k<.72?warm:sunlit);
  if(!visible(p,size+.17f)||opacity<.005)continue;
  opacity*=(.554f+.46f*sq(sinf(angle*3-a*15)))*(1-.58f*space+.56f*storm);
  opacity*=1-.43f*fabsf(wind);float stretch=.009+.229f*fabsf(wind)+.040f*storm;
  V v=V(-sinf(angle)*.013,stretch*(1-2*launch),cosf(angle)*.007);
  streak(p,p+v,size,c*(.814f*opacity));
  spark(p,size*2.82f,c*(.431f*opacity));
  if(k>.926f)pin(p,size*1.22f,c*opacity);
  if(z<.91)spark(p,size*(3.15f+3.f*sq(1-z)),c*(.12f*opacity));
 }
}
void halo(float t){
 float loop=TAU*t/48, sunGate=pulse(t,14,18.4,29,35);
 float shine= .745f*(1-.975f*pulse(t,4,6.9,43.5,46.71));
 V o(0,.798,-.246);
 float r=.286f+.02f*sinf(12*loop)+.51f*pulse(t,1,3.7,4.62,6.8);
 for(int j=0;j<4;j++){
  float rad=r*(1+j*.039f+(j==3?.075f:0));
  V c=(j==1?cold:warm)*shine;
  ellipse(o,V(rad,0,0),V(0,rad,0),j==0?.006f:.0022f,c*(j==0?.97f:.66f));
 }
 lightBurst(o,r*1.112,sunlit,shine,72,loop*3,.022f);
 for(int i=0;i<12;i++){V p=o+polar(loop*3+i*TAU/12)*r*1.19f;
  pin(p,.006,sunlit*shine);
 }
}
// A pair of coherent outflow tubes couples the distant star to the gloves.
void weave(float t){
 float charge=pulse(t,18.9,22.8,34.5,36.48);
 float k=pulse(t,21.4,25.55,33.45,35.48);
 float impact=bump(t,25.033,26.575);
 Rng gen{121};
 for(int s:{-1,1}){
  V p=heroPalm(t,s);
  float heat=charge+.73f*pulse(t,3.77,5.147,7.7,9);
  if(heat<.001)continue;
  V start=p+V(s*.034f,.074,.057f);
  V color=s<0?cold:V(1.7,.76,.212);
  fr.lights.push_back({start+V(0,.048,.085),color,1.048f*heat,.245f});
  spark(start,.21f,color*(.48f*heat));
  pin(start,.043f*heat,sunlit*heat);
  float r=(.113f+.139f*charge+.171f*impact)*heat;
  for(int j=0;j<4;j++){
   float a=s*.944f*t*(1+(j%2))+.4*j;
   V axis=norm(V(.44f*sinf(a),.569f*cosf(a),1.f));
   V up=norm(cross(axis,V(1,0,0))),right=cross(up,axis);
   V arc=j==0?sunlit:color;
   ellipse(start,right*r,up*r,.0097f*heat,arc*.857f,a,TAU*.762f,56);
   V q=start+right*r*cosf(a)+up*r*sinf(a);
   pin(q,.012f*heat,arc);
   r*=.892f;
  }
  if(k<=.002)continue;
  for(int j=0;j<11;j++){
   float h=gen.f()*TAU;
   float speed=.9f+gen.f()*1.27f;
   float reach=gen.f();
   V prev;
   for(int i=0;i<=59;i++){
    float u=i/59.f;
    float v=u*u*(3-2*u);
    float x=sin(PI*u);
    float ang=h+speed*(t-3.1f*u)*s;
    float twist=fr.solarR*(.178f+.52f*reach);
    V dest=fr.solarP+V(s*twist,-fr.solarR*sqrtf(1-sq(twist/fr.solarR))*.938f,-.41f*fr.solarR);
    V b=mix(start,dest,v)+V(s*.381f,.481,.11)*(x*k);
    float d=(1.62f+.47f*reach)*x*(.081f+.43f*v);
    V q=b+V(cosf(ang)*d,sinf(ang)*d,.31f*d)*k;
    q+=V(.064f*sinf(ang*3.14+u*41),.08f*cosf(ang*2.43+u*45),0)*x;
    float gate=smooth(u-.23f,u+.097f,k*1.18f);
    if(i&&gate>.01f){
     float w=(.0058f+.027f*v)*(.681f+reach)*(.054f+.946f*smooth(34.78,32.58,t));
     V col=(j<3?sunlit:color)*(gate*(.34f+.25f*reach+.262f*impact));
     streak(prev,q,w*2,col);
     if(j==1||j==5)streak(prev,q,w*8,col*.24f);
     if(frac(speed*t+u*3.4+h)>.89f)spark(q,w*2.72f,sunlit*(.85f*gate));
    }
    prev=q;
   }
  }
 }
}
void currents(float t){
 float ignite=pulse(t,24.98,25.69,31.96,34.85);
 float load=pulse(t,21.82,24.93,32.74,35.26);
 V c=fr.solarP;
 if(load>0){
  float R=fr.solarR;
  for(int j=0;j<5;j++){
   float angle=.39f*t+2.5f*j;
   V a=rz(V(1,0,0),angle),b=rz(V(0,.313f,.95f),angle);
   float r=R*(1.22f+.094f*j);
   V color=(j==0||j==2?cold:warm)*load;
   ellipse(c,a*r,b*r,.0347f*load*sqrtf(R),color*.74f,t*(1-.16f*j),TAU*sat(1.14f*load),162);
   for(int k=0;k<7;k++){
    float q=t*(1-.16f*j)+k*.87f;
    V p=c+(a*cosf(q)+b*sinf(q))*r;
    pin(p,.054f*load*sqrtf(R),color*ignite);
   }
  }
 }
 for(int n=0;n<6;n++){
  float start[]={7.39,7.55,25.44,25.68,28.57,31.184};
  float u=(t-start[n])/(n<2?1.12f:2.63f);
  if(u<0||u>1)continue;
  float f=1-sq(1-u);
  V o=n<2?V(0,-.46f-3.5f*f,0):V(0,1.14f+f*1.592f,1.31f+3.14f*f);
  float rad=.033f+f*(n<2?4.f:6.877f);
  V axisX(1,0,0),axisY=n<2?V(0,0,1):rx(V(0,1,0),.918f-.326f*u);
  float gain=pulse(u,0,.031,.271,1);
  for(int j=0;j<4;j++){
   V color=(n%2==0?cold:warm)*(gain*(j==0?1.12f:.411f));
   float r=rad*(1-j*.036f);
   ellipse(o,axisX*r,axisY*r,(j==0?.057:.017)*(.35f+u),color,0,TAU,132);
   if(j==0)ellipse(o,axisX*r,axisY*r,.26f*(.35f+u),color*.152f,0,TAU,132);
  }
  for(int i=0;i<100;i++){
   float a=i*TAU/100;V v=axisX*cosf(a)+axisY*sinf(a);
   streak(o+v*rad,o+v*rad*(1.03f+.056f*sq(cosf(13*a))),.008f,sunlit*gain);
  }
 }
 float scatter=pulse(t,25.36,26.15,34,36.47);
 if(scatter>0){
  Rng rng{195};
  for(int i=0;i<658;i++){
   float a=rng.f()*TAU;
   float u=frac(rng.f()+(t-25.5)*(.176f+.239f*rng.f()));
   float height=rng.f();
   float rad=(.68f+u*(1.6f+3.9f*height))*scatter;
   float w=.009f+.031f*rng.f();
   V p(rad*cosf(a),1.206f+rad*sinf(a),1.27f-3.54f*u+height*.984f);
   V d=norm(V(cosf(a),sinf(a),-.56f));
   V right=norm(cross(d,V(sinf(6.3f*t+a),.76f,cosf(4.23f*t+a))));
   float g=sin(PI*u)*scatter;w*=g;
   tri(p+d*w*(.73f+height),p-d*w*2.7f,p+right*w*.547f,M(i%4?0xc78637:0x3069ba,.793f,.31f));
   streak(p,p-d*w*3,w*.44f,(i%3?warm:cold)*g);
  }
 }
 float condense=pulse(t,32.3,34.4,40.72,43.1);
 if(condense>.002){
  float r=(fr.solarR*1.28+.086f)*condense;
  for(int i=0;i<3;i++){
   float a=i*PI/3+t*.66f;
   V x=rz(V(1,0,0),a),y=rz(V(0,.417f,.905f),a);
   float k=2.57*t+i*TAU/3;
   V p=c+x*r*cosf(k)+y*r*sinf(k);
   pin(p,.0068f*condense,sunlit*.94f);
   ellipse(c,x*r,y*r,.0033f*condense,cold*.762f,k-4.137f,4.137f,66);
  }
 }
}
void geometry(float t){core(t);wings(t);halo(t);motes(t);weave(t);currents(t);}
