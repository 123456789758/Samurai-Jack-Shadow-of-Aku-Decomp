#ifndef ELEM_BENT_SCRATCH_H
#define ELEM_BENT_SCRATCH_H
// The file name is made up (the original's isn't known).
// A stack of scratch memory blocks (elem/bent/scratch.cpp): a block starts where the previous
// one ends and is given back by its destructor, so blocks must be freed in reverse order. Also
// bounded string copies (OpenBSD's strlcpy and strlcat).

class ScratchBlock {
public:
    ScratchBlock(unsigned long size);
    ~ScratchBlock();
    unsigned long resizeBytes(unsigned long size);  // rounded up to 32, clamped to the heap

    /* 0x00 */ ScratchBlock* mPrev;
    /* 0x04 */ char* mStart;
    /* 0x08 */ char* mEnd;
};

struct ScratchHeap {
    /* 0x00 */ char* mStart;  // 32-aligned
    /* 0x04 */ char* mEnd;
    /* 0x08 */ ScratchBlock* mTop;
};

extern ScratchHeap g_scratchHeap;

void initScratchHeap(char* base, unsigned long size);

unsigned long strlcat(char* dst, const char* src, unsigned long size);
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
unsigned long wstrlcpy(int* dst, const int* src, unsigned long size);  // 32-bit characters

#endif
