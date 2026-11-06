#ifndef ELEM_BENT_UNK_8018BA3C_H
#define ELEM_BENT_UNK_8018BA3C_H
// The heap entry points declared in memdebug.h, as inline functions over the platform heap
// (elem/bent/gamecube/unk_80198E48.cpp). elem/bent/unk_8018BA3C.cpp emits them out of line
// (#pragma implementation). All names are placeholders (see CLAUDE.md).
#pragma interface
#include "elem/bent/memdebug.h"

extern "C" void* fn_80198EF4(unsigned long size);
extern "C" void fn_80198F14(void* p);
extern "C" void* fn_80198F3C(void* p, unsigned long size);
extern "C" unsigned long fn_80198F5C(void* p);

inline void* fn_8018BA3C(unsigned long size, const char* file, int line)
{
    return fn_80198EF4(size);
}

inline void fn_8018BA5C(void* p)
{
    if (p != 0) {
        fn_80198F14(p);
    }
}

// The block pointer is kept in the word before the aligned address
inline void* fn_8018BA84(unsigned long align, unsigned long size, const char* file, int line)
{
    unsigned long total = size + align + 3;
    char* block = (char*)fn_80198EF4(total);
    char* p = (char*)((unsigned long)(block + total - size) & -align);
    ((void**)p)[-1] = block;
    return p;
}

inline void fn_8018BAD8(void* p)
{
    if (p != 0) {
        fn_8018BA5C(((void**)p)[-1]);
    }
}

inline void* fn_8018BB0C(void* p, unsigned long size)
{
    return fn_80198F3C(p, size);
}

inline unsigned long fn_8018BB2C(void* p)
{
    return fn_80198F5C(p);
}

#endif
