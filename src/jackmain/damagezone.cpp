#line 2 "c:/ad/jack/src/jackmain/damagezone.cpp"
// The file name is made up (the original's isn't known).
// A hit zone: an effect at a point that hits and knocks back the player when they come close
// enough, once. It is a transform node (the effect's parent) and a timer task. The names are made
// up, and the unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/damagezone.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

void makeTranslation(Mat& m, const Vec& p);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
TaskManager* getMainScheduler();

int lbl_803BE688 = 0;
int lbl_803BE68C = 0;
int lbl_803BE690 = 0;
int lbl_803BE694 = 0;
int lbl_803BE698 = 0;
int lbl_803BE69C = 0;


// A hit message (type 3)
struct HitMessage {
    HitMessage(Critter* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), mDamage(amount), unk18(kind), unk1C(a), unk20(b)
    {
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
    /* 0x14 */ float mDamage;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

// A knockback message (type 0x29)
struct KnockbackMessage {
    KnockbackMessage(Critter* from, const Vec& v, int damage)
        : unk0(0x29), unk4(from), unk8(v), unk14(damage), unk18(v)
    {
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
    /* 0x14 */ int unk14;
    /* 0x18 */ Vec unk18;
};

// A message of type 0x2A
struct SenderMessage {
    SenderMessage(Critter* from)
    {
        unk0 = 0x2A;
        unk4 = from;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
};


// Runs a task again next frame
static inline void fn_8006EC50_inline(Task* t)
{
    TaskManager* mgr = t->mManager;
    t->mFrame = mgr->mFrame + 1;
    t->linkBefore(mgr->mFrameLists + (t->mFrame & 63));
}

void DamageZone::fn_8006EC50()
{
    // NON-MATCHING: register allocation differs near the call to makeTranslation.
    Mat m;
    Mat* pm = &m;
    EffectHandle& n = unk90;
    makeTranslation(*pm, unk20.mPosition);
    PSMTX44Concat(unk30.mValues, pm->mValues, pm->mValues);
    const char* fx = mEffectName;
    {
        CellId id;
        id.set(unk20.mCell);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        n.fn_800FE22C(fx, &cells, 3, this, pm, getMainScheduler(), 7);
    }
    fn_8006EC50_inline(this);
}

// 0x8006ED9C
void DamageZone::fn_v02(CellList& out)
{
    CellId id;
    id.set(unk20.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

void DamageZone::update()
{
    // NON-MATCHING: 37 of 259 instructions differ (ours has 2 more).
    if (unk90.isEmpty()) {
        deleteZone(this);
        return;
    }
    Critter* p = (Critter*)g_sim->playerCritter;
    float d = fn_vecops_inline3(p->mPosition, unk20.mPosition);
    if (mRadius > d - p->getRadius()) {
        if (!mSlabOnly || (mRadius - mEdgeMargin < d + (float)(((Critter*)g_sim->playerCritter)->getRadius()) &&
                       fabsf(unk20.mPosition.mZ - ((Critter*)g_sim->playerCritter)->mPosition.mZ) < mSlabHalfHeight)) {
        p = (Critter*)g_sim->playerCritter;
        if (p->mAnim != 99 && p->mAnim != 0x57 && !p->unk1B8) {
            p->handleMessage(tempPtr(SenderMessage(mOwner)));
            ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(HitMessage(0, unk20.mPosition, mDamage, (int)mHitKind, 0x40, 0)));
            if (mDamage > 1.75) {
                Vec dir = (((Critter*)g_sim->playerCritter)->mPosition - unk20.mPosition).normalized();
                dir = dir * 10.0f + Vec(0.0f, 0.0f, 25.0f);
                ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(KnockbackMessage(mOwner, dir, (int)mHitKind)));
                return;
            }
            return;
        }
        }
    }
    fn_8006EC50_inline(this);
}

// 0x8006F56C
void DamageZone::setZonePosition(const CellPosition& where)
{
    unk20 = where;
}

// 0x8006F594
CellPosition* DamageZone::getZonePosition()
{
    return &unk20;
}

// 0x8006F59C
DamageZone::DamageZone(const char* fx, const CellPosition* where, const Mat& matrix, Critter* from,
                               float kind, float amount, int flat, float height, float inner)
    : Task(getMainScheduler(), 5), unk20(*where), unk30(matrix), mOwner(from), mHitKind(kind), mDamage(amount),
      mSlabOnly(flat), mSlabHalfHeight(height), mEdgeMargin(inner), mEffectName(fx)
{
}

// 0x8006F700
DamageZone::~DamageZone()
{
}

DamageZone* DamageZone::fn_8006F780(const char* fx, const CellPosition* where, Critter* from,
                                            int flat, const Mat& m, float kind, float amount, float height,
                                            float inner)
{
    return new DamageZone(fx, where, m, from, kind, amount, flat, height, inner);
}

// 0x8006F8EC
void DamageZone::setControls(const float* values)
{
    mRadius = values[0];
}

// 0x8006F8F8
void DamageZone::deleteZone(DamageZone* z)
{
    delete z;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
