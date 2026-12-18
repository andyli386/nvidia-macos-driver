// Private kernel-to-kernel request. No userspace handles, offsets or addresses.
#ifndef NVRM_CE_TRIAL_H
#define NVRM_CE_TRIAL_H
#define NVRM_CE_FN "NVRMClearFreshGrantTest8"
// The device maps the logical KMS extent at offset 0. The RM allocation can
// include a tail. Its capacity must never be used as the CE length.
#define NVRM_CE_BYTES 30670848ull
#define NVRM_CE_PADDED_BYTES 31457280ull
#define NVRM_CE15_BYTES 15794176ull
#define NVRM_CE15_PADDED_BYTES 16777216ull
#define NVRM_CE74_BYTES 7405568ull
#define NVRM_CE78_BYTES 7864320ull
#define NVRM_CE117_BYTES 11730944ull
#define NVRM_CE285_BYTES 28508160ull
static inline int nvrmCeLogicalOK(unsigned long long bytes)
{
    return bytes==NVRM_CE_BYTES || bytes==NVRM_CE15_BYTES ||
           bytes==NVRM_CE74_BYTES ||
           bytes==NVRM_CE78_BYTES ||
           bytes==NVRM_CE117_BYTES ||
           bytes==NVRM_CE285_BYTES;
}
static inline int nvrmCeExtentOK(unsigned long long logical, unsigned long long capacity)
{
    if (logical==NVRM_CE74_BYTES)
        return capacity==logical || capacity==8388608ull;
    if (logical==NVRM_CE78_BYTES)
        return capacity==logical || capacity==8388608ull;
    if (logical==NVRM_CE117_BYTES)
        return capacity==logical || capacity==12582912ull;
    if (logical==NVRM_CE285_BYTES)
        return capacity==logical || capacity==29360128ull;
    if (logical==NVRM_CE15_BYTES)
        return capacity==logical || capacity==NVRM_CE15_PADDED_BYTES;
    return logical == NVRM_CE_BYTES && logical <= capacity &&
           (capacity == NVRM_CE_BYTES || capacity == NVRM_CE_PADDED_BYTES);
}
enum { CE_NOT_STARTED=0, CE_COMPLETE=1, CE_UNCERTAIN=2 };
struct NVRMClearTrial {
    void *device;
    void *allocation;
    unsigned long long bytes;
    unsigned int outcome;
    unsigned int inspectOnly;
    unsigned int reason;
    unsigned long long descriptorBytes;
    unsigned long long expectedDescriptorBytes;
};
#endif

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cerrno>
#include <vector>
#include <algorithm>
using NvU64=uint64_t;using NvU32=unsigned;using SInt64=int64_t;
constexpr int NV_OK=0,ADDR_FBMEM=1,NV0050_CTRL_MEMSET_FLAGS_ASYNC=1;
struct OBJGPU{};struct OBJCHANNEL{OBJGPU*pGpu;unsigned channelNumGpFifioEntries=16,lastSubmittedEntry=1;};
struct CeUtils{OBJCHANNEL*pChannel;NvU64 lastSubmittedPayload=12;};struct MemoryManager{CeUtils* pCeUtils;};
struct MEMORY_DESCRIPTOR{OBJGPU *pGpu; int type;NvU64 size;};
struct Memory{MEMORY_DESCRIPTOR *pMemDesc;};struct RsClient{};
struct CEUTILS_MEMSET_PARAMS{ MEMORY_DESCRIPTOR*pMemDesc;NvU64 offset,length;unsigned pattern,flags;NvU64 submittedWorkId; };
OBJGPU dev,other;OBJCHANNEL channel{&dev};CeUtils engine{&channel};MemoryManager mm{&engine};MEMORY_DESCRIPTOR desc{&dev,1,NVRM_CE_BYTES}; Memory memory{&desc}; RsClient client;
int mode,submitted,cpu,called,depth,refs,released,waits,cycles;
uint64_t now;
MemoryManager* GPU_GET_MEMORY_MANAGER(OBJGPU*){return &mm;}
int ceutilsIsSubmissionPaused(CeUtils*){return mode==2;}
int serverGetClientUnderLock(int*,NvU32,RsClient**c){*c=&client;return mode==3;}
int memGetByHandle(RsClient*,NvU32,Memory**m){*m=&memory;return mode==4;}
int memdescGetAddressSpace(MEMORY_DESCRIPTOR*m){return m->type;}
NvU64 memdescGetSize(MEMORY_DESCRIPTOR*m){return m->size;}
#define FORCE_VMMU_TRANSLATION(md,a) 0
bool memdescGetContiguity(MEMORY_DESCRIPTOR*,int){return mode!=17;}
unsigned READ_CHANNEL_PB_SEMA(OBJCHANNEL*){return mode==18?2:0;}
uint64_t osGetMonotonicTimeNs(){return now;}
void osDelayUs(unsigned n){waits++;now+=1000*n;}
uint64_t ceutilsUpdateProgress(CeUtils*c){
 if(mode==19||((mode==20||mode==27)&&submitted&&waits<((mode==27)?3:4000)))return c->lastSubmittedPayload-1;
 if(mode==21&&submitted)return c->lastSubmittedPayload+1;
 return c->lastSubmittedPayload;
}
int g_resServ;
std::vector<NvU64> words(NVRM_CE_BYTES/8);
int ceutilsMemset(CeUtils*c,CEUTILS_MEMSET_PARAMS*p){
 assert(p->pMemDesc==&desc&&!p->offset&&nvrmCeLogicalOK(p->length) && p->length<=p->pMemDesc->size&&!p->pattern&&p->flags==1);
 ++submitted;if(mode==6)return 0x65;
 p->submittedWorkId=++c->lastSubmittedPayload;
 if(mode==22)p->submittedWorkId++;
 std::fill(words.begin()+p->offset/8,words.begin()+(p->offset+p->length)/8,0ull);
 if(mode==7)words[p->length/8-1]=1;
 if(mode==30)words[101]=1;
 return 0;
}
static unsigned int nvrmTrialLocked(OBJGPU *gpu, NvU32 client, NvU32 handle, struct NVRMClearTrial *q)
{
    const NvU64 size=q->bytes;
    MemoryManager *mm = GPU_GET_MEMORY_MANAGER(gpu);
    RsClient *owner = NULL;
    Memory *mem = NULL;
    q->reason=10;
    if (!mm || !mm->pCeUtils) return CE_NOT_STARTED;
    q->reason=11;
    if (ceutilsIsSubmissionPaused(mm->pCeUtils)) return CE_NOT_STARTED;
    q->reason=12;
    if (serverGetClientUnderLock(&g_resServ,client,&owner)!=NV_OK || !owner) return CE_NOT_STARTED;
    q->reason=13;
    if (memGetByHandle(owner,handle,&mem)!=NV_OK || !mem || !mem->pMemDesc) return CE_NOT_STARTED;
    MEMORY_DESCRIPTOR *md = mem->pMemDesc;
    q->reason=14;
    if (md->pGpu!=gpu || memdescGetAddressSpace(md)!=ADDR_FBMEM) return CE_NOT_STARTED;
    q->reason=15;
    q->descriptorBytes=memdescGetSize(md);
    if (!nvrmCeExtentOK(size,q->descriptorBytes)) return CE_NOT_STARTED;
    // Inspect and use the same allocation class. Never submit on size drift.
    q->reason=25;
    if (!q->inspectOnly && q->expectedDescriptorBytes!=q->descriptorBytes)
        return CE_NOT_STARTED;
    CeUtils *ce = mm->pCeUtils;
    OBJCHANNEL *ch = ce->pChannel;
    q->reason=16;
    if (!ch || ch->pGpu!=gpu || ch->channelNumGpFifioEntries<2) return CE_NOT_STARTED;
    q->reason=17;
    if (!memdescGetContiguity(md, FORCE_VMMU_TRANSLATION(md, AT_GPU))) return CE_NOT_STARTED;
    const NvU64 prior=ce->lastSubmittedPayload;
    q->reason=18;
    if (prior==~(NvU64)0 || !(NvU32)(prior+1)) return CE_NOT_STARTED;
    q->reason=19;
    if (ceutilsUpdateProgress(ce)!=prior) return CE_NOT_STARTED;
    const NvU32 next=(ch->lastSubmittedEntry+1) % ch->channelNumGpFifioEntries;
    q->reason=20;
    if (READ_CHANNEL_PB_SEMA(ch)==next) return CE_NOT_STARTED;
    // A diagnostic request always exits here, without submitting a command.
    q->reason=21;
    if (q->inspectOnly) return CE_NOT_STARTED;
    q->reason=22;
    CEUTILS_MEMSET_PARAMS params = {};
    params.pMemDesc = md;
    params.length = size;  // exactly the KMS range, never descriptorBytes
    params.pattern = 0;
    params.offset = 0;
    params.flags = NV0050_CTRL_MEMSET_FLAGS_ASYNC;
    const NvU64 startNs = osGetMonotonicTimeNs();
    if (ceutilsMemset(ce,&params)!=NV_OK || params.submittedWorkId!=prior+1 ||
        ce->lastSubmittedPayload!=params.submittedWorkId) return CE_UNCERTAIN;
    q->reason=23;
    // Exact completion only. A failed semaphore read may return zero. Reject
    // rollover to zero above and never infer completion from a greater value.
    for (unsigned int i=0; i<2000; ++i) {
        if (ceutilsUpdateProgress(ce)==params.submittedWorkId) { q->reason=24; return CE_COMPLETE; }
        if (osGetMonotonicTimeNs()-startNs>=8000000ull) break;
        osDelayUs(5);
    }
    return CE_UNCERTAIN;
}
using IOReturn=int;constexpr int kIOReturnSuccess=0;
struct OSSymbol{static const OSSymbol *withCString(const char*){static OSSymbol o;return mode==10?nullptr:&o;}void release()const{}};
struct Meta{const char *getClassName(){return "NVRM";}};
void ceSleepEvent();
int injectStage=0, refuseCount=0, action=0, cpuAtSubmit=0, forcedSecond=0, forcedFinal=0; size_t cpuBytes=0;
struct IOService {
 Meta* getMetaClass(){static Meta m;return &m;}
 IOService*getProvider(){static IOService svc;return mode==5?nullptr:&svc;}
 IOReturn callPlatformFunction(const OSSymbol*,bool,NVRMClearTrial*q,void*,void*,void*){
   called++;
   if(called<=refuseCount){
     q->reason=called==2 && forcedSecond?forcedSecond:called==3 && forcedFinal?forcedFinal:injectStage;
     if(called==2 && action==7)now+=128000;
     if(called==3 && action==8)return -1;
     if(called==2 && action==9)ceSleepEvent();
     if(action==1) ceSleepEvent();
     if(action==2) now+=64000;
     if(action==3) return -1;
     return 0;
   }
   if(mode==8)return -1;
   cpuAtSubmit=cpu; q->outcome=nvrmTrialLocked(&dev,1,2,q);
   return mode==9?-1:0;
 }
};
struct NvKmsKapiMemory{unsigned int hRmHandle=2; NvU64 size=NVRM_CE_BYTES;bool isVidmem=true;bool isContiguous=true;};
unsigned int nvrm_ce_kapi_handle(const void *mem, unsigned long long logical)
{
    const struct NvKmsKapiMemory *m = (const struct NvKmsKapiMemory *)mem;
    if (!m || m->size != logical || !m->isVidmem || !m->isContiguous) return 0;
    return (unsigned int)m->hRmHandle;
}


NvKmsKapiMemory allocation;
using NVRMVramRequest=struct Req{unsigned version;NvU64 size,actualSize;void *kva,*handle;};
constexpr int NVRM_VRAM_ABI_VERSION=1;
struct NVRMDisplayGate{NVRMDisplayGate(){depth++;}~NVRMDisplayGate(){depth--;}bool valid(){return true;}};
void ceSleepEvent();
void IOSleep(int){assert(!depth);if(mode==31&&++cycles==4)ceSleepEvent();}
unsigned long long mach_absolute_time(){return now;}
void absolutetime_to_nanoseconds(uint64_t t,uint64_t*out){*out=mode==32?21000000000ull:t;}
void nvrmLargeAddUs(volatile SInt64*sum,unsigned long long ticks){ *sum+=ticks/1000ull; }
template<class T> void OSAddAtomic64(SInt64 n,T *p){*p+=n;}
int OSAddAtomic(int,int*p){return *p;}
void nvu_zero_wide(void*d,size_t n){
 ++cpu;cpuBytes+=n;
 unsigned char *base=(unsigned char*)words.data();
 assert((unsigned char*)d>=base && (unsigned char*)d+n<=base+NVRM_CE_BYTES);
 if (n==1536*1024) {
  assert(!submitted && d==base && called==2);
  now+=action==4?6000000ull:action==6?5999999ull:3400000ull;
  if(action==5)ceSleepEvent();
 }
 memset(d,0,n);
}
struct NVRMNVDAFramebuffer:IOService{
 bool fKms=true,fModeSet=true,fHeadSlept=false,fSubmissionFaulted=false,fProxy=false,fPowerOn=true,fDpyLost=false,fSysSlept=false;
 int fStopping=0;void *fDev=&dev;
 bool isInactive(){return mode==24;}
 bool ceGrantReady();int cePrivateTest(int,NvU64);int ceInspect(int,NvU64);
 bool rmGpuReady(){return mode!=34;}
 void retain(){refs++;}void release(){refs--;}
 bool vramGrant(NVRMVramRequest*r){r->kva=words.data();r->handle=&allocation;r->actualSize=r->size;return mode!=33;}
 bool vramRelease(NVRMVramRequest*){released++;return mode!=35;}
 bool grant(NvU64);
};
NVRMNVDAFramebuffer owner,*gFB=&owner;
struct NVRMCeState {
    int Enabled, Verified, Inspected, Reason, LastSkip;
    volatile SInt64 Api, Device, Queue, Extent, Other, Recheck, Recovered, FallbackUs;
    volatile SInt64 Prefix, LateCheck, LateHit, LateCut, PrefixUs;
    volatile SInt64 Desc, Attempts, OK, Skip, Us, ProbeUs, Checked;
};
static NVRMCeState gCeBig, gCeSmall;
static NVRMCeState gCeUnlisted; // no control entry; always disabled
static NVRMCeState gCe74;
static volatile SInt64 gCe74Grants, gCe74ClearUs, gCe74TotalUs, gCe74GateUs;
static NVRMCeState gCe78;
static volatile SInt64 gCe78Grants, gCe78ClearUs, gCe78TotalUs, gCe78GateUs;
static NVRMCeState gCe117;
static volatile SInt64 gCe117Grants, gCe117ClearUs, gCe117TotalUs, gCe117GateUs;
static NVRMCeState gCe285;
static volatile SInt64 gCe285Grants, gCe285ClearUs, gCe285TotalUs, gCe285GateUs;

static int gCeBusy, gCeEpoch;
static volatile SInt64 gCeFault, gCeHeld;
static volatile SInt64 gCe15Grants, gCe15ClearUs, gCe15TotalUs, gCe15GateUs;
static_assert(!(NVRM_CE_BYTES%16384) && !(NVRM_CE15_BYTES%16384),"private readback chunk alignment");
static inline NVRMCeState &ceState(NvU64 bytes)
{
    if (bytes==NVRM_CE_BYTES) return gCeBig;
    if (bytes==NVRM_CE15_BYTES) return gCeSmall;
    if (bytes==NVRM_CE74_BYTES) return gCe74;
    if (bytes==NVRM_CE78_BYTES) return gCe78;
    if (bytes==NVRM_CE117_BYTES) return gCe117;
    if (bytes==NVRM_CE285_BYTES) return gCe285;
    return gCeUnlisted;
}
static inline NvU64 ceSlotBytes(int slot)
{
    switch (slot) {
        case 0: return NVRM_CE_BYTES;
        case 1: return NVRM_CE15_BYTES;
        case 2: return NVRM_CE74_BYTES;
        case 3: return NVRM_CE78_BYTES;
        case 4: return NVRM_CE117_BYTES;
        case 5: return NVRM_CE285_BYTES;
        default: return 0;
    }
}
static NvKmsKapiMemory *gCeHeldObject;
static void *gCeHeldMapping;
static inline int ceLoad(int *v) { return __atomic_load_n(v,__ATOMIC_ACQUIRE); }
static inline void ceSet(int *v,int n) { __atomic_store_n(v,n,__ATOMIC_RELEASE); }
static void ceReset(NVRMCeState &st)
{
    ceSet(&st.Enabled,0);
    ceSet(&st.Inspected,0);
    ceSet(&st.Verified,0);
}
static void ceDisable()
{
    __atomic_add_fetch(&gCeEpoch,1,__ATOMIC_ACQ_REL);
    ceReset(gCeBig);
    ceReset(gCeSmall);
    ceReset(gCe74);
    ceReset(gCe78);
    ceReset(gCe117);
    ceReset(gCe285);
}
static void ceFail()
{
    ceDisable();
    OSAddAtomic64(1,&gCeFault);
}
static void ceHold(NvKmsKapiMemory *m,void *k,NvU64 n)
{
    // A fence that did not complete cannot safely be followed by CPU fallback,
    // unmapping or returning this allocation to the pool. Keep the BAR charge.
    gCeHeldObject=m; gCeHeldMapping=k;
    OSAddAtomic64((SInt64)n,&gCeHeld);
    ceFail();
}
static int ceTrialGrant(IOService *rm, void *dev, void *obj, void *mapping, NvU64 bytes, bool pilot, unsigned *miss=nullptr)
{
    if (miss) *miss=0;
    if (!rm || !dev || !obj || !mapping || !nvrmCeLogicalOK(bytes)) return CE_NOT_STARTED;
    NVRMCeState &st=ceState(bytes);
    if (!nvrmCeExtentOK(bytes,(NvU64)st.Desc)) return CE_NOT_STARTED;
    const OSSymbol *name=OSSymbol::withCString(NVRM_CE_FN);
    if (!name) return CE_NOT_STARTED;
    volatile NvU64 *q=(volatile NvU64 *)mapping;
    const NvU64 count=bytes/sizeof(NvU64);
    const NvU64 indices[5]={0,count/4,count/2,3*count/4,count-1};
    const NvU64 tag=0x5aa55aa5aa55aa55ull;
    for (unsigned i=0;i<5;i++) q[indices[i]]=tag+i;
    __asm__ __volatile__("mfence" ::: "memory");
    bool painted=true;
    for (unsigned i=0;i<5;i++) if (q[indices[i]]!=tag+i) painted=false;
    if (!painted) { name->release(); ceFail(); return CE_NOT_STARTED; }
    NVRMClearTrial trial={dev,obj,bytes,CE_NOT_STARTED,0,2,0,(NvU64)st.Desc};
    uint64_t start=mach_absolute_time();
    const IOReturn rc=rm->callPlatformFunction(name,false,&trial,nullptr,nullptr,nullptr);
    if (pilot) {
        ceSet(&st.Reason,(int)trial.reason);
        st.Desc=(SInt64)trial.descriptorBytes;
    }
    nvrmLargeAddUs(pilot?&st.ProbeUs:&st.Us,mach_absolute_time()-start);
    name->release();
    if (trial.outcome==CE_NOT_STARTED) {
        // Only trust the RM stage on a completed bridge call. 7 and 8 in
        // nvrmTrialZero precede nvrmTrialLocked and any CE submission.
        if (miss && !pilot && rc==kIOReturnSuccess) *miss=trial.reason;
        return CE_NOT_STARTED;
    }
    if (trial.outcome!=CE_COMPLETE || rc!=kIOReturnSuccess ||
        !nvrmCeExtentOK(bytes,trial.descriptorBytes) ||
        trial.descriptorBytes!=trial.expectedDescriptorBytes) return CE_UNCERTAIN;
    __asm__ __volatile__("mfence" ::: "memory");
    for (unsigned i=0;i<5;i++) if (q[indices[i]]!=0) { ceFail(); return CE_NOT_STARTED; }
    return CE_COMPLETE;
}
static bool ceAllowed(bool ready,NvU64 bytes)
{
    if (!ready || !nvrmCeLogicalOK(bytes)) return false;
    NVRMCeState &st=ceState(bytes);
    return ceLoad(&st.Enabled)==2 && ceLoad(&st.Verified)==1 &&
           st.Checked==(SInt64)bytes && nvrmCeExtentOK(bytes,(NvU64)st.Desc) &&
           !ceLoad(&gCeBusy) && !gCeFault && !gCeHeldObject && !gCeHeldMapping;
}
static void ceRecordFirstMiss(NVRMCeState &st,unsigned why)
{
    volatile SInt64 *n=&st.Other;
    if (why==7) n=&st.Api;
    else if (why==8) n=&st.Device;
    else if (why==19 || why==20) n=&st.Queue;
    else if (why==15 || why==25) n=&st.Extent;
    OSAddAtomic64(1,n);
}
// First, try a quick nonblocking admission. Never repeat a GPU submission,
// never re-enter the control path, and never sleep under the display lock.
// Limit eligibility for the second call, not the CE completion interval.
static bool ceMayRecheck(unsigned why, int epoch, uint64_t start)
{
    if ((why!=7 && why!=8) || epoch!=ceLoad(&gCeEpoch)) return false;
    uint64_t ns=0;
    absolutetime_to_nanoseconds(mach_absolute_time()-start,&ns);
    if (ns>=64000) return false;
    for (unsigned i=0;i<128;++i) __asm__ __volatile__("pause" ::: "memory");
    absolutetime_to_nanoseconds(mach_absolute_time()-start,&ns);
    return ns<64000 && epoch==ceLoad(&gCeEpoch);
}
// Only a second confirmed API miss can reach the split CPU clear.
// All five paint/readback words except q[0] are outside this prefix.
// A new bridge call paints q[0] again, so clear it explicitly on a lock miss.
// For any other final result, keep the original full clear or quarantine.
static constexpr size_t kCePrefixBytes=1536u*1024u;
static_assert(!(NVRM_CE74_BYTES%16384) && kCePrefixBytes<NVRM_CE74_BYTES/4-sizeof(NvU64), "private check alignment and prefix");
static_assert(!(NVRM_CE78_BYTES%16384) && kCePrefixBytes<NVRM_CE78_BYTES/4-sizeof(NvU64), "private check alignment and prefix");
static_assert(!(NVRM_CE117_BYTES%16384) && kCePrefixBytes<NVRM_CE117_BYTES/4-sizeof(NvU64), "private check alignment and prefix");
static_assert(!(NVRM_CE285_BYTES%16384) && kCePrefixBytes<NVRM_CE285_BYTES/4-sizeof(NvU64), "private check alignment and prefix");

static_assert(kCePrefixBytes%sizeof(NvU64)==0 &&
              kCePrefixBytes<NVRM_CE15_BYTES/4-sizeof(NvU64),"invalid CE prefix");
static bool ceWithinWindow(uint64_t start,uint64_t limitNs)
{
    uint64_t ns=0;
    absolutetime_to_nanoseconds(mach_absolute_time()-start,&ns);
    return ns<limitNs;
}
static bool ceUsablePower(NVRMNVDAFramebuffer *fb)
{
    return fb && fb->ceGrantReady();
}
static IOService *ceOwner(IOService *fb)
{
    IOService *rm=fb->getProvider();
    while (rm && strcmp(rm->getMetaClass()->getClassName(),"NVRM")!=0) rm=rm->getProvider();
    return rm;
}
bool NVRMNVDAFramebuffer::ceGrantReady()
{
    return fKms && fDev && fModeSet && fPowerOn && !fHeadSlept && !fSysSlept &&
           !fSubmissionFaulted && !fProxy && !fDpyLost && !OSAddAtomic(0,&fStopping) && !isInactive();
}
// One diagnostic allocation. Hold the same recursive display gate for grant,
// inspection and release. No GPU submission, no paint, no sleep between phases.
int NVRMNVDAFramebuffer::ceInspect(int epoch,NvU64 logical)
{
    if (!nvrmCeLogicalOK(logical)) return EINVAL;
    NVRMCeState &st=ceState(logical);
    NVRMDisplayGate gate;
    if (!gate.valid() || !ceGrantReady() || !rmGpuReady() || ceLoad(&gCeEpoch)!=epoch) return EBUSY;
    NVRMVramRequest r={};
    r.version=NVRM_VRAM_ABI_VERSION;
    r.size=logical;
    if (!vramGrant(&r)) return ENOMEM;
    int err=ENOTSUP;
    IOService *rm=ceOwner(this);
    const OSSymbol *name=OSSymbol::withCString(NVRM_CE_FN);
    ceSet(&st.Reason,1);
    if (rm && name && r.handle && r.kva && r.actualSize==logical && ceLoad(&gCeEpoch)==epoch) {
        NVRMClearTrial check={fDev,r.handle,r.actualSize,CE_NOT_STARTED,1,2,0,0};
        IOReturn rc=rm->callPlatformFunction(name,false,&check,nullptr,nullptr,nullptr);
        ceSet(&st.Reason,(int)check.reason);
        st.Desc=(SInt64)check.descriptorBytes;
        if (check.outcome!=CE_NOT_STARTED) {
            name->release();
            ceHold((NvKmsKapiMemory *)r.handle,r.kva,r.actualSize);
            return EIO;
        }
        if (rc==kIOReturnSuccess && check.reason==21 && nvrmCeExtentOK(r.actualSize,check.descriptorBytes)) err=0;
    }
    if (name) name->release();
    if (!ceGrantReady() || !rmGpuReady() || !vramRelease(&r)) {
        ceHold((NvKmsKapiMemory *)r.handle,r.kva,r.actualSize);
        return EIO;
    }
    if (ceLoad(&gCeEpoch)!=epoch) return ECANCELED;
    return err;
}
// No surface is handed to a client by this path. Retain the framebuffer; only
// touch the aperture while its display gate is held, in 16 KiB pieces. Sleep
// between batches with that gate released. Never resume the test after sleep.
int NVRMNVDAFramebuffer::cePrivateTest(int epoch,NvU64 logical)
{
    if (!nvrmCeLogicalOK(logical)) return EINVAL;
    NVRMCeState &st=ceState(logical);
    NVRMVramRequest r={};
    r.version=NVRM_VRAM_ABI_VERSION; r.size=logical;
    {
        NVRMDisplayGate gate;
        if (!gate.valid() || !ceGrantReady() || ceLoad(&gCeEpoch)!=epoch || !rmGpuReady()) return EBUSY;
        if (!vramGrant(&r)) return ENOMEM;
    }
    int err=0;
    if (r.actualSize!=logical || !r.kva || !r.handle) err=EINVAL;
    const uint64_t begin=mach_absolute_time();
    for (int pass=0;pass<2 && !err;++pass) {
        for (NvU64 pos=0;pos<r.actualSize;pos+=16384) {
            {
                NVRMDisplayGate gate;
                if (!gate.valid() || !ceGrantReady() || ceLoad(&gCeEpoch)!=epoch || !rmGpuReady()) { err=ECANCELED; break; }
                uint64_t ns=0; absolutetime_to_nanoseconds(mach_absolute_time()-begin,&ns);
                if (ns>20000000000ull) { err=ETIMEDOUT; break; }
                volatile NvU64 *q=(volatile NvU64 *)((unsigned char *)r.kva+pos);
                if (!pass) {
                    NvU64 *dst=(NvU64 *)q; size_t words=16384/sizeof(NvU64);
                    __asm__ __volatile__("rep stosq" : "+D"(dst), "+c"(words) : "a"(0xa55a3cc3a55a3cc3ull) : "memory");
                    __asm__ __volatile__("mfence" ::: "memory");
                    if (q[0]!=0xa55a3cc3a55a3cc3ull || q[2047]!=0xa55a3cc3a55a3cc3ull) { err=EIO; break; }
                } else {
                    NvU64 diff=0;
                    for (unsigned i=0;i<16384/sizeof(NvU64);++i) diff|=q[i];
                    if (diff) { err=EIO; break; }
                    OSAddAtomic64(16384,&st.Checked);
                }
            }
            if (pass || (pos & 0x3ffff)==0) IOSleep(1);
        }
        if (!pass && !err) {
            NVRMDisplayGate gate;
            if (!gate.valid() || !ceGrantReady() || ceLoad(&gCeEpoch)!=epoch || !rmGpuReady()) { err=ECANCELED; break; }
            int rc=ceTrialGrant(ceOwner(this),fDev,r.handle,r.kva,r.actualSize,true);
            if (rc==CE_UNCERTAIN) {
                ceHold((NvKmsKapiMemory *)r.handle,r.kva,r.actualSize);
                return EIO;
            }
            if (rc!=CE_COMPLETE) err=gCeFault?EIO:ENOTSUP;
        }
    }
    {
        NVRMDisplayGate gate;
        if (!gate.valid() || !ceGrantReady() || !rmGpuReady() || !vramRelease(&r)) {
            ceHold((NvKmsKapiMemory *)r.handle,r.kva,r.actualSize);
            return EIO;
        }
        if (err==EIO && !gCeFault) ceFail();
    }
    return err;
}
static int ceControl(int cmd,int slot=0)
{
    const NvU64 logical=ceSlotBytes(slot);
    if (!logical) return EINVAL;
    NVRMCeState &st=ceState(logical);
    if (cmd==0) {
        if (slot==0) { ceDisable(); return 0; }
        if (__atomic_exchange_n(&gCeBusy,1,__ATOMIC_ACQ_REL)) return EBUSY;
        ceReset(st);
        ceSet(&gCeBusy,0);
        return 0;
    }
    if (cmd!=1 && cmd!=2 && cmd!=3) return EINVAL;
    if (__atomic_exchange_n(&gCeBusy,1,__ATOMIC_ACQ_REL)) return EBUSY;
    int err=0;
    const int epoch=ceLoad(&gCeEpoch);
    NVRMNVDAFramebuffer *fb=nullptr;
    {
        NVRMDisplayGate gate;
        if (!gate.valid() || !ceUsablePower(gFB) || gCeFault || gCeHeldObject || gCeHeldMapping) err=EBUSY;
        else if (cmd==3) {
            if (ceLoad(&st.Enabled)) err=EBUSY;
            else {
                ceSet(&st.Verified,0);
                ceSet(&st.Inspected,0);
                ceSet(&st.Reason,0);
                st.Desc=0; st.ProbeUs=0; st.Checked=0;
                OSAddAtomic64(1,&st.Attempts);
                err=gFB->ceInspect(epoch,logical);
            }
        }
        else if (cmd==1 && (!ceLoad(&st.Inspected) ||
                 !nvrmCeExtentOK(logical,(NvU64)st.Desc))) err=EPERM;
        else if (cmd==2 && (!ceLoad(&st.Verified) || st.Checked!=(SInt64)logical ||
                 !nvrmCeExtentOK(logical,(NvU64)st.Desc))) err=EPERM;
        else if (cmd==1) {
            ceSet(&st.Inspected,0);
            OSAddAtomic64(1,&st.Attempts);
            ceSet(&st.Reason,0);
            ceSet(&st.Enabled,0); ceSet(&st.Verified,0);
            st.Checked=0; st.ProbeUs=0;
            fb=gFB; fb->retain();
        }
    }
    if (fb) {
        err=fb->cePrivateTest(epoch,logical);
        fb->release();
        if (!err && st.Checked!=(SInt64)logical) err=EIO;
    }
    if (!err) {
        if (cmd==3) ceSet(&st.Inspected,1);
        else if (cmd==1) ceSet(&st.Verified,1);
        else ceSet(&st.Enabled,2);
        if (ceLoad(&gCeEpoch)!=epoch || gCeFault) { ceDisable(); err=ECANCELED; }
    }
    ceSet(&gCeBusy,0);
    return err;
}
// XNU userland_sysctl restarts the entire handler on EAGAIN.
// A write is one attempt, including any future helper returning EWOULDBLOCK.
static int ceSysctlStatus(int rc)
{
    return rc==EAGAIN ? EBUSY : rc;
}
void ceSleepEvent(){ceDisable();}
bool NVRMNVDAFramebuffer::grant(NvU64 want){
 NvKmsKapiMemory *mem=&allocation;void*kva=words.data();
    const uint64_t clearStart=mach_absolute_time();
    NVRMCeState &st=ceState(want);
    int resultCe=CE_NOT_STARTED;
    bool ceFallback=false;
    size_t cpuDone=0;
    if (ceLoad(&st.Enabled)==2 && ceAllowed(ceGrantReady(),want)) {
        const int epoch=ceLoad(&gCeEpoch);
        unsigned miss=0;
        resultCe=ceTrialGrant(ceOwner(this),fDev,mem,kva,want,false,&miss);
        if (resultCe==CE_NOT_STARTED) {
            ceRecordFirstMiss(st,miss);
            if (ceMayRecheck(miss,epoch,clearStart) &&
                ceAllowed(ceGrantReady(),want) && ceLoad(&gCeEpoch)==epoch) {
                const bool firstApiBusy=(miss==7);
                OSAddAtomic64(1,&st.Recheck);
                resultCe=ceTrialGrant(ceOwner(this),fDev,mem,kva,want,false,&miss);
                if (resultCe==CE_COMPLETE) OSAddAtomic64(1,&st.Recovered);
                if (resultCe==CE_NOT_STARTED && firstApiBusy && miss==7 &&
                    ceAllowed(ceGrantReady(),want) && ceLoad(&gCeEpoch)==epoch &&
                    ceWithinWindow(clearStart,128000)) {
                    // Make progress on CPU fallback; never spin or sleep for the lock.
                    OSAddAtomic64(1,&st.Prefix);
                    const uint64_t prefixStart=mach_absolute_time();
                    nvu_zero_wide(kva,kCePrefixBytes);
                    __asm__ __volatile__("mfence" ::: "memory");
                    nvrmLargeAddUs(&st.PrefixUs,mach_absolute_time()-prefixStart);
                    cpuDone=kCePrefixBytes;
                    if (ceAllowed(ceGrantReady(),want) && ceLoad(&gCeEpoch)==epoch &&
                        ceWithinWindow(clearStart,6000000)) {
                        OSAddAtomic64(1,&st.LateCheck);
                        resultCe=ceTrialGrant(ceOwner(this),fDev,mem,kva,want,false,&miss);
                        if (resultCe==CE_COMPLETE) OSAddAtomic64(1,&st.LateHit);
                        if (resultCe==CE_NOT_STARTED) {
                            if (miss==7 || miss==8)
                                ((volatile NvU64 *)kva)[0]=0;
                            else
                                cpuDone=0;
                        }
                    } else {
                        OSAddAtomic64(1,&st.LateCut);
                    }
                }
            }
            if (resultCe==CE_NOT_STARTED) {
                ceSet(&st.LastSkip,(int)miss);
                ceFallback=true;
            }
        }
        if (resultCe==CE_UNCERTAIN) {
            ceHold(mem,kva,want);
            return false;
        }
        OSAddAtomic64(1,resultCe==CE_COMPLETE ? &st.OK : &st.Skip);
    }
    if (resultCe!=CE_COMPLETE)
        nvu_zero_wide((unsigned char *)kva+cpuDone,(size_t)want-cpuDone);
    if (ceFallback) nvrmLargeAddUs(&st.FallbackUs,mach_absolute_time()-clearStart);

 return true;
}
void reset(int m){
 gCeSmall={};gCeBig={};gCe74={};gCe78={};gCe117={};gCe285={};gCeUnlisted={};
 gCeBig.Prefix=gCeBig.PrefixUs=gCeBig.LateHit=gCeBig.LateCheck=gCeBig.LateCut=0;
 cpuBytes=cpuAtSubmit=forcedSecond=forcedFinal=0;
 gCeBig.LastSkip=0;gCeBig.Api=gCeBig.Device=gCeBig.Queue=gCeBig.Extent=gCeBig.Other=gCeBig.Recheck=gCeBig.Recovered=gCeBig.FallbackUs=0;
 injectStage=refuseCount=action=0;
 gCeBig.Inspected=gCeBig.Reason=0;gCeBig.Desc=NVRM_CE_BYTES;gCeBig.Attempts=0;mode=m;owner=NVRMNVDAFramebuffer();gCeBig.Enabled=2;gCeBig.Verified=1;gCeEpoch=gCeBusy=0;
 gCeBig.OK=gCeBig.Skip=gCeFault=gCeBig.Us=gCeHeld=gCeBig.Checked=gCeBig.ProbeUs=0;
 gCeBig.Checked=NVRM_CE_BYTES;
 gCeHeldObject=nullptr;gCeHeldMapping=nullptr;cpu=called=submitted=waits=cycles=released=0;now=0;
 engine={&channel,12};mm.pCeUtils=m==1?nullptr:&engine;desc={&dev,1,NVRM_CE_BYTES};
 std::fill(words.begin(),words.end(),~0ull);
}
int main(){
 for(int i=0;i<28;i++){
  reset(i);
  if(i==11)gCeBig.Enabled=0;
  if(i==12)desc.pGpu=&other;
  if(i==13)desc.type=2;
  if(i==14)desc.size-=4096;
  auto size=i==15?NVRM_CE_BYTES-65536:NVRM_CE_BYTES;
  if(i==16)owner.fHeadSlept=true;
  if(i==23)engine.lastSubmittedPayload=0xffffffffu;
  if(i==25)gCeBig.Verified=0;
  if(i==26)owner.fStopping=1;
  bool ok=owner.grant(size);
  if(i==6||i==9||i==20||i==21||i==22){
    assert(!ok&&submitted==1&&!cpu&&gCeHeld==(SInt64)size&&gCeFault&&gCeHeldObject&&gCeHeldMapping&&gCeBig.Enabled==0);
    if(i==20||i==21)assert(now==8000000);
  }else{
    assert(ok&&std::all_of(words.begin(),words.begin()+size/8,[](NvU64 x){return !x;}));
    if(i==0||i==27)assert(gCeBig.OK==1&&submitted==1&&!cpu);
    else assert(cpu==1&&gCeBig.OK==0&&submitted==(i==7?1:0));
  }
  if(gCeFault){int old=called,count=cpu;assert(owner.grant(NVRM_CE_BYTES)&&called==old&&cpu==count+1);}
 }
 puts("PASS 28 grant cases including busy, late, rollover, partial, corrupt, stopped, power, fallback");
 for(int m:{0,1,6,7,30,31,32,33,34,35}){
   reset(m);ceDisable();gCeBig.Checked=0;
   assert(ceControl(2)==EPERM&&ceControl(4)==EINVAL);
   assert(ceControl(1)==EPERM && !submitted); gCeBig.Inspected=1;
   int rc,attempts=0;
   do {
     ++attempts;
     rc=ceSysctlStatus(ceControl(1));
   } while (rc==EAGAIN && attempts<3);
   assert(attempts==1 && rc!=EAGAIN);
   assert(ceSysctlStatus(EAGAIN)==EBUSY && ceSysctlStatus(EWOULDBLOCK)==EBUSY);
   if (m==1) assert(rc==ENOTSUP && released==1 && !submitted && !gCeHeld && !gCeFault);
   if (m==31) assert(rc==ECANCELED && released==1 && !gCeHeld && !gCeFault);

   assert(!depth&&!refs&&!gCeBusy&&!gCeBig.Enabled);
   if(!m){
    assert(!rc&&gCeBig.Verified&&released==1&&gCeBig.Checked==NVRM_CE_BYTES);
    assert(!ceControl(2)&&gCeBig.Enabled==2);
    for(int j=0;j<5;j++){assert(owner.grant(NVRM_CE_BYTES)&&gCeBig.OK==j+1);}
    ceSleepEvent();assert(ceControl(2)==EPERM);
    assert(owner.grant(NVRM_CE_BYTES)&&cpu==1);
   } else {
    assert(rc&&!gCeBig.Verified&&ceControl(2)!=0);
    if(m==6)assert(gCeHeld&&released==0);
    if(m==30)assert(gCeFault&&released==1);
   }
 }
 for(int m=0;m<=35;m++){
    reset(m);ceDisable();gCeBig.Checked=0;
    if(m==13)desc.type=2;
    if(m==14)desc.size-=4096;
    if(m==16)owner.fHeadSlept=true;
    if(m==23)engine.lastSubmittedPayload=0xffffffffu;
    if(m==26)owner.fStopping=1;
    int attempts=0,rc;
    do{++attempts;rc=ceSysctlStatus(ceControl(3));}while(rc==EAGAIN&&attempts<3);
    assert(attempts==1 && rc!=EAGAIN && !submitted && !gCeBig.Enabled && !gCeBig.Verified && !gCeBig.Checked && !refs && !depth && !gCeBusy);
    assert(released<=1 && gCeBig.Attempts<=1 && !waits);
    if (m==1)assert(rc==ENOTSUP&&gCeBig.Reason==10);
    if (m==2)assert(rc==ENOTSUP&&gCeBig.Reason==11);
    if (m==3)assert(rc==ENOTSUP&&gCeBig.Reason==12);
    if (m==4)assert(rc==ENOTSUP&&gCeBig.Reason==13);
    if (m==13)assert(rc==ENOTSUP&&gCeBig.Reason==14);
    if (m==14)assert(rc==ENOTSUP&&gCeBig.Reason==15&&gCeBig.Desc==NVRM_CE_BYTES-4096);
    if (m==17)assert(rc==ENOTSUP&&gCeBig.Reason==17);
    if (m==23)assert(rc==ENOTSUP&&gCeBig.Reason==18);
    if (m==19)assert(rc==ENOTSUP&&gCeBig.Reason==19);
    if (m==18)assert(rc==ENOTSUP&&gCeBig.Reason==20);
    if (m==35)assert(rc==EIO&&gCeHeld&&gCeFault);
    if (!rc)assert(gCeBig.Reason==21&&gCeBig.Inspected&&released==1);
    else assert(!gCeBig.Inspected);
    if(m==0){
      assert(!rc && ceControl(2)==EPERM && !gCeBig.Enabled);
      assert(ceControl(1)==0 && gCeBig.Verified && !gCeBig.Inspected && !gCeBig.Enabled && submitted==1 && gCeBig.Reason==24 && gCeBig.Attempts==2);
      assert(ceControl(1)==EPERM && submitted==1);
      assert(ceControl(2)==0 && gCeBig.Enabled==2);
      assert(ceControl(3)==EBUSY);
    }
    ceDisable();assert(!gCeBig.Inspected && !gCeBig.Verified && !gCeBig.Enabled);
 }
 puts("PASS 36 inspection cases, zero GPU submissions during inspection, single-shot control, reason codes and full success path");
 // Exercise the observed RM capacity without ever touching its tail.
 words.resize(NVRM_CE_PADDED_BYTES/8+8);
 constexpr NvU64 sentinel=0xaf5ae71bf005da31ull;
 auto untouched=[](){return std::all_of(words.begin()+NVRM_CE_BYTES/8,words.end(),[](NvU64 v){ return v==0xaf5ae71bf005da31ull; });};
 reset(0);ceDisable();desc.size=NVRM_CE_PADDED_BYTES;
 std::fill(words.begin(),words.end(),sentinel);
 assert(ceControl(3)==0 && !submitted && gCeBig.Desc==NVRM_CE_PADDED_BYTES && gCeBig.Inspected && !gCeBig.Enabled && untouched());
 assert(ceControl(1)==0 && submitted==1 && gCeBig.Verified && gCeBig.Checked==NVRM_CE_BYTES && untouched());
 assert(ceControl(2)==0 && gCeBig.Enabled==2);
 std::fill(words.begin(),words.begin()+NVRM_CE_BYTES/8,~0ull);
 assert(owner.grant(NVRM_CE_BYTES)&&gCeBig.OK==1&&submitted==2&&!cpu&&untouched());
 assert(std::all_of(words.begin(),words.begin()+NVRM_CE_BYTES/8,[](NvU64 v){return !v;}));
 desc.size=NVRM_CE_BYTES;
 assert(owner.grant(NVRM_CE_BYTES)&&submitted==2&&cpu==1&&untouched());
 reset(0);ceDisable();desc.size=NVRM_CE_PADDED_BYTES;
 assert(!ceControl(3));desc.size=NVRM_CE_BYTES;
 assert(ceControl(1)==ENOTSUP && gCeBig.Reason==25 && !submitted && !gCeBig.Verified && !gCeBig.Inspected && !gCeHeld);
 for(auto size:{0ull,NVRM_CE_BYTES-1,NVRM_CE_BYTES+1,NVRM_CE_PADDED_BYTES-1,NVRM_CE_PADDED_BYTES+1,~0ull}){
  reset(0);ceDisable();desc.size=size;
  assert(ceControl(3)==ENOTSUP&&gCeBig.Reason==15&&!submitted&&!gCeBig.Inspected&&!gCeHeld&&released==1);
  assert(!nvrmCeExtentOK(size,NVRM_CE_PADDED_BYTES));
 }
 NvKmsKapiMemory k;
 assert(nvrm_ce_kapi_handle(&k,NVRM_CE_BYTES)==2);
 assert(!nvrm_ce_kapi_handle(nullptr,NVRM_CE_BYTES));
 assert(!nvrm_ce_kapi_handle(&k,NVRM_CE_PADDED_BYTES));
 k.isContiguous=false;assert(!nvrm_ce_kapi_handle(&k,NVRM_CE_BYTES));
 k.isContiguous=true;k.isVidmem=false;assert(!nvrm_ce_kapi_handle(&k,NVRM_CE_BYTES));
 k.isVidmem=true;k.hRmHandle=0;assert(!nvrm_ce_kapi_handle(&k,NVRM_CE_BYTES));
 puts("PASS 31457280 descriptor, 30670848 logical extent, 786432-byte tail + 64-byte redzone unchanged; size drift rejected; KMS checks");
 puts("PASS 10 pilot cases including all 30670848 bytes, a corrupt interior word, sleep, interruption, failed release and activation");
  // Inject only at the RM interface. Driver code above comes from the new FB source.
  int ntests=0;
  for(int st: {7,8}){
    for(int act: {0,1,2,3}){
      reset(0); injectStage=st;refuseCount=1;action=act;
      assert(owner.grant(NVRM_CE_BYTES));
      if(act==2) assert(gCeBig.FallbackUs==64);
      if(!act) {
        assert(called==2 && submitted==1 && !cpu && gCeBig.OK==1 && !gCeBig.Skip);
        assert(gCeBig.Recheck==1 && gCeBig.Recovered==1 && !gCeBig.LastSkip);
      } else {
        assert(called==1 && !submitted && cpu==1 && !gCeBig.OK && gCeBig.Skip==1);
        assert(!gCeBig.Recheck && !gCeBig.Recovered && gCeBig.LastSkip==(act==3?0:st));
      }
      assert(gCeBig.Api==(st==7 && act!=3) && gCeBig.Device==(st==8 && act!=3));
      assert(!gCeHeld && !gCeFault && !gCeBig.Attempts && !gCeBig.Reason);
      ++ntests;
    }
    reset(0); injectStage=st;refuseCount=5;
    assert(owner.grant(NVRM_CE_BYTES) && called==(st==7?3:2) && !submitted && cpu==(st==7?2:1) && cpuBytes==NVRM_CE_BYTES);
    assert(gCeBig.Skip==1 && gCeBig.LastSkip==st && gCeBig.Recheck==1 && !gCeBig.Recovered && !gCeFault);
    ++ntests;
    for(int failure:{6,9,20,21,22}){
      reset(failure);injectStage=st;refuseCount=1;
      assert(!owner.grant(NVRM_CE_BYTES));
      assert(called==2 && submitted==1 && !cpu && gCeFault && gCeHeld==NVRM_CE_BYTES);
      assert(gCeBig.Recheck==1 && !gCeBig.Recovered && !gCeBig.Skip && !gCeBig.Enabled);
      ++ntests;
    }
    reset(0);ceDisable();injectStage=st;refuseCount=1;
    assert(ceControl(3)!=0 && called==1 && !submitted && !gCeBig.Recheck && !gCeBig.Enabled && gCeBig.Reason==st);
    ++ntests;
    reset(0);ceDisable();gCeBig.Inspected=1;injectStage=st;refuseCount=1;
    assert(ceControl(1)!=0 && called==1 && !submitted && !gCeBig.Recheck && !gCeBig.Enabled && gCeBig.Reason==st);
    ++ntests;
  }
  for(int st=0;st<=25;st++){
    if(st==7 || st==8 || (st>=22 && st<=24))continue;
    reset(0);refuseCount=1;injectStage=st;
    assert(owner.grant(NVRM_CE_BYTES) && called==1 && cpu==1 && !submitted && gCeBig.Skip==1);
    assert(gCeBig.LastSkip==st && !gCeBig.Recovered && !gCeBig.Recheck && !gCeFault);
    assert(gCeBig.Queue==(st==19 || st==20) && gCeBig.Extent==(st==15 || st==25));
    ++ntests;
  }
  reset(0); gCeBig.Desc=desc.size=NVRM_CE_PADDED_BYTES;
  injectStage=7;refuseCount=1; std::fill(words.begin(),words.end(),sentinel);
  assert(owner.grant(NVRM_CE_BYTES)&&called==2&&submitted==1&&untouched()&&gCeBig.Recovered);
  ++ntests;
  reset(0);gCeBig.Desc=NVRM_CE_PADDED_BYTES;injectStage=8;refuseCount=1;
  assert(owner.grant(NVRM_CE_BYTES)&&called==2&&!submitted&&cpu==1&&gCeBig.LastSkip==25&&!gCeBig.Recovered);
  ++ntests;
  printf("PASS %d admission, power, deadline, single submission and fallback tests\n", ntests);

  int splits=0;
  auto setup=[&](int m,int misses) {
   reset(m);injectStage=7;refuseCount=misses;gCeBig.Desc=desc.size=NVRM_CE_PADDED_BYTES;
   std::fill(words.begin(),words.end(),sentinel);
  };
  auto delivered=[&]() {
   assert(untouched() && submitted<=1 && called<=3 && !gCeHeld);
   assert(std::all_of(words.begin(),words.begin()+NVRM_CE_BYTES/8,[](NvU64 val){return val==0;}));
   assert(gCeBig.OK+gCeBig.Skip==1 && gCeBig.LateHit<=gCeBig.LateCheck && gCeBig.Prefix==gCeBig.LateCheck+gCeBig.LateCut);
   splits++;
  };
  for(int act:{0,4,5,6,7,9}){
   setup(0,2);action=act;
   assert(owner.grant(NVRM_CE_BYTES));delivered();
   if(act==0 || act==6) {
    assert(called==3 && submitted==1 && cpuAtSubmit==1 && cpuBytes==kCePrefixBytes && gCeBig.LateHit==1 && !gCeBig.Recovered && gCeBig.OK==1);
   }else{
    assert(called==2 && !submitted && cpuBytes==NVRM_CE_BYTES && gCeBig.Skip==1 && !gCeBig.LateCheck);
    assert(gCeBig.LateCut==(act==4||act==5));
   }
  }
  for(int st:{3,7,8,11,15,19,20,25}){
   setup(0,3);forcedFinal=st;
   assert(owner.grant(NVRM_CE_BYTES));delivered();
   assert(called==3 && !submitted && gCeBig.LastSkip==st && gCeBig.Skip==1 && gCeBig.LateCheck==1 && !gCeBig.LateHit);
   assert(cpuBytes==NVRM_CE_BYTES+((st==7||st==8)?0:kCePrefixBytes));
  }
  for(int st:{3,8,15,20}){
   setup(0,3);forcedSecond=st;assert(owner.grant(NVRM_CE_BYTES));delivered();
   assert(called==2 && !submitted && !gCeBig.Prefix && cpuBytes==NVRM_CE_BYTES);
  }
  setup(0,3);injectStage=8;forcedSecond=7;assert(owner.grant(NVRM_CE_BYTES));delivered();
  assert(called==2 && !gCeBig.Prefix && !submitted && cpuBytes==NVRM_CE_BYTES);
  setup(0,3);action=8;assert(owner.grant(NVRM_CE_BYTES));delivered();
  assert(called==3 && !submitted && gCeBig.LastSkip==0 && cpuBytes==kCePrefixBytes+NVRM_CE_BYTES);
  for (int m:{6,9,20,21,22}){
   setup(m,2);assert(!owner.grant(NVRM_CE_BYTES));
   assert(untouched() && called==3 && submitted==1 && gCeFault && !gCeBig.Enabled && gCeHeld==NVRM_CE_BYTES);
   assert(cpuAtSubmit==1 && cpu==1 && cpuBytes==kCePrefixBytes && !gCeBig.LateHit && !gCeBig.Skip && !gCeBig.OK);
   ++splits;
  }
  setup(7,2);assert(owner.grant(NVRM_CE_BYTES));delivered();
  assert(gCeFault && !gCeBig.Enabled && submitted==1 && cpuBytes==kCePrefixBytes+NVRM_CE_BYTES);
  setup(0,2);desc.size=NVRM_CE_BYTES;assert(owner.grant(NVRM_CE_BYTES));delivered();
  assert(!submitted && gCeBig.LastSkip==25 && gCeBig.Skip==1);
  for(int n=2;n<=3;++n){
   setup(0,n);desc.size=gCeBig.Desc=NVRM_CE_BYTES;assert(owner.grant(NVRM_CE_BYTES));delivered();
   assert(called==3 && submitted==3-n && gCeBig.LateHit==3-n);
  }
  printf("PASS %d split, late lock, timing, stop, quarantine, full clear and untouched tail tests\n",splits);

  int doubleTests=0;
  const NvU64 sm=NVRM_CE15_BYTES,big=NVRM_CE_BYTES,pad=NVRM_CE15_PADDED_BYTES;
  auto prepSmall=[&](int m,NvU64 cap){
    reset(m);desc.size=cap;
    std::fill(words.begin(),words.end(),sentinel);
  };
  auto smallTail=[&](){
    assert(std::all_of(words.begin()+sm/8,words.end(),[&](NvU64 x){return x==sentinel;}));
  };
  auto smallZero=[&](){
    assert(std::all_of(words.begin(),words.begin()+sm/8,[](NvU64 x){return !x;}));smallTail();
  };
  for (NvU64 length: {NvU64(0),sm-65536,sm,sm+65536,pad,big,big+65536,NvU64(NVRM_CE_PADDED_BYTES),~NvU64(0)}) {
    for(NvU64 cap: {NvU64(0),sm-8,sm,sm+8,pad,big,NvU64(NVRM_CE_PADDED_BYTES),~NvU64(0)}) {
      assert(!!nvrmCeExtentOK(length,cap)==((length==sm&&(cap==sm||cap==pad))||(length==big&&(cap==big||cap==NVRM_CE_PADDED_BYTES))));
      ++doubleTests;
    }
    NvKmsKapiMemory m;m.size=length;
    assert(!!nvrm_ce_kapi_handle(&m,sm)==(length==sm));
    assert(!!nvrmCeLogicalOK(length)==(length==sm||length==big));
  }
  for (NvU64 cap:{sm,pad}) {
    prepSmall(0,cap);
    assert(ceAllowed(true,big) && !ceAllowed(true,sm));
    assert(ceControl(2,true)==EPERM&&ceControl(1,true)==EPERM);
    assert(!ceControl(3,true)&&!submitted&&gCeSmall.Inspected&&gCeSmall.Desc==(SInt64)cap);
    assert(!gCeSmall.Checked&&!gCeSmall.Verified&&!gCeSmall.Enabled);
    assert(ceControl(2,true)==EPERM&&ceAllowed(true,big));
    assert(!ceControl(1,true)&&submitted==1&&gCeSmall.Checked==(SInt64)sm&&gCeSmall.Verified);
    assert(!gCeSmall.Enabled&&!ceAllowed(true,sm)&&ceAllowed(true,big));
    assert(ceControl(1,true)==EPERM&&submitted==1);
    assert(!ceControl(2,true)&&ceAllowed(true,sm)&&ceAllowed(true,big));
    assert(!ceAllowed(true,sm+65536)&&!ceAllowed(true,sm-65536)&&!ceAllowed(true,pad));
    smallZero();
    std::fill(words.begin(),words.end(),sentinel);
    assert(owner.grant(sm)&&submitted==2&&gCeSmall.OK==1&&gCeBig.OK==0);
    smallZero();
    desc.size=big;
    assert(owner.grant(big)&&submitted==3&&gCeBig.OK==1&&gCeSmall.OK==1);
    assert(gCeBig.Checked==(SInt64)big&&gCeBig.Desc==(SInt64)big&&gCeSmall.Desc==(SInt64)cap);
    assert(!ceControl(0,true)&&!ceAllowed(true,sm)&&ceAllowed(true,big));
    assert(ceControl(2,true)==EPERM);
    ceSleepEvent();assert(!ceAllowed(true,big)&&!ceAllowed(true,sm));
    ++doubleTests;
  }
  for (NvU64 cap:{sm-65536,sm+65536,pad+65536,big,NvU64(NVRM_CE_PADDED_BYTES)}) {
    prepSmall(0,cap);assert(ceControl(3,true)!=0 && !submitted&&!gCeSmall.Inspected&&ceAllowed(true,big));
    assert(ceControl(1,true)!=0&&ceControl(2,true)!=0);smallTail();++doubleTests;
  }
  for(int m:{0,1,6,7,9,20,21,22,30,31,32,33,34,35}){
    prepSmall(0,pad);
    assert(!ceControl(3,true));mode=m;
    if(m==1)mm.pCeUtils=nullptr;
    if(m==0)desc.size=sm;
    int rc=ceControl(1,true);
    assert(rc && !gCeSmall.Verified&&!gCeSmall.Enabled&&submitted<=1&&!gCeBusy&&refs==0&&depth==0);
    if(m==0)assert(gCeSmall.Reason==25&&!submitted&&ceAllowed(true,big));
    if(m==6||m==9||m==20||m==21||m==22||m==35)assert(gCeFault&&gCeHeld==(SInt64)sm&&!gCeBig.Enabled);
    if(m==30||m==7)assert(gCeFault&&!gCeBig.Enabled);
    if(m==31)assert(!gCeBig.Verified&&!gCeSmall.Verified);
    assert(ceControl(2,true)!=0);smallTail();++doubleTests;
  }
  for(int refuses=0;refuses<=3;refuses++){
    for(int m:{0,6,9,20,21,22}){
      prepSmall(m,pad);
      gCeSmall.Desc=pad;gCeSmall.Checked=sm;gCeSmall.Verified=1;gCeSmall.Enabled=2;
      injectStage=7;refuseCount=refuses;
      bool success=owner.grant(sm);
      assert(called<=3&&submitted<=1&&!gCeBig.OK&&!gCeBig.Skip);
      if(refuses==3){
       assert(success&&!submitted&&cpuBytes==sm&&gCeSmall.Skip==1&&gCeSmall.LateCheck==1&&!gCeSmall.LateHit);
       smallZero();
      }else if(!m){
       assert(success&&submitted==1&&gCeSmall.OK==1&&gCeSmall.LateHit==(refuses==2)&&gCeSmall.Recovered==(refuses==1));
       smallZero();
      }else{
       assert(!success&&gCeHeld==(SInt64)sm&&gCeFault&&!gCeBig.Enabled&&!gCeSmall.Enabled&&cpuAtSubmit==cpu);
       smallTail();
      }
      ++doubleTests;
    }
  }
  prepSmall(0,pad);gCeBusy=1;assert(ceControl(3,true)==EBUSY&&ceControl(1,true)==EBUSY&&!submitted);gCeBusy=0;
  assert(!ceControl(3,true));ceSleepEvent();assert(ceControl(1,true)!=0&&!submitted&&!gCeBig.Verified&&!gCeSmall.Inspected);++doubleTests;
  prepSmall(0,pad);ceDisable();assert(!ceControl(3,true)&&!ceControl(1,true)&&!ceControl(2,true));
  assert(ceAllowed(true,sm)&&!ceAllowed(true,big)&&ceControl(2)==EPERM);
  ceSleepEvent();assert(!ceAllowed(true,sm)&&!gCeSmall.Verified);++doubleTests;
  prepSmall(0,pad);gCeSmall.Enabled=2;gCeSmall.Verified=1;gCeSmall.Checked=big;gCeSmall.Desc=pad;
  assert(owner.grant(sm)&&!submitted&&!called&&cpuBytes==sm);smallZero();++doubleTests;
  printf("PASS %d CE7 two-size checks incl. mixed proof, sleep, side-effects and protected tail\n",doubleTests);

  const NvU64 sizes8[]={30670848,15794176,7405568,7864320,11730944,28508160};
  const NvU64 padded8[]={31457280,16777216,8388608,8388608,12582912,29360128};
  int added=0;
  auto clean8=[&](NvU64 n){
    assert(std::all_of(words.begin(),words.begin()+n/8,[](NvU64 x){return x==0;}));
    assert(std::all_of(words.begin()+n/8,words.end(),[&](NvU64 x){return x==sentinel;}));
  };
  reset(0);
  for (int s:{-1,6,7,127}) {
    assert(ceSlotBytes(s)==0);
    for(int cmd:{0,1,2,3}) assert(ceControl(cmd,s)==EINVAL);
    assert(gCeBig.Enabled==2&&!submitted);
    ++added;
  }
  for(int s=0;s<6;++s) {
    NvU64 n=sizes8[s],cap=padded8[s];
    assert(ceSlotBytes(s)==n && nvrmCeLogicalOK(n));
    for(int j=0;j<6;++j)assert((&ceState(n)==&ceState(sizes8[j]))==(j==s));
    for(NvU64 bad:{n-65536,n-8,n+8,n+65536,cap}){
       assert(!nvrmCeLogicalOK(bad) && !nvrmCeExtentOK(bad,cap));++added;
    }
    for(NvU64 c:{n,cap}){
       prepSmall(0,c);ceDisable();
       auto &st=ceState(n);
       assert(ceControl(1,s)==EPERM && ceControl(2,s)==EPERM);
       assert(!ceControl(3,s) && st.Inspected==1 && !submitted && st.Desc==(SInt64)c);
       assert(!ceControl(1,s) && submitted==1 && st.Checked==(SInt64)n && !st.Enabled);
       assert(ceControl(1,s)==EPERM && !ceControl(2,s) && ceAllowed(true,n));
       clean8(n);
       for(int j=0;j<6;j++)if(s!=j)assert(!ceAllowed(true,sizes8[j])&&ceControl(2,j)==EPERM);
       std::fill(words.begin(),words.end(),sentinel);
       assert(owner.grant(n)&&submitted==2&&st.OK==1);
       clean8(n);
       assert(!ceControl(0,s)&& !ceAllowed(true,n)&&!st.Verified);
       ++added;
    }
    for(NvU64 bad:{n-8,n+8,cap-8,cap+8,~NvU64(0)}){
       prepSmall(0,bad);ceDisable();
       assert(ceControl(3,s)!=0&&!submitted);
       assert(ceControl(1,s)!=0&&ceControl(2,s)!=0);
       ++added;
    }
    for(int m:{0,6,7,9,20,21,22,30,31,32,33,34,35}){
       prepSmall(0,cap);ceDisable();
       assert(!ceControl(3,s));mode=m;if(!m)desc.size=n;
       int err=ceControl(1,s);
       auto &st=ceState(n);
       assert(err&&!st.Verified&&!st.Enabled&&submitted<=1&&!gCeBusy&&!refs&&!depth);
       if(!m)assert(st.Reason==25&&!submitted);
       if(m==6||m==9||m==20||m==21||m==22||m==35)assert(gCeFault&&gCeHeld==(SInt64)n);
       assert(ceControl(2,s)!=0);
       ++added;
    }
    for(int count=0;count<=3;count++) {
       prepSmall(0,cap);
       auto &st=ceState(n);
       st.Enabled=2;st.Verified=1;st.Desc=cap;st.Checked=n;
       injectStage=7;refuseCount=count;
       assert(owner.grant(n)&&submitted<=1&&called<=3);
       if(count==3)assert(!submitted&&st.Skip==1&&cpuBytes==n);
       else assert(submitted==1&&st.OK==1);
       clean8(n);++added;
    }
  }
  prepSmall(0,padded8[0]);ceDisable();
  for(int i=0;i<6;i++){
    desc.size=padded8[i];
    assert(!ceControl(3,i)&&!ceControl(1,i)&&!ceControl(2,i));
    assert(submitted==i+1);
    for(int j=0;j<6;j++)assert(ceAllowed(true,sizes8[j])==(j<=i));
    ++added;
  }
  assert(!ceControl(0,2)&&ceAllowed(true,sizes8[3])&&!ceAllowed(true,sizes8[2]));
  ceSleepEvent();
  for(NvU64 n:sizes8)assert(!ceAllowed(true,n)&&!ceState(n).Verified);
  ++added;
  for(int s=0;s<6;++s){
    prepSmall(6,padded8[s]);
    for(int j=0;j<6;++j){
       auto &st=ceState(sizes8[j]);
       st.Enabled=2;st.Verified=1;st.Desc=padded8[j];st.Checked=sizes8[j];
    }
    assert(!owner.grant(sizes8[s])&&gCeFault&&gCeHeld==(SInt64)sizes8[s]);
    for(NvU64 n:sizes8)assert(!ceAllowed(true,n)&&!ceState(n).Enabled);
    ++added;
  }
  printf("PASS %d CE8 slot, capacity, proof, control, fallback and quarantine scenarios\n",added);
}
