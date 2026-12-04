#line 2 "c:/ad/jack/src/elem/aram.cpp"
// The file name is made up (the original's isn't known).
// ARAM memory: blocks in address order, the free ones also on a free list; a block is split when
// it is allocated from and merged with its free neighbours when it's freed. Copies to ARAM go
// through a ring of four queue requests. The names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/bent/circular.h"

void* operator new[](size_t size, const char* file, int line);  // elem/bent: the debug heap

extern "C" {
struct OSMutex {
    /* 0x00 */ char unk0[0x18];
};
struct ARQRequest {
    /* 0x00 */ char unk0[0x20];
};
typedef void (*ARQCallback)(unsigned long request);
unsigned long ARInit(unsigned long* stack, unsigned long numEntries);
void ARQInit();
unsigned long ARGetBaseAddress();
unsigned long ARGetSize();
void ARQPostRequest(ARQRequest* request, unsigned long owner, unsigned long type, unsigned long priority,
                    unsigned long source, unsigned long dest, unsigned long length, ARQCallback callback);
void OSInitMutex(OSMutex* mutex);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
unsigned long roundUpUnsigned(unsigned long value, unsigned long align);  // rounds up
}

// A block of ARAM
struct AramBlock : public CircularNode {
    AramBlock() : mState(0), mPrev(0), mNext(0), mAddress(0), mSize(0) {}

    /* 0x00 CircularNode */  // on the free list
    /* 0x08 */ int mState;  // 0 unused, 1 free, 2 allocated
    /* 0x0C */ AramBlock* mPrev;  // in address order
    /* 0x10 */ AramBlock* mNext;
    /* 0x14 */ unsigned long mAddress;
    /* 0x18 */ unsigned long mSize;
};

// A copy to ARAM
struct AramCopy {
    /* 0x00 */ ARQRequest mRequest;
    /* 0x20 */ int mBusy;
    /* 0x24 */ void (*mCallback)(void* arg);  // called when it's done
    /* 0x28 */ void* mArg;
};

CircularPool<AramBlock> g_aramBlockPool(64);  // unused blocks
OSMutex g_aramMutex;
AramCopy g_aramCopies[4];
AramBlock* g_firstAramBlock = 0;  // the first block
int lbl_803BF1AC = 0;  // unreferenced
CircularNode g_freeAramBlocks;        // free blocks

static void onCopyDone(unsigned long request);
static void setDone(void* arg);

// Sets up the memory the first time
static inline void initAram()
{
    if (!g_firstAramBlock) {
        ARInit(0, 0);
        ARQInit();
        OSInitMutex(&g_aramMutex);
        AramBlock* block = g_aramBlockPool.acquire();
        block->mState = 1;
        block->mNext = block->mPrev = 0;
        block->mAddress = ARGetBaseAddress();
        block->mSize = ARGetSize();
        g_firstAramBlock = block;
        moveToBack(&g_freeAramBlocks, block);
    }
}

// 0x8014BEAC
// The first free block that is big enough, split if more than 1 KB would be left. The block is
// read through the iterator at every use (it lives in memory).
AramBlock* allocAram(unsigned long size)
{
    initAram();
    AramBlock* block = 0;
    OSLockMutex(&g_aramMutex);
    size = roundUpUnsigned(size, 0x20);
    for (CircularIterator it(g_freeAramBlocks.next); it != CircularIterator(&g_freeAramBlocks); ++it) {
        if (((AramBlock*)it.mNode)->mSize > size) {
            if ((int)(((AramBlock*)it.mNode)->mSize - size) >= 0x400) {
                block = g_aramBlockPool.acquire();
                if (!block) {
                    block = new AramBlock;
                }
                block->mState = 2;
                block->mPrev = ((AramBlock*)it.mNode)->mPrev;
                block->mNext = (AramBlock*)it.mNode;
                block->mAddress = ((AramBlock*)it.mNode)->mAddress;
                block->mSize = size;
                if (((AramBlock*)it.mNode)->mPrev) {
                    ((AramBlock*)it.mNode)->mPrev->mNext = block;
                } else {
                    g_firstAramBlock = block;
                }
                ((AramBlock*)it.mNode)->mPrev = block;
                ((AramBlock*)it.mNode)->mAddress += size;
                ((AramBlock*)it.mNode)->mSize -= size;
            } else {
                ((AramBlock*)it.mNode)->mState = 2;
                unlinkNode(it.mNode);
                block = (AramBlock*)it.mNode;
            }
            break;
        }
    }
    OSUnlockMutex(&g_aramMutex);
    return block;
}

// 0x8014C0B0
// Merged with its free neighbours
void freeAramBlock(AramBlock* block)
{
    initAram();
    OSLockMutex(&g_aramMutex);
    AramBlock* prev = block->mPrev;
    AramBlock* next = block->mNext;
    if (prev && prev->mState == 1) {
        prev->mSize += block->mSize;
        prev->mNext = block->mNext;
        if (next) {
            next->mPrev = prev;
        }
        block->mState = 0;
        g_aramBlockPool.release(block);
        if (next && next->mState == 1) {
            prev->mSize += next->mSize;
            prev->mNext = next->mNext;
            if (next->mNext) {
                next->mNext->mPrev = prev;
            }
            next->mState = 0;
            g_aramBlockPool.release(next);
        }
    } else if (next && next->mState == 1) {
        next->mAddress = block->mAddress;
        next->mSize += block->mSize;
        next->mPrev = prev;
        if (prev) {
            prev->mNext = next;
        } else {
            g_firstAramBlock = next;
        }
        block->mState = 0;
        g_aramBlockPool.release(block);
    } else {
        block->mState = 1;
        moveToBack(&g_freeAramBlocks, block);
    }
    OSUnlockMutex(&g_aramMutex);
}

// 0x8014C40C
// The block at an address
void freeAram(unsigned long address)
{
    initAram();
    OSLockMutex(&g_aramMutex);
    for (AramBlock* block = g_firstAramBlock; block; block = block->mNext) {
        if (block->mAddress == address) {
            freeAramBlock(block);
            break;
        }
    }
    OSUnlockMutex(&g_aramMutex);
}

// Waits for a free request
static inline AramCopy* findFreeCopy()
{
    AramCopy* copy = g_aramCopies;
    while (copy->mBusy) {
        copy++;
        if (copy >= &g_aramCopies[ARRAY_SIZE(g_aramCopies)]) {
            copy = g_aramCopies;
        }
    }
    return copy;
}

// 0x8014C4F0
void copyToAram(unsigned long address, const void* src, unsigned long size, void (*callback)(void* arg), void* arg)
{
    initAram();
    AramCopy* copy = findFreeCopy();
    copy->mBusy = 1;
    copy->mCallback = callback;
    copy->mArg = arg;
    ARQPostRequest(&copy->mRequest, 0, 0, 0, (unsigned long)src, address, size, onCopyDone);
}

// 0x8014C614
void copyToAramAndWait(unsigned long address, const void* src, unsigned long size)
{
    volatile int done = 0;
    copyToAram(address, src, size, setDone, (void*)&done);
    while (!done) {
    }
}

// 0x8014C750
// A copy of ResourceFile.cpp's round-up (unreferenced)
unsigned long fn_8014C750(unsigned long value, unsigned long align)
{
    return (value + align - 1) & -align;
}

// 0x8014C764
static void onCopyDone(unsigned long request)
{
    AramCopy* copy = (AramCopy*)request;
    copy->mCallback(copy->mArg);
    copy->mBusy = 0;
}

// 0x8014C7A4
static void setDone(void* arg)
{
    *(int*)arg = 1;
}
