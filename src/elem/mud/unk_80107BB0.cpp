#line 2 "c:/ad/jack/src/elem/mud/unk_80107BB0.cpp"
// A node's list of up to four indices (from its graph, or from its type), and a follower's
// rotation. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

// What the graph's fn_80110CDC returns
struct Struct_80107BB0 {
    char unk0[0x58];
    Class_80107BB0_Vec4 unk58;
};

Class_80107BB0_Vec4 fn_80107BB0(Class_80110DEC* n)
{
    // NON-MATCHING: 87 of 170 instructions differ (ours has 16 fewer).
    Class_80107BB0_Vec4 v;
    Struct_80107BB0* s = (Struct_80107BB0*)n->unk0->fn_80110CDC();
    if (s) {
        v = Class_80107BB0_Vec4(s->unk58);
    } else {
        char* t = (char*)n->unk14;
        const Struct_800FB90C* b = (const Struct_800FB90C*)(t + 0x24 + *(int*)(t + 0x24));
        v.fn_80107BB0_inline(b, b + *(int*)(t + 0x20));
    }
    return v;
}

Quat fn_80107F2C(Class_800FD498* n)
{
    return Quat(n->fn_800FD588());
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
