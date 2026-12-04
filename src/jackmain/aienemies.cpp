#line 2 "c:/ad/jack/src/jackmain/aienemies.cpp"
// The file name is made up (the original's isn't known).
// More enemy behaviours (the Scotsman, the cops, Aku's forms, the minions, the trapped kid) and the
// movement behaviours they share (paths, rescue nodes). Same structure as
// jackmain/aimonsters.cpp. The names are made up, and the unmatched functions keep their address
// names.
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
int getSpeciesDamage(Species* p);       // its damage (jackmain/species.cpp)
inline void* findNodeResource(const char* name, ResourceSet* a);  // a 'node' resource
inline void* findSoundResource(const char* name, ResourceSet* a);  // a 'wave' resource
int fn_8001DB2C(float r, Critter* c, const char* bone, int a);  // jackmain/aicombat.cpp
int facesPlayer(float r, Critter* c, int a);
void fn_8000DC50(CritterAI* ai);    // jackmain/aimonsters.cpp

// A timer (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { unk0 = OSGetTime(); }
    float elapsed();  // seconds since it was set
    void reset() { unk0 = OSGetTime(); }

    long long unk0;
};

// A hit message (type 3)
struct HitMessage {
    HitMessage(Critter* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), mDamage(amount), unk18(kind), unk1C(a), unk20(b)
    {
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
    /* 0x14 */ float mDamage;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

// A knockback message (type 0x29)
struct KnockbackMessage {
    KnockbackMessage(Critter* from, const Vec& v, int damage) : unk0(0x29), unk4(from), unk8(v), unk14(damage), unk18(v)
    {
        
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
    /* 0x14 */ int unk14;
    /* 0x18 */ Vec unk18;
};

static inline Critter* fn_8000E52C_inline()  // the player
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
    /* 0x24 */ SharedVarHandle unk24;
    /* 0x28 */ int mNextPoint;
};

static void fn_8000E52C(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 33 of 97 instructions differ
    // (ours has 3 more), starting before the call to __builtin_new.
    RescueNodeTask* t = new RescueNodeTask;
    FixedString<0x104> name(arg);
    FixedString<0x104> rest(strchr(name.mText, ' '));
    FixedString<0x104> num;
    if (strlen(rest.mText) != 0) {
        num = rest.mText + 1;
    }
    t->mStep = 0;
    t->mNextPoint = 0;
    name.mText[strlen(name.mText) - strlen(rest.mText)] = 0;
    t->mPath = strlen(name.mText) ? findPath(name.mText) : 0;
    if (strlen(num.mText) != 0) {
        t->mWaitValue = atof(num.mText);
    } else {
        t->mWaitValue = 1.0f;
    }
    t->mWaitAnim = 0xA9;
    t->unk24.bind("rescuenode", 0.0f);
    ai->addTask(t);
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
        if (unk24.get() == mWaitValue) {
            g_pMissionTracker->addRescued(1);
            critter->playAnim(0xAA, 4);
            mStep = 2;
            return 0;
        }
        break;
    case 2:
        if (ai->fn_800063C4()) {
            critter->playAnim(ai->fn_80005A98(0x2A, 0), 2);
            mStep = 3;
            return 0;
        }
        break;
    case 3:
        if (mNextPoint < path->getPointCount()) {
            CritterAI* ai2 = mAI;
            CellPosition point = mPath->fn_8009F438(mNextPoint);
            ai2->runTo(mAI->mCritter->mSpecies->mRunSpeed, 0.4f, point.mPosition, 0);
            mNextPoint++;
            return 0;
        }
        mStep = 4;
        return 3;
    case 4:
        critter->fn_v22(1);
        return 1;
    }
    return 3;
}

// The cops' messages
static void fn_8000E868(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 56 of 218 instructions differ
    // (ours has 2 more), starting before the call to Critter::fn_8006B860.
    Critter* p = fn_8000E52C_inline();
    Critter* c = ai->mCritter;
    int* state = &c->mAIState;
    if (msg[0] != 3) {
        if (msg[0] != 0x1E || *state == 4 || !c->fn_8006B860()) {
            return;
        }
        float d2 = (p->mPosition - c->mPosition).lengthSquared();
        c->fn_8006B858(0);
        if (msg[2] && d2 < 9.0f) {
            *state = 4;
        }
        return;
    }
    switch (*state) {
    case 4:
        if (fn_8001DB2C(40.0f, c, "head", 1) && randomInt(2)) {
            return;
        }
    case 0:
    case 3: {
        float d = c->adjustDamage(msg[6], msg[7]);
        *state = 1;
        c->setKnockback(((const float*)msg)[5]);
        c->takeDamage((int)d);
        if (c->mHealth < 1) {
            ai->startBreakApart();
        } else {
            makeOuch(ai, 0);
            c->mFlashTime = 0x14;
        }
        break;
    }
    default: {
        const char* what = (const char*)msg[8];
        if (what && (strstr(what, "star") || strstr(what, "arrow"))) {
            float d = c->adjustDamage(msg[6], msg[7]);
            *state = 1;
            c->setKnockback(((const float*)msg)[5]);
            c->takeDamage((int)d);
            if (c->mHealth < 1) {
                ai->startBreakApart();
            } else {
                makeOuch(ai, 0);
                c->mFlashTime = 0x14;
            }
        } else {
            c->fn_8006B858(1);
            if (c->mAnim == 0xD1) {
                c->playAnim(0xD0, 5);
            } else {
                c->playAnim(0xD1, 5);
            }
            int done = 0;
            *state = 2;
            Quat q = turnTowards(360.0f, c->getRotation(), p->mPosition - c->mPosition, &done);
            c->fn_800683D4(c->Task::mManager->mScaledFrameTime, c->mPosition, q);
        }
        break;
    }
    }
}

// The cops' whip and kick
// A bone's position, by value: the copy is filled frame-relative (a `Vec` local at the frame
// base goes through the copy constructor's `this` register). The other files return
// `r.fn_80086B44_inline()`, which reads the result through a register as the original does here
// too, but scores lower in fn_8000EBC8 for now (its frame is still 8 bytes too large)
static inline Vec fn_8000EBC8_inline(Critter* c, int a)
{
    const WeaponBone& r = c->mWeaponTracker->fn_80087250(a);
    return r.mPosition;
}

static void fn_8000EBC8(Critter* c, int a, SweepHit* hit)
{
    // NON-MATCHING: 115 of 534 instructions differ (ours has 10 fewer), starting before the call to
    // getSpeciesDamage.
    Vec pos = fn_8000EBC8_inline(c, a);  // unused
    Critter* p = fn_8000E52C_inline();
    hit->mThing->asCritter();
    Critter* o = (Critter*)hit->mThing->asCritter();
    if (o != p) {
        return;
    }
    if (a == 1 || a == 7) {
        int damage = getSpeciesDamage(c->mSpecies);
        Vec n = (p->mPosition - c->mPosition).normalized();
        Vec v = n * 20.0f + Vec(0.0f, 0.0f, fastSqrt(750.0f));
        p->handleMessage(tempPtr(HitMessage(c, Vec(hit->mPoint), 0.0f, damage, -1, 0)));
        p->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
        return;
    }
    if (p->fn_8006B860()) {
        int msg[2];
        msg[0] = 0x2A;
        msg[1] = (int)c;
        p->handleMessage(msg);
        int damage = getSpeciesDamage(c->mSpecies);
        Vec n = (p->mPosition - c->mPosition).normalized();
        Vec v;
        if (absValue(p->mPosition.mZ - c->mPosition.mZ) > 1.0f) {
            n.mZ = 0.0f;
            v = n * 30.0f + Vec(0.0f, 0.0f, -1.0f);
        } else {
            v = n * 20.0f + Vec(0.0f, 0.0f, fastSqrt(250.0f));
        }
        p->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
        return;
    }
    if (p->mAnim == 0xAC || (p->mAnim == 0xDB && p->mFlashTime > 0)) {
        return;
    }
    int damage = getSpeciesDamage(c->mSpecies);
    p->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 0.0f, damage, -1, 0)));
    Vec n = (p->mPosition - c->mPosition).normalized();
    Vec v;
    if (absValue(p->mPosition.mZ - c->mPosition.mZ) > 1.0f) {
        n.mZ = 0.0f;
        v = n * 30.0f + Vec(0.0f, 0.0f, -1.0f);
    } else {
        v = n * 20.0f + Vec(0.0f, 0.0f, fastSqrt(250.0f));
    }
    p->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
}

// A cop
class CopTask : public AITask {
public:
    // 0x8001A634: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
};

int CopTask::step()
{
    // NON-MATCHING: the original calls Critter::fn_800683D4 where ours inlines it; an
    // if/else is laid out the other way round; 466 of 1609 instructions differ (ours has 13 more),
    // starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E52C_inline();
    Critter* c = ai->mCritter;
    int* state = &c->mAIState;
    if (!c->mWeaponTracker) {
        WeaponTracker* w = new WeaponTracker(ai->mCritter, fn_8000EBC8);
        std::string* s = (std::string*)((char*)w + 0x318);
        *s = "R_foot";
        s = (std::string*)((char*)w + 0x2B8);
        *s = "R_knee";
        w->mBoneNames[13] = "whip_1";
        s = (std::string*)((char*)w + 0x388);
        *s = "whip_2";
        s = (std::string*)((char*)w + 0x398);
        *s = "whip_3";
        s = (std::string*)((char*)w + 0x3A8);
        *s = "whip_4";
        s = (std::string*)((char*)w + 0x3B8);
        *s = "whip_5";
        s = (std::string*)((char*)w + 0x3C8);
        *s = "whip_6";
    }
    if (*state == 4) {
        if (mStep == 8) {
            if (3.0f > fn_vecops_inline3(p->mPosition, c->mPosition)) {
                c->playAnim(0xD3, 4);
                mStep = 9;
                return 3;
            }
            mStep = 2;
            c->playAnim(2, 2);
            *state = 0;
            return 3;
        }
        if (mStep == 9) {
            {
                int done = 0;
                Quat q = mAI->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
                c->fn_800683D4(c->Task::mManager->mScaledFrameTime, c->mPosition, q);
            }
            if (c->mWeaponTracker && c->mWeaponTracker->fn_80086D70(-1, 0)) {
                mStep = 2;
                *state = 0;
            }
            if (!ai->fn_800063C4()) {
                return 3;
            }
            mStep = 2;
            c->playAnim(2, 2);
            *state = 0;
            return 3;
        }
        mStep = 8;
        return 3;
    }
    if (*state == 2) {
        {
            int done = 0;
            Quat q = turnTowards(360.0f, c->getRotation(), p->mPosition - c->mPosition, &done);
            c->fn_800683D4(c->Task::mManager->mScaledFrameTime, c->mPosition, q);
        }
        c->playAnim(2, 2);
        mStep = 2;
    }
    if (*state == 1) {
        ai->fn_80005318(c->getRotation());
        c->playAnim(2, 2);
        mStep = 2;
    }
    switch (mStep) {
    case 0:
        ai->fn_80005318(c->getRotation());
        c->playAnim(1, 2);
        ai->waitPlayerAway(13.0f);
        mStep = 1;
        *state = 0;
        return 0;
    case 1:
        *state = 0;
        c->playAnim(8, 4);
        mStep = 2;
        return 3;
    case 2:
        ai->dropOthers();
        *state = 0;
        if (ai->fn_800063C4()) {
            c->playAnim(2, 2);
            mStep++;
        }
        {
            int done = 0;
            Quat q = mAI->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
            c->fn_800683D4(c->Task::mManager->mScaledFrameTime, Vec(c->mPosition), q);
        }
        return 3;
    case 3: {
        int done = facesPlayer(40.0f, c, 0);
        if (!done) {
            c->playAnim(0xB2, 4);
            mStep = 2;
            {
                int done = 0;
                Quat q = mAI->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
                c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, Vec(c->mPosition), q);
            }
            return 3;
        }
    }
    case 6: {
        float d = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (d < 3.0f) {
            ai->mCritter->mWeaponTracker->forget(-1);
            *state = 3;
            c->playAnim(0xD3, 4);
        } else if (d < 9.5 && facesPlayer(40.0f, c, 1)) {
            ai->mCritter->mWeaponTracker->forget(-1);
            *state = 3;
            c->playAnim(0x84, 4);
            {
                int done = 0;
                Quat q = mAI->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
                c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
            }
        } else {
            if (d > 16.0f) {
                mStep = 0;
                return 3;
            }
            return 3;
        }
        mStep = 7;
        return 0;
    }
    case 7:
        if (c->mWeaponTracker) {
            c->mWeaponTracker->fn_80086D70(-1, 0);
        }
        if (ai->fn_800063C4()) {
            mStep = 2;
            *state = 0;
            c->playAnim(2, 2);
            ai->wait(0x28, 0);
            return 0;
        }
        {
            int done = 0;
            Quat q = mAI->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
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
    /* 0x18 */ float unk18;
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
        ai->waitPlayerAway(unk18);
        mStep++;
        return 0;
    case 2:
        fn_8000DC50(ai);
        mStep++;
        return 2;
    case 3:
        ai->startRunAtPlayer(2.0f, 0x2A, 1);
        mStep++;
        return 2;
    case 4:
        ai->waitPlayerAway(unk18 + 2.0f);
        mStep++;
        return 0;
    case 5:
        if (fabsf(angleBetween(critter->getRotation(), fn_8000E52C_inline()->getRotation())) < 1.6) {
            ai->dropOthers();
            fn_8000DC50(ai);
            mStep++;
            return 2;
        }
        mStep = 8;
        return 3;
    case 6: {
        Vec delta = fn_8000E52C_inline()->mPosition - critter->mPosition;
        fn_vecops_inline2(delta, 1.3f);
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
        ai->waitPlayerAway(unk18);
        mStep++;
        return 0;
    case 9:
        ai->dropOthers();
        fn_8000DC50(ai);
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
        fn_8000DC50(ai);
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
        if (fn_vecops_inline3(critter->mPosition, fn_8000E52C_inline()->mPosition) <= unk18) {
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
    /* 0x20 */ Stopwatch unk20;
};

// 0x8001113C
int Scotsman2Task::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E52C_inline();
    Critter* critter = ai->mCritter;
    switch (critter->mAIState) {
    case 0:
        if (unk20.elapsed() > 1.5f) {
            unk20.reset();
        }
        break;
    case 1: {
        int done = 0;
        Quat rot = mAI->fn_80044144_inline(critter->getRotation(), critter2->mPosition - critter->mPosition, &done);
        critter->fn_800683D4(critter->Task::mManager->mScaledFrameTime, critter->mPosition, rot);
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
        if (fn_vecops_inline3(critter->mPosition, critter2->mPosition) <= mKeepAway) {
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
        float delta = fn_vecops_inline3(critter->mPosition, critter2->mPosition);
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

static void fn_80011598(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 33 of 76 instructions differ
    // (ours has 2 more), starting before the call to __builtin_new.
    PacePathTask* const t = new PacePathTask;
    FixedString<0x104> name(arg);
    FixedString<0x104> rest(strchr(name.mText, ' '));
    FixedString<0x104> num;
    if (strlen(rest.mText) != 0) {
        num = rest.mText + 1;
    }
    t->mNextPoint = 0;
    t->mState = 0;
    name.mText[strlen(name.mText) - strlen(rest.mText)] = 0;
    Path* path;
    if (strlen(name.mText)) {
        path = findPath(name.mText);
    }
    t->mPath = path;
    t->mDir = 1;
    ai->addTask(t);
}

int PacePathTask::step()
{
    // NON-MATCHING: an if/else is laid out the other way round; 28 of 245 instructions differ (ours
    // has 2 fewer), starting before the call to startFlyingCop.
    CritterAI* ai = mAI;
    Path* path = mPath;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E52C_inline();
    if (!path) {
        startFlyingCop(ai);
        return 1;
    }
    switch (mState) {
    case 0:
        c->playAnim(0x32, 2);
        mState = 1;
        return 3;
    case 1:
        mState = (mNextPoint >= path->getPointCount() || mNextPoint < 0) ? 3 : 2;
        break;
    case 2: {
        float dist = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (dist < 8.0f) {
            startFlyingCop(ai);
            return 1;
        }
        Vec d = path->fn_8009F438(mNextPoint).mPosition - c->mPosition;
        if (d.lengthSquared() > 0.4) {
            fn_vecops_inline2(d, mAI->mCritter->mSpecies->mWalkSpeed);
            Quat q;
            int done;
            if (dist < 15.0f) {
                q = mAI->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
            } else {
                q = mAI->fn_80044144_inline(c->getRotation(), d, &done);
            }
            ai->CritterController::mVelocity = d;
            ai->fn_80005404(g_sim->scheduler->mScaledFrameTime, q, d, 1, 0);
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

int DropToPlayerTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 17 of 211 instructions differ (ours has 2 fewer), starting before the call to
    // CritterAI::wait.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E52C_inline();
    Critter* c = ai->mCritter;
    if (c->mAIState == 9) {
        mState = 5;
    }
    switch (mState) {
    case 0:
        mAI->unk7C = 1;
        c->mAIState = 2;
        c->playAnim(2, 2);
        mState = 1;
        break;
    case 1: {
        float d = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (d <= mTriggerDist) {
            mState = 2;
            return 3;
        }
        d = d / (p->mSpecies->mRunSpeed + 0.1f);
        if (d < 0.1f) {
            d = 0.1f;
        }
        mAI->wait((int)(d * 60.0f), 0);
        return 0;
    }
    case 2:
        ai->dropOthers();
        mState = 3;
        mTargetHeight = fn_8000E52C_inline()->mPosition.mZ;
        mAI->unk7C = 1;
        return 0;
    case 3: {
        Vec pos = c->mPosition;
        if (pos.mZ < mTargetHeight) {
            mState = 4;
            return 0;
        }
        float dz = pos.mZ - mTargetHeight;
        if (dz < 1.0) {
            mVelocity.mZ -= dz * 50.0f * c->getManager()->mScaledFrameTime;
        } else {
            mVelocity.mZ -= c->getManager()->mScaledFrameTime * 50.0f;
        }
        ai->CritterController::mVelocity = mVelocity;
        float t = c->getManager()->mScaledFrameTime;
        if (ai->fn_80005404(t, c->getRotation(), mVelocity, 1, 0) == 1) {
            return 3;
        }
        mState = 4;
        return 0;
    }
    case 4: {
        c->playAnim(0x32, 2);
        Vec to(c->mPosition.mX, c->mPosition.mY, mTargetHeight);
        ai->walkTo(c->mSpecies->mWalkSpeed, 0.2f, to, 1);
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
    /* 0xB8 */ Stopwatch unkB8;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ Sound* mSound;
    /* 0xC8 */ void* unkC8;
    /* 0xCC */ char unkCC[0x4];
    /* 0xD0 */ Stopwatch unkD0;
};

// 0x80011DE0
// Makes the laser; the cop now answers the messages 0x1D, 0x1E, 0x11 and 0x13
static void makeLaser(CritterAI* ai, const char* arg)
{
    CopLaserTask* task = new CopLaserTask;
    task->mStep = 0;
    task->unkC0 = randomInt(2, 5);
    task->unkB8.reset();
    ai->mCritter->mAIState = 6;
    ai->unk7C = 1;
    fn_80022380_inline(ai, 0x1D);
    fn_80022380_inline(ai, 0x1E);
    fn_80022380_inline(ai, 0x11);
    fn_80022380_inline(ai, 0x13);
    task->mSound = 0;
    task->unkC8 = findSoundResource("characters/cop/sounds/fx_laser_new_sfx", 0);
    if (task->unkC8) {
        task->mSound = createSound((const SoundData*)task->unkC8, 0x30, 0);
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

// An attachment point (elem/mud/attachedeffect.cpp)
class Class_801089B0_Base {
public:
    /* 0x00 */ int unk0;
    virtual void fn_v00();
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();
    virtual void fn_v06();
    virtual void fn_v07();
    virtual void fn_v08();
    virtual void fn_v09();
    virtual ~Class_801089B0_Base();
};

class AttachedEffect : public Class_801089B0_Base {
public:
    AttachedEffect();
    CellPosition getNodePosition(const char* bone);  // a bone's position, and its cell
    void fn_80107F98(const char* name, const CellPosition* at, unsigned long flags);  // plays an effect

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

    /* 0x18 */ GunType* unk18;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ AttachedEffect* unk24;
    /* 0x28 */ char unk28[0x8];
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int unk3C;
    /* 0x40 */ char unk40[0x4];
    /* 0x44 */ const char* unk44;  // what it fires
};

float getDifficultySpeed();  // jackmain/game.cpp
void scaleColumns(Mat& m, const Vec& s);  // scale (elem/bent/vecmath.cpp)
void makeTranslation(Mat& m, const Vec& t);
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// Stops the beams and the sound
static inline void fn_800125F0_inline(CopLaserTask* self)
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

int CopLaserTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; 343 of 932 instructions differ (ours has 8 fewer),
    // starting before the call to EffectHandle::isEmpty.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E52C_inline();
    Critter* c = ai->mCritter;
    if (9 == c->mAIState) {
        fn_800125F0_inline(this);
        return 1;
    } else {
        if (mStep > 5 && unkC0 * (1.0f / getDifficultySpeed()) < unkB8.elapsed()) {
            fn_800125F0_inline(this);
            return 1;
        } else if (mStep >= 1 && c->mAIState == 8) {
            fn_800125F0_inline(this);
            return 1;
        } else {
            switch (mStep) {
            case 0: {
                float a = randomInt(0, 0x168) * 0.017453292f;
                mMuzzle.set(cosf(a), sinf((float)(randomInt(0, 0x168) * 0.017453292f)), 0.0f);
                fn_vecops_inline2(mMuzzle, randomInt(4, 8));
                mMuzzle = p->mPosition + mMuzzle;
                mMuzzle.mZ += randomInt(3, 5);
                ai->walkTo(c->mSpecies->mWalkSpeed, 0.5f, mMuzzle, 1);
                mStep = 1;
                return 0;
            }
            case 1:
                mMuzzle = p->mPosition - c->mPosition;
                mStep = 3;
            case 3: {
                int done;
                Quat q = ai->fn_80044144_inline(c->getRotation(), mMuzzle, &done);
                c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
                if (done) {
                    mStep = 4;
                }
                return 3;
            }
            case 4: {
                Mat m;
                PSMTX44Identity(m.mValues);
                EffectHandle fx;
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8("characters/cop/fx/fx_laser_charge", &cells, 1,
                                   static_cast<EffectHost*>(c), &m, -1);
                }
                ai->wait(0x46, 0);
                mStep = 5;
                return 0;
            }
            case 5: {
                unkB8.reset();
                unkD0.reset();
                c->mGuns[0]->toBarrelBone(5);
                mMuzzle = c->mGuns[0]->unk24->getNodePosition("m_muzzle").mPosition;
                Mat m;
                PSMTX44Identity(m.mValues);
                for (int i = 0; i < 3; i++) {
                    mBeamRates[i].set(randomInt(-10, 10) / 20.0f, randomInt(-10, 10) / 30.0f);
                    mBeamRateChange[i].set(randomInt(-10, 10) / 50.0f, randomInt(-10, 10) / 50.0f);
                    Vec f = c->getRotation().getYAxis();
                    f.mZ = randomInt(-20, -10) / 40.0f;
                    mBeamHeadings[i] = getHeading(f);
                    mBeamPitches[i] = getPitch(f);
                    if (mBeams[i].isEmpty()) {
                        CellList cells(getThingCell(c));
                        mBeams[i].fn_800FE2E8("characters/cop/fx/fx_laser_new", &cells, 1, 0, &m, -1);
                    }
                    if (mSparks[i].isEmpty()) {
                        CellList cells(getThingCell(c));
                        mSparks[i].fn_800FE2E8("characters/cop/fx/fx_laser_spark", &cells, 1, 0, &m, -1);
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
                    Vec d = directionFromAngles(mBeamHeadings[i], mBeamPitches[i]);
                    fn_vecops_inline2(d, 15.0f);
                    SweepHit stop;
                    float len = 15.0f;
                    if (sweepSphere(mMuzzle, 0.1f, mMuzzle + d, &stop)) {
                        Mat t2;
                        makeTranslation(t2, stop.mPoint);
                        mSparks[i].setMatrix(t2);
                        len = fn_vecops_inline3(mMuzzle, stop.mPoint);
                        if (sweepCritter(c, 0.1f, mMuzzle, stop.mPoint, &stop, 0x10) && stop.mThing == p) {
                            int msg[2];
                            msg[0] = 0x2A;
                            msg[1] = (int)c;
                            p->handleMessage(msg);
                            HitMessage m(c, c->getCenter(), 0.3f, 3, 0x40, 0);
                            p->handleMessage(&m);
                        }
                    } else {
                        rate.mY = -rate.mY;
                        rate.mX = -rate.mX;
                        step.mY = -step.mY;
                        step.mX = -step.mX;
                    }
                    Quat q = rotationFromDirection(d, 0.0f);
                    Mat m;
                    PSMTX44Identity(m.mValues);
                    scaleColumns(m, Vec(1.0f, len, 1.0f));
                    Mat r;
                    PSMTX44Identity(r.mValues);
                    q.toMatrix(r);
                    PSMTX44Concat(m.mValues, r.mValues, m.mValues);
                    m.setTranslation(mMuzzle);
                    EffectGraph* g = mBeams[i].getEffectGraph();
                    if (g) {
                        Node* n = g->findNode("pCylinder");
                        TransformNode* x = (TransformNode*)n->asTransformNode();
                        if (x) {
                            x->setLocalMatrix(m);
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
                    mSound->setPosition(c->mPosition);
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

static void fn_80013480(CritterAI* ai)
{
    // NON-MATCHING: 16 of 113 instructions differ (ours has 3 fewer), starting before the call to
    // randomInt.
    FlyingCopCircleTask* t = new FlyingCopCircleTask;
    t->mStep = 0;
    t->mNextBarrel = 1;
    t->mRadius = randomInt(7, 0xF);
    t->mCircleDir = randomInt(2) == 1;
    t->mAngle = randomInt(0, 0x168);
    t->mSinceShot = 0.0f;
    int level = g_pMissionTracker->mMission;
    float f = 0.5f;
    if (level != 0) {
        f = 0.7f;
        if (level != 1) {
            f = 4.0f;
        }
    }
    t->mShotInterval = f;
    t->mTime = 0.0f;
    t->mDuration = randomInt(4, 7);
    t->mHeight = randomInt(4, 0xD) / 5.0f + 2.5f;
    ai->mCritter->mAIState = 5;
    ai->unk7C = 1;
    ai->addTask(t);
}

int FlyingCopCircleTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes smaller; the original copies a struct
    // field by field where ours copies words; 209 of 540 instructions differ (ours has 8 fewer),
    // starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E52C_inline();
    Critter* c = ai->mCritter;
    float t = ai->Task::mManager->mScaledFrameTime;
    mTime += t;
    mSinceShot += t;
    if (mTime > mDuration) {
        c->playAnim(2, 2);
        return 1;
    }
    if (c->mAIState == 8 || c->mAIState == 9) {
        c->playAnim(2, 2);
        c->mAIState = 5;
        return 1;
    }
    Quat q = c->getRotation();
    switch (mStep) {
    case 0: {
        mTarget.set(cosf(mAngle * 0.017453292f), sinf(mAngle * 0.017453292f), 0.0f);
        fn_vecops_inline2(mTarget, mRadius);
        mAngle = (float)(mCircleDir ? c->mSpecies->mTurnSpeed : -c->mSpecies->mTurnSpeed) * g_sim->scheduler->mScaledFrameTime + mAngle;
        mTarget = p->mPosition + mTarget;
        mTarget.mZ += mHeight;
        if (mAngle >= 360.0f) {
            mAngle = 0.0f;
        } else {
            if (mAngle < 0.0f) {
                mAngle = 360.0f;
            }
        }
        mStep = 1;
        mSpeed = randomInt(2, 5) + c->mSpecies->mWalkSpeed;
        return 3;
    }
    case 1: {
        Vec d = p->mPosition - c->mPosition;
        Vec e = mTarget - c->mPosition;
        if (!(e.mX * d.mY - e.mY * d.mX <= 0.0f)) {
            c->playAnim(0x82, 2);
        } else {
            c->playAnim(0x81, 2);
        }
        int done;
        q = mAI->fn_80044144_inline(c->getRotation(), d, &done);
    }
    case 2: {
        Vec d = mTarget - c->mPosition;
        float l = d.lengthSquared();
        if (l < 0.8f) {
            mStep = 0;
            return 3;
        }
        fn_vecops_inline2(d, mSpeed);
        ai->CritterController::mVelocity = d;
        ai->fn_80005404(g_sim->scheduler->mScaledFrameTime, q, d, 1, 0);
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
        Vec d = p->mPosition - c->mPosition;
        Vec n = d;
        fn_vecops_inline6(n);
        Vec f = c->getRotation().getYAxis();
        if (fn_vecops_inline(n, f) > 0.7) {
            SweepHit hit;
            bool clear = false;
            Vec to = c->mPosition + d;
            if (!sweepCritter(c, 0.1f, c->mPosition, to, &hit, 0x10) || hit.mThing == fn_8000E52C_inline()) {
                clear = true;
            }
            if (clear) {
                c->mGuns[0]->toBarrelBone(mNextBarrel);
                if (++mNextBarrel > 4) {
                    mNextBarrel = 1;
                }
                if (c->mGuns) {
                    CellPosition m = c->mGuns[0]->unk24->getNodePosition("m_muzzle");
                    if (p) {
                        Vec v = p->mPosition - m.mPosition;
                        fn_vecops_inline2(v, c->mGuns[0]->unk18->mSpeed);
                        Gun* g = c->mGuns[0].get();
                        g->mProjectileVelocity = Vec(v);
                        g->fn_v03();
                        g->fn_v05();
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
    /* 0x38 */ Stopwatch unk38;
    /* 0x40 */ char unk40[0x8];  // the size is 0x48 (new in the original)
};

int FlyingCopTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 102 of 247 instructions differ (ours has 4 more), starting before the call
    // to randomInt.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    c->mAIState = 4;
    switch (mState) {
    case 0: {
        unsigned long r = randomInt(3);
        if (r < 2) {
            fn_80013480(ai);
        } else if (r == 2) {
            makeLaser(ai, 0);
        } else {
            ai->wait(0x3C, 0);
        }
        return 0;
    }
    case 1: {
        ai->dropOthers();
        Critter* p = fn_8000E52C_inline();
        Vec d = p->mPosition - mTarget;
        mTarget = p->mPosition + d;
        mTarget.mZ = mHeight;
        SweepHit hit;
        if (sweepCritter(c, 1.0f, c->mPosition, mTarget, &hit, 0x10)) {
            mTarget = hit.mPoint;
            mTarget.mZ = mHeight;
        }
        ai->walkTo(c->mSpecies->mRunSpeed, 0.5f, mTarget, 1);
        unk38.reset();
        mState = 3;
        return 0;
    }
    case 2: {
        c->mGuns[0]->toBarrelBone(mNextBarrel);
        if (++mNextBarrel > 4) {
            mNextBarrel = 1;
        }
        startFireAhead(ai, fn_8000E52C_inline(), 0);
        if (unk38.elapsed() > (1.0f / getDifficultySpeed()) * 5.0f) {
            unk38.reset();
            mState = 3;
            return 0;
        }
        Vec d = mTarget - c->mPosition;
        if (d.lengthSquared() <= 1.5) {
            mState = 3;
            return 0;
        }
        fn_vecops_inline2(d, c->mSpecies->mRunSpeed);
        ai->CritterController::mVelocity = d;
        float t = g_sim->scheduler->mScaledFrameTime;
        ai->fn_80005404(t, c->getRotation(), d, 1, 0);
        break;
    }
    case 3:
        ai->fn_80044144(0.0f, 0.0f, 1);
        mState = 0;
        return 0;
    }
    return 3;
}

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

// The flying cops' messages: when they die they explode and drop their pickups
static void fn_80014280(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 68 of 308 instructions differ
    // (ours has 1 fewer), starting before the call to Critter::adjustDamage.
    Critter* c = ai->mCritter;
    switch (msg[0]) {
    case 2:
        c->mAIState = 8;
        break;
    case 3: {
        float d = c->adjustDamage(msg[6], msg[7]);
        c->mAIState = 9;
        if (msg[7] == 0x20 && 100.0f < d) {
            d = 20.0f;
        }
        if (1.0f > (float)c->mHealth - d) {
            c->takeDamage((int)d);
            if (ai->unk7C) {
                EffectHandle fx;
                Mat m;
                c->getRotation().toTransform(c->mPosition, m);
                char name[256];
                sprintf(name, "characters/%s/fx/fx_air_break", (const char*)c->mSpecies);
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                c->setGun(0, 0);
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
                        int need = (int)ceilf((fn_8000E52C_inline()->getMaxHonor() - fn_8000E52C_inline()->mHonor) / (float)per);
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
                c->fn_v22(0);
            } else {
                ai->startBreakApart();
            }
        } else {
            c->takeDamage((int)d);
            c->setKnockback(((const float*)msg)[5]);
            if (msg[7] == 0x20) {
                void startFlyingCopLand(CritterAI * ai);
                switch (c->mAnim) {
                case 0x5B:
                case 0x6D:
                case 0x6E:
                case 0x6F:
                case 0x70:
                    break;
                default:
                    if (ai->unk7C) {
                        startFlyingCopLand(ai);
                        return;
                    }
                }
            }
            c->mFlashTime = 0x14;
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
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ EffectHandle unk1C;
    /* 0x28 */ int mShotsFired;
    /* 0x2C */ char unk2C[0x4];
    /* 0x30 */ Stopwatch unk30;
    /* 0x38 */ Vec mVelocity;
};

int FlyingCopLandTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; the original copies a struct
    // field by field where ours copies words; 179 of 421 instructions differ (ours has 2 fewer),
    // starting before the call to MovementController::fn_80005404.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (mStep > 1) {
        mVelocity.mZ -= c->Task::mManager->mScaledFrameTime * 50.0f;
        ai->CritterController::mVelocity = mVelocity;
        float t = ai->Task::mManager->mScaledFrameTime;
        ai->fn_80005404(t, c->getRotation(), Vec(0.0f, 0.0f, 0.0f), 1, 1);
    }
    switch (mStep) {
    case 0: {
        SweepHit hit;
        Vec to(c->mPosition.mX, c->mPosition.mY, c->mPosition.mZ - 10.0f);
        if (sweepCritter(c, 0.5f, c->mPosition, to, &hit, 0x10) && c->mPosition.mZ - hit.mPoint.mZ < 2.0f) {
            mStep = 2;
            return 0;
        }
        c->playAnim(0x70, 4);
        mStep++;
        return 0;
    }
    case 1:
        if (mAI->fn_800063C4()) {
            mStep = 2;
            c->mFlashTime = 10;
        }
        break;
    case 2:
        c->playAnim(0x5B, 2);
        mAI->unk7C = 0;
        mStep = 3;
        return 0;
    case 3: {
        c->playAnim(0x6D, 4);
        unk30.reset();
        Mat m;
        PSMTX44Identity(m.mValues);
        char name[256];
        sprintf(name, "characters/%s/fx/fx_cop_land", (const char*)c->mSpecies);
        CellList cells(getThingCell(c));
        unk1C.fn_800FE2E8(name, &cells, 4, static_cast<EffectHost*>(c), &m, -1);
        mStep++;
        return 0;
    }
    case 4:
        if (mAI->fn_800063C4()) {
            mStep = 5;
            c->mFlashTime = 10;
        }
        if (mShotsFired < 4 && OSGetTime() - unk30.unk0 > 0x2D) {
            Gun* g = c->mGuns[1].get();
            g->toBarrelBone(mShotsFired % 2 + 1);
            CellPosition m = c->mGuns[1]->unk24->getNodePosition("m_muzzle");
            float x = randomInt(-8, 8) * 2;
            float y = randomInt(-8, 8) * 2;
            Vec v(0.0f, 0.0f, randomInt(8, 0x18));
            if (x == 0.0f) {
                x += mShotsFired + 2;
            }
            v.mX = x;
            if (y == 0.0f) {
                y += mShotsFired + 2;
            }
            v.mY = y;
            fn_vecops_inline2(v, randomInt(0xF, 0x16));
            g = c->mGuns[1].get();
            g->mProjectileVelocity = Vec(v);
            c->mGuns[1]->unk3C = 1;
            g = c->mGuns[1].get();
            g->fn_v03();
            g->fn_v05();
            unk30.reset();
            mShotsFired++;
        }
        break;
    case 5:
        c->playAnim(0x6E, 2);
        mAI->waitRandom(0x3C, 0x78);
        mStep++;
        return 0;
    case 6:
        mAI->unk7C = 1;
        c->playAnim(0x6F, 4);
        mAI->waitAnim();
        mStep++;
        return 0;
    case 7:
        mAI->dropOthers();
        c->playAnim(0x32, 2);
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

int FireAheadTask::step()
{
    // NON-MATCHING: 63 of 174 instructions differ (ours has 7 fewer), starting before the call to
    // CritterAI::windUpGun.
    Critter* c = mAI->mCritter;
    if (mState == 0) {
        mState = 1;
    }
    if (mState == 1) {
        mAI->windUpGun(0);
        mState++;
        return 0;
    }
    if (mState == 2) {
        Gun* g = c->mGuns[mGun].get();
        if (g) {
            CellPosition m = g->unk24->getNodePosition("m_muzzle");
            Vec d = c->mPosition - m.mPosition;
            fn_vecops_inline2(d, 0.1f);
            mShotVelocity = c->getRotation().getYAxis();
            float x = mShotVelocity.mX + d.mX;
            mShotVelocity.mZ = -0.5f;
            mShotVelocity.mY += d.mY;
            mShotVelocity.mX = x;
            fn_vecops_inline2(mShotVelocity, c->mGuns[mGun]->unk18->mSpeed);
            c->mGuns[mGun]->mProjectileVelocity = mShotVelocity;
            g = c->mGuns[mGun].get();
            g->fn_v03();
            g->fn_v05();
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

int AkuPiranhaTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; 137 of 469 instructions differ
    // (ours has 9 fewer), starting before the call to startSwimBack.
    int n = g_akuPiranhaCount;
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    c->unk1B8 = 0;
    if (n < 1) {
        c->fn_v22(0);
        return 1;
    }
    if (c->mHealth != (c->mHealth / 10000) * 10000 && mStep < 0x14) {
        if (n < 2) {
            c->fn_v22(0);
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
        if (20.0f < fn_vecops_inline3(c->mPosition, fn_8000E52C_inline()->mPosition)) {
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
        Vec l = c->worldToLocal(fn_8000E52C_inline()->mPosition);
        if (l.mY > 0.0f) {
            float s = c->mSpecies->mRunSpeed;
            float v = s / g_akuPiranhaCount + 20.0f;
            ai->runAtPlayer(0x3C, 0x84, 0.0f, 1, v > s ? s : v);
        } else {
            float s = c->mSpecies->mRunSpeed;
            float v = s / g_akuPiranhaCount + 20.0f;
            ai->runAtPlayer(0x3C, 0x84, 0.0f, -1, v > s ? s : v);
        }
        mStep = 2;
        return 0;
    }
    case 0x14: {
        Vec pos(c->mPosition.mX, c->mPosition.mY, c->mSpecies->mAnchorZ * c->mSpecies->mDefaultScale + c->mPosition.mZ);
        Mat m;
        makeTranslation(m, pos);
        EffectHandle fx;
        {
            CellList cells(getThingCell(c));
            fx.fn_800FE22C("characters/aku_piranha/fx/fx_piranha_big_smoke", &cells, 3, 0, &m, getMainScheduler(), 5);
        }
        ai->wait(3, 0);
        mStep++;
        return 0;
    }
    case 0x15: {
        Vec pos = c->mPosition;
        Quat q = c->getRotation();
        float s = fastRsqrt(q.lengthSquared());
        if (q.mW < 0.0f) {
            s = -s;
        }
        q.set(q.mX * s, q.mY * s, q.mZ * s, q.mW * s);
        float step = 6.2831855f / g_akuPiranhaCount;
        g_babiesRegrouped = 0;
        for (int i = 0; i < g_akuPiranhaCount;) {
            i++;
            CritterDesc d;
            d.mSpecies = loadSpecies("aku_piranha");
            d.mName = "aku_piranha_baby bosspath";
            d.mOwner = c->mOwner.mList;
            d.mOwnerIndex = c->mOwnerIndex;
            d.unk38 = 0;
            float a = i * step * 0.5f;
            Quat r(0.0f, 0.0f, sinf(a), cosf(a));
            Vec off;
            r.rotate(Vec(0.0f, 2.0f, 0.0f), off);
            d.mRotation = r;
            d.mPosition.set(pos.mX + off.mX, pos.mY + off.mY, pos.mZ);
            d.mCell = c->mZone;
            Critter* e = d.make(0);
            e->setScale(0.2f);
            e->setHealth(0x14);
            e->unk220 = 200.0f;
            e->unk1B8 = 0;
        }
        c->fn_v22(1);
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

int SwimToTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Species* p = c->mSpecies;
    Vec d = mTarget - c->mPosition;
    d[2] = 0.0f;
    float d2 = d.lengthSquared();
    if (d2 > mCloseEnough) {
        float rate = p->mTurnSpeed;
        float r = 180.0f / (fn_vecops_inline3(c->mPosition, mTarget) / mSpeed);
        // NON-MATCHING: the original's clamp is the bso form (cror eq, lt), which every written-out
        // and inline form here turns into fsel
        if (rate < r) {
            r = rate;
        }
        int done;
        Quat q = turnTowards(r, c->getRotation(), d, &done);
        if (done) {
            return 1;
        }
        Vec v = c->localToWorld(Vec(0.0f, mSpeed, 0.0f)) - c->mPosition;
        ai->moveWithGravity(q, v, 1, 0);
        if (unk28) {
            Vec e = mTarget - c->mPosition;
            e[2] = 0.0f;
            float e2 = e.lengthSquared();
            if (e2 >= d2 && ++lbl_803BE348 > 5) {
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

static inline double fn_80015B20_inline(double x, double lo, double hi)  // wraps an angle
{
    double r = fmod(x - lo, hi - lo);
    if (r < 0.0) {
        r += hi - lo;
    }
    return r + lo;
}

int CirclePointTask::step()
{
    // NON-MATCHING: register allocation differs near the call to turnTowards.
    Critter* c = mAI->mCritter;
    Vec off = c->mPosition - mCenter;
    float a = atan2f(off.mY, off.mX);
    mAngle = fn_80015B20_inline(a + 0.05, -3.141592653589793, 3.141592653589793);
    Vec d(cosf(mAngle), sinf(mAngle), 0.0f);
    fn_vecops_inline2(d, mRadius);
    d += mCenter;
    Vec v = d - c->mPosition;
    v.mZ = 0.0f;
    fn_vecops_inline2(v, c->mSpecies->mRunSpeed / 60.0f);
    int done;
    Quat q = turnTowards(360.0f, c->getRotation(), v, &done);
    c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition + v, q);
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
    /* 0x20 */ Stopwatch unk20;
    /* 0x28 */ Path* mPath;
    /* 0x2C */ char unk2C[0xC];
    /* 0x38 */ int unk38;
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
    if (unk38 - 3 >= g_akuPiranhaCount || 10.0f < unk20.elapsed() || g_babiesRegrouping) {
        g_babiesRegrouping = 1;
        critter->unk1B8 = 1;
        ai->dropOthers();
        startBabiesRegroup(ai, mPath);
        return 1;
    }
    switch (mStep) {
    case 0: {
        mTargetPoint = randomInt(mPath->getPointCount());
        const CellPosition& pt = mPath->fn_8009F438(mTargetPoint);
        float scale = critter->mSpecies->mRunSpeed;
        ai->runTo(scale + scale, 3.0f, pt.mPosition, 1);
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
        if (fn_vecops_inline3(critter->mPosition, fn_8000E52C_inline()->mPosition) <= 7.0f) {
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
        Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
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
    if (fn_vecops_inline3(mPath->fn_8009F438(0).mPosition, critter->mPosition) > 15.0f) {
        ai->dropOthers();
        Quat rot = turnTowards(270.0f, critter->getRotation(), mPath->fn_8009F438(0).mPosition - critter->mPosition, &mFacing);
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
    /* 0x20 */ int unk20;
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
        unk20 = randomInt(mPath->getPointCount());
        const CellPosition& point = mPath->fn_8009F438(unk20);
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

int PiranhaBiteTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 145 of 282 instructions differ (ours has 8 more),
    // starting before the call to getSpeciesDamage.
    Critter* c = mAI->mCritter;
    Critter* p = fn_8000E52C_inline();
    float d = fn_vecops_inline3(c->mPosition, p->mPosition);
    if (d < c->getRadius() + fn_8000E52C_inline()->getRadius() + 1.0f) {
        p = fn_8000E52C_inline();
        if (p->mAnim != 99 && p->mAnim != 0x57 && !p->unk1B8) {
            int damage = getSpeciesDamage(c->mSpecies);
            Vec v = c->worldToLocal(fn_8000E52C_inline()->mPosition);
            v.mY = absValue(v.mX) * 0.5f;
            v[2] = 0.0f;
            fn_vecops_inline2(v, 16.0f);
            if (c->mHealth < 1000) {
                fn_vecops_inline2(v, 12.0f);
            }
            v = c->localToWorld(v) - c->mPosition;
            v = v + Vec(0.0f, 0.0f, fastSqrt(800.0f));
            int msg[2];
            msg[0] = 0x2A;
            msg[1] = (int)c;
            fn_8000E52C_inline()->handleMessage(msg);
            fn_8000E52C_inline()->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.8f, damage, -1, 0)));
            fn_8000E52C_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, 0)));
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
    /* 0x18 */ char unk18[0x10];
    /* 0x28 */ Path* mPath;
    /* 0x2C */ char unk2C[0x4];
    /* 0x30 */ Stopwatch unk30;
};

// 0x80016818
int BabiesRegroupTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->facePoint(Vec(mPath->fn_8009F438(0).mPosition));
        mStep++;
        return 0;
    case 1: {
        ai->dropOthers();
        Vec to = mPath->fn_8009F438(0).mPosition;
        to[2] = critter->mPosition.mZ;
        ai->fn_8004A098(critter->mSpecies->mWalkSpeed, 40.0f, to, 0);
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
            critter->fn_v22(1);
            return 1;
        }
        g_babiesRegrouped = 1;
        critter->unk1B8 = 1;
        mStep++;
    case 4: {
        critter->playAnim(2, 2);
        critter->setScale(g_babiesRegrouped * critter->mSpecies->mDefaultScale / 9.0f);
        Vec at(mPath->fn_8009F438(0).mPosition);
        at[2] += 1.0f;
        critter->fn_8006B21C(0.0f, at, 0, at, critter->getRotation());
        ai->fn_80005318(critter->getRotation());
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
            critter->unk1B8 = 1;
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
        critter->unk1B8 = 0;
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
    /* 0x254 */ EffectHandle unk254;
    /* 0x260 */ float unk260;
    /* 0x264 */ int unk264;
};

// 0x80016BF4
void startPiranhaBabyBreakup(CritterAI* ai)
{
    PiranhaBabyBreakupTask* task = new PiranhaBabyBreakupTask;
    task->unk260 = ai->mCritter->mOpacity / 60.0f * 0.75f;
    task->unk264 = 0;
    task->mFramesLeft = 1;
    ai->addTask(task);
}

// Plays the character's explosion (or break) effect where it is
static inline void fn_8000E52C_inline4(EffectHandle& fx, Critter* c, const char* fmt)
{
    Vec pos = c->mPosition;
    char name[256];
    sprintf(name, fmt, (const char*)c->mSpecies);
    Mat m;
    if (findNodeResource(name, 0)) {
        pos.mZ = pos.mZ - (c->getRadius() * c->mSpecies->mCollisionAspectRatio);
        c->getRotation().toTransform(pos, m);
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
    } else {
        c->getRotation().toTransform(pos, m);
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
    }
}

int PiranhaBabyBreakupTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 96 of 190 instructions differ
    // (ours has 2 fewer), starting before the call to sprintf.
    Critter* c = mAI->mCritter;
    if (unk264 == 0) {
        fn_8000E52C_inline4(unk254, c, "characters/%s/fx/fx_break");
        c->setGun(0, 0);
        unk264++;
    }
    if (--mFramesLeft < 1) {
        c->fn_v22(1);
    }
    return 3;
}

extern Vec4 g_whiteF;
extern Vec4 g_blackF;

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
    const char* fn_80016F90_inline_rel() const { return (const char*)this + unk0; }
    const char* fn_80016F90_inline() const
    {
        return unk0 == 1 ? 0 : fn_80016F90_inline_rel();
    }
    RezPtr& operator=(const RezPtr& o)
    {
        const char* p = o.fn_80016F90_inline();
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

// The rez/derez effect's settings (the same inline as jackmain/aimonsters.cpp's)
struct RezSettings {
    void fn_80016F90();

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

void RezSettings::fn_80016F90()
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

// Hurts the player when it touches it (Aku's legs)
class TouchHurtTask : public AITask {
public:
    // 0x8001B5A0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ char unk18[0x8];
};

// 0x80017144
int TouchHurtTask::step()
{
    Critter* critter = mAI->mCritter;
    float dist = fn_vecops_inline3(critter->mPosition, fn_8000E52C_inline()->mPosition);
    float radius = critter->getRadius();
    if (dist < radius + fn_8000E52C_inline()->getRadius() + 2.0f) {
        Critter* critter2 = fn_8000E52C_inline();
        if (critter2->mAnim != 99 && critter2->mAnim != 0x57 && !critter2->unk1B8) {
            int damage = getSpeciesDamage(critter->mSpecies);
            fn_8000E52C_inline()->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.8f, damage, -1, 0)));
        }
    }
    return 3;
}

void startFireAfterAnim(CritterAI* ai, const Vec& at, int anim, int mode, int a);
void startFireballAfterAnim(CritterAI* ai, const Vec& at, int anim, int mode, int a);
void fn_8001B8B4(CritterAI* ai, const Vec& at, int anim, int mode, int a, float t);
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
    /* 0x2C */ float unk2C;
};

// 0x80017300
int AkuLegsStompTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->unk1B8 = 1;
    switch (mStep) {
    case 0:
        ai->unk7C = 1;
        ai->fn_80047944();
        mStep++;
        return 0;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2: {
        Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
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
            Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
            local.mX = 0.0f;
            startFireAfterAnim(ai, local, mTurnAnim, 4, 1);
            lbl_803BE34C++;
            mStep = 2;
            return 0;
        }
        if (randomInt(10) < 3) {
            Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
            local.mX = 0.0f;
            startFireballAfterAnim(ai, local, 0x7D, 4, 0);
        } else if (randomInt(10) <= 4 && lbl_803BE34C != 6) {
            Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
            local.mX = 0.0f;
            startFireAfterAnim(ai, local, mTurnAnim, 4, 1);
            lbl_803BE34C = 0;
        } else {
            ai->dropOthers();
            Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
            local.mX = 0.0f;
            fn_8001B8B4(ai, local, mTurnAnim, 4, 2, unk2C);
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
    /* 0x2C */ int unk2C;
    /* 0x30 */ Vec mShotVelocity;  // the projectile's velocity
};

// Aims a gun at the player
static inline void fn_8001761C_inline(Critter* c, const int& i, Vec& v)
{
    CellPosition m = c->mGuns[i]->unk24->getNodePosition("m_muzzle");
    Vec a = m.mPosition;
    a.mZ = 0.0f;
    Vec b = fn_8000E52C_inline()->mPosition;
    b.mZ = 0.0f;
    Vec aim(0.0f, fn_vecops_inline3(a, b), fn_8000E52C_inline()->mPosition.mZ - m.mPosition.mZ);  // unused: only its stores are left
    v = fn_8000E52C_inline()->mPosition - m.mPosition;
    fn_vecops_inline2(v, c->mGuns[i]->unk18->mSpeed);
}

static inline void fn_8001761C_inline2(Critter* c, const int& i, Vec v)  // fires it
{
    c->mGuns[i]->mProjectileVelocity = v;
    Gun* g = c->mGuns[i].get();
    g->fn_v03();
    g->fn_v05();
}

int FireAfterAnimTask::step()
{
    // NON-MATCHING: 94 of 183 instructions differ (ours has 2 fewer), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (mState == 0) {
        c->playAnim(mAnim, unk2C);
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
    if (mState == 2 && c->mGuns[mGun].get()) {
        fn_8001761C_inline(c, mGun, mShotVelocity);
        fn_8001761C_inline2(c, mGun, mShotVelocity);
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
    /* 0x2C */ int unk2C;
    /* 0x30 */ Vec mShotVelocity;  // the projectile's velocity
};

int FireballAfterAnimTask::step()
{
    // NON-MATCHING: 100 of 190 instructions differ (ours has 7 fewer), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (mState == 0) {
        c->playAnim(mAnim, unk2C);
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
    if (mState == 2 && c->mGuns[mGun].get()) {
        fn_8001761C_inline(c, mGun, mShotVelocity);
        c->mGuns[mGun]->unk44 = "fireball";
        fn_8001761C_inline2(c, mGun, mShotVelocity);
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
    /* 0x2C */ int unk2C;
    /* 0x30 */ Vec mShotVelocity;  // the projectile's velocity
    /* 0x3C */ float unk3C;
};

int FireAheadPointTask::step()
{
    // NON-MATCHING: the original calls CritterAI::wait where ours inlines it; the
    // original's stack frame is 0x10 bytes larger; an if/else is laid out the other way round; 128
    // of 191 instructions differ (ours has 3 fewer), starting before the call to
    // CritterAI::fn_80044144.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (mState == 0) {
        ai->fn_80044144(c->mSpecies->mTurnSpeed, 3.0f, 1);
    } else if (mState == 1) {
        c->playAnim(mAnim, unk2C);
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
        if (mState == 2 && c->mGuns[mGun].get()) {
            CellPosition m = c->mGuns[mGun]->unk24->getNodePosition("m_muzzle");
            Vec a = m.mPosition;  // unused: only its stores are left
            a.mZ = 0.0f;
            Vec b = fn_8000E52C_inline()->mPosition;  // unused
            b.mZ = 0.0f;
            Vec to = c->localToWorld(Vec(0.0f, unk3C, fn_8000E52C_inline()->mPosition.mZ - m.mPosition.mZ - 1.0f));
            mShotVelocity = to - c->mPosition;
            fn_vecops_inline2(mShotVelocity, c->mGuns[mGun]->unk18->mSpeed);
            fn_8001761C_inline2(c, mGun, mShotVelocity);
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
            critter->fn_v22(0);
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
        critter->unk1B8 = 1;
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
    critter->unk1B8 = 1;
    switch (mStep) {
    case 0:
        startAkuTeleport(15.0f, ai);
        mStep++;
        return 2;
    case 1:
        lbl_803BE364 = 0;
        ai->fn_80044144(0.0f, 0.0f, 1);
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
        ai->fn_80047944();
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
        ai->fn_80044144(0.0f, 0.0f, 1);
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

int AkuAttackChoiceTask::step()
{
    // NON-MATCHING: the shared `return 1` block is the early exit's; in the original it is case
    // 0x19's, after its call (a goto there splits case 11's cross-jumped tail)
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (3 < lbl_803BE35C) {
        return 1;
    }
    lbl_803BE364 = 1;
    switch (mStep) {
    case 0:
        if (!(c->mOpacity < 1.0f)) {
            if (g_starsHitAku + g_arrowsHitAku >= 3) {
                mStep = 0x32;
            } else {
                int n = randomInt(1, 5) * 10;
                mStep = n;
                if (n == g_akuLastAttack) {
                    if (n != 10) {
                        mStep = n - 10;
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
        c->playAnim(0x85, 4);
        mStep++;
    case 11: {
        mWaveStart = c->mPosition;
        mWaveStart.mZ = c->mSpecies->mAnchorZ * c->mSpecies->mDefaultScale + mWaveStart.mZ;
        CellId id = getThingCell(c);
        CellPosition at(mWaveStart, id.mIndex);
        DamageZone::fn_8006F780("characters/aku_legs/fx/fx_flame_wave", &at, c, 1, g_identity, 1.0f, 30.0f, 0.6f, 2.0f)->fn_8006EC50();
        ai->waitAnim();
        return 1;
    }
    case 0x14:
        c->mGuns[1]->toBarrelBone(1);
        mStep++;
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
        startFireModeGun(ai, 0x86, 3);
        mStep++;
        return 3;
    case 0x1E:
        c->playAnim(0x87, 4);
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
        c->mGuns[0]->toBarrelBone(2);
        startFireModeGun(ai, 0x88, 2);
        return 1;
    case 0x32:
        c->mGuns[3]->toBarrelBone(2);
        c->mGuns[4]->toBarrelBone(2);
        startDoubleShot(ai);
        return 1;
    }
    return 3;
}

// What a gun fires (game/guntypes.cpp)
GunType* findGunType(const char* name);
static inline void fn_800184F8_inline(ProjectileDesc& d, const GunType* g, Critter* c)
{
    const int* p = (const int*)g;
    d.mEffect = (const char*)p[3];
    d.mWallBlast = (const char*)p[4];
    d.mFloorBlast = (const char*)p[5];
    d.mTargetHitEffect = (const char*)p[6];
    d.mKnockDown = p[0x14];
    d.mTellsPlayer = p[0x15];
    if (p[0x11] > 0) {
        d.mDamage = p[0x11];
    } else {
        d.mDamage = getSpeciesDamage(c->mSpecies);
    }
    d.mForce = ((const float*)p)[0x10];
}

static inline void fn_800184F8_inline2(Projectile* proj, const GunType* g)
{
    const float* f = (const float*)g;
    if (!proj) {
        return;
    }
    if (f[0xC] != 0.0f) {
        proj->fn_800C1644(((const char* const*)g)[3], 1, (int)(f[0xE] / f[0xC] * 60.0f));
    } else {
        proj->fn_800C1644((*(((const char* const*)g) + 3)), 1, (int)(60.0f * f[0xE]));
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
        Critter* critter2 = fn_8000E52C_inline();
        Vec local = critter2->worldToLocal(critter2->mPosition);
        local.mX += randomFloat(-2.0f, 2.0f);
        local.mY += randomFloat(3.0f, 6.0f);
        local[2] += randomFloat(0.5f, 3.0f);
        mFrom.mPosition = critter->localToWorld(local);
        mFrom.mCell = getThingCell(critter).mIndex;
        {
            std::auto_ptr<AttachedEffect> effect(new AttachedEffect);
            effect->fn_80107F98(*(const char**)((const char*)findGunType("stars") + 0x24), &mFrom, 5);
        }
        ai->wait(critter->mSpecies->mChargeLengths[2], 0);
        mStep++;
        return 0;
    }
    case 2: {
        GunType* type = findGunType("stars");
        ProjectileDesc desc;
        fn_800184F8_inline(desc, type, critter);
        Vec vel = fn_8000E52C_inline()->mPosition - mFrom.mPosition;
        fn_vecops_inline2(vel, type->mSpeed);
        Vec world(0.0f, 0.0f, 0.0f);
        fn_800184F8_inline2(fireProjectile(&desc, critter, &mFrom, &vel, &world, 0, ((const float*)type)[0xF]), type);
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

int DoubleShotTask::step()
{
    // NON-MATCHING: 72 of 330 instructions differ (ours has 2 more), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (mStep) {
    case 0:
        c->playAnim(0x89, 4);
        mStep++;
        ai->wait(c->mSpecies->mChargeLengths[4], 0);
        return 3;
    case 1: {
        if (!(!g_arrowsHitAku || (g_starsHitAku <= g_arrowsHitAku && g_starsHitAku))) {
            mGun = 4;
        } else {
            mGun = 3;
        }
        CellPosition m = c->mGuns[mGun]->unk24->getNodePosition("m_muzzle");
        Vec v = fn_8000E52C_inline()->mPosition - m.mPosition;
        fn_vecops_inline2(v, c->mGuns[mGun]->unk18->mSpeed);
        fn_8001761C_inline2(c, mGun, v);
        if (g_starsHitAku > g_arrowsHitAku) {
            mGun = 3;
        } else {
            mGun = 4;
        }
        GunType* g = c->mGuns[mGun]->unk18;
        ProjectileDesc d;
        fn_800184F8_inline(d, g, c);
        v.mZ = v.mZ - 0.1;
        v.mX += 1.0f;
        fn_vecops_inline2(v, g->mSpeed);
        Vec w(0.0f, 0.0f, 0.0f);
        fn_800184F8_inline2(fireProjectile(&d, c, &m, &v, &w, 0, ((const float*)g)[0xF]), g);
        v.mX -= 2.0f;
        fn_vecops_inline2(v, g->mSpeed);
        w.set(0.0f, 0.0f, 0.0f);
        fn_800184F8_inline2(fireProjectile(&d, c, &m, &v, &w, 0, ((const float*)g)[0xF]), g);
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

int AkuTeleportTask::step()
{
    // NON-MATCHING: 23 of 200 instructions differ (ours has 1 fewer), starting before the call to
    // randomInt.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    const Vec& cp = c->mPosition;
    float d = fn_vecops_inline3(cp, fn_8000E52C_inline()->mPosition);
    switch (mStep) {
    case 0:
        if (mOpacity < 1.0f) {
            mOpacity += 0.016666668f;
            c->mOpacity = mOpacity;
            return 3;
        }
        c->mOpacity = 1.0f;
        mStep++;
    case 1:
        if ((d <= mPlayerDist || 3 < lbl_803BE35C) && !lbl_803BE364) {
            mStep++;
            return 0;
        }
        return 3;
    case 2:
        if (0.0f < mOpacity) {
            mOpacity -= 0.016666668f;
            c->mOpacity = mOpacity;
            return 3;
        }
        c->mOpacity = 0.0f;
        mStep = 3;
        return 3;
    case 3: {
        Vec p = fn_8000E52C_inline()->mPosition;
        if (0.0f < mPlayerDist) {
            do {
                p = mPath->fn_8009F438(randomInt(0, mPath->getPointCount())).mPosition;
            } while (fn_vecops_inline3(fn_8000E52C_inline()->mPosition, p) < mPlayerDist);
        }
        p[2] = cp.mZ;
        ai->fn_8004A098(100.0f, 1.0f, p, 0);
        mStep++;
        return 0;
    }
    case 4:
        ai->fn_80044144(0.0f, 0.0f, 1);
        mStep++;
        return 0;
    case 5:
        if (mOpacity < 1.0f) {
            mOpacity += 0.016666668f;
            c->mOpacity = mOpacity;
            return 3;
        }
        c->mOpacity = 1.0f;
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
            desc.unk38 = 0;
            desc.mRotation = critter->getRotation();
            Vec pos = critter->getCenter();
            desc.mPosition = pos;
            desc.mPosition.mZ = critter->mSpecies->mAnchorZ * critter->mSpecies->mDefaultScale + desc.mPosition.mZ - desc.mSpecies->mAnchorZ * desc.mSpecies->mDefaultScale;
            desc.mCell = critter->mZone;
            desc.mStartAnim = 1;
            Critter* critter2 = desc.make(0);
            critter2->playAnim(0x9C, 4);
            critter2->unk1B8 = 0;
        }
        critter->playAnim(0x9D, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 1:
        critter->fn_v22(1);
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
    critter->unk1B8 = 1;
    switch (mStep) {
    case 0:
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("aku_legs");
            desc.mName = "aku_legs";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.unk38 = 0;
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
        critter->fn_v22(1);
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
        ai->fn_800432F8(critter, 0, "characters/aku_puddle/fx/fx_puddle", 0, 0, 1, 10000);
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
        ai->fn_80047944();
        mStep++;
        return 0;
    case 5: {
        Vec pos = mPath->fn_8009F438(randomInt(0, mPath->getPointCount())).mPosition;
        pos[2] = critter->mPosition.mZ;
        ai->fn_8004A098(critter->mSpecies->mWalkSpeed, 1.0f, pos, 0);
        mStep++;
        return 0;
    }
    case 6:
        ai->waitRandom(0x3C, 0xB4);
        mStep++;
        return 0;
    case 7:
        if (10.0f > fn_vecops_inline3(critter->mPosition, fn_8000E52C_inline()->mPosition) && randomInt(0, 5) >= 3) {
            mStep++;
        } else {
            mStep = 3;
        }
        return 3;
    case 8: {
        Vec local = critter->worldToLocal(fn_8000E52C_inline()->mPosition);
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

int PuddleTouchTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 57 of 203 instructions differ
    // (ours has 1 fewer), starting before the call to getSpeciesDamage.
    Critter* c = mAI->mCritter;
    if (c->unk1B8 == 0) {
        float d = fn_vecops_inline3(c->mPosition, fn_8000E52C_inline()->mPosition);
        float r = c->getRadius();
        if (d < r + fn_8000E52C_inline()->getRadius()) {
            Critter* p = fn_8000E52C_inline();
            if (p->mAnim == 0x48) {
            } else if (p->mAnim == 0x49) {
            } else {
                p->handleMessage(tempPtr(HitMessage(c, c->mPosition, 0.0f, getSpeciesDamage(c->mSpecies), -1, 0)));
                Vec v = (fn_8000E52C_inline()->mPosition - c->mPosition).normalized();
                v = v * 10.0f + Vec(0.0f, 0.0f, 25.0f);
                fn_8000E52C_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, getSpeciesDamage(c->mSpecies))));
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

int PuddleFadeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 80 of 211 instructions differ,
    // starting before the call to Critter::takeDamage.
    Critter* c = mAI->mCritter;
    if (c->mHealth == 0) {
        c->fn_v22(0);
    }
    switch (mStep) {
    case 0:
        c->takeDamage((int)c->mHonor);
        c->playAnim(0x70, 4);
        mStep++;
    case 1:
        if (0.0f < mOpacity) {
            mOpacity -= 0.016666668f;
            c->mOpacity = mOpacity;
            return 3;
        }
        mStep++;
    case 2:
        break;
    default:
        return 1;
    }
    lbl_803BE358 = 0;
    CritterDesc d;
    d.mSpecies = loadSpecies("aku_legs");
    d.mName = "aku_legs bosspath";
    d.mOwner = c->mOwner.mList;
    d.mOwnerIndex = c->mOwnerIndex;
    d.unk38 = 0;
    d.mRotation = c->getRotation();
    float best = 0.0f;
    Vec at = fn_8000E52C_inline()->mPosition;
    for (int i = 0; i < mPath->getPointCount(); i++) {
        float dist = fn_vecops_inline3(fn_8000E52C_inline()->mPosition, mPath->fn_8009F438(i).mPosition);
        if (dist > best) {
            at = mPath->fn_8009F438(i).mPosition;
            best = dist;
        }
    }
    at.mZ = c->mSpecies->mDefaultScale * c->mSpecies->mAnchorZ + at.mZ - d.mSpecies->mAnchorZ * d.mSpecies->mDefaultScale;
    d.mPosition = at;
    d.mCell = c->mZone;
    d.mStartAnim = 1;
    d.make(0)->mOpacity = 1.0f;
    c->fn_v22(1);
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
        mAI->fn_80044144(0.0f, 0.0f, 1);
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
        CellPosition mid = critter->mGuns[group]->unk24->getNodePosition("m_muzzle");
        Vec to = fn_8000E52C_inline()->mPosition;
        if (sweepCritter(critter, 0.1f, mid.mPosition, to, &hit, 0x10) && hit.mThing == fn_8000E52C_inline()) {
            mAI->fn_80049944((Critter*)hit.mThing, mAnim, 4, group, 0, 0);
            critter->unk1B8 = 0;
            mStep = 4;
            return 0;
        }
        return 1;
    } else if (mStep == 3) {
        mAI->punch(mAnim, 4);
        critter->unk1B8 = 0;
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
JACK_BEHAVIOUR("cop_path", fn_80011598);
JACK_BEHAVIOUR("cop_message", fn_80014280);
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
JACK_BEHAVIOUR("whip_minion_message", fn_8000E868);
JACK_BEHAVIOUR("kid_trapped", fn_8000E52C);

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
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 25.0f;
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
    task->unk20.reset();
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
    ai->unk7C = 1;
    ai->addTask(task);
}

// 0x8001ACB0
void startFlyingCopLand(CritterAI* ai)
{
    FlyingCopLandTask* task = new FlyingCopLandTask;
    task->mStep = 0;
    *(int*)task->unk18 = ai->mCritter->mAnim;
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
void startSwimTo(float speed, float r2, CritterAI* ai, const Vec& to, int arg)
{
    SwimToTask* task = new SwimToTask;
    task->mTarget = to;
    task->mSpeed = speed;
    task->mCloseEnough = r2;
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
    task->unk20.reset();
    task->unk38 = g_akuPiranhaCount;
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
    task->unk20 = 0;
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
    *(int*)(task->unk18 + 8) = g_akuPiranhaCount;
    task->mStep = 0;
    task->unk30.reset();
    *(int*)(task->unk18 + 0xC) = 0;
    ai->addTask(task);
}

// 0x8001B428
static void akuPiranhaBabyOuchMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    if (msg[0] == 3) {
        if (!critter->unk1B8) {
            critter->takeDamage(msg[6]);
            critter->setKnockback(((const float*)msg)[5]);
        } else {
            critter->setKnockback(((const float*)msg)[5] * 0.25f);
        }
        critter->setLastHit((const Vec*)(msg + 2), 0);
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
    *(int*)((char*)task + 0x1C) = 3;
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
    task->unk2C = atof(arg);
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
    task->unk2C = mode;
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
    task->unk2C = mode;
    ai->addTask(task);
}

// 0x8001B8B4
void fn_8001B8B4(CritterAI* ai, const Vec& at, int anim, int mode, int arg, float dist)
{
    FireAheadPointTask* task = new FireAheadPointTask;
    task->mAim = at;
    task->mState = 0;
    task->mGun = arg;
    task->mAnim = anim;
    task->unk2C = mode;
    task->unk3C = dist;
    ai->addTask(task);
}

// 0x8001B95C
static void akuDragonOuchMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && (const char*)msg[8] && strcmp("fireball", (const char*)msg[8]) == 0) {
        critter->mHonor = msg[6];
        critter->setKnockback(0.0f);
        critter->setLastHit((const Vec*)(msg + 2), 0);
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
    if (msg[0] == 3 && (const char*)msg[8]) {
        if (strcmp("star", (const char*)msg[8]) == 0) {
            g_starsHitAku++;
        } else if (strcmp("arrow", (const char*)msg[8]) == 0) {
            g_arrowsHitAku++;
        } else if (strcmp("baseball", (const char*)msg[8]) == 0) {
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
void startAkuTeleport(float t2, CritterAI* ai)
{
    AkuTeleportTask* task = new AkuTeleportTask;
    task->mStep = 0;
    task->mPlayerDist = t2;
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
void startPuddleTouch(float t2, CritterAI* ai)
{
    PuddleTouchTask* task = new PuddleTouchTask;
    task->mStep = 0;
    task->unk18 = t2;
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
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && !critter->unk1B8 && (const char*)msg[8] &&
        strcmp("double_jump_attack", (const char*)msg[8]) == 0) {
        critter->mHonor = 500.0f;
        critter->setKnockback(0.0f);
        critter->setLastHit((const Vec*)(msg + 2), 0);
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);

inline void* findSoundResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

inline void* findNodeResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), a);
}

#include "elem/unk_static88.h"
