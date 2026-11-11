#ifndef BINK_BITPLANE_H
#define BINK_BITPLANE_H

#include "ngcsdk.h"
#include "varbits.h"

void ReadBPLossless(s16* coefs, VARBITS* vb);
void ReadBPLossyWithMotion(u8* dest, u32 pitch, VARBITS* vb, u32 q, u8* motion);

#endif
