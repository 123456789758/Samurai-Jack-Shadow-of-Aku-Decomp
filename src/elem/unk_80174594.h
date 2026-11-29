#ifndef ELEM_UNK_80174594_H
#define ELEM_UNK_80174594_H
// The spatial index of a terrain (elem/unk_80174594.cpp): a tree of node pairs whose leaves are the
// terrain's chunks; queries collect the chunks' indices into a scratch vector and return how many
// there are. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_8017CF2C.h"

// A node: the bounds of its two children, which may be leaves
struct Struct_80174594_Node : Class_8018079C {
    unsigned short unk18;  // first child
    unsigned short unk1A;  // second child
    unsigned char unk1C;   // 4: the first is a leaf, 8: the second
    char unk1D[3];
};

struct Struct_80174594 {
    int unk0;  // number of nodes, 0 when empty
    int unk4;
    Struct_80174594_Node unk8[1];  // the root first
};

unsigned long fn_80174B94(const Struct_80174594* t, const short* p, Class_80191A44_Vec<int>& out);
unsigned long fn_80174C70(const Struct_80174594* t, const Class_8017E668& b, Class_80191A44_Vec<int>& out);
void fn_80174D4C(const Struct_80174594* t, Class_80039DD0& out);
unsigned long fn_80175160(const Struct_80174594* t, const Class_8017FBE4& b, Class_80191A44_Vec<int>& out);

#endif
