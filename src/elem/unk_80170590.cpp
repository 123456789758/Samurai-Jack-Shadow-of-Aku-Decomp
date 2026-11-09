#line 2 "c:/ad/jack/src/elem/unk_80170590.cpp"
// Lookups in resource directories ('minf'): by name (linear or binary search) and by type. Offsets
// in the directories are self-relative; 1 means none. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include "elem/twig/restype.h"

ELEM_RESTYPE('minf', 1, 8);

static inline const char* fn_80170590_inline(const int* off)  // what a self-relative offset points to
{
    return (const char*)off + *off;
}

// a directory of offsets to entries that start with their name's offset
void* fn_80170590(char* d, const char* name)
{
    // NON-MATCHING: first draft
    int n = *(int*)(d + 4);
    for (int i = 0; i < n; i++) {
        int* table = (int*)(d + 4 + *(int*)(d + 8) + 4);
        int* e = (int*)fn_80170590_inline(&table[i]);
        if (strcmp(name, fn_80170590_inline(e)) == 0) {
            table = (int*)(d + 4 + *(int*)(d + 8) + 4);
            if (table[i] != 1) {
                return (char*)&table[i] + table[i];
            }
            return 0;
        }
    }
    return 0;
}

void* fn_80170688(char* d, int id)
{
    // NON-MATCHING: first draft
    int* p = (int*)(d + *(int*)(d + 8) + 8);
    for (int i = 0; i < *(int*)(d + 4); i++, p++) {
        int off = *p;
        char* e = (char*)p + off;
        if (*(int*)(e + 8) == id) {
            if (off == 1) {
                return 0;
            }
            return e;
        }
    }
    return 0;
}

// a sorted array of 12-byte entries that start with their name's offset
void* fn_801706EC(int* d, const char* name)
{
    // NON-MATCHING: first draft
    int lo = 0;
    int hi = d[0];
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int* e = (int*)((char*)d + mid * 0xC + d[1] + 4);
        int c = strcmp(name, fn_80170590_inline(e));
        if (c == 0) {
            return e;
        }
        if (c > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return 0;
}

void* fn_80170788(char* d, const char* name)
{
    // NON-MATCHING: first draft
    int lo = 0;
    int hi = *(int*)(d + 8);
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int* e = (int*)(d + 8 + *(int*)(d + 0xC) + 4 + mid * 0xC);
        int c = strcmp(name, fn_80170590_inline(e));
        if (c == 0) {
            return e;
        }
        if (c > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return 0;
}

void* fn_80170828(char* d, int type, char* from)
{
    // NON-MATCHING: first draft
    char* p;
    if (!from) {
        p = d + *(int*)(d + 0xC) + 0xC;
    } else {
        p = from + 0xC;
    }
    char* end = d + 8 + *(int*)(d + 8) * 0xC + *(int*)(d + 0xC) + 4;
    for (; p != end; p += 0xC) {
        if (*(int*)(p + 8) == type) {
            return p;
        }
    }
    return 0;
}
