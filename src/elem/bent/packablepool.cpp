#line 2 "c:/ad/jack/src/elem/bent/packablepool.cpp"
// The packable pool (elem/bent/packablepool.h).
#include <new>
#include <string.h>
#include "elem/bent/memdebug.h"
#include "elem/bent/unk_80180B00.h"

void* operator new[](size_t size, const char* file, int line);

#include "elem/bent/packablepool.h"

// Calls go to the first copy of this helper in the link (elem/mud/ResourceFile.cpp); this file's
// own copy is at its end.
extern "C" int roundUp(int value, int align);

static inline int roundUp32(int size)
{
    return roundUp(size, 32);
}

static inline PoolBlock* toBlock(CircularNode* node)
{
    return static_cast<PoolBlock*>(node);
}

// 0x8018C888
PackablePool::PackablePool(int size, int count) : mFreeBlocks(count + 1), mSearchStart(0)
{
    mUsableSize = mSize = roundUp(size, 32);
    mMemory = (char*)memAllocAligned(32, mUsableSize);
    mUsed = 0;
    mPeakUsed = 0;
    PoolBlock* block = mFreeBlocks.acquire();
    block->setData(mMemory, mUsableSize);
    block->mUsed = 0;
    moveToBack(&mBlocks, block);
    mSearchStart = mBlocks.begin();
}

// 0x8018CA40
PoolBlock* PackablePool::allocate(int size)
{
    size = roundUp(size, 32);
    if (mFreeBlocks.empty()) {
        pack();
        if (mFreeBlocks.empty()) {
            return 0;
        }
    }
    if (size + mUsed > mUsableSize) {
        onOutOfMemory();
        return 0;
    }
    for (;;) {
        PoolIterator<PoolBlock> it = mSearchStart;
        do {
            int blockSize;
            if (it->mUsed == 0 && (blockSize = it->mSize) >= size) {
                if (blockSize > size) {
                    PoolBlock* rest = mFreeBlocks.acquire();
                    rest->setData((char*)it->mData + size, blockSize - size);
                    rest->mUsed = 0;
                    it->setData(it->mData, size);
                    moveToFront(&*it, rest);
                }
                it->mUsed = 1;
                mSearchStart = it;
                ++mSearchStart;
                if (mSearchStart == mBlocks.end()) {
                    mSearchStart = mBlocks.begin();
                }
                mUsed += size;
                if (mUsed > mPeakUsed) {
                    mPeakUsed = mUsed;
                }
                return it.operator->();
            }
            ++it;
            if (it == mBlocks.end()) {
                it = mBlocks.begin();
            }
        } while (it != mSearchStart);
        pack();
    }
}

// 0x8018CC58
void PackablePool::freeBlock(PoolBlock* block)
{
    block->request(2);
    int size = block->mSize;
    mUsed -= size;
    if (block != toBlock(mBlocks.next)) {
        CircularNode& node = *block;
        PoolBlock* prev = toBlock(node.prev);
        if (prev->mUsed == 0) {
            prev->setData(prev->mData, prev->mSize + block->mSize);
            moveToBack(&mFreeBlocks, block);
            block = prev;
        }
    }
    if (block != toBlock(mBlocks.prev)) {
        CircularNode& node = *block;
        PoolBlock* next = toBlock(node.next);
        if (next->mUsed == 0) {
            block->setData(block->mData, block->mSize + next->mSize);
            moveToBack(&mFreeBlocks, next);
        }
    }
    block->mUsed = 0;
    mSearchStart = mBlocks.begin();
}

// 0x8018CD94
void PackablePool::pack()
{
    char* dest = mMemory;
    for (PoolIterator<PoolBlock> it = mBlocks.begin(); it != mBlocks.end();) {
        PoolIterator<PoolBlock> next = it;
        ++next;
        if (it->mUsed != 0) {
            if (it->mData != dest) {
                bool released = it->mState == 0;
                it->request(2);
                memmove(dest, it->mData, it->mSize);
                it->setData(dest, it->mSize);
                if (released) {
                    it->release();
                }
            }
            dest += it->mSize;
        } else {
            moveToBack(&mFreeBlocks, it.operator->());
        }
        it = next;
    }
    int rest = mUsableSize - (dest - mMemory);
    if (rest != 0) {
        PoolBlock* block = mFreeBlocks.acquire();
        block->setData(dest, rest);
        block->mUsed = 0;
        moveToBack(&mBlocks, block);
    }
    mSearchStart = mBlocks.end();
    --mSearchStart;
}

// 0x8018CF24
char* PackablePool::takeFromEnd(int size)
{
    size = roundUp32(size);
    PoolList<PoolBlock>* list = &mBlocks;
    PoolBlock* block = list->last();
    if (block->mUsed != 0 || block->getSize() < size) {
        pack();
        block = list->last();
        if (block->mUsed != 0 || block->getSize() < size) {
            return 0;
        }
    }
    block->setData(block->getData(), block->getSize() - size);
    mUsableSize -= size;
    return block->getEnd();
}

// 0x8018D00C
PackablePool::~PackablePool()
{
    memFreeAligned(mMemory);
}

// 0x8018D13C
PackablePool* PackablePool::make(int size, int count)
{
    ELEM_SCOPE(103);
    return new PackablePool(size, count);
}

// 0x8018D1AC
void PackablePool::onOutOfMemory() {}

// 0x8018D1B0
// This file's own copy of the round-up (nothing calls it)
int poolRoundUpCopy(int value, int align)
{
    return (value + align - 1) & -align;
}
