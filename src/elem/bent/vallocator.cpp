#pragma implementation "vallocator.h"
#line 2 "c:/ad/jack/src/elem/bent/vallocator.cpp"
// See vallocator.h. All names are placeholders (see CLAUDE.md). The pragma has to come before the
// #line, or the compiler no longer sees it at the top level.
#include <new>
#include "elem/bent/memdebug.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/vallocator.h"

typedef unsigned long u32;

static u32 lbl_803BF3A4 = 0;

void* Class_80194548::allocate(u32 size)
{
#line 26
    ELEM_SCOPE();
    return fn_8018BA3C(size);
}

void* Class_80194548::allocate(u32 size, const char* file, int line)
{
#line 33
    ELEM_SCOPE();
    return fn_8018BA3C(size, file, line);
}

void Class_80194548::fn_80194624(void* p)
{
    fn_8018BA5C(p);
}

void* Class_80194534::allocate(u32 size)
{
#line 56
    ELEM_SCOPE();
    if (lbl_803BF3A4 + size > unk4) {
        return 0;
    }
    void* p = fn_8018BA3C(size);
    if (p != 0) {
        lbl_803BF3A4 += fn_8018BB2C(p) + 32;
    }
    return p;
}

void* Class_80194534::allocate(u32 size, const char* file, int line)
{
#line 74
    ELEM_SCOPE();
    if (lbl_803BF3A4 + size > unk4) {
        return 0;
    }
    void* p = fn_8018BA3C(size, file, line);
    if (p != 0) {
        lbl_803BF3A4 += fn_8018BB2C(p) + 32;
    }
    return p;
}

void Class_80194534::fn_80194624(void* p)
{
    if (p != 0) {
        lbl_803BF3A4 -= fn_8018BB2C(p) + 32;
        fn_8018BA5C(p);
    }
}
