#line 2 "c:/ad/jack/src/jackmain/movement.cpp"
// The file name is made up (the original's isn't known).
// A character's movement controller: it moves the character through the mover (the collision solve
// in jackmain/mover.cpp), snaps it to the ground, rides what it stands on (turning with it
// when that object moves) and picks animation variants. The class is abstract (its task has no
// update); the controllers of the player and the enemies derive from it. The names are made up; the
// functions whose purpose is unknown keep their address names.
#include "elem/macros.h"
#include <new>
#include "elem/thing.h"
#include "elem/weakref.h"
#include "elem/bent/boxtree.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/angles.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/movement.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

int randomInt(int lo, int hi);  // random in [lo, hi)
unsigned long getFlags(void* a);

// 0x80004D5C
MovementController::MovementController()
    : mGround(0), mGroundLocal(0.0f, 0.0f, 0.0f), mGroundPoint(0.0f, 0.0f, 0.0f), mGroundRotation(0.0f, 0.0f, 0.0f, 1.0f),
      mGroundNormal(0.0f, 0.0f, 1.0f), mFloating(0), mStartFrame(0)
{
}

// 0x80004E38
void MovementController::snapToGround()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 200 instructions differ
    // (ours has 6 fewer), starting before the call to sweepTree.
    Critter* critter = mCritter;
    Vec from = critter->mPosition + Vec(0.0f, 0.0f, 2.0f);
    Vec to = from - Vec(0.0f, 0.0f, 10.0f);
    Species* species = critter->mSpecies;
    float radius = critter->getRadius();
    SweepHit hit;
    if (sweepTree((BoxTree*)g_sim->things, critter, from, to, 0.0f, radius, radius * species->mCollisionAspectRatio, 0x2010, &hit)) {
        mGround = hit.mThing;
        mGroundPoint = hit.mPoint;
        mGroundLocal = mGround.get()->worldToLocal(mGroundPoint);
        mGroundNormal = hit.mNormal;
        Vec pos = from + (to - from) * hit.mTime;
        critter->moveTo(0.0f, pos, mCritter->getRotation());
    }
}

// A character's position, by value (as in playercontroller.cpp)
static inline Vec positionOf(const Critter* critter)
{
    return critter->mPosition;
}

// 0x80005158
void MovementController::ride(const Quat& rot)
{
    Critter* critter = mCritter;
    bool moved = false;
    if (mGround.get() && (mGround.get()->mFlags & 0x20000000)) {
        float height = critter->getRadius() * critter->mSpecies->mCollisionAspectRatio;
        Vec pos = mGround.get()->localToWorld(mGroundLocal);
        if (pos != mGroundPoint) {
            mGroundPoint = pos;
            critter->moveTo(0.0f, mGroundPoint + Vec(0.0f, 0.0f, height), rot);
            moved = true;
        }
    }
    if (!moved) {
        critter->moveTo(0.0f, positionOf(mCritter), rot);
    }
}

// 0x80005318
void MovementController::fall(const Quat& rot)
{
    if (mCritter->mSpecies->mRunSpeed == 0.0f && mGround.get()) {
        ride(rot);
        return;
    }
    if (mFloating) {
        CritterController::mVelocity.set(0.0f, 0.0f, 0.0f);
        mCritter->moveToBone(0.0f, mCritter->mPosition, 0, mCritter->mPosition, rot);
    } else {
        Vec vel(0.0f, 0.0f, 0.0f);
        CritterController::mVelocity.mZ -= 50.0f;
        moveCritter(mManager->mScaledFrameTime, rot, vel, 1, 1);
    }
}

// 0x80005404
int MovementController::moveCritter(float timeStep, const Quat& rot, const Vec& push, int smooth, int extraThings)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 161 of 334 instructions differ (ours has 4 fewer), starting before the call
    // to __15Struct_80099B2C.
    Critter* critter = mCritter;
    float radius = critter->getRadius();
    float height = radius * critter->mSpecies->mCollisionAspectRatio;
    MoverState mover;
    mover.mRadius = radius;
    mover.mHeight = height;
    mover.mThing = mCritter;
    mover.mVelocity = CritterController::mVelocity;
    mover.mPosition = mCritter->mPosition;
    mover.mPush = push;
    mover.mTime = timeStep;
    mover.mGripSlopes = 0;
    mover.mGround = mGround.get();
    mover.mGroundPoint = mGroundPoint;
    mover.mGroundLocal = mGroundLocal;
    mover.unk34 = extraThings;
    Vec start = mover.mPosition;
    mover.simulate();
    Quat newRot = rot;
    if (mover.mGround) {
        if (mover.mGround->mFlags & 0x20000000) {
            if (mGround.get() == mover.mGround) {
                Quat groundRot = mGround.get()->getRotation();
                Quat delta = groundRot * mGroundRotation.inverse() * newRot;
                float norm = fastRsqrt(delta.lengthSquared());
                if (delta.mW < 0.0f) {
                    norm = -norm;
                }
                newRot.set(delta.mX * norm, delta.mY * norm, delta.mZ * norm, delta.mW * norm);
            }
            mGroundRotation = mover.mGround->getRotation();
        } else {
            mGroundRotation = mover.mGround->getRotation();
        }
    }
    CritterController::mVelocity = mover.mNewVelocity;
    mGround = mover.mGround;
    mGroundLocal = mover.mGroundLocal;
    mGroundPoint = mover.mGroundPoint;
    mGroundNormal = mover.mHits.mNormal;
    mSurface = mover.mGroundSurface;
    if (!smooth) {
        timeStep = 0.0f;
    }
    critter->moveTo(timeStep, mover.mNewPosition, newRot);
    if (mGround.get()) {
        mGround.get()->handleMessage(tempPtr(ContactMessage(mCritter, mGroundPoint, &mSurface)));
    }
    return mover.mTouched ^ 1;
}

// 0x8000593C
void MovementController::setUpMover(float timeStep, float gravity, MoverState* mover, const Vec& pos, const Vec& push)
{
    // NON-MATCHING: largely different code; the original's stack frame is 0x30 bytes larger; the
    // original copies a struct field by field where ours copies words; 90 of 87 instructions differ
    // (ours has 1 fewer), starting before the call to MoverState::simulate.
    mover->mThing = mCritter;
    mover->mRadius = 0.5f;
    mover->mHeight = 1.0f;
    mover->unk34 = 0;
    mover->mPosition = pos;
    mover->mVelocity = CritterController::mVelocity - Vec(0.0f, 0.0f, timeStep * gravity);
    mover->mTime = timeStep;
    mover->mPush = push;
    mover->mGripSlopes = 0;
    mover->mGround = 0;
    mover->mGroundPoint = Vec(0.0f, 0.0f, 0.0f);
    mover->mGroundLocal = Vec(0.0f, 0.0f, 0.0f);
    mover->mGripSlopes = 1;
    mover->simulate();
}

// 0x80005A98
int MovementController::pickAnimVariant(int anim, int keep)
{
    // NON-MATCHING: the two array tests after the switch load the element into r9 and index
    // with r0; the original the other way round.
    Species* species = mCritter->mSpecies;
    int first;
    int last;
    switch (anim) {
    case 1:
        first = 1;
        last = 7;
        break;
    case 0xC:
        first = 0xC;
        last = 0x1C;
        break;
    case 0x1D:
        first = 0x1D;
        last = 0x20;
        break;
    case 0x84:
        first = 0x84;
        last = 0x90;
        break;
    case 0x52:
        first = 0x52;
        last = 0x54;
        break;
    case 0x70:
        first = 0x70;
        last = 0x79;
        break;
    case 0x2A:
        return species->mAnims[0x2A] ? 0x2A : 0x28;
    case 99:
        first = 99;
        last = 0x66;
        break;
    case 0xA5:
        first = 0xA5;
        last = 0xA7;
        break;
    case 0xCF:
        first = 0xCF;
        last = 0xD2;
        break;
    case 0xA2:
    case 0xA3:
        if (!species->mAnims[anim]) {
            return 0xA1;
        }
    default:
        return anim;
    }
    int cur;
    if (keep && (cur = mCritter->mAnim) >= first && cur <= last && species->mAnims[cur]) {
        return cur;
    }
    if (!species->mAnims[first]) {
        first++;
    }
    int end = first;
    while (end <= last && species->mAnims[end]) {
        end++;
    }
    if (first != end) {
        return randomInt(first, end);
    }
    return anim;
}

// 0x8000610C
void MovementController::setFloating(int arg)
{
    mFloating = arg;
}

// 0x80006114
int MovementController::isFloating() const
{
    return mFloating;
}

// 0x8000611C
Critter* MovementController::getCritter() const
{
    return mCritter;
}

// 0x80006124
Quat MovementController::getCritterRotation() const
{
    return mCritter->getRotation();
}

// 0x8000616C
Vec MovementController::getCritterPosition() const
{
    return mCritter->mPosition;
}

// 0x80006194
void* MovementController::getAnimPlayer() const
{
    return mCritter->mAnimPlayer;
}

// 0x800061A0
void* MovementController::fn_800061A0()
{
    return mCritter->mAnimPlayer;
}

// 0x800061AC
float MovementController::getCritterHeading() const
{
    return getHeading(mCritter->getRotation());
}

// 0x800061F0
Species* MovementController::getSpecies() const
{
    return mCritter->mSpecies;
}

// 0x800061FC
int MovementController::getAnim() const
{
    return mCritter->mAnim;
}

// 0x80006208
Thing* MovementController::getGround()
{
    return mGround.get();
}

// 0x80006220
void MovementController::setCritter(Critter* critter, const CritterDesc* desc)
{
    if (critter) {
        setManager(critter->Task::mManager);
        setPriority(5);
        mStartFrame = getManager()->mFrame;
    }
    mCritter = critter;
}

// 0x80006278
float MovementController::getElapsed() const
{
    return (unsigned long)(mManager->mFrame - mStartFrame) * mManager->mScaledFrameTime;
}

// 0x800062BC
void MovementController::ride()
{
    ride(mCritter->getRotation());
}

// 0x80006310
int MovementController::moveWithGravity(const Quat& rot, const Vec& vel, int arg, int valueB)
{
    CritterController::mVelocity.mZ -= 50.0f;
    return moveCritter(mManager->mScaledFrameTime, rot, vel, arg, valueB);
}

// 0x80006350
void MovementController::sendContact(Thing* thing, const Vec& pos, int surface)
{
    if (thing) {
        thing->handleMessage(tempPtr(ContactMessage(mCritter, pos, (const void*)surface)));
    }
}

// 0x800063C4
int MovementController::isAnimDone() const
{
    if (!mCritter->mAnimPlayer) {
        return 1;
    }
    unsigned long flags = getFlags(mCritter->mAnimPlayer);
    unsigned long mode = (flags & 0x20) ? 0x40 : 0x10;
    if (flags & mode) {
        return 1;
    }
    if ((flags & 0x1000)) {
        return 0;
    }
    return 1;
}

// 0x80006428
void MovementController::playAnim(int anim, int mode)
{
    mCritter->playAnim(anim, mode);
}

// 0x8000644C
void MovementController::setAnimSpeed(float speed)
{
    if (mCritter->mAnimPlayer) {
        mCritter->mAnimPlayer->setSpeed(speed);
    }
}

// An animation id (the switch below is on an enum: its decision tree is the plain median one)
enum Enum_8000647C {};

// 0x8000647C
float MovementController::getAnimSpeed(float dist, int anim) const
{
    switch ((Enum_8000647C)anim) {
    case 0x28:
    case 0x30:
        return dist / (mCritter->mSpecies->mWalkAnimSpeed * mCritter->mScale);
    case 0x2A:
    case 0x31:
        return dist / (mCritter->mSpecies->mRunAnimSpeed * mCritter->mScale);
    }
    return 1.0f;
}

#include "elem/unk_static88.h"
