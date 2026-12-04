#line 2 "c:/ad/jack/src/jackmain/unk_8006EC50.cpp"
// A hit zone: an effect at a point that hits and knocks back the player when they come close
// enough, once. It is a transform node (the effect's parent) and a timer task. All names are
// placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8006EC50.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

void makeTranslation(Mat& m, const Vec& p);  // a translation
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
TaskManager* fn_80084FBC();

int lbl_803BE688 = 0;
int lbl_803BE68C = 0;
int lbl_803BE690 = 0;
int lbl_803BE694 = 0;
int lbl_803BE698 = 0;
int lbl_803BE69C = 0;


// A hit message (type 3)
struct Struct_8006EE80_Msg {
    Struct_8006EE80_Msg(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), unk14(amount), unk18(kind), unk1C(a), unk20(b)
    {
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
        : unk0(0x29), unk4(from), unk8(v), unk14(damage), unk18(v)
    {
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


// Runs a task again next frame
static inline void fn_8006EC50_inline(Task* t)
{
    TaskManager* mgr = t->mManager;
    t->mFrame = mgr->mFrame + 1;
    t->linkBefore(mgr->mFrameLists + (t->mFrame & 63));
}

void Class_8006F59C::fn_8006EC50()
{
    // NON-MATCHING: register allocation differs near the call to makeTranslation.
    Mat m;
    Mat* pm = &m;
    EffectHandle& n = unk90;
    makeTranslation(*pm, unk20.unk0);
    PSMTX44Concat(unk30.mValues, pm->mValues, pm->mValues);
    const char* fx = unk8C;
    {
        CellId id;
        id.set(unk20.unkC);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        n.fn_800FE22C(fx, &cells, 3, this, pm, fn_80084FBC(), 7);
    }
    fn_8006EC50_inline(this);
}

void Class_8006F59C::fn_v02(CellList& out)
{
    CellId id;
    id.set(unk20.unkC);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

void Class_8006F59C::update()
{
    // NON-MATCHING: 37 of 259 instructions differ (ours has 2 more).
    if (unk90.isEmpty()) {
        fn_8006F8F8(this);
        return;
    }
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
    float d = fn_vecops_inline3(p->mPosition, unk20.unk0);
    if (unk88 > d - p->getRadius()) {
        if (!unk7C || (unk88 - unk84 < d + (float)(((Class_800683D4*)g_sim->playerCritter)->getRadius()) &&
                       fabsf(unk20.unk0.mZ - ((Class_800683D4*)g_sim->playerCritter)->mPosition.mZ) < unk80)) {
        p = (Class_800683D4*)g_sim->playerCritter;
        if (p->unk18C != 99 && p->unk18C != 0x57 && !p->unk1B8) {
            p->handleMessage(tempPtr(Struct_8006EE80_Msg2A(unk70)));
            ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_8006EE80_Msg(0, unk20.unk0, unk78, (int)unk74, 0x40, 0)));
            if (unk78 > 1.75) {
                Vec dir = (((Class_800683D4*)g_sim->playerCritter)->mPosition - unk20.unk0).normalized();
                dir = dir * 10.0f + Vec(0.0f, 0.0f, 25.0f);
                ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_8006EE80_Push(unk70, dir, (int)unk74)));
                return;
            }
            return;
        }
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
    : Task(fn_80084FBC(), 5), unk20(*where), unk30(m), unk70(from), unk74(kind), unk78(amount),
      unk7C(flat), unk80(height), unk84(inner), unk8C(fx)
{
}

Class_8006F59C::~Class_8006F59C()
{
}

Class_8006F59C* Class_8006F59C::fn_8006F780(const char* fx, const Struct_8006F56C* where, Class_800683D4* from,
                                            int flat, const Mat& m, float kind, float amount, float height,
                                            float inner)
{
    return new Class_8006F59C(fx, where, m, from, kind, amount, flat, height, inner);
}

void Class_8006F59C::setControls(const float* v)
{
    unk88 = v[0];
}

void Class_8006F59C::fn_8006F8F8(Class_8006F59C* z)
{
    delete z;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
