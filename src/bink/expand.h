#ifndef BINK_EXPAND_H
#define BINK_EXPAND_H

#include "ngcsdk.h"

void ExpandBundleSizes(void** bundles, u32 width);
void ExpandBink(u8* dest, u8* prev, u8* adest, u8* aprev, u8* mask, u32 width, u32 height,
                u32 pitch, u32 pheight, void* data, u32 key, void** bundles, u32 flags, u32 hflags);

#endif
