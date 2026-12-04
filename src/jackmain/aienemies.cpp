#line 2 "c:/ad/jack/src/jackmain/aienemies.cpp"
// The file name is made up (the original's isn't known).
// More enemy behaviours (the Scotsman, the cops, Aku's forms, the minions, the trapped kid) and the
// movement behaviours they share (paths, rescue nodes). Same structure as
// jackmain/aimonsters.cpp. The names are made up; the functions whose purpose is unknown keep their
// address names.
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <string>
#include <vector>
#include <memory>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/sweep.h"
#include "elem/sound.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/sharedvar.h"
#include "elem/mud/angles.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodes.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/cellposition.h"
#include "elem/twig/restype.h"
#include "jackmain/missiontracker.h"
#include "jackmain/vecops.h"
#include "elem/mud/cellposition.h"
#include "game/path.h"
#include "jackmain/damagezone.h"
#include "jackmain/aicontroller.h"
#include "jackmain/projectile.h"
#include "elem/unk_atof.h"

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

extern "C" long long OSGetTime(void);
class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
float randomFloat(float lo, float hi);
float angleBetween(const Quat& a, const Quat& b);
CellId getThingCell(Thing* o);   // its cell
int getSpeciesDamage(Species* species);       // its damage (jackmain/species.cpp)
inline void* findNodeResource(const char* name, ResourceSet* set);  // a 'node' resource
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
int playerInBoneAngle(float r, Critter* c, const char* bone, int a);  // jackmain/aicombat.cpp
int facesPlayer(float r, Critter* c, int a);
void startBlockAWhile(CritterAI* ai);    // jackmain/aimonsters.cpp

// A timer (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { mStart = OSGetTime(); }
    float elapsed();  // seconds since it was set
    void reset() { mStart = OSGetTime(); }

    long long mStart;
};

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
    KnockbackMessage(Critter* from, const Vec& push, int damage) : mType(0x29), mFrom(from), mPush(push), mDamage(damage), unk18(push)
    {
        
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPush;
    /* 0x14 */ int mDamage;
    /* 0x18 */ Vec unk18;
};

// A message with only a type and a sender (0x2A: knocked down)
struct SenderMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
};

static inline Critter* getPlayer()  // the player
{
    return (Critter*)g_sim->playerCritter;
}

// Walks to a rescue node and waits there until the node's variable is set, then runs off along a
// path
class RescueNodeTask : public AITask {
public:
    // 0x8001A604: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ Path* mPath;
    /* 0x1C */ int mWaitAnim;  // the animation it waits with
    /* 0x20 */ float mWaitValue;  // the value it waits for
    /* 0x24 */ SharedVarHandle mRescueNode;
    /* 0x28 */ int mNextPoint;
};

// 0x8000E52C
static void makeKidTrapped(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 33 of 97 instructions differ
    // (ours has 3 more), starting before the call to __builtin_new.
    RescueNodeTask* task = new RescueNodeTask;
    FixedString<0x104> name(arg);
    FixedString<0x104> rest(strchr(name.mText, ' '));
    FixedString<0x104> num;
    if (strlen(rest.mText) != 0) {
        num = rest.mText + 1;
    }
    task->mStep = 0;
    task->mNextPoint = 0;
    name.mText[strlen(name.mText) - strlen(rest.mText)] = 0;
    task->mPath = strlen(name.mText) ? findPath(name.mText) : 0;
    if (strlen(num.mText) != 0) {
        task->mWaitValue = atof(num.mText);
    } else {
        task->mWaitValue = 1.0f;
    }
    task->mWaitAnim = 0xA9;
    task->mRescueNode.bind("rescuenode", 0.0f);
    ai->addTask(task);
}

// 0x8000E6A4
int RescueNodeTask::step()
{
    CritterAI* ai = mAI;
    Path* path = mPath;
    Critter* critter = ai->mCritter;
    if (!path) {
        return 1;
    }
    switch (mStep) {
    case 0:
        ai->playAnimAndWait(mWaitAnim);
        mStep = 1;
        return 3;
    case 1:
        if (mRescueNode.get() == mWaitValue) {
            g_pMissionTracker->addRescued(1);
            critter->playAnim(0xAA, 4);
            mStep = 2;
            return 0;
        }
        break;
    case 2:
        if (ai->isAnimDone()) {
            critter->playAnim(ai->pickAnimVariant(0x2A, 0), 2);
            mStep = 3;
            return 0;
        }
        break;
    case 3:
        if (mNextPoint < path->getPointCount()) {
            CritterAI* ai2 = mAI;
            CellPosition point = mPath->getPathPoint(mNextPoint);
            ai2->runTo(mAI->mCritter->mSpecies->mRunSpeed, 0.4f, point.mPosition, 0);
            mNextPoint++;
            return 0;
        }
        mStep = 4;
        return 3;
    case 4:
        critter->despawn(1);
        return 1;
    }
    return 3;
}

// 0x8000E868
// The cops' ("whip minions") messages
static void copMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 56 of 218 instructions differ
    // (ours has 2 more), starting before the call to Critter::isBlocking.
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    int* state = &critter->mAIState;
    if (msg[0] != 3) {
        if (msg[0] != 0x1E || *state == 4 || !critter->isBlocking()) {
            return;
        }
        float distSq = (player->mPosition - critter->mPosition).lengthSquared();
        critter->setBlocking(0);
        if (((const AttackMessage*)msg)->mValue && distSq < 9.0f) {
            *state = 4;
        }
        return;
    }
    switch (*state) {
    case 4:
        if (playerInBoneAngle(40.0f, critter, "head", 1) && randomInt(2)) {
            return;
        }
    case 0:
    case 3: {
        float damage = critter->adjustDamage(hit->mDamage, hit->mDamageType);
        *state = 1;
        critter->setKnockback(hit->mKnockback);
        critter->takeDamage((int)damage);
        if (critter->mHealth < 1) {
            ai->startBreakApart();
        } else {
            makeOuch(ai, 0);
            critter->mFlashTime = 0x14;
        }
        break;
    }
    default: {
        const char* what = hit->mWeapon;
        if (what && (strstr(what, "star") || strstr(what, "arrow"))) {
            float damage = critter->adjustDamage(hit->mDamage, hit->mDamageType);
            *state = 1;
            critter->setKnockback(hit->mKnockback);
            critter->takeDamage((int)damage);
            if (critter->mHealth < 1) {
                ai->startBreakApart();
            } else {
                makeOuch(ai, 0);
                critter->mFlashTime = 0x14;
            }
        } else {
            critter->setBlocking(1);
            if (critter->mAnim == 0xD1) {
                critter->playAnim(0xD0, 5);
            } else {
                critter->playAnim(0xD1, 5);
            }
            int done = 0;
            *state = 2;
            Quat rot = turnTowards(360.0f, critter->getRotation(), player->mPosition - critter->mPosition, &done);
            critter->moveTo(critter->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        }
        break;
    }
    }
}

// The cops' whip and kick
// A bone's position, by value: the copy is filled frame-relative (a `Vec` local at the frame
// base goes through the copy constructor's `this` register). The other files return
// `r.getPosition()`, which reads the result through a register as the original does here
// too, but scores lower in copWeaponHit for now (its frame is still 8 bytes too large)
static inline Vec bonePos(Critter* critter, int bone)
{
    const WeaponBone& weaponBone = critter->mWeaponTracker->getWeaponBone(bone);
    return weaponBone.mPosition;
}

// 0x8000EBC8
static void copWeaponHit(Critter* critter, int bone, SweepHit* hit)
{
    // NON-MATCHING: 115 of 534 instructions differ (ours has 10 fewer), starting before the call to
    // getSpeciesDamage.
    Vec pos = bonePos(critter, bone);  // unused
    Critter* player = getPlayer();
    hit->mThing->asCritter();
    Critter* other = (Critter*)hit->mThing->asCritter();
    if (other != player) {
        return;
    }
    if (bone == 1 || bone == 7) {
        int damage = getSpeciesDamage(critter->mSpecies);
        Vec delta = (player->mPosition - critter->mPosition).normalized();
        Vec push = delta * 20.0f + Vec(0.0f, 0.0f, fastSqrt(750.0f));
        player->handleMessage(tempPtr(HitMessage(critter, Vec(hit->mPoint), 0.0f, damage, -1, 0)));
        player->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
        return;
    }
    if (player->isBlocking()) {
        SenderMessage knocked;
        knocked.mType = 0x2A;
        knocked.mFrom = critter;
        player->handleMessage(&knocked);
        int damage = getSpeciesDamage(critter->mSpecies);
        Vec delta = (player->mPosition - critter->mPosition).normalized();
        Vec push;
        if (absValue(player->mPosition.mZ - critter->mPosition.mZ) > 1.0f) {
            delta.mZ = 0.0f;
            push = delta * 30.0f + Vec(0.0f, 0.0f, -1.0f);
        } else {
            push = delta * 20.0f + Vec(0.0f, 0.0f, fastSqrt(250.0f));
        }
        player->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
        return;
    }
    if (player->mAnim == 0xAC || (player->mAnim == 0xDB && player->mFlashTime > 0)) {
        return;
    }
    int damage = getSpeciesDamage(critter->mSpecies);
    player->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 0.0f, damage, -1, 0)));
    Vec delta = (player->mPosition - critter->mPosition).normalized();
    Vec push;
    if (absValue(player->mPosition.mZ - critter->mPosition.mZ) > 1.0f) {
        delta.mZ = 0.0f;
        push = delta * 30.0f + Vec(0.0f, 0.0f, -1.0f);
    } else {
        push = delta * 20.0f + Vec(0.0f, 0.0f, fastSqrt(250.0f));
    }
    player->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
}

// A cop
class CopTask : public AITask {
public:
    // 0x8001A634: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
};

// 0x8000F420
int CopTask::step()
{
    // NON-MATCHING: the original calls Critter::moveTo where ours inlines it; an
    // if/else is laid out the other way round; 466 of 1609 instructions differ (ours has 13 more),
    // starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    int* state = &critter->mAIState;
    if (!critter->mWeaponTracker) {
        WeaponTracker* made = new WeaponTracker(ai->mCritter, copWeaponHit);
        std::string* boneNames = &made->mBoneNames[7];
        *boneNames = "R_foot";
        boneNames = &made->mBoneNames[1];
        *boneNames = "R_knee";
        made->mBoneNames[13] = "whip_1";
        boneNames = &made->mBoneNames[14];
        *boneNames = "whip_2";
        boneNames = &made->mBoneNames[15];
        *boneNames = "whip_3";
        boneNames = &made->mBoneNames[16];
        *boneNames = "whip_4";
        boneNames = &made->mBoneNames[17];
        *boneNames = "whip_5";
        boneNames = &made->mBoneNames[18];
        *boneNames = "whip_6";
    }
    if (*state == 4) {
        if (mStep == 8) {
            if (3.0f > distanceBetween(player->mPosition, critter->mPosition)) {
                critter->playAnim(0xD3, 4);
                mStep = 9;
                return 3;
            }
            mStep = 2;
            critter->playAnim(2, 2);
            *state = 0;
            return 3;
        }
        if (mStep == 9) {
            {
                int done = 0;
                Quat rot = mAI->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
                critter->moveTo(critter->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
            }
            if (critter->mWeaponTracker && critter->mWeaponTracker->sweepBone(-1, 0)) {
                mStep = 2;
                *state = 0;
            }
            if (!ai->isAnimDone()) {
                return 3;
            }
            mStep = 2;
            critter->playAnim(2, 2);
            *state = 0;
            return 3;
        }
        mStep = 8;
        return 3;
    }
    if (*state == 2) {
        {
            int done = 0;
            Quat rot = turnTowards(360.0f, critter->getRotation(), player->mPosition - critter->mPosition, &done);
            critter->moveTo(critter->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        }
        critter->playAnim(2, 2);
        mStep = 2;
    }
    if (*state == 1) {
        ai->fall(critter->getRotation());
        critter->playAnim(2, 2);
        mStep = 2;
    }
    switch (mStep) {
    case 0:
        ai->fall(critter->getRotation());
        critter->playAnim(1, 2);
        ai->waitPlayerAway(13.0f);
        mStep = 1;
        *state = 0;
        return 0;
    case 1:
        *state = 0;
        critter->playAnim(8, 4);
        mStep = 2;
        return 3;
    case 2:
        ai->dropOthers();
        *state = 0;
        if (ai->isAnimDone()) {
            critter->playAnim(2, 2);
            mStep++;
        }
        {
            int done = 0;
            Quat rot = mAI->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
            critter->moveTo(critter->Task::mManager->mScaledFrameTime, Vec(critter->mPosition), rot);
        }
        return 3;
    case 3: {
        int done = facesPlayer(40.0f, critter, 0);
        if (!done) {
            critter->playAnim(0xB2, 4);
            mStep = 2;
            {
                int done = 0;
                Quat rot = mAI->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
                critter->moveTo(ai->Task::mManager->mScaledFrameTime, Vec(critter->mPosition), rot);
            }
            return 3;
        }
    }
    case 6: {
        float dist = distanceBetween(player->mPosition, critter->mPosition);
        if (dist < 3.0f) {
            ai->mCritter->mWeaponTracker->forget(-1);
            *state = 3;
            critter->playAnim(0xD3, 4);
        } else if (dist < 9.5 && facesPlayer(40.0f, critter, 1)) {
            ai->mCritter->mWeaponTracker->forget(-1);
            *state = 3;
            critter->playAnim(0x84, 4);
            {
                int done = 0;
                Quat rot = mAI->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
                critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
            }
        } else {
            if (dist > 16.0f) {
                mStep = 0;
                return 3;
            }
            return 3;
        }
        mStep = 7;
        return 0;
    }
    case 7:
        if (critter->mWeaponTracker) {
            critter->mWeaponTracker->sweepBone(-1, 0);
        }
        if (ai->isAnimDone()) {
            mStep = 2;
            *state = 0;
            critter->playAnim(2, 2);
            ai->wait(0x28, 0);
            return 0;
        }
        {
            int done = 0;
            Quat rot = mAI->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
            critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        }
        return 3;
    }
    return 3;
}

// A cop on guard: attacks when the player comes close
class CopGuardTask : public AITask {
public:
    // 0x8001A6C4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mRadius;
};

// 0x80010D10
int CopGuardTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->playAnimAndWait(2);
        mStep++;
        return 3;
    case 1:
        ai->waitPlayerAway(mRadius);
        mStep++;
        return 0;
    case 2:
        startBlockAWhile(ai);
        mStep++;
        return 2;
    case 3:
        ai->startRunAtPlayer(2.0f, 0x2A, 1);
        mStep++;
        return 2;
    case 4:
        ai->waitPlayerAway(mRadius + 2.0f);
        mStep++;
        return 0;
    case 5:
        if (fabsf(angleBetween(critter->getRotation(), getPlayer()->getRotation())) < 1.6) {
            ai->dropOthers();
            startBlockAWhile(ai);
            mStep++;
            return 2;
        }
        mStep = 8;
        return 3;
    case 6: {
        Vec delta = getPlayer()->mPosition - critter->mPosition;
        scaleToLength(delta, 1.3f);
        Vec to = critter->mPosition + delta;
        ai->walkTo(critter->mSpecies->mWalkSpeed, 0.2f, to, 0);
        mStep++;
        return 2;
    }
    case 7:
        ai->shootAtPlayer(0x87, 1);
        mStep = 0xB;
        return 3;
    case 8:
        ai->waitPlayerAway(mRadius);
        mStep++;
        return 0;
    case 9:
        ai->dropOthers();
        startBlockAWhile(ai);
        mStep++;
        return 2;
    case 10:
        if (randomInt(-1, 1) != 0) {
            ai->shootAtPlayer(0x85, 1);
        } else {
            ai->shootAtPlayer(0x86, 1);
        }
        mStep++;
        return 3;
    case 0xB:
        ai->dropOthers();
        startBlockAWhile(ai);
        mStep++;
        return 2;
    case 0xC:
        ai->playAnimAndWait(0x91);
        mStep++;
        return 0;
    case 0xD:
        ai->wait(0x1E, 0);
        mStep++;
        return 0;
    case 0xE:
        mStep = 0xF;
        return 3;
    case 0xF:
        if (distanceBetween(critter->mPosition, getPlayer()->mPosition) <= mRadius) {
            mStep = 5;
        } else {
            mStep = 3;
        }
        return 3;
    default:
        return 3;
    }
    mStep++;
    return 0;
}

void startFlyingCop(CritterAI* ai);

// The Scotsman
class Scotsman2Task : public AITask {
public:
    // 0x8001A784: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mKeepAway;  // how close the player may come
    /* 0x20 */ Stopwatch mSinceLast;
};

// 0x8001113C
int Scotsman2Task::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    switch (critter->mAIState) {
    case 0:
        if (mSinceLast.elapsed() > 1.5f) {
            mSinceLast.reset();
        }
        break;
    case 1: {
        int done = 0;
        Quat rot = mAI->turnAtSpeed(critter->getRotation(), critter2->mPosition - critter->mPosition, &done);
        critter->moveTo(critter->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        break;
    }
    case 9:
        mStep = 7;
        break;
    }
    switch (mStep) {
    case 0:
        ai->playAnimAndWait(5);
        mStep = 3;
        return 3;
    case 3:
        if (distanceBetween(critter->mPosition, critter2->mPosition) <= mKeepAway) {
            SweepHit hit;
            Vec delta = critter2->mPosition - critter->mPosition;
            Vec to = critter->mPosition + delta;
            if (sweepSphere(critter->mPosition, 0.3f, to, &hit) != 1) {
                critter->mAIState = 1;
                mStep = 2;
                critter->playAnim(3, 2);
            }
        }
        return 3;
    case 2: {
        float delta = distanceBetween(critter->mPosition, critter2->mPosition);
        if (delta <= mKeepAway - 2.0f) {
            mStep = 4;
        } else if (delta > mKeepAway) {
            critter->mAIState = 0;
            mStep = 0;
        }
        return 3;
    }
    case 4:
        ai->dropOthers();
        critter->playAnim(0x36, 4);
        mStep = 5;
        return 0;
    case 5:
        ai->waitAnim();
        mStep = 6;
        return 0;
    case 6: {
        critter->playAnim(2, 2);
        Vec to = critter->mPosition;
        to[2] += randomInt(2, 3) / 1.5f;
        ai->walkTo(critter->mSpecies->mWalkSpeed * 0.5f, 0.5f, to, 0);
        mStep = 7;
        return 0;
    }
    case 7:
        startFlyingCop(ai);
        return 1;
    }
    return 3;
}

// Walks along a path, back and forth
class PacePathTask : public AITask {
public:
    // 0x8001A8A0: the implicit destructor
    virtual int step();

    /* 0x14 */ Path* mPath;
    /* 0x18 */ int mNextPoint;
    /* 0x1C */ int mDir;
    /* 0x20 */ int mState;
};

// 0x80011598
static void makeCopPath(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 33 of 76 instructions differ
    // (ours has 2 more), starting before the call to __builtin_new.
    PacePathTask* const task = new PacePathTask;
    FixedString<0x104> name(arg);
    FixedString<0x104> rest(strchr(name.mText, ' '));
    FixedString<0x104> num;
    if (strlen(rest.mText) != 0) {
        num = rest.mText + 1;
    }
    task->mNextPoint = 0;
    task->mState = 0;
    name.mText[strlen(name.mText) - strlen(rest.mText)] = 0;
    Path* path;
    if (strlen(name.mText)) {
        path = findPath(name.mText);
    }
    task->mPath = path;
    task->mDir = 1;
    ai->addTask(task);
}

// 0x800116C0
int PacePathTask::step()
{
    // NON-MATCHING: an if/else is laid out the other way round; 28 of 245 instructions differ (ours
    // has 2 fewer), starting before the call to startFlyingCop.
    CritterAI* ai = mAI;
    Path* path = mPath;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    if (!path) {
        startFlyingCop(ai);
        return 1;
    }
    switch (mState) {
    case 0:
        critter->playAnim(0x32, 2);
        mState = 1;
        return 3;
    case 1:
        mState = (mNextPoint >= path->getPointCount() || mNextPoint < 0) ? 3 : 2;
        break;
    case 2: {
        float dist = distanceBetween(player->mPosition, critter->mPosition);
        if (dist < 8.0f) {
            startFlyingCop(ai);
            return 1;
        }
        Vec pos = path->getPathPoint(mNextPoint).mPosition - critter->mPosition;
        if (pos.lengthSquared() > 0.4) {
            scaleToLength(pos, mAI->mCritter->mSpecies->mWalkSpeed);
            Quat rot;
            int done;
            if (dist < 15.0f) {
                rot = mAI->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
            } else {
                rot = mAI->turnAtSpeed(critter->getRotation(), pos, &done);
            }
            ai->CritterController::mVelocity = pos;
            ai->moveCritter(g_sim->scheduler->mScaledFrameTime, rot, pos, 1, 0);
        } else {
            mState = 1;
            mNextPoint += mDir;
        }
        break;
    }
    case 3:
        if (mDir < 0) {
            mNextPoint = 0;
        } else {
            mNextPoint = path->getPointCount() - 1;
        }
        mState = 0;
        mDir = -mDir;
        break;
    }
    return 3;
}

// Falls (or flies) down to the player's height
class DropToPlayerTask : public AITask {
public:
    // 0x8001A8D0: the implicit destructor
    virtual int step();

    /* 0x14 */ float mTargetHeight;  // the height to get to
    /* 0x18 */ int mState;
    /* 0x1C */ float mTriggerDist;  // how close the player has to be
    /* 0x20 */ Vec mVelocity;
};

// 0x80011A94
int DropToPlayerTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 17 of 211 instructions differ (ours has 2 fewer), starting before the call to
    // CritterAI::wait.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter->mAIState == 9) {
        mState = 5;
    }
    switch (mState) {
    case 0:
        mAI->mFloating = 1;
        critter->mAIState = 2;
        critter->playAnim(2, 2);
        mState = 1;
        break;
    case 1: {
        float dist = distanceBetween(critter->mPosition, player->mPosition);
        if (dist <= mTriggerDist) {
            mState = 2;
            return 3;
        }
        dist = dist / (player->mSpecies->mRunSpeed + 0.1f);
        if (dist < 0.1f) {
            dist = 0.1f;
        }
        mAI->wait((int)(dist * 60.0f), 0);
        return 0;
    }
    case 2:
        ai->dropOthers();
        mState = 3;
        mTargetHeight = getPlayer()->mPosition.mZ;
        mAI->mFloating = 1;
        return 0;
    case 3: {
        Vec pos = critter->mPosition;
        if (pos.mZ < mTargetHeight) {
            mState = 4;
            return 0;
        }
        float heightAbove = pos.mZ - mTargetHeight;
        if (heightAbove < 1.0) {
            mVelocity.mZ -= heightAbove * 50.0f * critter->getManager()->mScaledFrameTime;
        } else {
            mVelocity.mZ -= critter->getManager()->mScaledFrameTime * 50.0f;
        }
        ai->CritterController::mVelocity = mVelocity;
        float timeStep = critter->getManager()->mScaledFrameTime;
        if (ai->moveCritter(timeStep, critter->getRotation(), mVelocity, 1, 0) == 1) {
            return 3;
        }
        mState = 4;
        return 0;
    }
    case 4: {
        critter->playAnim(0x32, 2);
        Vec to(critter->mPosition.mX, critter->mPosition.mY, mTargetHeight);
        ai->walkTo(critter->mSpecies->mWalkSpeed, 0.2f, to, 1);
        mState = 5;
        return 0;
    }
    case 5:
        startFlyingCop(ai);
        return 1;
    }
    return 3;
}

// A cop's laser
class CopLaserTask : public AITask {
public:
    CopLaserTask();
    virtual ~CopLaserTask();
    virtual int step();
    virtual void onSuspend();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ PadAxis mBeamRates[3];  // the beams' turning rates
    /* 0x34 */ PadAxis mBeamRateChange[3];  // and how they change
    /* 0x4C */ Vec mMuzzle;
    /* 0x58 */ EffectHandle mBeams[3];
    /* 0x7C */ EffectHandle mSparks[3];
    /* 0xA0 */ float mBeamHeadings[3];  // the beams' headings
    /* 0xAC */ float mBeamPitches[3];  // and pitches
    /* 0xB8 */ Stopwatch mSinceShot;
    /* 0xC0 */ float mShotDelay;
    /* 0xC4 */ Sound* mSound;
    /* 0xC8 */ void* mSoundData;
    /* 0xCC */ char unkCC[0x4];
    /* 0xD0 */ Stopwatch unkD0;
};

// 0x80011DE0
// Makes the laser; the cop now answers the messages 0x1D, 0x1E, 0x11 and 0x13
static void makeLaser(CritterAI* ai, const char* arg)
{
    CopLaserTask* task = new CopLaserTask;
    task->mStep = 0;
    task->mShotDelay = randomInt(2, 5);
    task->mSinceShot.reset();
    ai->mCritter->mAIState = 6;
    ai->mFloating = 1;
    ignoreMessageInline(ai, 0x1D);
    ignoreMessageInline(ai, 0x1E);
    ignoreMessageInline(ai, 0x11);
    ignoreMessageInline(ai, 0x13);
    task->mSound = 0;
    task->mSoundData = findSoundResource("characters/cop/sounds/fx_laser_new_sfx", 0);
    if (task->mSoundData) {
        task->mSound = createSound((const SoundData*)task->mSoundData, 0x30, 0);
    }
    ai->addTask(task);
}

// 0x800124AC
CopLaserTask::~CopLaserTask()
{
    for (int i = 0; i < 3; i++) {
        if (!mBeams[i].isEmpty()) {
            mBeams[i].stop(0);
        }
        if (!mSparks[i].isEmpty()) {
            mSparks[i].stop(0);
        }
    }
    if (mSound) {
        mSound->stop();
        mSound->releaseWhenDone();
    }
}

// An effect attached to a bone (elem/mud/attachedeffect.h)
class AttachedEffect : public EffectHost {
public:
    AttachedEffect();
    virtual void fn_v02(CellList& out);
    CellPosition getNodePosition(const char* bone);  // a bone's position, and its cell
    void placeInWorld(const char* name, const CellPosition* at, unsigned long flags);  // plays an effect

    /* 0x08 */ char unk8[0x1C];
};

// A character's gun: a task that fires its projectiles
struct GunType {
    /* 0x00 */ char unk0[0x30];
    /* 0x30 */ float mSpeed;  // the projectiles' speed
};

class Gun : public Task {
public:
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();  // fires

    void toBarrelBone(int barrel);

    /* 0x18 */ GunType* mType;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ AttachedEffect* mModel;
    /* 0x28 */ char unk28[0x8];
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ char unk40[0x4];
    /* 0x44 */ const char* mFires;  // what it fires
};

float getDifficultySpeed();  // jackmain/game.cpp
void scaleColumns(Mat& m, const Vec& s);  // scale (elem/bent/vecmath.cpp)
void makeTranslation(Mat& m, const Vec& t);
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// Stops the beams and the sound
static inline void stopLasers(CopLaserTask* self)
{
    for (int i = 0; i < 3; i++) {
        if (!self->mBeams[i].isEmpty()) {
            self->mBeams[i].stop(0);
        }
        if (!self->mSparks[i].isEmpty()) {
            self->mSparks[i].stop(0);
        }
    }
    if (self->mSound) {
        self->mSound->stop();
        self->mSound->releaseWhenDone();
    }
}

// 0x800125F0
int CopLaserTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; 343 of 932 instructions differ (ours has 8 fewer),
    // starting before the call to EffectHandle::isEmpty.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (9 == critter->mAIState) {
        stopLasers(this);
        return 1;
    } else {
        if (mStep > 5 && mShotDelay * (1.0f / getDifficultySpeed()) < mSinceShot.elapsed()) {
            stopLasers(this);
            return 1;
        } else if (mStep >= 1 && critter->mAIState == 8) {
            stopLasers(this);
            return 1;
        } else {
            switch (mStep) {
            case 0: {
                float angle = randomInt(0, 0x168) * 0.017453292f;
                mMuzzle.set(cosf(angle), sinf((float)(randomInt(0, 0x168) * 0.017453292f)), 0.0f);
                scaleToLength(mMuzzle, randomInt(4, 8));
                mMuzzle = player->mPosition + mMuzzle;
                mMuzzle.mZ += randomInt(3, 5);
                ai->walkTo(critter->mSpecies->mWalkSpeed, 0.5f, mMuzzle, 1);
                mStep = 1;
                return 0;
            }
            case 1:
                mMuzzle = player->mPosition - critter->mPosition;
                mStep = 3;
            case 3: {
                int done;
                Quat rot = ai->turnAtSpeed(critter->getRotation(), mMuzzle, &done);
                critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
                if (done) {
                    mStep = 4;
                }
                return 3;
            }
            case 4: {
                Mat matrix;
                PSMTX44Identity(matrix.mValues);
                EffectHandle effect;
                {
                    CellList cells(getThingCell(critter));
                    effect.startNamedSim("characters/cop/fx/fx_laser_charge", &cells, 1,
                                   static_cast<EffectHost*>(critter), &matrix, -1);
                }
                ai->wait(0x46, 0);
                mStep = 5;
                return 0;
            }
            case 5: {
                mSinceShot.reset();
                unkD0.reset();
                critter->mGuns[0]->toBarrelBone(5);
                mMuzzle = critter->mGuns[0]->mModel->getNodePosition("m_muzzle").mPosition;
                Mat matrix;
                PSMTX44Identity(matrix.mValues);
                for (int i = 0; i < 3; i++) {
                    mBeamRates[i].set(randomInt(-10, 10) / 20.0f, randomInt(-10, 10) / 30.0f);
                    mBeamRateChange[i].set(randomInt(-10, 10) / 50.0f, randomInt(-10, 10) / 50.0f);
                    Vec forward = critter->getRotation().getYAxis();
                    forward.mZ = randomInt(-20, -10) / 40.0f;
                    mBeamHeadings[i] = getHeading(forward);
                    mBeamPitches[i] = getPitch(forward);
                    if (mBeams[i].isEmpty()) {
                        CellList cells(getThingCell(critter));
                        mBeams[i].startNamedSim("characters/cop/fx/fx_laser_new", &cells, 1, 0, &matrix, -1);
                    }
                    if (mSparks[i].isEmpty()) {
                        CellList cells(getThingCell(critter));
                        mSparks[i].startNamedSim("characters/cop/fx/fx_laser_spark", &cells, 1, 0, &matrix, -1);
                    }
                }
                mStep = 8;
                return 3;
            }
            case 8: {
                for (unsigned int i = 0; i < 3; i++) {
                    PadAxis& rate = mBeamRates[i];
                    PadAxis& step = mBeamRateChange[i];
                    mBeamHeadings[i] = rate.mX * ai->getManager()->mScaledFrameTime + mBeamHeadings[i];
                    mBeamPitches[i] = ai->getManager()->mScaledFrameTime * rate.mY + mBeamPitches[i];
                    rate.mX = step.mX * ai->getManager()->mScaledFrameTime + rate.mX;
                    rate.mY = step.mY * ai->getManager()->mScaledFrameTime + rate.mY;
                    if (0.0f < mBeamPitches[i]) {
                        rate.mY = -rate.mY;
                        step.mY = -step.mY;
                    }
                    Vec beamDir = directionFromAngles(mBeamHeadings[i], mBeamPitches[i]);
                    scaleToLength(beamDir, 15.0f);
                    SweepHit stop;
                    float len = 15.0f;
                    if (sweepSphere(mMuzzle, 0.1f, mMuzzle + beamDir, &stop)) {
                        Mat transMat;
                        makeTranslation(transMat, stop.mPoint);
                        mSparks[i].setMatrix(transMat);
                        len = distanceBetween(mMuzzle, stop.mPoint);
                        if (sweepCritter(critter, 0.1f, mMuzzle, stop.mPoint, &stop, 0x10) && stop.mThing == player) {
                            SenderMessage knocked;
                            knocked.mType = 0x2A;
                            knocked.mFrom = critter;
                            player->handleMessage(&knocked);
                            HitMessage zap(critter, critter->getCenter(), 0.3f, 3, 0x40, 0);
                            player->handleMessage(&zap);
                        }
                    } else {
                        rate.mY = -rate.mY;
                        rate.mX = -rate.mX;
                        step.mY = -step.mY;
                        step.mX = -step.mX;
                    }
                    Quat rot = rotationFromDirection(beamDir, 0.0f);
                    Mat matrix;
                    PSMTX44Identity(matrix.mValues);
                    scaleColumns(matrix, Vec(1.0f, len, 1.0f));
                    Mat rotMat;
                    PSMTX44Identity(rotMat.mValues);
                    rot.toMatrix(rotMat);
                    PSMTX44Concat(matrix.mValues, rotMat.mValues, matrix.mValues);
                    matrix.setTranslation(mMuzzle);
                    EffectGraph* graph = mBeams[i].getEffectGraph();
                    if (graph) {
                        Node* node = graph->findNode("pCylinder");
                        TransformNode* transform = (TransformNode*)node->asTransformNode();
                        if (transform) {
                            transform->setLocalMatrix(matrix);
                        }
                    }
                }
                if (!mSound) {
                    return 3;
                }
                if (!mSound->isPlaying()) {
                    mSound->play();
                }
                if (mSound->is3D()) {
                    mSound->setPosition(critter->mPosition);
                    return 3;
                }
                return 3;
            }
            }
            return 3;
        }
    }
}

// A flying cop circling the player and shooting
class FlyingCopCircleTask : public AITask {
public:
    // 0x8001ABA8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mSpeed;
    /* 0x1C */ int mNextBarrel;
    /* 0x20 */ Vec mTarget;    // where it flies to
    /* 0x2C */ float mAngle;  // its angle around the player
    /* 0x30 */ float mRadius;
    /* 0x34 */ int mCircleDir;    // the direction it circles in
    /* 0x38 */ float mHeight;
    /* 0x3C */ float mSinceShot;  // time since the last shot
    /* 0x40 */ float mTime;
    /* 0x44 */ float mShotInterval;  // time between shots
    /* 0x48 */ float mDuration;  // how long it circles
};

// 0x80013480
static void startFlyingCopCircle(CritterAI* ai)
{
    // NON-MATCHING: 16 of 113 instructions differ (ours has 3 fewer), starting before the call to
    // randomInt.
    FlyingCopCircleTask* task = new FlyingCopCircleTask;
    task->mStep = 0;
    task->mNextBarrel = 1;
    task->mRadius = randomInt(7, 0xF);
    task->mCircleDir = randomInt(2) == 1;
    task->mAngle = randomInt(0, 0x168);
    task->mSinceShot = 0.0f;
    int level = g_pMissionTracker->mMission;
    float speed = 0.5f;
    if (level != 0) {
        speed = 0.7f;
        if (level != 1) {
            speed = 4.0f;
        }
    }
    task->mShotInterval = speed;
    task->mTime = 0.0f;
    task->mDuration = randomInt(4, 7);
    task->mHeight = randomInt(4, 0xD) / 5.0f + 2.5f;
    ai->mCritter->mAIState = 5;
    ai->mFloating = 1;
    ai->addTask(task);
}

// 0x80013644
int FlyingCopCircleTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes smaller; the original copies a struct
    // field by field where ours copies words; 209 of 540 instructions differ (ours has 8 fewer),
    // starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    float timeStep = ai->Task::mManager->mScaledFrameTime;
    mTime += timeStep;
    mSinceShot += timeStep;
    if (mTime > mDuration) {
        critter->playAnim(2, 2);
        return 1;
    }
    if (critter->mAIState == 8 || critter->mAIState == 9) {
        critter->playAnim(2, 2);
        critter->mAIState = 5;
        return 1;
    }
    Quat rot = critter->getRotation();
    switch (mStep) {
    case 0: {
        mTarget.set(cosf(mAngle * 0.017453292f), sinf(mAngle * 0.017453292f), 0.0f);
        scaleToLength(mTarget, mRadius);
        mAngle = (float)(mCircleDir ? critter->mSpecies->mTurnSpeed : -critter->mSpecies->mTurnSpeed) * g_sim->scheduler->mScaledFrameTime + mAngle;
        mTarget = player->mPosition + mTarget;
        mTarget.mZ += mHeight;
        if (mAngle >= 360.0f) {
            mAngle = 0.0f;
        } else {
            if (mAngle < 0.0f) {
                mAngle = 360.0f;
            }
        }
        mStep = 1;
        mSpeed = randomInt(2, 5) + critter->mSpecies->mWalkSpeed;
        return 3;
    }
    case 1: {
        Vec delta = player->mPosition - critter->mPosition;
        Vec pos = mTarget - critter->mPosition;
        if (!(pos.mX * delta.mY - pos.mY * delta.mX <= 0.0f)) {
            critter->playAnim(0x82, 2);
        } else {
            critter->playAnim(0x81, 2);
        }
        int done;
        rot = mAI->turnAtSpeed(critter->getRotation(), delta, &done);
    }
    case 2: {
        Vec delta = mTarget - critter->mPosition;
        float distSq = delta.lengthSquared();
        if (distSq < 0.8f) {
            mStep = 0;
            return 3;
        }
        scaleToLength(delta, mSpeed);
        ai->CritterController::mVelocity = delta;
        ai->moveCritter(g_sim->scheduler->mScaledFrameTime, rot, delta, 1, 0);
        break;
    }
    case 3:
        break;
    default:
        return 3;
    }
    if (mSinceShot > mShotInterval) {
        int level = g_pMissionTracker->mMission;
        if (level != 0) {
            if (level != 1) {
            mSpeed -= 0.2f;
            mSinceShot = -1.3f;
        } else {
            mSpeed -= 0.5f;
            mSinceShot = -0.7f;
        }
        } else {
            mSpeed -= 0.7f;
            mSinceShot = -1.0f;
        }
    }
    if (0.0f < mSinceShot) {
        Vec delta = player->mPosition - critter->mPosition;
        Vec away = delta;
        normalizeVec(away);
        Vec forward = critter->getRotation().getYAxis();
        if (dotProduct(away, forward) > 0.7) {
            SweepHit hit;
            bool clear = false;
            Vec to = critter->mPosition + delta;
            if (!sweepCritter(critter, 0.1f, critter->mPosition, to, &hit, 0x10) || hit.mThing == getPlayer()) {
                clear = true;
            }
            if (clear) {
                critter->mGuns[0]->toBarrelBone(mNextBarrel);
                if (++mNextBarrel > 4) {
                    mNextBarrel = 1;
                }
                if (critter->mGuns) {
                    CellPosition point = critter->mGuns[0]->mModel->getNodePosition("m_muzzle");
                    if (player) {
                        Vec toPlayer = player->mPosition - point.mPosition;
                        scaleToLength(toPlayer, critter->mGuns[0]->mType->mSpeed);
                        Gun* gun = critter->mGuns[0].get();
                        gun->mProjectileVelocity = Vec(toPlayer);
                        gun->fn_v03();
                        gun->fn_v05();
                    }
                }
            }
        }
    }
    return 3;
}

void startFireAhead(CritterAI* ai, Critter* target, int a);

// A flying cop: circles, fires its laser or waits, then flies back to the player
class FlyingCopTask : public AITask {
public:
    // 0x8001AA18: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mHeight;
    /* 0x1C */ int mState;
    /* 0x20 */ char unk20[0x4];
    /* 0x24 */ int mNextBarrel;
    /* 0x28 */ Vec mTarget;    // where it flies to
    /* 0x34 */ char unk34[0x4];
    /* 0x38 */ Stopwatch mSinceShot;
    /* 0x40 */ char unk40[0x8];  // the size is 0x48 (new in the original)
};

// 0x80013EB4
int FlyingCopTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 102 of 247 instructions differ (ours has 4 more), starting before the call
    // to randomInt.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 4;
    switch (mState) {
    case 0: {
        unsigned long roll = randomInt(3);
        if (roll < 2) {
            startFlyingCopCircle(ai);
        } else if (roll == 2) {
            makeLaser(ai, 0);
        } else {
            ai->wait(0x3C, 0);
        }
        return 0;
    }
    case 1: {
        ai->dropOthers();
        Critter* player = getPlayer();
        Vec delta = player->mPosition - mTarget;
        mTarget = player->mPosition + delta;
        mTarget.mZ = mHeight;
        SweepHit hit;
        if (sweepCritter(critter, 1.0f, critter->mPosition, mTarget, &hit, 0x10)) {
            mTarget = hit.mPoint;
            mTarget.mZ = mHeight;
        }
        ai->walkTo(critter->mSpecies->mRunSpeed, 0.5f, mTarget, 1);
        mSinceShot.reset();
        mState = 3;
        return 0;
    }
    case 2: {
        critter->mGuns[0]->toBarrelBone(mNextBarrel);
        if (++mNextBarrel > 4) {
            mNextBarrel = 1;
        }
        startFireAhead(ai, getPlayer(), 0);
        if (mSinceShot.elapsed() > (1.0f / getDifficultySpeed()) * 5.0f) {
            mSinceShot.reset();
            mState = 3;
            return 0;
        }
        Vec delta = mTarget - critter->mPosition;
        if (delta.lengthSquared() <= 1.5) {
            mState = 3;
            return 0;
        }
        scaleToLength(delta, critter->mSpecies->mRunSpeed);
        ai->CritterController::mVelocity = delta;
        float timeStep = g_sim->scheduler->mScaledFrameTime;
        ai->moveCritter(timeStep, critter->getRotation(), delta, 1, 0);
        break;
    }
    case 3:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mState = 0;
        return 0;
    }
    return 3;
}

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

// 0x80014280
// The flying cops' messages: when they die they explode and drop their pickups
static void flyingCopMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 68 of 308 instructions differ
    // (ours has 1 fewer), starting before the call to Critter::adjustDamage.
    Critter* critter = ai->mCritter;
    switch (msg[0]) {
    case 2:
        critter->mAIState = 8;
        break;
    case 3: {
        float damage = critter->adjustDamage(hit->mDamage, hit->mDamageType);
        critter->mAIState = 9;
        if (hit->mDamageType == 0x20 && 100.0f < damage) {
            damage = 20.0f;
        }
        if (1.0f > (float)critter->mHealth - damage) {
            critter->takeDamage((int)damage);
            if (ai->mFloating) {
                EffectHandle effect;
                Mat matrix;
                critter->getRotation().toTransform(critter->mPosition, matrix);
                char name[256];
                sprintf(name, "characters/%s/fx/fx_air_break", critter->mSpecies->mName);
                {
                    CellList cells(getThingCell(critter));
                    effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
                }
                critter->setGun(0, 0);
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
                critter->despawn(0);
            } else {
                ai->startBreakApart();
            }
        } else {
            critter->takeDamage((int)damage);
            critter->setKnockback(hit->mKnockback);
            if (hit->mDamageType == 0x20) {
                void startFlyingCopLand(CritterAI * ai);
                switch (critter->mAnim) {
                case 0x5B:
                case 0x6D:
                case 0x6E:
                case 0x6F:
                case 0x70:
                    break;
                default:
                    if (ai->mFloating) {
                        startFlyingCopLand(ai);
                        return;
                    }
                }
            }
            critter->mFlashTime = 0x14;
        }
        break;
    }
    }
}

// A flying cop landing: it drops down, fires its second gun into the air, then gets up
class FlyingCopLandTask : public AITask {
public:
    // 0x8001AC60: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mStartAnim;  // set, never read
    /* 0x1C */ EffectHandle mEffect;
    /* 0x28 */ int mShotsFired;
    /* 0x2C */ char unk2C[0x4];
    /* 0x30 */ Stopwatch mSinceShot;
    /* 0x38 */ Vec mVelocity;
};

// 0x80014750
int FlyingCopLandTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; the original copies a struct
    // field by field where ours copies words; 179 of 421 instructions differ (ours has 2 fewer),
    // starting before the call to MovementController::moveCritter.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mStep > 1) {
        mVelocity.mZ -= critter->Task::mManager->mScaledFrameTime * 50.0f;
        ai->CritterController::mVelocity = mVelocity;
        float timeStep = ai->Task::mManager->mScaledFrameTime;
        ai->moveCritter(timeStep, critter->getRotation(), Vec(0.0f, 0.0f, 0.0f), 1, 1);
    }
    switch (mStep) {
    case 0: {
        SweepHit hit;
        Vec to(critter->mPosition.mX, critter->mPosition.mY, critter->mPosition.mZ - 10.0f);
        if (sweepCritter(critter, 0.5f, critter->mPosition, to, &hit, 0x10) && critter->mPosition.mZ - hit.mPoint.mZ < 2.0f) {
            mStep = 2;
            return 0;
        }
        critter->playAnim(0x70, 4);
        mStep++;
        return 0;
    }
    case 1:
        if (mAI->isAnimDone()) {
            mStep = 2;
            critter->mFlashTime = 10;
        }
        break;
    case 2:
        critter->playAnim(0x5B, 2);
        mAI->mFloating = 0;
        mStep = 3;
        return 0;
    case 3: {
        critter->playAnim(0x6D, 4);
        mSinceShot.reset();
        Mat matrix;
        PSMTX44Identity(matrix.mValues);
        char name[256];
        sprintf(name, "characters/%s/fx/fx_cop_land", critter->mSpecies->mName);
        CellList cells(getThingCell(critter));
        mEffect.startNamedSim(name, &cells, 4, static_cast<EffectHost*>(critter), &matrix, -1);
        mStep++;
        return 0;
    }
    case 4:
        if (mAI->isAnimDone()) {
            mStep = 5;
            critter->mFlashTime = 10;
        }
        if (mShotsFired < 4 && OSGetTime() - mSinceShot.mStart > 0x2D) {
            Gun* gun = critter->mGuns[1].get();
            gun->toBarrelBone(mShotsFired % 2 + 1);
            CellPosition matrix = critter->mGuns[1]->mModel->getNodePosition("m_muzzle");
            float offsetX = randomInt(-8, 8) * 2;
            float offsetY = randomInt(-8, 8) * 2;
            Vec vel(0.0f, 0.0f, randomInt(8, 0x18));
            if (offsetX == 0.0f) {
                offsetX += mShotsFired + 2;
            }
            vel.mX = offsetX;
            if (offsetY == 0.0f) {
                offsetY += mShotsFired + 2;
            }
            vel.mY = offsetY;
            scaleToLength(vel, randomInt(0xF, 0x16));
            gun = critter->mGuns[1].get();
            gun->mProjectileVelocity = Vec(vel);
            critter->mGuns[1]->mLobbed = 1;
            gun = critter->mGuns[1].get();
            gun->fn_v03();
            gun->fn_v05();
            mSinceShot.reset();
            mShotsFired++;
        }
        break;
    case 5:
        critter->playAnim(0x6E, 2);
        mAI->waitRandom(0x3C, 0x78);
        mStep++;
        return 0;
    case 6:
        mAI->mFloating = 1;
        critter->playAnim(0x6F, 4);
        mAI->waitAnim();
        mStep++;
        return 0;
    case 7:
        mAI->dropOthers();
        critter->playAnim(0x32, 2);
        return 1;
    }
    return 3;
}

// Fires one of the character's guns ahead of it
class FireAheadTask : public AITask {
public:
    // 0x8001AD54: the implicit destructor
    FireAheadTask() : mTarget(0) {}
    virtual int step();

    /* 0x14 */ WeakRef<Thing> mTarget;
    /* 0x1C */ int mState;
    /* 0x20 */ int mGun;  // which gun
    /* 0x24 */ Vec mShotVelocity;  // the projectile's velocity
};

// 0x80014DE4
int FireAheadTask::step()
{
    // NON-MATCHING: 63 of 174 instructions differ (ours has 7 fewer), starting before the call to
    // CritterAI::windUpGun.
    Critter* critter = mAI->mCritter;
    if (mState == 0) {
        mState = 1;
    }
    if (mState == 1) {
        mAI->windUpGun(0);
        mState++;
        return 0;
    }
    if (mState == 2) {
        Gun* gun = critter->mGuns[mGun].get();
        if (gun) {
            CellPosition point = gun->mModel->getNodePosition("m_muzzle");
            Vec delta = critter->mPosition - point.mPosition;
            scaleToLength(delta, 0.1f);
            mShotVelocity = critter->getRotation().getYAxis();
            float velX = mShotVelocity.mX + delta.mX;
            mShotVelocity.mZ = -0.5f;
            mShotVelocity.mY += delta.mY;
            mShotVelocity.mX = velX;
            scaleToLength(mShotVelocity, critter->mGuns[mGun]->mType->mSpeed);
            critter->mGuns[mGun]->mProjectileVelocity = mShotVelocity;
            gun = critter->mGuns[mGun].get();
            gun->fn_v03();
            gun->fn_v05();
        }
    }
    return 1;
}

extern int g_akuPiranhaCount;  // Aku's piranhas
extern int g_babiesRegrouped;
TaskManager* getMainScheduler();  // the effects' timer manager

void startSwimBack(CritterAI* ai, Path* path);
void startSwimRandom(CritterAI* ai, Path* path);
void startPiranhaBite(CritterAI* ai);

// The Aku piranha: swims its path, bites, and splits into babies when it is hit
class AkuPiranhaTask : public AITask {
public:
    // 0x8001AEA4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Path* mPath;
    /* 0x20 */ int unk20;
    /* 0x24 */ char unk24[0xC];
    /* 0x30 */ SweepHit unk30;
    /* 0x7C */ char unk7C[0x4];  // the size is 0x80 (new in the original)
};

// 0x8001509C
static void makeAkuPiranha(CritterAI* ai, const char* arg)
{
    AkuPiranhaTask* const task = new AkuPiranhaTask;
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1000);
    task->mStep = 0;
    task->mPath = findPath(arg);
    task->unk20 = 0;
    ai->addTask(task);
}

// 0x80015168
int AkuPiranhaTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; 137 of 469 instructions differ
    // (ours has 9 fewer), starting before the call to startSwimBack.
    int count = g_akuPiranhaCount;
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mInvulnerable = 0;
    if (count < 1) {
        critter->despawn(0);
        return 1;
    }
    if (critter->mHealth != (critter->mHealth / 10000) * 10000 && mStep < 0x14) {
        if (count < 2) {
            critter->despawn(0);
            return 1;
        }
        mStep = 0x14;
    }
    switch (mStep) {
    case 0:
        startSwimBack(ai, mPath);
        mStep++;
        return 2;
    case 1:
        startPiranhaBite(ai);
        mStep++;
        return 2;
    case 2:
        startSwimRandom(ai, mPath);
        mStep++;
        return 2;
    case 3:
        if (20.0f < distanceBetween(critter->mPosition, getPlayer()->mPosition)) {
            return 3;
        }
        mStep = 4;
    case 4:
        ai->dropOthers();
        startPiranhaBite(ai);
        mStep++;
        return 2;
    case 5:
        startSwimBack(ai, mPath);
        mStep++;
        return 2;
    case 6: {
        Vec local = critter->worldToLocal(getPlayer()->mPosition);
        if (local.mY > 0.0f) {
            float speed = critter->mSpecies->mRunSpeed;
            float swimSpeed = speed / g_akuPiranhaCount + 20.0f;
            ai->runAtPlayer(0x3C, 0x84, 0.0f, 1, swimSpeed > speed ? speed : swimSpeed);
        } else {
            float speed = critter->mSpecies->mRunSpeed;
            float swimSpeed = speed / g_akuPiranhaCount + 20.0f;
            ai->runAtPlayer(0x3C, 0x84, 0.0f, -1, swimSpeed > speed ? speed : swimSpeed);
        }
        mStep = 2;
        return 0;
    }
    case 0x14: {
        Vec pos(critter->mPosition.mX, critter->mPosition.mY, critter->mSpecies->mAnchorZ * critter->mSpecies->mDefaultScale + critter->mPosition.mZ);
        Mat matrix;
        makeTranslation(matrix, pos);
        EffectHandle effect;
        {
            CellList cells(getThingCell(critter));
            effect.startNamed("characters/aku_piranha/fx/fx_piranha_big_smoke", &cells, 3, 0, &matrix, getMainScheduler(), 5);
        }
        ai->wait(3, 0);
        mStep++;
        return 0;
    }
    case 0x15: {
        Vec pos = critter->mPosition;
        Quat rot = critter->getRotation();
        float speed = fastRsqrt(rot.lengthSquared());
        if (rot.mW < 0.0f) {
            speed = -speed;
        }
        rot.set(rot.mX * speed, rot.mY * speed, rot.mZ * speed, rot.mW * speed);
        float step = 6.2831855f / g_akuPiranhaCount;
        g_babiesRegrouped = 0;
        for (int i = 0; i < g_akuPiranhaCount;) {
            i++;
            CritterDesc desc;
            desc.mSpecies = loadSpecies("aku_piranha");
            desc.mName = "aku_piranha_baby bosspath";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.mNoEffects = 0;
            float angle = i * step * 0.5f;
            Quat spin(0.0f, 0.0f, sinf(angle), cosf(angle));
            Vec off;
            spin.rotate(Vec(0.0f, 2.0f, 0.0f), off);
            desc.mRotation = spin;
            desc.mPosition.set(pos.mX + off.mX, pos.mY + off.mY, pos.mZ);
            desc.mCell = critter->mZone;
            Critter* made = desc.make(0);
            made->setScale(0.2f);
            made->setHealth(0x14);
            made->mLeashDistance = 200.0f;
            made->mInvulnerable = 0;
        }
        critter->despawn(1);
        mStep++;
        return 3;
    }
    default:
        return 3;
    }
    mStep++;
    return 2;
}

extern int g_babiesRegrouping;
extern int lbl_803BE348;

// Swims to a point
class SwimToTask : public AITask {
public:
    // 0x8001AED4: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ Vec mTarget;    // where to
    /* 0x20 */ float mSpeed;
    /* 0x24 */ float mCloseEnough;  // how close is close enough (squared)
    /* 0x28 */ int unk28;
    /* 0x2C */ int mPrevAnim;  // the animation it was playing
};

// 0x800158BC
int SwimToTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Species* species = critter->mSpecies;
    Vec pos = mTarget - critter->mPosition;
    pos[2] = 0.0f;
    float distSq = pos.lengthSquared();
    if (distSq > mCloseEnough) {
        float rate = species->mTurnSpeed;
        float turnRate = 180.0f / (distanceBetween(critter->mPosition, mTarget) / mSpeed);
        // NON-MATCHING: the original's clamp is the bso form (cror eq, lt), which every written-out
        // and inline form here turns into fsel
        if (rate < turnRate) {
            turnRate = rate;
        }
        int done;
        Quat rot = turnTowards(turnRate, critter->getRotation(), pos, &done);
        if (done) {
            return 1;
        }
        Vec forward = critter->localToWorld(Vec(0.0f, mSpeed, 0.0f)) - critter->mPosition;
        ai->moveWithGravity(rot, forward, 1, 0);
        if (unk28) {
            Vec delta = mTarget - critter->mPosition;
            delta[2] = 0.0f;
            float toTargetSq = delta.lengthSquared();
            if (toTargetSq >= distSq && ++lbl_803BE348 > 5) {
                return 4;
            }
        }
        return 3;
    }
    return 4;
}

// Circles a point
class CirclePointTask : public AITask {
public:
    // 0x8001AFEC: the implicit destructor
    virtual int step();

    /* 0x14 */ float mRadius;
    /* 0x18 */ float mAngle;
    /* 0x1C */ Vec mCenter;
    /* 0x28 */ int unk28;
};

static inline double wrapAngleD(double value, double low, double high)  // wraps an angle
{
    double wrapped = fmod(value - low, high - low);
    if (wrapped < 0.0) {
        wrapped += high - low;
    }
    return wrapped + low;
}

// 0x80015B20
int CirclePointTask::step()
{
    // NON-MATCHING: register allocation differs near the call to turnTowards.
    Critter* critter = mAI->mCritter;
    Vec off = critter->mPosition - mCenter;
    float angle = atan2f(off.mY, off.mX);
    mAngle = wrapAngleD(angle + 0.05, -3.141592653589793, 3.141592653589793);
    Vec dir(cosf(mAngle), sinf(mAngle), 0.0f);
    scaleToLength(dir, mRadius);
    dir += mCenter;
    Vec pos = dir - critter->mPosition;
    pos.mZ = 0.0f;
    scaleToLength(pos, critter->mSpecies->mRunSpeed / 60.0f);
    int done;
    Quat rot = turnTowards(360.0f, critter->getRotation(), pos, &done);
    critter->moveTo(g_sim->scheduler->mScaledFrameTime, critter->mPosition + pos, rot);
    return 3;
}

void startBabiesRegroup(CritterAI* ai, Path* path);

// A piranha baby swimming its path, until there are few enough of them
class PiranhaBabyTask : public AITask {
public:
    // 0x8001B0C8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ int mTargetPoint;  // the point it swims to
    /* 0x20 */ Stopwatch mSinceStart;
    /* 0x28 */ Path* mPath;
    /* 0x2C */ char unk2C[0xC];
    /* 0x38 */ int mStartCount;
};

// 0x80015DAC
int PiranhaBabyTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (g_akuPiranhaCount < 2) {
        ai->dropOthers();
        makeAkuPiranha(ai, "bosspath");
        return 1;
    }
    if (mStartCount - 3 >= g_akuPiranhaCount || 10.0f < mSinceStart.elapsed() || g_babiesRegrouping) {
        g_babiesRegrouping = 1;
        critter->mInvulnerable = 1;
        ai->dropOthers();
        startBabiesRegroup(ai, mPath);
        return 1;
    }
    switch (mStep) {
    case 0: {
        mTargetPoint = randomInt(mPath->getPointCount());
        const CellPosition& point = mPath->getPathPoint(mTargetPoint);
        float scale = critter->mSpecies->mRunSpeed;
        ai->runTo(scale + scale, 3.0f, point.mPosition, 1);
        mStep++;
        return 0;
    }
    case 1:
        startPiranhaBite(ai);
        mStep++;
        return 2;
    case 2:
        startSwimRandom(ai, mPath);
        mStep++;
        return 2;
    case 3:
        if (distanceBetween(critter->mPosition, getPlayer()->mPosition) <= 7.0f) {
            mStep = 4;
        } else {
            return 3;
        }
    case 4:
        ai->dropOthers();
        startPiranhaBite(ai);
        mStep++;
        return 2;
    case 5: {
        Vec local = critter->worldToLocal(getPlayer()->mPosition);
        if (local.mY > 0.0f) {
            ai->runAtPlayer(0x3C, 0x2A, 0.0f, 1, 0.0f);
        } else {
            ai->runAtPlayer(0x3C, 0x2A, 0.0f, -1, 0.0f);
        }
        mStep++;
        return 0;
    }
    case 6:
        mStep = 1;
        return 0;
    default:
        return 3;
    }
    mStep++;
    return 0;
}

// Swims back to the start of its path, then becomes the piranha again
class SwimBackTask : public AITask {
public:
    // 0x8001B1A0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ int mFacing;  // facing the point
    /* 0x20 */ Path* mPath;
};

// 0x80016074
int SwimBackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (distanceBetween(mPath->getPathPoint(0).mPosition, critter->mPosition) > 15.0f) {
        ai->dropOthers();
        Quat rot = turnTowards(270.0f, critter->getRotation(), mPath->getPathPoint(0).mPosition - critter->mPosition, &mFacing);
        Vec vel = critter->localToWorld(Vec(0.0f, critter->mSpecies->mWalkSpeed, 0.0f)) - critter->mPosition;
        ai->moveWithGravity(rot, vel, 1, 0);
        if (!mFacing) {
            return 3;
        }
    } else {
        if (mFacing) {
            return 3;
        }
    }
    makeAkuPiranha(ai, "bosspath");
    return 1;
}

// Swims to a random point of its path
class SwimRandomTask : public AITask {
public:
    // 0x8001B240: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x8];
    /* 0x20 */ int mPoint;
    /* 0x24 */ Path* mPath;
};

// 0x80016294
int SwimRandomTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->playAnimAndWait(2);
        mStep++;
        return 3;
    case 1: {
        mPoint = randomInt(mPath->getPointCount());
        const CellPosition& point = mPath->getPathPoint(mPoint);
        float radius = 3.0f;
        float scale = critter->mSpecies->mWalkSpeed;
        SwimToTask* task = new SwimToTask;
        task->mTarget = point.mPosition;
        task->mSpeed = scale;
        task->mCloseEnough = radius;
        task->unk28 = 1;
        ai->addTask(task);
        return 0;
    }
    }
    return 3;
}

// A piranha's bite: knocks the player back when it touches it
class PiranhaBiteTask : public AITask {
public:
    // 0x8001B2DC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
};

// 0x800163D0
int PiranhaBiteTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 145 of 282 instructions differ (ours has 8 more),
    // starting before the call to getSpeciesDamage.
    Critter* critter = mAI->mCritter;
    Critter* player = getPlayer();
    float dist = distanceBetween(critter->mPosition, player->mPosition);
    if (dist < critter->getRadius() + getPlayer()->getRadius() + 1.0f) {
        player = getPlayer();
        if (player->mAnim != 99 && player->mAnim != 0x57 && !player->mInvulnerable) {
            int damage = getSpeciesDamage(critter->mSpecies);
            Vec local = critter->worldToLocal(getPlayer()->mPosition);
            local.mY = absValue(local.mX) * 0.5f;
            local[2] = 0.0f;
            scaleToLength(local, 16.0f);
            if (critter->mHealth < 1000) {
                scaleToLength(local, 12.0f);
            }
            local = critter->localToWorld(local) - critter->mPosition;
            local = local + Vec(0.0f, 0.0f, fastSqrt(800.0f));
            SenderMessage knocked;
            knocked.mType = 0x2A;
            knocked.mFrom = critter;
            getPlayer()->handleMessage(&knocked);
            getPlayer()->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.8f, damage, -1, 0)));
            getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, local, 0)));
        }
    }
    return 3;
}

// The piranha babies coming together again
class BabiesRegroupTask : public AITask {
public:
    // 0x8001B36C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x8];
    /* 0x20 */ int mBabyCount;  // set, never read
    /* 0x24 */ int unk24;
    /* 0x28 */ Path* mPath;
    /* 0x2C */ char unk2C[0x4];
    /* 0x30 */ Stopwatch mSinceStart;
};

// 0x80016818
int BabiesRegroupTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->facePoint(Vec(mPath->getPathPoint(0).mPosition));
        mStep++;
        return 0;
    case 1: {
        ai->dropOthers();
        Vec to = mPath->getPathPoint(0).mPosition;
        to[2] = critter->mPosition.mZ;
        ai->flyTo(critter->mSpecies->mWalkSpeed, 40.0f, to, 0);
        mStep++;
        return 0;
    }
    case 2:
        critter->playAnim(0x58, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 3:
        if (g_babiesRegrouped) {
            g_babiesRegrouped++;
            critter->despawn(1);
            return 1;
        }
        g_babiesRegrouped = 1;
        critter->mInvulnerable = 1;
        mStep++;
    case 4: {
        critter->playAnim(2, 2);
        critter->setScale(g_babiesRegrouped * critter->mSpecies->mDefaultScale / 9.0f);
        Vec at(mPath->getPathPoint(0).mPosition);
        at[2] += 1.0f;
        critter->moveToBone(0.0f, at, 0, at, critter->getRotation());
        ai->fall(critter->getRotation());
        if (g_babiesRegrouped != g_akuPiranhaCount) {
            return 3;
        }
        critter->setHealth(g_babiesRegrouped * 10000);
        makeAkuPiranha(ai, "bosspath");
        mStep++;
        return 0;
    }
    case 5:
        return 1;
    case 50:
        return 3;
    default:
        return 3;
    }
    mStep++;
    return 0;
}

void startPiranhaBabyBreakup(CritterAI* ai);

// A piranha baby, hit
class PiranhaBabyHitTask : public AITask {
public:
    // 0x8001B4C0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
};

// 0x80016B04
int PiranhaBabyHitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        if (critter->mHealth == 0) {
            startPiranhaBabyBreakup(ai);
            g_akuPiranhaCount--;
            return 1;
        }
        if (critter->mHealth > 1000) {
            ai->dropOthers();
            makeAkuPiranha(ai, "bosspath");
            critter->mInvulnerable = 1;
            return 1;
        }
        mStep = 1;
    case 1:
        mStep = 2;
    case 2:
        mAI->waitAnim();
        mStep++;
        return 0;
    case 3:
        critter->mInvulnerable = 0;
        return 1;
    }
    return 1;
}

// A piranha baby breaking up (like jackmain/aimonsters.cpp's bat robot boss)
class PiranhaBabyBreakupTask : public AITask {
public:
    // 0x8001B550: the implicit destructor
    virtual int step();

    /* 0x014 */ int mStep;
    /* 0x018 */ Mat unk18[4];  // an array of four (an empty counted loop in the constructor)
    /* 0x118 */ char unk118[0x138];
    /* 0x250 */ int mFramesLeft;
    /* 0x254 */ EffectHandle mEffect;
    /* 0x260 */ float mFadeStep;
    /* 0x264 */ int mPhase;
};

// 0x80016BF4
void startPiranhaBabyBreakup(CritterAI* ai)
{
    PiranhaBabyBreakupTask* task = new PiranhaBabyBreakupTask;
    task->mFadeStep = ai->mCritter->mOpacity / 60.0f * 0.75f;
    task->mPhase = 0;
    task->mFramesLeft = 1;
    ai->addTask(task);
}

// Plays the character's explosion (or break) effect where it is
static inline void playExplosionEffect(EffectHandle& effect, Critter* critter, const char* fmt)
{
    Vec pos = critter->mPosition;
    char name[256];
    sprintf(name, fmt, critter->mSpecies->mName);
    Mat matrix;
    if (findNodeResource(name, 0)) {
        pos.mZ = pos.mZ - (critter->getRadius() * critter->mSpecies->mCollisionAspectRatio);
        critter->getRotation().toTransform(pos, matrix);
        CellList cells(getThingCell(critter));
        effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
    } else {
        critter->getRotation().toTransform(pos, matrix);
        CellList cells(getThingCell(critter));
        effect.startNamedSim("fx/fx_explode1", &cells, 0, 0, &matrix, -1);
    }
}

// 0x80016C98
int PiranhaBabyBreakupTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 96 of 190 instructions differ
    // (ours has 2 fewer), starting before the call to sprintf.
    Critter* critter = mAI->mCritter;
    if (mPhase == 0) {
        playExplosionEffect(mEffect, critter, "characters/%s/fx/fx_break");
        critter->setGun(0, 0);
        mPhase++;
    }
    if (--mFramesLeft < 1) {
        critter->despawn(1);
    }
    return 3;
}

extern Vec4 g_whiteF;
extern Vec4 g_blackF;

// The rez/derez effect's material (nothing in the game uses it; a copy of the inline in jackmain/aimonsters.cpp): a material description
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

// 0x80016F90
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

// Hurts the player when it touches it (Aku's legs)
class TouchHurtTask : public AITask {
public:
    // 0x8001B5A0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ int unk1C;  // set to 3, never read
};

// 0x80017144
int TouchHurtTask::step()
{
    Critter* critter = mAI->mCritter;
    float dist = distanceBetween(critter->mPosition, getPlayer()->mPosition);
    float radius = critter->getRadius();
    if (dist < radius + getPlayer()->getRadius() + 2.0f) {
        Critter* critter2 = getPlayer();
        if (critter2->mAnim != 99 && critter2->mAnim != 0x57 && !critter2->mInvulnerable) {
            int damage = getSpeciesDamage(critter->mSpecies);
            getPlayer()->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.8f, damage, -1, 0)));
        }
    }
    return 3;
}

void startFireAfterAnim(CritterAI* ai, const Vec& at, int anim, int mode, int a);
void startFireballAfterAnim(CritterAI* ai, const Vec& at, int anim, int mode, int a);
void fireAheadPoint(CritterAI* ai, const Vec& at, int anim, int mode, int a, float t);
extern int lbl_803BE34C;

// Aku's legs: turns to face the player, then stomps, kicks or throws
class AkuLegsStompTask : public AITask {
public:
    // 0x8001B638: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ int mTurnAnim;  // the turning animation
    /* 0x20 */ char unk20[0xC];
    /* 0x2C */ float mDistance;
};

// 0x80017300
int AkuLegsStompTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mInvulnerable = 1;
    switch (mStep) {
    case 0:
        ai->mFloating = 1;
        ai->playIdleAndWait();
        mStep++;
        return 0;
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2: {
        Vec local = critter->worldToLocal(getPlayer()->mPosition);
        if (local.mX < -1.0f) {
            mTurnAnim = 0x81;
            critter->playAnim(0x34, 2);
        } else if (local.mX > 1.0f) {
            mTurnAnim = 0x82;
            critter->playAnim(0x35, 2);
        } else {
            mTurnAnim = 0x7C;
            critter->playAnim(2, 2);
        }
        mStep = 4;
        return 3;
    }
    case 4:
        if (5 >= lbl_803BE34C) {
            Vec local = critter->worldToLocal(getPlayer()->mPosition);
            local.mX = 0.0f;
            startFireAfterAnim(ai, local, mTurnAnim, 4, 1);
            lbl_803BE34C++;
            mStep = 2;
            return 0;
        }
        if (randomInt(10) < 3) {
            Vec local = critter->worldToLocal(getPlayer()->mPosition);
            local.mX = 0.0f;
            startFireballAfterAnim(ai, local, 0x7D, 4, 0);
        } else if (randomInt(10) <= 4 && lbl_803BE34C != 6) {
            Vec local = critter->worldToLocal(getPlayer()->mPosition);
            local.mX = 0.0f;
            startFireAfterAnim(ai, local, mTurnAnim, 4, 1);
            lbl_803BE34C = 0;
        } else {
            ai->dropOthers();
            Vec local = critter->worldToLocal(getPlayer()->mPosition);
            local.mX = 0.0f;
            fireAheadPoint(ai, local, mTurnAnim, 4, 2, mDistance);
            lbl_803BE34C = 10;
            mStep = 1;
            return 0;
        }
        mStep = 2;
        return 0;
    }
    return 3;
}

// Fires one of its guns at the player after an animation
class FireAfterAnimTask : public AITask {
public:
    // 0x8001B6F4: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mAim;  // where to aim
    /* 0x20 */ int mState;
    /* 0x24 */ int mGun;  // which gun
    /* 0x28 */ int mAnim;
    /* 0x2C */ int mMode;
    /* 0x30 */ Vec mShotVelocity;  // the projectile's velocity
};

// Aims a gun at the player
static inline void aimGun(Critter* critter, const int& i, Vec& dir)
{
    CellPosition point = critter->mGuns[i]->mModel->getNodePosition("m_muzzle");
    Vec muzzlePos = point.mPosition;
    muzzlePos.mZ = 0.0f;
    Vec pos = getPlayer()->mPosition;
    pos.mZ = 0.0f;
    Vec aim(0.0f, distanceBetween(muzzlePos, pos), getPlayer()->mPosition.mZ - point.mPosition.mZ);  // unused: only its stores are left
    dir = getPlayer()->mPosition - point.mPosition;
    scaleToLength(dir, critter->mGuns[i]->mType->mSpeed);
}

static inline void fireGun(Critter* critter, const int& i, Vec dir)  // fires it
{
    critter->mGuns[i]->mProjectileVelocity = dir;
    Gun* gun = critter->mGuns[i].get();
    gun->fn_v03();
    gun->fn_v05();
}

// 0x8001761C
int FireAfterAnimTask::step()
{
    // NON-MATCHING: 94 of 183 instructions differ (ours has 2 fewer), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mState == 0) {
        critter->playAnim(mAnim, mMode);
        mState++;
    }
    if (mState == 1) {
        if (mGun == 0) {
            ai->wait(0x50, 0);
        } else if (mGun == 1) {
            ai->wait(0x1C, 0);
        } else {
            ai->wait(0x1C, 0);
        }
        mState++;
        return 0;
    }
    if (mState == 2 && critter->mGuns[mGun].get()) {
        aimGun(critter, mGun, mShotVelocity);
        fireGun(critter, mGun, mShotVelocity);
    }
    ai->wait(0xF, 0);
    return 1;
}

// The same, with a fireball
class FireballAfterAnimTask : public AITask {
public:
    // 0x8001B7BC: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mAim;  // where to aim
    /* 0x20 */ int mState;
    /* 0x24 */ int mGun;  // which gun
    /* 0x28 */ int mAnim;
    /* 0x2C */ int mMode;
    /* 0x30 */ Vec mShotVelocity;  // the projectile's velocity
};

// 0x800178F8
int FireballAfterAnimTask::step()
{
    // NON-MATCHING: 100 of 190 instructions differ (ours has 7 fewer), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mState == 0) {
        critter->playAnim(mAnim, mMode);
        mState++;
    }
    if (mState == 1) {
        if (mGun == 0) {
            ai->wait(0x50, 0);
        } else {
            ai->wait(0x1C, 0);
        }
        mState++;
        return 0;
    }
    if (mState == 2 && critter->mGuns[mGun].get()) {
        aimGun(critter, mGun, mShotVelocity);
        critter->mGuns[mGun]->mFires = "fireball";
        fireGun(critter, mGun, mShotVelocity);
    }
    ai->wait(0x1E, 0);
    return 1;
}

// Turns, then fires a gun at a point ahead of it
class FireAheadPointTask : public AITask {
public:
    // 0x8001B884: the implicit destructor
    virtual int step();

    /* 0x14 */ Vec mAim;  // where to aim
    /* 0x20 */ int mState;
    /* 0x24 */ int mGun;  // which gun
    /* 0x28 */ int mAnim;
    /* 0x2C */ int mMode;
    /* 0x30 */ Vec mShotVelocity;  // the projectile's velocity
    /* 0x3C */ float mDistance;
};

// 0x80017BF0
int FireAheadPointTask::step()
{
    // NON-MATCHING: the original calls CritterAI::wait where ours inlines it; the
    // original's stack frame is 0x10 bytes larger; an if/else is laid out the other way round; 128
    // of 191 instructions differ (ours has 3 fewer), starting before the call to
    // CritterAI::facePlayerAhead.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mState == 0) {
        ai->facePlayerAhead(critter->mSpecies->mTurnSpeed, 3.0f, 1);
    } else if (mState == 1) {
        critter->playAnim(mAnim, mMode);
        if (mGun != 0) {
            if (mGun == 1) {
            ai->wait(0x1C, 0);
        } else {
            ai->wait(0x1C, 0);
        }
        } else {
            ai->wait(0x50, 0);
        }
    } else {
        if (mState == 2 && critter->mGuns[mGun].get()) {
            CellPosition point = critter->mGuns[mGun]->mModel->getNodePosition("m_muzzle");
            Vec muzzlePos = point.mPosition;  // unused: only its stores are left
            muzzlePos.mZ = 0.0f;
            Vec pos = getPlayer()->mPosition;  // unused
            pos.mZ = 0.0f;
            Vec to = critter->localToWorld(Vec(0.0f, mDistance, getPlayer()->mPosition.mZ - point.mPosition.mZ - 1.0f));
            mShotVelocity = to - critter->mPosition;
            scaleToLength(mShotVelocity, critter->mGuns[mGun]->mType->mSpeed);
            fireGun(critter, mGun, mShotVelocity);
        }
        ai->wait(0x14, 0);
        return 1;
    }
    mState++;
    return 0;
}

// Aku, hit
class AkuHitTask : public AITask {
public:
    // 0x8001BA10: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
};

// 0x80017EEC
int AkuHitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        critter->takeDamage((int)critter->mHonor);
        if (!critter->mHealth) {
            critter->despawn(0);
            return 1;
        }
        mStep++;
    case 1:
        critter->playAnim(0x71, 4);
        mStep++;
    case 2:
        ai->waitAnim();
        mStep++;
        return 0;
    case 3:
        critter->mInvulnerable = 1;
        return 1;
    }
    return 1;
}

extern int g_starsHitAku;
extern int g_arrowsHitAku;
extern int lbl_803BE358;
extern int lbl_803BE35C;
extern int g_akuLastAttack;
extern int lbl_803BE364;
void startAkuAttackChoice(CritterAI* ai);
void startThrowStars(CritterAI* ai);
void startDoubleShot(CritterAI* ai);
void startAkuTeleport(float t, CritterAI* ai);
void startAkuToPuddle(CritterAI* ai);
void startFireModeGun(CritterAI* ai, int anim, int mode);

// Aku: alternates his attacks with turning to the player
class AkuTask : public AITask {
public:
    // 0x8001BC90: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x10];  // the size is 0x28 (new in the original)
};

// 0x80017FE8
int AkuTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mInvulnerable = 1;
    switch (mStep) {
    case 0:
        startAkuTeleport(15.0f, ai);
        mStep++;
        return 2;
    case 1:
        lbl_803BE364 = 0;
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mStep++;
        return 2;
    case 2:
        if (lbl_803BE358) {
            lbl_803BE358 = 0;
            critter->playAnim(0x9C, 4);
            ai->waitAnim();
            mStep++;
            return 0;
        }
        mStep = 3;
    case 3:
        ai->playIdleAndWait();
        mStep++;
        return 0;
    case 4: {
        float time = ai->Task::mManager->mScaledFrameTime;
        ai->waitRandom((int)(time * 30.0f), (int)(time * 60.0f));
        mStep++;
        return 0;
    }
    case 5:
        startAkuAttackChoice(ai);
        mStep++;
        return 0;
    case 6:
        lbl_803BE364 = 0;
        lbl_803BE35C += randomInt(1, 3);
        mStep = 1;
        return 3;
    case 7:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mStep++;
        return 2;
    case 8:
    case 100:
        startAkuToPuddle(ai);
        mStep++;
        return 1;
    }
    return 3;
}

// Aku's attack choice: flame wave, stomp, fireballs, or the puddle
class AkuAttackChoiceTask : public AITask {
public:
    // 0x8001BD34: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Vec mWaveStart;  // where the wave starts
};

// 0x800181FC
int AkuAttackChoiceTask::step()
{
    // NON-MATCHING: the shared `return 1` block is the early exit's; in the original it is case
    // 0x19's, after its call (a goto there splits case 11's cross-jumped tail)
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (3 < lbl_803BE35C) {
        return 1;
    }
    lbl_803BE364 = 1;
    switch (mStep) {
    case 0:
        if (!(critter->mOpacity < 1.0f)) {
            if (g_starsHitAku + g_arrowsHitAku >= 3) {
                mStep = 0x32;
            } else {
                int roll = randomInt(1, 5) * 10;
                mStep = roll;
                if (roll == g_akuLastAttack) {
                    if (roll != 10) {
                        mStep = roll - 10;
                    } else {
                        mStep = randomInt(2, 5) * 10;
                    }
                }
            }
            g_akuLastAttack = mStep;
            return 3;
        }
        return 1;
    case 10:
        critter->playAnim(0x85, 4);
        mStep++;
    case 11: {
        mWaveStart = critter->mPosition;
        mWaveStart.mZ = critter->mSpecies->mAnchorZ * critter->mSpecies->mDefaultScale + mWaveStart.mZ;
        CellId id = getThingCell(critter);
        CellPosition at(mWaveStart, id.mIndex);
        DamageZone::make("characters/aku_legs/fx/fx_flame_wave", &at, critter, 1, g_identity, 1.0f, 30.0f, 0.6f, 2.0f)->activate();
        ai->waitAnim();
        return 1;
    }
    case 0x14:
        critter->mGuns[1]->toBarrelBone(1);
        mStep++;
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
        startFireModeGun(ai, 0x86, 3);
        mStep++;
        return 3;
    case 0x1E:
        critter->playAnim(0x87, 4);
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
        startThrowStars(ai);
        mStep++;
        return 2;
    case 0x19:
    case 0x26:
        ai->waitAnim();
        return 1;
    case 0x28:
        if (randomInt(0, 2)) {
            mStep = 0;
            return 3;
        }
        critter->mGuns[0]->toBarrelBone(2);
        startFireModeGun(ai, 0x88, 2);
        return 1;
    case 0x32:
        critter->mGuns[3]->toBarrelBone(2);
        critter->mGuns[4]->toBarrelBone(2);
        startDoubleShot(ai);
        return 1;
    }
    return 3;
}

// What a gun fires (game/guntypes.cpp)
GunType* findGunType(const char* name);
static inline void setUpShot(ProjectileDesc& desc, const GunType* gunType, Critter* critter)
{
    const int* words = (const int*)gunType;
    desc.mEffect = (const char*)words[3];
    desc.mWallBlast = (const char*)words[4];
    desc.mFloorBlast = (const char*)words[5];
    desc.mTargetHitEffect = (const char*)words[6];
    desc.mKnockDown = words[0x14];
    desc.mTellsPlayer = words[0x15];
    if (words[0x11] > 0) {
        desc.mDamage = words[0x11];
    } else {
        desc.mDamage = getSpeciesDamage(critter->mSpecies);
    }
    desc.mForce = ((const float*)words)[0x10];
}

static inline void startShotEffect(Projectile* proj, const GunType* gunType)
{
    const float* floats = (const float*)gunType;
    if (!proj) {
        return;
    }
    if (floats[0xC] != 0.0f) {
        proj->launch(((const char* const*)gunType)[3], 1, (int)(floats[0xE] / floats[0xC] * 60.0f));
    } else {
        proj->launch((*(((const char* const*)gunType) + 3)), 1, (int)(60.0f * floats[0xE]));
    }
}

// Throws stars at the player
class ThrowStarsTask : public AITask {
public:
    // 0x8001BDC4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ CellPosition mFrom;  // where they come from, and its cell
};

// 0x800184F8
int ThrowStarsTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        mStep = 1;
        ai->waitRandom(1, 0x5A);
        return 0;
    case 1: {
        Critter* critter2 = getPlayer();
        Vec local = critter2->worldToLocal(critter2->mPosition);
        local.mX += randomFloat(-2.0f, 2.0f);
        local.mY += randomFloat(3.0f, 6.0f);
        local[2] += randomFloat(0.5f, 3.0f);
        mFrom.mPosition = critter->localToWorld(local);
        mFrom.mCell = getThingCell(critter).mIndex;
        {
            std::auto_ptr<AttachedEffect> effect(new AttachedEffect);
            effect->placeInWorld(*(const char**)((const char*)findGunType("stars") + 0x24), &mFrom, 5);
        }
        ai->wait(critter->mSpecies->mChargeLengths[2], 0);
        mStep++;
        return 0;
    }
    case 2: {
        GunType* type = findGunType("stars");
        ProjectileDesc desc;
        setUpShot(desc, type, critter);
        Vec vel = getPlayer()->mPosition - mFrom.mPosition;
        scaleToLength(vel, type->mSpeed);
        Vec world(0.0f, 0.0f, 0.0f);
        startShotEffect(fireProjectile(&desc, critter, &mFrom, &vel, &world, 0, ((const float*)type)[0xF]), type);
        return 1;
    }
    }
    return 3;
}

// Fires two shots from one of the guns, slightly apart
class DoubleShotTask : public AITask {
public:
    // 0x8001BE74: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ CellPosition unk18;
    /* 0x28 */ int mGun;  // which gun
};

// 0x800188C4
int DoubleShotTask::step()
{
    // NON-MATCHING: 72 of 330 instructions differ (ours has 2 more), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        critter->playAnim(0x89, 4);
        mStep++;
        ai->wait(critter->mSpecies->mChargeLengths[4], 0);
        return 3;
    case 1: {
        if (!(!g_arrowsHitAku || (g_starsHitAku <= g_arrowsHitAku && g_starsHitAku))) {
            mGun = 4;
        } else {
            mGun = 3;
        }
        CellPosition point = critter->mGuns[mGun]->mModel->getNodePosition("m_muzzle");
        Vec toPlayer = getPlayer()->mPosition - point.mPosition;
        scaleToLength(toPlayer, critter->mGuns[mGun]->mType->mSpeed);
        fireGun(critter, mGun, toPlayer);
        if (g_starsHitAku > g_arrowsHitAku) {
            mGun = 3;
        } else {
            mGun = 4;
        }
        GunType* gunType = critter->mGuns[mGun]->mType;
        ProjectileDesc desc;
        setUpShot(desc, gunType, critter);
        toPlayer.mZ = toPlayer.mZ - 0.1;
        toPlayer.mX += 1.0f;
        scaleToLength(toPlayer, gunType->mSpeed);
        Vec zero(0.0f, 0.0f, 0.0f);
        startShotEffect(fireProjectile(&desc, critter, &point, &toPlayer, &zero, 0, ((const float*)gunType)[0xF]), gunType);
        toPlayer.mX -= 2.0f;
        scaleToLength(toPlayer, gunType->mSpeed);
        zero.set(0.0f, 0.0f, 0.0f);
        startShotEffect(fireProjectile(&desc, critter, &point, &toPlayer, &zero, 0, ((const float*)gunType)[0xF]), gunType);
        g_starsHitAku = 0;
        g_arrowsHitAku = 0;
        ai->waitAnim();
        mStep++;
    }
    }
    return 1;
}

// Aku fading out, flying to another point of his path and fading in again
class AkuTeleportTask : public AITask {
public:
    // 0x8001BF2C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mPlayerDist;  // how far from the player he goes
    /* 0x1C */ Path* mPath;
    /* 0x20 */ char unk20[0xC];
    /* 0x2C */ float mOpacity;
};

// 0x80018DE4
int AkuTeleportTask::step()
{
    // NON-MATCHING: 23 of 200 instructions differ (ours has 1 fewer), starting before the call to
    // randomInt.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    const Vec& pos = critter->mPosition;
    float dist = distanceBetween(pos, getPlayer()->mPosition);
    switch (mStep) {
    case 0:
        if (mOpacity < 1.0f) {
            mOpacity += 0.016666668f;
            critter->mOpacity = mOpacity;
            return 3;
        }
        critter->mOpacity = 1.0f;
        mStep++;
    case 1:
        if ((dist <= mPlayerDist || 3 < lbl_803BE35C) && !lbl_803BE364) {
            mStep++;
            return 0;
        }
        return 3;
    case 2:
        if (0.0f < mOpacity) {
            mOpacity -= 0.016666668f;
            critter->mOpacity = mOpacity;
            return 3;
        }
        critter->mOpacity = 0.0f;
        mStep = 3;
        return 3;
    case 3: {
        Vec playerPos = getPlayer()->mPosition;
        if (0.0f < mPlayerDist) {
            do {
                playerPos = mPath->getPathPoint(randomInt(0, mPath->getPointCount())).mPosition;
            } while (distanceBetween(getPlayer()->mPosition, playerPos) < mPlayerDist);
        }
        playerPos[2] = pos.mZ;
        ai->flyTo(100.0f, 1.0f, playerPos, 0);
        mStep++;
        return 0;
    }
    case 4:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mStep++;
        return 0;
    case 5:
        if (mOpacity < 1.0f) {
            mOpacity += 0.016666668f;
            critter->mOpacity = mOpacity;
            return 3;
        }
        critter->mOpacity = 1.0f;
        lbl_803BE35C = 0;
        mStep = 1;
        return 3;
    case 6:
        return 1;
    case 10:
        mStep = 1;
        break;
    }
    return 3;
}

// Aku turning into the puddle
class AkuToPuddleTask : public AITask {
public:
    // 0x8001BFE8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x10];  // the size is 0x28 (new in the original)
};

// 0x80019104
int AkuToPuddleTask::step()
{
    CritterAI* const ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("aku_puddle");
            desc.mName = "aku_puddle";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.mNoEffects = 0;
            desc.mRotation = critter->getRotation();
            Vec pos = critter->getCenter();
            desc.mPosition = pos;
            desc.mPosition.mZ = critter->mSpecies->mAnchorZ * critter->mSpecies->mDefaultScale + desc.mPosition.mZ - desc.mSpecies->mAnchorZ * desc.mSpecies->mDefaultScale;
            desc.mCell = critter->mZone;
            desc.mStartAnim = 1;
            Critter* critter2 = desc.make(0);
            critter2->playAnim(0x9C, 4);
            critter2->mInvulnerable = 0;
        }
        critter->playAnim(0x9D, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 1:
        critter->despawn(1);
        return 1;
    }
    return 3;
}

// Aku turning into his legs
class AkuToLegsTask : public AITask {
public:
    // 0x8001C078: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x10];  // the size is 0x28 (new in the original)
};

// 0x800192B4
int AkuToLegsTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mInvulnerable = 1;
    switch (mStep) {
    case 0:
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("aku_legs");
            desc.mName = "aku_legs";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.mNoEffects = 0;
            desc.mRotation = critter->getRotation();
            Vec pos = critter->getCenter();
            desc.mPosition = pos;
            desc.mPosition.mZ = critter->mSpecies->mAnchorZ * critter->mSpecies->mDefaultScale + desc.mPosition.mZ - desc.mSpecies->mAnchorZ * desc.mSpecies->mDefaultScale;
            desc.mCell = critter->mZone;
            desc.mStartAnim = 1;
            desc.make(0)->playAnim(0x9C, 4);
        }
        lbl_803BE358 = 1;
        critter->playAnim(0x9D, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 1:
        critter->despawn(1);
        return 1;
    }
    return 3;
}

extern int lbl_803BE368;
void startPuddleTouch(float t, CritterAI* ai);
void startPuddleHit(CritterAI* ai, int frames);

// Aku's puddle when it is hit
class PuddleHitTask : public AITask {
public:
    // 0x8001C25C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mFramesLeft;
};

// Aku's puddle: spreads, moves around and turns back into Aku's legs near the player
class PuddleTask : public AITask {
public:
    // 0x8001C108: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x10];
    /* 0x28 */ Path* mPath;
};

// 0x80019464
int PuddleTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (lbl_803BE368) {
        lbl_803BE368 = 0;
        ai->dropOthers();
        mStep = 10;
    }
    switch (mStep) {
    case 0:
        critter->playAnim(0x9C, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 1:
        ai->playEffects(critter, 0, "characters/aku_puddle/fx/fx_puddle", 0, 0, 1, 10000);
        mStep++;
        return 2;
    case 2:
        startPuddleTouch(5.0f, ai);
        mStep++;
        return 2;
    case 3:
        startPuddleHit(ai, 600);
        mStep++;
        return 2;
    case 4:
        ai->playIdleAndWait();
        mStep++;
        return 0;
    case 5: {
        Vec pos = mPath->getPathPoint(randomInt(0, mPath->getPointCount())).mPosition;
        pos[2] = critter->mPosition.mZ;
        ai->flyTo(critter->mSpecies->mWalkSpeed, 1.0f, pos, 0);
        mStep++;
        return 0;
    }
    case 6:
        ai->waitRandom(0x3C, 0xB4);
        mStep++;
        return 0;
    case 7:
        if (10.0f > distanceBetween(critter->mPosition, getPlayer()->mPosition) && randomInt(0, 5) >= 3) {
            mStep++;
        } else {
            mStep = 3;
        }
        return 3;
    case 8: {
        Vec local = critter->worldToLocal(getPlayer()->mPosition);
        if (local.mY > 0.0f) {
            ai->punch(0x85, 4);
        } else {
            ai->punch(0x86, 4);
        }
        mStep = 4;
        return 0;
    }
    case 10: {
        AkuToLegsTask* task = new AkuToLegsTask;
        task->mStep = 0;
        ai->addTask(task);
        mStep++;
        return 1;
    }
    default:
        return 3;
    }
    mStep++;
    return 0;
}

// Aku's puddle hurts the player and pushes it away when it touches it
class PuddleTouchTask : public AITask {
public:
    // 0x8001C1BC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ char unk1C[0xC];
};

// 0x800197E8
int PuddleTouchTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 57 of 203 instructions differ
    // (ours has 1 fewer), starting before the call to getSpeciesDamage.
    Critter* critter = mAI->mCritter;
    if (critter->mInvulnerable == 0) {
        float dist = distanceBetween(critter->mPosition, getPlayer()->mPosition);
        float radius = critter->getRadius();
        if (dist < radius + getPlayer()->getRadius()) {
            Critter* player = getPlayer();
            if (player->mAnim == 0x48) {
            } else if (player->mAnim == 0x49) {
            } else {
                player->handleMessage(tempPtr(HitMessage(critter, critter->mPosition, 0.0f, getSpeciesDamage(critter->mSpecies), -1, 0)));
                Vec delta = (getPlayer()->mPosition - critter->mPosition).normalized();
                delta = delta * 10.0f + Vec(0.0f, 0.0f, 25.0f);
                getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, delta, getSpeciesDamage(critter->mSpecies))));
            }
        }
    }
    return 1;
}

// Aku's puddle, hit: it fades and Aku's legs come back at the point of his path farthest from
// the player
class PuddleFadeTask : public AITask {
public:
    // 0x8001C3BC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mOpacity;
    /* 0x1C */ Path* mPath;
};

// 0x80019B14
int PuddleFadeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 80 of 211 instructions differ,
    // starting before the call to Critter::takeDamage.
    Critter* critter = mAI->mCritter;
    if (critter->mHealth == 0) {
        critter->despawn(0);
    }
    switch (mStep) {
    case 0:
        critter->takeDamage((int)critter->mHonor);
        critter->playAnim(0x70, 4);
        mStep++;
    case 1:
        if (0.0f < mOpacity) {
            mOpacity -= 0.016666668f;
            critter->mOpacity = mOpacity;
            return 3;
        }
        mStep++;
    case 2:
        break;
    default:
        return 1;
    }
    lbl_803BE358 = 0;
    CritterDesc desc;
    desc.mSpecies = loadSpecies("aku_legs");
    desc.mName = "aku_legs bosspath";
    desc.mOwner = critter->mOwner.mList;
    desc.mOwnerIndex = critter->mOwnerIndex;
    desc.mNoEffects = 0;
    desc.mRotation = critter->getRotation();
    float best = 0.0f;
    Vec at = getPlayer()->mPosition;
    for (int i = 0; i < mPath->getPointCount(); i++) {
        float dist = distanceBetween(getPlayer()->mPosition, mPath->getPathPoint(i).mPosition);
        if (dist > best) {
            at = mPath->getPathPoint(i).mPosition;
            best = dist;
        }
    }
    at.mZ = critter->mSpecies->mDefaultScale * critter->mSpecies->mAnchorZ + at.mZ - desc.mSpecies->mAnchorZ * desc.mSpecies->mDefaultScale;
    desc.mPosition = at;
    desc.mCell = critter->mZone;
    desc.mStartAnim = 1;
    desc.make(0)->mOpacity = 1.0f;
    critter->despawn(1);
    return 1;
}

// Fires the gun that goes with the mode at the player, or plays the animation if it can't
class FireModeGunTask : public AITask {
public:
    // 0x8001C468: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mAnim;
    /* 0x1C */ int mMode;
};

// 0x80019E60
int FireModeGunTask::step()
{
    Critter* critter = mAI->mCritter;
    int group = 0;
    if (mStep == 0) {
        mAI->facePlayerAhead(0.0f, 0.0f, 1);
        mStep = 1;
        return 3;
    }
    if (mStep == 1) {
        switch (mMode) {
        case 3:
            group = 1;
            if (critter->mGuns[1].get()) {
                mStep = 2;
            } else {
                mStep = 3;
            }
            break;
        case 4:
            group = 2;
            if (critter->mGuns[2].get()) {
                mStep = 2;
            } else {
                mStep = 3;
            }
            break;
        case 5:
            group = 3;
            if (critter->mGuns[3].get()) {
                mStep = 2;
            } else {
                mStep = 3;
            }
            break;
        case 6:
            group = 4;
            if (!critter->mGuns[4].get()) {
                mStep = 3;
            } else {
                mStep = 2;
            }
            break;
        case 1:
            mStep = 3;
            break;
        case 2:
        default:
            mStep = mAI->mCritter->mGuns[0].get() ? 2 : 3;
            break;
        }
    }
    if (mStep == 2) {
        SweepHit hit;
        CellPosition mid = critter->mGuns[group]->mModel->getNodePosition("m_muzzle");
        Vec to = getPlayer()->mPosition;
        if (sweepCritter(critter, 0.1f, mid.mPosition, to, &hit, 0x10) && hit.mThing == getPlayer()) {
            mAI->shootTarget((Critter*)hit.mThing, mAnim, 4, group, 0, 0);
            critter->mInvulnerable = 0;
            mStep = 4;
            return 0;
        }
        return 1;
    } else if (mStep == 3) {
        mAI->punch(mAnim, 4);
        critter->mInvulnerable = 0;
        mStep = 4;
        return 3;
    } else if (mStep == 4) {
        mAI->waitAnim();
        mStep++;
        return 0;
    }
    return 1;
}

// Aku, hit by a baseball
class AkuBaseballHitTask : public AITask {
public:
    // 0x8001BB54: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
};

// The behaviours' registrations (the factories and handlers are below)
static void makeMinionNew(CritterAI* ai, const char* arg);
static void makeScotsman(CritterAI* ai, const char* arg);
static void makeCopSit(CritterAI* ai, const char* arg);
static void makeCop(CritterAI* ai, const char* arg);
static void makeAkuPiranhaBaby(CritterAI* ai, const char* arg);
void makeAkuPiranhaBabyOuch(CritterAI* ai, const char* arg);
static void akuPiranhaBabyOuchMessage(CritterAI* ai, const int* msg);
static void makeAkuDragon(CritterAI* ai, const char* arg);
void makeAkuDragonOuch(CritterAI* ai, const char* arg);
static void akuDragonOuchMessage(CritterAI* ai, const int* msg);
static void makeAkuLegs(CritterAI* ai, const char* arg);
static void makeAkuPuddle(CritterAI* ai, const char* arg);
void makeAkuOuch(CritterAI* ai, const char* arg);
static void akuOuchMessage(CritterAI* ai, const int* msg);
void makeAkuPuddleOuch(CritterAI* ai, const char* arg);
static void akuPuddleOuchMessage(CritterAI* ai, const int* msg);

JACK_BEHAVIOUR("scotsman", makeScotsman);
JACK_BEHAVIOUR("cop_sit", makeCopSit);
JACK_BEHAVIOUR("cop", makeCop);
JACK_BEHAVIOUR("cop_path", makeCopPath);
JACK_BEHAVIOUR("cop_message", flyingCopMessages);
JACK_BEHAVIOUR("aku_piranha", makeAkuPiranha);
JACK_BEHAVIOUR("aku_piranha_baby", makeAkuPiranhaBaby);
JACK_BEHAVIOUR("aku_piranha_baby_ouch", makeAkuPiranhaBabyOuch);
JACK_BEHAVIOUR("aku_piranha_baby_ouch_message", akuPiranhaBabyOuchMessage);
JACK_BEHAVIOUR("aku_dragon", makeAkuDragon);
JACK_BEHAVIOUR("aku_dragon_ouch", makeAkuDragonOuch);
JACK_BEHAVIOUR("aku_dragon_ouch_message", akuDragonOuchMessage);
JACK_BEHAVIOUR("aku_legs", makeAkuLegs);
JACK_BEHAVIOUR("aku_puddle", makeAkuPuddle);
JACK_BEHAVIOUR("aku_ouch", makeAkuOuch);
JACK_BEHAVIOUR("aku_ouch_message", akuOuchMessage);
JACK_BEHAVIOUR("aku_puddle_ouch", makeAkuPuddleOuch);
JACK_BEHAVIOUR("aku_puddle_ouch_message", akuPuddleOuchMessage);
JACK_BEHAVIOUR("minion_new", makeMinionNew);
JACK_BEHAVIOUR("whip_minion_message", copMessages);
JACK_BEHAVIOUR("kid_trapped", makeKidTrapped);

int g_akuPiranhaCount = 9;  // Aku's piranhas
int g_babiesRegrouped = 9;
int g_babiesRegrouping = 0;
int lbl_803BE348 = 0;
int lbl_803BE34C = 0;
int g_starsHitAku = 0;
int g_arrowsHitAku = 0;
int lbl_803BE358 = 0;
int lbl_803BE35C = 0;
int g_akuLastAttack = 0;
int lbl_803BE364 = 0;
int lbl_803BE368 = 0;

// 0x8001A664
static void makeMinionNew(CritterAI* ai, const char* arg)
{
    CopTask* task = new CopTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001A6F4
static void makeScotsman(CritterAI* ai, const char* arg)
{
    CopGuardTask* task = new CopGuardTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 25.0f;
    }
    ai->addTask(task);
}

// 0x8001A7B4
static void makeCopSit(CritterAI* ai, const char* arg)
{
    Scotsman2Task* task = new Scotsman2Task;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mKeepAway = atof(arg);
    } else {
        task->mKeepAway = randomInt(0xF, 0x11);
    }
    ai->mCritter->mAIState = 0;
    ai->mCritter->playAnim(4, 2);
    task->mSinceLast.reset();
    ai->addTask(task);
}

// 0x8001A900
static void makeCop(CritterAI* ai, const char* arg)
{
    DropToPlayerTask* task = new DropToPlayerTask;
    if (strlen(arg) != 0) {
        task->mTriggerDist = atof(arg) + randomInt(0, 2);
    } else {
        task->mTriggerDist = randomInt(0xF, 0x14);
    }
    task->mState = 0;
    task->mVelocity.set(0.0f, 0.0f, 0.0f);
    task->mTargetHeight = 0.0f;
    ai->addTask(task);
}

// 0x8001AA48
CopLaserTask::CopLaserTask()
{
}

// 0x8001AB08
void CopLaserTask::onSuspend()
{
    for (int i = 0; i < 3; i++) {
        if (!mBeams[i].isEmpty()) {
            mBeams[i].stop(0);
        }
        if (!mSparks[i].isEmpty()) {
            mSparks[i].stop(0);
        }
    }
    if (mSound) {
        mSound->stop();
    }
}

// 0x8001ABD8
void fn_8001ABD8()
{
}

// 0x8001ABDC
void startFlyingCop(CritterAI* ai)
{
    FlyingCopTask* task = new FlyingCopTask;
    task->mState = 0;
    task->mHeight = 0.0f;
    task->mNextBarrel = 1;
    ai->mFloating = 1;
    ai->addTask(task);
}

// 0x8001ACB0
void startFlyingCopLand(CritterAI* ai)
{
    FlyingCopLandTask* task = new FlyingCopLandTask;
    task->mStep = 0;
    task->mStartAnim = ai->mCritter->mAnim;
    task->mShotsFired = 0;
    task->mVelocity.set(0.0f, 0.0f, -50.0f);
    ai->addTask(task);
}

// 0x8001ADC0
void startFireAhead(CritterAI* ai, Critter* target, int arg)
{
    FireAheadTask* task = new FireAheadTask;
    task->mTarget.attach(target);
    task->mGun = arg;
    task->mState = 0;
    ai->addTask(task);
}

// 0x8001AF04
void SwimToTask::onSuspend()
{
    mPrevAnim = mAI->mCritter->mAnim;
}

// 0x8001AF18
void SwimToTask::onResume()
{
    mAI->mCritter->playAnim(mPrevAnim, 2);
}

// 0x8001AF48
void startSwimTo(float speed, float nearSq, CritterAI* ai, const Vec& to, int arg)
{
    SwimToTask* task = new SwimToTask;
    task->mTarget = to;
    task->mSpeed = speed;
    task->mCloseEnough = nearSq;
    task->unk28 = arg;
    ai->addTask(task);
}

// 0x8001B01C
void startCirclePoint(float radius, CritterAI* ai, const Vec& center)
{
    CirclePointTask* task = new CirclePointTask;
    task->unk28 = 0;
    task->mRadius = radius;
    task->mAngle = 0.0f;
    task->mCenter = center;
    ai->mCritter->playAnim(0x28, 2);
    ai->addTask(task);
}

// 0x8001B0F8
static void makeAkuPiranhaBaby(CritterAI* ai, const char* arg)
{
    PiranhaBabyTask* task = new PiranhaBabyTask;
    Critter* critter = ai->mCritter;
    critter->setFlags(critter->mFlags | 0x1000);
    task->mStep = 0;
    task->mPath = findPath(arg);
    task->mTargetPoint = 0;
    task->mSinceStart.reset();
    task->mStartCount = g_akuPiranhaCount;
    g_babiesRegrouping = 0;
    ai->addTask(task);
}

// 0x8001B1D0
void startSwimBack(CritterAI* ai, Path* path)
{
    SwimBackTask* task = new SwimBackTask;
    task->mStep = 0;
    task->mPath = path;
    task->mFacing = 1;
    ai->addTask(task);
}

// 0x8001B270
void startSwimRandom(CritterAI* ai, Path* path)
{
    SwimRandomTask* task = new SwimRandomTask;
    task->mPath = path;
    task->mStep = 0;
    task->mPoint = 0;
    ai->addTask(task);
}

// 0x8001B30C
void startPiranhaBite(CritterAI* ai)
{
    PiranhaBiteTask* task = new PiranhaBiteTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001B39C
void startBabiesRegroup(CritterAI* ai, Path* path)
{
    BabiesRegroupTask* task = new BabiesRegroupTask;
    task->mPath = path;
    task->mBabyCount = g_akuPiranhaCount;
    task->mStep = 0;
    task->mSinceStart.reset();
    task->unk24 = 0;
    ai->addTask(task);
}

// 0x8001B428
static void akuPiranhaBabyOuchMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    if (msg[0] == 3) {
        if (!critter->mInvulnerable) {
            critter->takeDamage(hit->mDamage);
            critter->setKnockback(hit->mKnockback);
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        critter->setLastHit(&hit->mPoint, 0);
        makeAkuPiranhaBabyOuch(ai, 0);
    }
}

// 0x8001B4F0
void makeAkuPiranhaBabyOuch(CritterAI* ai, const char* arg)
{
    PiranhaBabyHitTask* task = new PiranhaBabyHitTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001B5D0
void startTouchHurt(CritterAI* ai)
{
    TouchHurtTask* task = new TouchHurtTask;
    task->mStep = 0;
    task->unk1C = 3;
    ai->addTask(task);
}

// 0x8001B668
static void makeAkuDragon(CritterAI* ai, const char* arg)
{
    AkuLegsStompTask* task = new AkuLegsStompTask;
    Critter* critter = ai->mCritter;
    critter->setFlags(critter->mFlags | 0x1000);
    task->mStep = 0;
    task->mTurnAnim = 2;
    task->mDistance = atof(arg);
    ai->addTask(task);
}

// 0x8001B724
void startFireAfterAnim(CritterAI* ai, const Vec& at, int anim, int mode, int arg)
{
    FireAfterAnimTask* task = new FireAfterAnimTask;
    task->mAim = at;
    task->mState = 0;
    task->mGun = arg;
    task->mAnim = anim;
    task->mMode = mode;
    ai->addTask(task);
}

// 0x8001B7EC
void startFireballAfterAnim(CritterAI* ai, const Vec& at, int anim, int mode, int arg)
{
    FireballAfterAnimTask* task = new FireballAfterAnimTask;
    task->mAim = at;
    task->mState = 0;
    task->mGun = arg;
    task->mAnim = anim;
    task->mMode = mode;
    ai->addTask(task);
}

// 0x8001B8B4
void fireAheadPoint(CritterAI* ai, const Vec& at, int anim, int mode, int arg, float dist)
{
    FireAheadPointTask* task = new FireAheadPointTask;
    task->mAim = at;
    task->mState = 0;
    task->mGun = arg;
    task->mAnim = anim;
    task->mMode = mode;
    task->mDistance = dist;
    ai->addTask(task);
}

// 0x8001B95C
static void akuDragonOuchMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && hit->mWeapon && strcmp("fireball", hit->mWeapon) == 0) {
        critter->mHonor = hit->mDamage;
        critter->setKnockback(0.0f);
        critter->setLastHit(&hit->mPoint, 0);
        makeAkuDragonOuch(ai, 0);
    }
}

// 0x8001BA40
void makeAkuDragonOuch(CritterAI* ai, const char* arg)
{
    AkuHitTask* task = new AkuHitTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001BAA0
static void akuOuchMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    if (msg[0] == 3 && hit->mWeapon) {
        if (strcmp("star", hit->mWeapon) == 0) {
            g_starsHitAku++;
        } else if (strcmp("arrow", hit->mWeapon) == 0) {
            g_arrowsHitAku++;
        } else if (strcmp("baseball", hit->mWeapon) == 0) {
            makeAkuOuch(ai, 0);
        }
    }
}

// 0x8001BB84
void makeAkuOuch(CritterAI* ai, const char* arg)
{
    AkuBaseballHitTask* task = new AkuBaseballHitTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001BBE4
int AkuBaseballHitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        critter->playAnim(0x70, 4);
        mStep++;
    case 1:
        ai->waitAnim();
        mStep++;
        return 0;
    case 2:
        ai->dropOthers();
        startAkuToPuddle(ai);
        mStep++;
        return 1;
    }
    return 1;
}

// 0x8001BCC0
static void makeAkuLegs(CritterAI* ai, const char* arg)
{
    AkuTask* task = new AkuTask;
    Critter* critter = ai->mCritter;
    critter->setFlags(critter->mFlags | 0x1000);
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001BD64
void startAkuAttackChoice(CritterAI* ai)
{
    AkuAttackChoiceTask* task = new AkuAttackChoiceTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001BDF4
void startThrowStars(CritterAI* ai)
{
    ThrowStarsTask* task = new ThrowStarsTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001BEA4
void startDoubleShot(CritterAI* ai)
{
    DoubleShotTask* task = new DoubleShotTask;
    task->mStep = 0;
    task->mGun = 3;
    ai->addTask(task);
}

// 0x8001BF5C
void startAkuTeleport(float time, CritterAI* ai)
{
    AkuTeleportTask* task = new AkuTeleportTask;
    task->mStep = 0;
    task->mPlayerDist = time;
    task->mPath = findPath("bosspath");
    task->mOpacity = 0.0f;
    ai->addTask(task);
}

// 0x8001C018
void startAkuToPuddle(CritterAI* ai)
{
    AkuToPuddleTask* task = new AkuToPuddleTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001C0A8
void startAkuToLegs(CritterAI* ai)
{
    AkuToLegsTask* task = new AkuToLegsTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8001C138
static void makeAkuPuddle(CritterAI* ai, const char* arg)
{
    PuddleTask* task = new PuddleTask;
    Critter* critter = ai->mCritter;
    critter->setFlags(critter->mFlags | 0x1000);
    task->mStep = 0;
    task->mPath = findPath("bosspath");
    ai->addTask(task);
}

// 0x8001C1EC
void startPuddleTouch(float time, CritterAI* ai)
{
    PuddleTouchTask* task = new PuddleTouchTask;
    task->mStep = 0;
    task->unk18 = time;
    ai->addTask(task);
}

// 0x8001C28C
void startPuddleHit(CritterAI* ai, int frames)
{
    PuddleHitTask* task = new PuddleHitTask;
    task->mFramesLeft = frames;
    task->mStep = 0;
    lbl_803BE368 = 0;
    ai->addTask(task);
}

// 0x8001C2F8
int PuddleHitTask::step()
{
    if (--mFramesLeft < 1) {
        lbl_803BE368 = 1;
    }
    return 3;
}

// 0x8001C31C
static void akuPuddleOuchMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && !critter->mInvulnerable && hit->mWeapon &&
        strcmp("double_jump_attack", hit->mWeapon) == 0) {
        critter->mHonor = 500.0f;
        critter->setKnockback(0.0f);
        critter->setLastHit(&hit->mPoint, 0);
        makeAkuPuddleOuch(ai, 0);
    }
}

// 0x8001C3EC
void makeAkuPuddleOuch(CritterAI* ai, const char* arg)
{
    PuddleFadeTask* task = new PuddleFadeTask;
    task->mStep = 0;
    task->mOpacity = 1.0f;
    task->mPath = findPath("bosspath");
    ai->addTask(task);
}

// 0x8001C498
void startFireModeGun(CritterAI* ai, int anim, int mode)
{
    FireModeGunTask* task = new FireModeGunTask;
    task->mStep = 0;
    task->mAnim = anim;
    task->mMode = mode;
    ai->addTask(task);
}

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

inline void* findNodeResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), set);
}

#include "elem/unk_static88.h"
