#line 2 "c:/ad/jack/src/elem/mud/unk_80107F98.cpp"
// An effect attached to a parent object (at one of its bones) or placed in the world: it runs an
// effect graph through a handle and gives the graph its matrix. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FDB24.h"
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
extern unsigned short lbl_803C0364;  // no node

void fn_801952B0(Mat& m, const Vec& pos);  // a translation
void fn_80116EF4(Class_801109DC* x, Struct_800FDADC* out);

// A place in the world
struct Struct_80107F98 {
    Vec unk0;
    int unkC;  // node
};

// A link to a parent object (its list of children is at its start)
class Class_801089B0_Link : public Class_801960B8_Child {
public:
    ~Class_801089B0_Link()
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
    }
    Class_800FDA70* fn_801089B0_inline() { return (Class_800FDA70*)unk0; }
};

class Class_801089B0 : public Class_800FDA70 {
public:
    Class_801089B0();
    virtual void fn_800FDAEC(Mat& m);
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual int fn_800FDAD4(const char* name);
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);
    virtual ~Class_801089B0();

    void fn_80107F98(const char* name, const Struct_80107F98* at, unsigned long flags);
    void fn_80108190(const char* name, Class_800FDA70* parent, const char* bone, unsigned long flags);
    Vec4 fn_801084EC(const char* name);
    bool fn_80108944();
    Class_80156C58* fn_80108968();
    Class_80110DEC* fn_8010898C(const char* name);
    void fn_80108A08(float x, float y, float z);
    void fn_80108A54();
    void fn_80108B4C();

    Class_800FE1A0 unk8;
    Class_801089B0_Link unk14;
    int unk1C;            // the parent's bone
    unsigned short unk20;  // node
};

// Places it in the world
void Class_801089B0::fn_80107F98(const char* name, const Struct_80107F98* at, unsigned long flags)
{
    // NON-MATCHING: first draft
    Mat m;
    if (!at) {
        m = lbl_8038AE7C;
        unk20 = lbl_803C0364;
    } else {
        fn_801952B0(m, at->unk0);
        unk20 = at->unkC;
    }
    if (unk14.unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk14.unk0;
        while (*link != &unk14) {
            link = &(*link)->unk4;
        }
        *link = unk14.unk4;
    }
    unk14.unk4 = 0;
    unk14.unk0 = 0;
    unk1C = 0;
    Class_80107BB0_Vec4 v;
    if (unk20 != 0xFFFF) {
        new (v.unk8++) unsigned short(unk20);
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
    Class_801960B8* list = parent;
    if (!list) {
        unk14.unk4 = 0;
        unk14.unk0 = 0;
    } else {
        unk14.unk0 = list;
        unk14.unk4 = list->unk0;
        list->unk0 = &unk14;
    }
    unk1C = parent->fn_800FDAD4(bone);
    Class_80107BB0_Vec4 v;
    parent->fn_v02(v);
    unk20 = v.unk0 == v.unk8 ? lbl_803C0364 : v.unk0[0];
    unk8.fn_800FE2E8(name, &v, flags, this, 0, -1);
}

void Class_801089B0::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    Class_800FDA70* p = unk14.fn_801089B0_inline();
    if (!p) {
        Class_80107BB0_Vec4 v;
        if (unk20 != 0xFFFF) {
            new (v.unk8++) unsigned short(unk20);
        }
        out = v;
    } else {
        p->fn_v02(out);
        unk20 = out.unk0 == out.unk8 ? lbl_803C0364 : out.unk0[0];
    }
}

void Class_801089B0::fn_800FDAEC(Mat& m)
{
    // NON-MATCHING: first draft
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
    if (!n) {
        x = y = z = 0.0f;
    } else {
        x = *(float*)((char*)n + 0x54);
        z = *(float*)((char*)n + 0x5C);
        y = *(float*)((char*)n + 0x58);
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
    unk14.unk0 = 0;
    unk14.unk4 = 0;
    unk20 = 0;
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
    // NON-MATCHING: first draft
    Class_80156C58* g = unk8.fn_800FE600();
    if (g && bone) {
        Class_80110DEC* n = g->fn_80111374(bone - 1);
        if (n) {
            Class_801109DC* x = n->fn_801109DC();
            if (x) {
                fn_80116EF4(x, out);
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
