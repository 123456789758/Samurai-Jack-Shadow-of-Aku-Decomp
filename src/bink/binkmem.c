// The file name is made up (the original's isn't known).
// Bink's memory hooks. n100f's binkngc.c has them after the timers, together with the audio
// memory hooks (RADSetAudioMemory, radaudiomalloc, radaudiofree); in Samurai Jack's Bink they are
// a unit of their own after ngcfile.c, without the audio hooks.
#include "ngcsdk.h"
#include "radmem.h"

static RADMEMALLOC usermalloc = 0;
static RADMEMFREE userfree = 0;

void RADSetMemory(RADMEMALLOC a, RADMEMFREE f)
{
    usermalloc = a;
    userfree = f;
}

void* radmalloc(u32 size)
{
    u32 request;
    u8* p;
    u8 kind;
    u8 off;

    if (size == 0 || size == 0xFFFFFFFF)
        return 0;

    request = size + 64;

    if (usermalloc && (p = usermalloc(request)) != 0)
    {
        if (p == (u8*)-1)
            return 0;
        kind = 3;
    }
    else
    {
        p = OSAllocFromHeap(__OSCurrHeap, request);
        if (p == 0)
            return 0;
        kind = 0;
    }

    off = 64 - ((u32)p & 31);
    p += off;
    p[-1] = off;
    p[-2] = kind;
    if (kind == 3)
        ((RADMEMFREE*)p)[-2] = userfree;
    return p;
}

void radfree(void* ptr)
{
    u8* p = ptr;

    if (p)
    {
        if (p[-2] == 3)
            ((RADMEMFREE*)p)[-2](p - p[-1]);
        else
            OSFreeToHeap(__OSCurrHeap, p - p[-1]);
    }
}
