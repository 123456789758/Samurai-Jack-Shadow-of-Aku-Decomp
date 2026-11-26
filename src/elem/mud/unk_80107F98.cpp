#line 2 "c:/ad/jack/src/elem/mud/unk_80107F98.cpp"
// An effect attached to a parent object (at one of its bones) or placed in the world: it runs an
// effect graph through a handle and gives the graph its matrix. All names are placeholders (see
// CLAUDE.md).
#include <new>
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
    // NON-MATCHING: first draft
    Mat m;
    if (at) {
        fn_801952B0(m, at->unk0);
        unk20 = at->unkC;
    } else {
        m = lbl_8038AE7C;
        unk20 = lbl_803C0364.unk0;
    }
    if (unk14.unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk14.unk0;
        while (*link != &unk14) {
            link = &(*link)->unk4;
        }
        *link = unk14.unk4;
    }
    unk14.unk0 = 0;
    unk1C = 0;
    unk14.unk4 = 0;
    Class_80107BB0_Vec4 v;
    Struct_800FB90C id;
    id.unk0 = unk20;
    if (id.fn_800FB868_inline()) {
        v.fn_80107BB0_inline2(id);
    }
    unk8.fn_800FE2E8(name, &v, flags, this, &m, -1);
}

// Attaches it to a parent's bone
void Class_801089B0::fn_80108190(const char* name, Class_800FDA70* parent, const char* bone,
                                 unsigned long flags)
{
    // NON-MATCHING: first draft
    if (!parent) {
        return;
    }
    if (unk14.unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk14.unk0;
        while (*link != &unk14) {
            link = &(*link)->unk4;
        }
        *link = unk14.unk4;
    }
    Class_801960B8* list = &parent->unk0;
    if (list) {
        unk14.unk0 = list;
        unk14.unk4 = list->unk0;
        list->unk0 = &unk14;
    } else {
        unk14.unk4 = 0;
        unk14.unk0 = 0;
    }
    unk1C = parent->fn_800FDAD4(bone);
    Class_80107BB0_Vec4 v;
    parent->fn_v02(v);
    unk20 = v.unk0 == v.unk8 ? lbl_803C0364.unk0 : v.unk0[0].unk0;
    unk8.fn_800FE2E8(name, &v, flags, this, 0, -1);
}

void Class_801089B0::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    Class_800FDA70* p = unk14.fn_801089B0_inline();
    if (p) {
        p->fn_v02(out);
        unk20 = out.unk0 == out.unk8 ? lbl_803C0364.unk0 : out.unk0[0].unk0;
    } else {
        Class_80107BB0_Vec4 v;
        Struct_800FB90C id;
        id.unk0 = unk20;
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
Vec4 Class_801089B0::fn_801084EC(const char* name)
{
    // NON-MATCHING: first draft
    Class_80110DEC* n = unk8.fn_800FE58C(name);
    float x, y, z;
    if (n) {
        x = *(float*)((char*)n + 0x54);
        z = *(float*)((char*)n + 0x5C);
        y = *(float*)((char*)n + 0x58);
    } else {
        z = y = x = 0.0f;
    }
    return Vec4(x, y, z, unk20);
}

Class_801089B0::~Class_801089B0()
{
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
    unk14.unk4 = 0;
    unk20 = 0;
    unk14.unk0 = 0;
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
    // NON-MATCHING: first draft
    Class_80156C58* g = unk8.fn_800FE600();
    int r = 0;
    if (g) {
        Class_80110DEC* n = (Class_80110DEC*)g->fn_801116B4(name);
        r = n ? (unsigned short)n->unk4 + 1 : 0;
    }
    return r;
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
