#line 2 "c:/ad/jack/src/jackmain/aifactory.cpp"
// The file name is made up (the original's isn't known).
// Behaviours of the factory's enemies and of the villagers: the gas plant, the slave driver (its
// electric blast and shock), the spiderbots and their tankbot, the drones, the villagers that run
// to a rescue node, and the chicken that grows when it is hit. Behaviour tasks of the AI
// controller, their factories and message handlers. The names are made up; the functions whose
// purpose is unknown keep their address names.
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
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void* findNodeResource(const char* name, ResourceSet* set);  // a 'node' resource
void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
int getSpeciesDamage(Species* species);  // its damage (jackmain/species.cpp)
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

    /* 0x00 */ int mOwner;
    /* 0x04 */ int mOwnerIndex;
    /* 0x08 */ int mTellOwner;
    /* 0x0C */ const char* mKind;
    /* 0x10 */ int unk10;
    /* 0x14 */ void* mZone;  // its cell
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
    LandingMessage(Critter* from, const Vec& point, const SurfaceInfo* surface) : mPoint(point)
    {
        mType = 2;
        mFrom = from;
        mSurface = surface;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ const SurfaceInfo* mSurface;  // what it landed on
};

static inline RideBase* getRide(Critter* critter)  // what it rides
{
    return (RideBase*)critter->mOwner.mList;
}

// 0x800605CC
// The gas plant's messages: a hit kills it when it runs out of health
void gasPlantMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    const HitMessage* msg2 = (const HitMessage*)msg;
    if (*msg == 3 && critter->mAIState == 0 && !critter->mInvulnerable) {
        critter->takeDamage((int)critter->adjustDamage((float)msg2->mDamage, msg2->mDamageType));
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

    /* 0x14 */ int mPhase;
};

// 0x8005AC14
int GasPlantDeathTask::step()
{
    Critter* critter = mAI->mCritter;
    switch (mPhase) {
    case 0:
        ((BoxTree*)g_sim->things)->removeLeaf((BoxTreeLeaf*)critter);
        critter->playAnim(99, 4);
        mPhase++;
        break;
    case 1:
        if (!mAI->isAnimDone()) {
            break;
        }
        critter->setGun(0, 0);
        PickupDesc pickupDesc;
        pickupDesc.mKind = findPickupKindName(critter->mSpecies->mPickupType);
        if (pickupDesc.mKind) {
            pickupDesc.mOwner = (int)critter->mOwner.mList;
            pickupDesc.mOwnerIndex = critter->mOwnerIndex;
            pickupDesc.mPosition = critter->getCenter();
            pickupDesc.mRotation = critter->getRotation();
            pickupDesc.mTellOwner = 0;
            pickupDesc.mZone = critter->mZone;
            if (!strcmp(pickupDesc.mKind, "honor_coin")) {
                ConfigTable table("controlSettings");
                int per = table.getInt("coinHonor", 2);
                int count = critter->mSpecies->mPickupCount;
                Critter* critter2 = getPlayer();
                int index = (int)ceilf((critter2->getMaxHonor() - getPlayer()->mHonor) / (float)per);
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
        critter->despawn(0);
        return 1;
    }
    return 3;
}

// 0x800606C0
void CritterAI::gasPlantDeath()
{
    GasPlantDeathTask* task = new GasPlantDeathTask;
    task->mPhase = 0;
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
            critter->setBlocking(1);
        }
        break;
    case 0x1E:
        if (critter->mSpecies->mCanGuard) {
            critter->setBlocking(0);
        }
        break;
    case 3:
        if (critter->mAIState != 3) {
            critter->mAIState = 2;
            if (!critter->mInvulnerable) {
                critter->takeDamage((int)critter->adjustDamage((float)msg2->mDamage, msg2->mDamageType));
                critter->setKnockback(msg2->mKnockback);
            } else {
                critter->setKnockback(msg2->mKnockback * 0.25f);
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

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mTriggerDist;  // how close the player has to be
    /* 0x1C */ Sound* mShieldSound;
    /* 0x20 */ void* mShieldSoundData;
};

// 0x80060720
void makeSlaveDriverThunder(CritterAI* ai, const char* arg)
{
    SlaveDriverThunderTask* task = new SlaveDriverThunderTask;
    task->mPhase = 0;
    if (strlen(arg)) {
        task->mTriggerDist = (float)atof(arg);
    } else {
        task->mTriggerDist = 11.0f;
    }
    ai->mCritter->mAIState = 1;
    task->mShieldSound = 0;
    task->mShieldSoundData = findSoundResource("characters/slave_driver/fx/slave_sheild", 0);
    if (task->mShieldSoundData != 0) {
        task->mShieldSound = createSound((const SoundData*)task->mShieldSoundData, 0x20, 0);
    }
    ai->addTask(task);
}

// 0x8005AFE8
int SlaveDriverThunderTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 258 instructions differ,
    // starting before the call to BehaviorScheduler::dropOthers.
    Critter* critter = mAI->mCritter;
    if (critter->mAIState == 2) {
        mAI->dropOthers();
        critter->mAIState = 1;
        mPhase = 0;
        return 0;
    }
    switch (mPhase) {
    case 0:
        mAI->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        mAI->facePlayerAhead(0.0f, 0.0f, 0);
        mPhase++;
        return 2;
    case 2: {
        Critter* player = getPlayer();
        if (distanceBetween(critter->mPosition, player->mPosition) <= mTriggerDist) {
            Vec forward = critter->getRotation().getYAxis();
            Vec playerVel = getPlayer()->getVelocity();
            if (dotProduct(forward, playerVel) < 0.0f) {
                mPhase++;
            }
        }
        return 3;
    }
    case 3:
        critter->playAnim(0x87, 4);
        mAI->waitSeconds(1.0f, 0);
        mPhase++;
        return 0;
    case 4: {
        CellPosition blast(critter->localToWorld(Vec(0.0f, 0.0f, 0.0f)), getThingCell(critter));
        DamageZone::make("characters/slave_driver/fx/fx_electro_blast", &blast, critter, 0, g_identity, (float)getSpeciesDamage(critter->mSpecies), 0.8f, 1.0f, 1.0f)->activate();
        if (mShieldSound) {
            if (!mShieldSound->isPlaying()) {
                mShieldSound->play();
            }
            if (mShieldSound->is3D() != 0) {
                mShieldSound->setPosition(critter->mPosition);
            }
        }
        mPhase++;
    }
    case 5:
        critter->mAIState = 3;
        mAI->waitSeconds(1.6f, 0);
        mPhase++;
        return 0;
    default:
        return 3;
    case 6:
        critter->playAnim(2, 2);
        critter->mAIState = 1;
        mAI->waitSeconds((float)randomInt(1, 3), 0);
        mPhase++;
        return 0;
    case 7:
        mAI->dropOthers();
        mPhase = 0;
        return 0;
    }
    mPhase++;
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

    /* 0x14 */ int mPhase;
    /* 0x18 */ Path* mPath;
};

// 0x8005B3F0
int SlaveDriverGuardTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 96 of 464 instructions differ
    // (ours has 2 fewer), starting before the call to CritterAI::patrolPath.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        if (mPath) {
            ai->patrolPath(mPath);
            mPhase++;
            return 2;
        }
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        ai->waitPlayerAway(7.0f);
        mPhase++;
        return 0;
    case 2:
        ai->dropOthers();
        ai->wait(randomInt(1, 10), 0);
        mPhase++;
        return 0;
    case 3: {
        Vec playerPos = getPlayer()->mPosition;
        Vec pos = critter->mPosition;
        RideBase* ride = getRide(critter);
        if (!ride) {
            return 1;
        }
        float distToPlayer = distanceBetween(playerPos, ride->fn_v01(0));
        float rideDist = distanceBetween(pos, getRide(critter)->fn_v01(0));
        if (rideDist < 5.0f || distToPlayer < rideDist) {
            float playerDist = distanceBetween(playerPos, pos);
            if (playerDist < 5.0f && fabsf(playerPos.mZ - pos.mZ) > 3.0f) {
                ai->dropOthers();
                mPhase = 0;
                return 3;
            }
            ai->startRunAtPlayer(2.0f, 0x85, 1);
            mPhase = 5;
            return 2;
        }
        ai->dropOthers();
        if (distToPlayer - rideDist > 5.0f) {
            mPhase = 4;
            return 3;
        }
        if (distanceBetween(playerPos, pos) < 2.0f) {
            if (randomInt(2)) {
                ai->facePlayerAhead(0.0f, 0.0f, 1);
                mPhase = 5;
                return 0;
            }
            mPhase = 9;
            return 3;
        }
        int done = 0;
        Quat rot = ai->turnAtSpeed(critter->getRotation(), playerPos - pos, &done);
        critter->moveTo(critter->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        return 3;
    }
    case 4: {
        Vec playerPos = getPlayer()->mPosition;
        Vec pos = critter->mPosition;
        RideBase* ride = getRide(critter);
        if (!ride) {
            return 1;
        }
        if (distanceBetween(playerPos, pos) > 3.5f) {
            Vec dir = ride->fn_v01(0) - critter->mPosition;
            dir.mZ = 0.0f;
            if (0.5f >= dotProduct(dir, dir)) {
                mPhase = 10;
                return 3;
            }
            int done;
            Quat rot = ai->turnAtSpeed(critter->getRotation(), dir, &done);
            float speed = ai->mCritter->mSpecies->mWalkSpeed * critter->mScale;
            Vec forward = rot.getYAxis();
            Vec vel(forward.mX * speed, forward.mY * speed, forward.mZ * speed);
            ai->moveWithGravity(rot, vel, 1, 0);
            return 3;
        }
        mPhase = 2;
        return 3;
    }
    case 5:
        mPhase = 6;
        ai->playEffects(ai->mCritter, 0, "characters/slave_driver/fx/fx_electro_shock", 0, "m_probe", 1, 0x75);
        return 2;
    case 6:
        mPhase = 7;
        ai->punch(0x85, 2);
        return 2;
    case 7:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mPhase++;
        return 0;
    case 8:
        if (ai->isAnimDone()) {
            ai->dropOthers();
            ai->startRunAtPlayer(2.0f, 0x86, 1);
            mPhase = 9;
            return 2;
        }
        return 3;
    case 9:
        ai->shootAtPlayer(0x86, 0);
        mPhase = 10;
        return 3;
    case 10:
        ai->dropOthers();
        mPhase = 0;
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        return 0;
    default:
        return 1;
    }
    mPhase++;
    return 0;
}

// 0x800608B0
void makeSlaveDriverGuard(CritterAI* ai, const char* arg)
{
    SlaveDriverGuardTask* task = new SlaveDriverGuardTask;
    task->mPhase = 0;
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

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
};

// 0x8005BB30
int SlaveDriverTask::step()
{
    // NON-MATCHING: 40 of 206 instructions differ (ours has 4 more), starting before the call to
    // CritterAI::facePlayerAhead.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 1:
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 2: {
        Vec playerPos = getPlayer()->mPosition;
        Vec pos = critter->mPosition;
        if (3.0f < fabsf(playerPos.mZ - pos.mZ)) {
            mPhase = 0;
            ai->facePlayerAhead(0.0f, 0.0f, 1);
            return 3;
        }
        ai->wait(randomInt(0x1E, 100), 0);
    }
        mPhase++;
        return 0;
    case 3:
        ai->playEffects(critter, 0, "characters/slave_driver/fx/fx_electro_shock", 0, "m_probe", 0, 0x75);
        mPhase++;
        return 2;
    case 4:
        ai->startRunAtPlayer(2.0f, 0x85, 1);
        mPhase++;
        return 2;
    case 5:
        ai->punch(0x85, 2);
        mPhase++;
        return 2;
    case 6:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mPhase++;
        return 0;
    case 7:
        if (critter->mAnim && 1.0f < critter->mAnimPlayer->getTime()) {
            return 3;
        }
        mPhase++;
    case 8:
        ai->dropOthers();
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 9:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 10: {
        Vec playerPos = getPlayer()->mPosition;
        Vec pos = critter->mPosition;
        float dist = distanceBetween(playerPos, pos);
        if (5.0f <= dist || fabsf(playerPos.mZ - pos.mZ) <= 3.0f) {
            ai->shootAtPlayer(0x86, 1);
        }
        mPhase = 0;
        return 3;
    }
    default:
        return 3;
    }
    mPhase++;
    return 0;
}

// 0x8006096C
void makeSlaveDriver(CritterAI* ai, const char* arg)
{
    SlaveDriverTask* const task = new SlaveDriverTask;
    task->mPhase = 0;
    if (strlen(arg)) {
        task->mRadius = (float)atof(arg);
    } else {
        task->mRadius = 20.0f;
    }
    ai->mCritter->mAIState = 0;
    ai->addTask(task);
}

// "spiderbot": walks off when it can't get through, otherwise comes at the player
class SpiderbotTask : public AITask {
public:
    // 0x80060A08: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
    /* 0x1C */ float mLastDist;  // its distance from the origin last frame
    /* 0x20 */ int mStuckFrames;    // frames it hasn't moved
};

// 0x8005BE58
int SpiderbotTask::step()
{
    // NON-MATCHING: 47 of 225 instructions differ, starting before the call to
    // CritterAI::playIdleAndWait.
    CritterAI* ai = mAI;
    Critter* const critter = ai->mCritter;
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
        ai->wait(0x3C, 0);
        mPhase++;
        return 0;
    case 3:
        ai->waitPlayerAway(10.0f);
        mPhase++;
        return 0;
    case 4: {
        ai->dropOthers();
        SweepHit hit;
        Vec delta = mAI->mCritter->mPosition - getPlayer()->mPosition;
        scaleToLength(delta, 1.0f);
        if (sweepCritter(critter, 0.6f, mAI->mCritter->mPosition, mAI->mCritter->mPosition + delta, &hit, 0x10)) {
            ai->dropOthers();
            mStuckFrames = 0;
            mPhase = 1;
            return 3;
        }
        ai->startRunAtPlayer(0.0f, 0x2A, -1);
        mPhase++;
        return 2;
    }
    case 5: {
        Critter* player = getPlayer();
        float dist = distanceBetween(critter->mPosition, Vec(0.0f, 0.0f, 0.0f));
        float playerDist = distanceBetween(critter->mPosition, player->mPosition);
        if (fabsf(dist - mLastDist) < 0.06 && ++mStuckFrames > 0x3C) {
            mPhase = 6;
        }
        mLastDist = dist;
        if (10.0f < playerDist) {
            mPhase++;
        }
        return 3;
    }
    case 6:
        ai->dropOthers();
        mStuckFrames = 0;
        mPhase = 0;
        return 3;
    default:
        return 3;
    }
    mPhase++;
    return 0;
}

// 0x80060A38
void makeSpiderbot(CritterAI* ai, const char* arg)
{
    SpiderbotTask* const task = new SpiderbotTask;
    task->mPhase = 0;
    if (strlen(arg)) {
        task->mRadius = (float)atof(arg);
    } else {
        task->mRadius = 20.0f;
    }
    task->mStuckFrames = 0;
    ai->addTask(task);
}

// Shoots at the player now and then
class ShootSometimesTask : public AITask {
public:
    // 0x80060AD0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
};

// 0x80060B00
void CritterAI::shootNowAndThen(float time)
{
    ShootSometimesTask* task = new ShootSometimesTask;
    task->mPhase = 0;
    task->mRadius = time;
    addTask(task);
}

// 0x80060B70
int ShootSometimesTask::step()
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
        ai->playAnimAndWait(randomInt(2) ? 0x91 : 0x92);
        mPhase++;
        return 0;
    case 3:
        ai->wait(randomInt(0x3C, 0xB4), 0);
        mPhase = 0;
        return 0;
    }
    return 3;
}

// "spiderbot_sniper"
class SpiderbotSniperTask : public AITask {
public:
    // 0x80060C54: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
};

// 0x8005C1DC
int SpiderbotSniperTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 2:
        ai->shootNowAndThen(mRadius + 5.0f);
        mPhase++;
        return 2;
    case 3:
        ai->waitWhilePlayerNear(mRadius + 10.0f);
        mPhase++;
        return 0;
    case 4:
        ai->dropOthers();
        mPhase = 0;
        return 3;
    }
    return 3;
}

// 0x80060C84
void makeSpiderbotSniper(CritterAI* ai, const char* arg)
{
    SpiderbotSniperTask* task = new SpiderbotSniperTask;
    task->mPhase = 0;
    if (strlen(arg)) {
        task->mRadius = (float)atof(arg);
    } else {
        task->mRadius = 20.0f;
    }
    ai->addTask(task);
}

// "spiderbot_tankbot": rides out, then splits into a spiderbot and its exploding tank
class SpiderbotTankbotTask : public AITask {
public:
    // 0x80060D14: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mTime;
    /* 0x1C */ Critter* mSpiderbot;
    /* 0x20 */ Critter* mTank;
};

// 0x8005C304
int SpiderbotTankbotTask::step()
{
    Critter* critter = mAI->mCritter;
    switch (mPhase) {
    case 0:
        mAI->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        mAI->rideOutAndShoot(mTime);
        mPhase++;
        return 2;
    case 2:
        if (critter && getRide(critter)) {
            const Vec& pos = critter->mPosition;
            if (6.0f < distanceBetween(pos, getRide(critter)->fn_v01(0))) {
                mPhase++;
            }
        }
        return 3;
    case 3:
        mAI->waitPlayerAway(10.0f);
        mPhase++;
        return 0;
    case 4: {
        mAI->dropOthers();
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("spiderbot");
            desc.mName = "spiderbot_eject";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.mNoEffects = 0;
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
            desc.mNoEffects = 0;
            desc.mPosition = critter->getCenter();
            desc.mRotation = critter->getRotation();
            desc.mCell = critter->mZone;
            mTank = desc.make(0);
        }
        mPhase++;
        return 3;
    }
    default:
        critter->despawn(1);
        return 1;
    }
}

// 0x80060D44
void makeSpiderbotTankbot(CritterAI* ai, const char* arg)
{
    SpiderbotTankbotTask* task = new SpiderbotTankbotTask;
    task->mPhase = 0;
    if (strlen(arg)) {
        task->mTime = (float)atof(arg);
    } else {
        task->mTime = 40.0f;
    }
    ai->addTask(task);
}

// "spiderbot_eject": jumps off its tank away from the player, then becomes a spiderbot
class SpiderbotEjectTask : public AITask {
public:
    // 0x80060DD4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ char unk18[0x4];  // the size is 0x1C (new in the original)
};

// 0x8005C648
int SpiderbotEjectTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    Vec delta = critter2->mPosition - critter->mPosition;  // overwritten before its only use
    switch (mPhase) {
    case 0:
        critter->playAnim(0x9F, 4);
        mPhase++;
    case 1:
        if (1.0f > critter->mAnimPlayer->getProgress()) {
            if (critter->mAnimPlayer->getTime() * 60.0f < 41.0f) {
                delta = -(getPlayer()->mPosition - mAI->mCritter->mPosition);
                scaleToLength(delta, 3.0f);
                ai->CritterController::mVelocity = delta;
                ai->moveWithGravity(critter->getRotation(), delta, 1, 1);
            }
            return 3;
        }
        mPhase++;
    case 2:
        ai->playIdleAndWait();
        mPhase++;
        return 3;
    case 3:
        ai->wait(0xB4, 0);
        mPhase++;
        return 0;
    case 4:
        makeSpiderbot(ai, "");
        mPhase++;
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
    task->mPhase = 0;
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
    /* 0x30 */ int mPhase;
};

// 0x8005C95C
int TankbotSplodeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 27 of 393 instructions differ
    // (ours has 2 more), starting before the call to CritterAI::wait.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        ai->wait(8, 0);
        mPhase++;
        return 0;
    case 1:
        mTarget = getPlayer()->mPosition - critter->mPosition;
        scaleToLength(mTarget, 20.0f);
        mPhase++;
    case 2:
        critter->playAnim(0x28, 2);
        ai->runTo(3.0f, 1.0f, critter->mPosition + mTarget, 0);
        mPhase++;
        return 2;
    case 3:
        ai->blink();
        mPhase++;
        return 2;
    case 4:
        ai->wait(0xB4, 0);
        mPhase++;
        return 0;
    case 5: {
        ai->dropOthers();
        Vec pos = critter->mPosition;
        Mat matrix;
        char name[256];
        sprintf(name, "characters/%s/fx/fx_explode", critter->mSpecies->mName);
        if (findNodeResource(name, 0)) {
            EffectHandle& effect = mExplosion;
            pos.mZ -= critter->getRadius() * critter->mSpecies->mCollisionAspectRatio;
            Quat rot = critter->getRotation();
            rot.toTransform(pos, matrix);
            CellList cells(getThingCell(critter));
            effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
        } else {
            EffectHandle& effect = mExplosion;
            Quat rot = critter->getRotation();
            rot.toTransform(pos, matrix);
            CellList cells(getThingCell(critter));
            effect.startNamedSim("fx/fx_explode1", &cells, 0, 0, &matrix, -1);
        }
        critter->setGun(0, 0);
        mPhase++;
    }
    case 6: {
        Critter* player = getPlayer();
        if (distanceBetween(critter->mPosition, player->mPosition) < 5.0f && 99 != player->mAnim && player->mAnim != 0x57 && !player->mInvulnerable) {
            player->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
            getPlayer()->handleMessage(tempPtr(HitMessage(critter, critter->mPosition, 0.4f, getSpeciesDamage(mAI->mCritter->mSpecies), 0x40, 0)));
            mPhase++;
            return 3;
        }
    }
    default:
        critter->despawn(1);
        return 1;
    }
}

// 0x80060EB4
void makeTankbotSplode(CritterAI* ai, const char* arg)
{
    TankbotSplodeTask* task = new TankbotSplodeTask;
    task->mPhase = 0;
    task->unk14 = 1;
    ai->addTask(task);
}

// Rides out, runs at the player and shoots
class RideOutAndShootTask : public AITask {
public:
    // 0x80060F24: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
};

// 0x8005CF78
int RideOutAndShootTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 1:
        ai->runAtPlayer(randomInt(0x3C, 0xB4), 0x2A, 2.0f, 1, 0.0f);
        mPhase++;
        return 3;
    case 2:
        ai->shootAtPlayer(0x86, 0);
        mPhase++;
        return 3;
    case 3:
        ai->playIdleAndWait();
        mPhase++;
        return 3;
    case 4:
        ai->wait(0x3C, 0);
        mPhase = 0;
        return 0;
    }
    return 3;
}

// 0x80060F54
void CritterAI::rideOutAndShoot(float time)
{
    RideOutAndShootTask* task = new RideOutAndShootTask;
    task->mPhase = 0;
    task->mRadius = time;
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
    Vec4 black(0.0f, 0.0f, 0.0f, 0.0f);
    Vec4 green(0.0f, 0.5f, 0.0f, 0.0f);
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
        black.set(0.5f, 0.0f, 0.0f, 1.0f);
        green.set(0.5f, 0.0f, 0.0f, 1.0f);
        mLitFrames--;
    }
    AnimPlayer* anim = mAI->mCritter->mAnimPlayer;
    anim->mColors = black;
    anim->mThirdColor = green;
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
    virtual int onEvent(const char* msg);

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
    /* 0x1C */ int mFlying;
    /* 0x20 */ Vec mTarget;  // where it guards
};

// 0x8005D1B4
int DroneTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; an if/else is laid out the
    // other way round; 166 of 838 instructions differ (ours has 4 fewer), starting before the call
    // to CritterAI::playIdleAndWait.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 3;
    case 1:
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 2:
        if (!ai->isAnimDone()) {
        } else {
            mPhase++;
        }
        return 3;
    case 3: {
        if (distanceBetween(critter->mPosition, mTarget) > critter->mLeashDistance && distanceBetween(player->mPosition, mTarget) > critter->mLeashDistance) {
            critter->playAnim(2, 2);
            mPhase = 0;
            return 0;
        }
        Vec dir = getPlayer()->mPosition - ai->mCritter->mPosition;
        float dist = fastSqrt(dir.lengthSquared());
        if (1.5 < dist) {
            float speed;
            if (7.0f > dist) {
                critter->playAnim(0x28, 2);
                critter->mAnimPlayer->setSpeed(critter->mSpecies->mWalkAnimSpeed);
                speed = mAI->mCritter->mSpecies->mWalkSpeed;
                mFlying = 1;
            } else {
                critter->playAnim(0x2A, 2);
                speed = mAI->mCritter->mSpecies->mRunSpeed;
                critter->mAnimPlayer->setSpeed(critter->mSpecies->mRunAnimSpeed);
                mFlying = 0;
                critter->mAIState = 1;
            }
            int done;
            const Quat& rot = mAI->turnAtSpeed(mAI->mCritter->getRotation(), dir, &done);
            dir = critter->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - critter->mPosition;
            scaleToLength(dir, speed);
            ai->CritterController::mVelocity = dir;
            ai->moveWithGravity(rot, dir, 1, 0);
        }
    }
    case 4: {
        float dist = distanceBetween(critter->mPosition, player->mPosition);
        if (dist < 2.5) {
            mPhase = 5;
            return 3;
        }
        if (dist > 9.0f && randomInt(0xFA) == 1) {
            SweepHit hit;
            Vec delta = getPlayer()->mPosition - mAI->mCritter->mPosition;
            if (sweepSphere(mAI->mCritter->mPosition, 0.3f, mAI->mCritter->mPosition + delta, &hit) != 1) {
                ai->droneDive();
                mPhase = 5;
                return 0;
            }
        }
        return 3;
    }
    case 5:
        if (!mFlying) {
            critter->playAnim(0x37, 4);
            critter->mAIState = 2;
            mFlying = 1;
        }
        mPhase++;
    case 6:
        ai->wait(0x1E, 0);
        if (3.0f > distanceBetween(critter->mPosition, getPlayer()->mPosition)) {
            mPhase++;
        } else {
            mPhase = 2;
        }
        return 0;
    case 7:
        ai->facePoint(Vec(player->mPosition));
        mPhase++;
        return 0;
    case 8:
        if (!player->mInvulnerable) {
            SweepHit hit;
            if (sweepCritter(ai->mCritter, 0.15f, ai->mCritter->mPosition, getPlayer()->mPosition, &hit, 0x10) &&
                hit.mThing != getPlayer()) {
                mPhase = 10;
                return 3;
            }
            critter->playAnim(ai->pickAnimVariant(0x84, 0), 4);
            mPhase++;
            return 3;
        }
        mPhase = 10;
        return 3;
    case 9: {
        SweepHit hit;
        AnimPlayer* animPlayer = critter->mAnimPlayer;
        int anim = critter->mResource;
        float time = animPlayer->getTime() - 1.0f / 60.0f;
        if (time < 0.0f) {
            time = 0.0f;
        }
        Vec tipNow;
        Vec prevTip;
        prevTip = animPlayer->getBonePositionAt(time, "m_fist", anim);
        tipNow = animPlayer->getBonePositionAt(animPlayer->getTime(), "m_fist", anim);
        Vec tip;
        Vec prevBase;
        Mat matrix;
        mAI->mCritter->getTransform(matrix);
        transformPoint(matrix, tipNow, tip);
        transformPoint(matrix, prevTip, prevBase);
        if (prevBase.mZ != 0.0f && prevBase != tip) {
            if (sweepCritter(mAI->mCritter, 0.2f, prevBase, tip, &hit, 0x10) ||
                distanceBetween(getPlayer()->mPosition, tip) < getPlayer()->getRadius()) {
                Critter* player2 = getPlayer();
                if (distanceBetween(player2->mPosition, tip) < player2->getRadius() ||
                    ((Thing*)hit.mThing)->asCritter() == (int)getPlayer()) {
                    Critter* self = mAI->mCritter;
                    int dmg = getSpeciesDamage(self->mSpecies);
                    if (self->mAnim == 0x87) {
                        Vec dir = (getPlayer()->mPosition - self->mPosition).normalized();
                        Vec push = dir * 10.0f + Vec(0.0f, 0.0f, fastSqrt(500.0f));
                        getPlayer()->handleMessage(tempPtr(KnockbackMessage(self, push, dmg)));
                    }
                    getPlayer()->handleMessage(tempPtr(HitMessage(self, self->getCenter(), 0.0f, dmg, -1, 0)));
                    mPhase++;
                    return 3;
                }
            }
        }
        if (mAI->mCritter->mAnimPlayer->getProgress() < 1.0f) {
            return 3;
        }
        mPhase++;
    }
    case 10:
        ai->playAnimAndWait(0x91);
        mPhase++;
        return 3;
    case 11:
        ai->wait(0x3C, 0);
        mPhase = 2;
        return 0;
    default:
        return 3;
    }
    mPhase++;
    return 3;
}

// 0x80061090
int DroneTask::onEvent(const char* msg)
{
    mPhase = 2;
    return 1;
}

// 0x800610A0
void makeDrone(CritterAI* ai, const char* arg)
{
    DroneTask* const task = new DroneTask;
    task->mPhase = 0;
    if (strlen(arg)) {
        task->mRadius = (float)atof(arg);
    } else {
        task->mRadius = 20.0f;
    }
    task->mFlying = 0;
    task->mTarget = getRide(ai->mCritter)->fn_v01(0);
    ai->addTask(task);
}

// Flies at the player, walking or running by how far it is
class FlyAtPlayerTask : public AITask {
public:
    // 0x80061180: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mAnim;
    /* 0x1C */ int* mWalks;  // set to whether it walks
};

// 0x8005DECC
int FlyAtPlayerTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        if (10.0f > distanceBetween(critter->mPosition, getPlayer()->mPosition)) {
            mAnim = 0x28;
            *mWalks = 1;
        } else {
            mAnim = 0x2A;
            *mWalks = 0;
        }
        mPhase++;
    case 1:
        ai->startRunAtPlayer(2.0f, mAnim, 1);
        mPhase++;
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
    task->mPhase = 0;
    task->mWalks = out;
    task->mAnim = 0x28;
    addTask(task);
}

// 0x8005DFF4
// The drone's messages
void droneMessages(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: register allocation differs near the call to Critter::setBlocking.
    Critter* critter = ai->mCritter;
    const HitMessage* hit = (const HitMessage*)msg;
    int state;
    switch (*msg) {
    case 0x1D:
        if (critter->mAIState == 8 || critter->mAIState == 4) {
            return;
        }
        if (!(3.0f > distanceBetween(critter->mPosition, getPlayer()->mPosition))) {
            return;
        }
        goto block;
    case 0x1E:
        if (!((const AttackMessage*)msg)->mValue) {
            return;
        }
        if (critter->mAIState != 0x20) {
            return;
        }
        critter->setBlocking(0);
        critter->mAIState = 1;
        return;
    case 2:
        if (critter->mAIState != 4) {
            return;
        }
        ai->droneFall();
        return;
    case 0x28: {
        const PushMessage* pushMsg = (const PushMessage*)msg;
        critter->setKnockback(pushMsg->mKnockback);
        startPushedBack(ai, pushMsg->mFrom);
        return;
    }
    case 3:
        state = critter->mAIState;
        if (state == 4) {
            ai->droneFall();
            return;
        }
        if (state == 8) {
            critter->takeDamage(hit->mDamage);
            critter->mFlashTime = 0x14;
            if (critter->mHealth > 0 && hit->mDamage < 0x65) {
                return;
            }
            ai->startBreakApart();
            return;
        }
        if (randomInt(100) > 0x32 || (hit->mWeapon && !strcmp(hit->mWeapon, "double_jump_attack"))) {
            critter->setKnockback(hit->mKnockback);
            ai->droneFall();
            return;
        }
        if (state == 0x20) {
            goto knocked;
        }
        goto fall;
    case 0x1F:
        if (critter->mAIState == 4 || critter->mAIState == 8) {
            return;
        }
        if (critter->mAIState == 0x20) {
            goto knocked;
        }
        goto fall;
    default:
        return;
    }
    return;
knocked:
    sendNodeEvent(ai, 0);
    critter->setBlocking(1);
    critter->playAnim(0xCF, 4);
    return;
fall:
    sendNodeEvent(ai, 0);
block:
    critter->setBlocking(1);
    critter->playAnim(0x52, 2);
    critter->mAIState = 0x20;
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

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mGroundHeight;
    /* 0x1C */ Vec mVel;
};

// 0x8005E25C
int DroneFallTask::step()
{
    // NON-MATCHING: the turn and the velocity get each other's saved registers, and the copy into
    // ai->unk0 reads v through its address register where the original reads the frame
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0: {
        critter->mAIState = 8;
        mPhase = 3;
        SweepHit hit;
        SweepHit* hitPtr = &hit;
        Vec gravity(0.0f, 0.0f, -8.0f);
        Vec to = critter->mPosition + gravity;
        if (sweepSphere(critter->mPosition, 0.1f, to, hitPtr)) {
            mGroundHeight = hitPtr->mPoint.mZ + 0.55f;
        }
        mVel.set(0.0f, 0.0f, 0.0f);
        return 3;
    }
    case 2:
        critter->mAIState = 8;
        critter->playAnim(0xDA, 4);
        mPhase = 3;
        return 0;
    case 3: {
        Vec move;
        Quat turn;
        Quat rot;
        rot = critter->getRotation();
        critter->mAnimPlayer->getRootMotion(g_sim->scheduler->mScaledFrameTime, &move, &turn, 0);
        Vec vel = move * 60.0f;
        turn *= rot;
        Mat matrix;
        turn.toMatrix(matrix);
        transformPoint(matrix, vel, vel);
        ai->CritterController::mVelocity = vel;
        ai->moveWithGravity(rot, vel, 1, 0);
    }
    // fall through
    case 4:
        if (ai->isAnimDone()) {
            critter->playAnim(0xDB, 2);
            ai->wait(0xF0, 0);
            mPhase = 5;
            return 0;
        }
        return 3;
    case 5:
        critter->playAnim(0xDC, 4);
        mPhase = 6;
        return 0;
    case 6:
        if (!ai->isAnimDone()) {
            return 3;
        }
        critter->mAIState = 2;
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
        task->mPhase = 0;
        critter->playAnim(0xDA, 4);
    } else {
        task->mPhase = 2;
    }
    task->mGroundHeight = 0.2f;
    addTask(task);
}

// The drone dives on the player and lands
class DroneDiveTask : public AITask {
public:
    // 0x800612EC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Vec mTarget;  // where it lands
    /* 0x24 */ Vec mVelocity;
    /* 0x30 */ Vec mAcceleration;
    /* 0x3C */ int mHitPlayer;
    /* 0x40 */ EffectHandle mLandingEffect;
};

// 0x8005E540
int DroneDiveTask::step()
{
    // NON-MATCHING: ours calls memset where the original inlines it; the original's stack frame is
    // 0x8 bytes larger; the original copies a struct field by field where ours copies words; 334 of
    // 889 instructions differ (ours has 5 more), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter->mAIState != 4) {
        critter->mAIState = 1;
        mPhase = 6;
        return 1;
    }
    Quat rot;  // case 2 moves with it unset (the original reads the uninitialized local)
    switch (mPhase) {
    case 0:
        critter->playAnim(0x58, 4);
        mPhase = 1;
        return 3;
    case 1: {
        int done = 0;
        rot = ai->turnAtScaledSpeed(0.5f, critter->getRotation(), player->mPosition - critter->mPosition, &done);
        Quat turn;
        Vec vec;
        critter->mAnimPlayer->getRootMotion(g_sim->scheduler->mScaledFrameTime, &vec, &turn, 0);
        Vec vel(vec.mX * 60.0f, vec.mY * 60.0f, vec.mZ * 60.0f);
        turn *= rot;
        Mat matrix;
        turn.toMatrix(matrix);
        transformPoint(matrix, vel, vel);
        ai->CritterController::mVelocity = vel;
        ai->moveCritter(g_sim->scheduler->mScaledFrameTime, rot, vel, 1, 0);
    }
    case 2:
        if (!ai->isAnimDone()) {
            return 3;
        }
        critter->moveTo(g_sim->scheduler->mScaledFrameTime, critter->mPosition, rot);
        mPhase = 3;
        critter->playAnim(0x9E, 2);
        mTarget = player->mPosition;
        mVelocity = mTarget - critter->mPosition;
        mAcceleration = mVelocity;
        scaleToLength(mVelocity, 15.5f);
        scaleToLength(mAcceleration, 50.0f);
        return 0;
    case 3: {
        mVelocity += mAcceleration * g_sim->scheduler->mScaledFrameTime;
        Vec to = critter->mPosition + mVelocity * g_sim->scheduler->mScaledFrameTime;
        int done = 0;
        Vec at(critter->mPosition.mX, critter->mPosition.mY, mTarget.mZ);
        rot = ai->turnAndPitchAtSpeed(critter->getRotation(), mTarget - at, &done);
        SweepHit hit;
        if (sweepSphere(critter->mPosition, 0.4f, to, &hit)) {
            critter->handleMessage(tempPtr(LandingMessage(critter, hit.mPoint, &hit.mSurface)));
            return 3;
        }
        critter->moveTo(g_sim->scheduler->mScaledFrameTime, to, rot);
    }
    case 4: {
        float dist = distanceBetween(player->mPosition, critter->mPosition);
        if (!mHitPlayer && dist < ai->mCritter->mSpecies->mAttackRadius) {
            int dmg = getSpeciesDamage(critter->mSpecies);
            Vec dir = (getPlayer()->mPosition - critter->mPosition).normalized();
            Vec push = dir * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
            getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, dmg)));
            getPlayer()->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.8f, dmg, -1, 0)));
            mHitPlayer = 1;
        }
        if (1.0f > distanceBetween(mTarget, critter->mPosition)) {
            mAcceleration.set(0.0f, 0.0f, -50.0f);
            SweepHit hit;
            Vec to = player->mPosition + Vec(0.0f, 0.0f, -10.0f);
            if (sweepSphere(player->mPosition, 0.3f, to, &hit)) {
                mTarget = hit.mPoint;
                mTarget.mZ = mTarget.mZ + 0.7;
            }
            mPhase = 5;
            return 0;
        }
        return 3;
    }
    case 5: {
        if (fabsf(critter->mPosition.mZ - mTarget.mZ) < 0.7) {
            Vec pos = critter->mPosition;
            struct {
                int unk0;
                Critter* unk4;
                float unk8;
                Critter* mAI;
            } shake = {0x28, critter, 2.8f, critter};
            critter->broadcast(4.0f, pos, &shake, 1);
            critter->playAnim(0x2C, 4);
            Mat matrix;
            PSMTX44Identity(matrix.mValues);
            CellList cells(getThingCell(critter));
            mLandingEffect.startNamedSim("characters/drone_lt/fx/fx_drone_land", &cells, 4,
                              static_cast<EffectHost*>(critter), &matrix, -1);
            mPhase = 6;
            return 0;
        }
        Vec at(critter->mPosition.mX, critter->mPosition.mY, mTarget.mZ);
        int done = 0;
        rot = ai->turnAndPitchAtSpeed(critter->getRotation(), mTarget - at, &done);
        mVelocity += mAcceleration * g_sim->scheduler->mScaledFrameTime;
        Vec to = critter->mPosition + mVelocity * g_sim->scheduler->mScaledFrameTime;
        SweepHit hit;
        if (sweepSphere(critter->mPosition, 0.4f, to, &hit)) {
            critter->handleMessage(tempPtr(LandingMessage(critter, Vec(hit.mPoint), &hit.mSurface)));
            return 3;
        }
        critter->moveTo(g_sim->scheduler->mScaledFrameTime, to, rot);
        return 3;
    }
    case 6:
        if (!ai->isAnimDone()) {
            return 3;
        }
        critter->mAIState = 1;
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
    task->mPhase = 0;
    task->mHitPlayer = 0;
    critter->mAIState = 4;
    addTask(task);
}

// A villager runs along its path to the rescue node and is counted as rescued
class VillagerRunTask : public AITask {
public:
    // 0x800613B4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Path* mPath;
    /* 0x1C */ int mWaitAnim;    // the animation it waits in
    /* 0x20 */ float mRescueValue;  // the rescue node's value that frees it
    /* 0x24 */ SharedVarHandle mRescueNode;  // "rescuenode"
    /* 0x28 */ int mTargetPoint;    // the point of the path it runs to
    /* 0x30 */ Stopwatch mSinceRun;
};

// 0x8005F310
void makeVillager(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 28 of 101 instructions differ
    // (ours has 1 more), starting before the call to __builtin_new.
    VillagerRunTask* task = new VillagerRunTask;
    FixedString<0x104> path(arg);
    const char* str = strchr(path.mText, ' ');
    FixedString<0x104> rest(str);
    FixedString<0x104> num;
    if (strlen(rest.mText)) {
        strlcpy(num.mText, rest.mText + 1, 0x104);
    }
    task->mPhase = 0;
    task->mTargetPoint = 0;
    path.mText[strlen(path.mText) - strlen(rest.mText)] = 0;
    if (strlen(path.mText)) {
        task->mPath = findPath(path.mText);
    } else {
        task->mPath = 0;
    }
    if (strlen(num.mText)) {
        task->mRescueValue = (float)atof(num.mText);
    } else {
        task->mRescueValue = 1.0f;
    }
    task->mWaitAnim = ai->pickAnimVariant(1, 0);
    task->mRescueNode.bind("rescuenode", 0.0f);
    ai->addTask(task);
}

// 0x8005F4A0
void makeVillagerTrapped(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 28 of 101 instructions differ
    // (ours has 1 more), starting before the call to __builtin_new.
    VillagerRunTask* task = new VillagerRunTask;
    FixedString<0x104> path(arg);
    const char* str = strchr(path.mText, ' ');
    FixedString<0x104> rest(str);
    FixedString<0x104> num;
    if (strlen(rest.mText)) {
        strlcpy(num.mText, rest.mText + 1, 0x104);
    }
    task->mPhase = 0;
    task->mTargetPoint = 0;
    path.mText[strlen(path.mText) - strlen(rest.mText)] = 0;
    if (strlen(path.mText)) {
        task->mPath = findPath(path.mText);
    } else {
        task->mPath = 0;
    }
    if (strlen(num.mText)) {
        task->mRescueValue = (float)atof(num.mText);
    } else {
        task->mRescueValue = 1.0f;
    }
    task->mWaitAnim = ai->pickAnimVariant(0xA0, 0);
    task->mRescueNode.bind("rescuenode", 0.0f);
    ai->addTask(task);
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
    switch (mPhase) {
    case 0:
        ai->playAnimAndWait(mWaitAnim);
        mPhase = 1;
        return 3;
    case 1:
        if (mRescueNode.get() == mRescueValue) {
            g_pMissionTracker->addRescued(1);
            ai->wait(randomInt(0x14), 0);
            mPhase = 2;
            return 0;
        }
        return 3;
    case 2:
        critter->playAnim(ai->pickAnimVariant(0xA5, 0), 4);
        mSinceRun.reset();
        mPhase = 3;
        return 3;
    case 3:
        if (ai->isAnimDone()) {
            critter->playAnim(ai->pickAnimVariant(1, 0), 2);
        }
        if (1.0f < mSinceRun.elapsed()) {
            const Vec& pos = critter->mPosition;
            float dist = distanceBetween(pos, mPath->getPathPoint(0).mPosition);
            if (mSinceRun.elapsed() > (dist - 2.0f) / 1.5f + 1.0f) {
                mSinceRun.reset();
                critter->playAnim(ai->pickAnimVariant(0x2A, 0), 2);
                mPhase = 4;
                return 0;
            }
        }
        return 3;
    case 4:
        if (mTargetPoint < path->getPointCount()) {
            Vec hitPos = mPath->getPathPoint(mTargetPoint).mPosition;
            if (mTargetPoint == 0) {
                hitPos[2] = hitPos[2] + 0.75;
            }
            ai->flyTo(mAI->mCritter->mSpecies->mRunSpeed, 0.4f, hitPos, 1);
            mTargetPoint++;
            return 0;
        }
        mPhase = 5;
        return 3;
    case 5:
        critter->despawn(1);
        return 1;
    }
    return 3;
}

// "chicken": wanders and pecks; hit, it grows huge, chases the player and shrinks back
class ChickenTask : public AITask {
public:
    // 0x800613E4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mRadius;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int mBigFrames;  // frames left big
    /* 0x24 */ int mSetUp;
};

// 0x80061414
void makeChicken(CritterAI* ai, const char* arg)
{
    ChickenTask* task = new ChickenTask;
    task->mPhase = 0;
    Critter* critter = ai->mCritter;
    critter->setFlags(critter->mFlags | 0x1000);
    if (strlen(arg)) {
        task->mRadius = (float)atof(arg);
    } else {
        task->mRadius = 7.0f;
    }
    task->mSetUp = 0;
    if (0.0f > task->mRadius) {
        task->mSetUp = 1;
        task->mRadius = 7.0f;
    }
    ai->addTask(task);
}

// 0x8005F970
int ChickenTask::step()
{
    // NON-MATCHING: 14 of 330 instructions differ (ours has 1 fewer), starting before the call to
    // BehaviorScheduler::dropOthers.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (!mSetUp) {
        mSetUp = 1;
        critter->setHealth(10000);
    }
    if (critter->mHealth < 9999) {
        mPhase = 6;
    }
    switch (mPhase) {
    case 0:
        ai->waitForChickenHit();
        mPhase++;
        return 2;
    case 1:
        ai->chickenWander();
        mPhase++;
        return 2;
    case 2:
        ai->waitPlayerAway(mRadius);
        mPhase++;
        return 0;
    case 3:
        ai->dropOthers();
        ai->startRunAtPlayer(0.0f, 0x2A, -1);
        mPhase++;
        return 2;
    case 4:
        if (mRadius + 1.0f < distanceBetween(critter->mPosition, getPlayer()->mPosition)) {
            mPhase = 5;
            return 3;
        }
        return 3;
    case 5:
        ai->dropOthers();
        mPhase = 0;
        return 3;
    case 6:
        critter->setHealth(10000);
        mBigFrames = 600;
        ai->dropOthers();
        ai->startRunAtPlayer(-1.0f, 0x28, 1);
        mPhase++;
        return 2;
    case 7:
        if (critter->mScale < 10.0f) {
            critter->setScale(critter->mScale + 0.2);
            Vec delta = getPlayer()->mPosition - critter->mPosition;
            delta[2] = 0.0f;
            scaleToLength(delta, 0.15f);
            delta[2] = 0.2f;
            Vec to = critter->mPosition + delta;
            critter->moveTo(0.0f, to, critter->getRotation());
            ai->fall(critter->getRotation());
            return 3;
        }
        mPhase = 8;
    case 8: {
        Critter* player = getPlayer();
        if (distanceBetween(critter->mPosition, player->mPosition) < 4.0f && player->mAnim != 99 && player->mAnim != 0x57 && !player->mInvulnerable) {
            int dmg = getSpeciesDamage(critter->mSpecies);
            getPlayer()->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.0f, dmg, -1, 0)));
        }
        if (--mBigFrames > 0) {
            return 3;
        }
        float scale = critter->mScale;
        float defaultScale = critter->mSpecies->mDefaultScale;
        if (scale > defaultScale) {
            critter->setScale(scale - 0.4);
            return 3;
        }
        if (scale < defaultScale) {
            critter->setScale(defaultScale);
        }
        ai->dropOthers();
        critter->setScale(critter->mSpecies->mDefaultScale);
        mPhase = 0;
        return 3;
    }
    default:
        return 3;
    }
    mPhase++;
    return 2;
}

// Wanders around the chicken's spot
class ChickenWanderTask : public AITask {
public:
    // 0x800614E8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ char unk18[0x8];  // the size is 0x20 (new in the original)
};

// 0x8005FE98
int ChickenWanderTask::step()
{
    Critter* critter = mAI->mCritter;
    switch (mPhase) {
    case 0:
        mAI->playIdleAndWait();
        mPhase++;
        return 3;
    case 1:
        mAI->wait(randomInt(300, 0x708), 0);
        mPhase++;
        return 0;
    case 2: {
        Vec to = critter->mPosition;
        to.mX += (float)randomInt(-8, 8);
        to.mY += (float)randomInt(-8, 8);
        mAI->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, to, 1);
        mPhase = 0;
        return 3;
    }
    }
    return 3;
}

// 0x80061518
void CritterAI::chickenWander()
{
    ChickenWanderTask* task = new ChickenWanderTask;
    task->mPhase = 0;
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
JACK_BEHAVIOUR("drone_lt_message", droneMessages);
JACK_BEHAVIOUR("drone_message", droneMessage);
JACK_BEHAVIOUR("villager_caged", makeVillager);
JACK_BEHAVIOUR("villager", makeVillager);
JACK_BEHAVIOUR("villager_trapped", makeVillagerTrapped);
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
void* findNodeResourceCopy(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), files);
}

// 0x80061660
void* findSoundResourceCopy(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), files);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE504 = 0;
int lbl_803BE508 = 0;
int lbl_803BE50C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
