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
