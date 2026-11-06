#line 2 "c:/ad/jack/src/elem/bent/unk_80191A1C.cpp"
// Scratch memory blocks and bounded string copies. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>

#include "elem/bent/unk_80191A1C.h"

Class_80191A44_Heap lbl_803895E0;

void fn_80191A1C(char* p, unsigned long size)
{
    lbl_803895E0.unk0 = (char*)(((unsigned long)p + 31) & ~31);
    lbl_803895E0.unk4 = p + size;
    lbl_803895E0.unk8 = 0;
}

Class_80191A44::Class_80191A44(unsigned long size)
{
    unk0 = lbl_803895E0.unk8;
    lbl_803895E0.unk8 = this;
    unk8 = unk4 = unk0 ? unk0->unk8 : lbl_803895E0.unk0;
    fn_80191AE0(size);
}

Class_80191A44::~Class_80191A44()
{
    lbl_803895E0.unk8 = unk0;
}

unsigned long Class_80191A44::fn_80191AE0(unsigned long size)
{
    size = (size + 31) & ~31;
    if (unk4 + size > lbl_803895E0.unk4) {
        size = lbl_803895E0.unk4 - unk4;
    }
    unk8 = unk4 + size;
    return size;
}

// strlcat
unsigned long fn_80191B14(char* dst, const char* src, unsigned long siz)
{
    char* d = dst;
    const char* s = src;
    unsigned long n = siz;
    unsigned long dlen;

    while (n-- != 0 && *d != '\0') {
        d++;
    }
    dlen = d - dst;
    n = siz - dlen;

    if (n == 0) {
        return dlen + strlen(s);
    }
    while (*s != '\0') {
        if (n != 1) {
            *d++ = *s;
            n--;
        }
        s++;
    }
    *d = '\0';

    return dlen + (s - src);
}

// strlcpy
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long siz)
{
    char* d = dst;
    const char* s = src;
    unsigned long n = siz;

    if (n != 0 && --n != 0) {
        do {
            if ((*d++ = *s++) == 0) {
                break;
            }
        } while (--n != 0);
    }

    if (n == 0) {
        if (siz != 0) {
            *d = '\0';
        }
        while (*s++) {
        }
    }

    return s - src - 1;
}

// strlcpy for 32-bit characters
unsigned long fn_80191C34(int* dst, const int* src, unsigned long siz)
{
    int* d = dst;
    const int* s = src;
    unsigned long n = siz;

    if (n != 0 && --n != 0) {
        do {
            if ((*d++ = *s++) == 0) {
                break;
            }
        } while (--n != 0);
    }

    if (n == 0) {
        if (siz != 0) {
            *d = 0;
        }
        while (*s++) {
        }
    }

    return s - src - 1;
}
