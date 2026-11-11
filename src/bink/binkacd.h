#ifndef BINK_BINKACD_H
#define BINK_BINKACD_H

#include "ngcsdk.h"

void* BinkAudioDecompressOpen(u32 rate, u32 chans, u32 flags);
void BinkAudioDecompress(void* ac, s16** out, u32* len, void* src, void** srcend);
void BinkAudioDecompressClose(void* ac);

#endif
