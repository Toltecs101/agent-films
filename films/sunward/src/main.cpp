#include "shade.h"
#include "vfx.h"
#include "post.h"
using tic=std::chrono::steady_clock;
void render(float t,int w,int h,unsigned char *ptr){
 fr.init(w,h);fr.reset(t);direction(t);
 auto a=tic::now();
 geometry(t);
 if(alt<890&&fr.air<1){fr.offset={0,-alt,0};city(t,fr.cam.eye-fr.offset);fr.offset=V(0);}
 hero(t,fr.cam.f/len(fr.cam.eye)*1080.f/w>688?2:1);
 auto b=tic::now();shade();auto c=tic::now();drawDots();
 finish(ptr);
 auto d=tic::now();
 if(getenv("PROF"))fprintf(stderr,"t%.3f  %dx%d  %d tri (%ld raster)  %.1f geo   %.1f shade    %.1f post    %.1f total ms\n",t,w,h,fr.tris,fr.mats.size(),(b-a).count()/1.e6,(c-b).count()/1.e6,(d-c).count()/1.e6,(d-a).count()/1.e6);
}
int main(int argc,char**argv){
 if(argc<4)return 1;
 int w=atoi(argv[1]),h=w*5/4;int fps=argc>4?atoi(argv[4]):0;
 int start=fps?atoi(argv[2]):0,N=fps?atoi(argv[3]):1;
 initPlanet();initSolar();cloudscape::init();firmament::init();
 auto a=tic::now();
 const int n=min(8,omp_get_max_threads());
 vector<vector<unsigned char>> frames(n,vector<unsigned char>(w*h*3));
 FILE* f=fps?stdout:fopen(argv[3],"wb");if(!fps)fprintf(f,"P6\n%d %d\n255\n",w,h);
 for(int i=0;i<N;i+=n){
  int count=min(n,N-i);
  #pragma omp parallel for num_threads(n) schedule(static)
  for(int k=0;k<count;k++)render(fps?((start+i+k==fps*48-1)?0.f:(start+i+k)*(48.f/(fps*48-1))):float(atof(argv[2])),w,h,frames[k].data());
  for(int k=0;k<count;k++)fwrite(frames[k].data(),1,w*h*3,f);
  if(fps&&((i%(8*n)==0)||i+count==N))fprintf(stderr,"frames %d/%d (%.3f fps)\n",i+count,N,(i+count)*1.e9/(tic::now()-a).count());
 }
 fclose(f);
}
