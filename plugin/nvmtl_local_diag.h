#ifndef NVMTL_LOCAL_DIAG_H
#define NVMTL_LOCAL_DIAG_H
#include <stdint.h>
#include <stdbool.h>
#include <stdatomic.h>
// Shared bounded log policy: first events are retained, later events are
// sampled by elapsed monotonic time rather than every 1024th occurrence.
static inline bool nvmtl_local_slow_log(_Atomic uint64_t *count, _Atomic uint64_t *last, uint64_t now) {
    const uint64_t n = atomic_fetch_add(count, 1) + 1;
    if (n <= 16) { atomic_store(last, now); return true; }
    uint64_t prev = atomic_load(last);
    return now >= prev && now - prev >= 1000000000ull &&
           atomic_compare_exchange_strong(last, &prev, now);
}
static inline unsigned long long nvmtl_local_us(uint64_t a, uint64_t b) {
    return a && b >= a ? (unsigned long long)((b-a)/1000) : 0;
}
#endif
