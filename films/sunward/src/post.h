#pragma once
// Two optical scales of highlight scatter plus background lens softness.
struct Layer{
 int w,h;
 vector<V> p,q;
 Layer(int w,int h):w(w),h(h),p(w*h),q(w*h){}
 void blur(int r){
  float f=1.f/(r+r+1);
  for(int j=0;j<h;j++){
   V *src=p.data()+w*j,*dst=q.data()+w*j,acc=src[0]*r;
   for(int i=0;i<=r;i++)acc+=src[i];
   for(int i=0;i<w;i++){
     dst[i]=acc*f;acc+=src[min(w-1,i+r+1)]-src[max(0,i-r)];
   }
  }
  for(int i=0;i<w;i++){
   V acc=q[i]*r;
   for(int j=0;j<=r;j++)acc+=q[j*w+i];
   for(int j=0;j<h;j++){
     p[j*w+i]=acc*f;acc+=q[min(h-1,j+r+1)*w+i]-q[max(0,j-r)*w+i];
   }
  }
 }
 V sample(float x,float y)const{
   y=max(0.f,min(h-1.01f,y));x=max(0.f,min(w-1.01f,x));
   int i=(int)x,j=(int)y;float u=x-i,v=y-j;
   const V *t=p.data()+j*w+i;return mix(mix(t[0],t[1],u),mix(t[w],t[w+1],u),v);
 }
};
inline V ignition(V c){
 float l=mx(c);return c*min(.94f,max(0.f,(l-.821f)*.96f));
}
float filmcurve(float x){
 x=max(0.f,x-.011f);
 if(x>.62f){x-=.62f;return .62f+.438f*x/(x+.438f);}
 return x;
}
void finish(unsigned char *o){
 int w=fr.w,h=fr.h,a=(w+3)/4,b=(h+3)/4;
 Layer glow(a,b),wide(a,b);
 float dof=smooth(2.9,.93,len(fr.cam.eye));
 Layer bg(dof>0?a:1,dof>0?b:1);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int i=y*w+x,j=(y/4)*a+x/4;
  V c=fr.pix[i];
  glow.p[j]+=ignition(c)*.0625f;
  if(dof>0)bg.p[j]+=c*.0625f;
 }
 if(dof>0)bg.blur(max(1,w/505));
 int rad=max(1,int(w*.00215f));glow.blur(rad);glow.blur(rad);
 wide.p=glow.p;
 wide.blur(rad*4);wide.blur(rad*5);
 float scal=1.f/w;
 float exp=1+.037f*fr.cloud;
 for(int y=0;y<h;y++){
 float v=(y+.5f-h*.5f)*scal,sy=y*.25f-.375f;
 for(int x=0;x<w;x++){
  int i=y*w+x;
  float u=(x+.5f-w*.5f)*scal;
  float sx=x*.25f-.375f;
  V c=fr.pix[i];
  if(dof>0&&fr.z[i]<.17f)c=mix(c,bg.sample(sx,sy),dof*.84f);
  float lum=dot(c,V(.244,.662,.094));
  c=mix(V(lum),c,1.051f);
  float r=u*u+v*v;
  c=c*(exp*(.997f-.293f*r-.187f*r*r));
  V l=glow.sample(sx,sy),d=wide.sample(sx,sy);
  c+=l*.213f+d*.247f;
  c=c*V(1.01f,1.0f,1.043f)+V(-.012f,-.01f,.001f);
  c=V(filmcurve(c.x),filmcurve(c.y),filmcurve(c.z));
  float grain=(ihash(i+unsigned(fr.t*60)*273u)>>8)*(3.44f/16777216.f)-1.22f;
  c=vmin(vmax(c*255+V(grain),0),255);
  *o++=(unsigned char)c.x;*o++=(unsigned char)c.y;*o++=(unsigned char)c.z;
 }
 }
}
