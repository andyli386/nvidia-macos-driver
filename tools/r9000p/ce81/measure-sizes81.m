#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <IOSurface/IOSurface.h>
#include <time.h>
#include <sys/sysctl.h>
#include <unistd.h>
static double ms(void){return clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1.e6;}
static long long counter(const char *name){long long v=0;size_t n=sizeof v;return sysctlbyname(name,&v,&n,NULL,0)==0?v:-1;}
#define GRANTS counter("debug.nvrmfb_vram_grants")
#define BYTES counter("debug.nvrmfb_vram_grant_bytes")
enum { N, BY, GATE, ALLOC, MAP, CLEAR, TOTAL, SMALLN, SMALLGATE, SMALLCLR, SMALLTOTAL, SMALLHIT, SMALLSKIP, SMALLLATE, LCOUNT };
typedef struct { long long v[LCOUNT]; } Grant;
static const char *names[5][13]={
 {"debug.nvrmfb_ce7405568_grants","debug.nvrmfb_ce7405568_gate_us","debug.nvrmfb_ce7405568_clear_us","debug.nvrmfb_ce7405568_total_us","debug.nvrmfb_ce7405568_ok","debug.nvrmfb_ce7405568_skip","debug.nvrmfb_ce7405568_late_hit","debug.nvrmfb_ce7405568_trial","debug.nvrmfb_ce7405568_verified","debug.nvrmfb_ce7405568_checked","debug.nvrmfb_ce7405568_desc","debug.nvrmfb_ce7405568_probe_us","debug.nvrmfb_ce7405568_reason"},
 {"debug.nvrmfb_ce11730944_grants","debug.nvrmfb_ce11730944_gate_us","debug.nvrmfb_ce11730944_clear_us","debug.nvrmfb_ce11730944_total_us","debug.nvrmfb_ce11730944_ok","debug.nvrmfb_ce11730944_skip","debug.nvrmfb_ce11730944_late_hit","debug.nvrmfb_ce11730944_trial","debug.nvrmfb_ce11730944_verified","debug.nvrmfb_ce11730944_checked","debug.nvrmfb_ce11730944_desc","debug.nvrmfb_ce11730944_probe_us","debug.nvrmfb_ce11730944_reason"},
 {"debug.nvrmfb_ce7864320_grants","debug.nvrmfb_ce7864320_gate_us","debug.nvrmfb_ce7864320_clear_us","debug.nvrmfb_ce7864320_total_us","debug.nvrmfb_ce7864320_ok","debug.nvrmfb_ce7864320_skip","debug.nvrmfb_ce7864320_late_hit","debug.nvrmfb_ce7864320_trial","debug.nvrmfb_ce7864320_verified","debug.nvrmfb_ce7864320_checked","debug.nvrmfb_ce7864320_desc","debug.nvrmfb_ce7864320_probe_us","debug.nvrmfb_ce7864320_reason"},
 {"debug.nvrmfb_ce28508160_grants","debug.nvrmfb_ce28508160_gate_us","debug.nvrmfb_ce28508160_clear_us","debug.nvrmfb_ce28508160_total_us","debug.nvrmfb_ce28508160_ok","debug.nvrmfb_ce28508160_skip","debug.nvrmfb_ce28508160_late_hit","debug.nvrmfb_ce28508160_trial","debug.nvrmfb_ce28508160_verified","debug.nvrmfb_ce28508160_checked","debug.nvrmfb_ce28508160_desc","debug.nvrmfb_ce28508160_probe_us","debug.nvrmfb_ce28508160_reason"},
 {"debug.nvrmfb_ce15_grants","debug.nvrmfb_ce15_gate_us","debug.nvrmfb_ce15_clear_us","debug.nvrmfb_ce15_total_us","debug.nvrmfb_ce15_ok","debug.nvrmfb_ce15_skip","debug.nvrmfb_ce15_late_hit","debug.nvrmfb_ce15_trial","debug.nvrmfb_ce15_verified","debug.nvrmfb_ce15_checked","debug.nvrmfb_ce15_desc","debug.nvrmfb_ce15_probe_us","debug.nvrmfb_ce15_reason"}};

static int selected;
static long long initial[5];
static int validModes(int initialize){
 const long long lengths[]={7405568,11730944,7864320,28508160,15794176};
 const long long padded[]={8388608,12582912,8388608,29360128,16777216};
 for(int i=0;i<5;i++){
   const char **q=names[i];
   long long value=counter(q[7]);
   if(value!=0 && value!=2)return 0;
   if(initialize)initial[i]=value;
   else if(value!=initial[i])return 0;
   if(value==2){
     long long cap=counter(q[10]),us=counter(q[11]);
     if(counter(q[8])!=1 || counter(q[9])!=lengths[i] ||
        (cap!=lengths[i] && cap!=padded[i]) || us<1 || us>8000 || counter(q[12])!=24)return 0;
   }
 }
 return 1;
}
static int snapshot(Grant *out){
 const char* keys[]={"debug.nvrmfb_large_n","debug.nvrmfb_large_bytes","debug.nvrmfb_large_gate_us",
                    "debug.nvrmfb_large_alloc_us","debug.nvrmfb_large_map_us","debug.nvrmfb_large_clear_us","debug.nvrmfb_large_total_us",names[selected][0],names[selected][1],names[selected][2],names[selected][3],names[selected][4],names[selected][5],names[selected][6]};
 for(unsigned i=0;i<5;i++){
   int good=1;
   for(unsigned k=0;k<LCOUNT;k++){
     out->v[k]=counter(keys[k]);
     if(out->v[k]<0)return 0;
   }
   for(unsigned k=0;k<LCOUNT;k++)if(out->v[k]!=counter(keys[k]))good=0;
   if(good)return 1;
 }
 return 0;
}
static IOSurfaceRef create(int w,int h){
 return IOSurfaceCreate((__bridge CFDictionaryRef)@{(id)kIOSurfaceWidth:@(w),(id)kIOSurfaceHeight:@(h),(id)kIOSurfaceBytesPerElement:@4,(id)kIOSurfacePixelFormat:@((uint32_t)'BGRA')});
}
int main(int argc,char**argv){ @autoreleasepool {
 const char *hit="debug.nvrmfb_ce_ok",*skip="debug.nvrmfb_ce_skip",*ce="debug.nvrmfb_ce_us";
 const char *timeout="debug.nvaccel_surface_gpu_timeouts",*late="debug.nvrmfb_flip_latch_late",*ft="debug.nvrmfb_flip_latch_timeouts",*modeKey="debug.nvrmfb_ce_trial";
 const long long t0=counter(timeout),l0=counter(late),f0=counter(ft),initialMode=counter(modeKey);
 if((initialMode!=0)||counter("debug.nvrmfb_ce_held")||counter("debug.nvrmfb_ce_fault")) return 81;
 const char *smallMode="debug.nvrmfb_ce15_trial";
 const long long sm0=counter(smallMode);
 if(!validModes(1))return 83;
 if(sm0==2 && (counter("debug.nvrmfb_ce15_verified")!=1 || counter("debug.nvrmfb_ce15_checked")!=15794176))return 84;
 Grant init={0};
 if(!snapshot(&init)){fprintf(stderr,"Timing counters unavailable, skipping workload.\n");return 72;}
 if(argc>1)return 0;
 id<MTLDevice> d=MTLCreateSystemDefaultDevice(); if(!d) return 2;
 fprintf(stderr,"device=%s\n",d.name.UTF8String);
 id<MTLCommandQueue> q=[d newCommandQueue];
 id<MTLBuffer> result=[d newBufferWithLength:256 options:MTLResourceStorageModeShared];
 if(!q||!result)return 3;
 puts("bytesWanted kind n create texture encode commit wait cleanup total grant MB bad stable nLarge bytes gate alloc map clear us sizeN sizeGate sizeClear sizeTotal sizeHit sizeSkip sizeLate hits skips engine exact");
 for(int dim=0;dim<5;dim++)for(int mode=0;mode<3;mode++){@autoreleasepool{
  selected=dim;
  if(!validModes(0))return 85;
  int w=2048, h=(int[]){904,1432,960,3480,1928}[dim];
  MTLTextureDescriptor *td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];td.storageMode=MTLStorageModeShared;td.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
  IOSurfaceRef held=mode?create(w,h):NULL;
  id<MTLTexture> fixed=(mode==2)?[d newTextureWithDescriptor:td iosurface:held plane:0]:nil;
  for(int i=0;i<6;i++){
   if(!validModes(0)||counter("debug.nvrmfb_ce_fault")||counter("debug.nvrmfb_ce_held")||counter(smallMode)!=sm0||counter("debug.nvrmfb_ce_busy")||counter(modeKey)!=initialMode||counter(timeout)!=t0||counter(late)!=l0||counter(ft)!=f0)return 82;
   long long g=GRANTS,z=BYTES,hits=counter(hit),skips=counter(skip),engine=counter(ce);
   Grant x={0},y={0};int stable=snapshot(&x);
   double t=ms(),b,c,e,f,j;
   int bad=0;
   @autoreleasepool{
    IOSurfaceRef s=mode?held:create(w,h);if(!s)return 4;
    b=ms();
    id<MTLTexture> tx=mode==2?fixed:[d newTextureWithDescriptor:td iosurface:s plane:0];if(!tx)return 5;
    c=ms();stable=stable&&snapshot(&y);hits=counter(hit)-hits;skips=counter(skip)-skips;engine=counter(ce)-engine;
    id<MTLCommandBuffer> cb=[q commandBuffer];
    MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor renderPassDescriptor];
    p.colorAttachments[0].texture=tx;p.colorAttachments[0].loadAction=MTLLoadActionClear;p.colorAttachments[0].storeAction=MTLStoreActionStore;p.colorAttachments[0].clearColor=MTLClearColorMake((double)(i%2),0.,1.,1.);
    id<MTLRenderCommandEncoder> enc=[cb renderCommandEncoderWithDescriptor:p];if(!enc)return 6;[enc endEncoding];
    id<MTLBlitCommandEncoder> bl=[cb blitCommandEncoder];if(!bl)return 7;
    [bl copyFromTexture:tx sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(1,1,1) toBuffer:result destinationOffset:0 destinationBytesPerRow:256 destinationBytesPerImage:256];[bl endEncoding];
    e=ms();[cb commit];f=ms();[cb waitUntilCompleted];j=ms();
    const unsigned char *cc=result.contents;
    bad=cb.status!=MTLCommandBufferStatusCompleted||cc[0]!=255||cc[1]!=0||cc[2]!=255*(i%2)||cc[3]!=255;
    if(!mode)CFRelease(s);
   }
   double k=ms();
   printf("%d %s %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %lld %.3f %d %d",w*h*4,(const char*[]){"fresh","wrap","reuse"}[mode],i,b-t,c-b,e-c,f-e,j-f,k-j,k-t,GRANTS-g,(BYTES-z)/1.e6,bad,stable);for(int z=0;z<LCOUNT;z++)printf(" %lld",y.v[z]-x.v[z]);printf(" %lld %lld %lld %lld\n",hits,skips,engine,BYTES-z);fflush(stdout);
   if(bad || (k-t)>500.)return 9;
   usleep(140000);
  }
  if(held)CFRelease(held);
 }}
 return 0;
}}
