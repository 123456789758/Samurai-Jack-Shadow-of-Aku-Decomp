#ifndef BINK_BINKNGC_H
#define BINK_BINKNGC_H

#include "ngcsdk.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 mult64anddiv(u32 a, u32 b, u32 d);
u32 mult64andshift(u32 a, u32 b, u32 shift);
u32 RADTimerRead(void);
void* radaudiomalloc(u32 size);
void radaudiofree(void* ptr);
void radmemset16(void* dest, u16 value, u32 size);

#ifdef __cplusplus
}
#endif

#endif
