/*
 * NullMoth NVIDIA driver for macOS
 * Copyright (c) 2026 NullMoth Systems.
 * SPDX-License-Identifier: GPL-3.0-only
 */

// NVIDIA's open-gpu-kernel-modules headers (third-party) carry their own integer-conversion warnings under the kernel
// compiler's defaults; the exception is scoped to these includes and our code below stays checked.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsign-conversion"
#pragma clang diagnostic ignored "-Wimplicit-int-conversion"
#pragma clang diagnostic ignored "-Wshorten-64-to-32"
#include <nv.h>
#include <nv-priv.h>
#include <os/os.h>
#include <osapi.h>
#include "gpu/gpu.h"
#include <core/thread_state.h>
#include <core/locks.h>
#include <mem_mgr/mem.h>
#include "kernel/gpu/mem_mgr/mem_mgr.h"
#include "kernel/gpu/mem_mgr/ce_utils.h"
#include "kernel/gpu/mem_mgr/channel_utils.h"
#include "ctrl/ctrl0050.h"
#include "rmapi/rs_utils.h"
#include "resserv/rs_server.h"
#include "resserv/rs_client.h"
#pragma clang diagnostic pop

#include "nvrm_ce_trial.h"
// No new engine initialization or blocking lock acquisition inside the display gate.
// Once the engine has been called, an error does not prove that no write is pending.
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
    CEUTILS_MEMSET_PARAMS params = {0};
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
unsigned int nvrmTrialZero(nv_state_t *, NvU32, NvU32, struct NVRMClearTrial *);
unsigned int nvrmTrialZero(nv_state_t *nv, NvU32 client, NvU32 handle, struct NVRMClearTrial *q)
{
    THREAD_STATE_NODE thread;
    nvidia_stack_t *sp = NULL;
    void *fp;
    unsigned int outcome=CE_NOT_STARTED;
    OBJGPU *gpu=NV_GET_NV_PRIV_PGPU(nv);
    q->reason=6;
    if (!gpu || !client || !handle || !nvrmCeLogicalOK(q->bytes)) return outcome;
    NV_ENTER_RM_RUNTIME(sp, fp);
    threadStateInit(&thread, THREAD_STATE_FLAGS_NONE);
    q->reason=7;
    if (rmapiLockAcquire(API_LOCK_FLAGS_COND_ACQUIRE, RM_LOCK_MODULES_OSAPI)==NV_OK) {
        q->reason=8;
        if (rmDeviceGpuLocksAcquire(gpu,GPU_LOCK_FLAGS_COND_ACQUIRE,RM_LOCK_MODULES_OSAPI)==NV_OK) {
            outcome=nvrmTrialLocked(gpu,client,handle,q);
            rmDeviceGpuLocksRelease(gpu,GPUS_LOCK_FLAGS_NONE,NULL);
        }
        rmapiLockRelease();
    }
    threadStateFree(&thread,THREAD_STATE_FLAGS_NONE);
    NV_EXIT_RM_RUNTIME(sp,fp);
    return outcome;
}


NV_STATUS nvrm_ce_copy_to_pages(nv_state_t *nv, NvU32 hClient, NvU32 hMemory, const NvU64 *pages, NvU64 pageCount,
                                NvU64 length, NvU64 *pUsec);

volatile NvU64 nvrm_pageoff_last_runs, nvrm_pageoff_last_pages, nvrm_pageoff_coalesced, nvrm_pageoff_perpage;

static NV_STATUS _nvrmCopyRun(OBJGPU *pGpu, struct CeUtils *pCe, MEMORY_DESCRIPTOR *pSrc, NvU64 srcOff, NvU64 phys, NvU64 bytes,
                              NvU64 *pWorkId)
{
    MEMORY_DESCRIPTOR *pDst = NULL;
    NV_STATUS st = memdescCreate(&pDst, pGpu, bytes, 0, NV_TRUE, ADDR_SYSMEM, NV_MEMORY_CACHED, MEMDESC_FLAGS_NONE);
    if (st != NV_OK) return st;
    memdescDescribe(pDst, ADDR_SYSMEM, phys, bytes);
    CEUTILS_MEMCOPY_PARAMS p = {0};
    p.pDstMemDesc = pDst;  p.dstOffset = 0;
    p.pSrcMemDesc = pSrc;  p.srcOffset = srcOff;
    p.length = bytes;
    p.flags = NV0050_CTRL_MEMSET_FLAGS_ASYNC;
    st = ceutilsMemcopy(pCe, &p);
    if (st == NV_OK) *pWorkId = p.submittedWorkId;
    memdescDestroy(pDst);
    return st;
}

static NV_STATUS _nvrmCopyLocked(OBJGPU *pGpu, NvU32 hClient, NvU32 hMemory, const NvU64 *pages, NvU64 pageCount, NvU64 length)
{
    MemoryManager *pMemoryManager = GPU_GET_MEMORY_MANAGER(pGpu);
    RsClient *pClient = NULL;
    Memory *pMemory = NULL;
    MEMORY_DESCRIPTOR *pDst = NULL;
    NV_STATUS st;

    if (pMemoryManager == NULL) return NV_ERR_INVALID_STATE;
    if (pMemoryManager->pCeUtils == NULL) {
        st = memmgrInitCeUtils(pMemoryManager, NV_FALSE, NV_TRUE);
        if (st != NV_OK) return st;
    }
    st = serverGetClientUnderLock(&g_resServ, hClient, &pClient);
    if (st != NV_OK) return st;
    st = memGetByHandle(pClient, hMemory, &pMemory);
    if (st != NV_OK) return st;
    if (length > memdescGetSize(pMemory->pMemDesc) || length > pageCount * RM_PAGE_SIZE) return NV_ERR_INVALID_ARGUMENT;

    NvU64 runs = 1, i;
    for (i = 1; i < pageCount; i++) if (pages[i] != pages[i - 1] + RM_PAGE_SIZE) runs++;
    nvrm_pageoff_last_runs = runs; nvrm_pageoff_last_pages = pageCount;
    if (runs * 2 <= pageCount) {
        NvU64 off = 0, workId = 0, n;
        nvrm_pageoff_coalesced++;
        for (i = 0; off < length && i < pageCount; i += n) {
            for (n = 1; i + n < pageCount && pages[i + n] == pages[i] + n * RM_PAGE_SIZE; n++) {}
            NvU64 bytes = n * RM_PAGE_SIZE;
            if (bytes > length - off) bytes = length - off;
            st = _nvrmCopyRun(pGpu, pMemoryManager->pCeUtils, pMemory->pMemDesc, off, pages[i], bytes, &workId);
            if (st != NV_OK) break;
            off += bytes;
        }
        if (st == NV_OK) {
            NvU32 spins = 0;
            while (ceutilsUpdateProgress(pMemoryManager->pCeUtils) < workId) {
                if (++spins > 200000) { st = NV_ERR_TIMEOUT; break; }
                osDelayUs(10);
            }
        }
        return st;
    }
    nvrm_pageoff_perpage++;

    st = memdescCreate(&pDst, pGpu, pageCount * RM_PAGE_SIZE, 0, NV_FALSE, ADDR_SYSMEM, NV_MEMORY_CACHED, MEMDESC_FLAGS_NONE);
    if (st != NV_OK) return st;
    memdescFillPages(pDst, 0, (NvU64 *)pages, (NvU32)pageCount, RM_PAGE_SIZE);

    CEUTILS_MEMCOPY_PARAMS p = {0};
    p.pDstMemDesc = pDst;  p.dstOffset = 0;
    p.pSrcMemDesc = pMemory->pMemDesc;  p.srcOffset = 0;
    p.length = length;
    st = ceutilsMemcopy(pMemoryManager->pCeUtils, &p);
    if (st == NV_OK) {
        NvU32 spins = 0;
        while (ceutilsUpdateProgress(pMemoryManager->pCeUtils) < p.submittedWorkId) {
            if (++spins > 200000) { st = NV_ERR_TIMEOUT; break; }
            osDelayUs(10);
        }
    }
    memdescDestroy(pDst);
    return st;
}

NV_STATUS nvrm_ce_copy_to_pages(nv_state_t *nv, NvU32 hClient, NvU32 hMemory, const NvU64 *pages, NvU64 pageCount,
                                NvU64 length, NvU64 *pUsec)
{
    THREAD_STATE_NODE threadState;
    NV_STATUS st;
    void *fp;
    nvidia_stack_t *sp = NULL;
    NvU64 t0 = 0, t1 = 0;
    OBJGPU *pGpu = NV_GET_NV_PRIV_PGPU(nv);

    if (pGpu == NULL || pages == NULL || pageCount == 0 || length == 0) return NV_ERR_INVALID_ARGUMENT;
    NV_ENTER_RM_RUNTIME(sp, fp);
    threadStateInit(&threadState, THREAD_STATE_FLAGS_NONE);
    t0 = osGetMonotonicTimeNs();
    if ((st = rmapiLockAcquire(API_LOCK_FLAGS_NONE, RM_LOCK_MODULES_OSAPI)) == NV_OK) {
        if ((st = rmDeviceGpuLocksAcquire(pGpu, GPUS_LOCK_FLAGS_NONE, RM_LOCK_MODULES_OSAPI)) == NV_OK) {
            st = _nvrmCopyLocked(pGpu, hClient, hMemory, pages, pageCount, length);
            rmDeviceGpuLocksRelease(pGpu, GPUS_LOCK_FLAGS_NONE, NULL);
        }
        rmapiLockRelease();
    }
    t1 = osGetMonotonicTimeNs();
    if (pUsec) *pUsec = (t1 - t0) / 1000;
    threadStateFree(&threadState, THREAD_STATE_FLAGS_NONE);
    NV_EXIT_RM_RUNTIME(sp, fp);
    return st;
}
