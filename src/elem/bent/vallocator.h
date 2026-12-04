#ifndef ELEM_BENT_VALLOCATOR_H
#define ELEM_BENT_VALLOCATOR_H
// The file name is made up (the original's isn't known).
// Allocator interface on top of the debug heap, and a variant with a byte budget.
#pragma interface

// Named after the file
class VAllocator {
public:
    /* 0x00 vtable */
    virtual void* allocate(unsigned long size);  // real (__FUNCTION__)
    virtual void* allocate(unsigned long size, const char* file, int line);  // real (__FUNCTION__)
    virtual void deallocate(void* ptr);
};

// Fails once all limited allocators together would hold more than the limit
class LimitedVAllocator : public VAllocator {
public:
    // 0x80194534
    LimitedVAllocator(unsigned long limit) : mLimit(limit) {}
    virtual void* allocate(unsigned long size);  // real (__FUNCTION__)
    virtual void* allocate(unsigned long size, const char* file, int line);  // real (__FUNCTION__)
    virtual void deallocate(void* ptr);

    /* 0x04 */ unsigned long mLimit;
};

#endif
