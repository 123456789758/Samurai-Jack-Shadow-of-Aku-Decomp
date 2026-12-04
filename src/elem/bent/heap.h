#ifndef ELEM_BENT_HEAP_H
#define ELEM_BENT_HEAP_H
// The file name is made up (the original's isn't known).
// The heap entry points declared in memdebug.h, as inline functions over the platform heap
// (elem/bent/gamecube/system.cpp). elem/bent/heap.cpp emits them out of line
// (#pragma implementation). The file and line arguments are unused in this build.
#pragma interface
#include "elem/bent/memdebug.h"

extern "C" void* platformMalloc(unsigned long size);
extern "C" void platformFree(void* ptr);
extern "C" void* platformRealloc(void* ptr, unsigned long size);
extern "C" unsigned long platformBlockSize(void* ptr);

// 0x8018BA3C
inline void* memAlloc(unsigned long size, const char* file, int line)
{
    return platformMalloc(size);
}

// 0x8018BA5C
inline void memFree(void* ptr)
{
    if (ptr != 0) {
        platformFree(ptr);
    }
}

// 0x8018BA84
// The block pointer is kept in the word before the aligned address
inline void* memAllocAligned(unsigned long align, unsigned long size, const char* file, int line)
{
    unsigned long total = size + align + 3;
    char* block = (char*)platformMalloc(total);
    char* aligned = (char*)((unsigned long)(block + total - size) & -align);
    ((void**)aligned)[-1] = block;
    return aligned;
}

// 0x8018BAD8
inline void memFreeAligned(void* ptr)
{
    if (ptr != 0) {
        memFree(((void**)ptr)[-1]);
    }
}

// 0x8018BB0C
inline void* memRealloc(void* ptr, unsigned long size)
{
    return platformRealloc(ptr, size);
}

// 0x8018BB2C
inline unsigned long memBlockSize(void* ptr)
{
    return platformBlockSize(ptr);
}

#endif
