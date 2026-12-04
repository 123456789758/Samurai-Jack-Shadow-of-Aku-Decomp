#line 2 "c:/ad/jack/src/elem/bent/scratch.cpp"
// The file name is made up (the original's isn't known).
// Scratch memory blocks and bounded string copies (elem/bent/scratch.h).
#include <new>
#include <string.h>

#include "elem/bent/scratch.h"

ScratchHeap g_scratchHeap;

// 0x80191A1C
void initScratchHeap(char* base, unsigned long size)
{
    g_scratchHeap.mStart = (char*)(((unsigned long)base + 31) & ~31);
    g_scratchHeap.mEnd = base + size;
    g_scratchHeap.mTop = 0;
}

// 0x80191A44
ScratchBlock::ScratchBlock(unsigned long size)
{
    mPrev = g_scratchHeap.mTop;
    g_scratchHeap.mTop = this;
    mEnd = mStart = mPrev ? mPrev->mEnd : g_scratchHeap.mStart;
    resizeBytes(size);
}

// 0x80191AAC
ScratchBlock::~ScratchBlock()
{
    g_scratchHeap.mTop = mPrev;
}

// 0x80191AE0
unsigned long ScratchBlock::resizeBytes(unsigned long size)
{
    size = (size + 31) & ~31;
    if (mStart + size > g_scratchHeap.mEnd) {
        size = g_scratchHeap.mEnd - mStart;
    }
    mEnd = mStart + size;
    return size;
}

// 0x80191B14
unsigned long strlcat(char* dst, const char* src, unsigned long size)
{
    char* out = dst;
    const char* in = src;
    unsigned long left = size;
    unsigned long dstLen;

    while (left-- != 0 && *out != '\0') {
        out++;
    }
    dstLen = out - dst;
    left = size - dstLen;

    if (left == 0) {
        return dstLen + strlen(in);
    }
    while (*in != '\0') {
        if (left != 1) {
            *out++ = *in;
            left--;
        }
        in++;
    }
    *out = '\0';

    return dstLen + (in - src);
}

// 0x80191BC0
unsigned long strlcpy(char* dst, const char* src, unsigned long size)
{
    char* out = dst;
    const char* in = src;
    unsigned long left = size;

    if (left != 0 && --left != 0) {
        do {
            if ((*out++ = *in++) == 0) {
                break;
            }
        } while (--left != 0);
    }

    if (left == 0) {
        if (size != 0) {
            *out = '\0';
        }
        while (*in++) {
        }
    }

    return in - src - 1;
}

// 0x80191C34
// strlcpy for 32-bit characters
unsigned long wstrlcpy(int* dst, const int* src, unsigned long size)
{
    int* out = dst;
    const int* in = src;
    unsigned long left = size;

    if (left != 0 && --left != 0) {
        do {
            if ((*out++ = *in++) == 0) {
                break;
            }
        } while (--left != 0);
    }

    if (left == 0) {
        if (size != 0) {
            *out = 0;
        }
        while (*in++) {
        }
    }

    return in - src - 1;
}
