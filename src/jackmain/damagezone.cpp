#line 2 "c:/ad/jack/src/jackmain/damagezone.cpp"
// The file name is made up (the original's isn't known).
// A hit zone: an effect at a point that hits and knocks back the player when they come close
// enough, once. It is a transform node (the effect's parent) and a timer task. The names are made
// up.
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
    HitMessage(Critter* from, const Vec& point, float knockback, int damage, int damageType, const char* weapon)
        : mType(3), mFrom(from), mPoint(point), mKnockback(knockback), mDamage(damage), mDamageType(damageType), mWeapon(weapon)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ float mKnockback;
    /* 0x18 */ int mDamage;
    /* 0x1C */ int mDamageType;
    /* 0x20 */ const char* mWeapon;  // the attack's name ("arrow", "double_jump_attack"), or 0
};

// A knockback message (type 0x29)
struct KnockbackMessage {
    KnockbackMessage(Critter* from, const Vec& push, int damage)
        : mType(0x29), mFrom(from), mPush(push), mDamage(damage), unk18(push)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPush;
    /* 0x14 */ int mDamage;
    /* 0x18 */ Vec unk18;
};

// A message of type 0x2A
struct SenderMessage {
    SenderMessage(Critter* from)
    {
        mType = 0x2A;
        mFrom = from;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
};


// Runs a task again next frame
static inline void runAgainNextFrame(Task* task)
{
    TaskManager* mgr = task->mManager;
    task->mFrame = mgr->mFrame + 1;
    task->linkBefore(mgr->mFrameLists + (task->mFrame & 63));
}

// 0x8006EC50
void DamageZone::activate()
{
    // NON-MATCHING: register allocation differs near the call to makeTranslation.
    Mat matrix;
    Mat* matrixPtr = &matrix;
    EffectHandle& effect = mEffect;
    makeTranslation(*matrixPtr, mAt.mPosition);
    PSMTX44Concat(mMatrix.mValues, matrixPtr->mValues, matrixPtr->mValues);
    const char* effectName = mEffectName;
    {
        CellId id;
        id.set(mAt.mCell);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        effect.startNamed(effectName, &cells, 3, this, matrixPtr, getMainScheduler(), 7);
    }
    runAgainNextFrame(this);
}

// 0x8006ED9C
void DamageZone::fn_v02(CellList& out)
{
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

// 0x8006EE80
void DamageZone::update()
{
    // NON-MATCHING: 37 of 259 instructions differ (ours has 2 more).
    if (mEffect.isEmpty()) {
        deleteZone(this);
        return;
    }
    Critter* player = (Critter*)g_sim->playerCritter;
    float dist = distanceBetween(player->mPosition, mAt.mPosition);
    if (mRadius > dist - player->getRadius()) {
        if (!mSlabOnly || (mRadius - mEdgeMargin < dist + (float)(((Critter*)g_sim->playerCritter)->getRadius()) &&
                       fabsf(mAt.mPosition.mZ - ((Critter*)g_sim->playerCritter)->mPosition.mZ) < mSlabHalfHeight)) {
        player = (Critter*)g_sim->playerCritter;
        if (player->mAnim != 99 && player->mAnim != 0x57 && !player->mInvulnerable) {
            player->handleMessage(tempPtr(SenderMessage(mOwner)));
            ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(HitMessage(0, mAt.mPosition, mDamage, (int)mHitKind, 0x40, 0)));
            if (mDamage > 1.75) {
                Vec dir = (((Critter*)g_sim->playerCritter)->mPosition - mAt.mPosition).normalized();
                dir = dir * 10.0f + Vec(0.0f, 0.0f, 25.0f);
                ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(KnockbackMessage(mOwner, dir, (int)mHitKind)));
                return;
            }
            return;
        }
        }
    }
    runAgainNextFrame(this);
}

// 0x8006F56C
void DamageZone::setZonePosition(const CellPosition& where)
{
    mAt = where;
}

// 0x8006F594
CellPosition* DamageZone::getZonePosition()
{
    return &mAt;
}

// 0x8006F59C
DamageZone::DamageZone(const char* effectName, const CellPosition* where, const Mat& matrix, Critter* from,
                               float kind, float amount, int flat, float height, float inner)
    : Task(getMainScheduler(), 5), mAt(*where), mMatrix(matrix), mOwner(from), mHitKind(kind), mDamage(amount),
      mSlabOnly(flat), mSlabHalfHeight(height), mEdgeMargin(inner), mEffectName(effectName)
{
}

// 0x8006F700
DamageZone::~DamageZone()
{
}

// 0x8006F780
DamageZone* DamageZone::make(const char* effectName, const CellPosition* where, Critter* from,
                                            int flat, const Mat& matrix, float kind, float amount, float height,
                                            float inner)
{
    return new DamageZone(effectName, where, matrix, from, kind, amount, flat, height, inner);
}

// 0x8006F8EC
void DamageZone::setControls(const float* values)
{
    mRadius = values[0];
}

// 0x8006F8F8
void DamageZone::deleteZone(DamageZone* zone)
{
    delete zone;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
