#ifndef BINK_VARBITS_H
#define BINK_VARBITS_H

#include "ngcsdk.h"

typedef struct VARBITS
{
    u32* cur;
    void* start;
    u32 bits;
    u32 bitlen;
} VARBITS;

extern const u32 VarBitsLens[33];

void VarBitsCopy(VARBITS* dest, VARBITS* src, u32 size);

#endif
