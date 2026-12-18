#pragma once
static inline bool r9Reserve(bool idle, int count, bool panel, unsigned id, unsigned handles,
                             unsigned heads, unsigned ports, unsigned configured, bool off)
{
    return !off && idle && count == 1 && panel && id == 0x2000 && handles == 6 &&
           heads == 4 && ports == 6 && configured == 4;
}
static inline unsigned r9HdmiStandby(unsigned requested, bool reserveDP)
{
    return reserveDP && requested == 0x400 ? 0 : requested;
}
static inline unsigned r9Score(bool valid, unsigned w, unsigned h, unsigned clockHz,
                               unsigned milliHz, bool scan, bool preferred)
{
    if (!valid || w != 3840 || h != 2160 || !clockHz || scan || !milliHz || milliHz > 120500) return 0;
    return (preferred ? 200000u : 0u) + milliHz;
}
