#ifndef ELEM_BENT_LINEARALLOC_H
#define ELEM_BENT_LINEARALLOC_H
// The file name is made up (the original's isn't known).
// Linear allocator over one block (elem/bent/linearalloc.cpp): allocations are never freed one
// by one, only all at once.
#include "elem/bent/memdebug.h"

class LinearAllocator {
public:
    LinearAllocator();
    LinearAllocator(char* base, unsigned long size);
    void init(char* base, unsigned long size);
    void reset();  // frees everything
    char* allocate(unsigned long size);

    // Allocates its own block (inlined by its users; emitted nowhere)
    void initOwned(unsigned long size)
    {
        mOwned = (char*)memAlloc(size);
        init(mOwned, size);
    }

    /* 0x00 */ char* mStart;  // 32-aligned
    /* 0x04 */ unsigned long mSize;
    /* 0x08 */ char* mNext;
    /* 0x0C */ char* mOwned;  // the block initOwned allocated
};

#endif
