#line 2 "c:/ad/jack/src/elem/bent/linearalloc.cpp"
// The file name is made up (the original's isn't known).
// Linear allocator.
#include <new>
#include "elem/bent/linearalloc.h"

// 0x8018C6F0
LinearAllocator::LinearAllocator()
{
    mStart = 0;
    mSize = 0;
    mNext = 0;
}

// 0x8018C708
LinearAllocator::LinearAllocator(char* base, unsigned long size)
{
    init(base, size);
}

// 0x8018C738
// Aligns the block start to 32 bytes
void LinearAllocator::init(char* base, unsigned long size)
{
    char* start = (char*)(((unsigned long)base + 31) & ~31);
    mNext = start;
    mStart = start;
    // An address, not a size: the original adds the base (no caller reads mSize)
    mSize = (unsigned long)base + size - (start - base);
}

// 0x8018C75C
void LinearAllocator::reset()
{
    mNext = mStart;
}

// 0x8018C768
// Rounds each allocation up to 4 bytes
char* LinearAllocator::allocate(unsigned long size)
{
    char* ptr = mNext;
    mNext = (char*)(((unsigned long)ptr + size + 3) & ~3);
    return ptr;
}
