#line 2 "c:/ad/jack/src/elem/bent/memdebug_common.cpp"
// The global operator new/delete family, on top of the heap functions. The debug versions take
// the caller's file and line. Names are the standard operators where __FUNCTION__ ("__nw",
// "__vn") shows them; the rest are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/unk_8018BA3C.h"
#include "elem/bent/debug.h"

void* operator new(size_t size)
{
    // NON-MATCHING: size and p get r31/r30 instead of r30/r31 (same in the debug version below)
#line 224
    ELEM_SCOPE();
    void* p = fn_8018BA3C(size);
    if (p == 0) {
        fn_801969F4("Out of memory -- allocation of %d bytes failed.", size);
    }
    return p;
}

void* operator new(size_t size, const nothrow_t&)
{
#line 236
    ELEM_SCOPE();
    return fn_8018BA3C(size);
}

void* operator new(size_t size, const char* file, int line)
{
    // NON-MATCHING: register swap, as in operator new(size_t)
#line 245
    ELEM_SCOPE();
    void* p = fn_8018BA3C(size);
    if (p == 0) {
        fn_801969F4("Out of memory -- allocation of %d bytes at %s:%d failed.", size, file, line);
    }
    return p;
}

void* operator new[](size_t size)
{
#line 267
    ELEM_SCOPE();
    return fn_8018BA3C(size);
}

void* operator new[](size_t size, const nothrow_t&)
{
#line 275
    ELEM_SCOPE();
    return fn_8018BA3C(size);
}

void* operator new[](size_t size, const char* file, int line)
{
#line 283
    ELEM_SCOPE();
    return fn_8018BA3C(size);
}

void operator delete(void* p)
{
    fn_8018BA5C(p);
}

void operator delete(void* p, const nothrow_t&)
{
    fn_8018BA5C(p);
}

void operator delete[](void* p)
{
    fn_8018BA5C(p);
}

void operator delete[](void* p, const nothrow_t&)
{
    fn_8018BA5C(p);
}
