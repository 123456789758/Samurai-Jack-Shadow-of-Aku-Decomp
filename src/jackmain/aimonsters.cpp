#line 2 "c:/ad/jack/src/jackmain/aimonsters.cpp"
// The file name is made up (the original's isn't known).
// The enemies' behaviours (zombies, the shade, ants, the bat robots, the rokrakadon and its
// eyeballs): behaviour tasks of the AI controller, which run a step machine each frame, the
// factories that make them from the level's behaviour names and the message handlers. The names are
// made up, and the unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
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
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "elem/mud/cellposition.h"
#include "game/path.h"
#include "jackmain/damagezone.h"
#include "jackmain/aicontroller.h"
#include "elem/unk_atof.h"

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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" long long OSGetTime(void);
class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
int randomInt(int lo, int hi);    // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
float randomFloat(float lo, float hi);
float angleBetween(const Quat& a, const Quat& b);
CellId getThingCell(Thing* o);   // its cell
int getSpeciesDamage(Species* p);       // its damage (jackmain/species.cpp)
void* findNodeResource(const char* name, ResourceSet* a);  // a 'node' resource
void* findSoundResource(const char* name, ResourceSet* a);  // a 'wave' resource
void fn_8000DA14(CritterAI* ai);
void fn_8000DBAC(CritterAI* ai, int a, int b);
void fn_8000DC50(CritterAI* ai);
void makeRokrakadonOuch(CritterAI* ai, const char* arg);
void makeRokrakadonEyeballOuch(CritterAI* ai, const char* arg);
void makeBatRobotBossOuch(CritterAI* ai, const char* arg);

extern Vec4 g_whiteF;
extern Vec4 g_blackF;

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
    HitMessage(Critter* from, const Vec& p, float amount, int kind, int a, int b) : unk0(3), unk4(from), unk8(p), mDamage(amount), unk18(kind), unk1C(a), unk20(b)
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

int g_rokrakadon = 0;
int g_antsAttacking = 0;
int g_batRobotsOut = 0;
int lbl_803BE304 = 0;
int g_rokrakadonEyesOut = 0;  // the rokrakadon's eyes that are out
int lbl_803BE30C = 0;
extern Stopwatch g_antAttackTime;

static inline float fn_80006514_inline4(const Vec& a, const Vec& b)  // squared distance
{
    return (a.mX - b.mX) * (a.mX - b.mX) + (a.mY - b.mY) * (a.mY - b.mY) +
           (a.mZ - b.mZ) * (a.mZ - b.mZ);
}

static inline Critter* fn_80006514_inline()  // the player
{
    return (Critter*)g_sim->playerCritter;
}

// Plays the character's explosion (or break) effect where it is and hides it
static inline void fn_80006514_inline2(EffectHandle& fx, Critter* c, const char* fmt)
{
    Vec pos = c->mPosition;
    char name[256];
    sprintf(name, fmt, (const char*)c->mSpecies);
    Mat m;
    if (findNodeResource(name, 0)) {
        pos.mZ -= c->getRadius() * c->mSpecies->mCollisionAspectRatio;
        c->getRotation().toTransform(pos, m);
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
    } else {
        c->getRotation().toTransform(pos, m);
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
    }
}

class Class_80006514 : public AITask {
public:
    // 0x8000D5D4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ Vec mDir;
    /* 0x28 */ Vec unk28;
    /* 0x34 */ EffectHandle unk34;
};

int Class_80006514::step()
{
    // NON-MATCHING: the original's stack frame is 0x60 bytes smaller; 81 of 643 instructions
    // differ, starting before the call to Critter::playAnim.
    CritterAI* const ai = mAI;
    Critter* c = ai->mCritter;
    switch (mStep) {
    case 0:
        c->playAnim(2, 2);
        mStep++;
        return 0;
    case 1:
        ai->waitPlayerAway(unk18);
        mStep++;
        return 0;
    case 2:
        c->playAnim(3, 2);
        mStep++;
        return 0;
    case 3:
        ai->waitPlayerAway(unk18 - 2.0f);
        mStep++;
        return 0;
    case 4:
        ai->unk7C = 1;
        ai->fn_80044144(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 5:
        c->playAnim(0x9E, 4);
        mStep++;
        return 0;
    case 6:
        ai->waitAnim();
        mStep++;
        return 0;
    case 7: {
        Vec p = c->localToWorld(Vec(0.0f, 0.0f, c->mScale * -2.0f));
        c->fn_800683D4(0.0f, p, c->getRotation());
        c->playAnim(0xA1, 3);
        mStep++;
    }
    case 8: {
        float pz = fn_80006514_inline()->mPosition.mZ;
        float cz = c->mPosition.mZ;
        float z = pz - cz + randomInt(0, 10) / 10.0f;
        Vec p = c->localToWorld(Vec(0.0f, 0.0f, z));
        ai->fn_8004A098(5.0f, 1.0f, p, 0);
        mStep++;
        return 0;
    }
    case 9:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mStep++;
        return 0;
    case 10:
        c->playAnim(0xA3, 4);
        mStep++;
    case 11:
        ai->waitAnim();
        mStep++;
        return 0;
    case 12: {
        ai->dropOthers();
        c->playAnim(0x2A, 2);
        mDir = fn_80006514_inline()->mPosition - c->mPosition;
        fn_vecops_inline2(mDir, 2000.0f);
        Vec to = c->mPosition + mDir;
        ai->walkTo(c->mSpecies->mRunSpeed, 1.0f, to, 0);
        mStep++;
        return 2;
    }
    case 13: {
        mDir.mZ = 0.0f;
        fn_vecops_inline2(mDir, 0.5f);
        SweepHit hit;
        Vec to = c->mPosition + mDir;
        if (sweepCritter(c, c->getRadius(), c->mPosition, to, &hit, 0x10) == 0) {
            if (fn_vecops_inline3(unk28, c->mPosition) >= (c->mSpecies->mWalkSpeed / 120.0f)) {
                unk28 = c->mPosition;
                return 3;
            }
        }
        mStep++;
        return 3;
    }
    case 14:
        ai->dropOthers();
        fn_80006514_inline2(unk34, c, "characters/%s/fx/fx_explode");
        c->setGun(0, 0);
        mStep++;
    case 15: {  // hits the player if it is close, then (case 16) removes the character
        Critter* p = fn_80006514_inline();
        float d = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (d < 4.0f && 99 != p->mAnim && 0x57 != p->mAnim && !p->unk1B8) {
            p->handleMessage(tempPtr(HitMessage(c, c->mPosition, 0.4f, getSpeciesDamage(mAI->mCritter->mSpecies), 0x40, 0)));
            mStep++;
            return 3;
        }
    }
    case 16:
        c->fn_v22(1);
        return 1;
    default:
        return 3;
    }
    mStep++;
    return 0;
}

class BatRobotShootTask : public AITask {
public:
    // 0x8000D6BC: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
};

// 0x80006F20
int BatRobotShootTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        critter->playAnim(2, 2);
        mStep++;
        return 0;
    case 1:
        ai->waitPlayerAway(unk18);
        mStep++;
        return 0;
    case 2:
        critter->playAnim(3, 2);
        mStep++;
        return 0;
    case 3:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mStep++;
        return 0;
    case 4:
        ai->unk7C = 1;
        ai->fn_80044144(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 5:
        critter->playAnim(0x9E, 4);
        mStep++;
        return 0;
    case 6:
        ai->waitAnim();
        mStep++;
        return 0;
    case 7: {
        Vec pos = critter->localToWorld(Vec(0.0f, 0.0f, critter->mScale * -2.0f));
        critter->fn_800683D4(0.0f, pos, critter->getRotation());
        critter->playAnim(0xA1, 3);
        mStep++;
    }
    case 8: {
        float pz = fn_80006514_inline()->mPosition.mZ;
        float cz = critter->mPosition.mZ;
        float z = pz - cz + randomInt(0, 10) / 10.0f;
        Vec pos = critter->localToWorld(Vec(0.0f, 0.0f, z));
        ai->fn_8004A098(5.0f, 1.0f, pos, 0);
        mStep++;
        return 0;
    }
    case 9:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mStep++;
        return 0;
    case 10:
        ai->startShootNowAndThen(30.0f, 0x91);
        mStep++;
        return 2;
    case 11:
        fn_8000DA14(ai);
        mStep++;
        return 2;
    default:
        return 3;
    }
    mStep++;
    return 0;
}

class BatRobotHoverTask : public AITask {
public:
    // 0x8000D77C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ Vec mDir;
    /* 0x28 */ int unk28;
    /* 0x2C */ EffectHandle unk2C;
};

int BatRobotHoverTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x60 bytes smaller; 87 of 538 instructions differ
    // (ours has 2 fewer), starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* const c = ai->mCritter;
    switch (mStep) {
    case 0:
        unk28 = 0;
        ai->unk7C = 1;
        c->playAnim(0xA1, 2);
        fn_8000DA14(ai);
        mStep++;
        return 2;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2:
        ai->waitPlayerAway(unk18);
        mStep++;
        return 0;
    case 3:
        mDir = fn_80006514_inline()->mPosition - c->mPosition;
        mStep++;
    case 4: {
        ai->dropOthers();
        Vec d = mDir;
        fn_vecops_inline2(d, 10.0f);
        Vec l = c->worldToLocal(d);
        l.mX += randomInt(-1000, 1001) / 900.0f;
        l.mZ += randomInt(-1000, 1001) / 900.0f;
        d = c->localToWorld(l);
        Vec to = c->mPosition + d;
        ai->walkTo(c->mSpecies->mRunSpeed, 1.0f, to, 0);
        mStep++;
        return 2;
    }
    case 5: {
        if (300 < ++unk28) {
            mStep++;
            return 3;
        }
        Vec d(mDir.mX, mDir.mY, 0.0f);
        fn_vecops_inline2(d, 0.5f);
        SweepHit hit;
        Vec to = c->mPosition + d;
        if (!sweepCritter(c, c->getRadius(), c->mPosition, to, &hit, 0x10)) {
            mStep = 4;
            return 3;
        }
        mStep++;
        return 3;
    }
    case 6:
        ai->dropOthers();
        fn_80006514_inline2(unk2C, c, "characters/%s/fx/fx_break");
        c->setGun(0, 0);
        mStep++;
    case 7: {  // hits the player if it is close, then (case 8) removes the character
        Critter* p = fn_80006514_inline();
        float d = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (d < 5.0f && 99 != p->mAnim && 0x57 != p->mAnim && !p->unk1B8) {
            p->handleMessage(tempPtr(HitMessage(c, c->mPosition, 0.4f, getSpeciesDamage(mAI->mCritter->mSpecies), 0x40, 0)));
            mStep++;
            return 3;
        }
    }
    case 8:
        c->fn_v22(1);
        return 1;
    }
    return 3;
}

class BatRobotHoverShootTask : public AITask {
public:
    // 0x8000D864: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
};

// 0x80007AC0
int BatRobotHoverShootTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->unk7C = 1;
        critter->playAnim(0xA1, 2);
        mStep++;
        return 3;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2:
        ai->startShootNowAndThen(30.0f, 0xA1);
        mStep++;
        return 2;
    case 3:
        fn_8000DA14(ai);
        mStep++;
        return 2;
    }
    return 1;
}

class BatRobotEmitTask : public AITask {
public:
    // 0x8000D924: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
};

int BatRobotEmitTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->unk7C = 1;
        c->playAnim(0xA1, 2);
        mStep++;
        return 0;
    case 1: {
        Vec p = c->localToWorld(Vec((float)(randomInt(-5, 5)), (float)(20.0f / c->mSpecies->mDefaultScale + randomInt(0, 5) / c->mSpecies->mDefaultScale), randomInt(-3, 3)));
        ai->fn_8004A098(15.0f, 1.0f, p, 0);
        mStep++;
        return 3;
    }
    case 2:
        ai->wait(0xF, 0);
        mStep++;
        return 0;
    case 3: {
        SweepHit hit;
        Vec to = c->mPosition + Vec(0.0f, 0.0f, -100.0f);
        sweepCritter(c, 0.3f, c->mPosition, to, &hit, 0x10);
        hit.mPoint.mZ += randomInt(0, 0x14) / 10.0f;
        ai->fn_8004A098(3.0f, 0.3f, hit.mPoint, 0);
        mStep++;
        return 2;
    }
    case 4:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mStep++;
        return 0;
    case 5:
        ai->startShootNowAndThen(30.0f, 0x91);
        mStep++;
        return 2;
    case 6:
        fn_8000DA14(ai);
        mStep++;
        return 2;
    }
    return 3;
}

class Class_80007EC0 : public AITask {
public:
    // 0x8000D9E4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ Vec mDir;
    /* 0x28 */ Vec mPos;  // where it is
    /* 0x34 */ float mHighestPoint;
};

// 0x80007EC0
int Class_80007EC0::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->wait(randomInt(0x78, 0xF0), 0);
        mStep++;
        return 0;
    case 1:
        mPos = critter->mPosition;
        mDir = Vec(0.0f, 0.0f, 0.0f);
        mDir.mX += randomFloat(-2.0f, 2.0f);
        mDir.mY += randomFloat(-2.0f, 2.0f);
        mDir.mZ += randomFloat(-2.0f, 2.0f);
        if (mPos.mZ + mDir.mZ > mHighestPoint) {
            mDir.mZ = mHighestPoint - randomFloat(0.0f, 2.0f);
        }
        mStep++;
    case 2: {
        SweepHit hit;
        const Vec& from = mPos;
        Vec to = from + mDir;
        if (!sweepCritter(critter, critter->getRadius(), mPos, to, &hit, 0x10)) {
            mStep = 4;
        } else {
            mStep = 1;
        }
        return 3;
    }
    case 3: {
        Vec delta = -mDir;
        fn_vecops_inline2(delta, 0.25f);
        Vec to = mPos + delta;
        ai->walkTo(critter->mSpecies->mWalkSpeed, 1.0f, to, 1);
        mStep++;
        return 0;
    }
    case 4:
        fn_vecops_inline2(mDir, 2.0f);
        ai->walkTo(2.0f, 1.0f, mPos + mDir, 0);
        mStep = 0;
        return 0;
    case 5: {
        Vec delta = -mDir;
        fn_vecops_inline2(delta, 0.25f);
        Vec to = mPos + delta;
        ai->walkTo(critter->mSpecies->mWalkSpeed, 1.0f, to, 1);
        mStep = 0;
        return 0;
    }
    }
    return 3;
}

// The zombies' weapon hit
// A bone's position, by value (as in aienemies.cpp)
static inline Vec fn_8000EBC8_inline(Critter* c, int a)
{
    const WeaponBone& r = c->mWeaponTracker->fn_80087250(a);
    return r.fn_80086B44_inline();
}

// 0x800083AC
static void fn_800083AC(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = fn_8000EBC8_inline(critter, arg);
    Critter* critter3 = fn_80006514_inline();
    hit->mThing->asCritter();
    Critter* critter2 = (Critter*)hit->mThing->asCritter();
    if (critter2 == critter3) {
        if (critter2->fn_8006B860()) {
            critter->playAnim(0xAC, 4);
        }
        int damage = getSpeciesDamage(critter->mSpecies);
        critter2->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 0.0f, damage, -1, 0)));
    }
}

// A zombie
class ZombieShambleTask : public AITask {
public:
    // 0x8000DA80: the implicit destructor
    virtual int step();
    virtual int onEvent(int msg);

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ float mAngle;
};

int ZombieShambleTask::step()
{
    // NON-MATCHING: 172 of 702 instructions differ, starting before the call to strlen.
    CritterAI* ai = mAI;
    Critter* p = fn_80006514_inline();
    Critter* c = ai->mCritter;
    if (!c->mWeaponTracker) {
        WeaponTracker* w = new WeaponTracker(ai->mCritter, fn_800083AC);
        w->mBoneNames[9] = "m_Swordtip";
        w->mBoneNames[3] = "m_hand_r";
    }
    switch (mStep) {
    case 0:
        ai->dropOthers();
        ai->playAnimAndWait(2);
        mStep = 1;
        return 3;
    case 1:
        ai->waitPlayerAway(unk18);
        mStep = 3;
        return 0;
    case 2: {
        Vec d(cosf(mAngle * 0.017453292f), sinf(mAngle * 0.017453292f), 0.0f);
        fn_vecops_inline2(d, 5.0f);
        Vec mid = (p->mPosition + c->mPosition) / 2.0f;
        d = mid + d;
        c->playAnim(0x28, 2);
        ai->runTo(c->mSpecies->mRunSpeed, 1.0f / 2.0f, d, 1);
        mStep = 3;
        return 0;
    }
    case 3: {
        Vec d = p->mPosition - c->mPosition;
        float dist = fastSqrt(d.lengthSquared());
        if (5.0f > dist) {
            c->playAnim(0x28, 2);
            fn_vecops_inline2(d, mAI->mCritter->mSpecies->mWalkSpeed);
            c->mAnimPlayer->setSpeed(c->mSpecies->mWalkAnimSpeed);
            SweepHit hit;
            if (sweepCritter(c, 0.1f, c->mPosition, p->mPosition, &hit, 0x10) && hit.mThing != p) {
                mStep = 2;
            }
        } else {
            c->playAnim(0x2A, 2);
            fn_vecops_inline2(d, mAI->mCritter->mSpecies->mRunSpeed);
            c->mAnimPlayer->setSpeed(c->mSpecies->mRunAnimSpeed);
        }
        int done;
        const Quat& q = mAI->fn_80044144_inline(c->getRotation(), d, &done);
        d = c->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - c->mPosition;
        fn_vecops_inline2(d, c->mSpecies->mRunSpeed);
        ai->CritterController::mVelocity = d;
        ai->moveWithGravity(q, d, 1, 0);
        if (!(3.0f <= dist)) {
            c->mWeaponTracker->forget(-1);
            if ((int)randomInt(100) > 0x32) {
                startComboAttack(1.0f, ai, "att_comboa", randomInt(2) + 1, 1);
            } else {
                startComboAttack(1.0f, ai, "att_combob", randomInt(3) + 1, 1);
            }
            mStep = 5;
            return 0;
        }
        if (dist > 15.0f) {
            mStep = 0;
        }
        return 3;
    }
    case 5:
        c->playAnim(1, 4);
        ai->wait(randomInt(0x32, 100), 0);
        mStep = 3;
        return 0;
    default:
        return 3;
    }
    mStep = 3;
    return 0;
}

class Class_80008FE4 : public AITask {
public:
    // 0x8000DB7C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

// 0x80008FE4
int Class_80008FE4::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    float reach = critter->mSpecies->mAttackRadius;
    int wait;
    switch (mStep) {
    case 0:
        ai->startRunAtPlayer(2.0f, unk1C, 1);
        mStep++;
        return 2;
    case 1:
        ai->waitPlayerAway(reach + 2.0f);
        mStep++;
        return 0;
    case 2:
        if (fabsf(angleBetween(critter->getRotation(), fn_80006514_inline()->getRotation())) < 1.6) {
            ai->dropOthers();
            fn_8000DC50(ai);
            mStep++;
            return 2;
        }
        mStep = 6;
        return 3;
    case 3:
        wait = 0x1E;
        ai->waitRandom(0xF, wait);
        mStep++;
        return 0;
    case 4: {
        Vec delta = fn_80006514_inline()->mPosition - critter->mPosition;
        fn_vecops_inline2(delta, 1.3f);
        Vec to = critter->mPosition + delta;
        ai->walkTo(critter->mSpecies->mWalkSpeed, 0.2f, to, 0);
        mStep++;
        return 2;
    }
    case 5:
        ai->shootAtPlayer(0x87, 1);
        mStep = 9;
        return 3;
    case 6:
        ai->waitPlayerAway(reach);
        mStep++;
        return 0;
    case 7:
        ai->dropOthers();
        fn_8000DC50(ai);
        mStep++;
        return 2;
    case 8:
        if (randomInt(-1, 1) != 0) {
            ai->shootAtPlayer(0x85, 1);
        } else {
            ai->shootAtPlayer(0x86, 1);
        }
        mStep = 10;
        return 3;
    case 9:
        fn_8000DC50(ai);
        mStep++;
        return 2;
    case 10:
        ai->playAnimAndWait(0x91);
        mStep++;
        return 3;
    case 11:
        wait = 0x3C;
        ai->waitRandom(0xF, wait);
        mStep++;
        return 0;
    case 12:
        if (fn_vecops_inline3(critter->mPosition, fn_80006514_inline()->mPosition) <= reach) {
            mStep = 2;
        } else {
            mStep = 0;
        }
        return 3;
    }
    return 3;
}

// 0x8000DBAC
void fn_8000DBAC(CritterAI* ai, int arg, int valueB)
{
    Class_80008FE4* class_80008FE4 = new Class_80008FE4;
    class_80008FE4->unk1C = arg;
    class_80008FE4->unk20 = valueB;
    class_80008FE4->mStep = 0;
    class_80008FE4->unk18 = 0;
    ai->addTask(class_80008FE4);
}

class Class_800093D0 : public AITask {
public:
    // 0x8000DC20: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mFramesLeft;
};

// 0x800093D0
int Class_800093D0::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        if (critter->fn_8006B860()) {
            if ((unsigned long)(critter->mAnim - 0x85) > 2) {
                ai->dropOthers();
                critter->unk1B8 = 1;
                mFramesLeft = randomInt(0x3C, 0xB4);
                mStep++;
            } else {
                critter->unk1B8 = 0;
                return 3;
            }
        } else {
            critter->unk1B8 = 0;
            return 3;
        }
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2:
        ai->playAnimAndWait(ai->fn_80005A98(0x52, 1));
        mStep++;
        return 3;
    case 3:
        if (critter->mAnim == 0xAC) {
            mStep = 2;
        }
        if (fn_vecops_inline3(critter->mPosition, fn_80006514_inline()->mPosition) > critter->mSpecies->mAttackRadius + 2.0f) {
            critter->fn_8006B858(0);
        }
        if (--mFramesLeft < 0) {
            critter->fn_8006B858(0);
        }
        if (!critter->fn_8006B860()) {
            critter->unk1B8 = 0;
            fn_8000DBAC(ai, 0x2A, 0x86);
            mStep = 0;
            return 1;
        }
        break;
    }
    return 3;
}

// 0x80009610
// The zombies' messages
static void zombieMessage(CritterAI* ai, const int* msg)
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
    case 3:
        if (!critter->fn_8006B860() || msg[7] == 2) {
            if (!critter->unk1B8) {
                critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
                critter->setKnockback(((const float*)msg)[5]);
                if (!critter->mHealth && !(critter->mFlags & 0x1000000)) {
                    ai->dropOthers();
                    ai->startBreakApart();
                    return;
                }
            } else {
                critter->setKnockback(((const float*)msg)[5] * 0.25f);
            }
            makeOuch(ai, 0);
        } else {
            startAnimTowardsPlayer(ai, ai->fn_80005A98(0xCF, 0), 5, 1.0f);
        }
        break;
    }
}

// The shade
class ShadeTask : public AITask {
public:
    virtual ~ShadeTask();
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ Sound* mScream;
    /* 0x20 */ void* unk20;
};

// 0x800097A0
// Makes the shade's behaviour, with a scream for the shade itself
static void makeShade(CritterAI* ai, const char* arg)
{
    ShadeTask* task = new ShadeTask;
    task->mStep = 0;
    task->mScream = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 7.0f;
    }
    if (strcmp((const char*)ai->mCritter->mSpecies, "shade") == 0) {
        std::string name;
        if (randomInt(3) == 1) {
            name = "characters/shade/sounds/scream";
        } else {
            name = "characters/shade/sounds/scream_1";
        }
        task->unk20 = findSoundResource(name.c_str(), 0);
        if (task->unk20) {
            task->mScream = createSound((const SoundData*)task->unk20, 0x20, 0);
        }
    }
    ai->addTask(task);
}

int ShadeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 161 of 516 instructions differ,
    // starting before the call to CritterAI::fn_80047944.
    CritterAI* ai = mAI;
    Critter* p = fn_80006514_inline();
    Critter* c = ai->mCritter;
    if (!c->mOwner.mList) {
        return 1;
    }
    switch (mStep) {
    case 0:
        ai->fn_80047944();
        c->mOpacity = 0.0f;
        mStep = 1;
        ai->unk7C = 1;
        return 2;
    case 1:
        ai->waitPlayerAway(unk18);
        mStep = 2;
        return 0;
    case 7:
        ai->wait(randomInt(0x78, 600), 0);
        mStep = 2;
        return 0;
    case 2: {
        float a = randomInt(0, 0x168);
        Vec d(cosf(a), sinf(a), 0.0f);
        d = d * randomInt(3, 7);
        d[2] = randomInt(0x32) / 20.0f;
        float m;
        if (0.0 < d[2]) {
            m = 2.5f;
            if (d[2] < 2.5f) {
                m = d[2];
            }
        } else {
            m = 0.0f;
        }
        d[2] = m;
        d = p->mPosition + d;
        SweepHit hit;
        if (sweepSphere(d, 0.1f, p->mPosition, &hit)) {
            d = hit.mPoint;
        }
        int done = 0;
        Quat q = mAI->fn_80044144_inline2(c->getRotation(), fn_80006514_inline()->mPosition - d, &done);
        c->fn_800683D4(0.0f, d, q);
        mStep = 4;
        return 0;
    }
    case 3: {
        Vec d = c->mPosition - p->mPosition;
        d.mX += randomInt(-0x46, 0x46) / 6.0f;
        d.mY += randomInt(-0x46, 0x46) / 6.0f;
        d[2] += randomInt(0, 0x1E) / 12.0f;
        d = fn_80006514_inline()->mPosition - d;
        c->playAnim(0x2A, 2);
        ai->fn_8004A098(c->mSpecies->mRunSpeed, 1.0f, d, 0);
        mStep = 8;
        return 2;
    }
    case 4:
        ai->fadeIn(c->mSpecies->mFallDamageBegin, 0.8f);
        mStep = 5;
        return 2;
    case 5: {
        Vec d = p->mPosition - c->mPosition;
        int done = 0;
        Quat q = mAI->fn_80044144_inline3(0.5f, c->getRotation(), d, &done);
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition, q);
        if (!done) {
            return 3;
        }
        c->playAnim(0x86, 4);
        if (mScream) {
            if (mScream->is3D()) {
                mScream->setPosition(c->mPosition);
            }
            if (!mScream->isPlaying()) {
                mScream->play();
            }
        }
        mStep = 6;
        return 0;
    }
    case 6: {
        int done = ai->fn_800063C4();
        if (done) {
            mStep = 0xB;
        } else {
            Vec d = fn_80006514_inline()->mPosition - c->mPosition;
            Quat q = mAI->fn_80044144_inline3(0.5f, c->getRotation(), d, &done);
            c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition, q);
        }
        return 3;
    }
    case 11:
        ai->fn_800416E4(0);
        mStep = 0xC;
        return 0;
    case 8:
        ai->fadeIn(c->mSpecies->mFallDamageBegin, 0.6f);
        mStep = 0xC;
        return 0;
    case 12:
        ai->fadeOut(c->mSpecies->mFallDamageBegin, 0.0f);
        mStep = 0xD;
        return 0;
    case 13:
        ai->dropOthers();
        mStep = 2;
        return 0;
    default:
        return 3;
    }
    mStep = 2;
    return 0;
}

class ShadeLtTask : public AITask {
public:
    // 0x8000DD48: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
};

// 0x8000A450
int ShadeLtTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->fn_80047944();
        critter->mOpacity = 0.0f;
        ai->unk7C = 1;
        mStep = 1;
        return 2;
    case 1:
        ai->waitPlayerAway(unk18);
        mStep = 2;
        return 3;
    case 2:
        ai->circlePlayer(unk18, 1, 1);
        mStep = 3;
        return 2;
    case 3:
        ai->waitRandom(0x78, 0x1E0);
        mStep = 4;
        return 0;
    case 4:
        ai->fadeIn(critter->mSpecies->mFallDamageBegin, 0.5f);
        mStep = 5;
        return 2;
    case 5:
        ai->waitRandom(300, 600);
        mStep = 6;
        return 0;
    case 6:
        ai->dropOthers();
        ai->fn_80049798(0.0f, 1);
        critter->playAnim(0x85, 4);
        mStep = 7;
        return 0;
    case 7:
        ai->waitAnim();
        mStep = 8;
        return 0;
    case 8:
        ai->dropOthers();
        ai->fn_800416E4(0);
        mStep = 9;
        return 0;
    case 9:
        ai->dropOthers();
        mStep = 2;
        return 0;
    }
    return 3;
}

// 0x8000A624
// The ants' bite
static void antBite(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = fn_8000EBC8_inline(critter, arg);
    Critter* critter3 = fn_80006514_inline();
    hit->mThing->asCritter();
    Critter* critter2 = (Critter*)hit->mThing->asCritter();
    if (critter2 == critter3 && (unsigned long)(critter2->mAnim - 0x70) > 9) {
        int damage = getSpeciesDamage(critter->mSpecies);
        critter2->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 0.0f, damage, -1, 0)));
    }
}

// An ant
class AntTask : public AITask {
public:
    // 0x8000DE70: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
    /* 0x28 */ Stopwatch unk28;
};

int AntTask::step()
{
    // NON-MATCHING: 59 of 875 instructions differ (ours has 5 fewer), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* p = fn_80006514_inline();
    Critter* c = ai->mCritter;
    if (g_antAttackTime.elapsed() > 4.0f) {
        if (g_antsAttacking > 0) {
            g_antsAttacking--;
        }
        g_antAttackTime.reset();
    }
    if (!ai->mCritter->mWeaponTracker) {
        WeaponTracker* w = new WeaponTracker(ai->mCritter, antBite);
        w->mBoneNames[13] = "L_drill_bit";
    }
    switch (mStep) {
    case 0:
        ai->fn_80047944();
        mStep++;
        return 0;
    case 1:
        ai->waitPlayerAway(unk18);
        unk20 = 0xF0;
        mStep++;
        return 0;
    case 2: {
        Critter* me = mAI->mCritter;
        Vec d = p->mPosition - me->mPosition;
        float dist = fastSqrt(d.lengthSquared());
        if (dist < 5.0f) {
            c->playAnim(0x28, 2);
            fn_vecops_inline2(d, mAI->mCritter->mSpecies->mWalkSpeed);
            c->mAnimPlayer->setSpeed(c->mSpecies->mWalkAnimSpeed);
        } else {
            c->playAnim(0x2A, 2);
            fn_vecops_inline2(d, mAI->mCritter->mSpecies->mRunSpeed);
            c->mAnimPlayer->setSpeed(c->mSpecies->mRunAnimSpeed);
        }
        int done;
        Quat q = mAI->fn_80044144_inline(c->getRotation(), d, &done);
        ai->CritterController::mVelocity = d;
        if (unk20 < 1) {
            mStep = 0xC;
            return 3;
        }
        unk20--;
        if (ai->moveWithGravity(q, d, 1, 0)) {
            mStep = 0xC;
            break;
        }
        if (dist < 2.0f) {
            ai->facePoint(Vec(p->mPosition));
            mStep = 4;
            unk1C = 1;
            unk28.reset();
            return 0;
        }
        if (12.0f > dist) {
            SweepHit hit;
            if (sweepCritter(c, 0.1f, c->mPosition, fn_80006514_inline()->mPosition, &hit, 0x10) &&
                hit.mThing != fn_80006514_inline()) {
                mStep = 0xC;
                break;
            }
            mStep = 7;
        } else {
            if (dist > 20.0f) {
                mStep = 0;
            }
        }
        break;
    }
    case 4: {
        if (p->unk1B8) {
            mStep = 8;
        }
        SweepHit hit;
        Critter* me = mAI->mCritter;
        if (sweepCritter(me, 0.15f, me->mPosition, p->mPosition, &hit, 0x10) && hit.mThing != p) {
            mStep = 8;
        }
        c->playAnim(0x85, 4);
        mStep = 5;
    }
    case 5: {
        if (c->mWeaponTracker) {
            c->mWeaponTracker->fn_80086D70(-1, 0);
        }
        long long t = OSGetTime() - unk28.unk0;
        if (t % 30 < 5) {
            c->mWeaponTracker->forget(-1);
        }
        if (ai->fn_800063C4()) {
            mStep = 8;
        }
        return 3;
    }
    case 7:
        if (randomInt(5) == 1 || g_antsAttacking >= 3) {
            mStep = 3;
            c->playAnim(0x83, 4);
            return 3;
        }
        if (randomInt(9) == 1) {
            mStep = 2;
            return 3;
        }
        ai->fn_80049B38(7.0f, randomInt(1, 4), 25.0f, fn_80006514_inline(), 0);
        g_antsAttacking++;
        unk1C = 2;
        mStep = 9;
        return 0;
    case 3:
        if (ai->fn_800063C4()) {
            ai->shootAtPlayer(0x7D, 3);
            unk1C = 3;
            mStep = 9;
        }
        return 3;
    case 8:
        ai->playAnimAndWait(1);
        mStep = 10;
        return 3;
    case 9:
        c->playAnim(0x91, 4);
        if (unk1C == 2 && g_antsAttacking > 0) {
            g_antsAttacking--;
        }
        mStep = 10;
        return 3;
    case 10:
        if (ai->fn_800063C4()) {
            unk20 = 0xF0;
            if (unk1C == 2 && randomInt(5) == 1) {
                mStep = 0xC;
            } else {
                ai->wait((int)((randomInt(0, 2) * 0x3C) / 3.5f), 0);
                mStep = 2;
            }
            return 0;
        }
        return 3;
    case 12: {
        int i = 0;
        Vec pos(randomInt(-5, 5), randomInt(-5, 5), 0.0f);
        Vec mid = (fn_80006514_inline()->mPosition + c->mPosition) / 2.0f;
        pos = mid + pos;
        SweepHit out;
        SweepHit out2;
        while (sweepSphere(pos, 0.01f, fn_80006514_inline()->mPosition, &out) ||
               sweepSphere(pos, 0.01f, c->mPosition, &out2)) {
            if (i > 4) {
                c->playAnim(0x2A, 2);
                mStep = 2;
                unk20 = 0xF0;
                return 3;
            }
            i++;
            pos.set(randomInt(-5 - i, 5 + i), randomInt(-5 - i, 5 + i), 0.0f);
            mid = (fn_80006514_inline()->mPosition + c->mPosition) / 2.0f;
            pos = mid + pos;
        }
        c->playAnim(0x2A, 2);
        ai->runTo(c->mSpecies->mRunSpeed, 0.5f, pos, 1);
        mStep = 2;
        unk20 = 0xF0;
        return 0;
    }
    }
    return 3;
}

// The rokrakadon
class RokrakadonTask : public AITask {
public:
    // 0x8000DFB8: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int unk18;
    /* 0x1C */ Vec mFistPos;  // where its fist is
    /* 0x28 */ SweepHit unk28;
    /* 0x74 */ int unk74;
    /* 0x78 */ Path* mEyePoints;  // the points its eyes can come out at
    /* 0x7C */ int mEyePoint;  // the point it picked
    /* 0x80 */ float unk80;
};

// 0x8000B504
static void makeRokrakadon(CritterAI* ai, const char* arg)
{
    RokrakadonTask* task = new RokrakadonTask;
    task->unk80 = 0.0f;
    task->mStep = 0;
    task->mEyePoints = findPath(arg);
    task->mEyePoint = 0;
    ai->addTask(task);
}

int RokrakadonTask::step()
{
    // NON-MATCHING: the eyeball loop keeps the 1 in a saved register in the original, and case 3's
    // store is cross-jumped with another case's
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    c->unk1B8 = 1;
    switch (mStep) {
    case 0: {
        g_rokrakadon = (int)c;
        for (int i = 0; 3 > i;) {
            CritterDesc d;
            char name[20];
            d.mSpecies = loadSpecies("rokrakadon_eyeball");
            sprintf(name, "rokrakadon_eyeball %d", i);
            i++;
            d.mName = name;
            d.mOwner = c->mOwner.mList;
            d.mOwnerIndex = c->mOwnerIndex;
            d.unk38 = 0;
            d.mRotation = c->getRotation();
            Vec p = c->getCenter();
            p.mZ += 2.0f;
            d.mPosition = p;
            d.mCell = c->mZone;
            d.make(0)->unk1B8 = 1;
        }
        ai->playAnimAndWait(2);
        mStep++;
        return 0;
    }
    case 1:
        c->playAnim(2, 2);
        ai->wait(0x3C, 0);
        mStep++;
        return 0;
    case 2:
        if (randomInt(0, 10) != 5) {
            mStep = 3;
            return 3;
        }
        mStep = 1;
        c->playAnim(3, 4);
        ai->waitAnim();
        return 0;
    case 3:
        if (randomInt(0, 2) == -1 && g_batRobotsOut < 2) {
            mStep = 0x1E;
        } else if (randomInt(0, 3) != 5) {
            if (fn_80006514_inline4(c->mPosition, fn_80006514_inline()->mPosition) < 80.0f) {
                mStep = 0x28;
            } else {
                mStep = 0x32;
            }
        } else {
            mStep = 0x32;
        }
        return 3;
    case 0x1E:
        c->playAnim(0x86, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 0x1F:
        c->playAnim(0x92, 2);
        mStep++;
    case 0x20:
        ai->wait(10, 0);
        mStep++;
        return 0;
    case 0x21: {
        {
            CritterDesc d;
            d.mSpecies = loadSpecies("bat_robot_boss");
            d.mName = "bat_robot_emit";
            d.mOwner = c->mOwner.mList;
            d.mOwnerIndex = c->mOwnerIndex;
            d.unk38 = 0;
            d.mRotation = c->getRotation();
            d.mPosition = c->localToWorld(Vec(0.0f, -10.0f, 5.0f));
            d.mCell = c->mZone;
            d.make(0)->takeDamage(0);
            g_batRobotsOut++;
        }
        if (g_batRobotsOut < 6) {
            ai->wait(10, 0);
            mStep = 0x20;
            return 3;
        }
        mStep++;
    }
    case 0x22:
        ai->wait(0x78, 0);
        mStep++;
        return 0;
    case 0x23:
        c->playAnim(0x95, 4);
        ai->waitAnim();
        mStep = 1;
        return 0;
    case 0x28:
        c->playAnim(0x85, 4);
        mStep++;
        return 3;
    case 0x29: {
        if (c->mAnimPlayer->getTime() * 60.0f > 171.0f) {
            mFistPos = c->mPosition;
            mFistPos.mZ = c->mSpecies->mDefaultScale * c->mSpecies->mAnchorZ + mFistPos.mZ;
            CellId id = getThingCell(c);
            CellPosition at(mFistPos, id.mIndex);
            DamageZone::fn_8006F780("characters/rokrakadon/fx/fx_head_pound", &at, c, 1, g_identity, 30.0f, 0.6f, 1.0f, 1.0f)->fn_8006EC50();
            ai->waitAnim();
            mStep++;
            return 0;
        }
        return 3;
    }
    case 0x2A:
        c->playAnim(0x91, 4);
        ai->wait(0xF, 0);
        mStep++;
        return 0;
    case 0x2B:
        if (0x70 < c->mAnim) {
            if (c->mAnim < 0x74) {
                mStep = 0x2C;
                goto counted;
            }
        }
        mStep = 0x2A;
    counted:
        if (++lbl_803BE30C > 0x14) {
            mStep = 0x2C;
            lbl_803BE30C = 0;
        }
        return 3;
    case 0x2C:
        c->playAnim(0x94, 4);
        ai->waitAnim();
        mStep = 1;
        return 0;
    case 0x32:
        c->playAnim(0x99, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 0x33: {
        mEyePoint = 1;
        float best = 100.0f;
        for (int i = 1; i < mEyePoints->getPointCount(); i++) {
            if ((g_rokrakadonEyesOut & 1) && ((unsigned long)(i - 1) <= 1 || i == 10)) {
                continue;
            }
            if ((g_rokrakadonEyesOut & 2) && ((unsigned long)(i - 3) <= 2 || i == 9)) {
                continue;
            }
            if ((g_rokrakadonEyesOut & 4) && (unsigned long)(i - 6) <= 2) {
                continue;
            }
            float d = fn_vecops_inline3(mEyePoints->fn_8009F438(i).mPosition, fn_80006514_inline()->mPosition);
            if (d < 2.0f) {
                mEyePoint = i;
                break;
            }
            if (d < best) {
                mEyePoint = i;
                best = d;
            }
        }
        c->playAnim(mEyePoint + 0x86, 4);
        mStep++;
    }
    case 0x34: {
        AnimPlayer* a = c->mAnimPlayer;
        int x = mAI->mCritter->mResource;
        mFistPos = c->localToWorld(a->fn_800F0F28(a->getTime(), "m_fist", x));
        if (mFistPos.mZ - c->mPosition.mZ < 2.0f) {
            mStep++;
            mFistPos.mZ = c->mPosition.mZ - 5.0f;
        } else {
            return 3;
        }
    }
    case 0x35: {
        if (randomInt(0, 3) < 2) {
            mStep = 0x37;
        } else {
            mStep++;
        }
        CellId id = getThingCell(c);
        CellPosition at(mFistPos, id.mIndex);
        DamageZone::fn_8006F780("characters/rokrakadon/fx/fx_eye_pound", &at, c, 0, g_identity, 30.0f, 0.6f, 1.0f, 1.0f)->fn_8006EC50();
        ai->waitAnim();
        return 3;
    }
    case 0x36:
        c->playAnim(0x93, 2);
        ai->wait(randomInt(0xF, 0x1E), 0);
        mStep = 0x33;
        return 0;
    case 0x37:
        c->playAnim(0x96, 4);
        ai->waitAnim();
        mStep = 1;
        return 0;
    default:
        return 3;
    }
    mStep++;
    return 0;
}

// 0x8000BF60
// The rokrakadon's messages
static void rokrakadonOuchMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    if (msg[0] == 3) {
        const Vec& to = critter->mPosition;
        const Vec& pos = *(const Vec*)(msg + 2);
        if (5.0f < fn_vecops_inline3(pos, to)) {
            critter->setKnockback(0.0f);
            critter->setLastHit(&pos, 0);
            critter->mHonor = msg[6];
            makeRokrakadonOuch(ai, 0);
        }
    }
}

// The rokrakadon, hit
class RokrakadonHitTask : public AITask {
public:
    // 0x8000DFE8: the implicit destructor
    virtual int step();
    /* 0x14 */ int mStep;
};

// 0x8000C060
int RokrakadonHitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0: {
        if (!critter->mHealth && !(critter->mFlags & 0x1000000)) {
            lbl_803BE304 = 0;
            critter->fn_v22(0);
        }
        float dx = critter->mPosition.mX - fn_80006514_inline()->mPosition.mX;
        if (dx < -5.0f) {
            if (critter->mHonor < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                critter->playAnim(0x74, 4);
            } else {
                lbl_803BE304 = 0;
                critter->playAnim(0x71, 4);
            }
        } else if (dx > 5.0f) {
            if (critter->mHonor < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                critter->playAnim(0x76, 4);
            } else {
                lbl_803BE304 = 0;
                critter->playAnim(0x73, 4);
            }
        } else {
            if (critter->mHonor < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                critter->playAnim(0x75, 4);
            } else {
                lbl_803BE304 = 0;
                critter->playAnim(0x72, 4);
            }
        }
        ai->waitAnim();
        mStep++;
        return 3;
    }
    case 1:
        critter->playAnim(0x91, 2);
        break;
    }
    return 1;
}

static inline void fn_8000C228_inline(Critter* c, Critter* to)  // passes the hit on
{
    to->handleMessage(tempPtr(HitMessage(c, c->getCenter(), 0.0f, (int)c->mHonor, -1, 0)));
}

// A rokrakadon eyeball, hit: the next one comes out, the last one hurts the rokrakadon
class EyeballHitTask : public AITask {
public:
    // 0x8000E124: the implicit destructor
    virtual int step();
    /* 0x14 */ int mStep;
};

int EyeballHitTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 117 of 276 instructions
    // differ (ours has 5 fewer), starting before the call to strcmp.
    Critter* c = mAI->mCritter;
    Critter* r = (Critter*)g_rokrakadon;
    if (!c->mHealth && !(c->mFlags & 0x1000000)) {
        char name[0x40];
        const char* id = (const char*)c->mSpecies;
        if (strcmp(id, "rokrakadon_eyeball") == 0) {
            sprintf(name, "rokrakadon_eyeball_2");
        } else if (strcmp(id, "rokrakadon_eyeball_2") == 0) {
            sprintf(name, "rokrakadon_eyeball_3");
        } else if (r) {
            r->takeDamage(1);
            Vec l = r->worldToLocal(c->mPosition);
            if (l.mX < -3.0f) {
                r->mAnimPlayer->hideJoint("L_eye_1", 1);
                g_rokrakadonEyesOut |= 1;
            } else if (l.mX <= 3.0f) {
                r->mAnimPlayer->hideJoint("C_eye_1", 1);
                g_rokrakadonEyesOut |= 2;
            } else {
                r->mAnimPlayer->hideJoint("R_eye_1", 1);
                g_rokrakadonEyesOut |= 4;
            }
            fn_8000C228_inline(c, r);
            c->fn_v22(1);
            return 1;
        }
        c->fn_v22(1);
        CritterDesc d;
        d.mSpecies = loadSpecies(name);
        Vec l = r->worldToLocal(c->mPosition);
        if (l.mX < -3.0f) {
            d.mName = "rokrakadon_eyeball 0";
        } else if (l.mX > 3.0f) {
            d.mName = "rokrakadon_eyeball 2";
        } else {
            d.mName = "rokrakadon_eyeball 1";
        }
        d.mOwner = c->mOwner.mList;
        d.mOwnerIndex = c->mOwnerIndex;
        d.unk38 = 0;
        d.mRotation = c->getRotation();
        Vec p = c->getCenter();
        p.mZ += 2.0f;
        d.mPosition = p;
        d.mCell = c->mZone;
        d.make(0)->unk1B8 = 1;
    }
    if (r) {
        fn_8000C228_inline(c, r);
    }
    c->unk1B8 = 1;
    return 1;
}

// A rokrakadon eyeball, at its eyelid
class EyeballTask : public AITask {
public:
    // 0x8000E1B4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mEye;  // which eye
};

int EyeballTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 83 of 118 instructions differ (ours has 4 more), starting before the call to
    // PSMTX44Concat.
    Critter* c = mAI->mCritter;
    Critter* r = (Critter*)g_rokrakadon;
    if (!r) {
        return 3;
    }
    if (r->mAnim == 0x91) {
        c->mSpecies->mBaseCollisionRadius = 1.0f;
    } else {
        c->mSpecies->mBaseCollisionRadius = 0.0f;
    }
    int bone = 0;
    if (mEye == 0) {
        bone = r->findBone("L_upper_eyelid");
    } else if (mEye != 1) {
        if (mEye == 2) {
        bone = r->findBone("R_upper_eyelid");
    }
    } else {
        bone = r->findBone("Cntr_upper_eyelid");
    }
    Mat m;
    BoneInfo b;
    r->getBone(bone, &b);
    r->getMatrix(m);
    PSMTX44Concat(b.mMatrix.mValues, m.mValues, m.mValues);
    Vec p;
    transformPoint(m, Vec(0.0f, 0.0f, 0.0f), p);
    Vec pos = p;
    c->fn_8006B21C(0.0f, pos, 0, pos, c->getRotation());
    if (r->mAnim == 0x91) {
        c->unk1B8 = 0;
    }
    return 3;
}

static void startBatRobotBossBreakup(CritterAI* ai);

// The bat robot boss, hit
class BatRobotBossHitTask : public AITask {
public:
    // 0x8000E2F4: the implicit destructor
    virtual int step();
    /* 0x14 */ int mStep;
};

int BatRobotBossHitTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 74 of 216 instructions differ
    // (ours has 1 fewer), starting before the call to startBatRobotBossBreakup.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (mStep) {
    case 0:
        if (!c->mHealth && !(c->mFlags & 0x1000000)) {
            startBatRobotBossBreakup(ai);
            EffectHandle fx;
            fn_80006514_inline2(fx, c, "characters/%s/fx/fx_explode");
            g_batRobotsOut--;
            return 1;
        } else {
            c->playAnim(0x71, 4);
            mStep++;
        }
    case 1:
        mStep = 2;
    case 2:
        ai->waitAnim();
        mStep++;
        return 0;
    case 3:
        c->unk1B8 = 0;
        return 1;
    }
    return 1;
}

// The bat robot boss breaking up
class BatRobotBossBreakupTask : public AITask {
public:
    // 0x8000E384: the implicit destructor
    virtual int step();

    /* 0x014 */ int mStep;
    /* 0x018 */ Mat unk18[4];  // an array of four (an empty counted loop in the constructor)
    /* 0x118 */ char unk118[0x138];
    /* 0x250 */ int mFramesLeft;
    /* 0x254 */ EffectHandle unk254;
    /* 0x260 */ float unk260;
    /* 0x264 */ int unk264;
};

// 0x8000CBA0
static void startBatRobotBossBreakup(CritterAI* ai)
{
    BatRobotBossBreakupTask* task = new BatRobotBossBreakupTask;
    task->unk260 = ai->mCritter->mOpacity / 60.0f * 0.75f;
    task->unk264 = 0;
    task->mFramesLeft = 1;
    ai->addTask(task);
}

int BatRobotBossBreakupTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 96 of 190 instructions differ
    // (ours has 2 fewer), starting before the call to sprintf.
    Critter* c = mAI->mCritter;
    if (0 == unk264) {
        fn_80006514_inline2(unk254, c, "characters/%s/fx/fx_break");
        c->setGun(0, 0);
        unk264++;
    }
    if (--mFramesLeft < 1) {
        c->fn_v22(1);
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
    const char* fn_8000CF3C_inline_rel() const { return (const char*)this + unk0; }
    const char* fn_8000CF3C_inline() const
    {
        return unk0 == 1 ? 0 : fn_8000CF3C_inline_rel();
    }
    RezPtr& operator=(const RezPtr& o)
    {
        const char* p = o.fn_8000CF3C_inline();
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

// The rez/derez effect's settings
struct RezSettings {
    void fn_8000CF3C();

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

void RezSettings::fn_8000CF3C()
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

// The behaviours' registrations (the factories and handlers are below)
void fn_8000D624(CritterAI* ai, const char* arg);
static void makeBatRobotShoot(CritterAI* ai, const char* arg);
static void makeBatRobot(CritterAI* ai, const char* arg);
static void makeBatRobotHoverShoot(CritterAI* ai, const char* arg);
static void makeBatRobotEmit(CritterAI* ai, const char* arg);
static void makeZombieShamble(CritterAI* ai, const char* arg);
static void makeShadeLt(CritterAI* ai, const char* arg);
static void makeAnt(CritterAI* ai, const char* arg);
static void rokrakadonEyeballOuchMessage(CritterAI* ai, const int* msg);
static void makeRokrakadonEyeball(CritterAI* ai, const char* arg);
static void batRobotBossOuchMessage(CritterAI* ai, const int* msg);

JACK_BEHAVIOUR("zombie_1", makeZombieShamble);
JACK_BEHAVIOUR("zombie_2", makeZombieShamble);
JACK_BEHAVIOUR("zombie_new_2", makeZombieShamble);
JACK_BEHAVIOUR("zombie_3", makeZombieShamble);
JACK_BEHAVIOUR("zombie_lt", makeZombieShamble);
JACK_BEHAVIOUR("zombie_message", zombieMessage);
JACK_BEHAVIOUR("shade_lt", makeShadeLt);
JACK_BEHAVIOUR("shade", makeShade);
JACK_BEHAVIOUR("ant", makeAnt);
JACK_BEHAVIOUR("bat_robot", makeBatRobot);
JACK_BEHAVIOUR("bat_robot_shoot", makeBatRobotShoot);
JACK_BEHAVIOUR("bat_robot_hover", makeBatRobot);
JACK_BEHAVIOUR("bat_robot_hover_shoot", makeBatRobotHoverShoot);
JACK_BEHAVIOUR("bat_robot_emit", makeBatRobotEmit);
JACK_BEHAVIOUR("bat_robot_boss_ouch", makeBatRobotBossOuch);
JACK_BEHAVIOUR("bat_robot_boss_ouch_message", batRobotBossOuchMessage);
JACK_BEHAVIOUR("rokrakadon", makeRokrakadon);
JACK_BEHAVIOUR("rokrakadon_ouch", makeRokrakadonOuch);
JACK_BEHAVIOUR("rokrakadon_ouch_message", rokrakadonOuchMessage);
JACK_BEHAVIOUR("rokrakadon_eyeball", makeRokrakadonEyeball);
JACK_BEHAVIOUR("rokrakadon_eyeball_ouch", makeRokrakadonEyeballOuch);
JACK_BEHAVIOUR("rokrakadon_eyeball_ouch_message", rokrakadonEyeballOuchMessage);

Stopwatch g_antAttackTime;  // when an ant last attacked


// 0x8000D624
void fn_8000D624(CritterAI* ai, const char* arg)
{
    Class_80006514* const class_80006514 = new Class_80006514;
    class_80006514->mStep = 0;
    if (strlen(arg) != 0) {
        class_80006514->unk18 = atof(arg);
    } else {
        class_80006514->unk18 = 16.0f;
    }
    ai->addTask(class_80006514);
}

// 0x8000D6EC
static void makeBatRobotShoot(CritterAI* ai, const char* arg)
{
    BatRobotShootTask* const task = new BatRobotShootTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000D7CC
static void makeBatRobot(CritterAI* ai, const char* arg)
{
    BatRobotHoverTask* const task = new BatRobotHoverTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 30.0f;
    }
    ai->addTask(task);
}

// 0x8000D894
static void makeBatRobotHoverShoot(CritterAI* ai, const char* arg)
{
    BatRobotHoverShootTask* const task = new BatRobotHoverShootTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000D954
static void makeBatRobotEmit(CritterAI* ai, const char* arg)
{
    BatRobotEmitTask* const task = new BatRobotEmitTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000DA14
void fn_8000DA14(CritterAI* ai)
{
    Class_80007EC0* class_80007EC0 = new Class_80007EC0;
    class_80007EC0->mStep = 0;
    class_80007EC0->mHighestPoint = ai->mCritter->mPosition.mZ;
    ai->addTask(class_80007EC0);
}

// 0x8000DAB0
int ZombieShambleTask::onEvent(int msg)
{
    mStep = 0;
    return 1;
}

// 0x8000DAC0
static void makeZombieShamble(CritterAI* ai, const char* arg)
{
    ZombieShambleTask* const task = new ZombieShambleTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg);
    } else {
        task->unk18 = 25.0f;
    }
    task->mAngle = randomInt(0x168);
    ai->addTask(task);
}

// 0x8000DC50
void fn_8000DC50(CritterAI* ai)
{
    Class_800093D0* class_800093D0 = new Class_800093D0;
    class_800093D0->mStep = 0;
    class_800093D0->mFramesLeft = 0x78;
    ai->addTask(class_800093D0);
}

// 0x8000DCB8
ShadeTask::~ShadeTask()
{
    if (mScream) {
        mScream->stop();
        mScream->releaseWhenDone();
    }
}

// 0x8000DD78
static void makeShadeLt(CritterAI* ai, const char* arg)
{
    ShadeLtTask* task = new ShadeLtTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg) + randomInt(0, 2);
    } else {
        task->unk18 = randomInt(7, 10);
    }
    ai->addTask(task);
}

// 0x8000DEA0
static void makeAnt(CritterAI* ai, const char* arg)
{
    AntTask* task = new AntTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->unk18 = atof(arg) + randomInt(0, 2);
    } else {
        task->unk18 = randomInt(0x14, 0x19);
    }
    task->unk1C = 3;
    g_antAttackTime.reset();
    ai->addTask(task);
}

// 0x8000E018
void makeRokrakadonOuch(CritterAI* ai, const char* arg)
{
    RokrakadonHitTask* task = new RokrakadonHitTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8000E078
static void rokrakadonEyeballOuchMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && !critter->unk1B8) {
        critter->takeDamage(msg[6]);
        critter->setKnockback(0.0f);
        critter->setLastHit((const Vec*)(msg + 2), 0);
        critter->mHonor = msg[6];
        makeRokrakadonEyeballOuch(ai, 0);
    }
}

// 0x8000E154
void makeRokrakadonEyeballOuch(CritterAI* ai, const char* arg)
{
    EyeballHitTask* task = new EyeballHitTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8000E1E4
static void makeRokrakadonEyeball(CritterAI* ai, const char* arg)
{
    EyeballTask* task = new EyeballTask;
    task->mStep = 0;
    if (arg) {
        task->mEye = atoi(arg);
    }
    ai->addTask(task);
}

// 0x8000E25C
static void batRobotBossOuchMessage(CritterAI* ai, const int* msg)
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
        makeBatRobotBossOuch(ai, 0);
    }
}

// 0x8000E324
void makeBatRobotBossOuch(CritterAI* ai, const char* arg)
{
    BatRobotBossHitTask* task = new BatRobotBossHitTask;
    task->mStep = 0;
    ai->addTask(task);
}

// 0x8000E418 (the first copy)
void* findNodeResource(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), files);
}

// 0x8000E4A4 (the first copy)
void* findSoundResource(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), files);
}

#include "elem/unk_static88.h"
