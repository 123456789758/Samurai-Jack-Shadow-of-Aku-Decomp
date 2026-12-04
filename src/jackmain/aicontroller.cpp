#line 2 "c:/ad/jack/src/jackmain/aicontroller.cpp"
// The file name is made up (the original's isn't known).
// The enemies' AI controller (CritterAI) and its basic behaviour tasks: waiting, turning, walking,
// running and flying to a point, following paths, shooting, guarding, patrolling, snipers, the
// zombies' paths and the rescue and menu behaviours, with the factories and the default message
// handler registered by name. The names are made up, and the unmatched functions keep their address
// names.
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
inline void* findNodeResource(const char* name, ResourceSet* a);  // a 'node' resource
int fn_8001DB2C(float r, Critter* c, const char* bone, int a);  // jackmain/aicombat.cpp
void scaleRows(Mat& m, float s);  // scale (elem/bent/vecmath.cpp)
int getSpeciesDamage(Species* p);  // its damage (jackmain/species.cpp)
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

    /* 0x18 */ GunType* unk18;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ AttachedEffect* unk24;
    /* 0x28 */ char unk28[0x8];
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ int unk40;
};

// A pickup's description (jackmain/pignodes.cpp)
struct PickupDesc {
    PickupDesc();
    ~PickupDesc();

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ const char* mKind;
    /* 0x10 */ char unk10[0x4];
    /* 0x14 */ void* unk14;  // its cell
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Vec unk1C;
    /* 0x28 */ Quat unk28;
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
            critter->fn_8006B858(1);
        }
        break;
    case 0x1E:
        if (critter->mSpecies->mCanGuard) {
            critter->fn_8006B858(0);
        }
        break;
    case 3: {
        const HitMessage* hit = (const HitMessage*)msg;
        if (critter->unk1B8 == 0) {
            critter->takeDamage((int)critter->adjustDamage((float)hit->mKind, hit->unk1C));
            critter->setKnockback(hit->mDamage);
        } else {
            critter->setKnockback(hit->mDamage * 0.25f);
        }
        makeOuch(ai, 0);
        break;
    }
    case 0x28:
        critter->setKnockback(*(const float*)&msg[2]);
        startPushedBack(ai, (Critter*)msg[3]);
        break;
    }
}

// Turns from a rotation towards a direction, at most rate degrees per second; says whether it
// got there
static inline float fn_8003F3B0_inline(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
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
    return rotationFromAngles(cur + fn_8003F3B0_inline(dist, -step, step), 0.0f, 0.0f);
}

// The same, turning and pitching
Quat fn_8003F4E4(float rate, const Quat& from, const Vec& dir, int* done)
{
    // NON-MATCHING: register allocation: the original copies the pitch difference into a
    // register of its own (`fmr f11, f1`) before the clamps and swaps the saved registers of
    // the result slot and `done`
    float step = rate * (g_sim->scheduler->mScaledFrameTime * 0.017453292f);
    float h = getHeading(dir);
    float ch = getHeading(from);
    float dh = wrapValue(h - ch, -3.1415927f, 3.1415927f);
    float p = getPitch(dir);
    float cp = getPitch(from);
    float dp = wrapValue(p - cp, -3.1415927f, 3.1415927f);
    *done = fabsf(dh) <= step && fabsf(dp) <= step;
    float th = fn_8003F3B0_inline(dh, -step, step);
    float tp = fn_8003F3B0_inline(dp, -step, step);
    return rotationFromAngles(ch + th, cp + tp, 0.0f);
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
    return fn_80149624((BoxTree*)g_sim->things, critter, from, to, 0.0f, radius, radius, mask, hit);
}

// 0x80047740
// Sweeps a sphere from one point to another
int sweepSphere(const Vec& from, float radius, const Vec& to, SweepHit* hit)
{
    return fn_80149624((BoxTree*)g_sim->things, 0, from, to, 0.0f, radius, radius, 0x2010, hit);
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
    ai->fn_80005318(ai->mCritter->getRotation());
    if (!(ai->getGround() || ai->unk7C)) {
        return 3;
    }
    return 1;
}

// Plays an animation (once the character stands on something, unless told not to wait)
class GroundedAnimTask : public AITask {
public:
    // 0x800478AC: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
};

// 0x8003F694
int GroundedAnimTask::step()
{
    CritterAI* ai = mAI;
    if (unk18 == 0) {
        ai->waitUntilGrounded();
    }
    Critter* critter = mAI->mCritter;
    if (critter->mSpecies->mAnims[unk14] != 0) {
        critter->playAnim(unk14, 2);
    } else {
        critter->playAnim(ai->fn_80005A98(1, 0), 2);
    }
    return 1;
}

// 0x800478DC
void CritterAI::playAnimAndWait(int anim)
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->unk14 = anim;
    task->unk18 = 0;
    addTask(task);
}

// 0x80047944
void CritterAI::fn_80047944()
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->unk14 = fn_80005A98(1, 0);
    task->unk18 = 0;
    addTask(task);
}

// 0x800479B8
void CritterAI::fn_800479B8()
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->unk14 = fn_80005A98(1, 0);
    task->unk18 = 0;
    addTask(task);
}

// 0x80047A2C
void CritterAI::fn_80047A2C(int now)
{
    GroundedAnimTask* task = new GroundedAnimTask;
    task->unk14 = fn_80005A98(1, 0);
    task->unk18 = now;
    addTask(task);
}

// Waits to be rescued: idles until the level variable "rescuenode" says so
class WaitRescueTask : public AITask {
public:
    // 0x80047AA4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mIdleAnim;
    /* 0x1C */ float mRescueValue;  // the value that means it
    /* 0x20 */ SharedVarHandle unk20;
};

// 0x8003F754
int WaitRescueTask::step()
{
    CritterAI* ai = mAI;
    if (unk14 == 0) {
        ai->mCritter->playAnim(mIdleAnim, 2);
        ai->waitUntilGrounded();
        unk14++;
        return 0;
    } else if (unk14 == 1) {
        ai->wait(randomInt(0, 10), 0);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->wait(randomInt(0, 60), 0);
        unk14++;
        return 0;
    }
    if (unk14 == 3 && unk20.get() == mRescueValue) {
        mAI->mCritter->playAnim(ai->fn_80005A98(0xA5, 0), 2);
        return 1;
    }
    return 3;
}

// 0x80047AD4
void makeRescueMe(CritterAI* ai, const char* arg)
{
    WaitRescueTask* task = new WaitRescueTask;
    task->unk14 = 0;
    task->mIdleAnim = ai->fn_80005A98(1, 0);
    task->mRescueValue = atof(arg);
    task->unk20.bind("rescuenode", 0.0f);
    ai->addTask(task);
}

// Waits some seconds (and tells the node "WaitSecondMission" when started, if asked)
class WaitSecondsTask : public AITask {
public:
    // 0x80047B7C: the implicit destructor
    virtual int step();
    virtual void onSuspend();

    /* 0x14 */ float unk14;
    /* 0x18 */ int unk18;
};

// 0x80047BAC
void WaitSecondsTask::onSuspend()
{
    if (unk18) {
        sendStackEvent(mStack, (int)"WaitSecondMission");
    }
}

// 0x80047BE4
void CritterAI::waitSeconds(float secs, int tell)
{
    WaitSecondsTask* task = new WaitSecondsTask;
    task->unk14 = secs;
    task->unk18 = tell;
    addTask(task);
}

// 0x80047C58
int WaitSecondsTask::step()
{
    if (unk14 > 0.0f) {
        unk14 -= mAI->Task::mManager->mScaledFrameTime;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
};

// 0x80047CC4
void WaitFramesTask::onSuspend()
{
    if (unk18) {
        sendStackEvent(mStack, (int)"WaitMission");
    }
}

// 0x80047CFC
void CritterAI::wait(int frames, int tell)
{
    WaitFramesTask* task = new WaitFramesTask;
    task->unk14 = frames;
    task->unk18 = tell;
    addTask(task);
}

// 0x80047D68
int WaitFramesTask::step()
{
    if (unk14 >= 1) {
        unk14--;
        return 3;
    }
    return 1;
}

// Waits a random number of frames
class WaitRandomTask : public AITask {
public:
    // 0x80047D90: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x80047DC0
void CritterAI::waitRandom(int lo, int hi)
{
    WaitRandomTask* task = new WaitRandomTask;
    task->unk14 = randomInt(lo, hi);
    addTask(task);
}

// 0x80047E34
int WaitRandomTask::step()
{
    if (unk14 >= 1) {
        unk14--;
        return 3;
    }
    return 1;
}

// Waits while the player is near, then as long as the player would need to come back
class WaitPlayerAwayTask : public AITask {
public:
    // 0x80047E5C: the implicit destructor
    virtual int step();

    /* 0x14 */ float unk14;
};

int WaitPlayerAwayTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 7 of 76 instructions differ (ours has 1 fewer), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(ai->mCritter->mPosition, p->mPosition);
    if (d <= unk14) {
        return 1;
    }
    float t = d / (p->mSpecies->mRunSpeed + 10.0f);
    if (t < 0.1f) {
        t = 0.1f;
    }
    t *= 60.0f;
    ai->wait((int)t, 0);
    return 0;
}

// 0x80047E8C
void CritterAI::waitPlayerAway(float radius)
{
    WaitPlayerAwayTask* task = new WaitPlayerAwayTask;
    task->unk14 = radius;
    addTask(task);
}

// The same, from a point
class WaitPlayerAwayFromTask : public AITask {
public:
    // 0x80047EF8: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec unk14;
    /* 0x20 */ float unk20;
};

int WaitPlayerAwayFromTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x7e8` where
    // ours has `bge fn_801849B8__14Class_8003F998+0xb8` near the call to __builtin_new.
    Critter* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(unk14, p->mPosition);
    if (d <= unk20) {
        return 1;
    }
    float t = d / (p->mSpecies->mRunSpeed + 10.0f);
    if (t < 0.1f) {
        t = 0.1f;
    }
    CritterAI* ai = mAI;
    t *= 60.0f;
    ai->wait((int)t, 0);
    return 0;
}

// 0x80047F28
void CritterAI::waitPlayerAwayFrom(float radius, const Vec& pos)
{
    WaitPlayerAwayFromTask* task = new WaitPlayerAwayFromTask;
    task->unk14 = pos;
    task->unk20 = radius;
    addTask(task);
}

// Waits a second at a time while the player is near
class WaitWhilePlayerNearTask : public AITask {
public:
    // 0x80047FB4: the implicit destructor
    virtual int step();

    /* 0x14 */ float unk14;
};

// 0x8003FAC4
int WaitWhilePlayerNearTask::step()
{
    CritterAI* ai = mAI;
    float dist = fn_vecops_inline3(ai->mCritter->mPosition, fn_8000E4D0_inline()->mPosition);
    if (dist > unk14) {
        return 1;
    }
    ai->wait(60, 0);
    return 0;
}

// 0x80047FE4
void CritterAI::waitWhilePlayerNear(float radius)
{
    WaitWhilePlayerNearTask* task = new WaitWhilePlayerNearTask;
    task->unk14 = radius;
    addTask(task);
}

// Walks back home
class WalkHomeTask : public AITask {
public:
    // 0x80048050: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x8003FBAC
int WalkHomeTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk14) {
    case 0: {
        critter->playAnim(0x28, 2);
        HomePoint* homePoint = (HomePoint*)critter->mOwner.mList;
        if (!homePoint) {
            return 1;
        }
        Vec pos = homePoint->fn_v01(0);
        ai->runTo(critter->mSpecies->mWalkSpeed, 0.5f, pos, 0);
        unk14++;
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
    task->unk14 = 0;
    addTask(task);
}

// Shoots at the player with one of its guns, if it has a clear shot
class ShootAtPlayerTask : public AITask {
public:
    // 0x800480E0: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mAnim;
    /* 0x1C */ int mGun;  // which gun
};

int ShootAtPlayerTask::step()
{
    // NON-MATCHING: the sweep call's arguments are set in another order (the original sets the
    // radius before r5 and r6).
    int gun = 0;
    Critter* c = mAI->mCritter;
    if (unk14 == 0) {
        mAI->facePoint(Vec(fn_8000E4D0_inline()->mPosition));
        unk14 = 1;
        return 3;
    }
    if (unk14 == 1) {
        switch (mGun) {
        case 1:
            unk14 = 3;
            break;
        case 3:
            gun = 1;
            if (c->mGuns[1].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 4:
            gun = 2;
            if (c->mGuns[2].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 5:
            gun = 3;
            if (c->mGuns[3].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 6:
            gun = 4;
            if (c->mGuns[4].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 2:
        default:
            unk14 = mAI->mCritter->mGuns[0].get() ? 2 : 3;
            break;
        }
    }
    if (unk14 == 2) {
        SweepHit hit;
        CellPosition from = c->mGuns[gun]->unk24->getNodePosition("m_muzzle");
        Vec to = fn_8000E4D0_inline()->mPosition;
        if (fn_80149624((BoxTree*)g_sim->things, c, from.mPosition, to, 0.0f, 0.01f, 0.01f, 0x10, &hit) &&
            hit.mThing == fn_8000E4D0_inline()) {
            if (fn_8001DB2C(100.0f, c, "m_gun", 0)) {
                mAI->fn_80049944(fn_8000E4D0_inline(), mAnim, 4, gun, 0, 0);
            }
            c->unk1B8 = 0;
            unk14 = 4;
            return 0;
        }
        return 1;
    }
    if (unk14 == 3) {
        mAI->punch(mAnim, 4);
        c->unk1B8 = 0;
        unk14 = 4;
        return 3;
    }
    if (unk14 == 4) {
        mAI->waitAnim();
        unk14++;
        return 0;
    }
    return 1;
}

// 0x80048110
void CritterAI::shootAtPlayer(int anim, int gun)
{
    ShootAtPlayerTask* task = new ShootAtPlayerTask;
    task->unk14 = 0;
    task->mAnim = anim;
    task->mGun = gun;
    addTask(task);
}

// Shoots now and then: waits, plays an animation, shoots, waits again
class ShootNowAndThenTask : public AITask {
public:
    // 0x80048180: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ int unk1C;
};

// 0x8003FF64
int ShootNowAndThenTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 1:
        ai->shootAtPlayer(0x7B, 0);
        unk14++;
        return 0;
    case 2:
        ai->playAnimAndWait(unk1C);
        unk14++;
        return 0;
    case 3:
        ai->wait(randomInt(60, 180), 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

// 0x800481B0
void CritterAI::startShootNowAndThen(float radius, int anim)
{
    ShootNowAndThenTask* task = new ShootNowAndThenTask;
    task->unk14 = 0;
    task->unk18 = radius;
    task->unk1C = anim;
    addTask(task);
}

// Guards a spot: shoots at the player when near, and chases a bit
class GuardSpotTask : public AITask {
public:
    // 0x80048228: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
};

int GuardSpotTask::step()
{
    // NON-MATCHING: the original calls BehaviorScheduler::dropOthers where ours inlines it; 9 of 281
    // instructions differ (ours has 1 fewer), starting before the call to
    // BehaviorScheduler::dropOthers.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    float d;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2:
        ai->wait(randomInt(0, 12), 0);
        unk14++;
        return 0;
    case 3:
        ai->dropOthers();
        d = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
        if (d <= unk18) {
            unk14 = 5;
            break;
        }
        if (d > unk18) {
            unk14++;
        }
        break;
    case 4:
        ai->startShootNowAndThen(unk1C, 0x91);
        unk14++;
        return 2;
    case 5:
        unk14 = 6;
    case 6:
        if (c->mAnim == 0x7B) {
            return 3;
        }
        unk14++;
        break;
    case 7:
        d = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
        if (d <= unk18) {
            unk14 = 8;
            break;
        }
        if (d > unk18) {
            unk14 = 6;
        }
        break;
    case 8:
        ai->dropOthers();
        ai->startRunAtPlayer(2.0f, 0x28, 1);
        unk14++;
        return 2;
    case 9:
        d = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
        if (d < 2.0f) {
            unk14++;
            ai->dropOthers();
        } else if (d > unk18) {
            unk14 = 0;
            ai->dropOthers();
        }
        break;
    case 10:
        ai->shootAtPlayer(ai->fn_80005A98(0x84, 0), 1);
        unk14++;
        return 3;
    case 11:
        ai->waitAnim();
        unk14 = 0;
        return 0;
    }
    return 3;
}

// 0x80048258
void CritterAI::guardSpot(float near, float far)
{
    GuardSpotTask* task = new GuardSpotTask;
    task->unk14 = 0;
    task->unk18 = near;
    task->unk1C = far;
    addTask(task);
}

// A sniper: waits for the player, then takes aim (jackmain/aifactory.cpp)
class SniperTask : public AITask {
public:
    // 0x800482D8: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
};

// 0x80040558
int SniperTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->shootNowAndThen(unk18);
        unk14++;
        return 2;
    case 2:
        ai->waitWhilePlayerNear(unk18);
        unk14++;
        return 0;
    case 3:
        ai->dropOthers();
        unk14 = 0;
        return 3;
    }
    return 3;
}

// 0x80048308
void makeSniper(CritterAI* ai, const char* arg)
{
    SniperTask* task = new SniperTask;
    task->unk14 = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 10.0f;
    }
    ai->addTask(task);
}

// Runs (or walks) towards the player, turning, for some frames or until near
class RunAtPlayerTask : public AITask {
public:
    // 0x80048398: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mDirection;  // 1 towards the player, -1 away
    /* 0x1C */ int mFramesLeft;  // optional
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ int mAnim;
};

int RunAtPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 133 of 353 instructions
    // differ (ours has 10 fewer), starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    HomePoint* h = (HomePoint*)c->mOwner.mList;
    if (!h) {
        return 1;
    }
    const Vec& cp = c->mPosition;
    if (fn_vecops_inline3(cp, h->fn_v01(0)) > c->unk220) {
        Critter* p = fn_8000E4D0_inline();
        const Vec& pp = p->mPosition;
        if (fn_vecops_inline3(pp, ((HomePoint*)c->mOwner.mList)->fn_v01(0)) > c->unk220) {
            c->playAnim(2, 2);
            unk14 = 0;
            return 3;
        }
    }
    if (unk14 == 0) {
        c->playAnim(mAnim, 2);
        unk14++;
    }
    if (unk14 == 1) {
        Critter* me = mAI->mCritter;
        Vec d = fn_8000E4D0_inline()->mPosition - me->mPosition;
        if (fastSqrt(d.lengthSquared()) > unk20) {
            if (c->mAnim == 0x28) {
                fn_vecops_inline2(d, mAI->mCritter->mSpecies->mWalkSpeed);
                c->mAnimPlayer->setSpeed(c->mSpecies->mWalkAnimSpeed);
            } else {
                fn_vecops_inline2(d, mAI->mCritter->mSpecies->mRunSpeed);
                c->mAnimPlayer->setSpeed(c->mSpecies->mRunAnimSpeed);
            }
            if (0.0f < unk24) {
                fn_vecops_inline2(d, unk24);
            }
            d *= (float)mDirection;
            int done;
            const Quat& q = mAI->fn_80044144_inline(mAI->mCritter->getRotation(), d, &done);
            Vec v = c->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - c->mPosition;
            fn_vecops_inline2(v, c->mSpecies->mRunSpeed);
            ai->CritterController::mVelocity = v;
            ai->moveWithGravity(q, v, 1, 0);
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
    task->unk14 = 0;
    task->mFramesLeft = 0;
    task->mDirection = dir;
    task->mAnim = anim;
    task->unk20 = near;
    task->unk24 = 0.0f;
    addTask(task);
}

// 0x80048488
void CritterAI::runAtPlayer(int frames, int anim, float near, int dir, float speed)
{
    RunAtPlayerTask* task = new RunAtPlayerTask;
    task->unk14 = 0;
    task->mFramesLeft = frames;
    task->mDirection = dir;
    task->mAnim = anim;
    task->unk20 = near;
    task->unk24 = speed;
    addTask(task);
}

// Fights in melee: chases the player, attacks when in reach
class MeleeTask : public AITask {
public:
    // 0x80048520: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mMoveMode;  // how it moves
    /* 0x1C */ int unk1C;
};

int MeleeTask::step()
{
    // NON-MATCHING: ours calls CritterAI::addTask where the original inlines it; the
    // original's stack frame is 0x18 bytes smaller; 81 of 211 instructions differ (ours has 2
    // more), starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    float reach = c->mSpecies->mAttackRadius;
    if (unk14 == 0) {
        int anim = mMoveMode;
        if (anim == 0x28 && fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition) > 10.0f) {
            ai->runAtPlayer(0, 0x2A, 2.0f, 1, 0.0f);
        } else {
            ai->runAtPlayer(0, anim, 2.0f, 1, 0.0f);
        }
        unk14++;
        return 2;
    } else if (unk14 == 1) {
        ai->waitPlayerAway(reach);
    } else if (unk14 == 2) {
        ai->dropOthers();
        ai->shootAtPlayer(ai->fn_80005A98(0x84, 0), 1);
    } else if (unk14 == 3) {
        ai->playAnimAndWait(0x91);
    } else if (unk14 == 4) {
        unk14 = 5;
        return 0;
    } else if (unk14 == 5) {
        if (!(fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition) > reach)) {
            unk14 = 2;
        } else {
            unk14 = 0;
        }
        return 3;
    } else {
        return 1;
    }
    unk14++;
    return 3;
}

// 0x80048550
void CritterAI::fightInMelee(int anim, int arg)
{
    MeleeTask* task = new MeleeTask;
    task->unk14 = 0;
    task->mMoveMode = anim;
    task->unk1C = arg;
    addTask(task);
}

// Chases the player while far, then attacks
class ChaseAndAttackTask : public AITask {
public:
    // 0x800485C0: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x80040F50
int ChaseAndAttackTask::step()
{
    CritterAI* ai = mAI;
    static RunAtPlayerTask* run = new RunAtPlayerTask;
    if (unk14 == 0) {
        run->unk14 = 0;
        run->mDirection = 1;
        ai->addTask(run);
        unk14++;
        return 2;
    } else if (unk14 == 1) {
        ai->waitPlayerAway(20.0f);
        if (fn_vecops_inline3(mAI->mCritter->mPosition, fn_8000E4D0_inline()->mPosition) > 10.0f) {
            run->mDirection = 1;
            unk14++;
        } else {
            run->mDirection = -1;
        }
        return 3;
    } else if (unk14 == 2) {
        ai->suspendOthers();
        ai->shootAtPlayer(0x86, 0);
        unk14 = 1;
        return 0;
    }
    return 1;
}

// 0x800485F0
void CritterAI::chaseAndAttack()
{
    ChaseAndAttackTask* task = new ChaseAndAttackTask;
    task->unk14 = 0;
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

static inline void fn_80041150_inline(float& v, float lo, float hi)  // clamps in place
{
    v = v > lo ? (v < hi ? v : hi) : lo;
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
    fn_80041150_inline(off[2], 0.0f, 2.0f);
    if (mFollowsPlayer == 0) {
        Vec to = fn_8000E4D0_inline()->mPosition;
        to = to + off;
        ai->fn_8004A098(critter->mSpecies->mWalkSpeed, 1.0f, to, 0);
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

int FlyNextToPlayerTask::step()
{
    // NON-MATCHING: 80 of 210 instructions differ, starting before the call to fn_80149624.
    Critter* c = mAI->mCritter;
    Species* params = c->mSpecies;
    Vec p = fn_8000E4D0_inline()->mPosition;
    Vec t = mOffset;
    t += p;
    int anim = fn_8000E4D0_inline()->mAnim;
    if ((unsigned int)(anim - 0x58) <= 8 || (unsigned int)(anim - 0x47) <= 5) {
        SweepHit hit;
        if (fn_80149624((BoxTree*)g_sim->things, 0, Vec(p.mX, p.mY, p.mZ - 1.75), Vec(p.mX, p.mY, p.mZ - 10.0), 0.0f, 2.5f, 2.5f, 0x10, &hit)) {
            t.mZ = hit.mPoint.mZ + mOffset.mZ + 0.5f;
        }
    }
    Vec d = t - c->mPosition;
    float l = d.lengthSquared();
    if (!(l > mDistLeft || (mDistLeft = l, !(l > mNearEnough)))) {
        float v = fastSqrt(fn_8000E4D0_inline()->getVelocity().lengthSquared());
        fn_vecops_inline2(d, (mSpeed + v) * g_sim->scheduler->mScaledFrameTime);
        int done;
        Quat cur = c->getRotation();
        Quat q = fn_8003F4E4(params->mTurnSpeed, cur, d, &done);
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition + d, q);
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
void CritterAI::fadeBetween(float rate, float hi, float lo)
{
    FadeBetweenTask* task = new FadeBetweenTask;
    task->unk18 = 0;
    task->mRate = rate;
    task->mMost = hi;
    task->mLeast = lo;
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
    /* 0x1C */ float unk1C;
};

// 0x800489D8
void CritterAI::fadeIn(float rate, float to)
{
    FadeInToTask* task = new FadeInToTask;
    task->unk18 = 0;
    task->mRate = rate;
    task->unk1C = to;
    addTask(task);
}

// 0x80048A58
int FadeInToTask::step()
{
    Critter* critter = mAI->mCritter;
    float valueA = critter->mOpacity + mRate / 60.0f;
    if (valueA > unk1C) {
        critter->mOpacity = unk1C;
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
    /* 0x1C */ float unk1C;
};

// 0x80048ACC
void CritterAI::fadeOut(float rate, float to)
{
    FadeOutToTask* task = new FadeOutToTask;
    task->unk18 = 0;
    task->mRate = rate;
    task->unk1C = to;
    addTask(task);
}

// 0x80048B4C
int FadeOutToTask::step()
{
    Critter* critter = mAI->mCritter;
    float valueA = critter->mOpacity - mRate / 60.0f;
    if (valueA < unk1C) {
        critter->mOpacity = unk1C;
        return 1;
    }
    critter->mOpacity = valueA;
    return 3;
}

// A bite message (type 0x23)
struct BiteMessage {
    BiteMessage(Critter* from, int damage)
    {
        unk0 = 0x23;
        unk4 = from;
        unk8 = damage;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ int unk8;
};

// Pounces through the player to the other side, biting it on the way
class PounceTask : public AITask {
public:
    // 0x80048B90: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Vec mTarget;    // where it lands
    /* 0x24 */ float mScale;
};

int PounceTask::step()
{
    // NON-MATCHING: 41 of 229 instructions differ (ours has 1 more), starting before the call to
    // Critter::playAnim.
    Critter* c = mAI->mCritter;
    Species* params = c->mSpecies;
    switch (unk14) {
    case 0:
        c->playAnim(0x2A, 2);
        unk14++;
        return 3;
    case 1: {
        Critter* p = fn_8000E4D0_inline();
        float left = fn_vecops_inline3(c->mPosition, mTarget);
        float dp = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (left > 1.65) {
            Vec d = mTarget - c->mPosition;
            fn_vecops_inline2(d, params->mRunSpeed * mAI->getManager()->mScaledFrameTime);
            int done;
            Quat q = fn_8003F4E4(params->mTurnSpeed, c->getRotation(), d, &done);
            c->fn_800683D4(c->getManager()->mScaledFrameTime, c->mPosition + d, q);
        } else {
            return 1;
        }
        if (dp <= fn_8000E4D0_inline()->getRadius() + c->getRadius() + 0.3f) {
            c->mOpacity = 0.0f;
            c->setScale(0.0f);
            int anim = fn_8000E4D0_inline()->mAnim;
            if (anim != 0x57 && anim != 0x63 && fn_8000E4D0_inline()->unk1B8 == 0) {
                fn_8000E4D0_inline()->handleMessage(tempPtr(BiteMessage(c, getSpeciesDamage(c->mSpecies))));
                c->fn_800683D4(c->getManager()->mScaledFrameTime, mTarget, c->getRotation());
                c->setScale(mScale);
                c->mOpacity = 1.0f;
            }
        }
    }
    }
    return 3;
}

void CritterAI::fn_800416E4(int jitter)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 47 of 125 instructions differ
    // (ours has 4 fewer), starting before the call to __builtin_new.
    PounceTask* t = new PounceTask;
    Vec d = mCritter->mPosition - fn_8000E4D0_inline()->mPosition;
    if (jitter) {
        d.mX += randomInt(-20, 20) / 6.0f;
        d.mY += randomInt(-20, 20) / 6.0f;
        d.mZ += randomInt(0, 30) / 12.0f;
    }
    t->mTarget = fn_8000E4D0_inline()->mPosition - d;
    t->unk14 = 0;
    t->mScale = mCritter->mScale;
    addTask(t);
}

// "guard": idles, and fights the player when it comes near
class GuardBehaviorTask : public AITask {
public:
    // 0x80048BC0: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
};

// 0x80041C68
int GuardBehaviorTask::step()
{
    CritterAI* ai = mAI;
    if (unk14 == 0) {
        ai->fn_80047944();
        unk14++;
        return 0;
    } else if (unk14 == 1) {
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->fightInMelee(0x28, 0x86);
        unk14++;
        return 2;
    } else if (unk14 == 3) {
        ai->waitWhilePlayerNear(mNear + 5.0f);
        unk14 = 4;
        return 0;
    } else if (unk14 == 4) {
        ai->dropOthers();
        unk14 = 0;
        return 0;
    } else {
        return 3;
    }
}

// 0x80048BF0
void makeGuard(CritterAI* ai, const char* arg)
{
    GuardBehaviorTask* task = new GuardBehaviorTask;
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
};

// 0x80041E28
int SniperFleeTask::step()
{
    CritterAI* ai = mAI;
    if (unk14 == 0) {
        ai->fn_80047944();
        unk14++;
        return 0;
    } else if (unk14 == 1) {
        ai->waitPlayerAway(20.0f);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->chaseAndAttack();
        unk14++;
        return 2;
    } else if (unk14 == 3) {
        ai->waitWhilePlayerNear(25.0f);
        unk14 = 4;
        return 0;
    } else if (unk14 == 4) {
        ai->dropOthers();
        unk14 = 0;
        return 0;
    } else {
        return 3;
    }
}

// 0x80048CB0
void makeSniperFlee(CritterAI* ai, const char* arg)
{
    SniperFleeTask* task = new SniperFleeTask;
    task->unk14 = 0;
    ai->addTask(task);
}

// "patrol": follows a path, and fights the player when it comes near
class PatrolTask : public AITask {
public:
    // 0x80048D10: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Path* mPath;
};

// 0x80041FD4
int PatrolTask::step()
{
    CritterAI* ai = mAI;
    if (unk14 == 0) {
        ai->patrolPath(mPath);
        unk14++;
        return 2;
    } else if (unk14 == 1) {
        ai->waitPlayerAway(20.0f);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->suspendOthers();
        ai->fightInMelee(0x28, 0x86);
        unk14++;
        return 2;
    } else if (unk14 == 3) {
        ai->waitWhilePlayerNear(25.0f);
        unk14 = 4;
        return 0;
    } else if (unk14 == 4) {
        ai->dropOthers();
        unk14 = 0;
        return 0;
    } else {
        return 3;
    }
}

// 0x80048D40
void makePatrol(CritterAI* ai, const char* arg)
{
    PatrolTask* task = new PatrolTask;
    task->unk14 = 0;
    task->mPath = findPath(arg);
    ai->addTask(task);
}

// Whether the character's fist went through the player this frame
int fn_80042154(CritterAI* ai)
{
    // NON-MATCHING: an if/else is laid out the other way round; 72 of 161 instructions differ (ours
    // has 15 fewer), starting before the call to AnimPlayer::getTime.
    SweepHit hit;
    Critter* c = ai->mCritter;
    AnimPlayer* a = c->mAnimPlayer;
    int anim = c->mResource;
    float t = a->getTime() - 0.016666668f;
    if (t < 0.0f) {
        t = 0.0f;
    }
    Vec was = a->fn_800F0F28(t, "m_fist", anim);
    Vec now = a->fn_800F0F28(a->getTime(), "m_fist", anim);
    Mat m;
    c->getTransform(m);
    Vec to;
    Vec from;
    transformPoint(m, now, to);
    transformPoint(m, was, from);
    if (from.mZ != 0.0f) {
        if (!(from == to) &&
            fn_80149624((BoxTree*)g_sim->things, c, from, to, 0.0f, 0.2f, 0.2f, 0x10, &hit)) {
            Critter* p = fn_8000E4D0_inline();
            if (fn_vecops_inline3(p->mPosition, to) < p->getRadius() ||
                hit.mThing->asCritter() == (int)fn_8000E4D0_inline()) {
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

    /* 0x14 */ int unk14;
    /* 0x18 */ int mAnimMode;
    /* 0x1C */ int mAnim;
};

// 0x800423D8
int PunchTask::step()
{
    if (fn_8000E4D0_inline()->unk1B8) {
        unk14 = 2;
    }
    SweepHit hit;
    Critter* critter = mAI->mCritter;
    if (fn_80149624((BoxTree*)g_sim->things, critter, critter->mPosition, fn_8000E4D0_inline()->mPosition, 0.0f, 0.15f, 0.15f, 0x10, &hit) &&
        hit.mThing != fn_8000E4D0_inline()) {
        unk14 = 2;
    }
    if (unk14 == 0) {
        mAI->mCritter->playAnim(mAnim, mAnimMode);
        unk14 = 1;
    }
    if (unk14 == 1) {
        if (fn_80042154(mAI)) {
            Critter* me = mAI->mCritter;
            int damage = getSpeciesDamage(me->mSpecies);
            fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(me, me->getCenter(), 0.0f, damage, -1, 0)));
            unk14++;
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
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
};

int SporeTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 0:
        ai->waitUntilGrounded();
        unk14++;
        return 0;
    case 1:
        c->playAnim(2, 2);
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    case 2:
        c->playAnim(0x7B, 4);
        unk14++;
        return 0;
    case 3: {
        int frame = c->mSpecies->mChargeLengths[0];
        if (!(frame && c->mAnimPlayer->getTime() * 60.0f < (float)frame)) {
            unk14++;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_gas_new", (const char*)c->mSpecies);
            CellPosition at = c->mGuns[0]->unk24->getNodePosition("m_muzzle");
            DamageZone::fn_8006F780(name, &at, c, 0, g_identity, 10.0f, 0.1f, 1.0f, 1.0f)->fn_8006EC50();
            return 3;
        }
        return 3;
    }
    case 4:
        if (ai->fn_800063C4()) {
            ai->wait(60, 0);
            unk14 = 1;
            return 0;
        }
        return 3;
    case 5:
        ai->dropOthers();
        return 1;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

// 0x80048E80
void SporeTask::onResume()
{
    if (mAI->mCritter->mAIState) {
        unk14 = 5;
    }
}

// 0x80048EA0
void makeSpore(CritterAI* ai, const char* arg)
{
    SporeTask* task = new SporeTask;
    task->unk14 = 0;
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
    /* 0x1C */ int unk1C;
};

// 0x8004284C
int SlaveDriverWhipTask::step()
{
    CritterAI* ai = mAI;
    switch (unk1C) {
    case 0:
        ai->playAnimAndWait(0x86);
        unk1C = 1;
        return 0;
    case 1:
        ai->waitPlayerAway(20.0f);
        unk1C++;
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
    task->unk1C = 0;
    ai->addTask(task);
}

// "zombie": shambles along the path (left, center or right) nearest the player, until the level
// variable "zombienode" says to stop
class ZombieTask : public AITask {
public:
    // 0x80048FD4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mTargetPoint;               // the point it goes to
    /* 0x1C */ Path* mLeftPath;   // left
    /* 0x20 */ Path* mRightPath;   // right
    /* 0x24 */ Path* mCenterPath;   // center
    /* 0x28 */ Path* mNearestPath;   // the nearest one
    /* 0x2C */ Path* mPath;   // the one it is on
    /* 0x30 */ SharedVarHandle unk30;
};

int ZombieTask::step()
{
    // NON-MATCHING: the original calls turnTowards (cases 5 and 9), which our draft inlines (see
    // its note); the rest follows the original's slots: `a`, `b` and the `Quat` are function-scope
    // variables assigned in the cases, and the loop's constants are hoisted above it
    CritterAI* ai = mAI;
    int done = 0;
    Vec d = ai->mCritter->mPosition;
    Vec b;
    Vec a;
    Quat q;
    for (;;) {
        switch (unk14) {
        case 0:
            mAI->mCritter->playAnim(0x2A, 2);
            unk14 = 2;
            break;
        case 2:
            a = mPath->fn_8009F438(mTargetPoint).mPosition;
            b = mNearestPath->fn_8009F438(mTargetPoint).mPosition;
            b.mY = (b.mY + a.mY) * 0.5f;
            b.mX -= 7.0f;
            mAI->runTo(10.0f, 1.0f, b, 0);
            unk14 = 7;
            mPath = mNearestPath;
            return 0;
        case 3:
            mAI->runTo(10.0f, 2.0f, mNearestPath->fn_8009F438(mTargetPoint).mPosition, 1);
            unk14++;
            return 0;
        case 4:
            mAI->mCritter->playAnim(2, 2);
            unk14++;
            break;
        case 5: {
            Critter* c = mAI->mCritter;
            d = fn_8000E4D0_inline()->mPosition - c->mPosition;
            d[2] = 0.0f;
            q = turnTowards(1000.0f, mAI->mCritter->getRotation(), d, &done);
            ai->fn_80005318(q);
            unk14++;
            if (unk30.get() != 0.0f) {
                unk14 = 8;
            }
            return 3;
        }
        case 6:
        case 7: {
            float l = fn_vecops_inline3(mLeftPath->fn_8009F438(9).mPosition, fn_8000E4D0_inline()->mPosition);
            float m = fn_vecops_inline3(mCenterPath->fn_8009F438(9).mPosition, fn_8000E4D0_inline()->mPosition);
            float r = fn_vecops_inline3(mRightPath->fn_8009F438(9).mPosition, fn_8000E4D0_inline()->mPosition);
            mNearestPath = mCenterPath;
            if (l < m) {
                mNearestPath = mLeftPath;
            }
            if (r < l && r < m) {
                mNearestPath = mRightPath;
            }
            if (unk14 == 7) {
                unk14 = 3;
                mPath = mNearestPath;
                return 3;
            }
            unk14 = 5;
            if (mPath != mNearestPath) {
                unk14 = 0;
            }
            return 3;
        }
        case 8:
            ai->wait(randomInt(0, 60), 0);
            unk14 = 9;
            return 0;
        case 9: {
            d.mX = randomInt(-10, 10);
            d.mY = randomInt(-10, 10);
            d[2] = 0.0f;
            q = turnTowards(10000.0f, mAI->mCritter->getRotation(), d, &done);
            ai->fn_80005318(q);
            mAI->mCritter->playAnim(ai->fn_80005A98(0xA5, 0), 2);
            return 1;
        }
        }
    }
}

// 0x80049004
void makeZombie(CritterAI* ai, const char* arg)
{
    ZombieTask* task = new ZombieTask;
    task->unk14 = 0;
    task->mLeftPath = findPath("zombiepathleft");
    task->mCenterPath = findPath("zombiepathcenter");
    task->mRightPath = findPath("zombiepathright");
    task->mPath = task->mNearestPath = task->mCenterPath;
    task->mTargetPoint = atoi(arg);
    task->unk30.bind("zombienode", 0.0f);
    ai->addTask(task);
}

// "snipereject": idles; when the player comes near, gives up its honor coins and goes away
class SniperEjectTask : public AITask {
public:
    // 0x800490D4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x80043040
int SniperEjectTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk14) {
    case 0:
        ai->playAnimAndWait(2);
        unk14 = 1;
        return 0;
    case 1:
        ai->waitPlayerAway(20.0f);
        unk14 = 3;
        return 0;
    case 3: {
        PickupDesc drop;
        drop.mKind = findPickupKindName("honor_coin");
        drop.unk0 = (int)critter->mOwner.mList;
        drop.unk4 = critter->mOwnerIndex;
        drop.unk1C = critter->getCenter();
        drop.unk28 = critter->getRotation();
        drop.unk14 = critter->mZone;
        ConfigTable cfg("controlSettings");
        int per = cfg.getInt("coinHonor", 2);
        int count = critter->mSpecies->mPickupCount;
        int need = (int)ceilf((fn_8000E4D0_inline()->getMaxHonor() - fn_8000E4D0_inline()->mHonor) / (float)per);
        if (need < count) {
            count = need;
        }
        for (int i = 0; i < count; i++) {
            new Pickup(drop, 0);
        }
        critter->fn_v22(0);
        return 1;
    }
    }
    return 3;
}

// 0x80049104
void makeSniperEject(CritterAI* ai, const char* arg)
{
    SniperEjectTask* task = new SniperEjectTask;
    task->unk14 = 0;
    ai->addTask(task);
}

// Plays effects on the character for some frames, or until it is gone
class PlayEffectsTask : public AITask {
public:
    // 0x80049164: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ const char* mBone;  // the first effect's bone
    /* 0x1C */ const char* mBone2;  // the second effect's bone
    /* 0x20 */ EffectHandle unk20;
    /* 0x2C */ EffectHandle unk2C;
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
    if (unk14 == 0) {
        if (mBone2) {
            unk2C.setParentBone(mBone2);
        }
        if (mBone) {
            unk20.setParentBone(mBone);
        }
    }
    if (--mFramesLeft < 0 || (critter->mFlags & 4)) {
        unk14 = 2;
    }
    if (unk14 == 2) {
        unk20.stop(0);
        unk2C.stop(0);
        return 1;
    }
    return 3;
}

void CritterAI::fn_800432F8(Critter* c, const char* fx, const char* fx2, const char* bone,
                                 const char* bone2, int a, int frames)
{
    // NON-MATCHING: r29 and r30 swapped between the second effect and the cell list's end
    PlayEffectsTask* t = new PlayEffectsTask;
    t->unk14 = 0;
    Mat m;
    Mat* pm = &m;
    PSMTX44Identity(pm->mValues);
    t->mBone = bone;
    t->mBone2 = bone2;
    if (fx) {
        CellList cells(getThingCell(c));
        t->unk20.fn_800FE2E8(fx, &cells, 4, static_cast<EffectHost*>(c), pm, -1);
    }
    if (fx2) {
        EffectHandle& e = t->unk2C;
        CellList cells(getThingCell(c));
        e.fn_800FE2E8(fx2, &cells, 4, static_cast<EffectHost*>(c), &m, -1);
    }
    t->unk38 = a;
    t->mFramesLeft = frames;
    t->mStartHealth = c->mHealth;
    addTask(t);
}

// "menu_idle": idles, and now and then plays a fidget
class MenuIdleTask : public AITask {
public:
    // 0x800491C0: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mFidgetFrames;  // frames between fidgets, at least
};

// 0x80043624
int MenuIdleTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk14) {
    case 0:
        unk14 = 1;
    case 1:
        ai->fn_80047A2C(1);
        unk14++;
        return 3;
    case 2:
        ai->wait(randomInt(mFidgetFrames, mFidgetFrames * 2), 0);
        unk14++;
        return 0;
    case 3:
        critter->playAnim(ai->fn_80005A98(0xC, 0), 4);
        unk14++;
    case 4:
        if (critter->mAnimPlayer->getProgress() == 1.0f) {
            unk14 = 1;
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
    task->unk14 = 0;
    ai->addTask(task);
}

// "follow": "<path> [glued]": walks a path round and round, shooting now and then if it has a gun
void fn_800437A0(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 37 of 80 instructions differ,
    // starting before the call to strlcpy.
    Path* path;
    FixedString<0x104> name(arg);
    char* sp = strchr(name.mText, ' ');
    FixedString<0x104> rest(sp);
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
    /* 0x18 */ Path* unk18;
};

// 0x800438E0
int PatrolPathTask::step()
{
    for (;;) {
        switch (unk10) {
        case 0:
            mAI->mCritter->playAnim(0x28, 2);
            unk10 = 1;
            continue;
        case 1: {
            CritterAI* ai = mAI;
            CellPosition point = unk18->fn_8009F438(mTargetPoint);
            ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
            unk10 = 2;
            return 0;
        }
        case 2: {
            int count = unk18->getPointCount();
            unk10 = 1;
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
        task->unk18 = path;
        addTask(task);
    }
}

// "fly": flies a path round and round
class FlyPathTask : public AITask {
public:
    // 0x8004931C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mTargetPoint;  // the point it goes to
    /* 0x18 */ int unk18;
    /* 0x1C */ Path* unk1C;
};

// 0x800439EC
int FlyPathTask::step()
{
    for (;;) {
        switch (unk18) {
        case 0:
            mAI->mCritter->playAnim(0x28, 2);
            unk18 = 1;
            continue;
        case 1: {
            CritterAI* ai = mAI;
            CellPosition point = unk1C->fn_8009F438(mTargetPoint);
            ai->walkTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
            unk18 = 2;
            return 0;
        }
        case 2: {
            int count = unk1C->getPointCount();
            unk18 = 1;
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
    task->unk18 = 0;
    task->unk1C = findPath(arg);
    if (task->unk1C) {
        ai->addTask(task);
    }
}

// Walks a path once
class WalkPathTask : public AITask {
public:
    // 0x800493C4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mTargetPoint;  // the point it goes to
    /* 0x18 */ Path* unk18;
};

// 0x80043AF8
int WalkPathTask::step()
{
    for (;;) {
        switch (unk10) {
        case 0:
            mAI->mCritter->playAnim(0x28, 2);
            unk10 = 1;
            break;
        case 1: {
            CritterAI* ai = mAI;
            CellPosition point = unk18->fn_8009F438(mTargetPoint);
            ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
            unk10 = 2;
            return 0;
        }
        case 2: {
            if (mTargetPoint == unk18->getPointCount() - 1) {
                return 1;
            }
            int count = unk18->getPointCount();
            unk10 = 0;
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
    task->unk18 = path;
    addTask(task);
}

// Runs to a point on the ground, giving up after a few frames without getting nearer, if asked
class RunToTask : public AITask {
public:
    // 0x8004945C: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ Vec unk14;
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ int unk28;
    /* 0x2C */ int mAnimBefore;
};

static int s_framesNotNearer = 0;  // frames without getting nearer

int RunToTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 70 of 108 instructions differ
    // (ours has 2 fewer), starting before the call to turnTowards.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Species* params = c->mSpecies;
    Vec d = unk14 - c->mPosition;
    d[2] = 0.0f;
    float l = d.mX * d.mX + d.mY * d.mY + 0.0f;
    if (l > mNearEnough) {
        int done;
        Quat q = mAI->fn_80044144_inline(c->getRotation(), d, &done);
        float s = c->mScale * mSpeed;
        Vec v = q.getYAxis() * s;
        ai->moveWithGravity(q, v, 1, 0);
        if (unk28) {
            float dy = unk14.mY - c->mPosition.mY;
            float dx = unk14.mX - c->mPosition.mX;
            if (dx * dx + dy * dy + 0.0f >= l && 5 < ++s_framesNotNearer) {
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
    task->unk14 = to;
    task->mSpeed = speed;
    task->mNearEnough = near;
    task->unk28 = give_up;
    addTask(task);
}

// Flies along a path, shooting now and then
class FlyAndShootTask : public AITask {
public:
    // 0x80049574: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ Path* unk1C;
};

// 0x80043DE8
int FlyAndShootTask::step()
{
    CritterAI* ai = mAI;
    for (;;) {
        switch (unk10) {
        case 0:
            if (unk1C) {
                ai->patrolPath(unk1C);
            }
            ai->split(this);
            ai->answerRescueCalls();
            ai->split(this);
            unk10 = 1;
            break;
        case 1:
            ai->waitPlayerAway(15.0f);
            unk10 = 2;
            return 0;
        case 2:
            if (randomInt(100) >= 51) {
                ai->suspendOthers();
                ai->shootAtPlayer(0x86, 0);
                unk10 = 3;
                return 0;
            }
            mAI->wait(60, 0);
            return 0;
        case 3: {
            CritterAI* me = mAI;
            me->wait(me->mCritter->mGuns[0]->unk18->mRefireDelay, 0);
            unk10 = 1;
            return 0;
        }
        }
    }
}

// 0x800495A4
void CritterAI::flyAndShoot(Path* path, int glued)
{
    FlyAndShootTask* task = new FlyAndShootTask;
    task->unk18 = glued;
    task->unk1C = path;
    task->unk14 = 0;
    addTask(task);
}

// Turns to face a point
class FacePointTask : public AITask {
public:
    // 0x80049614: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec unk14;
};

int FacePointTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 42 of 84 instructions differ
    // (ours has 3 more), starting before the call to fn_8003F4E4.
    Critter* c = mAI->mCritter;
    Species* params = c->mSpecies;
    Vec d = unk14 - c->mPosition;
    d[2] = 0.0f;
    int done = 1;
    Quat q;
    if ((d.mY * d.mY) + (d.mX * d.mX) + 0.0f > 0.01f) {
        q = fn_8003F4E4(params->mTurnSpeed, c->getRotation(), d, &done);
    } else {
        q = c->getRotation();
    }
    mAI->fn_80005318(q);
    if (done != 0) {
        return 1;
    }
    return 3;
}

// 0x80049644
void CritterAI::facePoint(const Vec& pos)
{
    FacePointTask* task = new FacePointTask;
    task->unk14 = pos;
    addTask(task);
}

// Turns to face where the player will be, maybe for a number of frames
class FacePlayerTask : public AITask {
public:
    // 0x800496C0: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec unk14;
    /* 0x20 */ int mCounted;    // counts the frames
    /* 0x24 */ int mFramesLeft;
    /* 0x28 */ char unk28[0x4];
    /* 0x2C */ int mPitchToo;    // pitches too
    /* 0x30 */ float mTurnSpeed;  // turning speed
    /* 0x34 */ float mLookAhead;  // how far ahead it looks, in seconds
};

// 0x80044144
void CritterAI::fn_80044144(float rate, float ahead, int count)
{
    FacePlayerTask* const task = new FacePlayerTask;
    const Vec& pos = fn_8000E4D0_inline()->mPosition;
    Vec at = pos + fn_8000E4D0_inline()->getVelocity() * ahead;
    task->unk14 = at;
    task->mCounted = count;
    task->mFramesLeft = 0;
    task->mPitchToo = 0;
    task->mTurnSpeed = rate;
    task->mLookAhead = ahead;
    addTask(task);
}

int FacePlayerTask::step()
{
    // NON-MATCHING: largely different code; the original calls turnTowards where ours inlines it;
    // ours calls fmodf, rotationFromAngles, getHeading where the original inlines it; the original's
    // stack frame is 0x48 bytes smaller; an if/else is laid out the other way round; 136 of 215
    // instructions differ (ours has 53 more), starting before the call to turnTowards.
    int done = 1;
    Critter* c = mAI->mCritter;
    Vec d = unk14 - c->mPosition;
    if (mPitchToo == 0) {
        d[2] = 0.0f;
    }
    Quat q;
    if (d.lengthSquared() > 0.01f) {
        if (mTurnSpeed == 0.0f) {
            mTurnSpeed = c->mSpecies->mTurnSpeed;
        }
        q = mPitchToo != 0 ? fn_8003F4E4(mTurnSpeed, c->getRotation(), d, &done) : turnTowards(mTurnSpeed, c->getRotation(), d, &done);
    } else {
        q = c->getRotation();
    }
    mAI->fn_80005318(q);
    if (done) {
        if (mCounted) {
            if (mFramesLeft < 1) {
                return 1;
            }
            mFramesLeft--;
        }
        float ahead = mLookAhead;
        Critter* p = fn_8000E4D0_inline();
        unk14 = p->mPosition + p->getVelocity() * ahead;
    }
    return 3;
}

// 0x800496F0
void CritterAI::facePlayer(float rate, int frames)
{
    FacePlayerTask* task = new FacePlayerTask;
    task->unk14 = fn_8000E4D0_inline()->mPosition;
    task->mCounted = 1;
    task->mFramesLeft = frames;
    task->mPitchToo = 0;
    task->mTurnSpeed = rate;
    addTask(task);
}

// 0x80049798
void CritterAI::fn_80049798(float rate, int frames)
{
    FacePlayerTask* task = new FacePlayerTask;
    task->unk14 = fn_8000E4D0_inline()->mPosition;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ int mGun;  // which gun
};

int WindUpGunTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 50 of 73 instructions differ
    // (ours has 3 fewer), starting before the call to Gun::windUp.
    Critter* c = mAI->mCritter;
    if (unk14 == 0 && c->mGuns[mGun].get() && c->mSpecies->mChargeLengths[mGun]) {
        c->mGuns[mGun]->windUp();
        unk14++;
    }
    if (unk14 == 1 && c->mGuns[mGun].get()) {
        int frame = c->mSpecies->mChargeLengths[mGun];
        if (frame) {
            if ((float)frame > c->mAnimPlayer->getTime() * 60.0f) {
                return 3;
            }
            unk14++;
        }
    }
    return 1;
}

// 0x80049870
void CritterAI::windUpGun(int gun)
{
    WindUpGunTask* task = new WindUpGunTask;
    task->unk14 = 0;
    task->mGun = gun;
    addTask(task);
}

// Turns to a target and shoots at it with a gun: straight, or lobbed
class ShootTargetTask : public AITask {
public:
    // 0x800498D8: the implicit destructor
    virtual int step();

    /* 0x14 */ WeakRef<Critter> mTarget;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int mLobs;  // lobs it
    /* 0x24 */ int unk24;
    /* 0x28 */ int mGun;  // which gun
    /* 0x2C */ int mAnim;
    /* 0x30 */ int mMode;
    /* 0x34 */ Vec mShotVelocity;
};

int ShootTargetTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes larger; an if/else is laid out the
    // other way round; 200 of 472 instructions differ (ours has 5 fewer), starting before the call
    // to Critter::playAnim.
    Critter* c = mAI->mCritter;
    if (unk1C == 0) {
        c->playAnim(mAnim, mMode);
        if (c->mGuns[mGun].get()) {
            c->mGuns[mGun]->windUp();
        }
        unk1C++;
    }
    if (unk1C == 1) {
        if (mTarget.get()) {
            CritterAI* ai = mAI;
            int done = 0;
            Vec d = mTarget->mPosition - c->mPosition;
            d[2] = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        }
        if (c->mGuns[mGun].get()) {
            unsigned int frame = c->mSpecies->mChargeLengths[mGun];
            if (frame && c->mAnimPlayer->getTime() * 60.0f < (float)frame) {
                return 3;
            }
        }
        unk1C++;
        return 3;
    }
    if (unk1C == 2 && c->mGuns[mGun].get()) {
        Gun* gun = c->mGuns[mGun].get();
        CellPosition m = gun->unk24->getNodePosition("m_muzzle");
        Critter* target = mTarget.get();
        if (target) {
            if (mLobs != 0) {
            Vec w = c->localToWorld(Vec(0.0f, 30.0f, 60.0f));
            mShotVelocity = w - m.mPosition;
            float r = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
            float h = m.mPosition.mZ - c->mPosition.mZ;
            float v = fastSqrt(fabsf(r - (h + h)) * 50.0f / 0.809f);
            fn_vecops_inline2(mShotVelocity, v);
        } else {
            mShotVelocity = target->mPosition - m.mPosition;
            fn_vecops_inline2(mShotVelocity, c->mGuns[mGun]->unk18->mSpeed);
        }
        } else {
            Vec l = c->worldToLocal(m.mPosition);
            Vec w = c->localToWorld(Vec(l.mX, 30.0f, l.mZ));
            mShotVelocity = w - m.mPosition;
            float r = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
            fn_vecops_inline2(mShotVelocity, r);
            mShotVelocity.mZ = fn_8000E4D0_inline()->mPosition.mZ - c->mPosition.mZ;
            fn_vecops_inline2(mShotVelocity, c->mGuns[mGun]->unk18->mSpeed);
        }
        Gun* g = c->mGuns[mGun].get();
        g->mProjectileVelocity = Vec(mShotVelocity);
        if (mLobs) {
            c->mGuns[mGun]->mLobbed = 1;
        }
        if (unk24) {
            c->mGuns[mGun]->unk40 = 1;
        }
        g = c->mGuns[mGun].get();
        g->fn_v03();
        g->fn_v05();
    }
    mAI->waitAnim();
    return 1;
}

// 0x80049944
void CritterAI::fn_80049944(Critter* target, int anim, int mode, int gun, int lob, int arg)
{
    ShootTargetTask* task = new ShootTargetTask;
    task->mTarget.attach(target);
    task->mLobs = lob;
    task->unk1C = 0;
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
    StrafeTask(CritterAI* ai) : unk3C(ai->Task::mManager, 5) {}
    virtual int step();

    /* 0x14 */ WeakRef<Critter> mTarget;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int mGun;    // which gun
    /* 0x24 */ float mSweep;  // how far it sweeps, and which way
    /* 0x28 */ float mSwept;  // how far it has swept
    /* 0x2C */ float mShotsPerSecond;
    /* 0x30 */ float mDuration;  // how long it strafes
    /* 0x34 */ ScreenPoint mAim;  // on the ground (a two-float struct: the rotation assigns it whole)
    /* 0x3C */ FrameTimer unk3C;
};

int StrafeTask::step()
{
    // NON-MATCHING: 59 of 342 instructions differ (ours has 5 fewer), starting before the call to
    // CritterAI::fn_80044144.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    FrameTimer& t = unk3C;
    if (t.mState == 3 || c->mAnim == 0x70) {
        return 1;
    }
    switch (unk1C) {
    case 0: {
        CellPosition m = c->mGuns[mGun]->unk24->getNodePosition("m_muzzle");
        Vec d = Vec(fn_8000E4D0_inline()->mPosition) - m.mPosition;
        d[2] = fn_8003F3B0_inline(d[2], -2.0f, 2.0f);
        unk1C = 1;
        mAim.unk0 = d.mX;
        mAim.unk4 = d.mY;
        break;
    }
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk1C = 2;
        return 0;
    case 2:
        t.stopTimer();
        t.startTimer(mDuration);
        c->playAnim(0x7C, 2);
        unk1C = 3;
        break;
    case 3:
        ai->windUpGun(0);
        unk1C = 4;
        return 0;
    case 4: {
        Gun* gun = c->mGuns[mGun].get();
        if (gun) {
            CellPosition m = gun->unk24->getNodePosition("m_muzzle");
            Vec d = fn_8000E4D0_inline()->mPosition - m.mPosition;
            d[2] = fn_8003F3B0_inline(d[2], -2.0f, 2.0f);
            Vec v(mAim.unk0, mAim.unk4, d.mZ);
            fn_vecops_inline6(v);
            fn_vecops_inline2(v, c->mGuns[mGun]->unk18->mSpeed);
            Gun* g = c->mGuns[mGun].get();
            g->mProjectileVelocity = Vec(v);
            g->fn_v03();
            g->fn_v05();
        }
        float r;
        if (mSweep > 0.0f) {
            r = c->mSpecies->mTurnSpeed * 0.01667f;
        } else {
            r = -c->mSpecies->mTurnSpeed * 0.01667f;
        }
        mSwept += r;
        if (mSweep > 0.0f && mSwept > mSweep) {
            mSweep = -mSweep;
        }
        if (mSweep < 0.0f && mSwept < mSweep) {
            mSweep = -mSweep;
        }
        r *= 0.017453292f;
        float s = sinf(r);
        float co = cosf(r);
        float x = mAim.unk0;
        mAim = ScreenPoint(co * x - s * mAim.unk4, s * x + co * mAim.unk4);
        unk1C = 5;
        return 3;
    }
    case 5:
        ai->waitSeconds(1.0f / mShotsPerSecond, 0);
        unk1C = 3;
        return 0;
    }
    return 0;
}

// 0x80049B38
void CritterAI::fn_80049B38(float rate, float time, float sweep, Critter* target, int gun)
{
    StrafeTask* task = new StrafeTask(this);
    task->mTarget.attach(target);
    task->unk1C = 0;
    task->mShotsPerSecond = rate;
    task->mSweep = -sweep;
    task->mSwept = 0.0f;
    task->mGun = gun;
    task->mDuration = time;
    task->unk3C.startTimer(time);
    addTask(task);
}

// Shoots its gun into the air, twice
class ShootAirTask : public AITask {
public:
    // 0x80049C7C: the implicit destructor
    virtual int step();

    /* 0x14 */ WeakRef<Critter> unk14;
    /* 0x1C */ int unk1C;
};

// 0x800452C4
int ShootAirTask::step()
{
    if (unk1C == 0) {
        mAI->mCritter->playAnim(0x7B, 4);
        mAI->wait(0x55, 0);
        unk1C++;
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
    task->unk1C = 0;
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
    if (mAI->fn_800063C4()) {
        return 1;
    }
    return 3;
}

// Waits some frames, over and over
class WaitFramesLoopTask : public AITask {
public:
    // 0x80049E14: the implicit destructor
    virtual int step();

    /* 0x14 */ float unk14;
    /* 0x18 */ int mFrames;
};

// 0x80049E44
void CritterAI::waitFramesLoop(float time, int frames)
{
    WaitFramesLoopTask* task = new WaitFramesLoopTask;
    task->unk14 = time;
    task->mFrames = frames;
    addTask(task);
}

// 0x80049EB8
int WaitFramesLoopTask::step()
{
    CritterAI* ai = mAI;
    for (;;) {
        switch (unk10) {
        case 0:
            unk10 = 1;
            continue;
        case 1:
            ai->wait(mFrames, 0);
            unk10 = 0;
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

    /* 0x14 */ Vec unk14;
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ int mAnimBefore;
    /* 0x2C */ int mStopsWhenStuck;    // stops when it can't move
};

int WalkToPointTask::step()
{
    // NON-MATCHING: 48 of 97 instructions differ (ours has 1 more), starting before the call to
    // turnTowards.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Species* params = c->mSpecies;
    Vec d = unk14 - c->mPosition;
    float l = d.lengthSquared();
    if (l > mNearEnough) {
        if (l != 0.0f) {
            d *= mSpeed * fastRsqrt(l);
        }
        int done;
        Quat q = mAI->fn_80044144_inline(c->getRotation(), d, &done);
        ai->CritterController::mVelocity = d;
        if (!(ai->fn_80005404(g_sim->scheduler->mScaledFrameTime, q, d, 1, 0) || mStopsWhenStuck == 0)) {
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
    task->unk14 = to;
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

    /* 0x14 */ Vec unk14;
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mNearEnough;  // squared
    /* 0x28 */ float unk28;
    /* 0x2C */ Vec mFrameStep;
    /* 0x38 */ float mDistLeft;  // squared
    /* 0x3C */ int mKeepsLevel;
};

int FlyToPointTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 35 of 145 instructions differ (ours has 5 more), starting before the call to
    // turnTowards.
    Critter* c = mAI->mCritter;
    Species* params = c->mSpecies;
    mFrameStep = unk14 - c->mPosition;
    mDistLeft = mFrameStep.lengthSquared();
    if (mDistLeft > mNearEnough) {
        fn_vecops_inline2(mFrameStep, mSpeed * g_sim->scheduler->mScaledFrameTime);
        int done;
        Quat q;
        if (!mKeepsLevel) {
            q = fn_8003F4E4(params->mTurnSpeed, c->getRotation(), mFrameStep, &done);
        } else {
            q = mAI->fn_80044144_inline(c->getRotation(), mFrameStep, &done);
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition + mFrameStep, q);
        return 3;
    }
    return 1;
}

void CritterAI::fn_8004A098(float speed, float near, const Vec& to, int level)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 68 instructions differ
    // (ours has 3 fewer), starting before the call to __builtin_new.
    FlyToPointTask* t = new FlyToPointTask;
    t->unk14 = to;
    t->mSpeed = speed;
    t->mNearEnough = near;
    t->mDistLeft = 0.0f;
    t->mKeepsLevel = level;
    t->unk28 = (to - mCritter->mPosition).lengthSquared();
    addTask(t);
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

int RootMotionTask::step()
{
    // NON-MATCHING: as aifactory.cpp's DroneFallTask, the velocity copy and two saved registers
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (unk10 == 0) {
        c->playAnim(mAnim, mMode);
        unk10 = 1;
    }
    if (!(ai->fn_800063C4() == 0 && unk10 < 2)) {
        return 1;
    }
    Vec mv;
    Vec pos = c->mPosition;
    Quat turn;
    c->mAnimPlayer->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &turn, 0);
    Vec v = mv * 60.0f * mDistance;
    turn *= c->getRotation();
    Mat m;
    turn.toMatrix(m);
    transformPoint(m, v, v);
    ai->CritterController::mVelocity = v;
    ai->fn_80005404(g_sim->scheduler->mScaledFrameTime, turn, v, 1, 0);
    return 3;
}

// 0x8004A1D8
void RootMotionTask::onResume()
{
    unk10 = 2;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ Critter* mWho;
};

int PushedBackTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 62 of 218 instructions differ
    // (ours has 1 more), starting before the call to MovementController::fn_80005A98.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (unk14 == 0) {
        c->playAnim(ai->fn_80005A98(0x70, 0), 4);
        unk14++;
        if (c->mKnockback != 0.0f) {
            Vec d = mWho->mPosition - c->mPosition;
            d[2] = 0.0f;
            fn_vecops_inline2(d, c->mSpecies->mKnockback * c->mKnockback);
            SweepHit hit;
            {
                Vec to = c->mPosition - d;
                float r = c->getRadius();
                if (fn_80149624((BoxTree*)g_sim->things, 0, c->mPosition, to, 0.0f, r, r, 0x2010, &hit)) {
                    float l = fn_vecops_inline3(c->mPosition, hit.mPoint);
                    if (l < c->mKnockback * c->mSpecies->mKnockback) {
                        fn_vecops_inline2(d, l);
                    }
                }
            }
            Vec to = c->mPosition - d;
            c->fn_800683D4(0.0f, to, c->getRotation());
            ai->fn_80005318(c->getRotation());
        }
    } else if (unk14 == 1 && ai->fn_800063C4()) {
        return 1;
    }
    return 3;
}

// 0x8004A290
void startPushedBack(CritterAI* ai, Critter* from)
{
    PushedBackTask* task = new PushedBackTask;
    task->unk14 = 0;
    task->mWho = from;
    ai->addTask(task);
}

// "ouch": reels from a hit, knocked back from the player, or dies
class OuchTask : public AITask {
public:
    // 0x8004A2F8: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

int OuchTask::step()
{
    // NON-MATCHING: 41 of 258 instructions differ (ours has 1 more), starting before the call to
    // CritterAI::startBreakApart.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 0:
        if (c->unk1B8 == 0) {
            if (c->mHealth == 0 && !(c->mFlags & 0x1000000)) {
                ai->startBreakApart();
                return 1;
            }
            c->playAnim(ai->fn_80005A98(0x70, 0), 4);
            unk14++;
        } else {
            if (c->mAnim != 0x53) {
                return 1;
            }
            c->playAnim(0xAC, 4);
            unk14++;
        }
    case 1:
        if (c->mKnockback != 0.0f) {
            Critter* p = fn_8000E4D0_inline();
            Vec d = p->mPosition - c->mPosition;
            d[2] = 0.0f;
            fn_vecops_inline2(d, c->mSpecies->mKnockback * c->mKnockback);
            SweepHit hit;
            {
                Vec to = c->mPosition - d;
                float r = c->getRadius();
                if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition, to, 0.0f, r, r, 0x10, &hit)) {
                    float l = fn_vecops_inline3(c->mPosition, hit.mPoint);
                    if (l < c->mKnockback * c->mSpecies->mKnockback) {
                        fn_vecops_inline2(d, l);
                    }
                }
            }
            Vec to = c->mPosition - d;
            c->fn_800683D4(0.0f, to, c->getRotation());
            ai->fn_80005318(c->getRotation());
            unk14++;
            return 3;
        }
        c->mFlashTime = 0x14;
        unk14 = 2;
    case 2:
        if (mAI->fn_800063C4()) {
            unk14++;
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
    task->unk14 = 0;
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
    mAI->mCritter->unk1B8 = 0;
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
    /* 0x254 */ EffectHandle unk254;
    /* 0x260 */ float unk260;
    /* 0x264 */ int unk264;
};

// 0x80046098
void CritterAI::startBreakApart()
{
    BreakApartTask* task = new BreakApartTask;
    float valueA = mCritter->mOpacity / 60.0f;
    task->unk264 = 0;
    task->mFramesLeft = 1;
    task->unk260 = valueA * 0.75f;
    addTask(task);
}

int BreakApartTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 90 of 322 instructions differ
    // (ours has 2 more), starting before the call to sprintf.
    Critter* c = mAI->mCritter;
    if (unk264 == 0) {
        Vec pos = c->mPosition;
        char name[256];
        sprintf(name, "characters/%s/fx/fx_break", (const char*)c->mSpecies);
        Mat m;
        if (findNodeResource(name, 0)) {
            pos.mZ -= c->getRadius() * c->mSpecies->mCollisionAspectRatio;
            c->getRotation().toTransform(pos, m);
            scaleRows(m, c->mSpecies->mDefaultScale);
            CellList cells(getThingCell(c));
            unk254.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
        } else {
            c->getRotation().toTransform(pos, m);
            CellList cells(getThingCell(c));
            unk254.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
        }
        c->setGun(0, 0);
        unk264++;
    }
    if (--mFramesLeft < 1) {
        if (randomInt(1, 1)) {
            PickupDesc drop;
            drop.mKind = findPickupKindName(c->mSpecies->mPickupType);
            if (drop.mKind) {
                drop.unk0 = (int)c->mOwner.mList;
                drop.unk4 = c->mOwnerIndex;
                drop.unk1C = c->getCenter();
                drop.unk28 = c->getRotation();
                drop.unk8 = 0;
                drop.unk14 = c->mZone;
                if (strcmp(drop.mKind, "honor_coin") == 0) {
                    ConfigTable cfg("controlSettings");
                    int per = cfg.getInt("coinHonor", 2);
                    int n = c->mSpecies->mPickupCount;
                    int need = (int)ceilf((fn_8000E4D0_inline()->getMaxHonor() - fn_8000E4D0_inline()->mHonor) / (float)per);
                    if (need < n) {
                        n = need;
                    }
                    for (int i = 0; i < n; i++) {
                        new Pickup(drop, 0);
                    }
                } else {
                    new Pickup(drop, 0);
                }
            }
        }
        c->fn_v22(0);
    }
    return 3;
}

// A pointer stored as an offset from itself (1 for none)
struct RezPtr {
    RezPtr(const char* p)
    {
        if (p) {
            unk0 = p - (const char*)this;
        } else {
            unk0 = 1;
        }
    }
    const char* fn_8004663C_inline_rel() const { return (const char*)this + unk0; }
    const char* fn_8004663C_inline() const
    {
        return unk0 == 1 ? 0 : fn_8004663C_inline_rel();
    }
    RezPtr& operator=(const RezPtr& o)
    {
        const char* p = o.fn_8004663C_inline();
        if (p) {
            unk0 = p - (const char*)this;
        } else {
            unk0 = 1;
        }
        return *this;
    }

    /* 0x00 */ int unk0;
};

// A pair of floats copied whole
struct RezPair {
    RezPair() {}
    RezPair(float x, float y) : unk0(x), unk4(y) {}
    RezPair(const RezPair& o) : unk0(o.unk0), unk4(o.unk4) {}

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// The rez/derez effect's noise
struct RezNoise {
    /* 0x00 */ int unk0;
    /* 0x04 */ RezPtr mNoiseTexture;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ RezPair unk20;
    /* 0x28 */ RezPair unk28;
    /* 0x30 */ char unk30[0x4];
    /* 0x34 */ int unk34;
};

// Settings with their defaults (nothing in the game uses this)
struct RezSettings {
    void fn_8004663C();

    /* 0x00 */ char unk0[0x14];
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ Vec unk1C;
    /* 0x28 */ Vec unk28;
    /* 0x34 */ Vec unk34;
    /* 0x40 */ Vec unk40;
    /* 0x4C */ float unk4C;
    /* 0x50 */ int unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ int unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ int unk60;
    /* 0x64 */ int unk64;
    /* 0x68 */ int unk68;
    /* 0x6C */ RezNoise unk6C;
};

extern Vec g_whiteF;
extern Vec g_blackF;

void RezSettings::fn_8004663C()
{
    unk18 = 0;
    unk14 = 1;
    unk1C = Vec(*(const Vec*)&g_whiteF);
    unk40 = Vec(*(const Vec*)&g_blackF);
    unk28 = unk40;
    unk34 = unk28;
    unk4C = 0.0f;
    unk5C = 0.5f;
    unk58 = 5;
    unk64 = 500;
    unk50 = 0;
    unk54 = 1.0f;
    unk60 = 0;
    unk68 = 1;
    RezNoise& n = unk6C;
    n.unk18 = 1.0f;
    n.unkC = 0.0f;
    n.unk8 = 0.0f;
    n.unk1C = 0.0f;
    n.unk20 = n.unk28 = RezPair(0.0f, 0.0f);
    n.unk34 = 0;
    n.unk14 = 0;
    n.unk10 = 0;
    n.unkC = 0.0f;
    n.unk8 = 30.0f;
    n.unk0 = 1;
    n.mNoiseTexture = RezPtr("interface/rez_derez/noise_000.tif");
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

static inline float fn_8004A518_inline(const Vec& a, const Vec& b)  // squared distance
{
    float x = a.mX - b.mX;
    float y = a.mY - b.mY;
    float z = a.mZ - b.mZ;
    return x * x + y * y + z * z;
}

// 0x8004A518
int WaitRescueCallTask::step()
{
    // NON-MATCHING: only the constant's place in .rodata differs (the unit's constants are out of
    // order: function order)
    Critter* critter = mAI->mCritter;
    float radius = 1.0f;
    CallBoard& callBoard = g_callBoard;
    if (callBoard.unk18.begin() == callBoard.unk18.end()) {
        return 3;
    }
    RescueCall* call;
    while ((call = g_callBoard.nextCall()) != 0) {
        if (call->unk0 == mId && fn_8004A518_inline(call->mPoint, critter->mPosition) < radius) {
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
    Critter* c = mAI->mCritter;
    Critter* p = fn_8000E4D0_inline();
    int sees = 0;
    float dx = c->mPosition.mX - p->mPosition.mX;
    float dz = c->mPosition.mZ - p->mPosition.mZ;
    float dy = c->mPosition.mY - p->mPosition.mY;
    Vec f = fn_8000E4D0_inline()->getRotation().getXAxis();
    if ((dx * f.mX) + (dz * f.mZ) + f.mY * dy <= 0.0f) {
        Vec b = -fn_8000E4D0_inline()->getRotation().getXAxis();
        if (b.mZ * dz + b.mX * dx + dy * b.mY <= 0.0f) {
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

int CallForRescueTask::step()
{
    // NON-MATCHING: the original calls CritterAI::startBreakApart where ours inlines it; ours
    // calls CritterAI::addTask, __14Class_800FE1A0 where the original inlines it; the
    // original's stack frame is 0x10 bytes larger; 72 of 150 instructions differ (ours has 21
    // more), starting before the call to Critter::takeDamage.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (unk10 == 0) {
        if (c->unk1B8 == 0) {
            c->unk1B8 = 1;
            c->takeDamage(1);
            if (c->mHealth == 0 && !(c->mFlags & 0x1000000)) {
                ai->startBreakApart();
                return 0;
            }
            g_callBoard.fn_8008F984(ai);
            g_callBoard.fn_8008FDA0(ai);
            c->playAnim(0x71, 4);
            ai->waitAnim();
            unk10++;
            return 0;
        }
    } else {
        if (unk10 != 1) {
            return 1;
        }
        ai->stopBlocking(0);
        ai->wait(0x1E, 0);
        ai->split(this);
        ai->fn_80046CA0();
        ai->facePoint(fn_8000E4D0_inline()->mPosition);
    }
    return 1;
}

// Sidesteps, left or right, if there is room
void CritterAI::fn_80046CA0()
{
    // NON-MATCHING: 48 of 157 instructions differ (ours has 11 fewer), starting before the call to
    // randomInt.
    Critter* c = mCritter;
    Vec p = c->mPosition;
    Vec off;
    if (randomInt(1) != 0) {
        off = -c->getRotation().getXAxis() * 1.5f;
    } else {
        off = c->getRotation().getXAxis() * 1.5f;
    }
    Vec to = off + p;
    if (isClear(c, to)) {
        c->playAnim(0x2A, 2);
        runTo(c->mSpecies->mRunSpeed, 1.0f, to, 0);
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
    return fn_80149624((BoxTree*)g_sim->things, critter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) ^ 1;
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

    /* 0x14 */ int unk14;
};

// 0x80046FEC
int PullRopeTask::step()
{
    CritterAI* ai = mAI;
    if (unk14 == 0) {
        ai->mCritter->playAnim(0x28, 2);
        unk14 = 1;
    }
    if (unk14 == 1) {
        if (!ai->moveWithGravity(mAI->mCritter->getRotation(), Vec(0.0f, 0.0f, 0.0f), 1, 0)) {
            s_ropeStillFrames++;
        }
        if (100 < s_ropeStillFrames) {
            unk14 = 2;
        }
        return 3;
    }
    return 5;
}

// 0x8004A858
void makePullRope(CritterAI* ai, const char* arg)
{
    PullRopeTask* task = new PullRopeTask;
    task->unk14 = 0;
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
JACK_BEHAVIOUR("follow", fn_800437A0);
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);

inline void* findNodeResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), a);
}

#include "elem/unk_static88.h"
