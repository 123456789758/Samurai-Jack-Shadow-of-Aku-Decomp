#line 2 "c:/ad/jack/src/game/gun.cpp"
// The file name is made up (the original's isn't known).
// A character's gun (game/gun.h). The names are made up; the functions whose purpose is unknown
// keep their address names.
// NON-MATCHING: 1 of 35 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/attachedeffect.h"
#include "elem/twig/restype.h"
#include "jackmain/critter.h"
#include "jackmain/projectile.h"
#include "game/gun.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

TaskManager* getMainScheduler();  // the game's scheduler (jackmain/game.cpp)
int getSpeciesDamage(Species* species);  // its damage (jackmain/species.cpp)

// 0x800E94A4
Gun* Gun::makeGun(const char* name, Critter* critter)
{
    GunType* type = findGunType(name);
    if (type && type->unk58) {
        Gun* gun = type->unk58(type, critter);
        gun->attachModel();
        return gun;
    }
    return 0;
}

// 0x800E9504
Gun::Gun(GunType* type, Critter* critter)
    : Task(getMainScheduler(), 5), mType(type), mOwner(critter), mLobbed(0), mHoming(0), mRefireTimer(getMainScheduler(), 5)
{
}

// 0x800E95C4
void Gun::startProjectile(Projectile* proj)
{
    GunType* type = mType;
    if (type->mFlightTime != 0.0f) {
        proj->launch(type->mAmmo, 1, 0);
    } else {
        if (type->mSpeed != 0.0f) {
            proj->launch(type->mAmmo, 1, (int)(type->mRange / type->mSpeed * 60.0f));
        } else {
            proj->launch(type->mAmmo, 4, (int)(type->mRange * 60.0f));
        }
    }
}

// 0x800E9674
int Gun::restartTimer()
{
    // NON-MATCHING: the original's own copy lays out the else arm first (`if (t.unk20 != 1)`
    // gives that), while the two callers that inline it need this order
    FrameTimer& timer = mRefireTimer;
    int result;
    if (timer.mState == 1) {
        result = 0;
    } else {
        timer.stopTimer();
        timer.startTimer(mType->mRefireDelay * (1.0f / 60.0f));
        result = 1;
    }
    return result;
}

// 0x800E7FA8
Gun::~Gun()
{
}

// 0x800E80A8
void Gun::update()
{
    int done = 1;
    if (mMuzzleEffect.get()) {
        if (mMuzzleEffect->mEffect.isEmpty()) {
            printf("deleting muzzleEffect\n");
            mMuzzleEffect.reset();
        } else {
            done = 0;
        }
    }
    if (mChargeEffect.get()) {
        if (mChargeEffect->mEffect.isEmpty()) {
            printf("deleting chargeEffect\n");
            mChargeEffect.reset();
        } else {
            done = 0;
        }
    }
    if (!done) {
        mFrame = mManager->mFrame + 60;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
}

// 0x800E81F4
void Gun::attachModel()
{
    if (mType) {
        if (!mModel.get()) {
            std::auto_ptr<AttachedEffect> effect(new AttachedEffect);
            mModel = effect;
        }
        mModel->attach(mType->mBody, getOwner(), "m_gun", 5);
    } else {
        if (mModel.get()) {
            mModel->stop();
            delete mModel.release();
        }
    }
}

// 0x800E8328
void Gun::toBarrelBone(int barrel)
{
    if (mType) {
        if (barrel == 0 || barrel == 1) {
            mModel->attach(mType->mBody, getOwner(), "m_gun", 5);
        } else {
            std::string name = "m_gun_";
            if (barrel < 0) {
                return;
            }
            char buf[24];
            sprintf(buf, "%d", barrel);
            name += buf;
            mModel->attach(mType->mBody, getOwner(), name.c_str(), 5);
        }
    }
}

// 0x800E85FC
void Gun::makeProjectile(const Vec* vel, const Vec* accel, int fixed, const CellPosition* at)
{
    printf("fire projectile.\n");
    CellPosition from = mModel->getNodePosition("m_muzzle");
    if (at != 0) {
        from = *at;
    }
    GunType* type = mType;
    ProjectileDesc desc;
    desc.mEffect = type->mAmmo;
    desc.mWallBlast = type->mWallHit;
    desc.mFloorBlast = type->mGroundHit;
    desc.mTargetHitEffect = type->mTargetHit;
    desc.mExplosion = type->mDeflectHit;
    desc.mKnockDown = type->mUnblockable;
    desc.mKind = type->mNature;
    desc.mTellsPlayer = type->mStun;
    if (0 < type->mDamage) {
        desc.mDamage = type->mDamage;
    } else {
        desc.mDamage = getSpeciesDamage(getOwner()->mSpecies);
    }
    desc.mForce = mType->mKnockback;
    Projectile* proj = fireProjectile(&desc, getOwner(), &from, vel, accel, fixed, mType->mRadius);
    if (mHoming) {
        proj->homeIn((Critter*)g_sim->playerCritter);
    }
    startProjectile(proj);
}

static inline Vec rotatedBy(const Quat& rot, const Vec& vec)  // rotates v
{
    Vec result;
    rot.rotate(vec, result);
    return result;
}

// 0x800E8828
void Gun::playMuzzleEffect()
{
    if (!mMuzzleEffect.get()) {
        std::auto_ptr<AttachedEffect> effect(new AttachedEffect);
        mMuzzleEffect = effect;
    }
    mMuzzleEffect->attach(mType->mMuzzle, mModel.get(), "m_muzzle", 5);
}

// 0x800E88F0
void Gun::windUp()
{
    if (!mChargeEffect.get()) {
        std::auto_ptr<AttachedEffect> effect(new AttachedEffect);
        mChargeEffect = effect;
    }
    mChargeEffect->attach(mType->mCharge, mModel.get(), "m_muzzle", 5);
}

// 0x800E89B8
void Gun::fire()
{
    if (restartTimer()) {
        playMuzzleEffect();
        Vec vel = mLobbed ? Vec(0.0f, 0.0f, -50.0f) : Vec(0.0f, 0.0f, 0.0f);
        float scale = fastSqrt(mType->mSpeed * mType->mSpeed - mElevation * mElevation);
        Vec delta = rotatedBy(getOwner()->getRotation(), Vec(0.0f, scale, mElevation));
        makeProjectile(&mProjectileVelocity, &vel, 0, 0);
        if (!isScheduled()) {
            mFrame = mManager->mFrame + 60;
            linkBefore(&mManager->mFrameLists[mFrame & 63]);
        }
    }
}

// 0x800E8BBC
void Gun::fireFrom(const CellPosition* at)
{
    if (restartTimer()) {
        playMuzzleEffect();
        Vec vel = mLobbed ? Vec(0.0f, 0.0f, -50.0f) : Vec(0.0f, 0.0f, 0.0f);
        float scale = fastSqrt(mType->mSpeed * mType->mSpeed - mElevation * mElevation);
        Vec delta = rotatedBy(getOwner()->getRotation(), Vec(0.0f, scale, mElevation));
        makeProjectile(&mProjectileVelocity, &vel, 0, at);
        if (!isScheduled()) {
            mFrame = mManager->mFrame + 60;
            linkBefore(&mManager->mFrameLists[mFrame & 63]);
        }
    }
}

// 0x800E8DC4
void Gun::fireFixed()
{
    Vec vel = mType->mFlightTime != 0.0f ? Vec(0.0f, 0.0f, -25.0f) : Vec(0.0f, 0.0f, 0.0f);
    Vec from(0.0f, 0.0f, 1.0f);
    makeProjectile(&from, &vel, 1, 0);
    if (!isScheduled()) {
        mFrame = mManager->mFrame + 60;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
}

// 0x800E9700
Gun* newGun(GunType* type, Critter* critter)
{
    return new Gun(type, critter);
}

// Registers a gun type's factory
struct GunTypeRegistration {
    GunTypeRegistration(const char* name, Gun* (*fn)(GunType* p, Critter* c))
    {
        registerGunFactory(name, fn);
    }
};

static GunTypeRegistration lbl_800E9940_reg("default", newGun);

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
