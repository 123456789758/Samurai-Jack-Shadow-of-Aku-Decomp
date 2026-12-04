#line 2 "c:/ad/jack/src/jackmain/aicontroller.cpp"
// The file name is made up (the original's isn't known).
// The enemies' AI controller (CritterAI) and its basic behaviour tasks: waiting, turning, walking,
// running and flying to a point, following paths, shooting, guarding, patrolling, snipers, the
// zombies' paths and the rescue and menu behaviours, with the factories and the default message
// handler registered by name. The names are made up; the functions whose purpose is unknown keep
// their address names.
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/sweep.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_atof.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/angles.h"
#include "elem/mud/sharedvar.h"
#include "elem/mud/configtable.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "jackmain/damagezone.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/aishared.h"
#include "jackmain/screenpoint.h"
#include "jackmain/timertask.h"
#include "jackmain/callboard.h"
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

class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
CellId getThingCell(Thing* o);  // its cell
inline void* findNodeResource(const char* name, ResourceSet* set);  // a 'node' resource
int playerInBoneAngle(float r, Critter* c, const char* bone, int a);  // jackmain/aicombat.cpp
void scaleRows(Mat& m, float s);  // scale (elem/bent/vecmath.cpp)
int getSpeciesDamage(Species* species);  // its damage (jackmain/species.cpp)
extern Mat g_identity;
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
extern "C" void PSMTX44Identity(float m[4][4]);

// Where a character was placed
class HomePoint {
public:
    /* 0x00 */ int unk0;
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // its position
};

// An attachment point (elem/mud/attachedeffect.cpp)
class AttachedEffect {
public:
    CellPosition getNodePosition(const char* bone);  // a bone's position, and its cell
};

// A character's gun (game/gun.cpp)
struct GunType {
    /* 0x00 */ char unk0[0x30];
    /* 0x30 */ float mSpeed;  // the projectiles' speed
    /* 0x34 */ char unk34[0x14];
    /* 0x48 */ int mRefireDelay;    // frames between shots
};

class Gun : public Task {
public:
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();  // fires

    void windUp();

    /* 0x18 */ GunType* mType;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ AttachedEffect* mModel;
    /* 0x28 */ char unk28[0x8];
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ int mHoming;
};

// A pickup's description (jackmain/pignodes.cpp)
struct PickupDesc {
    PickupDesc();
    ~PickupDesc();

    /* 0x00 */ int mOwner;
    /* 0x04 */ int mOwnerIndex;
    /* 0x08 */ int mTellOwner;
    /* 0x0C */ const char* mKind;
    /* 0x10 */ char unk10[0x4];
    /* 0x14 */ void* mZone;  // its cell
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Vec mPosition;
    /* 0x28 */ Quat mRotation;
};

const char* findPickupKindName(const char* name);  // a pickup kind's name, if there is one (jackmain/pickup.cpp)
class Pickup {
public:
    Pickup(const PickupDesc& d, int* made);

    /* 0x00 */ char unk0[0xC8];
};

extern CallBoard g_callBoard;

int isClear(Critter* c, const Vec& p);

// 0x8003F26C
// The default message handler: blocking, hits and shoves
void defaultMessageHandler(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    switch (msg[0]) {
    case 0x1D:
        if (critter->mSpecies->mCanGuard) {
            critter->setBlocking(1);
        }
        break;
    case 0x1E:
        if (critter->mSpecies->mCanGuard) {
            critter->setBlocking(0);
        }
        break;
    case 3: {
        const HitMessage* hit = (const HitMessage*)msg;
        if (critter->mInvulnerable == 0) {
            critter->takeDamage((int)critter->adjustDamage((float)hit->mDamage, hit->mDamageType));
            critter->setKnockback(hit->mKnockback);
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        makeOuch(ai, 0);
        break;
    }
    case 0x28: {
        const PushMessage* pushMsg = (const PushMessage*)msg;
        critter->setKnockback(pushMsg->mKnockback);
        startPushedBack(ai, pushMsg->mFrom);
        break;
    }
    }
}

// Turns from a rotation towards a direction, at most rate degrees per second; says whether it
// got there
static inline float clampValue(float value, float low, float high)  // clamp
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x8003F3B0
Quat turnTowards(float rate, const Quat& from, const Vec& dir, int* done)
{
    // NON-MATCHING: the original isn't inlinable (it sits among the large functions and its callers
    // call it); this one is deferred and inlined into every later caller.
    Quat rot = from;
    float want = getHeading(dir);
    float step = rate * (g_sim->scheduler->mScaledFrameTime * 0.017453292f);
    float cur = getHeading(rot);
    float dist = wrapValue(want - cur, -3.1415927f, 3.1415927f);
    *done = fabsf(dist) <= step;
    return rotationFromAngles(cur + clampValue(dist, -step, step), 0.0f, 0.0f);
}

// 0x8003F4E4
// The same, turning and pitching
Quat turnAndPitchTowards(float rate, const Quat& from, const Vec& dir, int* done)
{
    // NON-MATCHING: register allocation: the original copies the pitch difference into a
    // register of its own (`fmr f11, f1`) before the clamps and swaps the saved registers of
    // the result slot and `done`
    float step = rate * (g_sim->scheduler->mScaledFrameTime * 0.017453292f);
    float heading = getHeading(dir);
    float curHeading = getHeading(from);
    float headingDiff = wrapValue(heading - curHeading, -3.1415927f, 3.1415927f);
    float pitch = getPitch(dir);
    float curPitch = getPitch(from);
    float pitchDiff = wrapValue(pitch - curPitch, -3.1415927f, 3.1415927f);
    *done = fabsf(headingDiff) <= step && fabsf(pitchDiff) <= step;
    float headingTurn = clampValue(headingDiff, -step, step);
    float pitchTurn = clampValue(pitchDiff, -step, step);
    return rotationFromAngles(curHeading + headingTurn, curPitch + pitchTurn, 0.0f);
}

// 0x800475E0
// Turns from a rotation towards a heading
Quat turnToHeading(float heading, float rate, const Quat& from, int* done)
{
    float step = rate * (g_sim->scheduler->mScaledFrameTime * 0.017453292f);
    float cur = getHeading(from);
    float dist = wrapValue(heading - cur, -3.1415927f, 3.1415927f);
    *done = fabsf(dist) <= step;
    float time = -step;
    if (dist > -step) {
        if (dist < step) {
            time = dist;
        } else {
            time = step;
        }
    }
    return rotationFromAngles(cur + time, 0.0f, 0.0f);
}

// 0x800476E4
// Sweeps a character from one point to another
int sweepCritter(Critter* critter, float radius, const Vec& from, const Vec& to, SweepHit* hit,
                unsigned long mask)
{
    return sweepTree((BoxTree*)g_sim->things, critter, from, to, 0.0f, radius, radius, mask, hit);
}

// 0x80047740
// Sweeps a sphere from one point to another
int sweepSphere(const Vec& from, float radius, const Vec& to, SweepHit* hit)
{
    return sweepTree((BoxTree*)g_sim->things, 0, from, to, 0.0f, radius, radius, 0x2010, hit);
}

// 0x80047790
int fn_80047790()
{
    return 1;
}

// Waits until the character stands on something
class WaitGroundedTask : public AITask {
public:
    // 0x80047798: the implicit destructor
    virtual int step();
};

// 0x800477C8
void CritterAI::waitUntilGrounded()
{
    WaitGroundedTask* task = new WaitGroundedTask;
    addTask(task);
}

// 0x80047824
int WaitGroundedTask::step()
{
    CritterAI* ai = mAI;
    ai->fall(ai->mCritter->getRotation());
    if (!(ai->getGround() || ai->mFloating)) {
        return 3;
    }
    return 1;
}

// Plays an animation (once the character stands on something, unless told not to wait)
class GroundedAnimTask : public AITask {
public:
    // 0x800478AC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mAnim;
    /* 0x18 */ int mNoWait;
};

// 0x8003F694
int GroundedAnimTask::step()
{
    CritterAI* ai = mAI;
    if (mNoWait == 0) {
        ai->waitUntilGrounded();
    }
    Critter* critter = mAI->mCritter;
    if (critter->mSpecies->mAnims[mAnim] != 0) {
        critter->playAnim(mAnim, 2);
    } else {
        critter->playAnim(ai->pickAnimVariant(1, 0), 2);
    }
    return 1;
}

// 0x800478DC
void CritterAI::playAnimAndWait(int anim)
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->mAnim = anim;
    task->mNoWait = 0;
    addTask(task);
}

// 0x80047944
void CritterAI::playIdleAndWait()
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->mAnim = pickAnimVariant(1, 0);
    task->mNoWait = 0;
    addTask(task);
}

// 0x800479B8
void CritterAI::fn_800479B8()
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->mAnim = pickAnimVariant(1, 0);
    task->mNoWait = 0;
    addTask(task);
}

// 0x80047A2C
void CritterAI::playIdle(int now)
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->mAnim = pickAnimVariant(1, 0);
    task->mNoWait = now;
    addTask(task);
}

// Waits to be rescued: idles until the level variable "rescuenode" says so
class WaitRescueTask : public AITask {
public:
    // 0x80047AA4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mIdleAnim;
    /* 0x1C */ float mRescueValue;  // the value that means it
    /* 0x20 */ SharedVarHandle mRescueNode;
};

// 0x8003F754
int WaitRescueTask::step()
{
    CritterAI* ai = mAI;
    if (mPhase == 0) {
        ai->mCritter->playAnim(mIdleAnim, 2);
        ai->waitUntilGrounded();
        mPhase++;
        return 0;
    } else if (mPhase == 1) {
        ai->wait(randomInt(0, 10), 0);
        mPhase++;
        return 0;
    } else if (mPhase == 2) {
        ai->wait(randomInt(0, 60), 0);
        mPhase++;
        return 0;
    }
    if (mPhase == 3 && mRescueNode.get() == mRescueValue) {
        mAI->mCritter->playAnim(ai->pickAnimVariant(0xA5, 0), 2);
        return 1;
    }
    return 3;
}

// 0x80047AD4
void makeRescueMe(CritterAI* ai, const char* arg)
{
    WaitRescueTask* task = new WaitRescueTask;
    task->mPhase = 0;
    task->mIdleAnim = ai->pickAnimVariant(1, 0);
    task->mRescueValue = atof(arg);
    task->mRescueNode.bind("rescuenode", 0.0f);
    ai->addTask(task);
}

// Waits some seconds (and tells the node "WaitSecondMission" when started, if asked)
class WaitSecondsTask : public AITask {
public:
    // 0x80047B7C: the implicit destructor
    virtual int step();
    virtual void onSuspend();

    /* 0x14 */ float mTimeLeft;
    /* 0x18 */ int mTellMission;
};

// 0x80047BAC
void WaitSecondsTask::onSuspend()
{
    if (mTellMission) {
        sendStackEvent(mStack, "WaitSecondMission");
    }
}

// 0x80047BE4
void CritterAI::waitSeconds(float secs, int tell)
{
    WaitSecondsTask* task = new WaitSecondsTask;
    task->mTimeLeft = secs;
    task->mTellMission = tell;
    addTask(task);
}

// 0x80047C58
int WaitSecondsTask::step()
{
    if (mTimeLeft > 0.0f) {
        mTimeLeft -= mAI->Task::mManager->mScaledFrameTime;
        return 3;
    }
    return 1;
}

// Waits some frames (and tells the node "WaitMission" when started, if asked)
class WaitFramesTask : public AITask {
public:
    // 0x80047C94: the implicit destructor
    virtual int step();
    virtual void onSuspend();

    /* 0x14 */ int mFramesLeft;
    /* 0x18 */ int mTellMission;
};

// 0x80047CC4
void WaitFramesTask::onSuspend()
{
    if (mTellMission) {
        sendStackEvent(mStack, "WaitMission");
    }
}

// 0x80047CFC
void CritterAI::wait(int frames, int tell)
{
    WaitFramesTask* task = new WaitFramesTask;
    task->mFramesLeft = frames;
    task->mTellMission = tell;
    addTask(task);
}

// 0x80047D68
int WaitFramesTask::step()
{
    if (mFramesLeft >= 1) {
        mFramesLeft--;
        return 3;
    }
    return 1;
}

// Waits a random number of frames
class WaitRandomTask : public AITask {
public:
    // 0x80047D90: the implicit destructor
    virtual int step();

    /* 0x14 */ int mFramesLeft;
};

// 0x80047DC0
void CritterAI::waitRandom(int low, int high)
{
    WaitRandomTask* task = new WaitRandomTask;
    task->mFramesLeft = randomInt(low, high);
    addTask(task);
}

// 0x80047E34
int WaitRandomTask::step()
{
    if (mFramesLeft >= 1) {
        mFramesLeft--;
        return 3;
    }
    return 1;
}

// Waits while the player is near, then as long as the player would need to come back
class WaitPlayerAwayTask : public AITask {
public:
    // 0x80047E5C: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRadius;
};

// 0x8003F868
int WaitPlayerAwayTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 7 of 76 instructions differ (ours has 1 fewer), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    float dist = distanceBetween(ai->mCritter->mPosition, player->mPosition);
    if (dist <= mRadius) {
        return 1;
    }
    float time = dist / (player->mSpecies->mRunSpeed + 10.0f);
    if (time < 0.1f) {
        time = 0.1f;
    }
    time *= 60.0f;
    ai->wait((int)time, 0);
    return 0;
}

// 0x80047E8C
void CritterAI::waitPlayerAway(float radius)
{
    WaitPlayerAwayTask* task = new WaitPlayerAwayTask;
    task->mRadius = radius;
    addTask(task);
}

// The same, from a point
class WaitPlayerAwayFromTask : public AITask {
public:
    // 0x80047EF8: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mPoint;
    /* 0x20 */ float mRadius;
};

// 0x8003F998
int WaitPlayerAwayFromTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x7e8` where
    // ours has `bge fn_801849B8__14Class_8003F998+0xb8` near the call to __builtin_new.
    Critter* player = getPlayer();
    float dist = distanceBetween(mPoint, player->mPosition);
    if (dist <= mRadius) {
        return 1;
    }
    float time = dist / (player->mSpecies->mRunSpeed + 10.0f);
    if (time < 0.1f) {
        time = 0.1f;
    }
    CritterAI* ai = mAI;
    time *= 60.0f;
    ai->wait((int)time, 0);
    return 0;
}

// 0x80047F28
void CritterAI::waitPlayerAwayFrom(float radius, const Vec& pos)
{
    WaitPlayerAwayFromTask* task = new WaitPlayerAwayFromTask;
    task->mPoint = pos;
    task->mRadius = radius;
    addTask(task);
}

// Waits a second at a time while the player is near
class WaitWhilePlayerNearTask : public AITask {
public:
    // 0x80047FB4: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRadius;
};

// 0x8003FAC4
int WaitWhilePlayerNearTask::step()
{
    CritterAI* ai = mAI;
    float dist = distanceBetween(ai->mCritter->mPosition, getPlayer()->mPosition);
    if (dist > mRadius) {
        return 1;
    }
    ai->wait(60, 0);
    return 0;
}

// 0x80047FE4
void CritterAI::waitWhilePlayerNear(float radius)
{
    WaitWhilePlayerNearTask* task = new WaitWhilePlayerNearTask;
    task->mRadius = radius;
    addTask(task);
}

// Walks back home
class WalkHomeTask : public AITask {
public:
    // 0x80048050: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x8003FBAC
int WalkHomeTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0: {
        critter->playAnim(0x28, 2);
        HomePoint* homePoint = (HomePoint*)critter->mOwner.mList;
        if (!homePoint) {
            return 1;
        }
        Vec pos = homePoint->fn_v01(0);
        ai->runTo(critter->mSpecies->mWalkSpeed, 0.5f, pos, 0);
        mPhase++;
        return 0;
    }
    case 1:
        critter->playAnim(2, 2);
        return 1;
    }
    return 3;
}

// 0x80048080
void CritterAI::walkHome()
{
    WalkHomeTask* task = new WalkHomeTask;
    task->mPhase = 0;
    addTask(task);
}

// Shoots at the player with one of its guns, if it has a clear shot
class ShootAtPlayerTask : public AITask {
public:
    // 0x800480E0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mAnim;
    /* 0x1C */ int mGun;  // which gun
};

// 0x8003FC88
int ShootAtPlayerTask::step()
{
    // NON-MATCHING: the sweep call's arguments are set in another order (the original sets the
    // radius before r5 and r6).
    int gun = 0;
    Critter* critter = mAI->mCritter;
    if (mPhase == 0) {
        mAI->facePoint(Vec(getPlayer()->mPosition));
        mPhase = 1;
        return 3;
    }
    if (mPhase == 1) {
        switch (mGun) {
        case 1:
            mPhase = 3;
            break;
        case 3:
            gun = 1;
            if (critter->mGuns[1].get()) {
                mPhase = 2;
            } else {
                mPhase = 3;
            }
            break;
        case 4:
            gun = 2;
            if (critter->mGuns[2].get()) {
                mPhase = 2;
            } else {
                mPhase = 3;
            }
            break;
        case 5:
            gun = 3;
            if (critter->mGuns[3].get()) {
                mPhase = 2;
            } else {
                mPhase = 3;
            }
            break;
        case 6:
            gun = 4;
            if (critter->mGuns[4].get()) {
                mPhase = 2;
            } else {
                mPhase = 3;
            }
            break;
        case 2:
        default:
            mPhase = mAI->mCritter->mGuns[0].get() ? 2 : 3;
            break;
        }
    }
    if (mPhase == 2) {
        SweepHit hit;
        CellPosition from = critter->mGuns[gun]->mModel->getNodePosition("m_muzzle");
        Vec to = getPlayer()->mPosition;
        if (sweepTree((BoxTree*)g_sim->things, critter, from.mPosition, to, 0.0f, 0.01f, 0.01f, 0x10, &hit) &&
            hit.mThing == getPlayer()) {
            if (playerInBoneAngle(100.0f, critter, "m_gun", 0)) {
                mAI->shootTarget(getPlayer(), mAnim, 4, gun, 0, 0);
            }
            critter->mInvulnerable = 0;
            mPhase = 4;
            return 0;
        }
        return 1;
    }
    if (mPhase == 3) {
        mAI->punch(mAnim, 4);
        critter->mInvulnerable = 0;
        mPhase = 4;
        return 3;
    }
    if (mPhase == 4) {
        mAI->waitAnim();
        mPhase++;
        return 0;
    }
    return 1;
}

// 0x80048110
void CritterAI::shootAtPlayer(int anim, int gun)
{
    ShootAtPlayerTask* task = new ShootAtPlayerTask;
    task->mPhase = 0;
    task->mAnim = anim;
    task->mGun = gun;
    addTask(task);
}

// Shoots now and then: waits, plays an animation, shoots, waits again
class ShootNowAndThenTask : public AITask {
public:
    // 0x80048180: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
    /* 0x1C */ int mAnim;
};

// 0x8003FF64
int ShootNowAndThenTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 1:
        ai->shootAtPlayer(0x7B, 0);
        mPhase++;
        return 0;
    case 2:
        ai->playAnimAndWait(mAnim);
        mPhase++;
        return 0;
    case 3:
        ai->wait(randomInt(60, 180), 0);
        mPhase = 0;
        return 0;
    }
    return 3;
}

// 0x800481B0
void CritterAI::startShootNowAndThen(float radius, int anim)
{
    ShootNowAndThenTask* task = new ShootNowAndThenTask;
    task->mPhase = 0;
    task->mRadius = radius;
    task->mAnim = anim;
    addTask(task);
}

// Guards a spot: shoots at the player when near, and chases a bit
class GuardSpotTask : public AITask {
public:
    // 0x80048228: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;
    /* 0x1C */ float mFar;
};

// 0x800400F4
int GuardSpotTask::step()
{
    // NON-MATCHING: the original calls BehaviorScheduler::dropOthers where ours inlines it; 9 of 281
    // instructions differ (ours has 1 fewer), starting before the call to
    // BehaviorScheduler::dropOthers.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    float dist;
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 3;
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 0);
        mPhase++;
        return 2;
    case 2:
        ai->wait(randomInt(0, 12), 0);
        mPhase++;
        return 0;
    case 3:
        ai->dropOthers();
        dist = distanceBetween(getPlayer()->mPosition, critter->mPosition);
        if (dist <= mNear) {
            mPhase = 5;
            break;
        }
        if (dist > mNear) {
            mPhase++;
        }
        break;
    case 4:
        ai->startShootNowAndThen(mFar, 0x91);
        mPhase++;
        return 2;
    case 5:
        mPhase = 6;
    case 6:
        if (critter->mAnim == 0x7B) {
            return 3;
        }
        mPhase++;
        break;
    case 7:
        dist = distanceBetween(getPlayer()->mPosition, critter->mPosition);
        if (dist <= mNear) {
            mPhase = 8;
            break;
        }
        if (dist > mNear) {
            mPhase = 6;
        }
        break;
    case 8:
        ai->dropOthers();
        ai->startRunAtPlayer(2.0f, 0x28, 1);
        mPhase++;
        return 2;
    case 9:
        dist = distanceBetween(getPlayer()->mPosition, critter->mPosition);
        if (dist < 2.0f) {
            mPhase++;
            ai->dropOthers();
        } else if (dist > mNear) {
            mPhase = 0;
            ai->dropOthers();
        }
        break;
    case 10:
        ai->shootAtPlayer(ai->pickAnimVariant(0x84, 0), 1);
        mPhase++;
        return 3;
    case 11:
        ai->waitAnim();
        mPhase = 0;
        return 0;
    }
    return 3;
}

// 0x80048258
void CritterAI::guardSpot(float near, float far)
{
    GuardSpotTask* task = new GuardSpotTask;
    task->mPhase = 0;
    task->mNear = near;
    task->mFar = far;
    addTask(task);
}

// A sniper: waits for the player, then takes aim (jackmain/aifactory.cpp)
class SniperTask : public AITask {
public:
    // 0x800482D8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
};

// 0x80040558
int SniperTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        ai->shootNowAndThen(mRadius);
        mPhase++;
        return 2;
    case 2:
        ai->waitWhilePlayerNear(mRadius);
        mPhase++;
        return 0;
    case 3:
        ai->dropOthers();
        mPhase = 0;
        return 3;
    }
    return 3;
}

// 0x80048308
void makeSniper(CritterAI* ai, const char* arg)
{
    SniperTask* task = new SniperTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 10.0f;
    }
    ai->addTask(task);
}

// Runs (or walks) towards the player, turning, for some frames or until near
class RunAtPlayerTask : public AITask {
public:
    // 0x80048398: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mDirection;  // 1 towards the player, -1 away
    /* 0x1C */ int mFramesLeft;  // optional
    /* 0x20 */ float mNear;
    /* 0x24 */ float mSpeed;
    /* 0x28 */ int mAnim;
};

// 0x80040688
int RunAtPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 133 of 353 instructions
    // differ (ours has 10 fewer), starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    HomePoint* home = (HomePoint*)critter->mOwner.mList;
    if (!home) {
        return 1;
    }
    const Vec& pos = critter->mPosition;
    if (distanceBetween(pos, home->fn_v01(0)) > critter->mLeashDistance) {
        Critter* player = getPlayer();
        const Vec& playerPos = player->mPosition;
        if (distanceBetween(playerPos, ((HomePoint*)critter->mOwner.mList)->fn_v01(0)) > critter->mLeashDistance) {
            critter->playAnim(2, 2);
            mPhase = 0;
            return 3;
        }
    }
    if (mPhase == 0) {
        critter->playAnim(mAnim, 2);
        mPhase++;
    }
    if (mPhase == 1) {
        Critter* self = mAI->mCritter;
        Vec delta = getPlayer()->mPosition - self->mPosition;
        if (fastSqrt(delta.lengthSquared()) > mNear) {
            if (critter->mAnim == 0x28) {
                scaleToLength(delta, mAI->mCritter->mSpecies->mWalkSpeed);
                critter->mAnimPlayer->setSpeed(critter->mSpecies->mWalkAnimSpeed);
            } else {
                scaleToLength(delta, mAI->mCritter->mSpecies->mRunSpeed);
                critter->mAnimPlayer->setSpeed(critter->mSpecies->mRunAnimSpeed);
            }
            if (0.0f < mSpeed) {
                scaleToLength(delta, mSpeed);
            }
            delta *= (float)mDirection;
            int done;
            const Quat& rot = mAI->turnAtSpeed(mAI->mCritter->getRotation(), delta, &done);
            Vec forward = critter->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - critter->mPosition;
            scaleToLength(forward, critter->mSpecies->mRunSpeed);
            ai->CritterController::mVelocity = forward;
            ai->moveWithGravity(rot, forward, 1, 0);
        }
        if (0 < mFramesLeft && --mFramesLeft < 1) {
            return 1;
        }
    }
    return 3;
}

// 0x800483C8
void RunAtPlayerTask::onResume()
{
    mAI->mCritter->playAnim(mAnim, 2);
}

// 0x800483F8
void CritterAI::startRunAtPlayer(float near, int anim, int dir)
{
    RunAtPlayerTask* task = new RunAtPlayerTask;
    task->mPhase = 0;
    task->mFramesLeft = 0;
    task->mDirection = dir;
    task->mAnim = anim;
    task->mNear = near;
    task->mSpeed = 0.0f;
    addTask(task);
}

// 0x80048488
void CritterAI::runAtPlayer(int frames, int anim, float near, int dir, float speed)
{
    RunAtPlayerTask* task = new RunAtPlayerTask;
    task->mPhase = 0;
    task->mFramesLeft = frames;
    task->mDirection = dir;
    task->mAnim = anim;
    task->mNear = near;
    task->mSpeed = speed;
    addTask(task);
}

// Fights in melee: chases the player, attacks when in reach
class MeleeTask : public AITask {
public:
    // 0x80048520: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mMoveMode;  // how it moves
    /* 0x1C */ int unk1C;
};

// 0x80040C0C
int MeleeTask::step()
{
    // NON-MATCHING: ours calls CritterAI::addTask where the original inlines it; the
    // original's stack frame is 0x18 bytes smaller; 81 of 211 instructions differ (ours has 2
    // more), starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    float reach = critter->mSpecies->mAttackRadius;
    if (mPhase == 0) {
        int anim = mMoveMode;
        if (anim == 0x28 && distanceBetween(critter->mPosition, getPlayer()->mPosition) > 10.0f) {
            ai->runAtPlayer(0, 0x2A, 2.0f, 1, 0.0f);
        } else {
            ai->runAtPlayer(0, anim, 2.0f, 1, 0.0f);
        }
        mPhase++;
        return 2;
    } else if (mPhase == 1) {
        ai->waitPlayerAway(reach);
    } else if (mPhase == 2) {
        ai->dropOthers();
        ai->shootAtPlayer(ai->pickAnimVariant(0x84, 0), 1);
    } else if (mPhase == 3) {
        ai->playAnimAndWait(0x91);
    } else if (mPhase == 4) {
        mPhase = 5;
        return 0;
    } else if (mPhase == 5) {
        if (!(distanceBetween(critter->mPosition, getPlayer()->mPosition) > reach)) {
            mPhase = 2;
        } else {
            mPhase = 0;
        }
        return 3;
    } else {
        return 1;
    }
    mPhase++;
    return 3;
}

// 0x80048550
void CritterAI::fightInMelee(int anim, int arg)
{
    MeleeTask* task = new MeleeTask;
    task->mPhase = 0;
    task->mMoveMode = anim;
    task->unk1C = arg;
    addTask(task);
}

// Chases the player while far, then attacks
class ChaseAndAttackTask : public AITask {
public:
    // 0x800485C0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80040F50
int ChaseAndAttackTask::step()
{
    CritterAI* ai = mAI;
    static RunAtPlayerTask* run = new RunAtPlayerTask;
    if (mPhase == 0) {
        run->mPhase = 0;
        run->mDirection = 1;
        ai->addTask(run);
        mPhase++;
        return 2;
    } else if (mPhase == 1) {
        ai->waitPlayerAway(20.0f);
        if (distanceBetween(mAI->mCritter->mPosition, getPlayer()->mPosition) > 10.0f) {
            run->mDirection = 1;
            mPhase++;
        } else {
            run->mDirection = -1;
        }
        return 3;
    } else if (mPhase == 2) {
        ai->suspendOthers();
        ai->shootAtPlayer(0x86, 0);
        mPhase = 1;
        return 0;
    }
    return 1;
}

// 0x800485F0
void CritterAI::chaseAndAttack()
{
    ChaseAndAttackTask* task = new ChaseAndAttackTask;
    task->mPhase = 0;
    addTask(task);
}

// Circles the player, flying (or bobbing) around a point next to it
class CirclePlayerTask : public AITask {
public:
    // 0x80048650: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRadius;
    /* 0x18 */ int mBobs;    // bobs up and down
    /* 0x1C */ int mTurnsLeft;
    /* 0x20 */ float mAngle;  // in degrees
    /* 0x24 */ int unk24;
    /* 0x28 */ int mFollowsPlayer;    // follows the player as it moves
};

static inline void clampInPlace(float& value, float low, float high)  // clamps in place
{
    value = value > low ? (value < high ? value : high) : low;
}

// 0x80041150
int CirclePlayerTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Vec off(cosf(mAngle * 0.017453292f), sinf(mAngle * 0.017453292f), 0.0f);
    off = off * mRadius;
    mAngle += (mTurnsLeft != 0 ? critter->mSpecies->mTurnSpeed : -critter->mSpecies->mTurnSpeed) * g_sim->scheduler->mScaledFrameTime;
    if (mBobs) {
        off[2] += 2.0f * sinf(mAngle * 0.017453292f);
    }
    if (mAngle >= 360.0f) {
        mAngle = 0.0f;
    } else if (mAngle < 0.0f) {
        mAngle = 360.0f;
    }
    clampInPlace(off[2], 0.0f, 2.0f);
    if (mFollowsPlayer == 0) {
        Vec to = getPlayer()->mPosition;
        to = to + off;
        ai->flyTo(critter->mSpecies->mWalkSpeed, 1.0f, to, 0);
    } else {
        ai->flyNextToPlayer(critter->mSpecies->mWalkSpeed, 0.5f, off);
    }
    return 3;
}

// 0x80048680
void CritterAI::circlePlayer(float radius, int bob, int fly)
{
    CirclePlayerTask* task = new CirclePlayerTask;
    task->unk24 = 0;
    task->mRadius = radius;
    task->mBobs = bob;
    task->mTurnsLeft = randomInt(2) == 1;
    task->mAngle = randomInt(0, 360);
    task->mFollowsPlayer = fly;
    mCritter->playAnim(0x28, 2);
    addTask(task);
}

// Flies to a point next to the player, keeping above the ground under it
class FlyNextToPlayerTask : public AITask {
public:
    // 0x8004875C: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mOffset;    // where, from the player
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ float mDistLeft;  // squared
};

// 0x8004139C
int FlyNextToPlayerTask::step()
{
    // NON-MATCHING: 80 of 210 instructions differ, starting before the call to sweepTree.
    Critter* critter = mAI->mCritter;
    Species* params = critter->mSpecies;
    Vec playerPos = getPlayer()->mPosition;
    Vec target = mOffset;
    target += playerPos;
    int anim = getPlayer()->mAnim;
    if ((unsigned int)(anim - 0x58) <= 8 || (unsigned int)(anim - 0x47) <= 5) {
        SweepHit hit;
        if (sweepTree((BoxTree*)g_sim->things, 0, Vec(playerPos.mX, playerPos.mY, playerPos.mZ - 1.75), Vec(playerPos.mX, playerPos.mY, playerPos.mZ - 10.0), 0.0f, 2.5f, 2.5f, 0x10, &hit)) {
            target.mZ = hit.mPoint.mZ + mOffset.mZ + 0.5f;
        }
    }
    Vec delta = target - critter->mPosition;
    float distSq = delta.lengthSquared();
    if (!(distSq > mDistLeft || (mDistLeft = distSq, !(distSq > mNearEnough)))) {
        float playerSpeed = fastSqrt(getPlayer()->getVelocity().lengthSquared());
        scaleToLength(delta, (mSpeed + playerSpeed) * g_sim->scheduler->mScaledFrameTime);
        int done;
        Quat cur = critter->getRotation();
        Quat rot = turnAndPitchTowards(params->mTurnSpeed, cur, delta, &done);
        critter->moveTo(g_sim->scheduler->mScaledFrameTime, critter->mPosition + delta, rot);
        return 3;
    }
    return 1;
}

// 0x8004878C
void CritterAI::flyNextToPlayer(float speed, float near, const Vec& off)
{
    FlyNextToPlayerTask* task = new FlyNextToPlayerTask;
    task->mOffset = off;
    task->mSpeed = speed;
    task->mNearEnough = near;
    task->mDistLeft = (off - Vec(mCritter->mPosition)).lengthSquared();
    addTask(task);
}

// Fades the character in and out, between two values
class FadeBetweenTask : public AITask {
public:
    // 0x80048888: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRate;  // per second
    /* 0x18 */ int unk18;
    /* 0x1C */ float mMost;
    /* 0x20 */ float mLeast;
};

// 0x800488B8
void CritterAI::fadeBetween(float rate, float high, float low)
{
    FadeBetweenTask* task = new FadeBetweenTask;
    task->unk18 = 0;
    task->mRate = rate;
    task->mMost = high;
    task->mLeast = low;
    addTask(task);
}

// 0x80048948
int FadeBetweenTask::step()
{
    float rate = mRate;
    Critter* critter = mAI->mCritter;
    float valueA = critter->mOpacity + rate / 60.0f;
    if (valueA > mMost) {
        mRate = -rate;
        valueA = mMost;
    } else {
        if (valueA < mLeast) {
            mRate = -rate;
            valueA = mLeast;
        }
    }
    critter->mOpacity = valueA;
    return 3;
}

// Fades the character in, up to a value
class FadeInToTask : public AITask {
public:
    // 0x800489A8: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRate;  // per second
    /* 0x18 */ int unk18;
    /* 0x1C */ float mTarget;
};

// 0x800489D8
void CritterAI::fadeIn(float rate, float to)
{
    FadeInToTask* task = new FadeInToTask;
    task->unk18 = 0;
    task->mRate = rate;
    task->mTarget = to;
    addTask(task);
}

// 0x80048A58
int FadeInToTask::step()
{
    Critter* critter = mAI->mCritter;
    float valueA = critter->mOpacity + mRate / 60.0f;
    if (valueA > mTarget) {
        critter->mOpacity = mTarget;
        return 1;
    }
    critter->mOpacity = valueA;
    return 3;
}

// Fades the character out, down to a value
class FadeOutToTask : public AITask {
public:
    // 0x80048A9C: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRate;  // per second
    /* 0x18 */ int unk18;
    /* 0x1C */ float mTarget;
};

// 0x80048ACC
void CritterAI::fadeOut(float rate, float to)
{
    FadeOutToTask* task = new FadeOutToTask;
    task->unk18 = 0;
    task->mRate = rate;
    task->mTarget = to;
    addTask(task);
}

// 0x80048B4C
int FadeOutToTask::step()
{
    Critter* critter = mAI->mCritter;
    float valueA = critter->mOpacity - mRate / 60.0f;
    if (valueA < mTarget) {
        critter->mOpacity = mTarget;
        return 1;
    }
    critter->mOpacity = valueA;
    return 3;
}

// A bite message (type 0x23)
struct BiteMessage {
    BiteMessage(Critter* from, int damage)
    {
        mType = 0x23;
        mFrom = from;
        mDamage = damage;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ int mDamage;
};

// Pounces through the player to the other side, biting it on the way
class PounceTask : public AITask {
public:
    // 0x80048B90: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Vec mTarget;    // where it lands
    /* 0x24 */ float mScale;
};

// 0x800418D8
int PounceTask::step()
{
    // NON-MATCHING: 41 of 229 instructions differ (ours has 1 more), starting before the call to
    // Critter::playAnim.
    Critter* critter = mAI->mCritter;
    Species* params = critter->mSpecies;
    switch (mPhase) {
    case 0:
        critter->playAnim(0x2A, 2);
        mPhase++;
        return 3;
    case 1: {
        Critter* player = getPlayer();
        float left = distanceBetween(critter->mPosition, mTarget);
        float playerDist = distanceBetween(player->mPosition, critter->mPosition);
        if (left > 1.65) {
            Vec delta = mTarget - critter->mPosition;
            scaleToLength(delta, params->mRunSpeed * mAI->getManager()->mScaledFrameTime);
            int done;
            Quat rot = turnAndPitchTowards(params->mTurnSpeed, critter->getRotation(), delta, &done);
            critter->moveTo(critter->getManager()->mScaledFrameTime, critter->mPosition + delta, rot);
        } else {
            return 1;
        }
        if (playerDist <= getPlayer()->getRadius() + critter->getRadius() + 0.3f) {
            critter->mOpacity = 0.0f;
            critter->setScale(0.0f);
            int anim = getPlayer()->mAnim;
            if (anim != 0x57 && anim != 0x63 && getPlayer()->mInvulnerable == 0) {
                getPlayer()->handleMessage(tempPtr(BiteMessage(critter, getSpeciesDamage(critter->mSpecies))));
                critter->moveTo(critter->getManager()->mScaledFrameTime, mTarget, critter->getRotation());
                critter->setScale(mScale);
                critter->mOpacity = 1.0f;
            }
        }
    }
    }
    return 3;
}

// 0x800416E4
void CritterAI::pounce(int jitter)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 47 of 125 instructions differ
    // (ours has 4 fewer), starting before the call to __builtin_new.
    PounceTask* task = new PounceTask;
    Vec away = mCritter->mPosition - getPlayer()->mPosition;
    if (jitter) {
        away.mX += randomInt(-20, 20) / 6.0f;
        away.mY += randomInt(-20, 20) / 6.0f;
        away.mZ += randomInt(0, 30) / 12.0f;
    }
    task->mTarget = getPlayer()->mPosition - away;
    task->mPhase = 0;
    task->mScale = mCritter->mScale;
    addTask(task);
}

// "guard": idles, and fights the player when it comes near
class GuardBehaviorTask : public AITask {
public:
    // 0x80048BC0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
};

// 0x80041C68
int GuardBehaviorTask::step()
{
    CritterAI* ai = mAI;
    if (mPhase == 0) {
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    } else if (mPhase == 1) {
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    } else if (mPhase == 2) {
        ai->fightInMelee(0x28, 0x86);
        mPhase++;
        return 2;
    } else if (mPhase == 3) {
        ai->waitWhilePlayerNear(mNear + 5.0f);
        mPhase = 4;
        return 0;
    } else if (mPhase == 4) {
        ai->dropOthers();
        mPhase = 0;
        return 0;
    } else {
        return 3;
    }
}

// 0x80048BF0
void makeGuard(CritterAI* ai, const char* arg)
{
    GuardBehaviorTask* task = new GuardBehaviorTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// "sniperflee": idles, and runs from the player when it comes near
class SniperFleeTask : public AITask {
public:
    // 0x80048C80: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80041E28
int SniperFleeTask::step()
{
    CritterAI* ai = mAI;
    if (mPhase == 0) {
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    } else if (mPhase == 1) {
        ai->waitPlayerAway(20.0f);
        mPhase++;
        return 0;
    } else if (mPhase == 2) {
        ai->chaseAndAttack();
        mPhase++;
        return 2;
    } else if (mPhase == 3) {
        ai->waitWhilePlayerNear(25.0f);
        mPhase = 4;
        return 0;
    } else if (mPhase == 4) {
        ai->dropOthers();
        mPhase = 0;
        return 0;
    } else {
        return 3;
    }
}

// 0x80048CB0
void makeSniperFlee(CritterAI* ai, const char* arg)
{
    SniperFleeTask* task = new SniperFleeTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// "patrol": follows a path, and fights the player when it comes near
class PatrolTask : public AITask {
public:
    // 0x80048D10: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Path* mPath;
};

// 0x80041FD4
int PatrolTask::step()
{
    CritterAI* ai = mAI;
    if (mPhase == 0) {
        ai->patrolPath(mPath);
        mPhase++;
        return 2;
    } else if (mPhase == 1) {
        ai->waitPlayerAway(20.0f);
        mPhase++;
        return 0;
    } else if (mPhase == 2) {
        ai->suspendOthers();
        ai->fightInMelee(0x28, 0x86);
        mPhase++;
        return 2;
    } else if (mPhase == 3) {
        ai->waitWhilePlayerNear(25.0f);
        mPhase = 4;
        return 0;
    } else if (mPhase == 4) {
        ai->dropOthers();
        mPhase = 0;
        return 0;
    } else {
        return 3;
    }
}

// 0x80048D40
void makePatrol(CritterAI* ai, const char* arg)
{
    PatrolTask* task = new PatrolTask;
    task->mPhase = 0;
    task->mPath = findPath(arg);
    ai->addTask(task);
}

// 0x80042154
// Whether the character's fist went through the player this frame
int fistHitsPlayer(CritterAI* ai)
{
    // NON-MATCHING: an if/else is laid out the other way round; 72 of 161 instructions differ (ours
    // has 15 fewer), starting before the call to AnimPlayer::getTime.
    SweepHit hit;
    Critter* critter = ai->mCritter;
    AnimPlayer* animPlayer = critter->mAnimPlayer;
    int anim = critter->mResource;
    float time = animPlayer->getTime() - 0.016666668f;
    if (time < 0.0f) {
        time = 0.0f;
    }
    Vec was = animPlayer->getBonePositionAt(time, "m_fist", anim);
    Vec now = animPlayer->getBonePositionAt(animPlayer->getTime(), "m_fist", anim);
    Mat matrix;
    critter->getTransform(matrix);
    Vec to;
    Vec from;
    transformPoint(matrix, now, to);
    transformPoint(matrix, was, from);
    if (from.mZ != 0.0f) {
        if (!(from == to) &&
            sweepTree((BoxTree*)g_sim->things, critter, from, to, 0.0f, 0.2f, 0.2f, 0x10, &hit)) {
            Critter* player = getPlayer();
            if (distanceBetween(player->mPosition, to) < player->getRadius() ||
                hit.mThing->asCritter() == (int)getPlayer()) {
                return 1;
            }
        }
    }
    return 0;
}

// Punches the player, if nothing is in the way
class PunchTask : public AITask {
public:
    // 0x80048DB0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mAnimMode;
    /* 0x1C */ int mAnim;
};

// 0x800423D8
int PunchTask::step()
{
    if (getPlayer()->mInvulnerable) {
        mPhase = 2;
    }
    SweepHit hit;
    Critter* critter = mAI->mCritter;
    if (sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition, getPlayer()->mPosition, 0.0f, 0.15f, 0.15f, 0x10, &hit) &&
        hit.mThing != getPlayer()) {
        mPhase = 2;
    }
    if (mPhase == 0) {
        mAI->mCritter->playAnim(mAnim, mAnimMode);
        mPhase = 1;
    }
    if (mPhase == 1) {
        if (fistHitsPlayer(mAI)) {
            Critter* self = mAI->mCritter;
            int damage = getSpeciesDamage(self->mSpecies);
            getPlayer()->handleMessage(tempPtr(HitMessage(self, self->getCenter(), 0.0f, damage, -1, 0)));
            mPhase++;
            return 3;
        }
        if (mAI->mCritter->mAnimPlayer->getProgress() < 1.0f || (mAnimMode & 2)) {
            return 3;
        }
    }
    return 1;
}

// 0x80048DE0
void CritterAI::punch(int anim, int mode)
{
    PunchTask* task = new PunchTask;
    task->mPhase = 0;
    task->mAnim = anim;
    task->mAnimMode = mode;
    addTask(task);
}

// "spore": waits for the player, then blows gas at it until told to stop
class SporeTask : public AITask {
public:
    // 0x80048E50: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
};

// 0x800425EC
int SporeTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        ai->waitUntilGrounded();
        mPhase++;
        return 0;
    case 1:
        critter->playAnim(2, 2);
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    case 2:
        critter->playAnim(0x7B, 4);
        mPhase++;
        return 0;
    case 3: {
        int frame = critter->mSpecies->mChargeLengths[0];
        if (!(frame && critter->mAnimPlayer->getTime() * 60.0f < (float)frame)) {
            mPhase++;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_gas_new", critter->mSpecies->mName);
            CellPosition at = critter->mGuns[0]->mModel->getNodePosition("m_muzzle");
            DamageZone::make(name, &at, critter, 0, g_identity, 10.0f, 0.1f, 1.0f, 1.0f)->activate();
            return 3;
        }
        return 3;
    }
    case 4:
        if (ai->isAnimDone()) {
            ai->wait(60, 0);
            mPhase = 1;
            return 0;
        }
        return 3;
    case 5:
        ai->dropOthers();
        return 1;
    default:
        return 3;
    }
    mPhase++;
    return 0;
}

// 0x80048E80
void SporeTask::onResume()
{
    if (mAI->mCritter->mAIState) {
        mPhase = 5;
    }
}

// 0x80048EA0
void makeSpore(CritterAI* ai, const char* arg)
{
    SporeTask* task = new SporeTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 10.0f;
    }
    ai->mCritter->mAIState = 0;
    ai->addTask(task);
}

// "slavedriver": cracks the whip, and fights the player when it comes near
class SlaveDriverWhipTask : public AITask {
public:
    // 0x80048F3C: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ int mPhase;
};

// 0x8004284C
int SlaveDriverWhipTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->playAnimAndWait(0x86);
        mPhase = 1;
        return 0;
    case 1:
        ai->waitPlayerAway(20.0f);
        mPhase++;
        return 0;
    case 2:
        ai->fightInMelee(0x28, 0x86);
        return 0;
    }
    return 3;
}

// 0x80048F6C
void makeSlaveDriverWhip(CritterAI* ai, const char* arg)
{
    SlaveDriverWhipTask* task = new SlaveDriverWhipTask;
    task->unk14 = 1;
    task->mPhase = 0;
    ai->addTask(task);
}

// "zombie": shambles along the path (left, center or right) nearest the player, until the level
// variable "zombienode" says to stop
class ZombieTask : public AITask {
public:
    // 0x80048FD4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mTargetPoint;               // the point it goes to
    /* 0x1C */ Path* mLeftPath;   // left
    /* 0x20 */ Path* mRightPath;   // right
    /* 0x24 */ Path* mCenterPath;   // center
    /* 0x28 */ Path* mNearestPath;   // the nearest one
    /* 0x2C */ Path* mPath;   // the one it is on
    /* 0x30 */ SharedVarHandle mZombieNode;
};

// 0x8004299C
int ZombieTask::step()
{
    // NON-MATCHING: the original calls turnTowards (cases 5 and 9), which our draft inlines (see
    // its note); the rest follows the original's slots: `a`, `b` and the `Quat` are function-scope
    // variables assigned in the cases, and the loop's constants are hoisted above it
    CritterAI* ai = mAI;
    int done = 0;
    Vec pos = ai->mCritter->mPosition;
    Vec back;
    Vec ahead;
    Quat rot;
    for (;;) {
        switch (mPhase) {
        case 0:
            mAI->mCritter->playAnim(0x2A, 2);
            mPhase = 2;
            break;
        case 2:
            ahead = mPath->getPathPoint(mTargetPoint).mPosition;
            back = mNearestPath->getPathPoint(mTargetPoint).mPosition;
            back.mY = (back.mY + ahead.mY) * 0.5f;
            back.mX -= 7.0f;
            mAI->runTo(10.0f, 1.0f, back, 0);
            mPhase = 7;
            mPath = mNearestPath;
            return 0;
        case 3:
            mAI->runTo(10.0f, 2.0f, mNearestPath->getPathPoint(mTargetPoint).mPosition, 1);
            mPhase++;
            return 0;
        case 4:
            mAI->mCritter->playAnim(2, 2);
            mPhase++;
            break;
        case 5: {
            Critter* critter = mAI->mCritter;
            pos = getPlayer()->mPosition - critter->mPosition;
            pos[2] = 0.0f;
            rot = turnTowards(1000.0f, mAI->mCritter->getRotation(), pos, &done);
            ai->fall(rot);
            mPhase++;
            if (mZombieNode.get() != 0.0f) {
                mPhase = 8;
            }
            return 3;
        }
        case 6:
        case 7: {
            float leftDist = distanceBetween(mLeftPath->getPathPoint(9).mPosition, getPlayer()->mPosition);
            float centerDist = distanceBetween(mCenterPath->getPathPoint(9).mPosition, getPlayer()->mPosition);
            float rightDist = distanceBetween(mRightPath->getPathPoint(9).mPosition, getPlayer()->mPosition);
            mNearestPath = mCenterPath;
            if (leftDist < centerDist) {
                mNearestPath = mLeftPath;
            }
            if (rightDist < leftDist && rightDist < centerDist) {
                mNearestPath = mRightPath;
            }
            if (mPhase == 7) {
                mPhase = 3;
                mPath = mNearestPath;
                return 3;
            }
            mPhase = 5;
            if (mPath != mNearestPath) {
                mPhase = 0;
            }
            return 3;
        }
        case 8:
            ai->wait(randomInt(0, 60), 0);
            mPhase = 9;
            return 0;
        case 9: {
            pos.mX = randomInt(-10, 10);
            pos.mY = randomInt(-10, 10);
            pos[2] = 0.0f;
            rot = turnTowards(10000.0f, mAI->mCritter->getRotation(), pos, &done);
            ai->fall(rot);
            mAI->mCritter->playAnim(ai->pickAnimVariant(0xA5, 0), 2);
            return 1;
        }
        }
    }
}

// 0x80049004
void makeZombie(CritterAI* ai, const char* arg)
{
    ZombieTask* task = new ZombieTask;
    task->mPhase = 0;
    task->mLeftPath = findPath("zombiepathleft");
    task->mCenterPath = findPath("zombiepathcenter");
    task->mRightPath = findPath("zombiepathright");
    task->mPath = task->mNearestPath = task->mCenterPath;
    task->mTargetPoint = atoi(arg);
    task->mZombieNode.bind("zombienode", 0.0f);
    ai->addTask(task);
}

// "snipereject": idles; when the player comes near, gives up its honor coins and goes away
class SniperEjectTask : public AITask {
public:
    // 0x800490D4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80043040
int SniperEjectTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        ai->playAnimAndWait(2);
        mPhase = 1;
        return 0;
    case 1:
        ai->waitPlayerAway(20.0f);
        mPhase = 3;
        return 0;
    case 3: {
        PickupDesc drop;
        drop.mKind = findPickupKindName("honor_coin");
        drop.mOwner = (int)critter->mOwner.mList;
        drop.mOwnerIndex = critter->mOwnerIndex;
        drop.mPosition = critter->getCenter();
        drop.mRotation = critter->getRotation();
        drop.mZone = critter->mZone;
        ConfigTable cfg("controlSettings");
        int per = cfg.getInt("coinHonor", 2);
        int count = critter->mSpecies->mPickupCount;
        int need = (int)ceilf((getPlayer()->getMaxHonor() - getPlayer()->mHonor) / (float)per);
        if (need < count) {
            count = need;
        }
        for (int i = 0; i < count; i++) {
            new Pickup(drop, 0);
        }
        critter->despawn(0);
        return 1;
    }
    }
    return 3;
}

// 0x80049104
void makeSniperEject(CritterAI* ai, const char* arg)
{
    SniperEjectTask* task = new SniperEjectTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// Plays effects on the character for some frames, or until it is gone
class PlayEffectsTask : public AITask {
public:
    // 0x80049164: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ const char* mBone;  // the first effect's bone
    /* 0x1C */ const char* mBone2;  // the second effect's bone
    /* 0x20 */ EffectHandle mEffect;
    /* 0x2C */ EffectHandle mEffect2;
    /* 0x38 */ int unk38;
    /* 0x3C */ int mFramesLeft;
    /* 0x40 */ int mStartHealth;  // the character's health when it started
};

// 0x80043560
int PlayEffectsTask::step()
{
    Critter* critter = mAI->mCritter;
    Mat matrix;
    char unused[0x60];  // the original's frame has 0x60 bytes of locals after m that no instruction uses
    critter->getTransform(matrix);
    if (mPhase == 0) {
        if (mBone2) {
            mEffect2.setParentBone(mBone2);
        }
        if (mBone) {
            mEffect.setParentBone(mBone);
        }
    }
    if (--mFramesLeft < 0 || (critter->mFlags & 4)) {
        mPhase = 2;
    }
    if (mPhase == 2) {
        mEffect.stop(0);
        mEffect2.stop(0);
        return 1;
    }
    return 3;
}

// 0x800432F8
void CritterAI::playEffects(Critter* critter, const char* effect, const char* effect2, const char* bone,
                                 const char* bone2, int arg, int frames)
{
    // NON-MATCHING: r29 and r30 swapped between the second effect and the cell list's end
    PlayEffectsTask* task = new PlayEffectsTask;
    task->mPhase = 0;
    Mat matrix;
    Mat* matrixPtr = &matrix;
    PSMTX44Identity(matrixPtr->mValues);
    task->mBone = bone;
    task->mBone2 = bone2;
    if (effect) {
        CellList cells(getThingCell(critter));
        task->mEffect.startNamedSim(effect, &cells, 4, static_cast<EffectHost*>(critter), matrixPtr, -1);
    }
    if (effect2) {
        EffectHandle& effectRef = task->mEffect2;
        CellList cells(getThingCell(critter));
        effectRef.startNamedSim(effect2, &cells, 4, static_cast<EffectHost*>(critter), &matrix, -1);
    }
    task->unk38 = arg;
    task->mFramesLeft = frames;
    task->mStartHealth = critter->mHealth;
    addTask(task);
}

// "menu_idle": idles, and now and then plays a fidget
class MenuIdleTask : public AITask {
public:
    // 0x800491C0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mFidgetFrames;  // frames between fidgets, at least
};

// 0x80043624
int MenuIdleTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        mPhase = 1;
    case 1:
        ai->playIdle(1);
        mPhase++;
        return 3;
    case 2:
        ai->wait(randomInt(mFidgetFrames, mFidgetFrames * 2), 0);
        mPhase++;
        return 0;
    case 3:
        critter->playAnim(ai->pickAnimVariant(0xC, 0), 4);
        mPhase++;
    case 4:
        if (critter->mAnimPlayer->getProgress() == 1.0f) {
            mPhase = 1;
        }
        return 3;
    }
    return 3;
}

// 0x800491F0
void makeMenuIdle(CritterAI* ai, const char* arg)
{
    MenuIdleTask* task = new MenuIdleTask;
    if (strlen(arg) != 0) {
        task->mFidgetFrames = atoi(arg);
    } else {
        task->mFidgetFrames = 300;
    }
    task->mPhase = 0;
    ai->addTask(task);
}

// 0x800437A0
// "follow": "<path> [glued]": walks a path round and round, shooting now and then if it has a gun
void makeFollow(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 37 of 80 instructions differ,
    // starting before the call to strlcpy.
    Path* path;
    FixedString<0x104> name(arg);
    char* space = strchr(name.mText, ' ');
    FixedString<0x104> rest(space);
    FixedString<0x104> opt;
    if (strlen(rest.mText) != 0) {
        strlcpy(opt.mText, rest.mText + 1, 0x104);
    }
    (*(name.mText + strlen(name.mText) - strlen(rest.mText))) = 0;
    if (strlen(name.mText) != 0) {
        path = findPath(name.mText);
    }
    int glued = 0;
    if (strlen(opt.mText) != 0) {
        glued = strcmp(opt.mText, "glued") == 0;
    }
    if (path) {
        if (ai->mCritter->mGuns[0].get() != 0) {
            ai->flyAndShoot(path, glued);
        } else {
            ai->patrolPath(path);
        }
    }
}

// Walks a path round and round
class PatrolPathTask : public AITask {
public:
    // 0x80049280: the implicit destructor
    virtual int step();

    /* 0x14 */ int mTargetPoint;  // the point it goes to
    /* 0x18 */ Path* mPath;
};

// 0x800438E0
int PatrolPathTask::step()
{
    for (;;) {
        switch (mStep) {
        case 0:
            mAI->mCritter->playAnim(0x28, 2);
            mStep = 1;
            continue;
        case 1: {
            CritterAI* ai = mAI;
            CellPosition point = mPath->getPathPoint(mTargetPoint);
            ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
            mStep = 2;
            return 0;
        }
        case 2: {
            int count = mPath->getPointCount();
            mStep = 1;
            mTargetPoint = (mTargetPoint + 1) % count;
            continue;
        }
        default:
            continue;
        }
    }
}

// 0x800492B0
void CritterAI::patrolPath(Path* path)
{
    if (path) {
        PatrolPathTask* task = new PatrolPathTask;
        task->mTargetPoint = 0;
        task->mPath = path;
        addTask(task);
    }
}

// "fly": flies a path round and round
class FlyPathTask : public AITask {
public:
    // 0x8004931C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mTargetPoint;  // the point it goes to
    /* 0x18 */ int mPhase;
    /* 0x1C */ Path* mPath;
};

// 0x800439EC
int FlyPathTask::step()
{
    for (;;) {
        switch (mPhase) {
        case 0:
            mAI->mCritter->playAnim(0x28, 2);
            mPhase = 1;
            continue;
        case 1: {
            CritterAI* ai = mAI;
            CellPosition point = mPath->getPathPoint(mTargetPoint);
            ai->walkTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
            mPhase = 2;
            return 0;
        }
        case 2: {
            int count = mPath->getPointCount();
            mPhase = 1;
            mTargetPoint = (mTargetPoint + 1) % count;
            continue;
        }
        default:
            continue;
        }
    }
}

// 0x8004934C
void makeFly(CritterAI* ai, const char* arg)
{
    FlyPathTask* task = new FlyPathTask;
    task->mPhase = 0;
    task->mPath = findPath(arg);
    if (task->mPath) {
        ai->addTask(task);
    }
}

// Walks a path once
class WalkPathTask : public AITask {
public:
    // 0x800493C4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mTargetPoint;  // the point it goes to
    /* 0x18 */ Path* mPath;
};

// 0x80043AF8
int WalkPathTask::step()
{
    for (;;) {
        switch (mStep) {
        case 0:
            mAI->mCritter->playAnim(0x28, 2);
            mStep = 1;
            break;
        case 1: {
            CritterAI* ai = mAI;
            CellPosition point = mPath->getPathPoint(mTargetPoint);
            ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
            mStep = 2;
            return 0;
        }
        case 2: {
            if (mTargetPoint == mPath->getPointCount() - 1) {
                return 1;
            }
            int count = mPath->getPointCount();
            mStep = 0;
            mTargetPoint = (mTargetPoint + 1) % count;
            break;
        }
        }
    }
}

// 0x800493F4
void CritterAI::walkPath(Path* path)
{
    WalkPathTask* task = new WalkPathTask;
    task->mTargetPoint = 0;
    task->mPath = path;
    addTask(task);
}

// Runs to a point on the ground, giving up after a few frames without getting nearer, if asked
class RunToTask : public AITask {
public:
    // 0x8004945C: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ Vec mTarget;
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ int mGiveUp;
    /* 0x2C */ int mAnimBefore;
};

static int s_framesNotNearer = 0;  // frames without getting nearer

// 0x80043C38
int RunToTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 70 of 108 instructions differ
    // (ours has 2 fewer), starting before the call to turnTowards.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Species* params = critter->mSpecies;
    Vec delta = mTarget - critter->mPosition;
    delta[2] = 0.0f;
    float distSq = delta.mX * delta.mX + delta.mY * delta.mY + 0.0f;
    if (distSq > mNearEnough) {
        int done;
        Quat rot = mAI->turnAtSpeed(critter->getRotation(), delta, &done);
        float speed = critter->mScale * mSpeed;
        Vec move = rot.getYAxis() * speed;
        ai->moveWithGravity(rot, move, 1, 0);
        if (mGiveUp) {
            float deltaY = mTarget.mY - critter->mPosition.mY;
            float deltaX = mTarget.mX - critter->mPosition.mX;
            if (deltaX * deltaX + deltaY * deltaY + 0.0f >= distSq && 5 < ++s_framesNotNearer) {
                return 4;
            }
        }
        return 3;
    }
    return 4;
}

// 0x8004948C
void RunToTask::onSuspend()
{
    mAnimBefore = mAI->mCritter->mAnim;
}

// 0x800494A0
void RunToTask::onResume()
{
    mAI->mCritter->playAnim(mAnimBefore, 2);
}

// 0x800494D0
void CritterAI::runTo(float speed, float near, const Vec& to, int give_up)
{
    RunToTask* task = new RunToTask;
    task->mTarget = to;
    task->mSpeed = speed;
    task->mNearEnough = near;
    task->mGiveUp = give_up;
    addTask(task);
}

// Flies along a path, shooting now and then
class FlyAndShootTask : public AITask {
public:
    // 0x80049574: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mGlued;
    /* 0x1C */ Path* mPath;
};

// 0x80043DE8
int FlyAndShootTask::step()
{
    CritterAI* ai = mAI;
    for (;;) {
        switch (mStep) {
        case 0:
            if (mPath) {
                ai->patrolPath(mPath);
            }
            ai->split(this);
            ai->answerRescueCalls();
            ai->split(this);
            mStep = 1;
            break;
        case 1:
            ai->waitPlayerAway(15.0f);
            mStep = 2;
            return 0;
        case 2:
            if (randomInt(100) >= 51) {
                ai->suspendOthers();
                ai->shootAtPlayer(0x86, 0);
                mStep = 3;
                return 0;
            }
            mAI->wait(60, 0);
            return 0;
        case 3: {
            CritterAI* self = mAI;
            self->wait(self->mCritter->mGuns[0]->mType->mRefireDelay, 0);
            mStep = 1;
            return 0;
        }
        }
    }
}

// 0x800495A4
void CritterAI::flyAndShoot(Path* path, int glued)
{
    FlyAndShootTask* task = new FlyAndShootTask;
    task->mGlued = glued;
    task->mPath = path;
    task->mPhase = 0;
    addTask(task);
}

// Turns to face a point
class FacePointTask : public AITask {
public:
    // 0x80049614: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mPoint;
};

// 0x80044000
int FacePointTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 42 of 84 instructions differ
    // (ours has 3 more), starting before the call to turnAndPitchTowards.
    Critter* critter = mAI->mCritter;
    Species* params = critter->mSpecies;
    Vec delta = mPoint - critter->mPosition;
    delta[2] = 0.0f;
    int done = 1;
    Quat rot;
    if ((delta.mY * delta.mY) + (delta.mX * delta.mX) + 0.0f > 0.01f) {
        rot = turnAndPitchTowards(params->mTurnSpeed, critter->getRotation(), delta, &done);
    } else {
        rot = critter->getRotation();
    }
    mAI->fall(rot);
    if (done != 0) {
        return 1;
    }
    return 3;
}

// 0x80049644
void CritterAI::facePoint(const Vec& pos)
{
    FacePointTask* task = new FacePointTask;
    task->mPoint = pos;
    addTask(task);
}

// Turns to face where the player will be, maybe for a number of frames
class FacePlayerTask : public AITask {
public:
    // 0x800496C0: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mPoint;
    /* 0x20 */ int mCounted;    // counts the frames
    /* 0x24 */ int mFramesLeft;
    /* 0x28 */ char unk28[0x4];
    /* 0x2C */ int mPitchToo;    // pitches too
    /* 0x30 */ float mTurnSpeed;  // turning speed
    /* 0x34 */ float mLookAhead;  // how far ahead it looks, in seconds
};

// 0x80044144
void CritterAI::facePlayerAhead(float rate, float ahead, int count)
{
    FacePlayerTask* const task = new FacePlayerTask;
    const Vec& pos = getPlayer()->mPosition;
    Vec at = pos + getPlayer()->getVelocity() * ahead;
    task->mPoint = at;
    task->mCounted = count;
    task->mFramesLeft = 0;
    task->mPitchToo = 0;
    task->mTurnSpeed = rate;
    task->mLookAhead = ahead;
    addTask(task);
}

// 0x80044260
int FacePlayerTask::step()
{
    // NON-MATCHING: largely different code; the original calls turnTowards where ours inlines it;
    // ours calls fmodf, rotationFromAngles, getHeading where the original inlines it; the original's
    // stack frame is 0x48 bytes smaller; an if/else is laid out the other way round; 136 of 215
    // instructions differ (ours has 53 more), starting before the call to turnTowards.
    int done = 1;
    Critter* critter = mAI->mCritter;
    Vec delta = mPoint - critter->mPosition;
    if (mPitchToo == 0) {
        delta[2] = 0.0f;
    }
    Quat rot;
    if (delta.lengthSquared() > 0.01f) {
        if (mTurnSpeed == 0.0f) {
            mTurnSpeed = critter->mSpecies->mTurnSpeed;
        }
        rot = mPitchToo != 0 ? turnAndPitchTowards(mTurnSpeed, critter->getRotation(), delta, &done) : turnTowards(mTurnSpeed, critter->getRotation(), delta, &done);
    } else {
        rot = critter->getRotation();
    }
    mAI->fall(rot);
    if (done) {
        if (mCounted) {
            if (mFramesLeft < 1) {
                return 1;
            }
            mFramesLeft--;
        }
        float ahead = mLookAhead;
        Critter* player = getPlayer();
        mPoint = player->mPosition + player->getVelocity() * ahead;
    }
    return 3;
}

// 0x800496F0
void CritterAI::facePlayer(float rate, int frames)
{
    FacePlayerTask* task = new FacePlayerTask;
    task->mPoint = getPlayer()->mPosition;
    task->mCounted = 1;
    task->mFramesLeft = frames;
    task->mPitchToo = 0;
    task->mTurnSpeed = rate;
    addTask(task);
}

// 0x80049798
void CritterAI::facePlayerAndPitch(float rate, int frames)
{
    FacePlayerTask* task = new FacePlayerTask;
    task->mPoint = getPlayer()->mPosition;
    task->mFramesLeft = frames;
    task->mCounted = 1;
    task->mPitchToo = 1;
    task->mTurnSpeed = rate;
    addTask(task);
}

// Winds up a gun, and waits for the frame its shot comes out
class WindUpGunTask : public AITask {
public:
    // 0x80049840: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mGun;  // which gun
};

// 0x800444E8
int WindUpGunTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 50 of 73 instructions differ
    // (ours has 3 fewer), starting before the call to Gun::windUp.
    Critter* critter = mAI->mCritter;
    if (mPhase == 0 && critter->mGuns[mGun].get() && critter->mSpecies->mChargeLengths[mGun]) {
        critter->mGuns[mGun]->windUp();
        mPhase++;
    }
    if (mPhase == 1 && critter->mGuns[mGun].get()) {
        int frame = critter->mSpecies->mChargeLengths[mGun];
        if (frame) {
            if ((float)frame > critter->mAnimPlayer->getTime() * 60.0f) {
                return 3;
            }
            mPhase++;
        }
    }
    return 1;
}

// 0x80049870
void CritterAI::windUpGun(int gun)
{
    WindUpGunTask* task = new WindUpGunTask;
    task->mPhase = 0;
    task->mGun = gun;
    addTask(task);
}

// Turns to a target and shoots at it with a gun: straight, or lobbed
class ShootTargetTask : public AITask {
public:
    // 0x800498D8: the implicit destructor
    virtual int step();

    /* 0x14 */ WeakRef<Critter> mTarget;
    /* 0x1C */ int mPhase;
    /* 0x20 */ int mLobs;  // lobs it
    /* 0x24 */ int unk24;
    /* 0x28 */ int mGun;  // which gun
    /* 0x2C */ int mAnim;
    /* 0x30 */ int mMode;
    /* 0x34 */ Vec mShotVelocity;
};

// 0x8004460C
int ShootTargetTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes larger; an if/else is laid out the
    // other way round; 200 of 472 instructions differ (ours has 5 fewer), starting before the call
    // to Critter::playAnim.
    Critter* critter = mAI->mCritter;
    if (mPhase == 0) {
        critter->playAnim(mAnim, mMode);
        if (critter->mGuns[mGun].get()) {
            critter->mGuns[mGun]->windUp();
        }
        mPhase++;
    }
    if (mPhase == 1) {
        if (mTarget.get()) {
            CritterAI* ai = mAI;
            int done = 0;
            Vec delta = mTarget->mPosition - critter->mPosition;
            delta[2] = 0.0f;
            Quat rot = ai->turnAndPitchAtSpeed(critter->getRotation(), delta, &done);
            critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        }
        if (critter->mGuns[mGun].get()) {
            unsigned int frame = critter->mSpecies->mChargeLengths[mGun];
            if (frame && critter->mAnimPlayer->getTime() * 60.0f < (float)frame) {
                return 3;
            }
        }
        mPhase++;
        return 3;
    }
    if (mPhase == 2 && critter->mGuns[mGun].get()) {
        Gun* gun = critter->mGuns[mGun].get();
        CellPosition muzzle = gun->mModel->getNodePosition("m_muzzle");
        Critter* target = mTarget.get();
        if (target) {
            if (mLobs != 0) {
            Vec aimPoint = critter->localToWorld(Vec(0.0f, 30.0f, 60.0f));
            mShotVelocity = aimPoint - muzzle.mPosition;
            float dist = distanceBetween(getPlayer()->mPosition, critter->mPosition);
            float height = muzzle.mPosition.mZ - critter->mPosition.mZ;
            float speed = fastSqrt(fabsf(dist - (height + height)) * 50.0f / 0.809f);
            scaleToLength(mShotVelocity, speed);
        } else {
            mShotVelocity = target->mPosition - muzzle.mPosition;
            scaleToLength(mShotVelocity, critter->mGuns[mGun]->mType->mSpeed);
        }
        } else {
            Vec local = critter->worldToLocal(muzzle.mPosition);
            Vec aimPoint = critter->localToWorld(Vec(local.mX, 30.0f, local.mZ));
            mShotVelocity = aimPoint - muzzle.mPosition;
            float dist = distanceBetween(getPlayer()->mPosition, critter->mPosition);
            scaleToLength(mShotVelocity, dist);
            mShotVelocity.mZ = getPlayer()->mPosition.mZ - critter->mPosition.mZ;
            scaleToLength(mShotVelocity, critter->mGuns[mGun]->mType->mSpeed);
        }
        Gun* weapon = critter->mGuns[mGun].get();
        weapon->mProjectileVelocity = Vec(mShotVelocity);
        if (mLobs) {
            critter->mGuns[mGun]->mLobbed = 1;
        }
        if (unk24) {
            critter->mGuns[mGun]->mHoming = 1;
        }
        weapon = critter->mGuns[mGun].get();
        weapon->fn_v03();
        weapon->fn_v05();
    }
    mAI->waitAnim();
    return 1;
}

// 0x80049944
void CritterAI::shootTarget(Critter* target, int anim, int mode, int gun, int lob, int arg)
{
    ShootTargetTask* task = new ShootTargetTask;
    task->mTarget.attach(target);
    task->mLobs = lob;
    task->mPhase = 0;
    task->unk24 = arg;
    task->mGun = gun;
    task->mAnim = anim;
    task->mMode = mode;
    addTask(task);
}

// Strafes the player with a gun, sweeping its aim from side to side, for a while
class StrafeTask : public AITask {
public:
    // 0x80049A48: the implicit destructor
    // 0x80049AD0
    StrafeTask(CritterAI* ai) : mTimer(ai->Task::mManager, 5) {}
    virtual int step();

    /* 0x14 */ WeakRef<Critter> mTarget;
    /* 0x1C */ int mPhase;
    /* 0x20 */ int mGun;    // which gun
    /* 0x24 */ float mSweep;  // how far it sweeps, and which way
    /* 0x28 */ float mSwept;  // how far it has swept
    /* 0x2C */ float mShotsPerSecond;
    /* 0x30 */ float mDuration;  // how long it strafes
    /* 0x34 */ ScreenPoint mAim;  // on the ground (a two-float struct: the rotation assigns it whole)
    /* 0x3C */ FrameTimer mTimer;
};

// 0x80044D6C
int StrafeTask::step()
{
    // NON-MATCHING: 59 of 342 instructions differ (ours has 5 fewer), starting before the call to
    // CritterAI::facePlayerAhead.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    FrameTimer& timer = mTimer;
    if (timer.mState == 3 || critter->mAnim == 0x70) {
        return 1;
    }
    switch (mPhase) {
    case 0: {
        CellPosition muzzle = critter->mGuns[mGun]->mModel->getNodePosition("m_muzzle");
        Vec delta = Vec(getPlayer()->mPosition) - muzzle.mPosition;
        delta[2] = clampValue(delta[2], -2.0f, 2.0f);
        mPhase = 1;
        mAim.mX = delta.mX;
        mAim.mY = delta.mY;
        break;
    }
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mPhase = 2;
        return 0;
    case 2:
        timer.stopTimer();
        timer.startTimer(mDuration);
        critter->playAnim(0x7C, 2);
        mPhase = 3;
        break;
    case 3:
        ai->windUpGun(0);
        mPhase = 4;
        return 0;
    case 4: {
        Gun* gun = critter->mGuns[mGun].get();
        if (gun) {
            CellPosition muzzle = gun->mModel->getNodePosition("m_muzzle");
            Vec delta = getPlayer()->mPosition - muzzle.mPosition;
            delta[2] = clampValue(delta[2], -2.0f, 2.0f);
            Vec aim(mAim.mX, mAim.mY, delta.mZ);
            normalizeVec(aim);
            scaleToLength(aim, critter->mGuns[mGun]->mType->mSpeed);
            Gun* weapon = critter->mGuns[mGun].get();
            weapon->mProjectileVelocity = Vec(aim);
            weapon->fn_v03();
            weapon->fn_v05();
        }
        float angle;
        if (mSweep > 0.0f) {
            angle = critter->mSpecies->mTurnSpeed * 0.01667f;
        } else {
            angle = -critter->mSpecies->mTurnSpeed * 0.01667f;
        }
        mSwept += angle;
        if (mSweep > 0.0f && mSwept > mSweep) {
            mSweep = -mSweep;
        }
        if (mSweep < 0.0f && mSwept < mSweep) {
            mSweep = -mSweep;
        }
        angle *= 0.017453292f;
        float sine = sinf(angle);
        float cosine = cosf(angle);
        float aimX = mAim.mX;
        mAim = ScreenPoint(cosine * aimX - sine * mAim.mY, sine * aimX + cosine * mAim.mY);
        mPhase = 5;
        return 3;
    }
    case 5:
        ai->waitSeconds(1.0f / mShotsPerSecond, 0);
        mPhase = 3;
        return 0;
    }
    return 0;
}

// 0x80049B38
void CritterAI::strafe(float rate, float time, float sweep, Critter* target, int gun)
{
    StrafeTask* task = new StrafeTask(this);
    task->mTarget.attach(target);
    task->mPhase = 0;
    task->mShotsPerSecond = rate;
    task->mSweep = -sweep;
    task->mSwept = 0.0f;
    task->mGun = gun;
    task->mDuration = time;
    task->mTimer.startTimer(time);
    addTask(task);
}

// Shoots its gun into the air, twice
class ShootAirTask : public AITask {
public:
    // 0x80049C7C: the implicit destructor
    virtual int step();

    /* 0x14 */ WeakRef<Critter> unk14;
    /* 0x1C */ int mPhase;
};

// 0x800452C4
int ShootAirTask::step()
{
    if (mPhase == 0) {
        mAI->mCritter->playAnim(0x7B, 4);
        mAI->wait(0x55, 0);
        mPhase++;
        return 0;
    }
    Gun* gun = mAI->mCritter->mGuns[0].get();
    if (gun) {
        gun->fn_v04();
        gun->fn_v05();
    }
    mAI->wait(60, 0);
    return 1;
}

// 0x80049CE8
void CritterAI::shootAir()
{
    ShootAirTask* task = new ShootAirTask;
    task->mPhase = 0;
    addTask(task);
}

// Waits until the character's animation is done
class WaitAnimTask : public AITask {
public:
    // 0x80049D54: the implicit destructor
    virtual int step();
};

// 0x80049D84
void CritterAI::waitAnim()
{
    addTask(new WaitAnimTask);
}

// 0x80049DE0
int WaitAnimTask::step()
{
    if (mAI->isAnimDone()) {
        return 1;
    }
    return 3;
}

// Waits some frames, over and over
class WaitFramesLoopTask : public AITask {
public:
    // 0x80049E14: the implicit destructor
    virtual int step();

    /* 0x14 */ float mTime;
    /* 0x18 */ int mFrames;
};

// 0x80049E44
void CritterAI::waitFramesLoop(float time, int frames)
{
    WaitFramesLoopTask* task = new WaitFramesLoopTask;
    task->mTime = time;
    task->mFrames = frames;
    addTask(task);
}

// 0x80049EB8
int WaitFramesLoopTask::step()
{
    CritterAI* ai = mAI;
    for (;;) {
        switch (mStep) {
        case 0:
            mStep = 1;
            continue;
        case 1:
            ai->wait(mFrames, 0);
            mStep = 0;
            return 0;
        }
    }
}

// Walks to a point
class WalkToPointTask : public AITask {
public:
    // 0x80049F50: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ Vec mTarget;
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ int mAnimBefore;
    /* 0x2C */ int mStopsWhenStuck;    // stops when it can't move
};

// 0x800453EC
int WalkToPointTask::step()
{
    // NON-MATCHING: 48 of 97 instructions differ (ours has 1 more), starting before the call to
    // turnTowards.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Species* params = critter->mSpecies;
    Vec delta = mTarget - critter->mPosition;
    float distSq = delta.lengthSquared();
    if (distSq > mNearEnough) {
        if (distSq != 0.0f) {
            delta *= mSpeed * fastRsqrt(distSq);
        }
        int done;
        Quat rot = mAI->turnAtSpeed(critter->getRotation(), delta, &done);
        ai->CritterController::mVelocity = delta;
        if (!(ai->moveCritter(g_sim->scheduler->mScaledFrameTime, rot, delta, 1, 0) || mStopsWhenStuck == 0)) {
            return 1;
        }
        return 3;
    }
    return 1;
}

// 0x80049F80
void WalkToPointTask::onSuspend()
{
    mAnimBefore = mAI->mCritter->mAnim;
}

// 0x80049F94
void WalkToPointTask::onResume()
{
    mAI->mCritter->playAnim(mAnimBefore, 2);
}

// 0x80049FC4
void CritterAI::walkTo(float speed, float near, const Vec& to, int stop)
{
    WalkToPointTask* task = new WalkToPointTask;
    task->mTarget = to;
    task->mSpeed = speed;
    task->mNearEnough = near;
    task->mStopsWhenStuck = stop;
    addTask(task);
}

// Flies to a point
class FlyToPointTask : public AITask {
public:
    // 0x8004A068: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mTarget;
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ float mStartDistSq;
    /* 0x2C */ Vec mFrameStep;
    /* 0x38 */ float mDistLeft;  // squared
    /* 0x3C */ int mKeepsLevel;
};

// 0x8004556C
int FlyToPointTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 35 of 145 instructions differ (ours has 5 more), starting before the call to
    // turnTowards.
    Critter* critter = mAI->mCritter;
    Species* params = critter->mSpecies;
    mFrameStep = mTarget - critter->mPosition;
    mDistLeft = mFrameStep.lengthSquared();
    if (mDistLeft > mNearEnough) {
        scaleToLength(mFrameStep, mSpeed * g_sim->scheduler->mScaledFrameTime);
        int done;
        Quat rot;
        if (!mKeepsLevel) {
            rot = turnAndPitchTowards(params->mTurnSpeed, critter->getRotation(), mFrameStep, &done);
        } else {
            rot = mAI->turnAtSpeed(critter->getRotation(), mFrameStep, &done);
        }
        critter->moveTo(g_sim->scheduler->mScaledFrameTime, critter->mPosition + mFrameStep, rot);
        return 3;
    }
    return 1;
}

// 0x8004A098
void CritterAI::flyTo(float speed, float near, const Vec& to, int level)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 68 instructions differ
    // (ours has 3 fewer), starting before the call to __builtin_new.
    FlyToPointTask* task = new FlyToPointTask;
    task->mTarget = to;
    task->mSpeed = speed;
    task->mNearEnough = near;
    task->mDistLeft = 0.0f;
    task->mKeepsLevel = level;
    task->mStartDistSq = (to - mCritter->mPosition).lengthSquared();
    addTask(task);
}

// Plays an animation, moving the character by the animation's own motion
class RootMotionTask : public AITask {
public:
    // 0x8004A1A8: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int mAnim;
    /* 0x18 */ int mMode;
    /* 0x1C */ float mDistance;  // how far it moves, scaled
};

// 0x8004579C
int RootMotionTask::step()
{
    // NON-MATCHING: as aifactory.cpp's DroneFallTask, the velocity copy and two saved registers
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mStep == 0) {
        critter->playAnim(mAnim, mMode);
        mStep = 1;
    }
    if (!(ai->isAnimDone() == 0 && mStep < 2)) {
        return 1;
    }
    Vec move;
    Vec pos = critter->mPosition;
    Quat turn;
    critter->mAnimPlayer->getRootMotion(g_sim->scheduler->mScaledFrameTime, &move, &turn, 0);
    Vec velocity = move * 60.0f * mDistance;
    turn *= critter->getRotation();
    Mat matrix;
    turn.toMatrix(matrix);
    transformPoint(matrix, velocity, velocity);
    ai->CritterController::mVelocity = velocity;
    ai->moveCritter(g_sim->scheduler->mScaledFrameTime, turn, velocity, 1, 0);
    return 3;
}

// 0x8004A1D8
void RootMotionTask::onResume()
{
    mStep = 2;
}

// 0x8004A1E4
void CritterAI::rootMotion(int anim, int mode, float scale)
{
    RootMotionTask* task = new RootMotionTask;
    task->mAnim = anim;
    task->mMode = mode;
    task->mDistance = scale;
    addTask(task);
}

// Is knocked back, away from what hit it
class PushedBackTask : public AITask {
public:
    // 0x8004A260: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Critter* mWho;
};

// 0x80045930
int PushedBackTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 62 of 218 instructions differ
    // (ours has 1 more), starting before the call to MovementController::pickAnimVariant.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mPhase == 0) {
        critter->playAnim(ai->pickAnimVariant(0x70, 0), 4);
        mPhase++;
        if (critter->mKnockback != 0.0f) {
            Vec delta = mWho->mPosition - critter->mPosition;
            delta[2] = 0.0f;
            scaleToLength(delta, critter->mSpecies->mKnockback * critter->mKnockback);
            SweepHit hit;
            {
                Vec to = critter->mPosition - delta;
                float radius = critter->getRadius();
                if (sweepTree((BoxTree*)g_sim->things, 0, critter->mPosition, to, 0.0f, radius, radius, 0x2010, &hit)) {
                    float dist = distanceBetween(critter->mPosition, hit.mPoint);
                    if (dist < critter->mKnockback * critter->mSpecies->mKnockback) {
                        scaleToLength(delta, dist);
                    }
                }
            }
            Vec to = critter->mPosition - delta;
            critter->moveTo(0.0f, to, critter->getRotation());
            ai->fall(critter->getRotation());
        }
    } else if (mPhase == 1 && ai->isAnimDone()) {
        return 1;
    }
    return 3;
}

// 0x8004A290
void startPushedBack(CritterAI* ai, Critter* from)
{
    PushedBackTask* task = new PushedBackTask;
    task->mPhase = 0;
    task->mWho = from;
    ai->addTask(task);
}

// "ouch": reels from a hit, knocked back from the player, or dies
class OuchTask : public AITask {
public:
    // 0x8004A2F8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80045C94
int OuchTask::step()
{
    // NON-MATCHING: 41 of 258 instructions differ (ours has 1 more), starting before the call to
    // CritterAI::startBreakApart.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        if (critter->mInvulnerable == 0) {
            if (critter->mHealth == 0 && !(critter->mFlags & 0x1000000)) {
                ai->startBreakApart();
                return 1;
            }
            critter->playAnim(ai->pickAnimVariant(0x70, 0), 4);
            mPhase++;
        } else {
            if (critter->mAnim != 0x53) {
                return 1;
            }
            critter->playAnim(0xAC, 4);
            mPhase++;
        }
    case 1:
        if (critter->mKnockback != 0.0f) {
            Critter* player = getPlayer();
            Vec delta = player->mPosition - critter->mPosition;
            delta[2] = 0.0f;
            scaleToLength(delta, critter->mSpecies->mKnockback * critter->mKnockback);
            SweepHit hit;
            {
                Vec to = critter->mPosition - delta;
                float radius = critter->getRadius();
                if (sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition, to, 0.0f, radius, radius, 0x10, &hit)) {
                    float dist = distanceBetween(critter->mPosition, hit.mPoint);
                    if (dist < critter->mKnockback * critter->mSpecies->mKnockback) {
                        scaleToLength(delta, dist);
                    }
                }
            }
            Vec to = critter->mPosition - delta;
            critter->moveTo(0.0f, to, critter->getRotation());
            ai->fall(critter->getRotation());
            mPhase++;
            return 3;
        }
        critter->mFlashTime = 0x14;
        mPhase = 2;
    case 2:
        if (mAI->isAnimDone()) {
            mPhase++;
        }
        return 3;
    case 3:
        return 1;
    }
    return 1;
}

// 0x8004A328
void makeOuch(CritterAI* ai, const char* arg)
{
    OuchTask* task = new OuchTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// Stops blocking
class StopBlockingTask : public AITask {
public:
    // 0x8004A388: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x8004A3B8
void CritterAI::stopBlocking(int arg)
{
    StopBlockingTask* task = new StopBlockingTask;
    task->unk14 = arg;
    addTask(task);
}

// 0x8004A41C
int StopBlockingTask::step()
{
    mAI->mCritter->mInvulnerable = 0;
    return 1;
}

// Dies: breaks apart (or explodes), maybe drops its pickups, and goes away
class BreakApartTask : public AITask {
public:
    // 0x8004A434: the implicit destructor
    virtual int step();

    /* 0x014 */ Vec unk14[4];
    /* 0x044 */ char unk44[0x20C];
    /* 0x250 */ int mFramesLeft;
    /* 0x254 */ EffectHandle mEffect;
    /* 0x260 */ float mFadeStep;
    /* 0x264 */ int mPhase;
};

// 0x80046098
void CritterAI::startBreakApart()
{
    BreakApartTask* task = new BreakApartTask;
    float valueA = mCritter->mOpacity / 60.0f;
    task->mPhase = 0;
    task->mFramesLeft = 1;
    task->mFadeStep = valueA * 0.75f;
    addTask(task);
}

// 0x8004613C
int BreakApartTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 90 of 322 instructions differ
    // (ours has 2 more), starting before the call to sprintf.
    Critter* critter = mAI->mCritter;
    if (mPhase == 0) {
        Vec pos = critter->mPosition;
        char name[256];
        sprintf(name, "characters/%s/fx/fx_break", critter->mSpecies->mName);
        Mat matrix;
        if (findNodeResource(name, 0)) {
            pos.mZ -= critter->getRadius() * critter->mSpecies->mCollisionAspectRatio;
            critter->getRotation().toTransform(pos, matrix);
            scaleRows(matrix, critter->mSpecies->mDefaultScale);
            CellList cells(getThingCell(critter));
            mEffect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
        } else {
            critter->getRotation().toTransform(pos, matrix);
            CellList cells(getThingCell(critter));
            mEffect.startNamedSim("fx/fx_explode1", &cells, 0, 0, &matrix, -1);
        }
        critter->setGun(0, 0);
        mPhase++;
    }
    if (--mFramesLeft < 1) {
        if (randomInt(1, 1)) {
            PickupDesc drop;
            drop.mKind = findPickupKindName(critter->mSpecies->mPickupType);
            if (drop.mKind) {
                drop.mOwner = (int)critter->mOwner.mList;
                drop.mOwnerIndex = critter->mOwnerIndex;
                drop.mPosition = critter->getCenter();
                drop.mRotation = critter->getRotation();
                drop.mTellOwner = 0;
                drop.mZone = critter->mZone;
                if (strcmp(drop.mKind, "honor_coin") == 0) {
                    ConfigTable cfg("controlSettings");
                    int per = cfg.getInt("coinHonor", 2);
                    int count = critter->mSpecies->mPickupCount;
                    int need = (int)ceilf((getPlayer()->getMaxHonor() - getPlayer()->mHonor) / (float)per);
                    if (need < count) {
                        count = need;
                    }
                    for (int i = 0; i < count; i++) {
                        new Pickup(drop, 0);
                    }
                } else {
                    new Pickup(drop, 0);
                }
            }
        }
        critter->despawn(0);
    }
    return 3;
}

// The rez/derez effect's material (nothing in the game uses it; a copy of the inline in
// jackmain/aimonsters.cpp): a material description
// (elem/mud/material.h's MaterialDef) after 0x14 bytes, declared again here with copies of the
// self-relative pointer and the coordinate pair (material.h's are written differently and don't
// give this code).

// A pointer stored as an offset from itself (1 for none)
struct RezPtr {
    RezPtr(const char* target)
    {
        if (target) {
            mOffset = target - (const char*)this;
        } else {
            mOffset = 1;
        }
    }
    const char* get() const { return (const char*)this + mOffset; }
    const char* getOrNull() const
    {
        return mOffset == 1 ? 0 : get();
    }
    RezPtr& operator=(const RezPtr& other)
    {
        const char* target = other.getOrNull();
        if (target) {
            mOffset = target - (const char*)this;
        } else {
            mOffset = 1;
        }
        return *this;
    }

    /* 0x00 */ int mOffset;
};

// A pair of floats copied whole (a texture coordinate pair)
struct RezPair {
    RezPair() {}
    RezPair(float u, float v) : mU(u), mV(v) {}
    RezPair(const RezPair& other) : mU(other.mU), mV(other.mV) {}

    /* 0x00 */ float mU;
    /* 0x04 */ float mV;
};

// Its texture layer (MaterialLayer)
struct RezLayer {
    /* 0x00 */ int mByName;
    /* 0x04 */ RezPtr mTexture;  // the noise texture
    /* 0x08 */ float mFrameSpeed;
    /* 0x0C */ float mFrame;
    /* 0x10 */ int mCoordMode;
    /* 0x14 */ int mFlags;
    /* 0x18 */ float mScale;
    /* 0x1C */ float mRotation;
    /* 0x20 */ RezPair mOffset;
    /* 0x28 */ RezPair mScroll;
    /* 0x30 */ char unk30[0x4];
    /* 0x34 */ int mMatrixMode;
};

struct RezMaterial {
    void setDefaults();

    /* 0x00 */ char unk0[0x14];
    // (MaterialDef from here)
    /* 0x14 */ int mMoves;
    /* 0x18 */ int mType;
    /* 0x1C */ Vec mSecondColor;
    /* 0x28 */ Vec mFirstColor;
    /* 0x34 */ Vec mColor3;  // MaterialColors::unk18
    /* 0x40 */ Vec mThirdColor;
    /* 0x4C */ float mColorValue;  // MaterialColors::unk30
    /* 0x50 */ int mFlags;
    /* 0x54 */ float mAlpha;
    /* 0x58 */ int unk58;  // MaterialDef::unk44
    /* 0x5C */ float unk5C;  // MaterialDef::unk48
    /* 0x60 */ int mOpaqueMode;
    /* 0x64 */ int mBlendMode;
    /* 0x68 */ int mLayerCount;
    /* 0x6C */ RezLayer mLayer;
};

extern Vec g_whiteF;
extern Vec g_blackF;

// 0x8004663C
void RezMaterial::setDefaults()
{
    mType = 0;
    mMoves = 1;
    mSecondColor = Vec(*(const Vec*)&g_whiteF);
    mThirdColor = Vec(*(const Vec*)&g_blackF);
    mFirstColor = mThirdColor;
    mColor3 = mFirstColor;
    mColorValue = 0.0f;
    unk5C = 0.5f;
    unk58 = 5;
    mBlendMode = 500;
    mFlags = 0;
    mAlpha = 1.0f;
    mOpaqueMode = 0;
    mLayerCount = 1;
    RezLayer& layer = mLayer;
    layer.mScale = 1.0f;
    layer.mFrame = 0.0f;
    layer.mFrameSpeed = 0.0f;
    layer.mRotation = 0.0f;
    layer.mOffset = layer.mScroll = RezPair(0.0f, 0.0f);
    layer.mMatrixMode = 0;
    layer.mFlags = 0;
    layer.mCoordMode = 0;
    layer.mFrame = 0.0f;
    layer.mFrameSpeed = 30.0f;
    layer.mByName = 1;
    layer.mTexture = RezPtr("interface/rez_derez/noise_000.tif");
}

// Waits for a rescue call with an id near the character
class WaitRescueCallTask : public AITask {
public:
    // 0x8004A484: the implicit destructor
    virtual int step();

    /* 0x14 */ int mId;
};

// 0x8004A4B4
void CritterAI::waitRescueCall(int id)
{
    WaitRescueCallTask* task = new WaitRescueCallTask;
    task->mId = id;
    addTask(task);
}

static inline float squaredDistance(const Vec& from, const Vec& to)  // squared distance
{
    float deltaX = from.mX - to.mX;
    float deltaY = from.mY - to.mY;
    float deltaZ = from.mZ - to.mZ;
    return deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
}

// 0x8004A518
int WaitRescueCallTask::step()
{
    // NON-MATCHING: only the constant's place in .rodata differs (the unit's constants are out of
    // order: function order)
    Critter* critter = mAI->mCritter;
    float radius = 1.0f;
    CallBoard& callBoard = g_callBoard;
    if (callBoard.mCalls.begin() == callBoard.mCalls.end()) {
        return 3;
    }
    RescueCall* call;
    while ((call = g_callBoard.nextCall()) != 0) {
        if (call->mId == mId && squaredDistance(call->mPoint, critter->mPosition) < radius) {
            return 1;
        }
    }
    return 3;
}

// Answers a rescue call it can see: shoots, then runs to whoever called
class AnswerRescueTask : public AITask {
public:
    // 0x8004A5E8: the implicit destructor
    virtual int step();
};

// 0x8004A618
void CritterAI::answerRescue()
{
    addTask(new AnswerRescueTask);
}

// 0x800467F0
int AnswerRescueTask::step()
{
    // NON-MATCHING: 109 of 171 instructions differ (ours has 6 fewer), starting before the call to
    // CallBoard::getCurrent.
    RescueCall* call = g_callBoard.getCurrent();
    if (!call) {
        return 1;
    }
    if (mAI == call->mCaller) {
        return 1;
    }
    Critter* critter = mAI->mCritter;
    Critter* player = getPlayer();
    int sees = 0;
    float deltaX = critter->mPosition.mX - player->mPosition.mX;
    float deltaZ = critter->mPosition.mZ - player->mPosition.mZ;
    float deltaY = critter->mPosition.mY - player->mPosition.mY;
    Vec side = getPlayer()->getRotation().getXAxis();
    if ((deltaX * side.mX) + (deltaZ * side.mZ) + side.mY * deltaY <= 0.0f) {
        Vec otherSide = -getPlayer()->getRotation().getXAxis();
        if (otherSide.mZ * deltaZ + otherSide.mX * deltaX + deltaY * otherSide.mY <= 0.0f) {
            goto done;
        }
    }
    sees = 1;
done:
    if (sees) {
        CritterAI* ai = mAI;
        ai->mCritter->playAnim(0x2A, 2);
        ai->suspendOthers();
        ai->shootAtPlayer(0x86, 0);
        Vec to = call->mPoint;
        if (isClear(mAI->mCritter, to) == 1) {
            ai->runTo(mAI->mCritter->mSpecies->mRunSpeed, 4.0f, call->mPoint, 1);
            g_callBoard.removeCurrent();
        }
    }
    return 1;
}

// Calls for rescue when hit, and waits for help
class CallForRescueTask : public AITask {
public:
    // 0x8004A674: the implicit destructor
    virtual int step();
};

// 0x8004A6A4
void CritterAI::callForRescue()
{
    addTask(new CallForRescueTask);
}

// 0x80046A9C
int CallForRescueTask::step()
{
    // NON-MATCHING: the original calls CritterAI::startBreakApart where ours inlines it; ours
    // calls CritterAI::addTask, __14Class_800FE1A0 where the original inlines it; the
    // original's stack frame is 0x10 bytes larger; 72 of 150 instructions differ (ours has 21
    // more), starting before the call to Critter::takeDamage.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mStep == 0) {
        if (critter->mInvulnerable == 0) {
            critter->mInvulnerable = 1;
            critter->takeDamage(1);
            if (critter->mHealth == 0 && !(critter->mFlags & 0x1000000)) {
                ai->startBreakApart();
                return 0;
            }
            g_callBoard.fn_8008F984(ai);
            g_callBoard.fn_8008FDA0(ai);
            critter->playAnim(0x71, 4);
            ai->waitAnim();
            mStep++;
            return 0;
        }
    } else {
        if (mStep != 1) {
            return 1;
        }
        ai->stopBlocking(0);
        ai->wait(0x1E, 0);
        ai->split(this);
        ai->sidestep();
        ai->facePoint(getPlayer()->mPosition);
    }
    return 1;
}

// 0x80046CA0
// Sidesteps, left or right, if there is room
void CritterAI::sidestep()
{
    // NON-MATCHING: 48 of 157 instructions differ (ours has 11 fewer), starting before the call to
    // randomInt.
    Critter* critter = mCritter;
    Vec pos = critter->mPosition;
    Vec off;
    if (randomInt(1) != 0) {
        off = -critter->getRotation().getXAxis() * 1.5f;
    } else {
        off = critter->getRotation().getXAxis() * 1.5f;
    }
    Vec to = off + pos;
    if (isClear(critter, to)) {
        critter->playAnim(0x2A, 2);
        runTo(critter->mSpecies->mRunSpeed, 1.0f, to, 0);
    }
}

// 0x80046F14
// Whether nothing is under or over a point
int isClear(Critter* critter, const Vec& pos)
{
    Vec from = pos;
    Vec to = pos;
    from[2] += 3.0f;
    to[2] -= 3.0f;
    SweepHit hit;
    return sweepTree((BoxTree*)g_sim->things, critter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) ^ 1;
}

// Answers rescue calls
class AnswerRescueCallsTask : public AITask {
public:
    // 0x8004A700: the implicit destructor
    virtual int step();
};

// 0x8004A730
void CritterAI::answerRescueCalls()
{
    addTask(new AnswerRescueCallsTask);
}

// 0x8004A78C
int AnswerRescueCallsTask::step()
{
    mAI->answerRescue();
    mAI->waitRescueCall(0);
    return 0;
}

static int s_ropeStillFrames = 0;  // frames the rope didn't move

// "pullrope": walks on the spot, pulling a rope, until it has been stuck for a while
class PullRopeTask : public AITask {
public:
    // 0x8004A828: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80046FEC
int PullRopeTask::step()
{
    CritterAI* ai = mAI;
    if (mPhase == 0) {
        ai->mCritter->playAnim(0x28, 2);
        mPhase = 1;
    }
    if (mPhase == 1) {
        if (!ai->moveWithGravity(mAI->mCritter->getRotation(), Vec(0.0f, 0.0f, 0.0f), 1, 0)) {
            s_ropeStillFrames++;
        }
        if (100 < s_ropeStillFrames) {
            mPhase = 2;
        }
        return 3;
    }
    return 5;
}

// 0x8004A858
void makePullRope(CritterAI* ai, const char* arg)
{
    PullRopeTask* task = new PullRopeTask;
    task->mPhase = 0;
    ai->addTask(task);
}

JACK_BEHAVIOUR("sniper", makeSniper);
JACK_BEHAVIOUR("guard", makeGuard);
JACK_BEHAVIOUR("patrol", makePatrol);
JACK_BEHAVIOUR("sniperflee", makeSniperFlee);
JACK_BEHAVIOUR("snipereject", makeSniperEject);
JACK_BEHAVIOUR("spore", makeSpore);
JACK_BEHAVIOUR("rescueme", makeRescueMe);
JACK_BEHAVIOUR("menu_idle", makeMenuIdle);
JACK_BEHAVIOUR("follow", makeFollow);
JACK_BEHAVIOUR("fly", makeFly);
JACK_BEHAVIOUR("chaseplayer", makeGuard);
JACK_BEHAVIOUR("chaseplayer2", makeGuard);
JACK_BEHAVIOUR("chaseplayerpath", makePatrol);
JACK_BEHAVIOUR("pullrope", makePullRope);
JACK_BEHAVIOUR("slavedriver", makeSlaveDriverWhip);
JACK_BEHAVIOUR("zombie", makeZombie);
JACK_BEHAVIOUR("ouch", makeOuch);
JACK_BEHAVIOUR("message", defaultMessageHandler);

CallBoard g_callBoard;  // the rescue calls

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

inline void* findNodeResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), set);
}

#include "elem/unk_static88.h"
