#ifndef ELEM_BENT_PACKABLEPOOL_H
#define ELEM_BENT_PACKABLEPOOL_H
// The file name is made up (the original's isn't known).
// A memory pool whose blocks can be moved to pack them together (elem/bent/packablepool.cpp).
#include "elem/bent/staged.h"

// A block of the pool: a staged object (its data and size) on the pool's block list
class PoolBlock : public StagedObject, public CircularLink<PoolBlock> {
public:
    PoolBlock() : StagedObject(0, 0) {}
    char* getEnd() const
    {
        return (char*)getData() + getSize();
    }

    /* 0x2C */ int mUsed;
};

// Iterator over the pool's blocks
template <class T>
class PoolIterator : public ListIterator {
public:
    PoolIterator() {}
    PoolIterator(CircularNode* node) : ListIterator(node) {}
    T* operator->() const { return static_cast<CircularLink<T>*>(mNode)->owner(); }
};

// List of T
template <class T>
class PoolList : public CircularNode {
public:
    PoolIterator<T> begin() { return PoolIterator<T>(next); }
    PoolIterator<T> end() { return PoolIterator<T>(this); }
    T* last() { return static_cast<T*>(prev); }
};

class PackablePoolBase {
public:
    virtual PoolBlock* allocate(int size) = 0;
    virtual void freeBlock(PoolBlock* block) = 0;
    virtual void pack() = 0;  // moves the used blocks together
    virtual char* takeFromEnd(int size) = 0;  // takes memory off the end for good
    // 0x8018D108
    virtual ~PackablePoolBase() {}
    virtual void onOutOfMemory() = 0;
};

class PackablePool : public PackablePoolBase {
public:
    PackablePool(int size, int count);
    virtual PoolBlock* allocate(int size);
    virtual void freeBlock(PoolBlock* block);
    virtual void pack();
    virtual char* takeFromEnd(int size);
    virtual ~PackablePool();
    virtual void onOutOfMemory();
    static PackablePool* make(int size, int count);  // real (__FUNCTION__)

    /* 0x00 vtable */
    /* 0x04 */ int mSize;
    /* 0x08 */ int mUsableSize;  // without the memory taken off the end
    /* 0x0C */ char* mMemory;
    /* 0x10 */ int mUsed;  // bytes
    /* 0x14 */ int mPeakUsed;
    /* 0x18 */ CircularPool<PoolBlock> mFreeBlocks;  // unused block records
    /* 0x28 */ PoolList<PoolBlock> mBlocks;  // in address order
    /* 0x30 */ PoolIterator<PoolBlock> mSearchStart;  // where the next search starts
};

#endif
