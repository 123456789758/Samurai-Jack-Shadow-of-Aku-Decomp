#line 2 "c:/ad/jack/src/jackmain/aigrove.cpp"
// The file name is made up (the original's isn't known).
// The grove's enemies: the kami (fish, leaf and wood, plain and ranged), the termites (flying and
// with a flamethrower), the tree gnome and the grove boss (its top and its treads): behaviour tasks
// of the AI controller, their factories and message handlers. The names are made up, and the
// unmatched functions keep their address names.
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
void* findNodeResource(const char* name, ResourceSet* a);  // a 'node' resource
inline void* findSoundResource(const char* name, ResourceSet* a);  // a 'wave' resource
int getSpeciesDamage(Species* p);  // its damage (jackmain/species.cpp)
void makeTranslation(Mat& m, const Vec& t);
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
extern void* g_pMissionTracker;  // the mission tracker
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

    /* 0x18 */ GunType* unk18;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ AttachedEffect* unk24;
    /* 0x28 */ char unk28[0x8];
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ int unk40;
};

// Where a character was placed
class HomePoint {
public:
    /* 0x00 */ int unk0;
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // its position
};

// The mission tracker's stage of the grove fight
static inline int fn_8004EAC4_inline()
{
    return *(int*)((char*)g_pMissionTracker + 0x4CF0);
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
    /* 0x18 */ SharedVarHandle unk18;
    /* 0x1C */ int mTargetPoint;  // the point it goes to
    /* 0x20 */ int mWay;  // which way, 1 or -1
    /* 0x24 */ int unk24;
    /* 0x28 */ char unk28[0xC];  // the size is 0x34 (new in the original)
};

void fn_8004EAC4(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 44 of 85 instructions differ,
    // starting before the call to __builtin_new.
    TurnOnPlayerTask* t = new TurnOnPlayerTask;
    FixedString<0x104> name(arg);
    char* sp = strchr(name.mText, ' ');
    FixedString<0x104> rest(sp);
    FixedString<0x104> var;
    if (strlen(rest.mText) != 0) {
        strlcpy(var.mText, rest.mText + 1, 0x104);
    }
    t->unk24 = 0;
    t->mTargetPoint = 0;
    (*(name.mText + strlen(name.mText) - strlen(rest.mText))) = 0;
    Path* path;
    if (strlen(name.mText) != 0) {
        path = findPath(name.mText);
    }
    t->mWay = 1;
    ai->mCritter->mAIState = 0;
    t->mPath = path;
    t->unk18.bind(var.mText, 0.0f);
    ai->addTask(t);
}

int TurnOnPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 246 of 690 instructions
    // differ (ours has 2 more), starting before the call to SharedVarHandle::get.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (unk18.get() != 0.0f && c->mAIState == 0) {
        c->mAIState = 1;
        unk24 = 3;
    } else {
        if (unk18.get() == 0.0f && c->mAIState == 1 && unk24 != 6 && unk24 != 8) {
            c->mAIState = 0;
            unk24 = 0;
        }
    }
    Path* path = mPath;
    if (!path) {
        return 1;
    }
    int done;
    switch (unk24) {
    case 0:
        c->playAnim(0x28, 2);
        unk24 = 1;
        return 3;
    case 1:
        if (mTargetPoint < path->getPointCount() && 0 <= mTargetPoint) {
            CellPosition p = mPath->fn_8009F438(mTargetPoint);
            ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 0.4f, p.mPosition, 0);
            mTargetPoint += mWay;
            return 0;
        }
        unk24 = 2;
        return 3;
    case 2: {
        if (mWay < 0) {
            mTargetPoint = 0;
        } else {
            mTargetPoint = path->getPointCount() - 1;
        }
        mWay = -mWay;
        int s = c->mAIState;
        if (s) {
            c->playAnim(0xA8, 4);
            s = 8;
        }
        unk24 = s;
        return 0;
    }
    case 3: {
        Vec f = c->getRotation().getYAxis();
        Vec d = p->mPosition - c->mPosition;
        if (0.0f > fn_vecops_inline(f, d)) {
            if (mWay >= 1) {
                mTargetPoint--;
            } else {
                mTargetPoint++;
            }
        } else {
            unsigned int n = mPath->getPointCount();
            int i = mTargetPoint;
            if (i < n - 1 && 0 < i) {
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
        c->playAnim(0x28, 2);
        unk24 = 4;
        return 0;
    }
    case 4: {
        Vec d = p->mPosition - c->mPosition;
        Quat q = turnTowards(mAI->mCritter->mSpecies->mTurnSpeed, c->getRotation(), d, &done);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        if (done) {
            c->playAnim(0x2A, 2);
            unk24 = 5;
        }
        return 3;
    }
    case 5: {
        Vec pt = path->fn_8009F438(mTargetPoint).mPosition;
        Vec d = pt - c->localToWorld(Vec(0.0f, 0.0f, 0.0f));
        float l = fastSqrt(d.lengthSquared());
        float far = (c->mPosition - pt).lengthSquared();
        if ((pt - p->mPosition).lengthSquared() < far && far > (c->mPosition - p->mPosition).lengthSquared()) {
            d = p->mPosition - c->mPosition;
            l = d.lengthSquared();
        }
        if (l > 0.5f) {
            ai->CritterController::mVelocity = d;
            Vec flat(d.mX, d.mY, 0.0f);
            int turned;
            Quat q = mAI->fn_80044144_inline(c->getRotation(), flat, &turned);
            fn_vecops_inline2(d, mAI->mCritter->mSpecies->mRunSpeed);
            ai->moveWithGravity(q, d, 1, 0);
        } else {
            int n = mPath->getPointCount();
            if (mTargetPoint < n - 1 && 0 < mTargetPoint) {
                mTargetPoint += mWay;
            } else {
                c->playAnim(0xA8, 4);
                unk24 = 8;
            }
        }
        if (fn_vecops_inline3(c->mPosition, p->mPosition) < c->mSpecies->mAttackRadius) {
            c->playAnim(0x84, 4);
            int damage = getSpeciesDamage(c->mSpecies);
            p->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.8f, damage, -1, 0)));
            Vec v = (p->mPosition - c->mPosition).normalized();
            v = v * 10.0f + Vec(0.0f, 0.0f, fastSqrt(600.0f));
            p->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
            unk24 = 6;
            return 3;
        }
        return 3;
    }
    case 6:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk24 = 8;
        c->playAnim(0xA5, 4);
        return 0;
    case 7:
    case 8:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk24 = 3;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ int unk1C;
};

// 0x8004F6D8
int KamiFightTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        unk14 = 1;
        return 3;
    case 1:
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 3:
        unk14 = 4;
    case 4:
        unk14++;
        return 3;
    case 5:
        ai->waitAnim();
        unk14++;
        return 0;
    case 6:
        ai->fightInMelee(0x28, 0x86);
        unk14++;
        return 2;
    }
    return 1;
}

// 0x80058254
void makeKamiDefault(CritterAI* ai, const char* arg)
{
    KamiFightTask* task = new KamiFightTask;
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ float unk1C;
};

// 0x8004F7D0
int RisingKamiTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk14) {
    case 0:
        ai->playAnimAndWait(0x39);
        unk14++;
        return 3;
    case 1:
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 3:
        critter->playAnim(0x38, 4);
        unk14++;
        return 3;
    case 4:
        ai->waitAnim();
        unk14++;
        return 0;
    case 5:
        ai->guardSpot(unk1C, mNear);
        unk14++;
        return 2;
    case 6:
        ai->waitWhilePlayerNear(mNear + 5.0f);
        unk14++;
        return 0;
    case 7:
        ai->dropOthers();
        ai->fn_80047944();
        unk14++;
        return 0;
    case 8:
        ai->waitPlayerAway(mNear);
        unk14 = 5;
        return 0;
    }
    return 3;
}

// Copies the first word of a factory argument (up to and including the space, at most 0x104)
static inline void fn_8004EAC4_word(char* dst, const char* src, unsigned long len)
{
    unsigned long n = 0x104;
    if (n > len) {
        n = len;
    }
    strlcpy(dst, src, n);
}

// 0x80058314
void makeKamiRanged(CritterAI* ai, const char* arg)
{
    RisingKamiTask* task = new RisingKamiTask;
    task->unk14 = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
        const char* sp = strchr(arg, ' ');
        char buf[264];
        fn_8004EAC4_word(buf, arg, sp - arg + 1);
        task->unk1C = atof(sp + 1);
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ float unk1C;
};

int TreeKamiTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    case 2:
        c->playAnim(0x9E, 4);
        unk14++;
        return 3;
    case 3:
        ai->waitAnim();
        unk14++;
        return 0;
    case 4: {
        Vec l(0.0f, c->mScale * 2.05, c->mScale * -8.0f);
        c->fn_800683D4(0.0f, c->localToWorld(l), c->getRotation());
        unk14++;
        return 3;
    }
    case 5:
        c->playAnim(2, 5);
        unk14++;
        return 3;
    case 6:
        ai->guardSpot(unk1C, mNear);
        unk14++;
        return 2;
    case 7:
        ai->waitWhilePlayerNear(mNear + 5.0f);
        unk14++;
        return 0;
    case 8:
        ai->dropOthers();
        ai->fn_80047944();
        unk14++;
        return 0;
    case 9:
        ai->waitPlayerAway(mNear);
        unk14 = 5;
        return 0;
    }
    return 1;
}

// 0x80058414
void makeKamiJump(CritterAI* ai, const char* arg)
{
    TreeKamiTask* task = new TreeKamiTask;
    task->unk14 = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
        const char* sp = strchr(arg, ' ');
        char buf[264];
        fn_8004EAC4_word(buf, arg, sp - arg + 1);
        task->unk1C = atof(sp + 1);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// 0x800584E4
void makeLeafKami(CritterAI* ai, const char* arg)
{
    KamiFightTask* task = new KamiFightTask;
    task->unk14 = 0;
    task->unk1C = 1;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// A bone's position, by value (as in aimonsters.cpp)
static inline Vec fn_8000EBC8_inline(Critter* c, int a)
{
    const WeaponBone& r = c->mWeaponTracker->fn_80087250(a);
    return r.fn_80086B44_inline();
}

// 0x8004FB50
// A kami's fist hit something: hurts the player (or knocks it down, at that stage of the fight)
void kamiFistHit(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = fn_8000EBC8_inline(critter, arg);
    if (hit->mThing->asCritter() == (int)fn_8000E4D0_inline()) {
        float factor = 0.0f;
        int damage = getSpeciesDamage(critter->mSpecies);
        if (critter->mAIState == 3) {
            if (fn_8004EAC4_inline() == 2) {
                fn_8000E4D0_inline()->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
            } else {
                fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, factor, damage, -1, 0)));
            }
        } else {
            fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, factor, damage, -1, 0)));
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

    /* 0x14 */ int unk14;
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
    ai->fn_80005318(critter->getRotation());
    switch (unk14) {
    case 0:
        ai->waitPlayerAway(mNear);
        unk14 = 1;
        return 0;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 2: {
        critter->mAIState = 0;
        int result = randomInt(15);
        if (result == 1) {
            startKamiGrab(ai);
        } else if (result == 2) {
            startBurrow(ai);
        } else if (fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, critter->mPosition) > 3.0f) {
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
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mDuration;  // how long it has rested
};

int KamiPunchTask::step()
{
    // NON-MATCHING: 37 of 155 instructions differ (ours has 2 fewer), starting before the call to
    // turnTowards.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (c->mAIState != 1) {
        switch (unk14) {
        case 0: {
            int done = 0;
            Quat q;
            q = ai->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
            Quat turn;
            Vec mv;
            c->mAnimPlayer->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &turn, 0);
            Vec v = mv * 60.0f;
            turn *= q;
            Mat m;
            turn.toMatrix(m);
            transformPoint(m, v, v);
            ai->CritterController::mVelocity = v;
            ai->moveWithGravity(q, v, 1, 0);
        }
        case 1:
            if (c->mWeaponTracker) {
                c->mWeaponTracker->fn_80086D70(-1, 0);
            }
            if (ai->fn_800063C4()) {
                unk14 = 2;
            }
            return 3;
        case 2:
            mDuration += ai->Task::mManager->mScaledFrameTime;
            if (mDuration > 0.5f) {
                return 1;
            }
            ai->fn_80005318(c->getRotation());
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
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ Stopwatch mSinceStarted;  // since it started
    /* 0x20 */ float mDuration;           // how long it tries
    /* 0x24 */ PadAxis mDrift;
};

int KamiGrabTask::step()
{
    // NON-MATCHING: 77 of 368 instructions differ, starting before the call to
    // MovementController::moveWithGravity.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E4D0_inline();
    Vec unused;  // never used: the original's frame has 16 bytes here
    Vec zero(0.0f, 0.0f, 0.0f);
    if (c->mAIState == 1) {
        return 1;
    }
    if (unk14 != 1) {
        ai->moveWithGravity(c->getRotation(), zero, 1, 0);
    }
    switch (unk14) {
    case 0:
        if (!ai->fn_800063C4()) {
            break;
        }
        c->fn_800696B0();
        c->playAnim(0x86, 2);
        unk14 = 1;
        mSinceStarted.reset();
        mDrift.set(randomInt(-1, 1), randomInt(-1, 1));
        break;
    case 1: {
        if (mSinceStarted.elapsed() > mDuration) {
            c->stopHitEffect();
            ai->playAnim(0x95, 4);
            ai->mCritter->mAIState = 3;
            unk14 = 3;
            break;
        }
        mDrift.mX += randomInt(-40, 40) / 80.0f;
        mDrift.mY += randomInt(-40, 40) / 80.0f;
        Vec d = p->mPosition - c->mPosition;
        fn_vecops_inline6(d);
        zero = ai->CritterController::mVelocity;
        zero = zero + d;
        zero.mX += mDrift.mX * ai->getManager()->mScaledFrameTime;
        zero.mY += mDrift.mY * ai->getManager()->mScaledFrameTime;
        ai->CritterController::mVelocity = zero;
        ai->moveWithGravity(c->getRotation(), zero, 1, 0);
    }
    case 2:
        if (c->mWeaponTracker && c->mWeaponTracker->fn_80086D70(-1, 0) && fn_8004EAC4_inline() < 2 && 0 <= fn_8004EAC4_inline()) {
            if (c->mWeaponTracker->hasHit(-1, p)) {
                Vec d = p->mPosition - c->mPosition;
                int done;
                Quat q = fn_8003F4E4(760.0f, c->getRotation(), d, &done);
                c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
                c->stopHitEffect();
                ai->playAnim(0x95, 4);
                ai->mCritter->mAIState = 3;
                unk14 = 3;
                c->mWeaponTracker->forget(-1);
                break;
            }
            c->mWeaponTracker->forget(-1);
        }
        if ((OSGetTime() - mSinceStarted.unk0) % 30 < 7) {
            c->mWeaponTracker->forget(-1);
        }
        break;
    case 3:
        if (!ai->fn_800063C4()) {
            if (c->mWeaponTracker) {
                c->mWeaponTracker->fn_80086D70(-1, 1);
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
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
};

int RangedKamiTask::step()
{
    // NON-MATCHING: 101 of 379 instructions differ, starting before the call to
    // CritterAI::fn_80047944.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (fn_vecops_inline3(Vec(p->mPosition), c->mPosition) > mNear + 15.0f) {
        return 3;
    }
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14 = 1;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        unk14 = 2;
        return 0;
    case 2:
        ai->facePoint(Vec(p->mPosition));
        unk14 = 3;
        return 0;
    case 3: {
        SweepHit hit;
        if (!sweepSphere(c->mPosition, 0.05f, p->mPosition, &hit)) {
            c->playAnim(0x7B, 4);
            ai->windUpGun(0);
            unk14 = 5;
            return 0;
        }
        Vec pos = c->mPosition;
        int found = 0;
        for (int i = 0; i < 3; i++) {
            float a = randomInt(360) * 0.017453292f;
            Vec d(cosf(a), sinf((float)(randomInt(360) * 0.017453292f)), 0.0f);
            fn_vecops_inline2(d, 0.5f);
            pos = c->mPosition;
            pos = pos + d;
            SweepHit h;
            Vec down(pos.mX, pos.mY, pos.mZ - 2.0f);
            if (sweepSphere(pos, 0.01f, down, &h)) {
                found = 1;
                break;
            }
        }
        unk14 = 0;
        if (found) {
            ai->runTo(c->mSpecies->mWalkSpeed, 0.1f, pos, 1);
            return 0;
        }
        return 3;
    }
    case 5: {
        Vec t = p->mPosition;
        CellPosition m = c->mGuns[0]->unk24->getNodePosition("m_muzzle");
        Vec v((t.mX - m.mPosition.mX) + randomInt(-100, 100) / 70.0f, (t.mY - m.mPosition.mY) + randomInt(-100, 100) / 70.0f,
              (t.mZ - m.mPosition.mZ) + 25.0f + randomInt(-100, 100) / 90.0f);
        Gun* gun = c->mGuns[0].get();
        gun->mProjectileVelocity = Vec(v);
        c->mGuns[0]->mLobbed = 1;
        gun = c->mGuns[0].get();
        gun->fn_v03();
        gun->fn_v05();
        ai->waitAnim();
        unk14 = 6;
        return 0;
    }
    case 6:
        ai->wait(randomInt(3, 5) * 60, 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

// 0x80058884
void makeWoodKamiSniper(CritterAI* ai, const char* arg)
{
    RangedKamiTask* task = new RangedKamiTask;
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mDuration;  // how long it stays down
    /* 0x1C */ Vec mTarget;    // where it comes up
    /* 0x28 */ EffectHandle unk28;
};

int BurrowTask::step()
{
    // NON-MATCHING: 159 of 478 instructions differ, starting before the call to randomInt.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    Quat q;
    if (c->mAIState == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        int found = 0;
        int i = 0;
        do {
            i++;
            float a = randomInt(360) * 0.017453292f;
            Vec d(cosf(a), sinf(randomInt(360) * 0.017453292f), 0.0f);
            fn_vecops_inline2(d, (float)i);
            mTarget = p->mPosition;
            mTarget = mTarget + d;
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
        c->playAnim(0x3A, 4);
        Mat m;
        PSMTX44Identity(m.mValues);
        char name[264];
        name[0] = 0;
        formatFilePath(name, "characters/%s/fx/fx_birth", ai->mCritter->mSpecies->mResourceName);
        {
            CellList cells(getThingCell(c));
            unk28.fn_800FE2E8(name, &cells, 1, static_cast<EffectHost*>(c), &m, -1);
        }
        unk14 = 1;
        return 3;
    }
    case 1:
        if (ai->fn_800063C4()) {
            c->mOpacity = 0.0f;
            c->setFlags(c->mFlags | 0x1000);
            c->setScale(0.0f);
            int frames = (int)(mDuration * 60.0f);
            unk14 = 2;
            ai->wait(frames, 0);
            return 0;
        }
        ai->fn_80005318(c->getRotation());
        return 3;
    case 2: {
        int done;
        Vec d = p->mPosition - mTarget;
        q = fn_8003F4E4(360.0f, c->getRotation(), d, &done);
        c->setScale(c->mSpecies->mDefaultScale);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, mTarget, q);
        c->setFlags(c->mFlags & ~0x1000);
        c->mOpacity = 1.0f;
        c->playAnim(0x38, 4);
        Mat m;
        PSMTX44Identity(m.mValues);
        char name[264];
        name[0] = 0;
        formatFilePath(name, "characters/%s/fx/fx_birth", ai->mCritter->mSpecies->mResourceName);
        {
            CellList cells(getThingCell(c));
            unk28.fn_800FE2E8(name, &cells, 1, static_cast<EffectHost*>(c), &m, -1);
        }
        unk14 = 3;
        c->mAIState = 0;
        return 3;
    }
    case 3: {
        if (ai->fn_800063C4()) {
            return 1;
        }
        Vec t(p->mPosition.mX, p->mPosition.mY, mTarget.mZ);
        int done;
        q = fn_8003F4E4(360.0f, c->getRotation(), t - mTarget, &done);
        ai->moveWithGravity(q, Vec(0.0f, 0.0f, 20.0f), 1, 0);
        return 3;
    }
    }
    return 3;
}

// 0x80058964
void startBurrow(CritterAI* ai)
{
    BurrowTask* task = new BurrowTask;
    task->unk14 = 0;
    ai->mCritter->mAIState = 4;
    task->mDuration = randomInt(1, 3) * 0.5f;
    ai->addTask(task);
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

// The wood kami's messages: sometimes burrows away when the player blocks near it
void fn_80051EE0(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 161 instructions differ
    // (ours has 6 fewer), starting before the call to randomInt.
    Critter* c = ai->mCritter;
    float d = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
    switch (msg[0]) {
    case 0x1D:
        if (msg[2] && d < 4.0f && c->mAIState != 4 && randomInt(10) == 1) {
            startBurrow(ai);
        }
        break;
    case 0x1E:
        if (c->mSpecies->mCanGuard) {
            c->fn_8006B858(0);
        }
        break;
    case 3:
        if (c->mAIState != 4) {
            const HitMessage* hit = (const HitMessage*)msg;
            if (c->unk1B8 == 0) {
                c->takeDamage((int)c->adjustDamage((float)hit->mKind, hit->unk1C));
                c->setKnockback(hit->mDamage);
            } else {
                c->setKnockback(hit->mDamage * 0.25f);
            }
            c->mAIState = 1;
            c->stopHitEffect();
            makeOuch(ai, 0);
        }
        break;
    case 0x28:
        c->setKnockback(*(const float*)&msg[2]);
        startPushedBack(ai, (Critter*)msg[3]);
        break;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ int mLastAttack;
};

int LeafKamiTask::step()
{
    // NON-MATCHING: 32 of 120 instructions differ (ours has 2 fewer), starting before the call to
    // CritterAI::waitPlayerAway.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E4D0_inline();
    c->setScale(0.0f);
    c->mAIState = 0;
    switch (unk14) {
    case 0:
        ai->waitPlayerAway(mNear);
        unk14 = 1;
        mLastAttack = 7;
        return 0;
    case 1: {
        float d = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (2.0f > d && d > 1.0f) {
            if (mLastAttack != 2) {
                unk14 = 2;
                return 3;
            }
            if (randomInt(4) != 1) {
                unk14 = 7;
                return 3;
            }
        } else {
            if (d <= 2.0f || mLastAttack != 2) {
                unk14 = 2;
                return 3;
            }
            if (randomInt(4) != 1) {
                unk14 = 6;
                return 3;
            }
        }
        unk14 = 2;
        return 3;
    }
    case 6:
        mLastAttack = 6;
        unk14 = 2;
        startLeafKamiShot(ai);
        return 3;
    case 2:
        startLeafKamiSwim(ai);
        mLastAttack = 2;
        unk14 = 1;
        return 0;
    case 7:
        startFishKami(ai);
        mLastAttack = 7;
        unk14 = 2;
        return 0;
    }
    return 3;
}

// 0x80058AFC
void makeFishKami(CritterAI* ai, const char* arg)
{
    LeafKamiTask* task = new LeafKamiTask;
    task->unk14 = 0;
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
            critter->takeDamage((int)critter->adjustDamage((float)hit->mKind, hit->unk1C));
            if (0 < critter->mHealth) {
                critter->mFlashTime = 10;
            } else {
                ai->startBreakApart();
            }
        } else {
            if (critter->mAIState == 2) {
                return;
            }
            if (critter->unk1B8 == 0) {
                critter->takeDamage((int)critter->adjustDamage((float)hit->mKind, hit->unk1C));
                critter->setKnockback(hit->mDamage);
            } else {
                critter->setKnockback(hit->mDamage * 0.25f);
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
    case 0x28:
        critter->setKnockback(*(const float*)&msg[2]);
        startPushedBack(ai, (Critter*)msg[3]);
        break;
    }
}

// Reels from a hit, then sinks
class ReelAndSinkTask : public AITask {
public:
    // 0x80058BBC: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x80058BEC
void startReelAndSink(CritterAI* ai)
{
    ReelAndSinkTask* task = new ReelAndSinkTask;
    task->unk14 = 0;
    ai->addTask(task);
}

void startSink(CritterAI* ai);

// 0x80058C4C
int ReelAndSinkTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        ai->mCritter->mAIState = 1;
        makeOuch(ai, 0);
        unk14 = 1;
        return 0;
    case 1:
        startSink(ai);
        unk14 = 2;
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

    /* 0x14 */ int unk14;
};

int RiseTask::step()
{
    // NON-MATCHING: 29 of 292 instructions differ, starting before the call to fn_80149624.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    Vec unused;  // never used: the original's frame has 16 bytes here
    Quat q;
    if (c->mAIState == 1) {
        return 1;
    }
    c->mAIState = 0;
    switch (unk14) {
    case 0: {
        Vec d = p->mPosition - c->mPosition;
        d[2] = 0.0f;
        int done = 0;
        q = turnTowards(360.0f, c->getRotation(), d, &done);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        if (done) {
            c->setScale(c->mSpecies->mDefaultScale);
            c->mOpacity = 1.0f;
            c->setFlags(c->mFlags & ~0x1000);
            ai->fn_80005318(c->getRotation());
            c->playAnim(0x38, 4);
            SweepHit hit;
            if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition + Vec(0.0f, 0.0f, 1.0f), c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &hit)) {
                Mat m;
                makeTranslation(m, hit.mPoint);
                EffectHandle fx;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_birth", (const char*)c->mSpecies);
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                CellList cells2(getThingCell(c));
                fx.setCells(cells2);
                unk14 = 1;
            }
        }
        break;
    }
    case 1:
        if (ai->fn_800063C4()) {
            return 1;
        }
        ai->fn_80005318(c->getRotation());
        break;
    }
    return 3;
}

// 0x80058D10
void startRise(CritterAI* ai)
{
    RiseTask* task = new RiseTask;
    task->unk14 = 0;
    ai->addTask(task);
}

// Sinks into the ground
class SinkTask : public AITask {
public:
    // 0x80058D70: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

int SinkTask::step()
{
    // NON-MATCHING: 19 of 218 instructions differ, starting before the call to sprintf.
    Critter* c = mAI->mCritter;
    Mat unused;  // never used: the original's frame has 64 bytes here
    switch (unk14) {
    case 0: {
        SweepHit hit;
        if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition + Vec(0.0f, 0.0f, 1.0f), c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &hit)) {
            Mat m;
            makeTranslation(m, hit.mPoint);
            EffectHandle fx;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_birth", (const char*)c->mSpecies);
            {
                CellList cells(getThingCell(c));
                fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
            }
            CellList cells2(getThingCell(c));
            fx.setCells(cells2);
        }
        c->playAnim(0x3A, 4);
        c->setFlags(c->mFlags | 0x1000);
        unk14++;
        return 3;
    }
    case 1:
        if (mAI->fn_800063C4()) {
            c->setScale(0.0f);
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
    task->unk14 = 0;
    ai->addTask(task);
}

// The leaf kami's shot: comes up, spits at the player (twice) if it is level with it, sinks
class LeafKamiShotTask : public AITask {
public:
    // 0x80059970: the implicit constructor
    // 0x80058E00: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mPlayerOnSomething;  // the player stands on something
    /* 0x1C */ SweepHit unk1C;
    /* 0x68 */ SweepHit unk68;
};

int LeafKamiShotTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 226 of 595 instructions differ
    // (ours has 1 fewer), starting before the call to sweepCritter.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (c->mAIState == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        SweepHit hit;
        Vec down = c->mPosition - Vec(0.0f, 0.0f, 1.0f);
        if (sweepCritter(c, ai->mCritter->mSpecies->mBaseCollisionRadius, c->mPosition, down, &hit, 0x10) && hit.mThing->asCritter()) {
            return 1;
        }
        startRise(ai);
        unk14 = 1;
        return 0;
    }
    case 1: {
        Vec from = p->mPosition + Vec(0.0f, 0.0f, 1.0f);
        Vec to = p->mPosition - Vec(0.0f, 0.0f, 2.0f);
        if (!fn_80149624((BoxTree*)g_sim->things, p, from, to, 0.0f, 0.05f, 0.5f, 0x100, &unk68)) {
            unk14 = 6;
            return 3;
        }
        mPlayerOnSomething = 1;
        if (fabsf(c->mPosition.mZ - p->mPosition.mZ) <= 3.0f) {
            SweepHit hit;
            if (!sweepCritter(c, 0.01f, c->mPosition, p->mPosition, &hit, 0x10) || hit.mThing == p) {
                c->playAnim(0x7C, 4);
                if (c->mSpecies->mChargeLengths[0]) {
                    c->mGuns[0]->windUp();
                }
                fn_80149624((BoxTree*)g_sim->things, c, c->mPosition, c->mPosition - Vec(0.0f, 0.0f, 1.5f), 0.0f, 0.05f, 0.1f, 0x100, &unk1C);
                unk14 = 2;
                return 0;
            }
        }
        unk14 = 7;
        return 3;
    }
    case 2: {
        int frame = c->mSpecies->mChargeLengths[0];
        if (frame && c->mAnimPlayer->getTime() * 60.0f < (float)frame) {
            int done = 0;
            Vec d = p->mPosition - c->mPosition;
            d.mZ = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
            return 3;
        }
        unk14 = 3;
        return 3;
    }
    case 3: {
        CellPosition m = c->mGuns[0]->unk24->getNodePosition("m_muzzle");
        if (mPlayerOnSomething) {
            Vec d = p->mPosition - m.mPosition;
            fn_vecops_inline2(d, c->mGuns[0]->unk18->mSpeed);
            d.mZ = 0.0f;
            c->mGuns[0]->mProjectileVelocity = Vec(d);
            m.mPosition.mZ = unk1C.mPoint.mZ;
            if (fabs(unk1C.mPoint.mZ) < 7.26294) {
                Gun* gun = c->mGuns[0].get();
                gun->fireFrom(&m);
                gun->fn_v05();
            }
            unk14 = 4;
            return 3;
        }
        unk14 = 7;
        return 3;
    }
    case 4: {
        if (!ai->fn_800063C4()) {
            return 3;
        }
        SweepHit hit;
        if (!(!sweepCritter(c, 0.01f, c->mPosition, p->mPosition, &hit, 0x10) || hit.mThing == p)) {
            unk14 = 7;
            return 3;
        }
        c->playAnim(0x7D, 4);
        unk14 = 5;
        return 3;
    }
    case 5: {
        int frame = c->mSpecies->mChargeLengths[1];
        if (frame && c->mAnimPlayer->getTime() * 60.0f < (float)frame) {
            int done = 0;
            Vec d = p->mPosition - c->mPosition;
            d.mZ = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
            return 3;
        }
        CellPosition m = c->mGuns[0]->unk24->getNodePosition("m_muzzle");
        Vec d = p->mPosition - m.mPosition;
        fn_vecops_inline2(d, c->mGuns[0]->unk18->mSpeed);
        d.mZ = 0.0f;
        c->mGuns[0]->mProjectileVelocity = Vec(d);
        m.mPosition.mZ = unk1C.mPoint.mZ;
        if (fabs(unk1C.mPoint.mZ) < 7.26294) {
            Gun* gun = c->mGuns[0].get();
            gun->fireFrom(&m);
            gun->fn_v05();
        }
        unk14 = 6;
        return 3;
    }
    case 6:
        if (ai->fn_800063C4()) {
            c->playAnim(2, 2);
            ai->wait(randomInt(0x1E, 0x3C), 0);
            unk14 = 7;
            return 0;
        }
        return 3;
    case 7:
        startSink(ai);
        unk14 = 8;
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
    task->unk14 = 0;
    ai->mCritter->mAIState = 4;
    task->mPlayerOnSomething = 0;
    ai->addTask(task);
}

// The fish kami: comes up, snaps at the player for a while (rippling the water), sinks
class FishKamiTask : public AITask {
public:
    // 0x80058E8C: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Stopwatch mSinceRipple;  // since the last ripple
};

int FishKamiTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 183 of 497 instructions differ
    // (ours has 3 more), starting before the call to sweepCritter.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (c->mAIState == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        SweepHit hit;
        Vec down = c->mPosition - Vec(0.0f, 0.0f, 1.0f);
        if (sweepCritter(c, ai->mCritter->mSpecies->mBaseCollisionRadius, c->mPosition, down, &hit, 0x10) && hit.mThing->asCritter()) {
            Vec d = hit.mPoint - hit.mThing->mPosition;
            fn_vecops_inline2(d, ai->mCritter->mSpecies->mBaseCollisionRadius);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition + d, c->getRotation());
        }
        startRise(ai);
        unk14 = 1;
        return 0;
    }
    case 1:
        mSinceRipple.reset();
        c->playAnim(0x85, 4);
        unk14 = 3;
        return 3;
    case 3: {
        int done = 0;
        Vec d = p->mPosition - c->mPosition;
        d[2] = 0.0f;
        Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        if (fn_80042154(ai)) {
            int damage = getSpeciesDamage(c->mSpecies);
            p->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.0f, damage, -1, 0)));
        }
        if (ai->fn_800063C4()) {
            unk14 = 5;
            startSink(ai);
            return 0;
        }
        if (fn_vecops_inline3(p->mPosition, c->mPosition) < 7.0f) {
            SweepHit hit;
            Vec from = c->mPosition + Vec(0.0f, 0.0f, 1.0f);
            if (fn_80149624((BoxTree*)g_sim->things, c, from, c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.05f, 0.5f, 0x100, &hit) &&
                mSinceRipple.elapsed() > randomInt(15) / 20.0f + 0.5f) {
                mSinceRipple.reset();
                Mat m;
                makeTranslation(m, hit.mPoint);
                EffectHandle fx;
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8("fx/fx_ripple", &cells, 0, 0, &m, -1);
                }
                fx.stop(0);
                CellList cells2(getThingCell(c));
                fx.setCells(cells2);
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
    task->unk14 = 0;
    ai->mCritter->mAIState = 3;
    ai->addTask(task);
}

// The leaf kami's swim: drifts about in the water for a while, near the player or back home,
// bubbling
class LeafKamiSwimTask : public AITask {
public:
    // 0x80058F34: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ Stopwatch mSinceBubbles;  // since the last bubbles
    /* 0x20 */ Stopwatch mSinceStarted;  // since it started
    /* 0x28 */ float mDuration;           // how long it swims
    /* 0x2C */ PadAxis mDrift;
    /* 0x34 */ int mTowardsPlayer;             // else away
    /* 0x38 */ EffectHandle unk38;
};

// Clamps x into [-k, k]
static inline void fn_80053DBC_inline(float& x, float k)
{
    float r = -k;
    if (x > -k) {
        r = k;
        if (x < k) {
            r = x;
        }
    }
    x = r;
}

int LeafKamiSwimTask::step()
{
    // NON-MATCHING: the original's first `return 1` jumps into case 1's copy (cross-jumped), and
    // its cell list pushes have no null test
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E4D0_inline();
    Vec unused;  // never used: the original's frame has 16 bytes here
    c->setScale(0.0f);
    if (c->mAIState == 1) {
        return 1;
    }
    switch (unk14) {
    case 0:
        unk14 = 1;
        c->mAIState = 0;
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
        fn_80053DBC_inline(mDrift.mX, 2.0f);
        fn_80053DBC_inline(mDrift.mY, 2.0f);
        Vec d;
        Vec v;
        SweepHit water;
        if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition + Vec(0.0f, 0.0f, 1.0f), c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &water)) {
            d = p->mPosition - c->mPosition;
            fn_vecops_inline6(d);
            v = ai->CritterController::mVelocity;
            v = v + (mTowardsPlayer ? d : -d);
            v.mX += mDrift.mX * ai->getManager()->mScaledFrameTime;
            v.mZ = 0.0f;
            v.mY += mDrift.mY * ai->getManager()->mScaledFrameTime;
            if (fn_vecops_inline3(p->mPosition, c->mPosition) < 10.0f &&
                mSinceBubbles.elapsed() > (randomInt(25) + 2.2f) / (fabsf(v.mX) + fabsf(v.mY) + 1.0f)) {
                mSinceBubbles.reset();
                Mat m;
                makeTranslation(m, water.mPoint);
                EffectHandle fx;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_bubbles", (const char*)c->mSpecies);
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                CellList cells2(getThingCell(c));
                fx.setCells(cells2);
            }
        } else {
            HomePoint* h = (HomePoint*)c->mOwner.mList;
            if (h) {
                d = h->fn_v01(0) - c->mPosition;
            } else {
                d = ai->CritterController::mVelocity;
            }
            fn_vecops_inline6(d);
            v = -ai->CritterController::mVelocity;
            v = v + d;
            v.mX -= mDrift.mX * ai->getManager()->mScaledFrameTime;
            v.mY -= mDrift.mY * ai->getManager()->mScaledFrameTime;
            v.mZ = 0.0f;
        }
        fn_80053DBC_inline(v.mX, 12.0f);
        fn_80053DBC_inline(v.mY, 12.0f);
        Vec step = v;
        fn_vecops_inline2(step, 0.7f);
        if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition, c->mPosition + step, 0.0f, 0.7f, 0.1f, 0x2010, &water)) {
            v.set(0.0f, 0.0f, 0.0f);
        }
        ai->CritterController::mVelocity = v;
        ai->fn_80005404(ai->getManager()->mScaledFrameTime, c->getRotation(), v, 1, 0);
        return 3;
    }
    }
    return 3;
}

// 0x80058F84
void startLeafKamiSwim(CritterAI* ai)
{
    LeafKamiSwimTask* task = new LeafKamiSwimTask;
    task->unk14 = 0;
    task->mDuration = randomInt(2, 5) / 3.0f;
    task->mTowardsPlayer = randomInt(4) != 0;
    ai->addTask(task);
}

// Breathes fire from both guns for some frames, with its sound
class BreatheFireTask : public AITask {
public:
    ~BreatheFireTask();
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mFramesLeft;
    /* 0x1C */ Sound* unk1C;
    /* 0x20 */ void* unk20;
    /* 0x24 */ EffectHandle unk24;
    /* 0x30 */ EffectHandle unk30;
};

int BreatheFireTask::step()
{
    // NON-MATCHING: 92 of 330 instructions differ (ours has 3 fewer), starting before the call to
    // PSMTX44Identity.
    Critter* c = mAI->mCritter;
    if (unk14 == 0) {
        Mat m;
        PSMTX44Identity(m.mValues);
        {
            CellList cells(getThingCell(c));
            unk24.fn_800FE2E8("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<EffectHost*>(c), &m, -1);
        }
        {
            CellList cells(getThingCell(c));
            unk30.fn_800FE2E8("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<EffectHost*>(c), &m, -1);
        }
        unk30.setParentBone("m_gun");
        unk24.setParentBone("m_gun_2");
        c->mGuns[0]->toBarrelBone(1);
        c->mGuns[1]->toBarrelBone(2);
        unk14++;
    }
    if (unk14 == 1) {
        if (unk1C) {
            if (unk1C->is3D()) {
                unk1C->setPosition(c->mPosition);
            }
            if (!unk1C->isPlaying()) {
                unk1C->play();
            }
        }
        CellPosition m = c->mGuns[0]->unk24->getNodePosition("m_muzzle");
        Vec f = c->getRotation().getYAxis();
        fn_vecops_inline2(f, c->mGuns[0]->unk18->mSpeed);
        c->mGuns[0]->mProjectileVelocity = Vec(f);
        Gun* gun = c->mGuns[0].get();
        gun->fn_v03();
        gun->fn_v05();
        m.mPosition = c->mGuns[1]->unk24->getNodePosition("m_muzzle").mPosition;
        c->mGuns[1]->mProjectileVelocity = Vec(f);
        gun = c->mGuns[1].get();
        gun->fn_v03();
        gun->fn_v05();
        if (--mFramesLeft < 0) {
            unk14++;
        }
    } else if (unk14 == 2) {
        unk24.stop(0);
        unk30.stop(0);
        if (unk1C) {
            unk1C->stop();
            unk1C->releaseWhenDone();
        }
        return 1;
    }
    return 3;
}

// 0x80059060
void fn_80059060(CritterAI* ai, int frames)
{
    BreatheFireTask* task = new BreatheFireTask;
    task->mFramesLeft = frames;
    task->unk14 = 0;
    task->unk1C = 0;
    if (strcmp((const char*)ai->mCritter->mSpecies, "termite_flamethrower") == 0) {
        task->unk20 = findSoundResource("characters/termite_flamethrower/sounds/attack_01", 0);
        if (task->unk20) {
            task->unk1C = createSound((const SoundData*)task->unk20, 0x30, 0);
        }
    }
    ai->addTask(task);
}

// 0x80059124
BreatheFireTask::~BreatheFireTask()
{
    if (unk1C) {
        unk1C->stop();
        unk1C->releaseWhenDone();
    }
    unk14 = 0;
}

// "termite_flamethrower": waits for the player, faces it, burns it, now and then runs at it
class TermiteFlamethrowerTask : public AITask {
public:
    // 0x800591D4: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
    /* 0x1C */ int mDuration;    // how long it burns
};

// 0x80054DA4
int TermiteFlamethrowerTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 3:
        critter->playAnim(0x85, 2);
        ai->waitRandom(0x1E, 0x3C);
        unk14++;
        return 3;
    case 4:
        mDuration = randomInt(0xB4, 0x168);
        fn_80059060(ai, mDuration + 0x78);
        unk14++;
        return 2;
    case 5:
        ai->wait(0x78, 0);
        unk14++;
        return 3;
    case 6:
        ai->startRunAtPlayer(2.0f, 0x86, 1);
        unk14++;
        return 2;
    case 7:
        ai->wait(mDuration, 0);
        unk14++;
        return 3;
    case 8:
        ai->wait(0x3C, 0);
        unk14++;
        return 3;
    case 9:
        ai->dropOthers();
        unk14 = 2;
        return 3;
    }
    return 3;
}

// 0x80059204
void makeTermiteFlamethrower(CritterAI* ai, const char* arg)
{
    TermiteFlamethrowerTask* task = new TermiteFlamethrowerTask;
    task->unk14 = 0;
    if (strlen(arg) != 0) {
        task->mNear = atof(arg);
    } else {
        task->mNear = 20.0f;
    }
    ai->addTask(task);
}

// The flamethrower termite's messages: a hit from behind blows its tank up
void fn_80054FE8(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger, which moves every stack
    // offset.
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    switch (msg[0]) {
    case 0x1D:
        if (c->mSpecies->mCanGuard) {
            c->fn_8006B858(1);
        }
        break;
    case 0x1E:
        if (c->mSpecies->mCanGuard) {
            c->fn_8006B858(0);
        }
        break;
    case 3: {
        const HitMessage* hit = (const HitMessage*)msg;
        if (c->fn_8006B860() == 0) {
            if (c->unk1B8 == 0) {
                c->takeDamage((int)c->adjustDamage((float)hit->mKind, hit->unk1C));
                c->setKnockback(hit->mDamage);
                Vec f = c->getRotation().getYAxis();
                Vec d = p->mPosition - c->mPosition;
                if (fn_vecops_inline(f, d) < 0.0f) {
                    if (hit->unk1C != 1) {
                        if (c->mHealth) {
                            return;
                        }
                        if (c->mFlags & 0x1000000) {
                            return;
                        }
                    }
                    ai->dropOthers();
                    ai->startBreakApart();
                    char name[256];
                    sprintf(name, "characters/%s/fx/fx_explode", (const char*)c->mSpecies);
                    CellPosition at(c->localToWorld(Vec(0.0f, 0.0f, 0.0f)), getThingCell(c));
                    DamageZone::fn_8006F780(name, &at, c, 0, g_identity, 10.0f, 0.8f, 1.0f, 1.0f)->fn_8006EC50();
                    return;
                }
                if (c->mHealth == 0 && !(c->mFlags & 0x1000000)) {
                    ai->dropOthers();
                    ai->startBreakApart();
                    return;
                }
            } else {
                c->setKnockback(hit->mDamage * 0.25f);
            }
            makeOuch(ai, 0);
        } else {
            startAnimTowardsPlayer(ai, ai->fn_80005A98(0xCF, 0), 5, 1.0f);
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

    /* 0x14 */ int unk14;
    /* 0x18 */ float mNear;  // how near
};

// 0x800552FC
int TermiteFlyingTask::step()
{
    CritterAI* ai = mAI;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->waitPlayerAway(mNear);
        unk14++;
        return 0;
    case 2:
        ai->guardSpot(mNear * 0.5f, mNear);
        unk14++;
        return 2;
    case 3:
        ai->waitWhilePlayerNear(mNear + 5.0f);
        unk14++;
        return 0;
    case 4:
        ai->dropOthers();
        ai->fn_80047944();
        unk14++;
        return 0;
    case 5:
        ai->waitPlayerAway(mNear);
        unk14 = 2;
        return 0;
    }
    return 3;
}

// 0x800592C4
void makeTermiteFlying(CritterAI* ai, const char* arg)
{
    TermiteFlyingTask* task = new TermiteFlyingTask;
    task->unk14 = 0;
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

    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
};

int TreadsRunOverTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 136 of 309 instructions
    // differ (ours has 2 more), starting before the call to sweepCritter.
    Critter* c = mAI->mCritter;
    Critter* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(c->mPosition, p->mPosition);
    if (d < (c->getRadius() + p->getRadius()) + 1.75) {
        SweepHit hit;
        Vec b = c->localToWorld(Vec(-1.24f, 2.657f, 1.568f));
        if (sweepCritter(c, 1.0f, c->localToWorld(Vec(1.24f, 2.657f, 1.568f)), b, &hit, 0x10)) {
            Critter* o = (Critter*)hit.mThing;
            if (o == fn_8000E4D0_inline() && o->mAnim != 99 && o->mAnim != 0x57 && o->unk1B8 == 0) {
                int damage = getSpeciesDamage(c->mSpecies);
                fn_8000E4D0_inline()->handleMessage(tempPtr(SenderMessage(0x2A, c)));
                fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.8f, damage, -1, 0)));
                Vec v = fn_8000E4D0_inline()->mPosition - c->mPosition;
                v = c->worldToLocal(v);
                v.mY = fabsf(v.mY);
                v = c->localToWorld(v) - c->mPosition;
                v[2] = 0.0f;
                fn_vecops_inline6(v);
                Vec push = v * 16.0f;
                push.mZ = fastSqrt(1000.0f);
                // the knockback names the player as its own sender
                fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(fn_8000E4D0_inline(), push, 0)));
            }
        }
    }
    return 3;
}

// 0x80059384
void startTreadsRunOver(CritterAI* ai)
{
    TreadsRunOverTask* task = new TreadsRunOverTask;
    task->unk14 = 0;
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
    /* 0x1C */ int unk1C;
    /* 0x20 */ int mLobs;  // lobs it
    /* 0x24 */ int mGun;  // which gun
    /* 0x28 */ int mAnim;
    /* 0x2C */ int mMode;
    /* 0x30 */ Vec mShotVelocity;
};

int BossTopShootTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 152 of 430 instructions differ
    // (ours has 14 more), starting before the call to Critter::playAnim.
    Critter* c = mAI->mCritter;
    if (unk1C == 0) {
        c->playAnim(mAnim, mMode);
        unk1C++;
    }
    if (unk1C == 1) {
        mAI->windUpGun(0);
        unk1C++;
        return 0;
    }
    if (unk1C == 2) {
        if (mGun == 1) {
            void* s = findSoundResource("characters/grove_boss_top/sounds/fx_projectile_sfx", 0);
            if (s) {
                playSoundOnce((const SoundData*)s, 0x20, 0, c->mPosition);
            }
        }
        if (c->mGuns[mGun].get()) {
            CellPosition m = c->mGuns[mGun]->unk24->getNodePosition("m_muzzle");
            Critter* target = mTarget.get();
            if (target) {
                if (mLobs != 0) {
                Vec w = c->localToWorld(Vec(0.0f, 30.0f, 60.0f));
                mShotVelocity = w - m.mPosition;
                Critter* p = fn_8000E4D0_inline();
                Vec v = p->getVelocity();
                Vec aim = p->mPosition + v * 2.0f;
                float r = fn_vecops_inline3(aim, c->mPosition);
                fn_vecops_inline2(mShotVelocity, fastSqrt(fabsf(r) * 50.0f / 0.95f));
            } else {
                mShotVelocity = mTarget.get()->mPosition - m.mPosition;
                fn_vecops_inline2(mShotVelocity, c->mGuns[mGun]->unk18->mSpeed);
            }
            } else {
                Vec l = c->worldToLocal(m.mPosition);
                Vec w = c->localToWorld(Vec(l.mX, 30.0f, l.mZ));
                mShotVelocity = w - m.mPosition;
                fn_vecops_inline2(mShotVelocity, c->mGuns[mGun]->unk18->mSpeed);
            }
            Gun* gun = c->mGuns[mGun].get();
            gun->mProjectileVelocity = Vec(mShotVelocity);
            if (mLobs) {
                c->mGuns[mGun]->mLobbed = 1;
            }
            gun = c->mGuns[mGun].get();
            gun->fn_v03();
            gun->fn_v05();
            if (mLobs == 0) {
                unk1C = 3;
            }
        }
    }
    if (11 >= (unk1C - 3)) {
        mShotVelocity.mX += randomInt(-300, 300) / 100.0f;
        mShotVelocity.mZ += randomInt(-150, 0) / 100.0f;
        Gun* gun = c->mGuns[mGun].get();
        gun->mProjectileVelocity = Vec(mShotVelocity);
        gun = c->mGuns[mGun].get();
        gun->fn_v03();
        gun->fn_v05();
        unk1C++;
        return 3;
    }
    mAI->waitAnim();
    return 1;
}

// 0x80059458
void fn_80059458(CritterAI* ai, Critter* target, int anim, int mode, int gun, int lob)
{
    BossTopShootTask* task = new BossTopShootTask;
    task->mTarget.attach(target);
    task->mLobs = lob;
    task->unk1C = 0;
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
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && msg[7] != 0x20 && critter->unk1B8 == 0) {
        critter->unk1B8 = 1;
        critter->mHonor = (float)msg[6];
        critter->setKnockback(0.0f);
        critter->setLastHit((const Vec*)&msg[2], 0);
        makeGroveBossOuch(ai, 0);
    }
}

// "grove_boss_ouch": a hit on its weak spot showers sparks and hurts it
class GroveBossOuchTask : public AITask {
public:
    // 0x80059608: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

int GroveBossOuchTask::step()
{
    // NON-MATCHING: ours calls CritterAI::waitAnim where the original inlines it; the
    // original's stack frame is 0x28 bytes smaller; an if/else is laid out the other way round; 76
    // of 183 instructions differ (ours has 8 more), starting before the call to
    // Critter::getLastHit.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk14) {
    case 0:
        unk14 = 1;
    case 1: {
        if (c->mHonor < 21.0f) {
            g_groveBossHits++;
        }
        Vec at;
        c->getLastHit(&at, 0);
        Vec l = c->worldToLocal(at);
        if (l.mY < 1.0f && fabsf(l.mX) < 1.0f) {
            g_weakSpotHits++;
            c->playAnim(0x72, 4);
            c->takeDamage(1000);
            Mat t;
            makeTranslation(t, at);
            Quat q = c->getRotation();
            Quat r;
            r.mX = q.mY;
            r.mY = -q.mX;
            r.mZ = q.mW;
            r.mW = -q.mZ;
            Mat m;
            r.toMatrix(m);
            PSMTX44Concat(m.mValues, t.mValues, m.mValues);
            EffectHandle fx;
            {
                CellList cells(getThingCell(c));
                fx.fn_800FE22C("characters/grove_boss_top/fx/fx_spark_shower", &cells, 3, 0, &m, getMainScheduler(), 5);
            }
            if (g_weakSpotHits < 3) {
                unk14++;
                ai->waitAnim();
                unk14++;
                return 0;
            }
            return 1;
        }
        return 1;
    }
    case 2:
        ai->waitAnim();
        unk14++;
        return 0;
    case 3:
        c->unk1B8 = 1;
        return 1;
    }
    return 1;
}

// 0x80059638
void makeGroveBossOuch(CritterAI* ai, const char* arg)
{
    GroveBossOuchTask* task = new GroveBossOuchTask;
    task->unk14 = 0;
    ai->addTask(task);
}

// "grove_boss": the boss's top. It brings its treads, rides them, turns and shoots at the
// player, drops its guard to be hit on the trunk, and gives way after three rounds
class GroveBossTask : public AITask {
public:
    // 0x80059698: the implicit destructor
    virtual int step();

    /* 0x014 */ int unk14;
    /* 0x018 */ char unk18[0x4];
    /* 0x01C */ Path* unk1C;
    /* 0x020 */ char unk20[0xC];
    /* 0x02C */ int mShootSide;          // which side it shoots from
    /* 0x030 */ int mShellsLeft;          // lobbed shells left
    /* 0x034 */ char mEngineEffect[0x64];   // without the round
    /* 0x098 */ char mRoundEngineEffect[0x64];   // and with it
    /* 0x0FC */ int mRound;
    /* 0x100 */ int mOpenFrames;         // frames it stays open
    /* 0x104 */ Critter* mTreads;
    /* 0x108 */ SharedVarHandle unk108;
    /* 0x10C */ SharedVarHandle unk10C;
    /* 0x110 */ int unk110;
};

void startTopRidesTreads(CritterAI* ai, Critter* treads);

// 0x80056204
void makeGroveBoss(CritterAI* ai, const char* arg)
{
    GroveBossTask* const task = new GroveBossTask;
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1000);
    task->unk14 = 0;
    task->unk1C = findPath(arg);
    task->mShootSide = -1;
    task->unk110 = 500;
    task->mShellsLeft = 0;
    sprintf(task->mEngineEffect, "%s", "characters/grove_boss_top/fx/fx_engine_");
    task->mRound = 1;
    task->unk108.bind("groveenemiesnode", 0.0f);
    task->unk10C.bind("grovestartnode", 0.0f);
    task->mTreads = 0;
    g_groveBossHits = 0;
    g_groveBossPlace = 0;
    ai->addTask(task);
}

static inline Vec fn_8004EAC4_inline4(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

int GroveBossTask::step()
{
    // NON-MATCHING: an if/else is laid out the other way round; 89 of 768 instructions differ (ours
    // has 4 fewer), starting before the call to _._15Struct_8006C170.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (3 < mRound) {
        goto dead;
    }
    switch (unk14) {
    case 0: {
        c->unk1B8 = 1;
        ai->unk7C = 1;
        sprintf(mRoundEngineEffect, "%s%d", mEngineEffect, mRound);
        CritterDesc d;
        d.mSpecies = loadSpecies("grove_boss_treads");
        d.mName = "grove_boss_treads bosspath";
        d.mOwner = c->mOwner.mList;
        d.mOwnerIndex = c->mOwnerIndex;
        d.unk38 = 0;
        d.mRotation = c->getRotation();
        Vec pos = c->getCenter();
        pos.mZ -= 3.9f;
        d.mPosition = pos;
        d.mCell = c->mZone;
        mTreads = d.make(0);
        mTreads->unk1B8 = 1;
        unk14++;
        return 3;
    }
    case 1:
        startTopRidesTreads(ai, mTreads);
        unk14++;
        return 2;
    case 2:
        c->playAnim(2, 2);
        ai->wait(300, 0);
        unk14++;
        return 0;
    case 3:
        startTreadsRunOver(ai);
        unk14++;
        return 2;
    case 4:
        if (mShellsLeft != 0) {
            ai->fn_80044144(0.0f, 1.9f, 1);
        } else {
            Critter* p = fn_8000E4D0_inline();
            float r = fn_vecops_inline3(c->mPosition, p->mPosition);
            Vec d = p->mPosition - c->mPosition;
            float a = asinf(2.0 / r);
            if (mShootSide < 0) {
                Quat q = rotationFromAngles(a, 0.0f, 0.0f);
                d = fn_8004EAC4_inline4(q, d);
                ai->facePoint(c->mPosition + d);
            } else {
                Quat q = rotationFromAngles(-a, 0.0f, 0.0f);
                d = fn_8004EAC4_inline4(q, d);
                ai->facePoint(c->mPosition + d);
            }
        }
        unk14 = 5;
        return 0;
    case 5: {
        int side = mShootSide;
        mShootSide = -side;
        if (mShellsLeft != 0) {
            mShellsLeft--;
            c->mGuns[0]->toBarrelBone(1);
            fn_80059458(ai, fn_8000E4D0_inline(), 0x7C, 4, 0, 1);
        } else {
            if (side >= 1) {
                c->mGuns[1]->toBarrelBone(2);
                fn_80059458(ai, 0, 0x7E, 4, 1, 0);
            } else {
                c->mGuns[1]->toBarrelBone(3);
                fn_80059458(ai, 0, 0x7D, 4, 1, 0);
            }
            if (23.0f < fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
                mShellsLeft = mRound;
            }
        }
        unk14++;
        return 3;
    }
    case 6:
        c->playAnim(2, 2);
        unk14++;
    case 7:
        if (mShellsLeft != 0) {
            ai->waitAnim();
            unk14 = 4;
        } else {
            ai->waitRandom((60 / mRound) / 2, (4 - mRound) * 30);
            unk14++;
        }
        return 3;
    case 8:
        if (fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition) < c->mSpecies->mAttackRadius) {
            g_groveBossPlace = 1;
            unk14 = 9;
        } else {
            unk14 = 4;
        }
        return 3;
    case 9:
        ai->fn_80044144(270.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 10:
        c->playAnim(3, 2);
        if (g_groveBossPlace != 4) {
            return 3;
        }
        ai->waitAnim();
        unk14++;
        return 3;
    case 11:
        g_groveBossPlace = 5;
        ai->dropOthers();
        startTopRidesTreads(ai, mTreads);
        unk14++;
        return 2;
    case 12:
        startTreadsRunOver(ai);
        unk14++;
        return 2;
    case 13:
        c->playAnim(0x2A, 2);
        unk14 = 0x10;
    case 0x10:
        if (g_groveBossPlace != 6) {
        } else {
            unk14++;
        }
        return 3;
    case 0x11:
        ai->fn_800432F8(c, 0, mRoundEngineEffect, 0, "m_trunk", 1, 0xF0);
        unk14++;
        return 2;
    case 0x12:
        c->unk1B8 = 0;
        c->playAnim(4, 2);
        mOpenFrames = 180;
        unk14++;
    case 0x13:
        if (c->mAnim == 0x72) {
            unk14 = 0x16;
        }
        if (0 < --mOpenFrames) {
        } else {
            unk14 = 0x14;
        }
        return 3;
    case 0x14:
        c->unk1B8 = 1;
        c->playAnim(0x37, 4);
        ai->waitAnim();
        unk14++;
        return 0;
    case 0x15:
        g_groveBossPlace = 0;
        unk14 = 4;
        return 0;
    case 0x16: {
        c->unk1B8 = 1;
        if (3 < ++mRound) {
        dead:
            ai->startBreakApart();
            if (mTreads) {
                mTreads->fn_v22(1);
            }
            return 0;
        }
        sprintf(mRoundEngineEffect, "%s%d", mEngineEffect, mRound);
        if (unk108.get() == 0.0f) {
            unk108.set(1.0f);
        }
        const char* fx;
        if (mRound == 1) {
            fx = "characters/grove_boss_top/fx/fx_smoke_small";
        } else {
            if (mRound == 2) {
            fx = "characters/grove_boss_top/fx/fx_smoke_large";
        } else {
            unk14 = 0x14;
            return 3;
        }
        }
        ai->fn_800432F8(c, 0, fx, 0, "m_trunk", 1, 10000);
        unk14 = 0x14;
        return 2;
    }
    }
    return 3;
}

void fn_80057910(CritterAI* ai, Critter* c, const char* fx, const char* fx2, const char* bone,
                 const char* bone2, int a, int frames);
void startTreadsWait(CritterAI* ai);

// "grove_boss_treads": drive along their path, chase the player round, and when the top is
// open run at the player
class GroveBossTreadsTask : public AITask {
public:
    // 0x800596C8: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ Vec mTarget;  // where it charges to
    /* 0x28 */ Path* mPath;
};

int GroveBossTreadsTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 221 of 538 instructions
    // differ (ours has 13 fewer), starting before the call to CritterAI::fn_80047944.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (g_groveBossPlace == 2) {
        unk14 = 7;
    }
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 1: {
        CellPosition pt = mPath->fn_8009F438(0);
        ai->runTo(mAI->mCritter->mSpecies->mWalkSpeed, 1.0f, pt.mPosition, 0);
        unk14++;
        return 0;
    }
    case 2:
        startTreadsWait(ai);
        unk14++;
        return 2;
    case 3:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 4:
        if (g_treadDustRight.isEmpty() && g_treadDustLeft.isEmpty()) {
            fn_80057910(ai, c, "characters/grove_boss_treads/fx/fx_tread_dust",
                        "characters/grove_boss_treads/fx/fx_tread_dust", "R_tread", "L_tread", 0, 360);
            unk14++;
            return 2;
        }
        unk14++;
    case 5: {
        Vec p = fn_8000E4D0_inline()->mPosition;
        Vec a = p - c->mPosition;
        a[2] = 0.0f;
        const CellPosition& home = mPath->fn_8009F438(0);
        Vec b = home.mPosition - c->mPosition;
        b[2] = 0.0f;
        fn_vecops_inline2(a, 20.0f);
        fn_vecops_inline2(b, 20.0f);
        SweepHit hit;
        if (sweepSphere(c->mPosition, 0.01f, p, &hit)) {
            ai->walkTo(3.0f, 2.0f, c->mPosition + b, 1);
        } else {
            ai->walkTo(3.0f, 2.0f, c->mPosition + a, 1);
        }
        unk14++;
        return 3;
    }
    case 6:
        ai->fn_80044144(0.0f, 0.0f, 1);
        g_treadDustRight.stop(0);
        g_treadDustLeft.stop(0);
        unk14 = 4;
        return 0;
    case 7:
        ai->fn_80044144(270.0f, 0.0f, 0);
        unk14++;
        g_groveBossPlace = 3;
        return 2;
    case 8:
        g_groveBossPlace = 4;
        unk14 = 9;
        return 3;
    case 9:
        if (g_groveBossPlace == 5) {
            ai->dropOthers();
            startTreadsWait(ai);
            unk14++;
            return 2;
        }
        return 3;
    case 10: {
        mTarget = fn_8000E4D0_inline()->mPosition - c->mPosition;
        mTarget.mZ = 0.0f;
        fn_vecops_inline2(mTarget, 200.0f);
        if (fastSqrt(mTarget.lengthSquared()) < 5.0f) {
            Vec w = c->localToWorld(Vec(0.0f, 200.0f, 0.0f));
            mTarget = w - c->mPosition;
            mTarget.mZ = 0.0f;
        }
        ai->fn_8004A098(20.0f, 1.0f, c->mPosition + mTarget, 1);
        unk14++;
        return 2;
    }
    case 11: {
        fn_vecops_inline2(mTarget, 2.0f);
        SweepHit hit;
        Vec to = mTarget + c->mPosition;
        if (!(!sweepCritter(c, c->getRadius(), c->mPosition, to, &hit, 0x10))) {
            if (hit.mThing->asCritter()) {
                return 3;
            }
            unk14++;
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
        unk14 = 2;
        break;
    }
    return 3;
}

// 0x800596F8
void makeGroveBossTreads(CritterAI* ai, const char* arg)
{
    GroveBossTreadsTask* task = new GroveBossTreadsTask;
    task->unk14 = 0;
    task->mPath = findPath(arg);
    ai->addTask(task);
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1000);
}

// The grove boss's top rides on its treads
class TopRidesTreadsTask : public AITask {
public:
    // 0x80059778: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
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
        Vec top = critter2->localToWorld(player->fn_800F0F28(player->getTime(), "m_top", anim));
        critter->fn_8006B21C(0.0f, top, 0, top, critter->getRotation());
        return 3;
    }
    return 1;
}

// 0x800597A8
void startTopRidesTreads(CritterAI* ai, Critter* treads)
{
    TopRidesTreadsTask* task = new TopRidesTreadsTask;
    task->unk14 = 0;
    task->mTreads = treads;
    ai->addTask(task);
}

// The treads wait for the top to call them over, then drive the boss path
class TreadsWaitTask : public AITask {
public:
    // 0x80059810: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x8005784C
int TreadsWaitTask::step()
{
    CritterAI* ai = mAI;
    if (unk14 == 1) {
        ai->dropOthers();
        makeGroveBossTreads(ai, "bosspath");
        g_groveBossPlace = 2;
        unk14 = 0;
        return 3;
    }
    if (g_groveBossPlace == 1) {
        unk14 = 1;
    }
    return 3;
}

// 0x80059840
void startTreadsWait(CritterAI* ai)
{
    TreadsWaitTask* task = new TreadsWaitTask;
    task->unk14 = 0;
    ai->addTask(task);
}

// Plays the treads' dust on both treads for some frames
class TreadDustTask : public AITask {
public:
    // 0x800598A0: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ const char* mBone;  // the first effect's bone
    /* 0x1C */ const char* mBone2;  // the second's
    /* 0x20 */ int unk20;
    /* 0x24 */ int mFramesLeft;
    /* 0x28 */ int mStartHealth;  // its health when it started
};

void fn_80057910(CritterAI* ai, Critter* c, const char* fx, const char* fx2, const char* bone,
                 const char* bone2, int a, int frames)
{
    // NON-MATCHING: 26 of 163 instructions differ (ours has 1 fewer), starting before the call to
    // EffectHandle::isEmpty.
    if (g_treadDustRight.isEmpty() && g_treadDustLeft.isEmpty()) {
        TreadDustTask* t = new TreadDustTask;
        t->unk14 = 0;
        Mat m;
        PSMTX44Identity(m.mValues);
        t->mBone = bone;
        t->mBone2 = bone2;
        if (fx) {
            CellList cells(getThingCell(c));
            g_treadDustRight.fn_800FE2E8(fx, &cells, 4, static_cast<EffectHost*>(c), &m, -1);
        }
        if (fx2) {
            CellList cells(getThingCell(c));
            g_treadDustLeft.fn_800FE2E8(fx2, &cells, 4, static_cast<EffectHost*>(c), &m, -1);
        }
        t->unk20 = a;
        t->mFramesLeft = frames;
        t->mStartHealth = c->mHealth;
        ai->addTask(t);
    }
}

// 0x80057B9C
int TreadDustTask::step()
{
    Critter* critter = mAI->mCritter;
    Mat matrix;
    char unused[0x60];  // the original's frame has 0x60 bytes of locals after m that no instruction uses
    critter->getTransform(matrix);
    if (unk14 == 0) {
        if (mBone2) {
            g_treadDustLeft.setParentBone(mBone2);
        }
        if (mBone) {
            g_treadDustRight.setParentBone(mBone);
        }
    }
    if (--mFramesLeft < 0 || (critter->mFlags & 4)) {
        unk14 = 2;
    }
    if (unk14 == 2) {
        g_treadDustRight.stop(0);
        g_treadDustLeft.stop(0);
        return 1;
    }
    return 3;
}

void fn_8005F310(CritterAI* ai, const char* arg);  // the villagers' factory (jackmain/aifactory.cpp)

JACK_BEHAVIOUR("kamidefault", makeKamiDefault);
JACK_BEHAVIOUR("kami_ranged", makeKamiRanged);
JACK_BEHAVIOUR("fish_kami", makeFishKami);
JACK_BEHAVIOUR("fish_kami_new", makeFishKami);
JACK_BEHAVIOUR("fish_kami_message", fishKamiMessage);
JACK_BEHAVIOUR("leaf_kami", makeLeafKami);
JACK_BEHAVIOUR("wood_kami", makeWoodKami);
JACK_BEHAVIOUR("wood_kami_new", makeWoodKami);
JACK_BEHAVIOUR("wood_kami_sniper", makeWoodKamiSniper);
JACK_BEHAVIOUR("wood_kami_new_message", fn_80051EE0);
JACK_BEHAVIOUR("wood_kami_message", fn_80051EE0);
JACK_BEHAVIOUR("fish_kami_lt", makeFishKami);
JACK_BEHAVIOUR("leaf_kami_lt", makeLeafKami);
JACK_BEHAVIOUR("wood_kami_lt", makeWoodKami);
JACK_BEHAVIOUR("kami_jump", makeKamiJump);
JACK_BEHAVIOUR("kami_2", fn_8004EAC4);
JACK_BEHAVIOUR("wood_kami_new_lt", fn_8004EAC4);
JACK_BEHAVIOUR("termite_flamethrower", makeTermiteFlamethrower);
JACK_BEHAVIOUR("termite_flying", makeTermiteFlying);
JACK_BEHAVIOUR("termite_flamethrower_message", fn_80054FE8);
JACK_BEHAVIOUR("grove_boss", makeGroveBoss);
JACK_BEHAVIOUR("grove_boss_treads", makeGroveBossTreads);
JACK_BEHAVIOUR("grove_boss_ouch", makeGroveBossOuch);
JACK_BEHAVIOUR("grove_boss_ouch_message", groveBossOuchMessage);
JACK_BEHAVIOUR("tree_gnome", fn_8005F310);

EffectHandle g_treadDustRight;
EffectHandle g_treadDustLeft;

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* a);

inline void* findSoundResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

#include "elem/unk_static88.h"
