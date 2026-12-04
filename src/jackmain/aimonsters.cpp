#line 2 "c:/ad/jack/src/jackmain/aimonsters.cpp"
// The file name is made up (the original's isn't known).
// The enemies' behaviours (zombies, the shade, ants, the bat robots, the rokrakadon and its
// eyeballs): behaviour tasks of the AI controller, which run a step machine each frame, the
// factories that make them from the level's behaviour names and the message handlers. The names are
// made up.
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
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
int randomInt(int lo, int hi);    // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
float randomFloat(float lo, float hi);
float angleBetween(const Quat& a, const Quat& b);
CellId getThingCell(Thing* o);   // its cell
int getSpeciesDamage(Species* species);       // its damage (jackmain/species.cpp)
void* findNodeResource(const char* name, ResourceSet* set);  // a 'node' resource
void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
void startHoverWander(CritterAI* ai);
void startRunInAttack(CritterAI* ai, int anim, int attackAnim);
void startBlockAWhile(CritterAI* ai);
void makeRokrakadonOuch(CritterAI* ai, const char* arg);
void makeRokrakadonEyeballOuch(CritterAI* ai, const char* arg);
void makeBatRobotBossOuch(CritterAI* ai, const char* arg);

extern Vec4 g_whiteF;
extern Vec4 g_blackF;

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
    HitMessage(Critter* from, const Vec& point, float knockback, int damage, int damageType, const char* weapon) : mType(3), mFrom(from), mPoint(point), mKnockback(knockback), mDamage(damage), mDamageType(damageType), mWeapon(weapon)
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

int g_rokrakadon = 0;
int g_antsAttacking = 0;
int g_batRobotsOut = 0;
int lbl_803BE304 = 0;
int g_rokrakadonEyesOut = 0;  // the rokrakadon's eyes that are out
int lbl_803BE30C = 0;
extern Stopwatch g_antAttackTime;

static inline float squaredDistance(const Vec& from, const Vec& to)  // squared distance
{
    return (from.mX - to.mX) * (from.mX - to.mX) + (from.mY - to.mY) * (from.mY - to.mY) +
           (from.mZ - to.mZ) * (from.mZ - to.mZ);
}

static inline Critter* getPlayer()  // the player
{
    return (Critter*)g_sim->playerCritter;
}

// Plays the character's explosion (or break) effect where it is and hides it
static inline void playExplosionEffect(EffectHandle& effect, Critter* critter, const char* fmt)
{
    Vec pos = critter->mPosition;
    char name[256];
    sprintf(name, fmt, critter->mSpecies->mName);
    Mat matrix;
    if (findNodeResource(name, 0)) {
        pos.mZ -= critter->getRadius() * critter->mSpecies->mCollisionAspectRatio;
        critter->getRotation().toTransform(pos, matrix);
        CellList cells(getThingCell(critter));
        effect.startNamedSim(name, &cells, 0, 0, &matrix, -1);
    } else {
        critter->getRotation().toTransform(pos, matrix);
        CellList cells(getThingCell(critter));
        effect.startNamedSim("fx/fx_explode1", &cells, 0, 0, &matrix, -1);
    }
}

// Waits for the player to come near, rises, flies up to the player's height, charges, and
// explodes when it runs into something (nothing registers its factory by name)
class AmbushTask : public AITask {
public:
    // 0x8000D5D4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mRadius;
    /* 0x1C */ Vec mDir;
    /* 0x28 */ Vec mLastPos;
    /* 0x34 */ EffectHandle mEffect;
};

// 0x80006514
int AmbushTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x60 bytes smaller; 81 of 643 instructions
    // differ, starting before the call to Critter::playAnim.
    CritterAI* const ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        critter->playAnim(2, 2);
        mStep++;
        return 0;
    case 1:
        ai->waitPlayerAway(mRadius);
        mStep++;
        return 0;
    case 2:
        critter->playAnim(3, 2);
        mStep++;
        return 0;
    case 3:
        ai->waitPlayerAway(mRadius - 2.0f);
        mStep++;
        return 0;
    case 4:
        ai->mFloating = 1;
        ai->facePlayerAhead(0.0f, 0.0f, 0);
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
        Vec below = critter->localToWorld(Vec(0.0f, 0.0f, critter->mScale * -2.0f));
        critter->moveTo(0.0f, below, critter->getRotation());
        critter->playAnim(0xA1, 3);
        mStep++;
    }
    case 8: {
        float playerZ = getPlayer()->mPosition.mZ;
        float critterZ = critter->mPosition.mZ;
        float height = playerZ - critterZ + randomInt(0, 10) / 10.0f;
        Vec below = critter->localToWorld(Vec(0.0f, 0.0f, height));
        ai->flyTo(5.0f, 1.0f, below, 0);
        mStep++;
        return 0;
    }
    case 9:
        ai->wait(randomInt(0x3C, 0x78), 0);
        mStep++;
        return 0;
    case 10:
        critter->playAnim(0xA3, 4);
        mStep++;
    case 11:
        ai->waitAnim();
        mStep++;
        return 0;
    case 12: {
        ai->dropOthers();
        critter->playAnim(0x2A, 2);
        mDir = getPlayer()->mPosition - critter->mPosition;
        scaleToLength(mDir, 2000.0f);
        Vec to = critter->mPosition + mDir;
        ai->walkTo(critter->mSpecies->mRunSpeed, 1.0f, to, 0);
        mStep++;
        return 2;
    }
    case 13: {
        mDir.mZ = 0.0f;
        scaleToLength(mDir, 0.5f);
        SweepHit hit;
        Vec to = critter->mPosition + mDir;
        if (sweepCritter(critter, critter->getRadius(), critter->mPosition, to, &hit, 0x10) == 0) {
            if (distanceBetween(mLastPos, critter->mPosition) >= (critter->mSpecies->mWalkSpeed / 120.0f)) {
                mLastPos = critter->mPosition;
                return 3;
            }
        }
        mStep++;
        return 3;
    }
    case 14:
        ai->dropOthers();
        playExplosionEffect(mEffect, critter, "characters/%s/fx/fx_explode");
        critter->setGun(0, 0);
        mStep++;
    case 15: {  // hits the player if it is close, then (case 16) removes the character
        Critter* below = getPlayer();
        float dist = distanceBetween(critter->mPosition, below->mPosition);
        if (dist < 4.0f && 99 != below->mAnim && 0x57 != below->mAnim && !below->mInvulnerable) {
            below->handleMessage(tempPtr(HitMessage(critter, critter->mPosition, 0.4f, getSpeciesDamage(mAI->mCritter->mSpecies), 0x40, 0)));
            mStep++;
            return 3;
        }
    }
    case 16:
        critter->despawn(1);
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
    /* 0x18 */ float mRadius;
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
        ai->waitPlayerAway(mRadius);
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
        ai->mFloating = 1;
        ai->facePlayerAhead(0.0f, 0.0f, 0);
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
        critter->moveTo(0.0f, pos, critter->getRotation());
        critter->playAnim(0xA1, 3);
        mStep++;
    }
    case 8: {
        float playerZ = getPlayer()->mPosition.mZ;
        float critterZ = critter->mPosition.mZ;
        float height = playerZ - critterZ + randomInt(0, 10) / 10.0f;
        Vec pos = critter->localToWorld(Vec(0.0f, 0.0f, height));
        ai->flyTo(5.0f, 1.0f, pos, 0);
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
        startHoverWander(ai);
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
    /* 0x18 */ float mRadius;
    /* 0x1C */ Vec mDir;
    /* 0x28 */ int mFrames;
    /* 0x2C */ EffectHandle mEffect;
};

// 0x80007258
int BatRobotHoverTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x60 bytes smaller; 87 of 538 instructions differ
    // (ours has 2 fewer), starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* const critter = ai->mCritter;
    switch (mStep) {
    case 0:
        mFrames = 0;
        ai->mFloating = 1;
        critter->playAnim(0xA1, 2);
        startHoverWander(ai);
        mStep++;
        return 2;
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2:
        ai->waitPlayerAway(mRadius);
        mStep++;
        return 0;
    case 3:
        mDir = getPlayer()->mPosition - critter->mPosition;
        mStep++;
    case 4: {
        ai->dropOthers();
        Vec dir = mDir;
        scaleToLength(dir, 10.0f);
        Vec local = critter->worldToLocal(dir);
        local.mX += randomInt(-1000, 1001) / 900.0f;
        local.mZ += randomInt(-1000, 1001) / 900.0f;
        dir = critter->localToWorld(local);
        Vec to = critter->mPosition + dir;
        ai->walkTo(critter->mSpecies->mRunSpeed, 1.0f, to, 0);
        mStep++;
        return 2;
    }
    case 5: {
        if (300 < ++mFrames) {
            mStep++;
            return 3;
        }
        Vec dir(mDir.mX, mDir.mY, 0.0f);
        scaleToLength(dir, 0.5f);
        SweepHit hit;
        Vec to = critter->mPosition + dir;
        if (!sweepCritter(critter, critter->getRadius(), critter->mPosition, to, &hit, 0x10)) {
            mStep = 4;
            return 3;
        }
        mStep++;
        return 3;
    }
    case 6:
        ai->dropOthers();
        playExplosionEffect(mEffect, critter, "characters/%s/fx/fx_break");
        critter->setGun(0, 0);
        mStep++;
    case 7: {  // hits the player if it is close, then (case 8) removes the character
        Critter* player = getPlayer();
        float dir = distanceBetween(critter->mPosition, player->mPosition);
        if (dir < 5.0f && 99 != player->mAnim && 0x57 != player->mAnim && !player->mInvulnerable) {
            player->handleMessage(tempPtr(HitMessage(critter, critter->mPosition, 0.4f, getSpeciesDamage(mAI->mCritter->mSpecies), 0x40, 0)));
            mStep++;
            return 3;
        }
    }
    case 8:
        critter->despawn(1);
        return 1;
    }
    return 3;
}

class BatRobotHoverShootTask : public AITask {
public:
    // 0x8000D864: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mRadius;
};

// 0x80007AC0
int BatRobotHoverShootTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->mFloating = 1;
        critter->playAnim(0xA1, 2);
        mStep++;
        return 3;
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2:
        ai->startShootNowAndThen(30.0f, 0xA1);
        mStep++;
        return 2;
    case 3:
        startHoverWander(ai);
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
    /* 0x18 */ float mRadius;
};

// 0x80007B94
int BatRobotEmitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->mFloating = 1;
        critter->playAnim(0xA1, 2);
        mStep++;
        return 0;
    case 1: {
        Vec emitPos = critter->localToWorld(Vec((float)(randomInt(-5, 5)), (float)(20.0f / critter->mSpecies->mDefaultScale + randomInt(0, 5) / critter->mSpecies->mDefaultScale), randomInt(-3, 3)));
        ai->flyTo(15.0f, 1.0f, emitPos, 0);
        mStep++;
        return 3;
    }
    case 2:
        ai->wait(0xF, 0);
        mStep++;
        return 0;
    case 3: {
        SweepHit hit;
        Vec to = critter->mPosition + Vec(0.0f, 0.0f, -100.0f);
        sweepCritter(critter, 0.3f, critter->mPosition, to, &hit, 0x10);
        hit.mPoint.mZ += randomInt(0, 0x14) / 10.0f;
        ai->flyTo(3.0f, 0.3f, hit.mPoint, 0);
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
        startHoverWander(ai);
        mStep++;
        return 2;
    }
    return 3;
}

// Hovers about at random, never above where it started
class HoverWanderTask : public AITask {
public:
    // 0x8000D9E4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mRadius;
    /* 0x1C */ Vec mDir;
    /* 0x28 */ Vec mPos;  // where it is
    /* 0x34 */ float mHighestPoint;
};

// 0x80007EC0
int HoverWanderTask::step()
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
        scaleToLength(delta, 0.25f);
        Vec to = mPos + delta;
        ai->walkTo(critter->mSpecies->mWalkSpeed, 1.0f, to, 1);
        mStep++;
        return 0;
    }
    case 4:
        scaleToLength(mDir, 2.0f);
        ai->walkTo(2.0f, 1.0f, mPos + mDir, 0);
        mStep = 0;
        return 0;
    case 5: {
        Vec delta = -mDir;
        scaleToLength(delta, 0.25f);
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
static inline Vec bonePos(Critter* critter, int bone)
{
    const WeaponBone& weaponBone = critter->mWeaponTracker->getWeaponBone(bone);
    return weaponBone.getPosition();
}

// 0x800083AC
static void monsterWeaponHit(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = bonePos(critter, arg);
    Critter* critter3 = getPlayer();
    hit->mThing->asCritter();
    Critter* critter2 = (Critter*)hit->mThing->asCritter();
    if (critter2 == critter3) {
        if (critter2->isBlocking()) {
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
    virtual int onEvent(const char* msg);

    /* 0x14 */ int mStep;
    /* 0x18 */ float mRadius;
    /* 0x1C */ float mAngle;
};

// 0x800084EC
int ZombieShambleTask::step()
{
    // NON-MATCHING: 172 of 702 instructions differ, starting before the call to strlen.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (!critter->mWeaponTracker) {
        WeaponTracker* made = new WeaponTracker(ai->mCritter, monsterWeaponHit);
        made->mBoneNames[9] = "m_Swordtip";
        made->mBoneNames[3] = "m_hand_r";
    }
    switch (mStep) {
    case 0:
        ai->dropOthers();
        ai->playAnimAndWait(2);
        mStep = 1;
        return 3;
    case 1:
        ai->waitPlayerAway(mRadius);
        mStep = 3;
        return 0;
    case 2: {
        Vec dir(cosf(mAngle * 0.017453292f), sinf(mAngle * 0.017453292f), 0.0f);
        scaleToLength(dir, 5.0f);
        Vec mid = (player->mPosition + critter->mPosition) / 2.0f;
        dir = mid + dir;
        critter->playAnim(0x28, 2);
        ai->runTo(critter->mSpecies->mRunSpeed, 1.0f / 2.0f, dir, 1);
        mStep = 3;
        return 0;
    }
    case 3: {
        Vec dir = player->mPosition - critter->mPosition;
        float dist = fastSqrt(dir.lengthSquared());
        if (5.0f > dist) {
            critter->playAnim(0x28, 2);
            scaleToLength(dir, mAI->mCritter->mSpecies->mWalkSpeed);
            critter->mAnimPlayer->setSpeed(critter->mSpecies->mWalkAnimSpeed);
            SweepHit hit;
            if (sweepCritter(critter, 0.1f, critter->mPosition, player->mPosition, &hit, 0x10) && hit.mThing != player) {
                mStep = 2;
            }
        } else {
            critter->playAnim(0x2A, 2);
            scaleToLength(dir, mAI->mCritter->mSpecies->mRunSpeed);
            critter->mAnimPlayer->setSpeed(critter->mSpecies->mRunAnimSpeed);
        }
        int done;
        const Quat& rot = mAI->turnAtSpeed(critter->getRotation(), dir, &done);
        dir = critter->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - critter->mPosition;
        scaleToLength(dir, critter->mSpecies->mRunSpeed);
        ai->CritterController::mVelocity = dir;
        ai->moveWithGravity(rot, dir, 1, 0);
        if (!(3.0f <= dist)) {
            critter->mWeaponTracker->forget(-1);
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
        critter->playAnim(1, 4);
        ai->wait(randomInt(0x32, 100), 0);
        mStep = 3;
        return 0;
    default:
        return 3;
    }
    mStep = 3;
    return 0;
}

// Runs at the player and attacks, or blocks when the player faces it
class RunInAttackTask : public AITask {
public:
    // 0x8000DB7C: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int unk18;
    /* 0x1C */ int mAnim;
    /* 0x20 */ int mAttackAnim;
};

// 0x80008FE4
int RunInAttackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    float reach = critter->mSpecies->mAttackRadius;
    int wait;
    switch (mStep) {
    case 0:
        ai->startRunAtPlayer(2.0f, mAnim, 1);
        mStep++;
        return 2;
    case 1:
        ai->waitPlayerAway(reach + 2.0f);
        mStep++;
        return 0;
    case 2:
        if (fabsf(angleBetween(critter->getRotation(), getPlayer()->getRotation())) < 1.6) {
            ai->dropOthers();
            startBlockAWhile(ai);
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
        Vec delta = getPlayer()->mPosition - critter->mPosition;
        scaleToLength(delta, 1.3f);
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
        startBlockAWhile(ai);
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
        startBlockAWhile(ai);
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
        if (distanceBetween(critter->mPosition, getPlayer()->mPosition) <= reach) {
            mStep = 2;
        } else {
            mStep = 0;
        }
        return 3;
    }
    return 3;
}

// 0x8000DBAC
void startRunInAttack(CritterAI* ai, int anim, int attackAnim)
{
    RunInAttackTask* task = new RunInAttackTask;
    task->mAnim = anim;
    task->mAttackAnim = attackAnim;
    task->mStep = 0;
    task->unk18 = 0;
    ai->addTask(task);
}

// Blocks (invulnerable) for one to three seconds
class BlockAWhileTask : public AITask {
public:
    // 0x8000DC20: the implicit destructor
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mFramesLeft;
};

// 0x800093D0
int BlockAWhileTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        if (critter->isBlocking()) {
            if ((unsigned long)(critter->mAnim - 0x85) > 2) {
                ai->dropOthers();
                critter->mInvulnerable = 1;
                mFramesLeft = randomInt(0x3C, 0xB4);
                mStep++;
            } else {
                critter->mInvulnerable = 0;
                return 3;
            }
        } else {
            critter->mInvulnerable = 0;
            return 3;
        }
    case 1:
        ai->facePlayerAhead(0.0f, 0.0f, 0);
        mStep++;
        return 2;
    case 2:
        ai->playAnimAndWait(ai->pickAnimVariant(0x52, 1));
        mStep++;
        return 3;
    case 3:
        if (critter->mAnim == 0xAC) {
            mStep = 2;
        }
        if (distanceBetween(critter->mPosition, getPlayer()->mPosition) > critter->mSpecies->mAttackRadius + 2.0f) {
            critter->setBlocking(0);
        }
        if (--mFramesLeft < 0) {
            critter->setBlocking(0);
        }
        if (!critter->isBlocking()) {
            critter->mInvulnerable = 0;
            startRunInAttack(ai, 0x2A, 0x86);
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
    const HitMessage* hit = (const HitMessage*)msg;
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
    case 3:
        if (!critter->isBlocking() || hit->mDamageType == 2) {
            if (!critter->mInvulnerable) {
                critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
                if (!critter->mHealth && !(critter->mFlags & 0x1000000)) {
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

// The shade
class ShadeTask : public AITask {
public:
    virtual ~ShadeTask();
    virtual int step();

    /* 0x14 */ int mStep;
    /* 0x18 */ float mRadius;
    /* 0x1C */ Sound* mScream;
    /* 0x20 */ void* mScreamData;
};

// 0x800097A0
// Makes the shade's behaviour, with a scream for the shade itself
static void makeShade(CritterAI* ai, const char* arg)
{
    ShadeTask* task = new ShadeTask;
    task->mStep = 0;
    task->mScream = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 7.0f;
    }
    if (strcmp((const char*)ai->mCritter->mSpecies, "shade") == 0) {
        std::string name;
        if (randomInt(3) == 1) {
            name = "characters/shade/sounds/scream";
        } else {
            name = "characters/shade/sounds/scream_1";
        }
        task->mScreamData = findSoundResource(name.c_str(), 0);
        if (task->mScreamData) {
            task->mScream = createSound((const SoundData*)task->mScreamData, 0x20, 0);
        }
    }
    ai->addTask(task);
}

// 0x80009C40
int ShadeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 161 of 516 instructions differ,
    // starting before the call to CritterAI::playIdleAndWait.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (!critter->mOwner.mList) {
        return 1;
    }
    switch (mStep) {
    case 0:
        ai->playIdleAndWait();
        critter->mOpacity = 0.0f;
        mStep = 1;
        ai->mFloating = 1;
        return 2;
    case 1:
        ai->waitPlayerAway(mRadius);
        mStep = 2;
        return 0;
    case 7:
        ai->wait(randomInt(0x78, 600), 0);
        mStep = 2;
        return 0;
    case 2: {
        float angle = randomInt(0, 0x168);
        Vec dir(cosf(angle), sinf(angle), 0.0f);
        dir = dir * randomInt(3, 7);
        dir[2] = randomInt(0x32) / 20.0f;
        float dist;
        if (0.0 < dir[2]) {
            dist = 2.5f;
            if (dir[2] < 2.5f) {
                dist = dir[2];
            }
        } else {
            dist = 0.0f;
        }
        dir[2] = dist;
        dir = player->mPosition + dir;
        SweepHit hit;
        if (sweepSphere(dir, 0.1f, player->mPosition, &hit)) {
            dir = hit.mPoint;
        }
        int done = 0;
        Quat rot = mAI->turnAndPitchAtSpeed(critter->getRotation(), getPlayer()->mPosition - dir, &done);
        critter->moveTo(0.0f, dir, rot);
        mStep = 4;
        return 0;
    }
    case 3: {
        Vec dir = critter->mPosition - player->mPosition;
        dir.mX += randomInt(-0x46, 0x46) / 6.0f;
        dir.mY += randomInt(-0x46, 0x46) / 6.0f;
        dir[2] += randomInt(0, 0x1E) / 12.0f;
        dir = getPlayer()->mPosition - dir;
        critter->playAnim(0x2A, 2);
        ai->flyTo(critter->mSpecies->mRunSpeed, 1.0f, dir, 0);
        mStep = 8;
        return 2;
    }
    case 4:
        ai->fadeIn(critter->mSpecies->mFallDamageBegin, 0.8f);
        mStep = 5;
        return 2;
    case 5: {
        Vec dir = player->mPosition - critter->mPosition;
        int done = 0;
        Quat rot = mAI->turnAtScaledSpeed(0.5f, critter->getRotation(), dir, &done);
        critter->moveTo(g_sim->scheduler->mScaledFrameTime, critter->mPosition, rot);
        if (!done) {
            return 3;
        }
        critter->playAnim(0x86, 4);
        if (mScream) {
            if (mScream->is3D()) {
                mScream->setPosition(critter->mPosition);
            }
            if (!mScream->isPlaying()) {
                mScream->play();
            }
        }
        mStep = 6;
        return 0;
    }
    case 6: {
        int done = ai->isAnimDone();
        if (done) {
            mStep = 0xB;
        } else {
            Vec dir = getPlayer()->mPosition - critter->mPosition;
            Quat rot = mAI->turnAtScaledSpeed(0.5f, critter->getRotation(), dir, &done);
            critter->moveTo(g_sim->scheduler->mScaledFrameTime, critter->mPosition, rot);
        }
        return 3;
    }
    case 11:
        ai->pounce(0);
        mStep = 0xC;
        return 0;
    case 8:
        ai->fadeIn(critter->mSpecies->mFallDamageBegin, 0.6f);
        mStep = 0xC;
        return 0;
    case 12:
        ai->fadeOut(critter->mSpecies->mFallDamageBegin, 0.0f);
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
    /* 0x18 */ float mRadius;
};

// 0x8000A450
int ShadeLtTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->playIdleAndWait();
        critter->mOpacity = 0.0f;
        ai->mFloating = 1;
        mStep = 1;
        return 2;
    case 1:
        ai->waitPlayerAway(mRadius);
        mStep = 2;
        return 3;
    case 2:
        ai->circlePlayer(mRadius, 1, 1);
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
        ai->facePlayerAndPitch(0.0f, 1);
        critter->playAnim(0x85, 4);
        mStep = 7;
        return 0;
    case 7:
        ai->waitAnim();
        mStep = 8;
        return 0;
    case 8:
        ai->dropOthers();
        ai->pounce(0);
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
    Vec pos = bonePos(critter, arg);
    Critter* critter3 = getPlayer();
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
    /* 0x18 */ float mRadius;
    /* 0x1C */ int mPhase;
    /* 0x20 */ int mFramesLeft;
    /* 0x28 */ Stopwatch mSincePhase;
};

// 0x8000A758
int AntTask::step()
{
    // NON-MATCHING: 59 of 875 instructions differ (ours has 5 fewer), starting before the call to
    // Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (g_antAttackTime.elapsed() > 4.0f) {
        if (g_antsAttacking > 0) {
            g_antsAttacking--;
        }
        g_antAttackTime.reset();
    }
    if (!ai->mCritter->mWeaponTracker) {
        WeaponTracker* made = new WeaponTracker(ai->mCritter, antBite);
        made->mBoneNames[13] = "L_drill_bit";
    }
    switch (mStep) {
    case 0:
        ai->playIdleAndWait();
        mStep++;
        return 0;
    case 1:
        ai->waitPlayerAway(mRadius);
        mFramesLeft = 0xF0;
        mStep++;
        return 0;
    case 2: {
        Critter* self = mAI->mCritter;
        Vec delta = player->mPosition - self->mPosition;
        float dist = fastSqrt(delta.lengthSquared());
        if (dist < 5.0f) {
            critter->playAnim(0x28, 2);
            scaleToLength(delta, mAI->mCritter->mSpecies->mWalkSpeed);
            critter->mAnimPlayer->setSpeed(critter->mSpecies->mWalkAnimSpeed);
        } else {
            critter->playAnim(0x2A, 2);
            scaleToLength(delta, mAI->mCritter->mSpecies->mRunSpeed);
            critter->mAnimPlayer->setSpeed(critter->mSpecies->mRunAnimSpeed);
        }
        int done;
        Quat rot = mAI->turnAtSpeed(critter->getRotation(), delta, &done);
        ai->CritterController::mVelocity = delta;
        if (mFramesLeft < 1) {
            mStep = 0xC;
            return 3;
        }
        mFramesLeft--;
        if (ai->moveWithGravity(rot, delta, 1, 0)) {
            mStep = 0xC;
            break;
        }
        if (dist < 2.0f) {
            ai->facePoint(Vec(player->mPosition));
            mStep = 4;
            mPhase = 1;
            mSincePhase.reset();
            return 0;
        }
        if (12.0f > dist) {
            SweepHit hit;
            if (sweepCritter(critter, 0.1f, critter->mPosition, getPlayer()->mPosition, &hit, 0x10) &&
                hit.mThing != getPlayer()) {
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
        if (player->mInvulnerable) {
            mStep = 8;
        }
        SweepHit hit;
        Critter* self = mAI->mCritter;
        if (sweepCritter(self, 0.15f, self->mPosition, player->mPosition, &hit, 0x10) && hit.mThing != player) {
            mStep = 8;
        }
        critter->playAnim(0x85, 4);
        mStep = 5;
    }
    case 5: {
        if (critter->mWeaponTracker) {
            critter->mWeaponTracker->sweepBone(-1, 0);
        }
        long long elapsed = OSGetTime() - mSincePhase.mStart;
        if (elapsed % 30 < 5) {
            critter->mWeaponTracker->forget(-1);
        }
        if (ai->isAnimDone()) {
            mStep = 8;
        }
        return 3;
    }
    case 7:
        if (randomInt(5) == 1 || g_antsAttacking >= 3) {
            mStep = 3;
            critter->playAnim(0x83, 4);
            return 3;
        }
        if (randomInt(9) == 1) {
            mStep = 2;
            return 3;
        }
        ai->strafe(7.0f, randomInt(1, 4), 25.0f, getPlayer(), 0);
        g_antsAttacking++;
        mPhase = 2;
        mStep = 9;
        return 0;
    case 3:
        if (ai->isAnimDone()) {
            ai->shootAtPlayer(0x7D, 3);
            mPhase = 3;
            mStep = 9;
        }
        return 3;
    case 8:
        ai->playAnimAndWait(1);
        mStep = 10;
        return 3;
    case 9:
        critter->playAnim(0x91, 4);
        if (mPhase == 2 && g_antsAttacking > 0) {
            g_antsAttacking--;
        }
        mStep = 10;
        return 3;
    case 10:
        if (ai->isAnimDone()) {
            mFramesLeft = 0xF0;
            if (mPhase == 2 && randomInt(5) == 1) {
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
        Vec mid = (getPlayer()->mPosition + critter->mPosition) / 2.0f;
        pos = mid + pos;
        SweepHit out;
        SweepHit out2;
        while (sweepSphere(pos, 0.01f, getPlayer()->mPosition, &out) ||
               sweepSphere(pos, 0.01f, critter->mPosition, &out2)) {
            if (i > 4) {
                critter->playAnim(0x2A, 2);
                mStep = 2;
                mFramesLeft = 0xF0;
                return 3;
            }
            i++;
            pos.set(randomInt(-5 - i, 5 + i), randomInt(-5 - i, 5 + i), 0.0f);
            mid = (getPlayer()->mPosition + critter->mPosition) / 2.0f;
            pos = mid + pos;
        }
        critter->playAnim(0x2A, 2);
        ai->runTo(critter->mSpecies->mRunSpeed, 0.5f, pos, 1);
        mStep = 2;
        mFramesLeft = 0xF0;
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

// 0x8000B5C0
int RokrakadonTask::step()
{
    // NON-MATCHING: the eyeball loop keeps the 1 in a saved register in the original, and case 3's
    // store is cross-jumped with another case's
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mInvulnerable = 1;
    switch (mStep) {
    case 0: {
        g_rokrakadon = (int)critter;
        for (int i = 0; 3 > i;) {
            CritterDesc desc;
            char name[20];
            desc.mSpecies = loadSpecies("rokrakadon_eyeball");
            sprintf(name, "rokrakadon_eyeball %d", i);
            i++;
            desc.mName = name;
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.mNoEffects = 0;
            desc.mRotation = critter->getRotation();
            Vec center = critter->getCenter();
            center.mZ += 2.0f;
            desc.mPosition = center;
            desc.mCell = critter->mZone;
            desc.make(0)->mInvulnerable = 1;
        }
        ai->playAnimAndWait(2);
        mStep++;
        return 0;
    }
    case 1:
        critter->playAnim(2, 2);
        ai->wait(0x3C, 0);
        mStep++;
        return 0;
    case 2:
        if (randomInt(0, 10) != 5) {
            mStep = 3;
            return 3;
        }
        mStep = 1;
        critter->playAnim(3, 4);
        ai->waitAnim();
        return 0;
    case 3:
        if (randomInt(0, 2) == -1 && g_batRobotsOut < 2) {
            mStep = 0x1E;
        } else if (randomInt(0, 3) != 5) {
            if (squaredDistance(critter->mPosition, getPlayer()->mPosition) < 80.0f) {
                mStep = 0x28;
            } else {
                mStep = 0x32;
            }
        } else {
            mStep = 0x32;
        }
        return 3;
    case 0x1E:
        critter->playAnim(0x86, 4);
        ai->waitAnim();
        mStep++;
        return 0;
    case 0x1F:
        critter->playAnim(0x92, 2);
        mStep++;
    case 0x20:
        ai->wait(10, 0);
        mStep++;
        return 0;
    case 0x21: {
        {
            CritterDesc desc;
            desc.mSpecies = loadSpecies("bat_robot_boss");
            desc.mName = "bat_robot_emit";
            desc.mOwner = critter->mOwner.mList;
            desc.mOwnerIndex = critter->mOwnerIndex;
            desc.mNoEffects = 0;
            desc.mRotation = critter->getRotation();
            desc.mPosition = critter->localToWorld(Vec(0.0f, -10.0f, 5.0f));
            desc.mCell = critter->mZone;
            desc.make(0)->takeDamage(0);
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
        critter->playAnim(0x95, 4);
        ai->waitAnim();
        mStep = 1;
        return 0;
    case 0x28:
        critter->playAnim(0x85, 4);
        mStep++;
        return 3;
    case 0x29: {
        if (critter->mAnimPlayer->getTime() * 60.0f > 171.0f) {
            mFistPos = critter->mPosition;
            mFistPos.mZ = critter->mSpecies->mDefaultScale * critter->mSpecies->mAnchorZ + mFistPos.mZ;
            CellId id = getThingCell(critter);
            CellPosition at(mFistPos, id.mIndex);
            DamageZone::make("characters/rokrakadon/fx/fx_head_pound", &at, critter, 1, g_identity, 30.0f, 0.6f, 1.0f, 1.0f)->activate();
            ai->waitAnim();
            mStep++;
            return 0;
        }
        return 3;
    }
    case 0x2A:
        critter->playAnim(0x91, 4);
        ai->wait(0xF, 0);
        mStep++;
        return 0;
    case 0x2B:
        if (0x70 < critter->mAnim) {
            if (critter->mAnim < 0x74) {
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
        critter->playAnim(0x94, 4);
        ai->waitAnim();
        mStep = 1;
        return 0;
    case 0x32:
        critter->playAnim(0x99, 4);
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
            float desc = distanceBetween(mEyePoints->getPathPoint(i).mPosition, getPlayer()->mPosition);
            if (desc < 2.0f) {
                mEyePoint = i;
                break;
            }
            if (desc < best) {
                mEyePoint = i;
                best = desc;
            }
        }
        critter->playAnim(mEyePoint + 0x86, 4);
        mStep++;
    }
    case 0x34: {
        AnimPlayer* player = critter->mAnimPlayer;
        int resource = mAI->mCritter->mResource;
        mFistPos = critter->localToWorld(player->getBonePositionAt(player->getTime(), "m_fist", resource));
        if (mFistPos.mZ - critter->mPosition.mZ < 2.0f) {
            mStep++;
            mFistPos.mZ = critter->mPosition.mZ - 5.0f;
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
        CellId id = getThingCell(critter);
        CellPosition at(mFistPos, id.mIndex);
        DamageZone::make("characters/rokrakadon/fx/fx_eye_pound", &at, critter, 0, g_identity, 30.0f, 0.6f, 1.0f, 1.0f)->activate();
        ai->waitAnim();
        return 3;
    }
    case 0x36:
        critter->playAnim(0x93, 2);
        ai->wait(randomInt(0xF, 0x1E), 0);
        mStep = 0x33;
        return 0;
    case 0x37:
        critter->playAnim(0x96, 4);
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
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    if (msg[0] == 3) {
        const Vec& to = critter->mPosition;
        const Vec& pos = hit->mPoint;
        if (5.0f < distanceBetween(pos, to)) {
            critter->setKnockback(0.0f);
            critter->setLastHit(&pos, 0);
            critter->mHonor = hit->mDamage;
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
            critter->despawn(0);
        }
        float deltaX = critter->mPosition.mX - getPlayer()->mPosition.mX;
        if (deltaX < -5.0f) {
            if (critter->mHonor < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                critter->playAnim(0x74, 4);
            } else {
                lbl_803BE304 = 0;
                critter->playAnim(0x71, 4);
            }
        } else if (deltaX > 5.0f) {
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

static inline void passHitOn(Critter* critter, Critter* to)  // passes the hit on
{
    to->handleMessage(tempPtr(HitMessage(critter, critter->getCenter(), 0.0f, (int)critter->mHonor, -1, 0)));
}

// A rokrakadon eyeball, hit: the next one comes out, the last one hurts the rokrakadon
class EyeballHitTask : public AITask {
public:
    // 0x8000E124: the implicit destructor
    virtual int step();
    /* 0x14 */ int mStep;
};

// 0x8000C228
int EyeballHitTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 117 of 276 instructions
    // differ (ours has 5 fewer), starting before the call to strcmp.
    Critter* critter = mAI->mCritter;
    Critter* rokrakadon = (Critter*)g_rokrakadon;
    if (!critter->mHealth && !(critter->mFlags & 0x1000000)) {
        char name[0x40];
        const char* id = critter->mSpecies->mName;
        if (strcmp(id, "rokrakadon_eyeball") == 0) {
            sprintf(name, "rokrakadon_eyeball_2");
        } else if (strcmp(id, "rokrakadon_eyeball_2") == 0) {
            sprintf(name, "rokrakadon_eyeball_3");
        } else if (rokrakadon) {
            rokrakadon->takeDamage(1);
            Vec local = rokrakadon->worldToLocal(critter->mPosition);
            if (local.mX < -3.0f) {
                rokrakadon->mAnimPlayer->hideJoint("L_eye_1", 1);
                g_rokrakadonEyesOut |= 1;
            } else if (local.mX <= 3.0f) {
                rokrakadon->mAnimPlayer->hideJoint("C_eye_1", 1);
                g_rokrakadonEyesOut |= 2;
            } else {
                rokrakadon->mAnimPlayer->hideJoint("R_eye_1", 1);
                g_rokrakadonEyesOut |= 4;
            }
            passHitOn(critter, rokrakadon);
            critter->despawn(1);
            return 1;
        }
        critter->despawn(1);
        CritterDesc desc;
        desc.mSpecies = loadSpecies(name);
        Vec local = rokrakadon->worldToLocal(critter->mPosition);
        if (local.mX < -3.0f) {
            desc.mName = "rokrakadon_eyeball 0";
        } else if (local.mX > 3.0f) {
            desc.mName = "rokrakadon_eyeball 2";
        } else {
            desc.mName = "rokrakadon_eyeball 1";
        }
        desc.mOwner = critter->mOwner.mList;
        desc.mOwnerIndex = critter->mOwnerIndex;
        desc.mNoEffects = 0;
        desc.mRotation = critter->getRotation();
        Vec center = critter->getCenter();
        center.mZ += 2.0f;
        desc.mPosition = center;
        desc.mCell = critter->mZone;
        desc.make(0)->mInvulnerable = 1;
    }
    if (rokrakadon) {
        passHitOn(critter, rokrakadon);
    }
    critter->mInvulnerable = 1;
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

// 0x8000C678
int EyeballTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 83 of 118 instructions differ (ours has 4 more), starting before the call to
    // PSMTX44Concat.
    Critter* critter = mAI->mCritter;
    Critter* rokrakadon = (Critter*)g_rokrakadon;
    if (!rokrakadon) {
        return 3;
    }
    if (rokrakadon->mAnim == 0x91) {
        critter->mSpecies->mBaseCollisionRadius = 1.0f;
    } else {
        critter->mSpecies->mBaseCollisionRadius = 0.0f;
    }
    int bone = 0;
    if (mEye == 0) {
        bone = rokrakadon->findBone("L_upper_eyelid");
    } else if (mEye != 1) {
        if (mEye == 2) {
        bone = rokrakadon->findBone("R_upper_eyelid");
    }
    } else {
        bone = rokrakadon->findBone("Cntr_upper_eyelid");
    }
    Mat matrix;
    BoneInfo boneInfo;
    rokrakadon->getBone(bone, &boneInfo);
    rokrakadon->getMatrix(matrix);
    PSMTX44Concat(boneInfo.mMatrix.mValues, matrix.mValues, matrix.mValues);
    Vec vec;
    transformPoint(matrix, Vec(0.0f, 0.0f, 0.0f), vec);
    Vec pos = vec;
    critter->moveToBone(0.0f, pos, 0, pos, critter->getRotation());
    if (rokrakadon->mAnim == 0x91) {
        critter->mInvulnerable = 0;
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

// 0x8000C840
int BatRobotBossHitTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 74 of 216 instructions differ
    // (ours has 1 fewer), starting before the call to startBatRobotBossBreakup.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        if (!critter->mHealth && !(critter->mFlags & 0x1000000)) {
            startBatRobotBossBreakup(ai);
            EffectHandle effect;
            playExplosionEffect(effect, critter, "characters/%s/fx/fx_explode");
            g_batRobotsOut--;
            return 1;
        } else {
            critter->playAnim(0x71, 4);
            mStep++;
        }
    case 1:
        mStep = 2;
    case 2:
        ai->waitAnim();
        mStep++;
        return 0;
    case 3:
        critter->mInvulnerable = 0;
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
    /* 0x254 */ EffectHandle mEffect;
    /* 0x260 */ float mFadeStep;
    /* 0x264 */ int mPhase;
};

// 0x8000CBA0
static void startBatRobotBossBreakup(CritterAI* ai)
{
    BatRobotBossBreakupTask* task = new BatRobotBossBreakupTask;
    task->mFadeStep = ai->mCritter->mOpacity / 60.0f * 0.75f;
    task->mPhase = 0;
    task->mFramesLeft = 1;
    ai->addTask(task);
}

// 0x8000CC44
int BatRobotBossBreakupTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 96 of 190 instructions differ
    // (ours has 2 fewer), starting before the call to sprintf.
    Critter* critter = mAI->mCritter;
    if (0 == mPhase) {
        playExplosionEffect(mEffect, critter, "characters/%s/fx/fx_break");
        critter->setGun(0, 0);
        mPhase++;
    }
    if (--mFramesLeft < 1) {
        critter->despawn(1);
    }
    return 3;
}

// The rez/derez effect's material (nothing in the game uses it; its first copy; jackmain/aienemies.cpp and aicontroller.cpp have the others): a material description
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

// 0x8000CF3C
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

// The behaviours' registrations (the factories and handlers are below)
void makeAmbush(CritterAI* ai, const char* arg);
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
void makeAmbush(CritterAI* ai, const char* arg)
{
    AmbushTask* const task = new AmbushTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000D6EC
static void makeBatRobotShoot(CritterAI* ai, const char* arg)
{
    BatRobotShootTask* const task = new BatRobotShootTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000D7CC
static void makeBatRobot(CritterAI* ai, const char* arg)
{
    BatRobotHoverTask* const task = new BatRobotHoverTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 30.0f;
    }
    ai->addTask(task);
}

// 0x8000D894
static void makeBatRobotHoverShoot(CritterAI* ai, const char* arg)
{
    BatRobotHoverShootTask* const task = new BatRobotHoverShootTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000D954
static void makeBatRobotEmit(CritterAI* ai, const char* arg)
{
    BatRobotEmitTask* const task = new BatRobotEmitTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 16.0f;
    }
    ai->addTask(task);
}

// 0x8000DA14
void startHoverWander(CritterAI* ai)
{
    HoverWanderTask* task = new HoverWanderTask;
    task->mStep = 0;
    task->mHighestPoint = ai->mCritter->mPosition.mZ;
    ai->addTask(task);
}

// 0x8000DAB0
int ZombieShambleTask::onEvent(const char* msg)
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
        task->mRadius = atof(arg);
    } else {
        task->mRadius = 25.0f;
    }
    task->mAngle = randomInt(0x168);
    ai->addTask(task);
}

// 0x8000DC50
void startBlockAWhile(CritterAI* ai)
{
    BlockAWhileTask* task = new BlockAWhileTask;
    task->mStep = 0;
    task->mFramesLeft = 0x78;
    ai->addTask(task);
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
        task->mRadius = atof(arg) + randomInt(0, 2);
    } else {
        task->mRadius = randomInt(7, 10);
    }
    ai->addTask(task);
}

// 0x8000DEA0
static void makeAnt(CritterAI* ai, const char* arg)
{
    AntTask* task = new AntTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mRadius = atof(arg) + randomInt(0, 2);
    } else {
        task->mRadius = randomInt(0x14, 0x19);
    }
    task->mPhase = 3;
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
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    if (msg[0] == 3 && !critter->mInvulnerable) {
        critter->takeDamage(hit->mDamage);
        critter->setKnockback(0.0f);
        critter->setLastHit(&hit->mPoint, 0);
        critter->mHonor = hit->mDamage;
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
