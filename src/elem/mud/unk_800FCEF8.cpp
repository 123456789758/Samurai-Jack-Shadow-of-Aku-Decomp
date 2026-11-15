#pragma implementation "unk_800FCEF8.h"
#line 2 "c:/ad/jack/src/elem/mud/unk_800FCEF8.cpp"
// A transform (matrix and scale) that nodes can follow, and the node that follows one. All names
// are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_80116DBC.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

extern "C" void PSMTX44Identity(float m[4][4]);
int fn_80196058(const Mat& a, const Mat& b);  // equal (elem/bent/unk_80194800.cpp)

void Class_800FD1E0::fn_800FD270()
{
    PSMTX44Identity(unk0.unk0);
    unk40 = 0;
    unk44 = 1.0f;
}

void Class_800FD1E0::fn_800FD2B0(unsigned long flags)
{
    for (Class_800FD498* n = unk40; n; n = n->fn_800FD268()) {
        n->fn_80110D58(flags);
    }
}

void Class_800FD1E0::fn_800FD30C(const Mat& m)
{
    if (fn_80196058(unk0, m) != 1) {
        unk0 = m;
        fn_800FD2B0(0x40000000);
    }
}

void Class_800FD1E0::fn_800FD408(float scale)
{
    if (scale != unk44) {
        unk44 = scale;
        fn_800FD2B0(1);
    }
}

Vec Class_800FD1E0::fn_800FD474() const
{
    return Vec(1.0f, 1.0f, 1.0f);
}

int Class_800FD1E0::fn_800FD490()
{
    return 0;
}

Class_800FD498::Class_800FD498() : unk1C(0), unk20(0)
{
}

int Class_800FD498::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    if (unk14->unk1C != -1) {
        fn_800FD5A0(unk0->fn_80111374(unk14->unk1C)->fn_801109DC());
    }
    return 1;
}

float Class_800FD498::fn_800FD568()
{
    float s = unk8[0];
    if (unk1C) {
        s *= unk1C->fn_800FD220();
    }
    return s;
}

const Mat& Class_800FD498::fn_800FD588()
{
    if (unk1C) {
        return unk1C->unk0;
    }
    return lbl_8038AE7C;
}

void Class_800FD498::fn_800FD5A0(Class_800FD1E0* t)
{
    unk1C = t;
    unk20 = t->unk40;
    t->unk40 = this;
}

#include "elem/unk_static48.h"
