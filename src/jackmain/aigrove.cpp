#line 2 "c:/ad/jack/src/jackmain/aigrove.cpp"
// The file name is made up (the original's isn't known).
// The grove's enemies: the kami (fish, leaf and wood, plain and ranged), the termites (flying and
// with a flamethrower), the tree gnome and the grove boss (its top and its treads): behaviour tasks
// of the AI controller, their factories and message handlers. The names are made up; the functions
// whose purpose is unknown keep their address names.
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <string>
#include <vector>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "elem/sweep.h"
#include "elem/sound.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/angles.h"
#include "elem/mud/sharedvar.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "jackmain/missiontracker.h"
#include "jackmain/damagezone.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/aishared.h"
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

class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
CellId getThingCell(Thing* o);  // its cell
void* findNodeResource(const char* name, ResourceSet* set);  // a 'node' resource
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
int getSpeciesDamage(Species* species);  // its damage (jackmain/species.cpp)
void makeTranslation(Mat& m, const Vec& t);
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
extern MissionTracker* g_pMissionTracker;  // the mission tracker
extern Mat g_identity;
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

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
    void fireFrom(const CellPosition* at);  // fires from a point
    void toBarrelBone(int barrel);

    /* 0x18 */ GunType* mType;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ AttachedEffect* mModel;
    /* 0x28 */ char unk28[0x8];
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ int mHoming;
};

// Where a character was placed
class HomePoint {
public:
    /* 0x00 */ int unk0;
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // its position
};

// The current mission (the grove fight changes with it)
static inline int getGroveStage()
{
    return g_pMissionTracker->mMission;
}

// 0x800581EC
int fn_800581EC()
{
    return 1;
}

// Walks a path back and forth, and when the level variable says so turns on the player, runs at
// it and hits it. "<path> <variable>"
class TurnOnPlayerTask : public AITask {
public:
    // 0x800581F4: the implicit destructor
    virtual int step();

    /* 0x14 */ Path* mPath;
    /* 0x18 */ SharedVarHandle mTurnVar;
    /* 0x1C */ int mTargetPoint;  // the point it goes to
    /* 0x20 */ int mWay;  // which way, 1 or -1
    /* 0x24 */ int mPhase;
    /* 0x28 */ char unk28[0xC];  // the size is 0x34 (new in the original)
};

// 0x8004EAC4
void makeKami2(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 44 of 85 instructions differ,
    // starting before the call to __builtin_new.
    TurnOnPlayerTask* task = new TurnOnPlayerTask;
    FixedString<0x104> name(arg);
    char* space = strchr(name.mText, ' ');
    FixedString<0x104> rest(space);
    FixedString<0x104> var;
    if (strlen(rest.mText) != 0) {
        strlcpy(var.mText, rest.mText + 1, 0x104);
    }
    task->mPhase = 0;
    task->mTargetPoint = 0;
    (*(name.mText + strlen(name.mText) - strlen(rest.mText))) = 0;
    Path* path;
    if (strlen(name.mText) != 0) {
        path = findPath(name.mText);
    }
    task->mWay = 1;
    ai->mCritter->mAIState = 0;
    task->mPath = path;
    task->mTurnVar.bind(var.mText, 0.0f);
    ai->addTask(task);
}

// 0x8004EC18
int TurnOnPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 246 of 690 instructions
    // differ (ours has 2 more), starting before the call to SharedVarHandle::get.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (mTurnVar.get() != 0.0f && critter->mAIState == 0) {
        critter->mAIState = 1;
        mPhase = 3;
    } else {
        if (mTurnVar.get() == 0.0f && critter->mAIState == 1 && mPhase != 6 && mPhase != 8) {
            critter->mAIState = 0;
            mPhase = 0;
        }
    }
    Path* path = mPath;
    if (!path) {
        return 1;
    }
    int done;
    switch (mPhase) {
    case 0:
        critter->playAnim(0x28, 2);
        mPhase = 1;
        return 3;
    case 1:
        if (mTargetPoint < path->getPointCount() && 0 <= mTargetPoint) {
            CellPosition player = mPath->getPathPoint(mTargetPoint);
            ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 0.4f, player.mPosition, 0);
            mTargetPoint += mWay;
            return 0;
        }
        mPhase = 2;
        return 3;
    case 2: {
        if (mWay < 0) {
            mTargetPoint = 0;
        } else {
            mTargetPoint = path->getPointCount() - 1;
        }
        mWay = -mWay;
        int state = critter->mAIState;
        if (state) {
            critter->playAnim(0xA8, 4);
            state = 8;
        }
        mPhase = state;
        return 0;
    }
    case 3: {
        Vec forward = critter->getRotation().getYAxis();
        Vec delta = player->mPosition - critter->mPosition;
        if (0.0f > dotProduct(forward, delta)) {
            if (mWay >= 1) {
                mTargetPoint--;
            } else {
                mTargetPoint++;
            }
        } else {
            unsigned int count = mPath->getPointCount();
            int i = mTargetPoint;
            if (i < count - 1 && 0 < i) {
                goto turn;
            }
            if (mWay < 0) {
                i++;
            } else {
                i--;
            }
            mTargetPoint = i;
        }
        mWay = -mWay;
    turn:
        critter->playAnim(0x28, 2);
        mPhase = 4;
        return 0;
    }
    case 4: {
        Vec delta = player->mPosition - critter->mPosition;
        Quat rot = turnTowards(mAI->mCritter->mSpecies->mTurnSpeed, critter->getRotation(), delta, &done);
        critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        if (done) {
            critter->playAnim(0x2A, 2);
            mPhase = 5;
        }
        return 3;
    }
    case 5: {
        Vec point = path->getPathPoint(mTargetPoint).mPosition;
        Vec delta = point - critter->localToWorld(Vec(0.0f, 0.0f, 0.0f));
        float dist = fastSqrt(delta.lengthSquared());
        float far = (critter->mPosition - point).lengthSquared();
        if ((point - player->mPosition).lengthSquared() < far && far > (critter->mPosition - player->mPosition).lengthSquared()) {
            delta = player->mPosition - critter->mPosition;
            dist = delta.lengthSquared();
        }
        if (dist > 0.5f) {
            ai->CritterController::mVelocity = delta;
            Vec flat(delta.mX, delta.mY, 0.0f);
            int turned;
            Quat rot = mAI->turnAtSpeed(critter->getRotation(), flat, &turned);
            scaleToLength(delta, mAI->mCritter->mSpecies->mRunSpeed);
            ai->moveWithGravity(rot, delta, 1, 0);
        } else {
            int count = mPath->getPointCount();
            if (mTargetPoint < count - 1 && 0 < mTargetPoint) {
                mTargetPoint += mWay;
            } else {
                critter->playAnim(0xA8, 4);
                mPhase = 8;
            }
        }
        if (distanceBetween(critter->mPosition, player->mPosition) < critter->mSpecies->mAttackRadius) {
            critter->playAnim(0x84, 4);
            int damage = getSpeciesDamage(critter->mSpecies);
            player->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.8f, damage, -1, 0)));
            Vec dir = (player->mPosition - critter->mPosition).normalized();
            dir = dir * 10.0f + Vec(0.0f, 0.0f, fastSqrt(600.0f));
            player->handleMessage(tempPtr(KnockbackMessage(critter, dir, damage)));
            mPhase = 6;
            return 3;
        }
        return 3;
    }
    case 6:
        if (!ai->isAnimDone()) {
            return 3;
        }
        mPhase = 8;
        critter->playAnim(0xA5, 4);
        return 0;
    case 7:
    case 8:
        if (!ai->isAnimDone()) {
            return 3;
        }
        mPhase = 3;
        ai->wait(randomInt(1, 2) * 60, 0);
        return 3;
    }
    return 3;
}

// The kami's fight: waits for the player, faces it, fights in melee
class KamiFightTask : public AITask {
public:
    // 0x80058224: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ int unk1C;
};

// 0x8004F6D8
int KamiFightTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        mPhase = 1;
        return 3;
    case 1:
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    case 2:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mPhase++;
        return 0;
    case 3:
        mPhase = 4;
    case 4:
        mPhase++;
        return 3;
    case 5:
        ai->waitAnim();
        mPhase++;
        return 0;
    case 6:
        ai->fightInMelee(0x28, 0x86);
        mPhase++;
        return 2;
    }
    return 1;
}

// 0x80058254
void makeKamiDefault(CritterAI* ai, const char* arg)
{
    KamiFightTask* task = new KamiFightTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// A kami that rises up, then guards
class RisingKamiTask : public AITask {
public:
    // 0x800582E4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ float mFar;
};

// 0x8004F7D0
int RisingKamiTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        ai->playAnimAndWait(0x39);
        mPhase++;
        return 3;
    case 1:
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    case 2:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mPhase++;
        return 0;
    case 3:
        critter->playAnim(0x38, 4);
        mPhase++;
        return 3;
    case 4:
        ai->waitAnim();
        mPhase++;
        return 0;
    case 5:
        ai->guardSpot(mFar, mNear);
        mPhase++;
        return 2;
    case 6:
        ai->waitWhilePlayerNear(mNear + 5.0f);
        mPhase++;
        return 0;
    case 7:
        ai->dropOthers();
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 8:
        ai->waitPlayerAway(mNear);
        mPhase = 5;
        return 0;
    }
    return 3;
}

// Copies the first word of a factory argument (up to and including the space, at most 0x104)
static inline void copyFirstWord(char* dst, const char* src, unsigned long len)
{
    unsigned long left = 0x104;
    if (left > len) {
        left = len;
    }
    strlcpy(dst, src, left);
}

// 0x80058314
void makeKamiRanged(CritterAI* ai, const char* arg)
{
    RisingKamiTask* task = new RisingKamiTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
        const char* str = strchr(arg, ' ');
        char buf[264];
        copyFirstWord(buf, arg, str - arg + 1);
        task->mFar = atof(str + 1);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// A kami that climbs out of a tree, then guards
class TreeKamiTask : public AITask {
public:
    // 0x800583E4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ float mFar;
};

// 0x8004F940
int TreeKamiTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    case 2:
        critter->playAnim(0x9E, 4);
        mPhase++;
        return 3;
    case 3:
        ai->waitAnim();
        mPhase++;
        return 0;
    case 4: {
        Vec local(0.0f, critter->mScale * 2.05, critter->mScale * -8.0f);
        critter->moveTo(0.0f, critter->localToWorld(local), critter->getRotation());
        mPhase++;
        return 3;
    }
    case 5:
        critter->playAnim(2, 5);
        mPhase++;
        return 3;
    case 6:
        ai->guardSpot(mFar, mNear);
        mPhase++;
        return 2;
    case 7:
        ai->waitWhilePlayerNear(mNear + 5.0f);
        mPhase++;
        return 0;
    case 8:
        ai->dropOthers();
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 9:
        ai->waitPlayerAway(mNear);
        mPhase = 5;
        return 0;
    }
    return 1;
}

// 0x80058414
void makeKamiJump(CritterAI* ai, const char* arg)
{
    TreeKamiTask* task = new TreeKamiTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
        const char* str = strchr(arg, ' ');
        char buf[264];
        copyFirstWord(buf, arg, str - arg + 1);
        task->mFar = atof(str + 1);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// 0x800584E4
void makeLeafKami(CritterAI* ai, const char* arg)
{
    KamiFightTask* task = new KamiFightTask;
    task->mPhase = 0;
    task->unk1C = 1;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// A bone's position, by value (as in aimonsters.cpp)
static inline Vec bonePos(Critter* critter, int bone)
{
    const WeaponBone& weaponBone = critter->mWeaponTracker->getWeaponBone(bone);
    return weaponBone.getPosition();
}

// 0x8004FB50
// A kami's fist hit something: hurts the player (or knocks it down, at that stage of the fight)
void kamiFistHit(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = bonePos(critter, arg);
    if (hit->mThing->asCritter() == (int)getPlayer()) {
        float factor = 0.0f;
        int damage = getSpeciesDamage(critter->mSpecies);
        if (critter->mAIState == 3) {
            if (getGroveStage() == 2) {
                getPlayer()->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
            } else {
                getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, factor, damage, -1, 0)));
            }
        } else {
            getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, factor, damage, -1, 0)));
        }
    }
}

void startKamiGrab(CritterAI* ai);
void startBurrow(CritterAI* ai);
void startKamiPunch(CritterAI* ai);

// A wood kami: waits for the player, faces it, then punches, grabs or dodges
class WoodKamiTask : public AITask {
public:
    // 0x8005857C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
};

// 0x8004FD10
int WoodKamiTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (critter->mWeaponTracker == 0) {
        WeaponTracker* weapon = new WeaponTracker(ai->mCritter, kamiFistHit);
        weapon->mBoneNames[9] = "m_fist";
        weapon->mBoneNames[3] = "R_elbow";
        weapon->mBoneNames[2] = "L_elbow";
        weapon->mBoneNames[1] = "R_hand";
        int i = 0;
        weapon->mBoneNames[i] = "L_hand";  // the original indexes element 0 through a variable
    }
    ai->fall(critter->getRotation());
    switch (mPhase) {
    case 0:
        ai->waitPlayerAway(mNear);
        mPhase = 1;
        return 0;
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mPhase++;
        return 0;
    case 2: {
        critter->mAIState = 0;
        int result = randomInt(15);
        if (result == 1) {
            startKamiGrab(ai);
        } else if (result == 2) {
            startBurrow(ai);
        } else if (distanceBetween(getPlayer()->mPosition, critter->mPosition) > 3.0f) {
            ai->runAtPlayer(0x1E, 0x2A, 2.0f, 1, 0.0f);
        } else {
            startKamiPunch(ai);
        }
        return 0;
    }
    }
    return 1;
}

// 0x800585AC
void makeWoodKami(CritterAI* ai, const char* arg)
{
    WoodKamiTask* task = new WoodKamiTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// A punch: turns towards the player as the animation moves it, hitting with the fists
class KamiPunchTask : public AITask {
public:
    // 0x8005863C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mDuration;  // how long it has rested
};

// 0x80050950
int KamiPunchTask::step()
{
    // NON-MATCHING: 37 of 155 instructions differ (ours has 2 fewer), starting before the call to
    // turnTowards.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter->mAIState != 1) {
        switch (mPhase) {
        case 0: {
            int done = 0;
            Quat rot;
            rot = ai->turnAtSpeed(critter->getRotation(), player->mPosition - critter->mPosition, &done);
            Quat turn;
            Vec vec;
            critter->mAnimPlayer->getRootMotion(g_sim->scheduler->mScaledFrameTime, &vec, &turn, 0);
            Vec vel = vec * 60.0f;
            turn *= rot;
            Mat matrix;
            turn.toMatrix(matrix);
            transformPoint(matrix, vel, vel);
            ai->CritterController::mVelocity = vel;
            ai->moveWithGravity(rot, vel, 1, 0);
        }
        case 1:
            if (critter->mWeaponTracker) {
                critter->mWeaponTracker->sweepBone(-1, 0);
            }
            if (ai->isAnimDone()) {
                mPhase = 2;
            }
            return 3;
        case 2:
            mDuration += ai->Task::mManager->mScaledFrameTime;
            if (mDuration > 0.5f) {
                return 1;
            }
            ai->fall(critter->getRotation());
            return 3;
        case 3:
            return 1;
        }
        return 3;
    }
    return 1;
}

// 0x8005866C
void startKamiPunch(CritterAI* ai)
{
    KamiPunchTask* task = new KamiPunchTask;
    task->mPhase = 0;
    ai->mCritter->mAIState = 2;
    ai->playAnim(0x85, 4);
    ai->mCritter->mWeaponTracker->forget(-1);
    task->mDuration = 0.0f;
    ai->addTask(task);
}

// A grab: drifts at the player for a while, and if its hands catch the player throws it
class KamiGrabTask : public AITask {
public:
    ~KamiGrabTask();
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Stopwatch mSinceStarted;  // since it started
    /* 0x20 */ float mDuration;           // how long it tries
    /* 0x24 */ PadAxis mDrift;
};

// 0x80050BBC
int KamiGrabTask::step()
{
    // NON-MATCHING: 77 of 368 instructions differ, starting before the call to
    // MovementController::moveWithGravity.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    Vec unused;  // never used: the original's frame has 16 bytes here
    Vec zero(0.0f, 0.0f, 0.0f);
    if (critter->mAIState == 1) {
        return 1;
    }
    if (mPhase != 1) {
        ai->moveWithGravity(critter->getRotation(), zero, 1, 0);
    }
    switch (mPhase) {
    case 0:
        if (!ai->isAnimDone()) {
            break;
        }
        critter->startHitEffect();
        critter->playAnim(0x86, 2);
        mPhase = 1;
        mSinceStarted.reset();
        mDrift.set(randomInt(-1, 1), randomInt(-1, 1));
        break;
    case 1: {
        if (mSinceStarted.elapsed() > mDuration) {
            critter->stopHitEffect();
            ai->playAnim(0x95, 4);
            ai->mCritter->mAIState = 3;
            mPhase = 3;
            break;
        }
        mDrift.mX += randomInt(-40, 40) / 80.0f;
        mDrift.mY += randomInt(-40, 40) / 80.0f;
        Vec delta = player->mPosition - critter->mPosition;
        normalizeVec(delta);
        zero = ai->CritterController::mVelocity;
        zero = zero + delta;
        zero.mX += mDrift.mX * ai->getManager()->mScaledFrameTime;
        zero.mY += mDrift.mY * ai->getManager()->mScaledFrameTime;
        ai->CritterController::mVelocity = zero;
        ai->moveWithGravity(critter->getRotation(), zero, 1, 0);
    }
    case 2:
        if (critter->mWeaponTracker && critter->mWeaponTracker->sweepBone(-1, 0) && getGroveStage() < 2 && 0 <= getGroveStage()) {
            if (critter->mWeaponTracker->hasHit(-1, player)) {
                Vec delta = player->mPosition - critter->mPosition;
                int done;
                Quat rot = turnAndPitchTowards(760.0f, critter->getRotation(), delta, &done);
                critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
                critter->stopHitEffect();
                ai->playAnim(0x95, 4);
                ai->mCritter->mAIState = 3;
                mPhase = 3;
                critter->mWeaponTracker->forget(-1);
                break;
            }
            critter->mWeaponTracker->forget(-1);
        }
        if ((OSGetTime() - mSinceStarted.mStart) % 30 < 7) {
            critter->mWeaponTracker->forget(-1);
        }
        break;
    case 3:
        if (!ai->isAnimDone()) {
            if (critter->mWeaponTracker) {
                critter->mWeaponTracker->sweepBone(-1, 1);
            }
            break;
        }
        return 1;
    }
    return 3;
}

// 0x80058718
void startKamiGrab(CritterAI* ai)
{
    KamiGrabTask* task = new KamiGrabTask;
    task->mPhase = 0;
    ai->playAnim(0x98, 4);
    ai->mCritter->mWeaponTracker->forget(-1);
    task->mDuration = randomInt(2, 5) * 0.5f;
    ai->addTask(task);
}

// 0x800587F8
KamiGrabTask::~KamiGrabTask()
{
    mAI->mCritter->stopHitEffect();
}

// A ranged kami: comes near the player, finds a clear shot (moving if it must) and lobs at it
class RangedKamiTask : public AITask {
public:
    // 0x80058854: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
};

// 0x8005117C
int RangedKamiTask::step()
{
    // NON-MATCHING: 101 of 379 instructions differ, starting before the call to
    // CritterAI::playIdleAndWait.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (distanceBetween(Vec(player->mPosition), critter->mPosition) > mNear + 15.0f) {
        return 3;
    }
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase = 1;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        mPhase = 2;
        return 0;
    case 2:
        ai->facePoint(Vec(player->mPosition));
        mPhase = 3;
        return 0;
    case 3: {
        SweepHit hit;
        if (!sweepSphere(critter->mPosition, 0.05f, player->mPosition, &hit)) {
            critter->playAnim(0x7B, 4);
            ai->windUpGun(0);
            mPhase = 5;
            return 0;
        }
        Vec pos = critter->mPosition;
        int found = 0;
        for (int i = 0; i < 3; i++) {
            float angle = randomInt(360) * 0.017453292f;
            Vec dir(cosf(angle), sinf((float)(randomInt(360) * 0.017453292f)), 0.0f);
            scaleToLength(dir, 0.5f);
            pos = critter->mPosition;
            pos = pos + dir;
            SweepHit sweepHit;
            Vec down(pos.mX, pos.mY, pos.mZ - 2.0f);
            if (sweepSphere(pos, 0.01f, down, &sweepHit)) {
                found = 1;
                break;
            }
        }
        mPhase = 0;
        if (found) {
            ai->runTo(critter->mSpecies->mWalkSpeed, 0.1f, pos, 1);
            return 0;
        }
        return 3;
    }
    case 5: {
        Vec target = player->mPosition;
        CellPosition muzzle = critter->mGuns[0]->mModel->getNodePosition("m_muzzle");
        Vec vel((target.mX - muzzle.mPosition.mX) + randomInt(-100, 100) / 70.0f, (target.mY - muzzle.mPosition.mY) + randomInt(-100, 100) / 70.0f,
              (target.mZ - muzzle.mPosition.mZ) + 25.0f + randomInt(-100, 100) / 90.0f);
        Gun* gun = critter->mGuns[0].get();
        gun->mProjectileVelocity = Vec(vel);
        critter->mGuns[0]->mLobbed = 1;
        gun = critter->mGuns[0].get();
        gun->fn_v03();
        gun->fn_v05();
        ai->waitAnim();
        mPhase = 6;
        return 0;
    }
    case 6:
        ai->wait(randomInt(3, 5) * 60, 0);
        mPhase = 0;
        return 0;
    }
    return 3;
}

// 0x80058884
void makeWoodKamiSniper(CritterAI* ai, const char* arg)
{
    RangedKamiTask* task = new RangedKamiTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 26.0f;
    }
    ai->addTask(task);
}

inline void formatFilePath(char* buf, const char* fmt, ...);

// Burrows away and comes up again next to the player
class BurrowTask : public AITask {
public:
    // 0x80058914: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mDuration;  // how long it stays down
    /* 0x1C */ Vec mTarget;    // where it comes up
    /* 0x28 */ EffectHandle mEffect;
};

// 0x80051768
int BurrowTask::step()
{
    // NON-MATCHING: 159 of 478 instructions differ, starting before the call to randomInt.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    Quat rot;
    if (critter->mAIState == 1) {
        return 1;
    }
    switch (mPhase) {
    case 0: {
        int found = 0;
        int i = 0;
        do {
            i++;
            float angle = randomInt(360) * 0.017453292f;
            Vec dir(cosf(angle), sinf(randomInt(360) * 0.017453292f), 0.0f);
            scaleToLength(dir, (float)i);
            mTarget = player->mPosition;
            mTarget = mTarget + dir;
            mTarget.mZ += 0.5f;
            SweepHit hit;
            Vec down(mTarget.mX, mTarget.mY, mTarget.mZ - 2.5f);
            if (sweepSphere(mTarget, 0.5f, down, &hit)) {
                found = 1;
                break;
            }
        } while (i <= 2);
        if (!found) {
            return 1;
        }
        critter->playAnim(0x3A, 4);
        Mat matrix;
        PSMTX44Identity(matrix.mValues);
        char name[264];
        name[0] = 0;
        formatFilePath(name, "characters/%s/fx/fx_birth", ai->mCritter->mSpecies->mResourceName);
        {
            CellList cells(getThingCell(critter));
            mEffect.startNamedSim(name, &cells, 1, static_cast<EffectHost*>(critter), &matrix, -1);
        }
        mPhase = 1;
        return 3;
    }
    case 1:
        if (ai->isAnimDone()) {
            critter->mOpacity = 0.0f;
            critter->setFlags(critter->mFlags | 0x1000);
            critter->setScale(0.0f);
            int frames = (int)(mDuration * 60.0f);
            mPhase = 2;
            ai->wait(frames, 0);
            return 0;
        }
        ai->fall(critter->getRotation());
        return 3;
    case 2: {
        int done;
        Vec dir = player->mPosition - mTarget;
        rot = turnAndPitchTowards(360.0f, critter->getRotation(), dir, &done);
        critter->setScale(critter->mSpecies->mDefaultScale);
        critter->moveTo(ai->Task::mManager->mScaledFrameTime, mTarget, rot);
        critter->setFlags(critter->mFlags & ~0x1000);
        critter->mOpacity = 1.0f;
        critter->playAnim(0x38, 4);
        Mat matrix;
        PSMTX44Identity(matrix.mValues);
        char name[264];
        name[0] = 0;
        formatFilePath(name, "characters/%s/fx/fx_birth", ai->mCritter->mSpecies->mResourceName);
        {
            CellList cells(getThingCell(critter));
            mEffect.startNamedSim(name, &cells, 1, static_cast<EffectHost*>(critter), &matrix, -1);
        }
        mPhase = 3;
        critter->mAIState = 0;
        return 3;
    }
    case 3: {
        if (ai->isAnimDone()) {
            return 1;
        }
        Vec target(player->mPosition.mX, player->mPosition.mY, mTarget.mZ);
        int done;
        rot = turnAndPitchTowards(360.0f, critter->getRotation(), target - mTarget, &done);
        ai->moveWithGravity(rot, Vec(0.0f, 0.0f, 20.0f), 1, 0);
        return 3;
    }
    }
    return 3;
}

// 0x80058964
void startBurrow(CritterAI* ai)
{
    BurrowTask* task = new BurrowTask;
    task->mPhase = 0;
    ai->mCritter->mAIState = 4;
    task->mDuration = randomInt(1, 3) * 0.5f;
    ai->addTask(task);
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
    buf[0x103] = 0;
}

// 0x80051EE0
// The wood kami's messages: sometimes burrows away when the player blocks near it
void woodKamiMessages(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 161 instructions differ
    // (ours has 6 fewer), starting before the call to randomInt.
    Critter* critter = ai->mCritter;
    float dist = distanceBetween(getPlayer()->mPosition, critter->mPosition);
    switch (msg[0]) {
    case 0x1D: {
        const AttackMessage* attack = (const AttackMessage*)msg;
        if (attack->mValue && dist < 4.0f && critter->mAIState != 4 && randomInt(10) == 1) {
            startBurrow(ai);
        }
        break;
    }
    case 0x1E:
        if (critter->mSpecies->mCanGuard) {
            critter->setBlocking(0);
        }
        break;
    case 3:
        if (critter->mAIState != 4) {
            const HitMessage* hit = (const HitMessage*)msg;
            if (critter->mInvulnerable == 0) {
                critter->takeDamage((int)critter->adjustDamage((float)hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
            } else {
                critter->setKnockback(hit->mKnockback * 0.25f);
            }
            critter->mAIState = 1;
            critter->stopHitEffect();
            makeOuch(ai, 0);
        }
        break;
    case 0x28: {
        const PushMessage* pushMsg = (const PushMessage*)msg;
        critter->setKnockback(pushMsg->mKnockback);
        startPushedBack(ai, pushMsg->mFrom);
        break;
    }
    }
}

void startLeafKamiSwim(CritterAI* ai);
void startLeafKamiShot(CritterAI* ai);
void startFishKami(CritterAI* ai);

// The leaf kami: waits for the player, then keeps changing between its attacks
class LeafKamiTask : public AITask {
public:
    // 0x80058ACC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ int mLastAttack;
};

// 0x80052164
int LeafKamiTask::step()
{
    // NON-MATCHING: 32 of 120 instructions differ (ours has 2 fewer), starting before the call to
    // CritterAI::waitPlayerAway.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    critter->setScale(0.0f);
    critter->mAIState = 0;
    switch (mPhase) {
    case 0:
        ai->waitPlayerAway(mNear);
        mPhase = 1;
        mLastAttack = 7;
        return 0;
    case 1: {
        float dist = distanceBetween(player->mPosition, critter->mPosition);
        if (2.0f > dist && dist > 1.0f) {
            if (mLastAttack != 2) {
                mPhase = 2;
                return 3;
            }
            if (randomInt(4) != 1) {
                mPhase = 7;
                return 3;
            }
        } else {
            if (dist <= 2.0f || mLastAttack != 2) {
                mPhase = 2;
                return 3;
            }
            if (randomInt(4) != 1) {
                mPhase = 6;
                return 3;
            }
        }
        mPhase = 2;
        return 3;
    }
    case 6:
        mLastAttack = 6;
        mPhase = 2;
        startLeafKamiShot(ai);
        return 3;
    case 2:
        startLeafKamiSwim(ai);
        mLastAttack = 2;
        mPhase = 1;
        return 0;
    case 7:
        startFishKami(ai);
        mLastAttack = 7;
        mPhase = 2;
        return 0;
    }
    return 3;
}

// 0x80058AFC
void makeFishKami(CritterAI* ai, const char* arg)
{
    LeafKamiTask* task = new LeafKamiTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->mCritter->mOpacity = 0.0f;
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1000);
    ai->mCritter->playAnim(1, 2);
    ai->addTask(task);
}

void startReelAndSink(CritterAI* ai);

// 0x80052344
// The leaf kami's messages: a hit makes it sink and come up somewhere else
void fishKamiMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    switch (msg[0]) {
    case 3: {
        const HitMessage* hit = (const HitMessage*)msg;
        if (critter->mAIState == 1) {
            critter->takeDamage((int)critter->adjustDamage((float)hit->mDamage, hit->mDamageType));
            if (0 < critter->mHealth) {
                critter->mFlashTime = 10;
            } else {
                ai->startBreakApart();
            }
        } else {
            if (critter->mAIState == 2) {
                return;
            }
            if (critter->mInvulnerable == 0) {
                critter->takeDamage((int)critter->adjustDamage((float)hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
            } else {
                critter->setKnockback(hit->mKnockback * 0.25f);
            }
            if (critter->mHealth <= 0) {
                ai->startBreakApart();
            } else {
                critter->mAIState = 1;
                startReelAndSink(ai);
            }
        }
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

// Reels from a hit, then sinks
class ReelAndSinkTask : public AITask {
public:
    // 0x80058BBC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80058BEC
void startReelAndSink(CritterAI* ai)
{
    ReelAndSinkTask* task = new ReelAndSinkTask;
    task->mPhase = 0;
    ai->addTask(task);
}

void startSink(CritterAI* ai);

// 0x80058C4C
int ReelAndSinkTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->mCritter->mAIState = 1;
        makeOuch(ai, 0);
        mPhase = 1;
        return 0;
    case 1:
        startSink(ai);
        mPhase = 2;
        return 0;
    case 2:
        return 1;
    }
    return 3;
}

// Comes up out of the ground, turning to the player
class RiseTask : public AITask {
public:
    // 0x80058CE0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x800524C0
int RiseTask::step()
{
    // NON-MATCHING: 29 of 292 instructions differ, starting before the call to sweepTree.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    Vec unused;  // never used: the original's frame has 16 bytes here
    Quat rot;
    if (critter->mAIState == 1) {
        return 1;
    }
    critter->mAIState = 0;
    switch (mPhase) {
    case 0: {
        Vec delta = player->mPosition - critter->mPosition;
        delta[2] = 0.0f;
        int done = 0;
        rot = turnTowards(360.0f, critter->getRotation(), delta, &done);
        critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        if (done) {
            critter->setScale(critter->mSpecies->mDefaultScale);
            critter->mOpacity = 1.0f;
            critter->setFlags(critter->mFlags & ~0x1000);
            ai->fall(critter->getRotation());
            critter->playAnim(0x38, 4);
            SweepHit hit;
            if (sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition + Vec(0.0f, 0.0f, 1.0f), critter->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &hit)) {
                Mat matrix;
                makeTranslation(matrix, hit.mPoint);
                EffectHandle effect;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_birth", critter->mSpecies->mName);
                {
                    CellList cells(getThingCell(critter));
                    effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
                }
                CellList cells2(getThingCell(critter));
                effect.setCells(cells2);
                mPhase = 1;
            }
        }
        break;
    }
    case 1:
        if (ai->isAnimDone()) {
            return 1;
        }
        ai->fall(critter->getRotation());
        break;
    }
    return 3;
}

// 0x80058D10
void startRise(CritterAI* ai)
{
    RiseTask* task = new RiseTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// Sinks into the ground
class SinkTask : public AITask {
public:
    // 0x80058D70: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80052950
int SinkTask::step()
{
    // NON-MATCHING: 19 of 218 instructions differ, starting before the call to sprintf.
    Critter* critter = mAI->mCritter;
    Mat unused;  // never used: the original's frame has 64 bytes here
    switch (mPhase) {
    case 0: {
        SweepHit hit;
        if (sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition + Vec(0.0f, 0.0f, 1.0f), critter->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &hit)) {
            Mat matrix;
            makeTranslation(matrix, hit.mPoint);
            EffectHandle effect;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_birth", critter->mSpecies->mName);
            {
                CellList cells(getThingCell(critter));
                effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
            }
            CellList cells2(getThingCell(critter));
            effect.setCells(cells2);
        }
        critter->playAnim(0x3A, 4);
        critter->setFlags(critter->mFlags | 0x1000);
        mPhase++;
        return 3;
    }
    case 1:
        if (mAI->isAnimDone()) {
            critter->setScale(0.0f);
            return 1;
        }
        break;
    }
    return 3;
}

// 0x80058DA0
void startSink(CritterAI* ai)
{
    SinkTask* task = new SinkTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// The leaf kami's shot: comes up, spits at the player (twice) if it is level with it, sinks
class LeafKamiShotTask : public AITask {
public:
    // 0x80059970: the implicit constructor
    // 0x80058E00: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mPlayerOnSomething;  // the player stands on something
    /* 0x1C */ SweepHit mGroundHit;
    /* 0x68 */ SweepHit mPlayerHit;
};

// 0x80052CB8
int LeafKamiShotTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 226 of 595 instructions differ
    // (ours has 1 fewer), starting before the call to sweepCritter.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (critter->mAIState == 1) {
        return 1;
    }
    switch (mPhase) {
    case 0: {
        SweepHit hit;
        Vec down = critter->mPosition - Vec(0.0f, 0.0f, 1.0f);
        if (sweepCritter(critter, ai->mCritter->mSpecies->mBaseCollisionRadius, critter->mPosition, down, &hit, 0x10) && hit.mThing->asCritter()) {
            return 1;
        }
        startRise(ai);
        mPhase = 1;
        return 0;
    }
    case 1: {
        Vec from = player->mPosition + Vec(0.0f, 0.0f, 1.0f);
        Vec to = player->mPosition - Vec(0.0f, 0.0f, 2.0f);
        if (!sweepTree((BoxTree*)g_sim->things, player, from, to, 0.0f, 0.05f, 0.5f, 0x100, &mPlayerHit)) {
            mPhase = 6;
            return 3;
        }
        mPlayerOnSomething = 1;
        if (fabsf(critter->mPosition.mZ - player->mPosition.mZ) <= 3.0f) {
            SweepHit hit;
            if (!sweepCritter(critter, 0.01f, critter->mPosition, player->mPosition, &hit, 0x10) || hit.mThing == player) {
                critter->playAnim(0x7C, 4);
                if (critter->mSpecies->mChargeLengths[0]) {
                    critter->mGuns[0]->windUp();
                }
                sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition, critter->mPosition - Vec(0.0f, 0.0f, 1.5f), 0.0f, 0.05f, 0.1f, 0x100, &mGroundHit);
                mPhase = 2;
                return 0;
            }
        }
        mPhase = 7;
        return 3;
    }
    case 2: {
        int frame = critter->mSpecies->mChargeLengths[0];
        if (frame && critter->mAnimPlayer->getTime() * 60.0f < (float)frame) {
            int done = 0;
            Vec delta = player->mPosition - critter->mPosition;
            delta.mZ = 0.0f;
            Quat rot = ai->turnAndPitchAtSpeed(critter->getRotation(), delta, &done);
            critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
            return 3;
        }
        mPhase = 3;
        return 3;
    }
    case 3: {
        CellPosition point = critter->mGuns[0]->mModel->getNodePosition("m_muzzle");
        if (mPlayerOnSomething) {
            Vec delta = player->mPosition - point.mPosition;
            scaleToLength(delta, critter->mGuns[0]->mType->mSpeed);
            delta.mZ = 0.0f;
            critter->mGuns[0]->mProjectileVelocity = Vec(delta);
            point.mPosition.mZ = mGroundHit.mPoint.mZ;
            if (fabs(mGroundHit.mPoint.mZ) < 7.26294) {
                Gun* gun = critter->mGuns[0].get();
                gun->fireFrom(&point);
                gun->fn_v05();
            }
            mPhase = 4;
            return 3;
        }
        mPhase = 7;
        return 3;
    }
    case 4: {
        if (!ai->isAnimDone()) {
            return 3;
        }
        SweepHit hit;
        if (!(!sweepCritter(critter, 0.01f, critter->mPosition, player->mPosition, &hit, 0x10) || hit.mThing == player)) {
            mPhase = 7;
            return 3;
        }
        critter->playAnim(0x7D, 4);
        mPhase = 5;
        return 3;
    }
    case 5: {
        int frame = critter->mSpecies->mChargeLengths[1];
        if (frame && critter->mAnimPlayer->getTime() * 60.0f < (float)frame) {
            int done = 0;
            Vec delta = player->mPosition - critter->mPosition;
            delta.mZ = 0.0f;
            Quat rot = ai->turnAndPitchAtSpeed(critter->getRotation(), delta, &done);
            critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
            return 3;
        }
        CellPosition point = critter->mGuns[0]->mModel->getNodePosition("m_muzzle");
        Vec delta = player->mPosition - point.mPosition;
        scaleToLength(delta, critter->mGuns[0]->mType->mSpeed);
        delta.mZ = 0.0f;
        critter->mGuns[0]->mProjectileVelocity = Vec(delta);
        point.mPosition.mZ = mGroundHit.mPoint.mZ;
        if (fabs(mGroundHit.mPoint.mZ) < 7.26294) {
            Gun* gun = critter->mGuns[0].get();
            gun->fireFrom(&point);
            gun->fn_v05();
        }
        mPhase = 6;
        return 3;
    }
    case 6:
        if (ai->isAnimDone()) {
            critter->playAnim(2, 2);
            ai->wait(randomInt(0x1E, 0x3C), 0);
            mPhase = 7;
            return 0;
        }
        return 3;
    case 7:
        startSink(ai);
        mPhase = 8;
        return 0;
    case 8:
        return 1;
    }
    return 3;
}

// 0x80058E30
void startLeafKamiShot(CritterAI* ai)
{
    LeafKamiShotTask* task = new LeafKamiShotTask;
    task->mPhase = 0;
    ai->mCritter->mAIState = 4;
    task->mPlayerOnSomething = 0;
    ai->addTask(task);
}

// The fish kami: comes up, snaps at the player for a while (rippling the water), sinks
class FishKamiTask : public AITask {
public:
    // 0x80058E8C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Stopwatch mSinceRipple;  // since the last ripple
};

// 0x80053604
int FishKamiTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 183 of 497 instructions differ
    // (ours has 3 more), starting before the call to sweepCritter.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (critter->mAIState == 1) {
        return 1;
    }
    switch (mPhase) {
    case 0: {
        SweepHit hit;
        Vec down = critter->mPosition - Vec(0.0f, 0.0f, 1.0f);
        if (sweepCritter(critter, ai->mCritter->mSpecies->mBaseCollisionRadius, critter->mPosition, down, &hit, 0x10) && hit.mThing->asCritter()) {
            Vec pos = hit.mPoint - hit.mThing->mPosition;
            scaleToLength(pos, ai->mCritter->mSpecies->mBaseCollisionRadius);
            critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition + pos, critter->getRotation());
        }
        startRise(ai);
        mPhase = 1;
        return 0;
    }
    case 1:
        mSinceRipple.reset();
        critter->playAnim(0x85, 4);
        mPhase = 3;
        return 3;
    case 3: {
        int done = 0;
        Vec pos = player->mPosition - critter->mPosition;
        pos[2] = 0.0f;
        Quat rot = ai->turnAndPitchAtSpeed(critter->getRotation(), pos, &done);
        critter->moveTo(ai->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
        if (fistHitsPlayer(ai)) {
            int damage = getSpeciesDamage(critter->mSpecies);
            player->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.0f, damage, -1, 0)));
        }
        if (ai->isAnimDone()) {
            mPhase = 5;
            startSink(ai);
            return 0;
        }
        if (distanceBetween(player->mPosition, critter->mPosition) < 7.0f) {
            SweepHit hit;
            Vec from = critter->mPosition + Vec(0.0f, 0.0f, 1.0f);
            if (sweepTree((BoxTree*)g_sim->things, critter, from, critter->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.05f, 0.5f, 0x100, &hit) &&
                mSinceRipple.elapsed() > randomInt(15) / 20.0f + 0.5f) {
                mSinceRipple.reset();
                Mat matrix;
                makeTranslation(matrix, hit.mPoint);
                EffectHandle effect;
                {
                    CellList cells(getThingCell(critter));
                    effect.startNamedSim("fx/fx_ripple", &cells, 0, 0, &matrix, -1);
                }
                effect.stop(0);
                CellList cells2(getThingCell(critter));
                effect.setCells(cells2);
            }
        }
        return 3;
    }
    case 5:
        return 1;
    }
    return 3;
}

// 0x80058EBC
void startFishKami(CritterAI* ai)
{
    FishKamiTask* task = new FishKamiTask;
    task->mPhase = 0;
    ai->mCritter->mAIState = 3;
    ai->addTask(task);
}

// The leaf kami's swim: drifts about in the water for a while, near the player or back home,
// bubbling
class LeafKamiSwimTask : public AITask {
public:
    // 0x80058F34: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ Stopwatch mSinceBubbles;  // since the last bubbles
    /* 0x20 */ Stopwatch mSinceStarted;  // since it started
    /* 0x28 */ float mDuration;           // how long it swims
    /* 0x2C */ PadAxis mDrift;
    /* 0x34 */ int mTowardsPlayer;             // else away
    /* 0x38 */ EffectHandle unk38;
};

// Clamps x into [-k, k]
static inline void clampSymmetric(float& value, float limit)
{
    float low = -limit;
    if (value > -limit) {
        low = limit;
        if (value < limit) {
            low = value;
        }
    }
    value = low;
}

// 0x80053DBC
int LeafKamiSwimTask::step()
{
    // NON-MATCHING: the original's first `return 1` jumps into case 1's copy (cross-jumped), and
    // its cell list pushes have no null test
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    Vec unused;  // never used: the original's frame has 16 bytes here
    critter->setScale(0.0f);
    if (critter->mAIState == 1) {
        return 1;
    }
    switch (mPhase) {
    case 0:
        mPhase = 1;
        critter->mAIState = 0;
        mSinceStarted.reset();
        mSinceBubbles.reset();
        mDrift.set(randomInt(-1, 1) * 0.5f, randomInt(-1, 1) * 0.5f);
        return 3;
    case 1: {
        if (mSinceStarted.elapsed() > mDuration) {
            return 1;
        }
        mDrift.mX += randomInt(-15, 15) / 30.0f;
        mDrift.mY += randomInt(-15, 15) / 30.0f;
        clampSymmetric(mDrift.mX, 2.0f);
        clampSymmetric(mDrift.mY, 2.0f);
        Vec delta;
        Vec vel;
        SweepHit water;
        if (sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition + Vec(0.0f, 0.0f, 1.0f), critter->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &water)) {
            delta = player->mPosition - critter->mPosition;
            normalizeVec(delta);
            vel = ai->CritterController::mVelocity;
            vel = vel + (mTowardsPlayer ? delta : -delta);
            vel.mX += mDrift.mX * ai->getManager()->mScaledFrameTime;
            vel.mZ = 0.0f;
            vel.mY += mDrift.mY * ai->getManager()->mScaledFrameTime;
            if (distanceBetween(player->mPosition, critter->mPosition) < 10.0f &&
                mSinceBubbles.elapsed() > (randomInt(25) + 2.2f) / (fabsf(vel.mX) + fabsf(vel.mY) + 1.0f)) {
                mSinceBubbles.reset();
                Mat matrix;
                makeTranslation(matrix, water.mPoint);
                EffectHandle effect;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_bubbles", critter->mSpecies->mName);
                {
                    CellList cells(getThingCell(critter));
                    effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
                }
                CellList cells2(getThingCell(critter));
                effect.setCells(cells2);
            }
        } else {
            HomePoint* home = (HomePoint*)critter->mOwner.mList;
            if (home) {
                delta = home->fn_v01(0) - critter->mPosition;
            } else {
                delta = ai->CritterController::mVelocity;
            }
            normalizeVec(delta);
            vel = -ai->CritterController::mVelocity;
            vel = vel + delta;
            vel.mX -= mDrift.mX * ai->getManager()->mScaledFrameTime;
            vel.mY -= mDrift.mY * ai->getManager()->mScaledFrameTime;
            vel.mZ = 0.0f;
        }
        clampSymmetric(vel.mX, 12.0f);
        clampSymmetric(vel.mY, 12.0f);
        Vec step = vel;
        scaleToLength(step, 0.7f);
        if (sweepTree((BoxTree*)g_sim->things, critter, critter->mPosition, critter->mPosition + step, 0.0f, 0.7f, 0.1f, 0x2010, &water)) {
            vel.set(0.0f, 0.0f, 0.0f);
        }
        ai->CritterController::mVelocity = vel;
        ai->moveCritter(ai->getManager()->mScaledFrameTime, critter->getRotation(), vel, 1, 0);
        return 3;
    }
    }
    return 3;
}

// 0x80058F84
void startLeafKamiSwim(CritterAI* ai)
{
    LeafKamiSwimTask* task = new LeafKamiSwimTask;
    task->mPhase = 0;
    task->mDuration = randomInt(2, 5) / 3.0f;
    task->mTowardsPlayer = randomInt(4) != 0;
    ai->addTask(task);
}

// Breathes fire from both guns for some frames, with its sound
class BreatheFireTask : public AITask {
public:
    ~BreatheFireTask();
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int mFramesLeft;
    /* 0x1C */ Sound* mSound;
    /* 0x20 */ void* mSoundData;
    /* 0x24 */ EffectHandle mFlame2;
    /* 0x30 */ EffectHandle mFlame;
};

// 0x8005487C
int BreatheFireTask::step()
{
    // NON-MATCHING: 92 of 330 instructions differ (ours has 3 fewer), starting before the call to
    // PSMTX44Identity.
    Critter* critter = mAI->mCritter;
    if (mPhase == 0) {
        Mat matrix;
        PSMTX44Identity(matrix.mValues);
        {
            CellList cells(getThingCell(critter));
            mFlame2.startNamedSim("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<EffectHost*>(critter), &matrix, -1);
        }
        {
            CellList cells(getThingCell(critter));
            mFlame.startNamedSim("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<EffectHost*>(critter), &matrix, -1);
        }
        mFlame.setParentBone("m_gun");
        mFlame2.setParentBone("m_gun_2");
        critter->mGuns[0]->toBarrelBone(1);
        critter->mGuns[1]->toBarrelBone(2);
        mPhase++;
    }
    if (mPhase == 1) {
        if (mSound) {
            if (mSound->is3D()) {
                mSound->setPosition(critter->mPosition);
            }
            if (!mSound->isPlaying()) {
                mSound->play();
            }
        }
        CellPosition matrix = critter->mGuns[0]->mModel->getNodePosition("m_muzzle");
        Vec forward = critter->getRotation().getYAxis();
        scaleToLength(forward, critter->mGuns[0]->mType->mSpeed);
        critter->mGuns[0]->mProjectileVelocity = Vec(forward);
        Gun* gun = critter->mGuns[0].get();
        gun->fn_v03();
        gun->fn_v05();
        matrix.mPosition = critter->mGuns[1]->mModel->getNodePosition("m_muzzle").mPosition;
        critter->mGuns[1]->mProjectileVelocity = Vec(forward);
        gun = critter->mGuns[1].get();
        gun->fn_v03();
        gun->fn_v05();
        if (--mFramesLeft < 0) {
            mPhase++;
        }
    } else if (mPhase == 2) {
        mFlame2.stop(0);
        mFlame.stop(0);
        if (mSound) {
            mSound->stop();
            mSound->releaseWhenDone();
        }
        return 1;
    }
    return 3;
}

// 0x80059060
void breatheFire(CritterAI* ai, int frames)
{
    BreatheFireTask* task = new BreatheFireTask;
    task->mFramesLeft = frames;
    task->mPhase = 0;
    task->mSound = 0;
    if (strcmp((const char*)ai->mCritter->mSpecies, "termite_flamethrower") == 0) {
        task->mSoundData = findSoundResource("characters/termite_flamethrower/sounds/attack_01", 0);
        if (task->mSoundData) {
            task->mSound = createSound((const SoundData*)task->mSoundData, 0x30, 0);
        }
    }
    ai->addTask(task);
}

// 0x80059124
BreatheFireTask::~BreatheFireTask()
{
    if (mSound) {
        mSound->stop();
        mSound->releaseWhenDone();
    }
    mPhase = 0;
}

// "termite_flamethrower": waits for the player, faces it, burns it, now and then runs at it
class TermiteFlamethrowerTask : public AITask {
public:
    // 0x800591D4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ int mDuration;    // how long it burns
};

// 0x80054DA4
int TermiteFlamethrowerTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    case 2:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mPhase++;
        return 0;
    case 3:
        critter->playAnim(0x85, 2);
        ai->waitRandom(0x1E, 0x3C);
        mPhase++;
        return 3;
    case 4:
        mDuration = randomInt(0xB4, 0x168);
        breatheFire(ai, mDuration + 0x78);
        mPhase++;
        return 2;
    case 5:
        ai->wait(0x78, 0);
        mPhase++;
        return 3;
    case 6:
        ai->startRunAtPlayer(2.0f, 0x86, 1);
        mPhase++;
        return 2;
    case 7:
        ai->wait(mDuration, 0);
        mPhase++;
        return 3;
    case 8:
        ai->wait(0x3C, 0);
        mPhase++;
        return 3;
    case 9:
        ai->dropOthers();
        mPhase = 2;
        return 3;
    }
    return 3;
}

// 0x80059204
void makeTermiteFlamethrower(CritterAI* ai, const char* arg)
{
    TermiteFlamethrowerTask* task = new TermiteFlamethrowerTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// 0x80054FE8
// The flamethrower termite's messages: a hit from behind blows its tank up
void flamethrowerTermiteMessages(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger, which moves every stack
    // offset.
    Critter* player = getPlayer();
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
        if (critter->isBlocking() == 0) {
            if (critter->mInvulnerable == 0) {
                critter->takeDamage((int)critter->adjustDamage((float)hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
                Vec forward = critter->getRotation().getYAxis();
                Vec delta = player->mPosition - critter->mPosition;
                if (dotProduct(forward, delta) < 0.0f) {
                    if (hit->mDamageType != 1) {
                        if (critter->mHealth) {
                            return;
                        }
                        if (critter->mFlags & 0x1000000) {
                            return;
                        }
                    }
                    ai->dropOthers();
                    ai->startBreakApart();
                    char name[256];
                    sprintf(name, "characters/%s/fx/fx_explode", critter->mSpecies->mName);
                    CellPosition at(critter->localToWorld(Vec(0.0f, 0.0f, 0.0f)), getThingCell(critter));
                    DamageZone::make(name, &at, critter, 0, g_identity, 10.0f, 0.8f, 1.0f, 1.0f)->activate();
                    return;
                }
                if (critter->mHealth == 0 && !(critter->mFlags & 0x1000000)) {
                    ai->dropOthers();
                    ai->startBreakApart();
                    return;
                }
            } else {
                critter->setKnockback(hit->mKnockback * 0.25f);
            }
            makeOuch(ai, 0);
        } else {
            startAnimTowardsPlayer(ai, ai->pickAnimVariant(0xCF, 0), 5, 1.0f);
        }
        break;
    }
    }
}

// "termite_flying": guards, chasing the player when it comes near
class TermiteFlyingTask : public AITask {
public:
    // 0x80059294: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ float mNear;  // how near
};

// 0x800552FC
int TermiteFlyingTask::step()
{
    CritterAI* ai = mAI;
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        mPhase++;
        return 0;
    case 2:
        ai->guardSpot(mNear * 0.5f, mNear);
        mPhase++;
        return 2;
    case 3:
        ai->waitWhilePlayerNear(mNear + 5.0f);
        mPhase++;
        return 0;
    case 4:
        ai->dropOthers();
        ai->playIdleAndWait();
        mPhase++;
        return 0;
    case 5:
        ai->waitPlayerAway(mNear);
        mPhase = 2;
        return 0;
    }
    return 3;
}

// 0x800592C4
void makeTermiteFlying(CritterAI* ai, const char* arg)
{
    TermiteFlyingTask* task = new TermiteFlyingTask;
    task->mPhase = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 16.0f;
    }
    ai->addTask(task);
}

// The grove boss's treads: run the player down and throw it aside
class TreadsRunOverTask : public AITask {
public:
    // 0x80059354: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
};

// 0x800553FC
int TreadsRunOverTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 136 of 309 instructions
    // differ (ours has 2 more), starting before the call to sweepCritter.
    Critter* critter = mAI->mCritter;
    Critter* player = getPlayer();
    float dist = distanceBetween(critter->mPosition, player->mPosition);
    if (dist < (critter->getRadius() + player->getRadius()) + 1.75) {
        SweepHit hit;
        Vec bladePos = critter->localToWorld(Vec(-1.24f, 2.657f, 1.568f));
        if (sweepCritter(critter, 1.0f, critter->localToWorld(Vec(1.24f, 2.657f, 1.568f)), bladePos, &hit, 0x10)) {
            Critter* thing = (Critter*)hit.mThing;
            if (thing == getPlayer() && thing->mAnim != 99 && thing->mAnim != 0x57 && thing->mInvulnerable == 0) {
                int damage = getSpeciesDamage(critter->mSpecies);
                getPlayer()->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
                getPlayer()->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.8f, damage, -1, 0)));
                Vec delta = getPlayer()->mPosition - critter->mPosition;
                delta = critter->worldToLocal(delta);
                delta.mY = fabsf(delta.mY);
                delta = critter->localToWorld(delta) - critter->mPosition;
                delta[2] = 0.0f;
                normalizeVec(delta);
                Vec push = delta * 16.0f;
                push.mZ = fastSqrt(1000.0f);
                // the knockback names the player as its own sender
                getPlayer()->handleMessage(tempPtr(KnockbackMessage(getPlayer(), push, 0)));
            }
        }
    }
    return 3;
}

// 0x80059384
void startTreadsRunOver(CritterAI* ai)
{
    TreadsRunOverTask* task = new TreadsRunOverTask;
    task->mPhase = 0;
    task->unk1C = 3;
    ai->addTask(task);
}

// The grove boss's top shoots: a straight shot, a sprayed burst, or a shell lobbed where the
// player is going
class BossTopShootTask : public AITask {
public:
    // 0x800593EC: the implicit destructor
    virtual int step();

    /* 0x14 */ WeakRef<Critter> mTarget;
    /* 0x1C */ int mPhase;
    /* 0x20 */ int mLobs;  // lobs it
    /* 0x24 */ int mGun;  // which gun
    /* 0x28 */ int mAnim;
    /* 0x2C */ int mMode;
    /* 0x30 */ Vec mShotVelocity;
};

// 0x800558C8
int BossTopShootTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 152 of 430 instructions differ
    // (ours has 14 more), starting before the call to Critter::playAnim.
    Critter* critter = mAI->mCritter;
    if (mPhase == 0) {
        critter->playAnim(mAnim, mMode);
        mPhase++;
    }
    if (mPhase == 1) {
        mAI->windUpGun(0);
        mPhase++;
        return 0;
    }
    if (mPhase == 2) {
        if (mGun == 1) {
            void* sound = findSoundResource("characters/grove_boss_top/sounds/fx_projectile_sfx", 0);
            if (sound) {
                playSoundOnce((const SoundData*)sound, 0x20, 0, critter->mPosition);
            }
        }
        if (critter->mGuns[mGun].get()) {
            CellPosition point = critter->mGuns[mGun]->mModel->getNodePosition("m_muzzle");
            Critter* target = mTarget.get();
            if (target) {
                if (mLobs != 0) {
                Vec aimPoint = critter->localToWorld(Vec(0.0f, 30.0f, 60.0f));
                mShotVelocity = aimPoint - point.mPosition;
                Critter* player = getPlayer();
                Vec playerVel = player->getVelocity();
                Vec aim = player->mPosition + playerVel * 2.0f;
                float dist = distanceBetween(aim, critter->mPosition);
                scaleToLength(mShotVelocity, fastSqrt(fabsf(dist) * 50.0f / 0.95f));
            } else {
                mShotVelocity = mTarget.get()->mPosition - point.mPosition;
                scaleToLength(mShotVelocity, critter->mGuns[mGun]->mType->mSpeed);
            }
            } else {
                Vec local = critter->worldToLocal(point.mPosition);
                Vec aimPoint = critter->localToWorld(Vec(local.mX, 30.0f, local.mZ));
                mShotVelocity = aimPoint - point.mPosition;
                scaleToLength(mShotVelocity, critter->mGuns[mGun]->mType->mSpeed);
            }
            Gun* gun = critter->mGuns[mGun].get();
            gun->mProjectileVelocity = Vec(mShotVelocity);
            if (mLobs) {
                critter->mGuns[mGun]->mLobbed = 1;
            }
            gun = critter->mGuns[mGun].get();
            gun->fn_v03();
            gun->fn_v05();
            if (mLobs == 0) {
                mPhase = 3;
            }
        }
    }
    if (11 >= (mPhase - 3)) {
        mShotVelocity.mX += randomInt(-300, 300) / 100.0f;
        mShotVelocity.mZ += randomInt(-150, 0) / 100.0f;
        Gun* gun = critter->mGuns[mGun].get();
        gun->mProjectileVelocity = Vec(mShotVelocity);
        gun = critter->mGuns[mGun].get();
        gun->fn_v03();
        gun->fn_v05();
        mPhase++;
        return 3;
    }
    mAI->waitAnim();
    return 1;
}

// 0x80059458
void bossTopShoot(CritterAI* ai, Critter* target, int anim, int mode, int gun, int lob)
{
    BossTopShootTask* task = new BossTopShootTask;
    task->mTarget.attach(target);
    task->mLobs = lob;
    task->mPhase = 0;
    task->mGun = gun;
    task->mAnim = anim;
    task->mMode = mode;
    ai->addTask(task);
}

int g_groveBossHits = 0;  // hits the grove boss took that hurt
int g_weakSpotHits = 0;  // hits on its weak spot
extern EffectHandle g_treadDustRight;  // the treads' dust, right
extern EffectHandle g_treadDustLeft;  // and left
int g_groveBossPlace;  // where the grove boss fight is
TaskManager* getMainScheduler();  // the scheduler effects run on

void makeGroveBossOuch(CritterAI* ai, const char* arg);

// 0x80059554
// The grove boss's messages: a hit (not a fall) knocks sparks off it
void groveBossOuchMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && hit->mDamageType != 0x20 && critter->mInvulnerable == 0) {
        critter->mInvulnerable = 1;
        critter->mHonor = (float)hit->mDamage;
        critter->setKnockback(0.0f);
        critter->setLastHit(&hit->mPoint, 0);
        makeGroveBossOuch(ai, 0);
    }
}

// "grove_boss_ouch": a hit on its weak spot showers sparks and hurts it
class GroveBossOuchTask : public AITask {
public:
    // 0x80059608: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x80055F48
int GroveBossOuchTask::step()
{
    // NON-MATCHING: ours calls CritterAI::waitAnim where the original inlines it; the
    // original's stack frame is 0x28 bytes smaller; an if/else is laid out the other way round; 76
    // of 183 instructions differ (ours has 8 more), starting before the call to
    // Critter::getLastHit.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mPhase) {
    case 0:
        mPhase = 1;
    case 1: {
        if (critter->mHonor < 21.0f) {
            g_groveBossHits++;
        }
        Vec at;
        critter->getLastHit(&at, 0);
        Vec local = critter->worldToLocal(at);
        if (local.mY < 1.0f && fabsf(local.mX) < 1.0f) {
            g_weakSpotHits++;
            critter->playAnim(0x72, 4);
            critter->takeDamage(1000);
            Mat transMat;
            makeTranslation(transMat, at);
            Quat rot = critter->getRotation();
            Quat spin;
            spin.mX = rot.mY;
            spin.mY = -rot.mX;
            spin.mZ = rot.mW;
            spin.mW = -rot.mZ;
            Mat matrix;
            spin.toMatrix(matrix);
            PSMTX44Concat(matrix.mValues, transMat.mValues, matrix.mValues);
            EffectHandle effect;
            {
                CellList cells(getThingCell(critter));
                effect.startNamed("characters/grove_boss_top/fx/fx_spark_shower", &cells, 3, 0, &matrix, getMainScheduler(), 5);
            }
            if (g_weakSpotHits < 3) {
                mPhase++;
                ai->waitAnim();
                mPhase++;
                return 0;
            }
            return 1;
        }
        return 1;
    }
    case 2:
        ai->waitAnim();
        mPhase++;
        return 0;
    case 3:
        critter->mInvulnerable = 1;
        return 1;
    }
    return 1;
}

// 0x80059638
void makeGroveBossOuch(CritterAI* ai, const char* arg)
{
    GroveBossOuchTask* task = new GroveBossOuchTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// "grove_boss": the boss's top. It brings its treads, rides them, turns and shoots at the
// player, drops its guard to be hit on the trunk, and gives way after three rounds
class GroveBossTask : public AITask {
public:
    // 0x80059698: the implicit destructor
    virtual int step();

    /* 0x014 */ int mPhase;
    /* 0x018 */ char unk18[0x4];
    /* 0x01C */ Path* mPath;
    /* 0x020 */ char unk20[0xC];
    /* 0x02C */ int mShootSide;          // which side it shoots from
    /* 0x030 */ int mShellsLeft;          // lobbed shells left
    /* 0x034 */ char mEngineEffect[0x64];   // without the round
    /* 0x098 */ char mRoundEngineEffect[0x64];   // and with it
    /* 0x0FC */ int mRound;
    /* 0x100 */ int mOpenFrames;         // frames it stays open
    /* 0x104 */ Critter* mTreads;
    /* 0x108 */ SharedVarHandle mEnemiesNode;
    /* 0x10C */ SharedVarHandle mStartNode;
    /* 0x110 */ int unk110;
};

void startTopRidesTreads(CritterAI* ai, Critter* treads);

// 0x80056204
void makeGroveBoss(CritterAI* ai, const char* arg)
{
    GroveBossTask* const task = new GroveBossTask;
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1000);
    task->mPhase = 0;
    task->mPath = findPath(arg);
    task->mShootSide = -1;
    task->unk110 = 500;
    task->mShellsLeft = 0;
    sprintf(task->mEngineEffect, "%s", "characters/grove_boss_top/fx/fx_engine_");
    task->mRound = 1;
    task->mEnemiesNode.bind("groveenemiesnode", 0.0f);
    task->mStartNode.bind("grovestartnode", 0.0f);
    task->mTreads = 0;
    g_groveBossHits = 0;
    g_groveBossPlace = 0;
    ai->addTask(task);
}

static inline Vec rotateByQuat(const Quat& rot, const Vec& vec)  // rotates v
{
    Vec result;
    rot.rotate(vec, result);
    return result;
}

// 0x8005630C
int GroveBossTask::step()
{
    // NON-MATCHING: an if/else is laid out the other way round; 89 of 768 instructions differ (ours
    // has 4 fewer), starting before the call to _._15Struct_8006C170.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (3 < mRound) {
        goto dead;
    }
    switch (mPhase) {
    case 0: {
        critter->mInvulnerable = 1;
        ai->mFloating = 1;
        sprintf(mRoundEngineEffect, "%s%d", mEngineEffect, mRound);
        CritterDesc desc;
        desc.mSpecies = loadSpecies("grove_boss_treads");
        desc.mName = "grove_boss_treads bosspath";
        desc.mOwner = critter->mOwner.mList;
        desc.mOwnerIndex = critter->mOwnerIndex;
        desc.mNoEffects = 0;
        desc.mRotation = critter->getRotation();
        Vec pos = critter->getCenter();
        pos.mZ -= 3.9f;
        desc.mPosition = pos;
        desc.mCell = critter->mZone;
        mTreads = desc.make(0);
        mTreads->mInvulnerable = 1;
        mPhase++;
        return 3;
    }
    case 1:
        startTopRidesTreads(ai, mTreads);
        mPhase++;
        return 2;
    case 2:
        critter->playAnim(2, 2);
        ai->wait(300, 0);
        mPhase++;
        return 0;
    case 3:
        startTreadsRunOver(ai);
        mPhase++;
        return 2;
    case 4:
        if (mShellsLeft != 0) {
            ai->facePlayerAhead(0.0f, 1.9f, 1);
        } else {
            Critter* player = getPlayer();
            float dist = distanceBetween(critter->mPosition, player->mPosition);
            Vec desc = player->mPosition - critter->mPosition;
            float angle = asinf(2.0 / dist);
            if (mShootSide < 0) {
                Quat rot = rotationFromAngles(angle, 0.0f, 0.0f);
                desc = rotateByQuat(rot, desc);
                ai->facePoint(critter->mPosition + desc);
            } else {
                Quat rot = rotationFromAngles(-angle, 0.0f, 0.0f);
                desc = rotateByQuat(rot, desc);
                ai->facePoint(critter->mPosition + desc);
            }
        }
        mPhase = 5;
        return 0;
    case 5: {
        int side = mShootSide;
        mShootSide = -side;
        if (mShellsLeft != 0) {
            mShellsLeft--;
            critter->mGuns[0]->toBarrelBone(1);
            bossTopShoot(ai, getPlayer(), 0x7C, 4, 0, 1);
        } else {
            if (side >= 1) {
                critter->mGuns[1]->toBarrelBone(2);
                bossTopShoot(ai, 0, 0x7E, 4, 1, 0);
            } else {
                critter->mGuns[1]->toBarrelBone(3);
                bossTopShoot(ai, 0, 0x7D, 4, 1, 0);
            }
            if (23.0f < distanceBetween(critter->mPosition, getPlayer()->mPosition)) {
                mShellsLeft = mRound;
            }
        }
        mPhase++;
        return 3;
    }
    case 6:
        critter->playAnim(2, 2);
        mPhase++;
    case 7:
        if (mShellsLeft != 0) {
            ai->waitAnim();
            mPhase = 4;
        } else {
            ai->waitRandom((60 / mRound) / 2, (4 - mRound) * 30);
            mPhase++;
        }
        return 3;
    case 8:
        if (distanceBetween(critter->mPosition, getPlayer()->mPosition) < critter->mSpecies->mAttackRadius) {
            g_groveBossPlace = 1;
            mPhase = 9;
        } else {
            mPhase = 4;
        }
        return 3;
    case 9:
        ai->facePlayerAhead(270.0f, 0.0f, 0);
        mPhase++;
        return 2;
    case 10:
        critter->playAnim(3, 2);
        if (g_groveBossPlace != 4) {
            return 3;
        }
        ai->waitAnim();
        mPhase++;
        return 3;
    case 11:
        g_groveBossPlace = 5;
        ai->dropOthers();
        startTopRidesTreads(ai, mTreads);
        mPhase++;
        return 2;
    case 12:
        startTreadsRunOver(ai);
        mPhase++;
        return 2;
    case 13:
        critter->playAnim(0x2A, 2);
        mPhase = 0x10;
    case 0x10:
        if (g_groveBossPlace != 6) {
        } else {
            mPhase++;
        }
        return 3;
    case 0x11:
        ai->playEffects(critter, 0, mRoundEngineEffect, 0, "m_trunk", 1, 0xF0);
        mPhase++;
        return 2;
    case 0x12:
        critter->mInvulnerable = 0;
        critter->playAnim(4, 2);
        mOpenFrames = 180;
        mPhase++;
    case 0x13:
        if (critter->mAnim == 0x72) {
            mPhase = 0x16;
        }
        if (0 < --mOpenFrames) {
        } else {
            mPhase = 0x14;
        }
        return 3;
    case 0x14:
        critter->mInvulnerable = 1;
        critter->playAnim(0x37, 4);
        ai->waitAnim();
        mPhase++;
        return 0;
    case 0x15:
        g_groveBossPlace = 0;
        mPhase = 4;
        return 0;
    case 0x16: {
        critter->mInvulnerable = 1;
        if (3 < ++mRound) {
        dead:
            ai->startBreakApart();
            if (mTreads) {
                mTreads->despawn(1);
            }
            return 0;
        }
        sprintf(mRoundEngineEffect, "%s%d", mEngineEffect, mRound);
        if (mEnemiesNode.get() == 0.0f) {
            mEnemiesNode.set(1.0f);
        }
        const char* effectName;
        if (mRound == 1) {
            effectName = "characters/grove_boss_top/fx/fx_smoke_small";
        } else {
            if (mRound == 2) {
            effectName = "characters/grove_boss_top/fx/fx_smoke_large";
        } else {
            mPhase = 0x14;
            return 3;
        }
        }
        ai->playEffects(critter, 0, effectName, 0, "m_trunk", 1, 10000);
        mPhase = 0x14;
        return 2;
    }
    }
    return 3;
}

void startTreadDust(CritterAI* ai, Critter* critter, const char* effect, const char* effect2, const char* bone,
                    const char* bone2, int arg, int frames);
void startTreadsWait(CritterAI* ai);

// "grove_boss_treads": drive along their path, chase the player round, and when the top is
// open run at the player
class GroveBossTreadsTask : public AITask {
public:
    // 0x800596C8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Vec mTarget;  // where it charges to
    /* 0x28 */ Path* mPath;
};

// 0x80056F0C
int GroveBossTreadsTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 221 of 538 instructions
    // differ (ours has 13 fewer), starting before the call to CritterAI::playIdleAndWait.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (g_groveBossPlace == 2) {
        mPhase = 7;
    }
    switch (mPhase) {
    case 0:
        ai->playIdleAndWait();
        mPhase++;
        return 3;
    case 1: {
        CellPosition point = mPath->getPathPoint(0);
        ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, point.mPosition, 0);
        mPhase++;
        return 0;
    }
    case 2:
        startTreadsWait(ai);
        mPhase++;
        return 2;
    case 3:
        ai->playIdleAndWait();
        mPhase++;
        return 3;
    case 4:
        if (g_treadDustRight.isEmpty() && g_treadDustLeft.isEmpty()) {
            startTreadDust(ai, critter, "characters/grove_boss_treads/fx/fx_tread_dust",
                        "characters/grove_boss_treads/fx/fx_tread_dust", "R_tread", "L_tread", 0, 360);
            mPhase++;
            return 2;
        }
        mPhase++;
    case 5: {
        Vec pos = getPlayer()->mPosition;
        Vec toPlayer = pos - critter->mPosition;
        toPlayer[2] = 0.0f;
        const CellPosition& home = mPath->getPathPoint(0);
        Vec toHome = home.mPosition - critter->mPosition;
        toHome[2] = 0.0f;
        scaleToLength(toPlayer, 20.0f);
        scaleToLength(toHome, 20.0f);
        SweepHit hit;
        if (sweepSphere(critter->mPosition, 0.01f, pos, &hit)) {
            ai->walkTo(3.0f, 2.0f, critter->mPosition + toHome, 1);
        } else {
            ai->walkTo(3.0f, 2.0f, critter->mPosition + toPlayer, 1);
        }
        mPhase++;
        return 3;
    }
    case 6:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        g_treadDustRight.stop(0);
        g_treadDustLeft.stop(0);
        mPhase = 4;
        return 0;
    case 7:
        ai->facePlayerAhead(270.0f, 0.0f, 0);
        mPhase++;
        g_groveBossPlace = 3;
        return 2;
    case 8:
        g_groveBossPlace = 4;
        mPhase = 9;
        return 3;
    case 9:
        if (g_groveBossPlace == 5) {
            ai->dropOthers();
            startTreadsWait(ai);
            mPhase++;
            return 2;
        }
        return 3;
    case 10: {
        mTarget = getPlayer()->mPosition - critter->mPosition;
        mTarget.mZ = 0.0f;
        scaleToLength(mTarget, 200.0f);
        if (fastSqrt(mTarget.lengthSquared()) < 5.0f) {
            Vec ahead = critter->localToWorld(Vec(0.0f, 200.0f, 0.0f));
            mTarget = ahead - critter->mPosition;
            mTarget.mZ = 0.0f;
        }
        ai->flyTo(20.0f, 1.0f, critter->mPosition + mTarget, 1);
        mPhase++;
        return 2;
    }
    case 11: {
        scaleToLength(mTarget, 2.0f);
        SweepHit hit;
        Vec to = mTarget + critter->mPosition;
        if (!(!sweepCritter(critter, critter->getRadius(), critter->mPosition, to, &hit, 0x10))) {
            if (hit.mThing->asCritter()) {
                return 3;
            }
            mPhase++;
            g_groveBossPlace = 6;
            return 0;
        }
        return 3;
    }
    case 12:
        ai->dropOthers();
        if (g_groveBossPlace != 0) {
            return 3;
        }
        mPhase = 2;
        break;
    }
    return 3;
}

// 0x800596F8
void makeGroveBossTreads(CritterAI* ai, const char* arg)
{
    GroveBossTreadsTask* task = new GroveBossTreadsTask;
    task->mPhase = 0;
    task->mPath = findPath(arg);
    ai->addTask(task);
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1000);
}

// The grove boss's top rides on its treads
class TopRidesTreadsTask : public AITask {
public:
    // 0x80059778: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Critter* mTreads;
};

// 0x80057774
int TopRidesTreadsTask::step()
{
    Critter* critter2 = mTreads;
    Critter* critter = mAI->mCritter;
    if (critter2) {
        AnimPlayer* player = critter2->mAnimPlayer;
        int anim = critter2->mResource;
        Vec top = critter2->localToWorld(player->getBonePositionAt(player->getTime(), "m_top", anim));
        critter->moveToBone(0.0f, top, 0, top, critter->getRotation());
        return 3;
    }
    return 1;
}

// 0x800597A8
void startTopRidesTreads(CritterAI* ai, Critter* treads)
{
    TopRidesTreadsTask* task = new TopRidesTreadsTask;
    task->mPhase = 0;
    task->mTreads = treads;
    ai->addTask(task);
}

// The treads wait for the top to call them over, then drive the boss path
class TreadsWaitTask : public AITask {
public:
    // 0x80059810: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
};

// 0x8005784C
int TreadsWaitTask::step()
{
    CritterAI* ai = mAI;
    if (mPhase == 1) {
        ai->dropOthers();
        makeGroveBossTreads(ai, "bosspath");
        g_groveBossPlace = 2;
        mPhase = 0;
        return 3;
    }
    if (g_groveBossPlace == 1) {
        mPhase = 1;
    }
    return 3;
}

// 0x80059840
void startTreadsWait(CritterAI* ai)
{
    TreadsWaitTask* task = new TreadsWaitTask;
    task->mPhase = 0;
    ai->addTask(task);
}

// Plays the treads' dust on both treads for some frames
class TreadDustTask : public AITask {
public:
    // 0x800598A0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mPhase;
    /* 0x18 */ const char* mBone;  // the first effect's bone
    /* 0x1C */ const char* mBone2;  // the second's
    /* 0x20 */ int unk20;
    /* 0x24 */ int mFramesLeft;
    /* 0x28 */ int mStartHealth;  // its health when it started
};

// 0x80057910
void startTreadDust(CritterAI* ai, Critter* critter, const char* effect, const char* effect2, const char* bone,
                 const char* bone2, int arg, int frames)
{
    // NON-MATCHING: 26 of 163 instructions differ (ours has 1 fewer), starting before the call to
    // EffectHandle::isEmpty.
    if (g_treadDustRight.isEmpty() && g_treadDustLeft.isEmpty()) {
        TreadDustTask* task = new TreadDustTask;
        task->mPhase = 0;
        Mat matrix;
        PSMTX44Identity(matrix.mValues);
        task->mBone = bone;
        task->mBone2 = bone2;
        if (effect) {
            CellList cells(getThingCell(critter));
            g_treadDustRight.startNamedSim(effect, &cells, 4, static_cast<EffectHost*>(critter), &matrix, -1);
        }
        if (effect2) {
            CellList cells(getThingCell(critter));
            g_treadDustLeft.startNamedSim(effect2, &cells, 4, static_cast<EffectHost*>(critter), &matrix, -1);
        }
        task->unk20 = arg;
        task->mFramesLeft = frames;
        task->mStartHealth = critter->mHealth;
        ai->addTask(task);
    }
}

// 0x80057B9C
int TreadDustTask::step()
{
    Critter* critter = mAI->mCritter;
    Mat matrix;
    char unused[0x60];  // the original's frame has 0x60 bytes of locals after m that no instruction uses
    critter->getTransform(matrix);
    if (mPhase == 0) {
        if (mBone2) {
            g_treadDustLeft.setParentBone(mBone2);
        }
        if (mBone) {
            g_treadDustRight.setParentBone(mBone);
        }
    }
    if (--mFramesLeft < 0 || (critter->mFlags & 4)) {
        mPhase = 2;
    }
    if (mPhase == 2) {
        g_treadDustRight.stop(0);
        g_treadDustLeft.stop(0);
        return 1;
    }
    return 3;
}

void makeVillager(CritterAI* ai, const char* arg);  // the villagers' factory (jackmain/aifactory.cpp)

JACK_BEHAVIOUR("kamidefault", makeKamiDefault);
JACK_BEHAVIOUR("kami_ranged", makeKamiRanged);
JACK_BEHAVIOUR("fish_kami", makeFishKami);
JACK_BEHAVIOUR("fish_kami_new", makeFishKami);
JACK_BEHAVIOUR("fish_kami_message", fishKamiMessage);
JACK_BEHAVIOUR("leaf_kami", makeLeafKami);
JACK_BEHAVIOUR("wood_kami", makeWoodKami);
JACK_BEHAVIOUR("wood_kami_new", makeWoodKami);
JACK_BEHAVIOUR("wood_kami_sniper", makeWoodKamiSniper);
JACK_BEHAVIOUR("wood_kami_new_message", woodKamiMessages);
JACK_BEHAVIOUR("wood_kami_message", woodKamiMessages);
JACK_BEHAVIOUR("fish_kami_lt", makeFishKami);
JACK_BEHAVIOUR("leaf_kami_lt", makeLeafKami);
JACK_BEHAVIOUR("wood_kami_lt", makeWoodKami);
JACK_BEHAVIOUR("kami_jump", makeKamiJump);
JACK_BEHAVIOUR("kami_2", makeKami2);
JACK_BEHAVIOUR("wood_kami_new_lt", makeKami2);
JACK_BEHAVIOUR("termite_flamethrower", makeTermiteFlamethrower);
JACK_BEHAVIOUR("termite_flying", makeTermiteFlying);
JACK_BEHAVIOUR("termite_flamethrower_message", flamethrowerTermiteMessages);
JACK_BEHAVIOUR("grove_boss", makeGroveBoss);
JACK_BEHAVIOUR("grove_boss_treads", makeGroveBossTreads);
JACK_BEHAVIOUR("grove_boss_ouch", makeGroveBossOuch);
JACK_BEHAVIOUR("grove_boss_ouch_message", groveBossOuchMessage);
JACK_BEHAVIOUR("tree_gnome", makeVillager);

EffectHandle g_treadDustRight;
EffectHandle g_treadDustLeft;

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

#include "elem/unk_static88.h"
