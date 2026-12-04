#line 2 "c:/ad/jack/src/jackmain/projectile.cpp"
// The file name is made up (the original's isn't known).
// Projectiles (shuriken, arrows, the enemies' shots): a transform node that carries the effect and
// a task that moves it, homes in on a target, and hits characters or walls. The names are made up.
// NON-MATCHING: 5 of 37 functions still differ (each has a note). Also, fn_v02 and wallBlast come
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
unsigned long findThingsInSphere(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
TaskManager* getMainScheduler();  // the game's scheduler (jackmain/game.cpp)

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// The sword (jackmain/sword.cpp; only the field this file reads)
class Sword {
public:
    /* 0x00 */ char unk0[0x50];  // its bases (EffectHost, Task) and first fields
    /* 0x50 */ int mElement;
};
extern Sword* g_sword;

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
    /* 0x18 */ int mDamage;  // damage
    /* 0x1C */ int mDamageType;
    /* 0x20 */ const char* mWeapon;  // the attack's name ("arrow", "double_jump_attack"), or 0
};

// A message with only a type and a sender (0x2A: knocked down)
struct SenderMessage {
    SenderMessage(int type, Critter* from)
    {
        mType = type;
        mFrom = from;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
};

// 0x800C2FE0
Projectile* fireProjectile(const ProjectileDesc* desc, Critter* owner,
                            const CellPosition* at, const Vec* vel, const Vec* accel, int fixed, float radius)
{
    return new Projectile(desc, owner, at, vel, accel, fixed, radius);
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
                               const CellPosition* at, const Vec* vel, const Vec* accel, int fixed, float radius)
    : Task(getMainScheduler(), 5), mDesc(*desc), mShooter(owner), mAt(*at), mVelocity(*vel), mAcceleration(*accel), mHoming(0)
{
    mFixed = fixed;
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

// 0x800C1644
void Projectile::launch(const char* effect, unsigned long flags, int frames)
{
    // NON-MATCHING: the list's storage address is computed into r30 directly in the original
    // (ours copies it from r11 after the constructor's store)
    mTimesOut = frames != 0;
    if (frames) {
        mTimeLeft = frames * (1.0f / 60.0f);
    }
    Mat matrix;
    makeMatrix(matrix);
    {
        EffectHandle* handle = getEffect();
        CellId id;
        CellList cells;
        id.set(mAt.mCell);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        handle->startNamed(effect, &cells, flags, this, &matrix, getMainScheduler(), 5);
    }
    scheduleNextFrame(this);
}

// 0x800C17CC
int Projectile::findTarget(float radius)
{
    // NON-MATCHING: an if/else is laid out the other way round; 35 of 132 instructions differ (ours
    // has 12 fewer), starting before the call to __14Class_80191A44Ul.
    BoxTreeLeafVector found(0);
    int count = findThingsInSphere((BoxTree*)g_sim->things, mAt.mPosition, radius, found);
    if (count) {
        for (int i = 0; i < count; i++) {
            Critter* critter = (Critter*)found[i];
            if (critter->asCritter() && critter != mShooter.operator->()) {
                mHoming = 1;
                mHomingTarget = critter;
                mTargetPoint = critter->mPosition;
                return 1;
            }
        }
    }
    mHoming = 0;
    return 0;
}

static inline Vec rotateByQuat(const Quat& rot, const Vec& vec)  // rotates v
{
    Vec result;
    rot.rotate(vec, result);
    return result;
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
    normal = rotateByQuat(rot, delta);
    scaleToLength(normal, 1.0f);
    mVelocity += normal;
    scaleToLength(mVelocity, speed);
}

static inline float clampValue(float value, float low, float high)  // clamp
{
    return value > low ? (value < high ? value : high) : low;
}

// A camera shake (message 0x17)
struct ShakeMessage {
    ShakeMessage(float amount)
    {
        mType = 0x17;
        mArg = 0;
        mFrames = 0x3C;
        mAmount = amount;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ int mArg;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float mAmount;
};

// What a hit tells something that isn't a character
struct TouchMessage {
    TouchMessage(int type, Thing* from, const Vec& at) : mType(type), mFrom(from), mPoint(at) {}

    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ Vec mPoint;
};

// Sword element (message 0x21)
struct ElementMessage {
    ElementMessage(int type, int arg, int element) : mType(type), mArg(arg), mElement(element) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int mArg;
    /* 0x08 */ int mElement;
};

// 0x800C1C2C
int Projectile::onHit(SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 185 of 575 instructions differ
    // (ours has 8 fewer), starting before the call to CameraStack::top.
    Thing* thing = hit->mThing;
    if (mShake > 0.0f) {
        float distSq;
        {
            Thing* cam = (Thing*)g_sim->cameraStack->top();
            Vec toCamera = cam->getCenter() - mAt.mPosition;
            float lengthSq = dotProduct(toCamera, toCamera);
            distSq = clampValue(lengthSq, 0.0f, 625.0f);
        }
        float shake = 1.0f - distSq / 625.0f;
        Thing* cam2 = (Thing*)g_sim->cameraStack->top();
        cam2->handleMessage(tempPtr(ShakeMessage(shake * mShake)));
    }
    Critter* critter = (Critter*)thing->asCritter();
    if (critter) {
        if (critter == mShooter.operator->()) {
            return 0;
        }
        float damage = mDesc.mDamage;
        if (critter->mFlags & 0x1000000) {
            if (mDesc.mKnockDown) {
                ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(SenderMessage(0x2A, mShooter.operator->())));
            }
            bool back = false;
            if (((Critter*)g_sim->playerCritter)->isBlocking()) {
                mVelocity = -mVelocity + Vec(randomFloat(-1.0f, 1.0f), randomFloat(-1.0f, 1.0f), randomFloat(-1.0f, 1.0f));
                float factor = 10.0f;
                if (mShooter.operator->()) {
                    factor = mShooter->mDeflectionMultiplier;
                }
                mDesc.mDamage = (int)(mDesc.mDamage * factor);
                mShooter.attach((Critter*)g_sim->playerCritter);
                back = true;
            } else {
                playHitEffect();
            }
            HitMessage msg(mShooter.operator->(), hit->mPoint, mDesc.mForce, (int)damage, 0x20, 0);
            ((Critter*)g_sim->playerCritter)->handleMessage(&msg);
            if (mDesc.mTellsPlayer) {
                ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(SenderMessage(0x2B, 0)));
            }
            if (back) {
                return 0;
            }
        } else if (!critter->mSpecies->mFriendly) {
            if (critter->mSpecies->mCanDeflect && critter->isBlocking()) {
                mVelocity = -mVelocity * 0.25f + Vec(randomFloat(-50.0f, 50.0f), randomFloat(-50.0f, 50.0f), randomFloat(-50.0f, 50.0f));
                mShooter = critter;
                HitMessage msg(mShooter.operator->(), hit->mPoint, mDesc.mForce, 0, 0x20, 0);
                critter->handleMessage(&msg);
                return 0;
            }
            playHitEffect();
            if (mDesc.mKind) {
                if (strcmp(mDesc.mKind, "star") && strcmp(mDesc.mKind, "arrow")) {
                    ((Critter*)g_sim->playerCritter)
                        ->handleMessage(tempPtr(ElementMessage(0x21, 0, g_sword->mElement)));
                }
                HitMessage msg(mShooter.operator->(), hit->mPoint, mDesc.mForce, (int)damage,
                                      g_sword->mElement + 0x20, mDesc.mKind);
                critter->handleMessage(&msg);
            } else {
                HitMessage msg(mShooter.operator->(), hit->mPoint, mDesc.mForce, (int)damage, 0x20, 0);
                critter->handleMessage(&msg);
            }
        }
    } else {
        if (hit->mThing->asCritter() || mHitsAll) {
            hit->mThing->handleMessage(tempPtr(TouchMessage(3, hit->mThing, hit->mPoint)));
        }
        if (hit->mNormal.mZ <= 0.8f) {
            wallBlast(hit->mNormal);
        } else {
            floorBlast();
        }
    }
    if (!mFixed) {
        destroy();
    }
    return 1;
}

// 0x800C2528
void Projectile::wallBlast(const Vec& normal)
{
    // NON-MATCHING: 30 of 62 instructions differ, starting before the call to __14Class_800FE1A0.
    EffectHandle effect;
    Mat matrix;
    PSMTX44Identity(matrix.mValues);
    if (normal.mX == 0.0f && normal.mY == 0.0f && normal.mZ == 0.0f) {
        makeMatrix(matrix);
    } else {
        rotationFromDirection(normal, 0.0f).toRotation(matrix);
    }
    if (mDesc.mWallBlast) {
        DamageZone::make(mDesc.mWallBlast, &mAt, mShooter.operator->(), 0, matrix, mDesc.mDamage, mDesc.mForce, 1.0f, 1.0f)->activate();
    }
}

// 0x800C2620
void Projectile::playHitEffect()
{
    EffectHandle effect;
    Mat matrix;
    makeMatrix(matrix);
    const char* effectName = mDesc.mTargetHitEffect;
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    effect.startNamed(effectName, &cells, 3, 0, &matrix, getMainScheduler(), 5);
}

// 0x800C2730
void Projectile::explode()
{
    EffectHandle effect;
    Mat matrix;
    makeMatrix(matrix);
    const char* effectName = mDesc.mExplosion;
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    effect.startNamed(effectName, &cells, 3, 0, &matrix, getMainScheduler(), 5);
}

// 0x800C2840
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
    int hitSomething;
    if (!mFixed) {
        hitSomething = sweepTree((BoxTree*)g_sim->things, mShooter.operator->(), mAt.mPosition, to, 0.0f, mRadius, mRadius, 0x10, &hit);
        mAt.mPosition = to;
        moveEffect();
    } else {
        hitSomething = sweepTree((BoxTree*)g_sim->things, mShooter.operator->(), mAt.mPosition, to, 0.0f, 2.0f, 2.0f, 0x10, &hit);
    }
    if (hitSomething) {
        mAt.mPosition = hit.mPoint;
        if (onHit(&hit)) {
            return;
        }
    }
    scheduleNextFrame(this);
}

// 0x800C317C
void Projectile::timedOut()
{
    printf("Timed out.\n");
    wallBlast(Vec(0.0f, 0.0f, 0.0f));
    destroy();
}

// 0x800C31E0
void Projectile::floorBlast()
{
    EffectHandle effect;
    Mat matrix;
    makeTranslation(matrix, mAt.mPosition);
    if (mDesc.mFloorBlast) {
        DamageZone::make(mDesc.mFloorBlast, &mAt, mShooter.operator->(), 0, g_identity, mDesc.mDamage, mDesc.mForce, 1.0f, 1.0f)->activate();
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
