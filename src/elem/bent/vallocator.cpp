#pragma implementation "vallocator.h"
#line 2 "c:/ad/jack/src/elem/bent/vallocator.cpp"
// See vallocator.h. The pragma has to come before the #line, or the compiler no longer sees it at
// the top level.
#include <new>
#include "elem/bent/memdebug.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/vallocator.h"

typedef unsigned long u32;

// Bytes held by all limited allocators, with 32 bytes of heap overhead per block
static u32 s_bytesUsed = 0;

// 0x80194548
void* VAllocator::allocate(u32 size)
{
    ELEM_SCOPE(26);
    return memAlloc(size);
}

// 0x801945B4
void* VAllocator::allocate(u32 size, const char* file, int line)
{
    ELEM_SCOPE(33);
    return memAlloc(size, file, line);
}

// 0x80194624
void VAllocator::deallocate(void* ptr)
{
    memFree(ptr);
}

// 0x80194648
void* LimitedVAllocator::allocate(u32 size)
{
    ELEM_SCOPE(56);
    if (s_bytesUsed + size > mLimit) {
        return 0;
    }
    void* ptr = memAlloc(size);
    if (ptr != 0) {
        s_bytesUsed += memBlockSize(ptr) + 32;
    }
    return ptr;
}

// 0x801946FC
void* LimitedVAllocator::allocate(u32 size, const char* file, int line)
{
    ELEM_SCOPE(74);
    if (s_bytesUsed + size > mLimit) {
        return 0;
    }
    void* ptr = memAlloc(size, file, line);
    if (ptr != 0) {
        s_bytesUsed += memBlockSize(ptr) + 32;
    }
    return ptr;
}

// 0x801947B4
void LimitedVAllocator::deallocate(void* ptr)
{
    if (ptr != 0) {
        s_bytesUsed -= memBlockSize(ptr) + 32;
        memFree(ptr);
    }
}
