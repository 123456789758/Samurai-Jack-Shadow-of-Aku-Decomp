#ifndef BINK_YUVSTATE_H
#define BINK_YUVSTATE_H

#include "ngcsdk.h"

typedef struct YUVSTATE
{
    u8* dst0;
    u8* dst1;
    u8* y0;
    u8* y1;
    u8* u;
    u8* v;
    u8* a0;
    u8* a1;
    // Samurai Jack's Bink keeps the tile pitch and base right after the planes (n100f's build
    // has three colour offsets and 0x18 more bytes in between); dtk sizes S at 0x40.
    s32 pitch;
    u8* base;
    u8 unk28[0x18];
} YUVSTATE;

#ifdef __cplusplus
extern "C" {
#endif
extern YUVSTATE S;
#ifdef __cplusplus
}
#endif

#endif
