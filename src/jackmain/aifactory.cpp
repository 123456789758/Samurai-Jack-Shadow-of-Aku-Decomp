#line 2 "c:/ad/jack/src/jackmain/aifactory.cpp"
// The file name is made up (the original's isn't known).
// Behaviours of the factory's enemies and of the villagers: the gas plant, the slave driver (its
// electric blast and shock), the spiderbots and their tankbot, the drones, the villagers that run
// to a rescue node, and the chicken that grows when it is hit. Behaviour tasks of the AI
// controller, their factories and message handlers. The names are made up, and the unmatched
// functions keep their address names.
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include "elem/fixedstring.h"
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/sweep.h"
#include "elem/sound.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/sharedvar.h"
#include "elem/mud/configtable.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/missiontracker.h"
#include "jackmain/vecops.h"
#include "jackmain/damagezone.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/aishared.h"
#include "elem/unk_atof.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
CellId getThingCell(Thing* o);  // its cell
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
void* findNodeResource(const char* name, ResourceSet* a);  // a 'node' resource
void* findSoundResource(const char* name, ResourceSet* a);  // a 'wave' resource
int getSpeciesDamage(Species* p);  // its damage (jackmain/species.cpp)
void sendNodeEvent(CritterAI* ai, const char* event);  // jackmain/aicombat.cpp
void makeSpore(CritterAI* ai, const char* arg);   // "gas_plant" (jackmain/aicontroller.cpp)
extern Mat g_identity;
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" float ceilf(float x);

// What a character's unk17C points to: a base, at 0x3C, of a transform node it rides
class RideBase {
public:
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // a point

    /* 0x00 */ int unk0;
};

// What makes a pickup (jackmain/pickup.cpp)
struct PickupDesc {
    PickupDesc();
    ~PickupDesc();

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ const char* mKind;
    /* 0x10 */ int unk10;
    /* 0x14 */ void* unk14;  // its cell
    /* 0x18 */ int unk18;
    /* 0x1C */ Vec mPosition;
    /* 0x28 */ Quat mRotation;
};

class Pickup {
public:
    Pickup(const PickupDesc& d, int* made);

    /* 0x00 */ char unk0[200];
};

const char* findPickupKindName(const char* name);  // a pickup kind's name, if there is one (jackmain/pickup.cpp)

// A landing contact (type 2)
struct LandingMessage {
    LandingMessage(Critter* from, const Vec& p, const SurfaceInfo* m) : mPoint(p)
    {
        unk0 = 2;
        unk4 = from;
        mSurface = m;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ const SurfaceInfo* mSurface;  // what it landed on
};

static inline RideBase* fn_8005AC14_inline(Critter* c)  // what it rides
{
    return (RideBase*)c->mOwner.mList;
}

// 0x800605CC
// The gas plant's messages: a hit kills it when it runs out of health
void gasPlantMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    const HitMessage* msg2 = (const HitMessage*)msg;
    if (*msg == 3 && critter->mAIState == 0 && !critter->unk1B8) {
        critter->takeDamage((int)critter->adjustDamage((float)msg2->mKind, msg2->unk1C));
        if (critter->mHealth != 0) {
            makeOuch(ai, 0);
        } else {
            critter->mAIState = 1;
            ai->gasPlantDeath();
        }
    }
}

// The gas plant dies: it drops its pickups (honor coins by the player's missing health)
class GasPlantDeathTask : public AITask {
public:
    // 0x80060690: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x8005AC14
int GasPlantDeathTask::step()
{
    Critter* critter = mAI->mCritter;
    switch (unk14) {
    case 0:
        ((BoxTree*)g_sim->things)->removeLeaf((BoxTreeLeaf*)critter);
        critter->playAnim(99, 4);
        unk14++;
        break;
    case 1:
        if (!mAI->fn_800063C4()) {
            break;
        }
        critter->setGun(0, 0);
        PickupDesc pickupDesc;
        pickupDesc.mKind = findPickupKindName(critter->mSpecies->mPickupType);
        if (pickupDesc.mKind) {
            pickupDesc.unk0 = (int)critter->mOwner.mList;
            pickupDesc.unk4 = critter->mOwnerIndex;
            pickupDesc.mPosition = critter->getCenter();
            pickupDesc.mRotation = critter->getRotation();
            pickupDesc.unk8 = 0;
            pickupDesc.unk14 = critter->mZone;
            if (!strcmp(pickupDesc.mKind, "honor_coin")) {
                ConfigTable table("controlSettings");
                int per = table.getInt("coinHonor", 2);
                int count = critter->mSpecies->mPickupCount;
                Critter* critter2 = fn_8000E4D0_inline();
                int index = (int)ceilf((critter2->getMaxHonor() - fn_8000E4D0_inline()->mHonor) / (float)per);
                if (index < count) {
                    count = index;
                }
                for (int i = 0; i < count; i++) {
                    new Pickup(pickupDesc, 0);
                }
            } else {
                new Pickup(pickupDesc, 0);
            }
        }
        critter->fn_v22(0);
        return 1;
    }
    return 3;
}

// 0x800606C0
void CritterAI::gasPlantDeath()
{
    GasPlantDeathTask* task = new GasPlantDeathTask;
    task->unk14 = 0;
    addTask(task);
}

// 0x8005AEB4
// The slave driver's messages
void slaveDriverMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    const HitMessage* msg2 = (const HitMessage*)msg;
    switch (*msg) {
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
    case 3:
        if (critter->mAIState != 3) {
            critter->mAIState = 2;
            if (!critter->unk1B8) {
                critter->takeDamage((int)critter->adjustDamage((float)msg2->mKind, msg2->unk1C));
                critter->setKnockback(msg2->mDamage);
            } else {
                critter->setKnockback(msg2->mDamage * 0.25f);
            }
            makeOuch(ai, 0);
        }
        break;
    }
}

// "slave_driver_thunder": waits for the player to turn away, then sets off an electric blast
class SlaveDriverThunderTask : public AITask {
public:
    virtual ~SlaveDriverThunderTask();
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float mTriggerDist;  // how close the player has to be
    /* 0x1C */ Sound* mShieldSound;
    /* 0x20 */ void* unk20;
};

// 0x80060720
void makeSlaveDriverThunder(CritterAI* ai, const char* arg)
{
    SlaveDriverThunderTask* task = new SlaveDriverThunderTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->mTriggerDist = (float)atof(arg);
    } else {
        task->mTriggerDist = 11.0f;
    }
    ai->mCritter->mAIState = 1;
    task->mShieldSound = 0;
    task->unk20 = findSoundResource("characters/slave_driver/fx/slave_sheild", 0);
    if (task->unk20 != 0) {
        task->mShieldSound = createSound((const SoundData*)task->unk20, 0x20, 0);
    }
    ai->addTask(task);
}

int SlaveDriverThunderTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 258 instructions differ,
    // starting before the call to BehaviorScheduler::dropOthers.
    Critter* c = mAI->mCritter;
    if (c->mAIState == 2) {
        mAI->dropOthers();
        c->mAIState = 1;
        unk14 = 0;
        return 0;
    }
    switch (unk14) {
    case 0:
        mAI->fn_80047944();
        unk14++;
        return 0;
    case 1:
        mAI->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2: {
        Critter* p = fn_8000E4D0_inline();
        if (fn_vecops_inline3(c->mPosition, p->mPosition) <= mTriggerDist) {
            Vec f = c->getRotation().getYAxis();
            Vec v = fn_8000E4D0_inline()->getVelocity();
            if (fn_vecops_inline(f, v) < 0.0f) {
                unk14++;
            }
        }
        return 3;
    }
    case 3:
        c->playAnim(0x87, 4);
        mAI->waitSeconds(1.0f, 0);
        unk14++;
        return 0;
    case 4: {
        CellPosition blast(c->localToWorld(Vec(0.0f, 0.0f, 0.0f)), getThingCell(c));
        DamageZone::fn_8006F780("characters/slave_driver/fx/fx_electro_blast", &blast, c, 0, g_identity, (float)getSpeciesDamage(c->mSpecies), 0.8f, 1.0f, 1.0f)->fn_8006EC50();
        if (mShieldSound) {
            if (!mShieldSound->isPlaying()) {
                mShieldSound->play();
            }
            if (mShieldSound->is3D() != 0) {
                mShieldSound->setPosition(c->mPosition);
            }
        }
        unk14++;
    }
    case 5:
        c->mAIState = 3;
        mAI->waitSeconds(1.6f, 0);
        unk14++;
        return 0;
    default:
        return 3;
    case 6:
        c->playAnim(2, 2);
        c->mAIState = 1;
        mAI->waitSeconds((float)randomInt(1, 3), 0);
        unk14++;
        return 0;
    case 7:
        mAI->dropOthers();
        unk14 = 0;
        return 0;
    }
    unk14++;
    return 0;
}

// 0x800607F0
SlaveDriverThunderTask::~SlaveDriverThunderTask()
{
    if (mShieldSound) {
        mShieldSound->stop();
        mShieldSound->releaseWhenDone();
    }
}

// "slave_driver_guard": walks its path, guards the platform it stands on and shocks the player
class SlaveDriverGuardTask : public AITask {
public:
    // 0x80060880: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Path* mPath;
};

int SlaveDriverGuardTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 96 of 464 instructions differ
    // (ours has 2 fewer), starting before the call to CritterAI::patrolPath.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 0:
        if (mPath) {
            ai->patrolPath(mPath);
            unk14++;
            return 2;
        }
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->waitPlayerAway(7.0f);
        unk14++;
        return 0;
    case 2:
        ai->dropOthers();
        ai->wait(randomInt(1, 10), 0);
        unk14++;
        return 0;
    case 3: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        RideBase* r = fn_8005AC14_inline(c);
        if (!r) {
            return 1;
        }
        float dp = fn_vecops_inline3(pp, r->fn_v01(0));
        float dc = fn_vecops_inline3(cp, fn_8005AC14_inline(c)->fn_v01(0));
        if (dc < 5.0f || dp < dc) {
            float d = fn_vecops_inline3(pp, cp);
            if (d < 5.0f && fabsf(pp.mZ - cp.mZ) > 3.0f) {
                ai->dropOthers();
                unk14 = 0;
                return 3;
            }
            ai->startRunAtPlayer(2.0f, 0x85, 1);
            unk14 = 5;
            return 2;
        }
        ai->dropOthers();
        if (dp - dc > 5.0f) {
            unk14 = 4;
            return 3;
        }
        if (fn_vecops_inline3(pp, cp) < 2.0f) {
            if (randomInt(2)) {
                ai->fn_80044144(0.0f, 0.0f, 1);
                unk14 = 5;
                return 0;
            }
            unk14 = 9;
            return 3;
        }
        int done = 0;
        Quat q = ai->fn_80044144_inline(c->getRotation(), pp - cp, &done);
        c->fn_800683D4(c->Task::mManager->mScaledFrameTime, c->mPosition, q);
        return 3;
    }
    case 4: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        RideBase* r = fn_8005AC14_inline(c);
        if (!r) {
            return 1;
        }
        if (fn_vecops_inline3(pp, cp) > 3.5f) {
            Vec dir = r->fn_v01(0) - c->mPosition;
            dir.mZ = 0.0f;
            if (0.5f >= fn_vecops_inline(dir, dir)) {
                unk14 = 10;
                return 3;
            }
            int done;
            Quat q = ai->fn_80044144_inline(c->getRotation(), dir, &done);
            float s = ai->mCritter->mSpecies->mWalkSpeed * c->mScale;
            Vec f = q.getYAxis();
            Vec v(f.mX * s, f.mY * s, f.mZ * s);
            ai->moveWithGravity(q, v, 1, 0);
            return 3;
        }
        unk14 = 2;
        return 3;
    }
    case 5:
        unk14 = 6;
        ai->fn_800432F8(ai->mCritter, 0, "characters/slave_driver/fx/fx_electro_shock", 0, "m_probe", 1, 0x75);
        return 2;
    case 6:
        unk14 = 7;
        ai->punch(0x85, 2);
        return 2;
    case 7:
        ai->wait(randomInt(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 8:
        if (ai->fn_800063C4()) {
            ai->dropOthers();
            ai->startRunAtPlayer(2.0f, 0x86, 1);
            unk14 = 9;
            return 2;
        }
        return 3;
    case 9:
        ai->shootAtPlayer(0x86, 0);
        unk14 = 10;
        return 3;
    case 10:
        ai->dropOthers();
        unk14 = 0;
        ai->fn_80044144(0.0f, 0.0f, 1);
        return 0;
    default:
        return 1;
    }
    unk14++;
    return 0;
}

// 0x800608B0
void makeSlaveDriverGuard(CritterAI* ai, const char* arg)
{
    SlaveDriverGuardTask* task = new SlaveDriverGuardTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->mPath = findPath(arg);
    } else {
        task->mPath = 0;
    }
    ai->mCritter->mAIState = 0;
    ai->addTask(task);
}

// "slave_driver": paces, and shocks the player when it comes level with it
class SlaveDriverTask : public AITask {
public:
    // 0x8006093C: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
};

int SlaveDriverTask::step()
{
    // NON-MATCHING: 40 of 206 instructions differ (ours has 4 more), starting before the call to
    // CritterAI::fn_80044144.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 1:
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 2: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        if (3.0f < fabsf(pp.mZ - cp.mZ)) {
            unk14 = 0;
            ai->fn_80044144(0.0f, 0.0f, 1);
            return 3;
        }
        ai->wait(randomInt(0x1E, 100), 0);
    }
        unk14++;
        return 0;
    case 3:
        ai->fn_800432F8(c, 0, "characters/slave_driver/fx/fx_electro_shock", 0, "m_probe", 0, 0x75);
        unk14++;
        return 2;
    case 4:
        ai->startRunAtPlayer(2.0f, 0x85, 1);
        unk14++;
        return 2;
    case 5:
        ai->punch(0x85, 2);
        unk14++;
        return 2;
    case 6:
        ai->wait(randomInt(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 7:
        if (c->mAnim && 1.0f < c->mAnimPlayer->getTime()) {
            return 3;
        }
        unk14++;
    case 8:
        ai->dropOthers();
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 9:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 10: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        float d = fn_vecops_inline3(pp, cp);
        if (5.0f <= d || fabsf(pp.mZ - cp.mZ) <= 3.0f) {
            ai->shootAtPlayer(0x86, 1);
        }
        unk14 = 0;
        return 3;
    }
    default:
        return 3;
    }
    unk14++;
    return 0;
}

// 0x8006096C
void makeSlaveDriver(CritterAI* ai, const char* arg)
{
    SlaveDriverTask* const task = new SlaveDriverTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->unk18 = (float)atof(arg);
    } else {
        task->unk18 = 20.0f;
    }
    ai->mCritter->mAIState = 0;
    ai->addTask(task);
}

// "spiderbot": walks off when it can't get through, otherwise comes at the player
class SpiderbotTask : public AITask {
public:
    // 0x80060A08: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float mLastDist;  // its distance from the origin last frame
    /* 0x20 */ int mStuckFrames;    // frames it hasn't moved
};

int SpiderbotTask::step()
{
    // NON-MATCHING: 47 of 225 instructions differ, starting before the call to
    // CritterAI::fn_80047944.
    CritterAI* ai = mAI;
    Critter* const c = ai->mCritter;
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
        ai->wait(0x3C, 0);
        unk14++;
        return 0;
    case 3:
        ai->waitPlayerAway(10.0f);
        unk14++;
        return 0;
    case 4: {
        ai->dropOthers();
        SweepHit hit;
        Vec d = mAI->mCritter->mPosition - fn_8000E4D0_inline()->mPosition;
        fn_vecops_inline2(d, 1.0f);
        if (sweepCritter(c, 0.6f, mAI->mCritter->mPosition, mAI->mCritter->mPosition + d, &hit, 0x10)) {
            ai->dropOthers();
            mStuckFrames = 0;
            unk14 = 1;
            return 3;
        }
        ai->startRunAtPlayer(0.0f, 0x2A, -1);
        unk14++;
        return 2;
    }
    case 5: {
        Critter* p = fn_8000E4D0_inline();
        float a = fn_vecops_inline3(c->mPosition, Vec(0.0f, 0.0f, 0.0f));
        float b = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (fabsf(a - mLastDist) < 0.06 && ++mStuckFrames > 0x3C) {
            unk14 = 6;
        }
        mLastDist = a;
        if (10.0f < b) {
            unk14++;
        }
        return 3;
    }
    case 6:
        ai->dropOthers();
        mStuckFrames = 0;
        unk14 = 0;
        return 3;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

// 0x80060A38
void makeSpiderbot(CritterAI* ai, const char* arg)
{
    SpiderbotTask* const task = new SpiderbotTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->unk18 = (float)atof(arg);
    } else {
        task->unk18 = 20.0f;
    }
    task->mStuckFrames = 0;
    ai->addTask(task);
}

// Shoots at the player now and then
class ShootSometimesTask : public AITask {
public:
    // 0x80060AD0: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
};

// 0x80060B00
void CritterAI::shootNowAndThen(float time)
{
    ShootSometimesTask* task = new ShootSometimesTask;
    task->unk14 = 0;
    task->unk18 = time;
    addTask(task);
}

// 0x80060B70
int ShootSometimesTask::step()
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
        ai->playAnimAndWait(randomInt(2) ? 0x91 : 0x92);
        unk14++;
        return 0;
    case 3:
        ai->wait(randomInt(0x3C, 0xB4), 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

// "spiderbot_sniper"
class SpiderbotSniperTask : public AITask {
public:
    // 0x80060C54: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
};

// 0x8005C1DC
int SpiderbotSniperTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 2:
        ai->shootNowAndThen(unk18 + 5.0f);
        unk14++;
        return 2;
    case 3:
        ai->waitWhilePlayerNear(unk18 + 10.0f);
        unk14++;
        return 0;
    case 4:
        ai->dropOthers();
        unk14 = 0;
        return 3;
    }
    return 3;
}

// 0x80060C84
void makeSpiderbotSniper(CritterAI* ai, const char* arg)
{
    SpiderbotSniperTask* task = new SpiderbotSniperTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->unk18 = (float)atof(arg);
    } else {
        task->unk18 = 20.0f;
    }
    ai->addTask(task);
}

// "spiderbot_tankbot": rides out, then splits into a spiderbot and its exploding tank
class SpiderbotTankbotTask : public AITask {
public:
    // 0x80060D14: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ Critter* mSpiderbot;
    /* 0x20 */ Critter* mTank;
};

// 0x8005C304
int SpiderbotTankbotTask::step()
{
    Critter* critter = mAI->mCritter;
    switch (unk14) {
    case 0:
        mAI->fn_80047944();
        unk14++;
        return 0;
    case 1:
        mAI->rideOutAndShoot(unk18);
        unk14++;
        return 2;
    case 2:
        if (critter && fn_8005AC14_inline(critter)) {
            const Vec& cp = critter->mPosition;
            if (6.0f < fn_vecops_inline3(cp, fn_8005AC14_inline(critter)->fn_v01(0))) {
                unk14++;
            }
        }
        return 3;
    case 3:
        mAI->waitPlayerAway(10.0f);
        unk14++;
        return 0;
    case 4: {
        mAI->dropOthers();
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("spiderbot");
            desc.mName = "spiderbot_eject";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.unk38 = 0;
            desc.mPosition = critter->getCenter();
            desc.mRotation = critter->getRotation();
            desc.mCell = critter->mZone;
            mSpiderbot = desc.make(0);
        }
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("spiderbot_tankbot_explode");
            desc.mName = "tankbot_splode";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.unk38 = 0;
            desc.mPosition = critter->getCenter();
            desc.mRotation = critter->getRotation();
            desc.mCell = critter->mZone;
            mTank = desc.make(0);
        }
        unk14++;
        return 3;
    }
    default:
        critter->fn_v22(1);
        return 1;
    }
}

// 0x80060D44
void makeSpiderbotTankbot(CritterAI* ai, const char* arg)
{
    SpiderbotTankbotTask* task = new SpiderbotTankbotTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->unk18 = (float)atof(arg);
    } else {
        task->unk18 = 40.0f;
    }
    ai->addTask(task);
}

// "spiderbot_eject": jumps off its tank away from the player, then becomes a spiderbot
class SpiderbotEjectTask : public AITask {
public:
    // 0x80060DD4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ char unk18[0x4];  // the size is 0x1C (new in the original)
};

// 0x8005C648
int SpiderbotEjectTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    Vec delta = critter2->mPosition - critter->mPosition;  // overwritten before its only use
    switch (unk14) {
    case 0:
        critter->playAnim(0x9F, 4);
        unk14++;
    case 1:
        if (1.0f > critter->mAnimPlayer->getProgress()) {
            if (critter->mAnimPlayer->getTime() * 60.0f < 41.0f) {
                delta = -(fn_8000E4D0_inline()->mPosition - mAI->mCritter->mPosition);
                fn_vecops_inline2(delta, 3.0f);
                ai->CritterController::mVelocity = delta;
                ai->moveWithGravity(critter->getRotation(), delta, 1, 1);
            }
            return 3;
        }
        unk14++;
    case 2:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 3:
        ai->wait(0xB4, 0);
        unk14++;
        return 0;
    case 4:
        makeSpiderbot(ai, "");
        unk14++;
        return 2;
    case 5:
        return 1;
    default:
        return 3;
    }
}

// 0x80060E04
void makeSpiderbotEject(CritterAI* ai, const char* arg)
{
    SpiderbotEjectTask* task = new SpiderbotEjectTask;
    task->unk14 = 0;
    ai->addTask(task);
}

// "tankbot_splode": rolls at the player and blows up
class TankbotSplodeTask : public AITask {
public:
    // 0x80060E64: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ EffectHandle mExplosion;
    /* 0x24 */ Vec mTarget;  // where it rolls
    /* 0x30 */ int unk30;
};

int TankbotSplodeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 27 of 393 instructions differ
    // (ours has 2 more), starting before the call to CritterAI::wait.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk30) {
    case 0:
        ai->wait(8, 0);
        unk30++;
        return 0;
    case 1:
        mTarget = fn_8000E4D0_inline()->mPosition - c->mPosition;
        fn_vecops_inline2(mTarget, 20.0f);
        unk30++;
    case 2:
        c->playAnim(0x28, 2);
        ai->runTo(3.0f, 1.0f, c->mPosition + mTarget, 0);
        unk30++;
        return 2;
    case 3:
        ai->blink();
        unk30++;
        return 2;
    case 4:
        ai->wait(0xB4, 0);
        unk30++;
        return 0;
    case 5: {
        ai->dropOthers();
        Vec pos = c->mPosition;
        Mat m;
        char name[256];
        sprintf(name, "characters/%s/fx/fx_explode", (const char*)c->mSpecies);
        if (findNodeResource(name, 0)) {
            EffectHandle& fx = mExplosion;
            pos.mZ -= c->getRadius() * c->mSpecies->mCollisionAspectRatio;
            Quat q = c->getRotation();
            q.toTransform(pos, m);
            CellList cells(getThingCell(c));
            fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
        } else {
            EffectHandle& fx = mExplosion;
            Quat q = c->getRotation();
            q.toTransform(pos, m);
            CellList cells(getThingCell(c));
            fx.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
        }
        c->setGun(0, 0);
        unk30++;
    }
    case 6: {
        Critter* p = fn_8000E4D0_inline();
        if (fn_vecops_inline3(c->mPosition, p->mPosition) < 5.0f && 99 != p->mAnim && p->mAnim != 0x57 && !p->unk1B8) {
            p->handleMessage(tempPtr(SenderMessage(0x2A, c)));
            fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, c->mPosition, 0.4f, getSpeciesDamage(mAI->mCritter->mSpecies), 0x40, 0)));
            unk30++;
            return 3;
        }
    }
    default:
        c->fn_v22(1);
        return 1;
    }
}

// 0x80060EB4
void makeTankbotSplode(CritterAI* ai, const char* arg)
{
    TankbotSplodeTask* task = new TankbotSplodeTask;
    task->unk30 = 0;
    task->unk14 = 1;
    ai->addTask(task);
}

// Rides out, runs at the player and shoots
class RideOutAndShootTask : public AITask {
public:
    // 0x80060F24: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
};

// 0x8005CF78
int RideOutAndShootTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 1:
        ai->runAtPlayer(randomInt(0x3C, 0xB4), 0x2A, 2.0f, 1, 0.0f);
        unk14++;
        return 3;
    case 2:
        ai->shootAtPlayer(0x86, 0);
        unk14++;
        return 3;
    case 3:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 4:
        ai->wait(0x3C, 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

// 0x80060F54
void CritterAI::rideOutAndShoot(float time)
{
    RideOutAndShootTask* task = new RideOutAndShootTask;
    task->unk14 = 0;
    task->unk18 = time;
    addTask(task);
}

// Blinks the character, faster and faster
class BlinkTask : public AITask {
public:
    // 0x80060FC4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mFrames;
    /* 0x1C */ int mLitFrames;  // frames left lit
};

// 0x8005D07C
int BlinkTask::step()
{
    Vec4 c1(0.0f, 0.0f, 0.0f, 0.0f);
    Vec4 c2(0.0f, 0.5f, 0.0f, 0.0f);
    int count = ++mFrames;
    int every;
    if (count <= 0x3C) {
        every = 0x1E;
    } else if (count <= 0x78) {
        every = 0x14;
    } else {
        every = 10;
    }
    if (mFrames == mFrames / every * every) {
        mLitFrames = 3;
    }
    if (mLitFrames) {
        c1.set(0.5f, 0.0f, 0.0f, 1.0f);
        c2.set(0.5f, 0.0f, 0.0f, 1.0f);
        mLitFrames--;
    }
    AnimPlayer* anim = mAI->mCritter->mAnimPlayer;
    anim->mColors = c1;
    anim->unk6C = c2;
    return 3;
}

// 0x80060FF4
void CritterAI::blink()
{
    BlinkTask* task = new BlinkTask;
    task->unk14 = 0;
    task->mFrames = 0;
    task->mLitFrames = 5;
    addTask(task);
}

// "drone": guards a point, flies at the player and punches
class DroneTask : public AITask {
public:
    // 0x80061060: the implicit destructor
    virtual int step();
    virtual int onEvent(int msg);

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ Vec mTarget;  // where it guards
};

int DroneTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; an if/else is laid out the
    // other way round; 166 of 838 instructions differ (ours has 4 fewer), starting before the call
    // to CritterAI::fn_80047944.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E4D0_inline();
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 1:
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 2:
        if (!ai->fn_800063C4()) {
        } else {
            unk14++;
        }
        return 3;
    case 3: {
        if (fn_vecops_inline3(c->mPosition, mTarget) > c->unk220 && fn_vecops_inline3(p->mPosition, mTarget) > c->unk220) {
            c->playAnim(2, 2);
            unk14 = 0;
            return 0;
        }
        Vec dir = fn_8000E4D0_inline()->mPosition - ai->mCritter->mPosition;
        float d = fastSqrt(dir.lengthSquared());
        if (1.5 < d) {
            float s;
            if (7.0f > d) {
                c->playAnim(0x28, 2);
                c->mAnimPlayer->setSpeed(c->mSpecies->mWalkAnimSpeed);
                s = mAI->mCritter->mSpecies->mWalkSpeed;
                unk1C = 1;
            } else {
                c->playAnim(0x2A, 2);
                s = mAI->mCritter->mSpecies->mRunSpeed;
                c->mAnimPlayer->setSpeed(c->mSpecies->mRunAnimSpeed);
                unk1C = 0;
                c->mAIState = 1;
            }
            int done;
            const Quat& q = mAI->fn_80044144_inline(mAI->mCritter->getRotation(), dir, &done);
            dir = c->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - c->mPosition;
            fn_vecops_inline2(dir, s);
            ai->CritterController::mVelocity = dir;
            ai->moveWithGravity(q, dir, 1, 0);
        }
    }
    case 4: {
        float d = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (d < 2.5) {
            unk14 = 5;
            return 3;
        }
        if (d > 9.0f && randomInt(0xFA) == 1) {
            SweepHit hit;
            Vec dd = fn_8000E4D0_inline()->mPosition - mAI->mCritter->mPosition;
            if (sweepSphere(mAI->mCritter->mPosition, 0.3f, mAI->mCritter->mPosition + dd, &hit) != 1) {
                ai->droneDive();
                unk14 = 5;
                return 0;
            }
        }
        return 3;
    }
    case 5:
        if (!unk1C) {
            c->playAnim(0x37, 4);
            c->mAIState = 2;
            unk1C = 1;
        }
        unk14++;
    case 6:
        ai->wait(0x1E, 0);
        if (3.0f > fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
            unk14++;
        } else {
            unk14 = 2;
        }
        return 0;
    case 7:
        ai->facePoint(Vec(p->mPosition));
        unk14++;
        return 0;
    case 8:
        if (!p->unk1B8) {
            SweepHit hit;
            if (sweepCritter(ai->mCritter, 0.15f, ai->mCritter->mPosition, fn_8000E4D0_inline()->mPosition, &hit, 0x10) &&
                hit.mThing != fn_8000E4D0_inline()) {
                unk14 = 10;
                return 3;
            }
            c->playAnim(ai->fn_80005A98(0x84, 0), 4);
            unk14++;
            return 3;
        }
        unk14 = 10;
        return 3;
    case 9: {
        SweepHit hit;
        AnimPlayer* a = c->mAnimPlayer;
        int anim = c->mResource;
        float t = a->getTime() - 1.0f / 60.0f;
        if (t < 0.0f) {
            t = 0.0f;
        }
        Vec f1;
        Vec f0;
        f0 = a->fn_800F0F28(t, "m_fist", anim);
        f1 = a->fn_800F0F28(a->getTime(), "m_fist", anim);
        Vec w1;
        Vec w0;
        Mat m;
        mAI->mCritter->getTransform(m);
        transformPoint(m, f1, w1);
        transformPoint(m, f0, w0);
        if (w0.mZ != 0.0f && w0 != w1) {
            if (sweepCritter(mAI->mCritter, 0.2f, w0, w1, &hit, 0x10) ||
                fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, w1) < fn_8000E4D0_inline()->getRadius()) {
                Critter* pl = fn_8000E4D0_inline();
                if (fn_vecops_inline3(pl->mPosition, w1) < pl->getRadius() ||
                    ((Thing*)hit.mThing)->asCritter() == (int)fn_8000E4D0_inline()) {
                    Critter* me = mAI->mCritter;
                    int dmg = getSpeciesDamage(me->mSpecies);
                    if (me->mAnim == 0x87) {
                        Vec dir = (fn_8000E4D0_inline()->mPosition - me->mPosition).normalized();
                        Vec push = dir * 10.0f + Vec(0.0f, 0.0f, fastSqrt(500.0f));
                        fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(me, push, dmg)));
                    }
                    fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(me, me->getCenter(), 0.0f, dmg, -1, 0)));
                    unk14++;
                    return 3;
                }
            }
        }
        if (mAI->mCritter->mAnimPlayer->getProgress() < 1.0f) {
            return 3;
        }
        unk14++;
    }
    case 10:
        ai->playAnimAndWait(0x91);
        unk14++;
        return 3;
    case 11:
        ai->wait(0x3C, 0);
        unk14 = 2;
        return 0;
    default:
        return 3;
    }
    unk14++;
    return 3;
}

// 0x80061090
int DroneTask::onEvent(int msg)
{
    unk14 = 2;
    return 1;
}

// 0x800610A0
void makeDrone(CritterAI* ai, const char* arg)
{
    DroneTask* const task = new DroneTask;
    task->unk14 = 0;
    if (strlen(arg)) {
        task->unk18 = (float)atof(arg);
    } else {
        task->unk18 = 20.0f;
    }
    task->unk1C = 0;
    task->mTarget = fn_8005AC14_inline(ai->mCritter)->fn_v01(0);
    ai->addTask(task);
}

// Flies at the player, walking or running by how far it is
class FlyAtPlayerTask : public AITask {
public:
    // 0x80061180: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mAnim;
    /* 0x1C */ int* mWalks;  // set to whether it walks
};

// 0x8005DECC
int FlyAtPlayerTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk14) {
    case 0:
        if (10.0f > fn_vecops_inline3(critter->mPosition, fn_8000E4D0_inline()->mPosition)) {
            mAnim = 0x28;
            *mWalks = 1;
        } else {
            mAnim = 0x2A;
            *mWalks = 0;
        }
        unk14++;
    case 1:
        ai->startRunAtPlayer(2.0f, mAnim, 1);
        unk14++;
        return 3;
    case 2:
        return 3;
    }
    return 3;
}

// 0x800611B0
void CritterAI::flyAtPlayer(int* out)
{
    FlyAtPlayerTask* task = new FlyAtPlayerTask;
    task->unk14 = 0;
    task->mWalks = out;
    task->mAnim = 0x28;
    addTask(task);
}

// The drone's messages
void fn_8005DFF4(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: register allocation differs near the call to Critter::fn_8006B858.
    Critter* c = ai->mCritter;
    const HitMessage* m = (const HitMessage*)msg;
    int s;
    switch (*msg) {
    case 0x1D:
        if (c->mAIState == 8 || c->mAIState == 4) {
            return;
        }
        if (!(3.0f > fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition))) {
            return;
        }
        goto block;
    case 0x1E:
        if (!msg[2]) {
            return;
        }
        if (c->mAIState != 0x20) {
            return;
        }
        c->fn_8006B858(0);
        c->mAIState = 1;
        return;
    case 2:
        if (c->mAIState != 4) {
            return;
        }
        ai->droneFall();
        return;
    case 0x28:
        c->setKnockback(*(const float*)&msg[2]);
        startPushedBack(ai, (Critter*)msg[3]);
        return;
    case 3:
        s = c->mAIState;
        if (s == 4) {
            ai->droneFall();
            return;
        }
        if (s == 8) {
            c->takeDamage(m->mKind);
            c->mFlashTime = 0x14;
            if (c->mHealth > 0 && m->mKind < 0x65) {
                return;
            }
            ai->startBreakApart();
            return;
        }
        if (randomInt(100) > 0x32 || (m->unk20 && !strcmp((const char*)m->unk20, "double_jump_attack"))) {
            c->setKnockback(m->mDamage);
            ai->droneFall();
            return;
        }
        if (s == 0x20) {
            goto knocked;
        }
        goto fall;
    case 0x1F:
        if (c->mAIState == 4 || c->mAIState == 8) {
            return;
        }
        if (c->mAIState == 0x20) {
            goto knocked;
        }
        goto fall;
    default:
        return;
    }
    return;
knocked:
    sendNodeEvent(ai, 0);
    c->fn_8006B858(1);
    c->playAnim(0xCF, 4);
    return;
fall:
    sendNodeEvent(ai, 0);
block:
    c->fn_8006B858(1);
    c->playAnim(0x52, 2);
    c->mAIState = 0x20;
}

// 0x80061220
void droneMessage(CritterAI* ai, const int* msg)
{
}

// 0x80061224
void fn_80061224()
{
}

// The drone falls out of the air when it is hit
class DroneFallTask : public AITask {
public:
    // 0x80061228: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float mGroundHeight;
    /* 0x1C */ Vec unk1C;
};

int DroneFallTask::step()
{
    // NON-MATCHING: the turn and the velocity get each other's saved registers, and the copy into
    // ai->unk0 reads v through its address register where the original reads the frame
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 0: {
        c->mAIState = 8;
        unk14 = 3;
        SweepHit hit;
        SweepHit* h = &hit;
        Vec d(0.0f, 0.0f, -8.0f);
        Vec to = c->mPosition + d;
        if (sweepSphere(c->mPosition, 0.1f, to, h)) {
            mGroundHeight = h->mPoint.mZ + 0.55f;
        }
        unk1C.set(0.0f, 0.0f, 0.0f);
        return 3;
    }
    case 2:
        c->mAIState = 8;
        c->playAnim(0xDA, 4);
        unk14 = 3;
        return 0;
    case 3: {
        Vec mv;
        Quat tq;
        Quat r;
        r = c->getRotation();
        c->mAnimPlayer->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &tq, 0);
        Vec v = mv * 60.0f;
        tq *= r;
        Mat m;
        tq.toMatrix(m);
        transformPoint(m, v, v);
        ai->CritterController::mVelocity = v;
        ai->moveWithGravity(r, v, 1, 0);
    }
    // fall through
    case 4:
        if (ai->fn_800063C4()) {
            c->playAnim(0xDB, 2);
            ai->wait(0xF0, 0);
            unk14 = 5;
            return 0;
        }
        return 3;
    case 5:
        c->playAnim(0xDC, 4);
        unk14 = 6;
        return 0;
    case 6:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        c->mAIState = 2;
        return 1;
    }
    return 3;
}

// 0x80061258
void CritterAI::droneFall()
{
    DroneFallTask* task = new DroneFallTask;
    Critter* critter = mCritter;
    if (critter->mAIState == 4) {
        task->unk14 = 0;
        critter->playAnim(0xDA, 4);
    } else {
        task->unk14 = 2;
    }
    task->mGroundHeight = 0.2f;
    addTask(task);
}

// The drone dives on the player and lands
class DroneDiveTask : public AITask {
public:
    // 0x800612EC: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Vec mTarget;  // where it lands
    /* 0x24 */ Vec mVelocity;
    /* 0x30 */ Vec mAcceleration;
    /* 0x3C */ int mHitPlayer;
    /* 0x40 */ EffectHandle mLandingEffect;
};

int DroneDiveTask::step()
{
    // NON-MATCHING: ours calls memset where the original inlines it; the original's stack frame is
    // 0x8 bytes larger; the original copies a struct field by field where ours copies words; 334 of
    // 889 instructions differ (ours has 5 more), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (c->mAIState != 4) {
        c->mAIState = 1;
        unk14 = 6;
        return 1;
    }
    Quat q;  // case 2 moves with it unset (the original reads the uninitialized local)
    switch (unk14) {
    case 0:
        c->playAnim(0x58, 4);
        unk14 = 1;
        return 3;
    case 1: {
        int done = 0;
        q = ai->fn_80044144_inline3(0.5f, c->getRotation(), p->mPosition - c->mPosition, &done);
        Quat tq;
        Vec mv;
        c->mAnimPlayer->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &tq, 0);
        Vec v(mv.mX * 60.0f, mv.mY * 60.0f, mv.mZ * 60.0f);
        tq *= q;
        Mat m;
        tq.toMatrix(m);
        transformPoint(m, v, v);
        ai->CritterController::mVelocity = v;
        ai->fn_80005404(g_sim->scheduler->mScaledFrameTime, q, v, 1, 0);
    }
    case 2:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition, q);
        unk14 = 3;
        c->playAnim(0x9E, 2);
        mTarget = p->mPosition;
        mVelocity = mTarget - c->mPosition;
        mAcceleration = mVelocity;
        fn_vecops_inline2(mVelocity, 15.5f);
        fn_vecops_inline2(mAcceleration, 50.0f);
        return 0;
    case 3: {
        mVelocity += mAcceleration * g_sim->scheduler->mScaledFrameTime;
        Vec to = c->mPosition + mVelocity * g_sim->scheduler->mScaledFrameTime;
        int done = 0;
        Vec at(c->mPosition.mX, c->mPosition.mY, mTarget.mZ);
        q = ai->fn_80044144_inline2(c->getRotation(), mTarget - at, &done);
        SweepHit hit;
        if (sweepSphere(c->mPosition, 0.4f, to, &hit)) {
            c->handleMessage(tempPtr(LandingMessage(c, hit.mPoint, &hit.mSurface)));
            return 3;
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, to, q);
    }
    case 4: {
        float d = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (!mHitPlayer && d < ai->mCritter->mSpecies->mAttackRadius) {
            int dmg = getSpeciesDamage(c->mSpecies);
            Vec dir = (fn_8000E4D0_inline()->mPosition - c->mPosition).normalized();
            Vec push = dir * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
            fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, push, dmg)));
            fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.8f, dmg, -1, 0)));
            mHitPlayer = 1;
        }
        if (1.0f > fn_vecops_inline3(mTarget, c->mPosition)) {
            mAcceleration.set(0.0f, 0.0f, -50.0f);
            SweepHit hit;
            Vec to = p->mPosition + Vec(0.0f, 0.0f, -10.0f);
            if (sweepSphere(p->mPosition, 0.3f, to, &hit)) {
                mTarget = hit.mPoint;
                mTarget.mZ = mTarget.mZ + 0.7;
            }
            unk14 = 5;
            return 0;
        }
        return 3;
    }
    case 5: {
        if (fabsf(c->mPosition.mZ - mTarget.mZ) < 0.7) {
            Vec pos = c->mPosition;
            struct {
                int unk0;
                Critter* unk4;
                float unk8;
                Critter* mAI;
            } shake = {0x28, c, 2.8f, c};
            c->broadcast(4.0f, pos, &shake, 1);
            c->playAnim(0x2C, 4);
            Mat m;
            PSMTX44Identity(m.mValues);
            CellList cells(getThingCell(c));
            mLandingEffect.fn_800FE2E8("characters/drone_lt/fx/fx_drone_land", &cells, 4,
                              static_cast<EffectHost*>(c), &m, -1);
            unk14 = 6;
            return 0;
        }
        Vec at(c->mPosition.mX, c->mPosition.mY, mTarget.mZ);
        int done = 0;
        q = ai->fn_80044144_inline2(c->getRotation(), mTarget - at, &done);
        mVelocity += mAcceleration * g_sim->scheduler->mScaledFrameTime;
        Vec to = c->mPosition + mVelocity * g_sim->scheduler->mScaledFrameTime;
        SweepHit hit;
        if (sweepSphere(c->mPosition, 0.4f, to, &hit)) {
            c->handleMessage(tempPtr(LandingMessage(c, Vec(hit.mPoint), &hit.mSurface)));
            return 3;
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, to, q);
        return 3;
    }
    case 6:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        c->mAIState = 1;
        return 1;
    default:
        return 3;
    }
}

// 0x8006133C
void CritterAI::droneDive()
{
    DroneDiveTask* task = new DroneDiveTask;
    Critter* critter = mCritter;
    task->unk14 = 0;
    task->mHitPlayer = 0;
    critter->mAIState = 4;
    addTask(task);
}

// A villager runs along its path to the rescue node and is counted as rescued
class VillagerRunTask : public AITask {
public:
    // 0x800613B4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Path* mPath;
    /* 0x1C */ int mWaitAnim;    // the animation it waits in
    /* 0x20 */ float mRescueValue;  // the rescue node's value that frees it
    /* 0x24 */ SharedVarHandle mRescueNode;  // "rescuenode"
    /* 0x28 */ int mTargetPoint;    // the point of the path it runs to
    /* 0x30 */ Stopwatch unk30;
};

void fn_8005F310(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 28 of 101 instructions differ
    // (ours has 1 more), starting before the call to __builtin_new.
    VillagerRunTask* t = new VillagerRunTask;
    FixedString<0x104> path(arg);
    const char* sp = strchr(path.mText, ' ');
    FixedString<0x104> rest(sp);
    FixedString<0x104> num;
    if (strlen(rest.mText)) {
        strlcpy(num.mText, rest.mText + 1, 0x104);
    }
    t->unk14 = 0;
    t->mTargetPoint = 0;
    path.mText[strlen(path.mText) - strlen(rest.mText)] = 0;
    if (strlen(path.mText)) {
        t->mPath = findPath(path.mText);
    } else {
        t->mPath = 0;
    }
    if (strlen(num.mText)) {
        t->mRescueValue = (float)atof(num.mText);
    } else {
        t->mRescueValue = 1.0f;
    }
    t->mWaitAnim = ai->fn_80005A98(1, 0);
    t->mRescueNode.bind("rescuenode", 0.0f);
    ai->addTask(t);
}

void fn_8005F4A0(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 28 of 101 instructions differ
    // (ours has 1 more), starting before the call to __builtin_new.
    VillagerRunTask* t = new VillagerRunTask;
    FixedString<0x104> path(arg);
    const char* sp = strchr(path.mText, ' ');
    FixedString<0x104> rest(sp);
    FixedString<0x104> num;
    if (strlen(rest.mText)) {
        strlcpy(num.mText, rest.mText + 1, 0x104);
    }
    t->unk14 = 0;
    t->mTargetPoint = 0;
    path.mText[strlen(path.mText) - strlen(rest.mText)] = 0;
    if (strlen(path.mText)) {
        t->mPath = findPath(path.mText);
    } else {
        t->mPath = 0;
    }
    if (strlen(num.mText)) {
        t->mRescueValue = (float)atof(num.mText);
    } else {
        t->mRescueValue = 1.0f;
    }
    t->mWaitAnim = ai->fn_80005A98(0xA0, 0);
    t->mRescueNode.bind("rescuenode", 0.0f);
    ai->addTask(t);
}

// 0x8005F630
int VillagerRunTask::step()
{
    CritterAI* ai = mAI;
    Path* path = mPath;
    Critter* critter = ai->mCritter;
    if (!path) {
        return 1;
    }
    switch (unk14) {
    case 0:
        ai->playAnimAndWait(mWaitAnim);
        unk14 = 1;
        return 3;
    case 1:
        if (mRescueNode.get() == mRescueValue) {
            g_pMissionTracker->addRescued(1);
            ai->wait(randomInt(0x14), 0);
            unk14 = 2;
            return 0;
        }
        return 3;
    case 2:
        critter->playAnim(ai->fn_80005A98(0xA5, 0), 4);
        unk30.reset();
        unk14 = 3;
        return 3;
    case 3:
        if (ai->fn_800063C4()) {
            critter->playAnim(ai->fn_80005A98(1, 0), 2);
        }
        if (1.0f < unk30.elapsed()) {
            const Vec& cp = critter->mPosition;
            float dist = fn_vecops_inline3(cp, mPath->fn_8009F438(0).mPosition);
            if (unk30.elapsed() > (dist - 2.0f) / 1.5f + 1.0f) {
                unk30.reset();
                critter->playAnim(ai->fn_80005A98(0x2A, 0), 2);
                unk14 = 4;
                return 0;
            }
        }
        return 3;
    case 4:
        if (mTargetPoint < path->getPointCount()) {
            Vec hitPos = mPath->fn_8009F438(mTargetPoint).mPosition;
            if (mTargetPoint == 0) {
                hitPos[2] = hitPos[2] + 0.75;
            }
            ai->fn_8004A098(mAI->mCritter->mSpecies->mRunSpeed, 0.4f, hitPos, 1);
            mTargetPoint++;
            return 0;
        }
        unk14 = 5;
        return 3;
    case 5:
        critter->fn_v22(1);
        return 1;
    }
    return 3;
}

// "chicken": wanders and pecks; hit, it grows huge, chases the player and shrinks back
class ChickenTask : public AITask {
public:
    // 0x800613E4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int mBigFrames;  // frames left big
    /* 0x24 */ int mSetUp;
};

// 0x80061414
void makeChicken(CritterAI* ai, const char* arg)
{
    ChickenTask* task = new ChickenTask;
    task->unk14 = 0;
    Critter* critter = ai->mCritter;
    critter->setFlags(critter->mFlags | 0x1000);
    if (strlen(arg)) {
        task->unk18 = (float)atof(arg);
    } else {
        task->unk18 = 7.0f;
    }
    task->mSetUp = 0;
    if (0.0f > task->unk18) {
        task->mSetUp = 1;
        task->unk18 = 7.0f;
    }
    ai->addTask(task);
}

int ChickenTask::step()
{
    // NON-MATCHING: 14 of 330 instructions differ (ours has 1 fewer), starting before the call to
    // BehaviorScheduler::dropOthers.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (!mSetUp) {
        mSetUp = 1;
        c->setHealth(10000);
    }
    if (c->mHealth < 9999) {
        unk14 = 6;
    }
    switch (unk14) {
    case 0:
        ai->waitForChickenHit();
        unk14++;
        return 2;
    case 1:
        ai->chickenWander();
        unk14++;
        return 2;
    case 2:
        ai->waitPlayerAway(unk18);
        unk14++;
        return 0;
    case 3:
        ai->dropOthers();
        ai->startRunAtPlayer(0.0f, 0x2A, -1);
        unk14++;
        return 2;
    case 4:
        if (unk18 + 1.0f < fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
            unk14 = 5;
            return 3;
        }
        return 3;
    case 5:
        ai->dropOthers();
        unk14 = 0;
        return 3;
    case 6:
        c->setHealth(10000);
        mBigFrames = 600;
        ai->dropOthers();
        ai->startRunAtPlayer(-1.0f, 0x28, 1);
        unk14++;
        return 2;
    case 7:
        if (c->mScale < 10.0f) {
            c->setScale(c->mScale + 0.2);
            Vec d = fn_8000E4D0_inline()->mPosition - c->mPosition;
            d[2] = 0.0f;
            fn_vecops_inline2(d, 0.15f);
            d[2] = 0.2f;
            Vec to = c->mPosition + d;
            c->fn_800683D4(0.0f, to, c->getRotation());
            ai->fn_80005318(c->getRotation());
            return 3;
        }
        unk14 = 8;
    case 8: {
        Critter* p = fn_8000E4D0_inline();
        if (fn_vecops_inline3(c->mPosition, p->mPosition) < 4.0f && p->mAnim != 99 && p->mAnim != 0x57 && !p->unk1B8) {
            int dmg = getSpeciesDamage(c->mSpecies);
            fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.0f, dmg, -1, 0)));
        }
        if (--mBigFrames > 0) {
            return 3;
        }
        float s = c->mScale;
        float n = c->mSpecies->mDefaultScale;
        if (s > n) {
            c->setScale(s - 0.4);
            return 3;
        }
        if (s < n) {
            c->setScale(n);
        }
        ai->dropOthers();
        c->setScale(c->mSpecies->mDefaultScale);
        unk14 = 0;
        return 3;
    }
    default:
        return 3;
    }
    unk14++;
    return 2;
}

// Wanders around the chicken's spot
class ChickenWanderTask : public AITask {
public:
    // 0x800614E8: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ char unk18[0x8];  // the size is 0x20 (new in the original)
};

// 0x8005FE98
int ChickenWanderTask::step()
{
    Critter* critter = mAI->mCritter;
    switch (unk14) {
    case 0:
        mAI->fn_80047944();
        unk14++;
        return 3;
    case 1:
        mAI->wait(randomInt(300, 0x708), 0);
        unk14++;
        return 0;
    case 2: {
        Vec to = critter->mPosition;
        to.mX += (float)randomInt(-8, 8);
        to.mY += (float)randomInt(-8, 8);
        mAI->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, to, 1);
        unk14 = 0;
        return 3;
    }
    }
    return 3;
}

// 0x80061518
void CritterAI::chickenWander()
{
    ChickenWanderTask* task = new ChickenWanderTask;
    task->unk14 = 0;
    addTask(task);
}

// Starts the chicken over when it is hit
class ChickenRestartTask : public AITask {
public:
    // 0x80061578: the implicit destructor
    virtual int step();
};

// 0x80060004
int ChickenRestartTask::step()
{
    CritterAI* ai = mAI;
    if (ai->mCritter->mHealth < 9999) {
        ai->dropOthers();
        makeChicken(ai, "-1");
        return 1;
    }
    return 3;
}

JACK_BEHAVIOUR("slave_driver", makeSlaveDriver);
JACK_BEHAVIOUR("slave_driver_guard", makeSlaveDriverGuard);
JACK_BEHAVIOUR("slave_driver_thunder", makeSlaveDriverThunder);
JACK_BEHAVIOUR("slave_driver_message", slaveDriverMessage);
JACK_BEHAVIOUR("spiderbot", makeSpiderbot);
JACK_BEHAVIOUR("spiderbot_sniper", makeSpiderbotSniper);
JACK_BEHAVIOUR("spiderbot_tankbot", makeSpiderbotTankbot);
JACK_BEHAVIOUR("spiderbot_eject", makeSpiderbotEject);
JACK_BEHAVIOUR("tankbot_splode", makeTankbotSplode);
JACK_BEHAVIOUR("drone", makeDrone);
JACK_BEHAVIOUR("drone_lt", makeDrone);
JACK_BEHAVIOUR("drone_lt_message", fn_8005DFF4);
JACK_BEHAVIOUR("drone_message", droneMessage);
JACK_BEHAVIOUR("villager_caged", fn_8005F310);
JACK_BEHAVIOUR("villager", fn_8005F310);
JACK_BEHAVIOUR("villager_trapped", fn_8005F4A0);
JACK_BEHAVIOUR("gas_plant", makeSpore);
JACK_BEHAVIOUR("gas_plant_message", gasPlantMessage);
JACK_BEHAVIOUR("chicken", makeChicken);

// 0x800615A8
void CritterAI::waitForChickenHit()
{
    addTask(new ChickenRestartTask);
}

// 0x80061604
// This file's copies of the resource helpers (the calls go to jackmain/aimonsters.cpp's)
void* fn_80061604(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), files);
}

// 0x80061660
void* fn_80061660(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), files);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE504 = 0;
int lbl_803BE508 = 0;
int lbl_803BE50C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
