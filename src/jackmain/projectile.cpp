#line 2 "c:/ad/jack/src/jackmain/projectile.cpp"
// The file name is made up (the original's isn't known).
// Projectiles (shuriken, arrows, the enemies' shots): a transform node that carries the effect and
// a task that moves it, homes in on a target, and hits characters or walls. The names are made up,
// and the unmatched functions keep their address names.
// NON-MATCHING: 5 of 37 functions still differ (each has a note). Also, fn_v02 and fn_800C2528 come
// out deferred, so the timeout inlines the latter.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdio.h>
#include "elem/bent/boxtree.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/sweep.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/damagezone.h"
#include "jackmain/projectile.h"
#include "jackmain/vecops.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Identity(float m[4][4]);
void makeTranslation(Mat& m, const Vec& t);  // elem/bent/vecmath.cpp
Quat rotationFromDirection(const Vec& dir, float roll);
float randomFloat(float lo, float hi);
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
TaskManager* getMainScheduler();  // the game's scheduler (jackmain/game.cpp)

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

class Sword;
extern Sword* g_sword;  // its element is at 0x50

// A hit message (type 3)
struct HitMessage {
    HitMessage(Critter* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), unk14(amount), unk18(kind), unk1C(a), unk20(b)
    {
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
    /* 0x14 */ float unk14;
    /* 0x18 */ int unk18;  // damage
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

// A message with only a type and a sender (0x2A: knocked down)
struct SenderMessage {
    SenderMessage(int type, Critter* from)
    {
        unk0 = type;
        unk4 = from;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
};

// 0x800C2FE0
Projectile* fireProjectile(const ProjectileDesc* desc, Critter* owner,
                            const CellPosition* at, const Vec* vel, const Vec* from, int valueB, float radius)
{
    return new Projectile(desc, owner, at, vel, from, valueB, radius);
}

// 0x800C3050
void Projectile::stopEffect()
{
    mEffect.stop(1);
    mDone = 1;
}

// 0x800C308C
int Projectile::homeIn(Critter* critter)
{
    if (!critter->asCritter()) {
        mHoming = 0;
        return 0;
    }
    mHoming = 1;
    mHomingTarget = critter;
    const Vec* pos = &critter->mPosition;
    mTargetPoint = *pos;
    return 1;
}

// 0x800C1388
Projectile::Projectile(const ProjectileDesc* desc, Critter* owner,
                               const CellPosition* at, const Vec* vel, const Vec* from, int valueB, float radius)
    : Task(getMainScheduler(), 5), unk20(*desc), mShooter(owner), mAt(*at), mVelocity(*vel), mAcceleration(*from), mHoming(0)
{
    unkAC = valueB;
    mTimesOut = 0;
    mRadius = radius;
    mTimeLeft = 0.0f;
    mShake = 0.0f;
    mDone = 0;
    mHitsAll = 0;
}

// 0x800C1560
void Projectile::fn_v02(CellList& out)
{
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

void Projectile::fn_800C1644(const char* fx, unsigned long flags, int frames)
{
    // NON-MATCHING: the list's storage address is computed into r30 directly in the original
    // (ours copies it from r11 after the constructor's store)
    mTimesOut = frames != 0;
    if (frames) {
        mTimeLeft = frames * (1.0f / 60.0f);
    }
    Mat m;
    makeMatrix(m);
    {
        EffectHandle* e = getEffect();
        CellId id;
        CellList cells;
        id.set(mAt.mCell);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        e->fn_800FE22C(fx, &cells, flags, this, &m, getMainScheduler(), 5);
    }
    scheduleNextFrame(this);
}

int Projectile::fn_800C17CC(float r)
{
    // NON-MATCHING: an if/else is laid out the other way round; 35 of 132 instructions differ (ours
    // has 12 fewer), starting before the call to __14Class_80191A44Ul.
    BoxTreeLeafVector found(0);
    int n = fn_8014949C((BoxTree*)g_sim->things, mAt.mPosition, r, found);
    if (n) {
        for (int i = 0; i < n; i++) {
            Critter* c = (Critter*)found[i];
            if (c->asCritter() && c != mShooter.operator->()) {
                mHoming = 1;
                mHomingTarget = c;
                mTargetPoint = c->mPosition;
                return 1;
            }
        }
    }
    mHoming = 0;
    return 0;
}

static inline Vec fn_800C19DC_inline(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

// 0x800C19DC
void Projectile::turnToTarget()
{
    Vec delta(0.0f, 0.0f, 0.0f);
    if (mHomingTarget->mFlags & 4) {
        mHoming = 0;
        return;
    }
    float speed = fastSqrt(mVelocity.lengthSquared());
    delta = mTargetPoint - mAt.mPosition;
    Vec normal;
    Quat rot = (const Quat&)delta;
    normal = fn_800C19DC_inline(rot, delta);
    fn_vecops_inline2(normal, 1.0f);
    mVelocity += normal;
    fn_vecops_inline2(mVelocity, speed);
}

static inline float fn_800C1C2C_inline(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// A camera shake (message 0x17)
struct ShakeMessage {
    ShakeMessage(float s)
    {
        unk0 = 0x17;
        unk4 = 0;
        mFrames = 0x3C;
        unkC = s;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float unkC;
};

// What a hit tells something that isn't a character
struct TouchMessage {
    TouchMessage(int type, Thing* by, const Vec& at) : unk0(type), unk4(by), unk8(at) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ Thing* unk4;
    /* 0x08 */ Vec unk8;
};

// Sword element (message 0x21)
struct ElementMessage {
    ElementMessage(int type, int a, int element) : unk0(type), unk4(a), unk8(element) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

int Projectile::fn_800C1C2C(SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 185 of 575 instructions differ
    // (ours has 8 fewer), starting before the call to CameraStack::top.
    Thing* thing = hit->mThing;
    if (mShake > 0.0f) {
        float t;
        {
            Thing* cam = (Thing*)g_sim->cameraStack->top();
            Vec d = cam->getCenter() - mAt.mPosition;
            float l = fn_vecops_inline(d, d);
            t = fn_800C1C2C_inline(l, 0.0f, 625.0f);
        }
        float s = 1.0f - t / 625.0f;
        Thing* cam2 = (Thing*)g_sim->cameraStack->top();
        cam2->handleMessage(tempPtr(ShakeMessage(s * mShake)));
    }
    Critter* c = (Critter*)thing->asCritter();
    if (c) {
        if (c == mShooter.operator->()) {
            return 0;
        }
        float damage = unk20.mDamage;
        if (c->mFlags & 0x1000000) {
            if (unk20.mKnockDown) {
                ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(SenderMessage(0x2A, mShooter.operator->())));
            }
            bool back = false;
            if (((Critter*)g_sim->playerCritter)->fn_8006B860()) {
                mVelocity = -mVelocity + Vec(randomFloat(-1.0f, 1.0f), randomFloat(-1.0f, 1.0f), randomFloat(-1.0f, 1.0f));
                float f = 10.0f;
                if (mShooter.operator->()) {
                    f = mShooter->unk264;
                }
                unk20.mDamage = (int)(unk20.mDamage * f);
                mShooter.attach((Critter*)g_sim->playerCritter);
                back = true;
            } else {
                playHitEffect();
            }
            HitMessage m(mShooter.operator->(), hit->mPoint, unk20.mForce, (int)damage, 0x20, 0);
            ((Critter*)g_sim->playerCritter)->handleMessage(&m);
            if (unk20.mTellsPlayer) {
                ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(SenderMessage(0x2B, 0)));
            }
            if (back) {
                return 0;
            }
        } else if (!c->mSpecies->mFriendly) {
            if (c->mSpecies->mCanDeflect && c->fn_8006B860()) {
                mVelocity = -mVelocity * 0.25f + Vec(randomFloat(-50.0f, 50.0f), randomFloat(-50.0f, 50.0f), randomFloat(-50.0f, 50.0f));
                mShooter = c;
                HitMessage m(mShooter.operator->(), hit->mPoint, unk20.mForce, 0, 0x20, 0);
                c->handleMessage(&m);
                return 0;
            }
            playHitEffect();
            if (unk20.mKind) {
                if (strcmp(unk20.mKind, "star") && strcmp(unk20.mKind, "arrow")) {
                    ((Critter*)g_sim->playerCritter)
                        ->handleMessage(tempPtr(ElementMessage(0x21, 0, *(int*)((char*)g_sword + 0x50))));
                }
                HitMessage m(mShooter.operator->(), hit->mPoint, unk20.mForce, (int)damage,
                                      *(int*)((char*)g_sword + 0x50) + 0x20, (int)unk20.mKind);
                c->handleMessage(&m);
            } else {
                HitMessage m(mShooter.operator->(), hit->mPoint, unk20.mForce, (int)damage, 0x20, 0);
                c->handleMessage(&m);
            }
        }
    } else {
        if (hit->mThing->asCritter() || mHitsAll) {
            hit->mThing->handleMessage(tempPtr(TouchMessage(3, hit->mThing, hit->mPoint)));
        }
        if (hit->mNormal.mZ <= 0.8f) {
            fn_800C2528(hit->mNormal);
        } else {
            floorBlast();
        }
    }
    if (!unkAC) {
        destroy();
    }
    return 1;
}

void Projectile::fn_800C2528(const Vec& n)
{
    // NON-MATCHING: 30 of 62 instructions differ, starting before the call to __14Class_800FE1A0.
    EffectHandle e;
    Mat m;
    PSMTX44Identity(m.mValues);
    if (n.mX == 0.0f && n.mY == 0.0f && n.mZ == 0.0f) {
        makeMatrix(m);
    } else {
        rotationFromDirection(n, 0.0f).toRotation(m);
    }
    if (unk20.mWallBlast) {
        DamageZone::fn_8006F780(unk20.mWallBlast, &mAt, mShooter.operator->(), 0, m, unk20.mDamage, unk20.mForce, 1.0f, 1.0f)->fn_8006EC50();
    }
}

// 0x800C2620
void Projectile::playHitEffect()
{
    EffectHandle effect;
    Mat matrix;
    makeMatrix(matrix);
    const char* fx = unk20.mTargetHitEffect;
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    effect.fn_800FE22C(fx, &cells, 3, 0, &matrix, getMainScheduler(), 5);
}

// 0x800C2730
void Projectile::fn_800C2730()
{
    EffectHandle effect;
    Mat matrix;
    makeMatrix(matrix);
    const char* fx = unk20.unk10;
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    effect.fn_800FE22C(fx, &cells, 3, 0, &matrix, getMainScheduler(), 5);
}

void Projectile::update()
{
    // NON-MATCHING: 25 of 186 instructions differ (ours has 6 fewer), starting before the call to
    // Projectile::turnToTarget.
    if (mEffect.isEmpty()) {
        mDone = 1;
        return;
    }
    if (mDone) {
        return;
    }
    if (mTimesOut) {
        mTimeLeft -= getManager()->mScaledFrameTime;
        if (mTimeLeft < 0.0f) {
            timedOut();
            return;
        }
    }
    if (mHoming) {
        turnToTarget();
    }
    mVelocity += mAcceleration * getManager()->mScaledFrameTime;
    Vec to = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
    SweepHit hit;
    int r;
    if (!unkAC) {
        r = fn_80149624((BoxTree*)g_sim->things, mShooter.operator->(), mAt.mPosition, to, 0.0f, mRadius, mRadius, 0x10, &hit);
        mAt.mPosition = to;
        moveEffect();
    } else {
        r = fn_80149624((BoxTree*)g_sim->things, mShooter.operator->(), mAt.mPosition, to, 0.0f, 2.0f, 2.0f, 0x10, &hit);
    }
    if (r) {
        mAt.mPosition = hit.mPoint;
        if (fn_800C1C2C(&hit)) {
            return;
        }
    }
    scheduleNextFrame(this);
}

// 0x800C317C
void Projectile::timedOut()
{
    printf("Timed out.\n");
    fn_800C2528(Vec(0.0f, 0.0f, 0.0f));
    destroy();
}

// 0x800C31E0
void Projectile::floorBlast()
{
    EffectHandle effect;
    Mat matrix;
    makeTranslation(matrix, mAt.mPosition);
    if (unk20.mFloorBlast) {
        DamageZone::fn_8006F780(unk20.mFloorBlast, &mAt, mShooter.operator->(), 0, g_identity, unk20.mDamage, unk20.mForce, 1.0f, 1.0f)->fn_8006EC50();
    }
}

// 0x800C3278
void Projectile::makeMatrix(Mat& matrix)
{
    makeTranslation(matrix, mAt.mPosition);
    if (mVelocity != Vec(0.0f, 0.0f, 0.0f)) {
        rotationFromDirection(mVelocity, 0.0f).toRotation(matrix);
    }
}

// 0x800C3328
void Projectile::moveEffect()
{
    Mat matrix;
    makeMatrix(matrix);
    mEffect.setMatrix(matrix);
}

// 0x800C33D8
void Projectile::destroy()
{
    delete this;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BECE4 = 0;
int lbl_803BECE8 = 0;
int lbl_803BECEC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
