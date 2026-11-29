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

// 1 is the null offset
static inline const char* fn_80170590_inline3(const int* off)
{
    return *off == 1 ? 0 : fn_80170590_inline(off);
}

// A directory's header (after its first word)
struct Struct_80170590_Dir {
    const int* fn_80170590_inline2() const { return (const int*)((const char*)&unk4 + unk4); }
    const int& operator[](int i) const { return fn_80170590_inline2()[i]; }

    int unk0;  // entries
    int unk4;  // the table (self-relative)
};

// a directory of offsets to entries that start with their name's offset
void* fn_80170590(char* d, const char* name)
{
    int n = *(int*)(d + 4);
    for (int i = 0; i < n; i++) {
        const Struct_80170590_Dir* h = (const Struct_80170590_Dir*)(d + 4);
        const int* table = h->fn_80170590_inline2();
        const int* e = (const int*)((const char*)&table[i] + table[i]);
        if (strcmp(name, fn_80170590_inline(e)) == 0) {
            return (void*)fn_80170590_inline3(&(*h)[i]);
        }
    }
    return 0;
}

void* fn_80170688(char* d, int id)
{
    int n = *(int*)(d + 4);
    for (int i = 0; i < n; i++) {
        int* table = (int*)(d + (*(int*)(d + 8) + 8));
        int off = table[i];
        char* e = (char*)&table[i] + off;
        if (*(int*)(e + 8) == id) {
            if (off == 1) {
                return 0;
            }
            return e;
        }
    }
    return 0;
}

// An entry of the sorted directories
struct Struct_801706EC_Entry {
    int unk0;  // the name (self-relative)
    int unk4;
    int unk8;  // the type
};

// a sorted array of 12-byte entries that start with their name's offset
void* fn_801706EC(int* d, const char* name)
{
    const Struct_80170590_Dir* h = (const Struct_80170590_Dir*)d;
    int lo = 0;
    int hi = h->unk0;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        const Struct_801706EC_Entry* t = (const Struct_801706EC_Entry*)h->fn_80170590_inline2();
        int c = strcmp(name, (const char*)&t[mid] + t[mid].unk0);
        if (c == 0) {
            return (void*)&((const Struct_801706EC_Entry*)h->fn_80170590_inline2())[mid];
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
    int lo = 0;
    int hi = *(int*)(d + 8);
    while (lo < hi) {
        const Struct_80170590_Dir* h = (const Struct_80170590_Dir*)(d + 8);
        int mid = (lo + hi) >> 1;
        const Struct_801706EC_Entry* t = (const Struct_801706EC_Entry*)h->fn_80170590_inline2();
        int c = strcmp(name, (const char*)&t[mid] + t[mid].unk0);
        if (c == 0) {
            return (void*)&((const Struct_801706EC_Entry*)h->fn_80170590_inline2())[mid];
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
    const Struct_801706EC_Entry* p = (const Struct_801706EC_Entry*)from;
    if (!p) {
        p = (const Struct_801706EC_Entry*)((const Struct_80170590_Dir*)(d + 8))->fn_80170590_inline2();
    } else {
        p++;
    }
    const Struct_801706EC_Entry* end =
        (const Struct_801706EC_Entry*)((const Struct_80170590_Dir*)(d + 8))->fn_80170590_inline2() +
        *(int*)(d + 8);
    for (; p != end; p++) {
        if (p->unk8 == type) {
            return (void*)p;
        }
    }
    return 0;
}
