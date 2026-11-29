#line 2 "c:/ad/jack/src/elem/mud/unk_80107F98.cpp"
// An effect attached to a parent object (at one of its bones) or placed in the world: it runs an
// effect graph through a handle and gives the graph its matrix. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_80116DBC.h"
#include "elem/mud/unk_80107F98.h"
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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

void fn_801952B0(Mat& m, const Vec& pos);  // a translation

// Places it in the world
void Class_801089B0::fn_80107F98(const char* name, const Struct_80107F98* at, unsigned long flags)
{
    // NON-MATCHING: the original has `addi r3, r30, 0x8` where ours has `addi r29, r1, 0x48`; the
    // original has `addi r29, r1, 0x48` where ours has `addi r3, r30, 0x8` near the call to
    // Class_800FE1A0::fn_800FE2E8.
    Mat m;
    if (at) {
        fn_801952B0(m, at->unk0);
        unk20.fn_800FB868_inline2(at->unkC);
    } else {
        m = lbl_8038AE7C;
        unk20.unk0 = lbl_803C0364.unk0;
    }
    unk14.fn_801089B0_inline2(0);
    unk1C = 0;
    Struct_800FB90C id;
    id.unk0 = unk20.unk0;
    Class_80107BB0_Vec4 v;
    if (id.fn_800FB868_inline()) {
        v.fn_80107BB0_inline2(id);
    }
    unk8.fn_800FE2E8(name, &v, flags, this, &m, -1);
}

// Attaches it to a parent's bone
void Class_801089B0::fn_80108190(const char* name, Class_800FDA70* parent, const char* bone,
                                 unsigned long flags)
{
    if (!parent) {
        return;
    }
    unk14.fn_801089B0_inline2(parent);
    unk1C = parent->fn_800FDAD4(bone);
    Class_80107BB0_Vec4 v;
    parent->fn_v02(v);
    unk20.unk0 = v.begin() == v.fn_80107BB0_inline5() ? lbl_803C0364.unk0 : v.unk0[0].unk0;
    unk8.fn_800FE2E8(name, &v, flags, this, 0, -1);
}

void Class_801089B0::fn_v02(Class_80107BB0_Vec4& out)
{
    Class_800FDA70* p = unk14.fn_801089B0_inline();
    if (p) {
        p->fn_v02(out);
        unk20.unk0 = out.unk0 == out.unk8 ? lbl_803C0364.unk0 : out.unk0[0].unk0;
    } else {
        Struct_800FB90C id;
        id.unk0 = unk20.unk0;
        Class_80107BB0_Vec4 v;
        if (id.fn_800FB868_inline()) {
            v.fn_80107BB0_inline2(id);
        }
        out = v;
    }
}

void Class_801089B0::fn_800FDAEC(Mat& m)
{
    Class_800FDA70* p = unk14.fn_801089B0_inline();
    if (p) {
        Struct_800FDADC b;
        p->fn_800FDADC(unk1C, &b);
        if (b.unk70) {
            unk14.fn_801089B0_inline()->fn_800FDAEC(m);
            PSMTX44Concat(b.unk0.unk0, m.unk0, m.unk0);
        }
    }
}

// A node's position and this effect's node
Struct_801084EC_At Class_801089B0::fn_801084EC(const char* name)
{
    Struct_801084EC_At r;
    Class_80110DEC* n = unk8.fn_800FE58C(name);
    if (n) {
        const Mat& m = *(const Mat*)((const char*)n + 0x24);  // its transform
        r.unk0 = Vec(m.unk0[3][0], m.unk0[3][1], m.unk0[3][2]);
    } else {
        r.unk0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
    r.unkC = unk20.unk0;
    return r;
}

bool Class_801089B0::fn_80108944()
{
    return unk8.fn_800FE5E0();
}

Class_80156C58* Class_801089B0::fn_80108968()
{
    return unk8.fn_800FE600();
}

Class_80110DEC* Class_801089B0::fn_8010898C(const char* name)
{
    return unk8.fn_800FE58C(name);
}

Class_801089B0::Class_801089B0()
{
    unk20.unk0 = 0;
}

void Class_801089B0::fn_80108A08(float x, float y, float z)
{
    Mat m;
    fn_801952B0(m, Vec(x, y, z));
    unk8.fn_800FE454(m);
}

void Class_801089B0::fn_80108A54()
{
}

int Class_801089B0::fn_800FDAD4(const char* name)
{
    Class_80156C58* g = unk8.fn_800FE600();
    if (!g) {
        return 0;
    }
    Class_80110DEC* n = (Class_80110DEC*)g->fn_801116B4(name);
    if (!n) {
        return 0;
    }
    return (unsigned short)n->unk4 + 1;
}

void Class_801089B0::fn_800FDADC(int bone, Struct_800FDADC* out)
{
    Class_80156C58* g = unk8.fn_800FE600();
    if (g && bone) {
        Class_80110DEC* n = g->fn_80111374(bone - 1);
        if (n) {
            Class_8011BA24* x = n->fn_801109DC();
            if (x) {
                x->fn_80116EF4(out);
                return;
            }
        }
    }
    Class_800FDA70::fn_800FDADC(bone, out);
}

void Class_801089B0::fn_80108B4C()
{
    unk8.fn_800FE3B8(0);
}

#include "elem/unk_static88.h"
