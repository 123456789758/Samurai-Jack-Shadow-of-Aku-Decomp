#line 2 "c:/ad/jack/src/elem/bent/memdebug_common.cpp"
// The global operator new/delete family, on top of the heap functions. The debug versions take
// the caller's file and line; __FUNCTION__ shows the operator names ("__nw", "__vn").
#include <new>
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/unk_8018BA3C.h"
#include "elem/bent/debug.h"

// 0x8018BB4C
void* operator new(size_t size)
{
    ELEM_SCOPE(224);
    void* ptr = memAlloc(size);
    if (ptr == 0) {
        fatalError("Out of memory -- allocation of %d bytes failed.", size);
    }
    return ptr;
}

// 0x8018BBC4
void* operator new(size_t size, const nothrow_t&)
{
    ELEM_SCOPE(236);
    return memAlloc(size);
}

// 0x8018BC24
void* operator new(size_t size, const char* file, int line)
{
    ELEM_SCOPE(245);
    void* ptr = memAlloc(size);
    if (ptr == 0) {
        fatalError("Out of memory -- allocation of %d bytes at %s:%d failed.", size, file, line);
    }
    return ptr;
}

// 0x8018BCAC
void* operator new[](size_t size)
{
    ELEM_SCOPE(267);
    return memAlloc(size);
}

// 0x8018BD0C
void* operator new[](size_t size, const nothrow_t&)
{
    ELEM_SCOPE(275);
    return memAlloc(size);
}

// 0x8018BD6C
void* operator new[](size_t size, const char* file, int line)
{
    ELEM_SCOPE(283);
    return memAlloc(size);
}

// 0x8018BDCC
void operator delete(void* ptr)
{
    memFree(ptr);
}

// 0x8018BDF4
void operator delete(void* ptr, const nothrow_t&)
{
    memFree(ptr);
}

// 0x8018BE1C
void operator delete[](void* ptr)
{
    memFree(ptr);
}

// 0x8018BE44
void operator delete[](void* ptr, const nothrow_t&)
{
    memFree(ptr);
}
