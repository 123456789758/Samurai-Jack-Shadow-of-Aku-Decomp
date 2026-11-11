#ifndef BINK_RADMEM_H
#define BINK_RADMEM_H

#include "ngcsdk.h"

typedef void* (*RADMEMALLOC)(u32 size);
typedef void (*RADMEMFREE)(void* mem);

#ifdef __cplusplus
extern "C" {
#endif

void* radmalloc(u32 size);
void radfree(void* ptr);
void RADSetMemory(RADMEMALLOC a, RADMEMFREE f);
void RADSetAudioMemory(RADMEMALLOC a, RADMEMFREE f);

#ifdef __cplusplus
}
#endif

#endif
