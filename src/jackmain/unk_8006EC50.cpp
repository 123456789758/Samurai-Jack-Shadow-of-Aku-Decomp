#line 2 "c:/ad/jack/src/jackmain/unk_8006EC50.cpp"
// A hit zone: an effect at a point that hits and knocks back the player when they come close
// enough, once. It is a transform node (the effect's parent) and a timer task. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80065CA8.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

void fn_801952B0(Mat& m, const Vec& p);  // a translation
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
Class_80192DE8* fn_80084FBC();

int lbl_803BE688 = 0;
int lbl_803BE68C = 0;
int lbl_803BE690 = 0;
int lbl_803BE694 = 0;
int lbl_803BE698 = 0;
int lbl_803BE69C = 0;

// Where a zone is: a point and its cell
struct Struct_8006F56C {
    Vec unk0;
    int unkC;  // cell (0xFFFF: none)
};

// A hit message (type 3)
struct Struct_8006EE80_Msg {
    Struct_8006EE80_Msg(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
    {
        unk4 = from;
        unk8.unk0 = p.unk0;
        unk8.unk4 = p.unk4;
        unk8.unk8 = p.unk8;
        unk14 = amount;
        unk18 = kind;
        unk1C = a;
        unk20 = b;
        unk0 = 3;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    float unk14;  // damage
    int unk18;
    int unk1C;
    int unk20;
};

// A knockback message (type 0x29)
struct Struct_8006EE80_Push {
    Struct_8006EE80_Push(Class_800683D4* from, const Vec& v, int damage)
    {
        unk4 = from;
        unk8.unk0 = v.unk0;
        unk8.unk4 = v.unk4;
        unk8.unk8 = v.unk8;
        unk14 = damage;
        unk18 = v;
        unk0 = 0x29;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    int unk14;
    Vec unk18;
};

// A message of type 0x2A
struct Struct_8006EE80_Msg2A {
    Struct_8006EE80_Msg2A(Class_800683D4* from)
    {
        unk0 = 0x2A;
        unk4 = from;
    }

    int unk0;
    Class_800683D4* unk4;
};

class Class_8006F59C : public Class_800FDA70, public Class_80191558 {
public:
    Class_8006F59C(const char* fx, const Struct_8006F56C* where, const Mat& m, Class_800683D4* from, float kind,
                   float amount, int flat, float height, float inner);
    virtual ~Class_8006F59C();
    virtual void fn_801916B8();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF4(const float* v);
    void fn_8006EC50();  // starts it
    void fn_8006F56C(const Struct_8006F56C& where);
    Struct_8006F56C* fn_8006F594();
    static Class_8006F59C* fn_8006F780(const char* fx, const Struct_8006F56C* where, Class_800683D4* from,
                                       int flat, const Mat& m, float kind, float amount, float height,
                                       float inner);
    static void fn_8006F8F8(Class_8006F59C* z);

    Struct_8006F56C unk20;
    Mat unk30;
    Class_800683D4* unk70;  // whose it is
    float unk74;  // the kind of hit
    float unk78;  // how much it hurts
    int unk7C;    // it only hits within a slab
    float unk80;  // the slab's half height
    float unk84;  // how far inside the edge it stops hitting
    float unk88;  // radius
    const char* unk8C;  // its effect
    Class_800FE1A0 unk90;
};

// Runs a task again next frame
static inline void fn_8006EC50_inline(Class_80191558* t)
{
    Class_80192DE8* mgr = t->unk8;
    t->unkC = mgr->unk0 + 1;
    t->fn_80191558_inline4(mgr->unk31C + (t->unkC & 63));
}

void Class_8006F59C::fn_8006EC50()
{
    // NON-MATCHING: first draft
    Mat m;
    fn_801952B0(m, unk20.unk0);
    PSMTX44Concat(unk30.unk0, m.unk0, m.unk0);
    const char* fx = unk8C;
    Class_80107BB0_Vec4 cells;
    if ((unsigned short)unk20.unkC != 0xFFFF) {
        new (cells.unk8++) unsigned short(unk20.unkC);
    }
    unk90.fn_800FE22C(fx, &cells, 3, this, &m, fn_80084FBC(), 7);
    fn_8006EC50_inline(this);
}

void Class_8006F59C::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    Class_80107BB0_Vec4 cells;
    if (unk20.unkC != 0xFFFF) {
        new (cells.unk8++) unsigned short(unk20.unkC);
    }
    out = cells;
}

void Class_8006F59C::fn_801916B8()
{
    // NON-MATCHING: first draft
    if (unk90.fn_800FE5E0()) {
        fn_8006F8F8(this);
        return;
    }
    Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
    float d = fn_vecops_inline3(p->unk7C, Vec(unk20.unk0));
    if (unk88 > d - p->fn_8014A3BC()) {
        if (unk7C) {
            if (unk88 - unk84 >= d + (float)(((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A3BC()) ||
                unk80 <= fabs(unk20.unk0.unk8 - ((Class_800683D4*)lbl_803C020C->playerCritter)->unk7C.unk8)) {
                fn_8006EC50_inline(this);
                return;
            }
        }
        p = (Class_800683D4*)lbl_803C020C->playerCritter;
        if (p->unk18C != 99 && p->unk18C != 0x57 && !p->unk1B8) {
            Struct_8006EE80_Msg2A m(unk70);
            p->fn_8014A464(&m);
            Struct_8006EE80_Msg h(0, unk20.unk0, unk78, (int)unk74, 0x40, 0);
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&h);
            if (unk78 <= 1.75) {
                return;
            }
            Vec dir = ((Class_800683D4*)lbl_803C020C->playerCritter)->unk7C - unk20.unk0;
            float l = dir.fn_80194800_inline2();
            if (l != 0.0f) {
                float n = fn_80194800_inline(l);
                dir.unk0 *= n;
                dir.unk4 *= n;
                dir.unk8 *= n;
            }
            Vec k = dir * 10.0f + Vec(0.0f, 0.0f, 25.0f);
            Struct_8006EE80_Push push(unk70, k, (int)unk74);
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&push);
            return;
        }
    }
    fn_8006EC50_inline(this);
}

void Class_8006F59C::fn_8006F56C(const Struct_8006F56C& where)
{
    unk20 = where;
}

Struct_8006F56C* Class_8006F59C::fn_8006F594()
{
    return &unk20;
}

Class_8006F59C::Class_8006F59C(const char* fx, const Struct_8006F56C* where, const Mat& m, Class_800683D4* from,
                               float kind, float amount, int flat, float height, float inner)
    : Class_80191558(fn_80084FBC(), 5), unk20(*where), unk30(m), unk70(from), unk74(kind), unk78(amount),
      unk7C(flat), unk80(height), unk84(inner), unk8C(fx)
{
    // NON-MATCHING: first draft
}

Class_8006F59C::~Class_8006F59C()
{
    // NON-MATCHING: first draft (the original inlines the transform node's destructor)
}

Class_8006F59C* Class_8006F59C::fn_8006F780(const char* fx, const Struct_8006F56C* where, Class_800683D4* from,
                                            int flat, const Mat& m, float kind, float amount, float height,
                                            float inner)
{
    return new Class_8006F59C(fx, where, m, from, kind, amount, flat, height, inner);
}

void Class_8006F59C::fn_800FDAF4(const float* v)
{
    unk88 = v[0];
}

void Class_8006F59C::fn_8006F8F8(Class_8006F59C* z)
{
    delete z;
}

#include "elem/unk_static48.h"
