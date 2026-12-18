#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
struct device { unsigned char pad[0xac]; char name[96]; };
struct mix { unsigned char pad[0x18]; uint32_t devs; };
struct pcm { struct device *dev; unsigned char pad[0x98]; struct mix *m; };
extern uint32_t display_mixer_caps(const struct pcm *);
static int tests;
static uint32_t compare(struct pcm *pcm, uint32_t value) {
 const struct pcm before=*pcm;
 uint32_t r=display_mixer_caps(pcm);
 assert(memcmp(&before,pcm,sizeof before)==0);
 assert(r==value); ++tests; return r;
}
int main(void){
 _Static_assert(__builtin_offsetof(struct pcm,m)==0xa0,"layout");
 _Static_assert(__builtin_offsetof(struct device,name)==0xac,"layout");
 _Static_assert(__builtin_offsetof(struct mix,devs)==0x18,"layout");
 struct pcm pcm={0}; struct device dev={0}; struct mix mix={0};
 compare(&pcm,0);pcm.dev=&dev;compare(&pcm,0);
 pcm.m=&mix;
 const char *names[]={"NVIDIA (0x009f) (HDMI/DP 8ch)","Realtek (0x0287) (Analog)","", "NVIDIA (0x009f) (Analog)", "NVIDIA (0x009f) (HDMX/DP 8ch)"};
 for(unsigned i=0;i<5;i++){
  snprintf(dev.name,sizeof dev.name,"%s",names[i]);
  for(unsigned j=0;j<65536;++j){
   mix.devs=(j<<16)|j;
   compare(&pcm,i==0 ? 0 : mix.devs);
  }
  pcm.m=NULL;compare(&pcm,0);pcm.m=&mix;
 }
 printf("ROUTE_PASS %d cases\n",tests);
 // Simulate the existing NMXAudio gain table, with its 1.07646f ratio.
 float v[101]={0}; v[100]=1.0f;
 for(unsigned n=99;n>0;--n)v[n]=v[n+1]/1.07646f;
 for(unsigned n=0;n<=100;++n){
  float x=v[n];assert(x>=0 && x<=1 && (n==0||x>v[n-1]));
  if(n==62||n==100||n==50||n==0)printf("level %u sample_multiplier %.6f\n",n,x);
  for(int s=-100;s<=100;s++){float input=s/100.0f;float y=input*x;assert(fabsf(y)<=fabsf(input));if(n==0)assert(y==0);if(n==100)assert(y==input);}
 }
 puts("GAIN_MODEL_PASS 0..100");
}
