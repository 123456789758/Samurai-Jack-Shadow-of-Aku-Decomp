#line 2 "c:/ad/jack/src/jackmain/aicombat.cpp"
// The newer enemies' combat (the hunter, the new zombies, Mad Jack and his machine, the Scotsman,
// the sword minions, the rock boss and Aku's new forms): combat helpers (facing and line-of-sight
// tests, bone positions, sparks and water effects) and behaviour tasks of the AI controller, with
// their factories and message handlers. The names are made up.
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/sweep.h"
#include "elem/sound.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/angles.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/sharedvar.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/aishared.h"
#include "jackmain/timertask.h"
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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
float randomFloat(float lo, float hi);
CellId getThingCell(Thing* o);  // its cell
int getSpeciesDamage(Species* species);      // its damage (jackmain/species.cpp)
unsigned long findThingsInSphere(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
void makeTranslation(Mat& m, const Vec& t);
void makeAxisRotation(Mat& matrix, const Vec& axis, float angle);  // rotation about an axis
void startAttack(float t, CritterAI* ai, const char* name, int a);
void* findSpeciesAnim(Species* species, const char* name);  // an animation by name
int findSpeciesAnimSound(Species* species, const char* name);
int getSpeciesHealth(Species* species);  // its health (jackmain/species.cpp)

static inline float clampValue(float value, float low, float high)  // clamps
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x8001C5D0
// Plays one of Jack's sword sparks at p
void playSwordSparks(const Vec& pos)
{
    // NON-MATCHING: 26 of 92 instructions differ (ours has 4 more), starting before the call to
    // randomInt.
    Mat matrix;
    makeTranslation(matrix, pos);
    EffectHandle effect;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    CellList cells;
    const char* name = names[randomInt(0, 4)];
    CellId id = getThingCell(getPlayer());
    if (id.isValid()) {
        cells.pushBack(id);
    }
    effect.startNamedSim(name, &cells, 1, 0, &matrix, -1);
}

// A blast message: something exploded at a point
struct BlastMessage {
    BlastMessage(Critter* from, const Vec& point) : mType(3), mPoint(point.mX, point.mY, point.mZ)
    {
        mFrom = from;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPoint;
};

// 0x8001C730
// Tells everything within r of the character that isn't a character about a blast
void blastAround(float radius, Critter* critter)
{
    BoxTreeLeafVector found(0);
    unsigned long count = findThingsInSphere((BoxTree*)g_sim->things, critter->mPosition, radius, found);
    for (unsigned long i = 0; i < count; i++) {
        Thing* thing = (Thing*)found[i];
        if (!thing->asCritter()) {
            const Vec& pos = critter->mPosition;
            thing->handleMessage(tempPtr(BlastMessage(critter, pos)));
        }
    }
}

// A bone's position in the world
static inline Vec transformedPoint(const Mat& matrix, const Vec& point)  // transforms a point
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

// 0x8001C858
Vec getBoneWorldPos(Critter* critter, const char* bone)
{
    if (!critter) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    int valueB = critter->findBone(bone);
    BoneInfo boneInfo;
    Mat matrix;
    critter->getBone(valueB, &boneInfo);
    critter->getMatrix(matrix);
    PSMTX44Concat(boneInfo.mMatrix.mValues, matrix.mValues, matrix.mValues);
    Vec pos = transformedPoint(matrix, Vec(0.0f, 0.0f, 0.0f));
    return pos;
}

extern int g_wadeRippleFrames;

// Ripples and splashes where a character wades through water
class WadeTask : public Task {
public:
    // 0x8003A100
    WadeTask(CritterAI* ai)
        : Task(ai->mCritter->Task::mManager, 8), mThing(ai->mCritter), mThingVelocity(&ai->CritterController::mVelocity),
          mWasInWater(0)
    {
        mFrame = mManager->mFrame + 1;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
    // 0x8003A1CC
    ~WadeTask()
    {
        if (isScheduled()) {
            if (isScheduled()) {  // the original tests it twice
                unlink();
            }
        }
    }
    virtual void update();

    /* 0x18 */ WeakRef<Thing> mThing;  // the character
    /* 0x20 */ const Vec* mThingVelocity;  // its velocity
    /* 0x24 */ int mWasInWater;  // it was in the water
    /* 0x28 */ Vec mLastPos;  // where it was
};

// a * b, by value
static inline Mat matProduct(const Mat& left, const Mat& right)
{
    Mat product;
    PSMTX44Concat(left.mValues, right.mValues, product.mValues);
    return product;
}

// The character (its reference, read again at each use)
static inline Critter* wadeCritter(const WadeTask* task)
{
    return (Critter*)task->mThing.get();
}

// 0x8001C964
void WadeTask::update()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 111 of 698 instructions differ (ours has 4 fewer),
    // starting before the call to getBoneWorldPos.
    if (!wadeCritter(this)) {
        return;
    }
    Vec at;
    int in = 0;
    Vec base = wadeCritter(this)->mPosition - Vec(0.0f, 0.0f, 1.0f);
    Vec low(base.mX, base.mY, base.mZ + 0.5f);  // unused
    Vec high(base.mX, base.mY, base.mZ + 2.5f);  // unused
    Vec root = getBoneWorldPos(wadeCritter(this), "root");
    SweepHit hit;
    if (sweepTree((BoxTree*)g_sim->things, wadeCritter(this), root + Vec(0.0f, 0.0f, 2.0f), root - Vec(0.0f, 0.0f, 1.0f), 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
        at = hit.mPoint;
        g_wadeRippleFrames++;
        Vec vel = *mThingVelocity;
        if (vel.lengthSquared() == 0.0f) {
            Vec vec;
            Quat rot;
            wadeCritter(this)->mAnimPlayer->getRootMotion(wadeCritter(this)->Task::mManager->mScaledFrameTime, &vec, &rot, 0);
            vec *= (1.0f / wadeCritter(this)->Task::mManager->mScaledFrameTime * 60.0f);
            vel = vec * wadeCritter(this)->mSpecies->mRunSpeed;
        }
        float curSpeed = fastSqrt(vel.lengthSquared());
        float speed = 0.0f;
        if (0.0f < curSpeed) {
            speed = wadeCritter(this)->mSpecies->mRunSpeed;
            if (curSpeed < speed) {
                speed = curSpeed;
            }
        }
        float frac = speed / wadeCritter(this)->mSpecies->mRunSpeed;
        if (g_wadeRippleFrames > 20.0f - frac * 18.0f) {
            g_wadeRippleFrames = 0;
            Mat matrix;
            makeTranslation(matrix, at);
            Mat rotMat;
            makeAxisRotation(rotMat, Vec(0.0f, 0.0f, 1.0f), rand());
            matrix = matProduct(rotMat, matrix);
            EffectHandle effect;
            {
                CellList cells(getThingCell(wadeCritter(this)));
                effect.startNamedSim("fx/fx_ripple", &cells, 0, 0, &matrix, -1);
            }
            effect.stop(0);
            {
                CellList cells(getThingCell(wadeCritter(this)));
                effect.setCells(cells);
            }
        }
        in = 1;
        if (!mWasInWater && 0.5f < frac) {
            Mat matrix;
            makeTranslation(matrix, at);
            Mat rotMat;
            makeAxisRotation(rotMat, Vec(0.0f, 0.0f, 1.0f), rand());
            matrix = matProduct(rotMat, matrix);
            EffectHandle effect;
            {
                CellList cells(getThingCell(wadeCritter(this)));
                effect.startNamedSim("fx/fx_splash", &cells, 0, 0, &matrix, -1);
            }
            effect.stop(0);
            {
                CellList cells(getThingCell(wadeCritter(this)));
                effect.setCells(cells);
            }
        }
    }
    mWasInWater = in;
    mLastPos = wadeCritter(this)->getCenter();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// Knocked back: slides away from the player, then recovers
class KnockedBackTask : public AITask {
public:
    // 0x8003A280: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int mStep;
};

// 0x8001D44C
int KnockedBackTask::step()
{
    // NON-MATCHING: 25 of 253 instructions differ, starting before the call to sweepCritter.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        if (!critter->mInvulnerable) {
            if (!critter->mHealth && !(critter->mFlags & 0x1000000)) {
                ai->startBreakApart();
                return 1;
            }
            critter->playAnim(ai->pickAnimVariant(0x70, 0), 4);
            mStep++;
        } else {
            if (critter->mAnim != 0x53) {
                return 1;
            }
            critter->playAnim(0xAC, 4);
            mStep++;
        }
    case 1:
        if (critter->mKnockback != 0.0f) {
            Vec delta = getPlayer()->mPosition - critter->mPosition;
            delta[2] = 0.0f;
            scaleToLength(delta, critter->mSpecies->mKnockback * critter->mKnockback);
            SweepHit hit;
            {
                Vec to = critter->mPosition - delta;
                if (sweepCritter(critter, critter->getRadius(), critter->mPosition, to, &hit, 0x10)) {
                    float dist = distanceBetween(critter->mPosition, hit.mPoint);
                    if (dist < critter->mKnockback * critter->mSpecies->mKnockback) {
                        scaleToLength(delta, dist);
                    }
                }
            }
            Vec pos = critter->mPosition - delta;
            critter->moveTo(0.0f, pos, critter->getRotation());
            ai->fall(critter->getRotation());
            mStep++;
            return 3;
        }
        critter->mFlashTime = 0x14;
        mStep = 2;
    case 2:
        if (mAI->isAnimDone()) {
            mStep++;
        }
        return 3;
    case 3:
        return 1;
    }
    return 1;
}

// 0x8003A2B0
void KnockedBackTask::onResume()
{
    if (0 < mAI->mCritter->mHealth) {
        sendStackEvent(mStack, "");
    }
}

// 0x8001D840
// The angle between where the character faces and the player
float angleToPlayer(Critter* critter)
{
    float valueA = getHeading(critter->getRotation().getYAxis());
    const Vec& pos = critter->mPosition;
    float valueB = getHeading(getPlayer()->mPosition - pos);
    return wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
}

// 0x8001D934
// The angle between where the player faces and the character
float angleFromPlayer(Critter* critter)
{
    float valueA = getHeading(getPlayer()->getRotation().getYAxis());
    const Vec& pos = critter->mPosition;
    float valueB = getHeading(pos - getPlayer()->mPosition);
    return wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
}

// 0x8001DA30
// Whether the player sees the character within an angle (degrees), and maybe in the open
int playerSees(float deg, Critter* critter, int clear)
{
    if (absValue(angleFromPlayer(critter)) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        SweepHit hit;
        if (sweepCritter(critter, 1.0f, critter->mPosition, getPlayer()->mPosition, &hit, 0x10) &&
            hit.mThing != getPlayer()) {
            return 0;
        }
    }
    return 1;
}

// 0x8001DB2C
// Whether the player is within an angle (degrees) of where a bone of the character points
int playerInBoneAngle(float deg, Critter* critter, const char* bone, int clear)
{
    // NON-MATCHING: ours calls Quat::setFromMatrix where the original inlines it; the
    // original's stack frame is 0x10 bytes smaller; 79 of 165 instructions differ (ours has 3
    // more), starting before the call to strlen.
    if (strlen(bone) == 0) {
        return 0;
    }
    int boneIndex = critter->findBone(bone);
    BoneInfo boneInfo;
    Mat matrix;
    critter->getBone(boneIndex, &boneInfo);
    critter->getMatrix(matrix);
    PSMTX44Concat(boneInfo.mMatrix.mValues, matrix.mValues, matrix.mValues);
    Vec at;
    transformPoint(matrix, Vec(0.0f, 0.0f, 0.0f), at);
    Vec pos = at;
    Quat rot = critter->getRotation();
    rot *= Quat(matrix);
    float heading = getHeading(rot.getYAxis());
    float toPlayer = getHeading(getPlayer()->mPosition - pos);
    float angle = wrapValue(heading - toPlayer, -3.1415927f, 3.1415927f);
    if (absValue(angle) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        SweepHit hit;
        if (sweepCritter(critter, 1.0f, pos, getPlayer()->mPosition, &hit, 0x10) &&
            hit.mThing != getPlayer()) {
            return 0;
        }
    }
    return 1;
}

// 0x8001DDB4
// Whether the character faces the player within an angle (degrees), and maybe in the open
int facesPlayer(float deg, Critter* critter, int clear)
{
    if (absValue(angleToPlayer(critter)) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        SweepHit hit;
        if (sweepCritter(critter, 1.0f, critter->mPosition, getPlayer()->mPosition, &hit, 0x10) &&
            hit.mThing != getPlayer()) {
            return 0;
        }
    }
    return 1;
}

// 0x8001DEB0
// Dodges (backwards, sideways) if there is room
int dodgeLeft(CritterAI* ai)
{
    Critter* critter = ai->mCritter;
    float radius = critter->getRadius();
    const Vec& pos = critter->mPosition;
    SweepHit hit;
    Vec to = pos + -critter->getRotation().getXAxis() * 2.0f;
    if (sweepCritter(critter, radius, pos, to, &hit, 0x10) == 1) {
        return 0;
    }
    startAnimTowardsPlayer(ai, 200, 5, 1.0f);
    return 1;
}

// 0x8001E018
int dodgeRight(CritterAI* ai)
{
    Critter* critter = ai->mCritter;
    float radius = critter->getRadius();
    const Vec& pos = critter->mPosition;
    SweepHit hit;
    Vec to = pos + critter->getRotation().getXAxis() * 2.0f;
    if (sweepCritter(critter, radius, pos, to, &hit, 0x10) == 1) {
        return 0;
    }
    startAnimTowardsPlayer(ai, 199, 5, 1.0f);
    return 1;
}

// 0x8001E168
int dodgeBack(CritterAI* ai)
{
    Critter* critter = ai->mCritter;
    float radius = critter->getRadius();
    const Vec& pos = critter->mPosition;
    SweepHit hit;
    Vec to = pos + -critter->getRotation().getYAxis() * 2.0f;
    if (sweepCritter(critter, radius, pos, to, &hit, 0x10) == 1) {
        return 0;
    }
    startAnimTowardsPlayer(ai, 0xC6, 5, 1.0f);
    return 1;
}

// A weapon's hit settings (a character's 0x208)
struct WeaponHitSettings {
    /* 0x00 */ int unk0;
    /* 0x04 */ int mDamage;
    /* 0x08 */ int mOnlyWhenDown;   // only when the player is knocked down
    /* 0x0C */ int mKnocksDown;   // knocks the player down
};

// A bone's position, by value (as in aimonsters.cpp)
static inline Vec bonePos(Critter* critter, int bone)
{
    const WeaponBone& weaponBone = critter->mWeaponTracker->getWeaponBone(bone);
    return weaponBone.getPosition();
}

// 0x8001E2D0
// The new enemies' weapon hits
void newEnemyWeaponHit(Critter* critter, int bone, SweepHit* hit)
{
    // NON-MATCHING: 22 of 246 instructions differ, starting before the call to
    // Critter::isBlocking.
    Vec pos = bonePos(critter, bone);
    Critter* other = (Critter*)hit->mThing->asCritter();
    if (other != getPlayer()) {
        return;
    }
    WeaponHitSettings* settings = (WeaponHitSettings*)critter->mAttackInfo;
    if (!settings) {
        other->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 1.0f, getSpeciesDamage(critter->mSpecies), -1, 0)));
        return;
    }
    int damage = settings->mDamage;
    if (settings->mKnocksDown) {
        SenderMessage msgOut(0x2A, critter);
        other->handleMessage(&msgOut);
    }
    if (settings->mOnlyWhenDown && !getPlayer()->isBlocking()) {
        Vec delta = (getPlayer()->mPosition - critter->mPosition).normalized();
        delta.mZ = 0.0f;
        Vec push = delta * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 1.0f, damage, -1, 0)));
        getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
    } else {
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 1.0f, damage, -1, 0)));
    }
}

// Shakes the camera while the character's "m_rumble" bone is moved
class RumbleBoneTask : public AITask {
public:
    // 0x8003A2F0: the implicit destructor
    virtual int step();
};

// A camera shake message
struct BoneShakeMessage {
    BoneShakeMessage()
    {
        unk4 = 0;
        mFrames = 0x1E;
        mAmount = 1.0f;
        mType = 0x17;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float mAmount;
};

// 0x8001E6A8
int RumbleBoneTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 31 of 57 instructions differ
    // (ours has 2 fewer), starting before the call to CameraStack::top.
    Critter* critter = mAI->mCritter;
    int bone = critter->findBone("m_rumble");
    if (bone) {
        BoneInfo boneInfo;
        critter->getBone(bone, &boneInfo);
        if (boneInfo.mMatrix.mValues[3][1] != 0.0f) {
            Critter* camera = ((Critter*)g_sim->cameraStack->top());
            BoneShakeMessage msg;
            camera->handleMessage(&msg);
        }
    }
    return 3;
}

// Stands, now and then fidgeting
class FidgetTask : public AITask {
public:
    // 0x8003A320: the implicit destructor
    virtual int step();

    /* 0x14 */ int mFrames;
};

// 0x8001E78C
int FidgetTask::step()
{
    CritterAI* ai = mAI;
    switch (mStep) {
    case 0:
        mFrames = 0;
        ai->playAnimAndWait(2);
        mStep++;
        return 3;
    case 1: {
        int result = randomInt(1000);
        if (300 < mFrames++ && result < 10) {
            mStep++;
        }
        return 3;
    }
    case 2:
        ai->playAnim(ai->pickAnimVariant(0xC, 0), 4);
        mStep++;
        return 0;
    case 3:
        if (ai->isAnimDone()) {
            mStep = 0;
            return 0;
        }
        return 3;
    }
    return 1;
}

// Makes the controller answer every message
static inline void takeAllMessagesInline(CritterAI* ai)
{
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
}

// Plays an animation (and answers every message meanwhile)
class PlayAnimTask : public AITask {
public:
    // 0x8003A3F4: the implicit destructor
    virtual int step();

    /* 0x14 */ int mAnim;
};

// 0x8001E89C
int PlayAnimTask::step()
{
    CritterAI* ai = mAI;
    if (mStep == 0) {
        takeAllMessagesInline(ai);
        startAnimTowardsPlayer(ai, mAnim, 5, 1.0f);
        mStep++;
        return 0;
    }
    ai->mIgnoredMessages.clear();
    ai->playAnim(1, 2);
    return 1;
}

// 0x8003A424
// Plays the idle fidget
void startIdleFidget(CritterAI* ai)
{
    ai->addTask(new PlayAnimTask);
}

// Taunts when the player is far away
class TauntTask : public AITask {
public:
    // 0x8003A480: the implicit destructor
    virtual int step();
};

// 0x8001EA60
int TauntTask::step()
{
    Critter* critter = mAI->mCritter;
    if (mStep == 0) {
        if (25.0f < (critter->mPosition - getPlayer()->mPosition).lengthSquared()) {
            startAnimTowardsPlayer(mAI, 0x4A, 5, 1.0f);
        }
        mStep++;
        return 3;
    }
    return 1;
}

// 0x8003A4B0
// Taunts the player if far away
void startTaunt(CritterAI* ai)
{
    ai->addTask(new TauntTask);
}

// Blocks, and hits back when the block is over
class BlockAndHitTask : public AITask {
public:
    // 0x8003A50C: the implicit destructor
    virtual int step();
    virtual int onEvent(const char* msg);
    int blockAnim();  // the block animation for the direction

    /* 0x14 */ int mBlockAttack;  // plays the block as an attack
    /* 0x18 */ float mTimeLeft;
    /* 0x1C */ float mTime;
    /* 0x20 */ int mHitFrom;  // where it was hit from
};

// 0x8003A53C
int BlockAndHitTask::blockAnim()
{
    switch (mHitFrom) {
    case 1:
        return 0xD6;
    case 2:
        return 0xD7;
    case 3:
        return 0xD8;
    case 4:
        return 0xD9;
    }
    return randomInt(100) < 0x32 ? 0xD5 : 0xD4;
}

// 0x8001EB30
int BlockAndHitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0: {
        mTimeLeft = 0.5f;
        if (!critter->isBlocking()) {
            critter->setBlocking(1);
        }
        int anim = ai->pickAnimVariant(0x52, 0);
        if (mBlockAttack != 0) {
            startAnimTowardsPlayer(ai, anim, 2, 1.0f);
        } else {
            ai->rootMotion(anim, 2, 1.0f);
        }
        critter->mAnimPlayer->mBlendTime = 0.0033333336f;
        mStep++;
        return 3;
    }
    case 1:
        if (critter->isBlocking()) {
            mTimeLeft -= ai->Task::mManager->mScaledFrameTime;
            if (mTimeLeft <= 0.0f) {
                critter->setBlocking(0);
                critter->mAIState = 1;
                ai->playAnim(1, 2);
            } else {
                return 3;
            }
        }
        break;
    case 2: {
        mTimeLeft = 0.5f;
        critter->startHitEffect();
        if (mHitFrom == -1) {
            startAnimTowardsPlayer(ai, ai->pickAnimVariant(0xCF, 0), 4, 1.0f);
        } else {
            ai->rootMotion(blockAnim(), 5, 1.0f);
        }
        mStep = 3;
        return 0;
    }
    case 3:
        critter->stopHitEffect();
        mStep = 1;
        return 0;
    }
    return 1;
}

// 0x8003A5C0
int BlockAndHitTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str) {
        if (strcmp(str, "BLOCK") == 0) {
            mStep = 2;
            mHitFrom = -1;
        } else if (strcmp(str, "BLOCK_F") == 0) {
            mStep = 2;
            mHitFrom = 0;
        } else if (strcmp(str, "BLOCK_L") == 0) {
            mStep = 2;
            mHitFrom = 1;
        } else if (strcmp(str, "BLOCK_R") == 0) {
            mStep = 2;
            mHitFrom = 2;
        } else if (strcmp(str, "BLOCK_BL") == 0) {
            mStep = 2;
            mHitFrom = 3;
        } else if (strcmp(str, "BLOCK_BR") == 0) {
            mStep = 2;
            mHitFrom = 4;
        }
    }
    return 1;
}

// 0x8003A6D8
// Blocks for a while
void startBlockAndHit(CritterAI* ai, int attack, float time)
{
    BlockAndHitTask* task = new BlockAndHitTask;
    task->mBlockAttack = attack;
    task->mTime = time;
    task->mTimeLeft = time;
    ai->addTask(task);
}

// Flinches (an animation that answers every message)
class FlinchTask : public AITask {
public:
    // 0x8003A750: the implicit destructor
    virtual int step();
};

// 0x8003A780
void startFlinch(CritterAI* ai)
{
    ai->addTask(new FlinchTask);
}

// 0x8003A7DC
int FlinchTask::step()
{
    CritterAI* ai = mAI;
    if (mStep != 0) {
        return 1;
    }
    startAnimTowardsPlayer(ai, ai->pickAnimVariant(0xCF, 0), 4, 1.0f);
    mStep++;
    return 0;
}

// Blocks, then counters with the "att_block" attack
class BlockCounterTask : public AITask {
public:
    // 0x8003A850: the implicit destructor
    virtual int step();

    /* 0x14 */ int mAttack;
    /* 0x18 */ float mTime;
};

// 0x8001ED74
int BlockCounterTask::step()
{
    CritterAI* ai = mAI;
    if (mStep == 0) {
        startBlockAndHit(ai, mAttack, mTime);
        mStep++;
        return 0;
    }
    if (mStep == 1) {
        takeAllMessagesInline(ai);
        startAttack(1.0f, ai, "att_block", 0);
        mStep++;
        return 0;
    }
    return 1;
}

// 0x8003A880
// Blocks, then counters
void startBlockCounter(float time, CritterAI* ai, int attack)
{
    BlockCounterTask* task = new BlockCounterTask;
    task->mAttack = attack;
    task->mTime = time;
    ai->addTask(task);
}

// Wakes up when the player hits it
class WakeOnHitTask : public AITask {
public:
    // 0x8003A350: the implicit destructor
    virtual int step();
};

// 0x8003A380
int WakeOnHitTask::step()
{
    return 1;
}

// 0x8003A388
// Sends an event to the tasks of the character's node
void sendNodeEvent(CritterAI* ai, const char* event)
{
    WakeOnHitTask* task = new WakeOnHitTask;
    ai->addTask(task);
    sendStackEvent(task->mStack, event);
}

// Gets up after being knocked down
class GetUpTask : public AITask {
public:
    // 0x8003A8F4: the implicit destructor
    virtual int step();
};

// 0x8001EF7C
int GetUpTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        critter->mFlashTime = 10;
        if (critter->mHealth <= 0) {
            ai->startBreakApart();
            break;
        }
        ai->rootMotion(ai->pickAnimVariant(0x70, 0), 4, 1.0f);
        mStep++;
        return 0;
    case 1:
        sendNodeEvent(ai, "WAKE_UP");
        return 3;
    }
    return 1;
}

// Plays an animation, moving with its root motion towards the player
class AnimTowardsPlayerTask : public AITask {
public:
    // 0x8003AA4C: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ int mAnim;
    /* 0x18 */ int mMode;
    /* 0x1C */ float mDistance;  // how far it moves
};

// 0x8001F074
int AnimTowardsPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 55 of 148 instructions differ
    // (ours has 7 more), starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mStep == 0) {
        critter->playAnim(mAnim, mMode);
        mStep = 1;
    }
    if (ai->mCritter->mAnim != mAnim || ai->isAnimDone() || 1 < mStep) {
        ai->playAnim(1, 2);
        return 1;
    }
    Vec vec;
    Vec pos = critter->mPosition;
    Quat rootTurn;
    critter->mAnimPlayer->getRootMotion(critter->getManager()->mScaledFrameTime, &vec, &rootTurn, 0);
    float timeStep = 1.0f / critter->getManager()->mScaledFrameTime * 60.0f;
    Vec move(vec.mX * timeStep * mDistance, vec.mY * timeStep * mDistance, vec.mZ * timeStep * mDistance);
    float heading = getHeading(getPlayer()->mPosition - pos);
    Quat rot;
    int done;
    rot = turnToHeading(heading, critter->mSpecies->mTurnSpeed, critter->getRotation(), &done);
    rootTurn *= rot;
    Mat matrix;
    rootTurn.toMatrix(matrix);
    transformPoint(matrix, move, move);
    ai->CritterController::mVelocity = move;
    ai->moveWithGravity(rootTurn, move, 1, 0);
    return 3;
}

// 0x8003AA80
void AnimTowardsPlayerTask::onSuspend()
{
    sendStackEvent(mStack, "");
}

// 0x8003AA7C
void AnimTowardsPlayerTask::onResume()
{
}

// 0x8003AAAC
// Plays an animation, moving with its root motion towards the player
void startAnimTowardsPlayer(CritterAI* ai, int anim, int mode, float factor)
{
    AnimTowardsPlayerTask* task = new AnimTowardsPlayerTask;
    task->mAnim = anim;
    task->mMode = mode;
    task->mDistance = factor;
    ai->addTask(task);
}

// Runs towards the player, going around it when something is in the way
class RunToPlayerTask : public AITask {
public:
    // 0x8003AB28: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int mStep;
    /* 0x18 */ int mSpeedFactor;
    /* 0x1C */ int unk1C;
    /* 0x20 */ float mRunDist;  // run beyond this distance
    /* 0x24 */ float mStopDist;  // stop at this distance
    /* 0x28 */ char unk28[0x4];
    /* 0x2C */ int mRetryFrames;  // frames before it looks for a way around again
    /* 0x30 */ int mAnim;
};

// 0x8001F2A8
int RunToPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 245 of 535 instructions differ (ours has 5 more), starting before the call
    // to sweepCritter.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    SweepHit hit;
    if (sweepCritter(critter, 0.0f, critter->mPosition, player->mPosition, &hit, 0x10) && hit.mThing != player) {
        if (--mRetryFrames <= 0) {
            Vec delta = critter->mPosition - player->mPosition;
            delta[2] = 0.0f;
            delta = crossProduct(delta, Vec(0.0f, 0.0f, 1.0f));
            scaleToLength(delta, 8.0f);
            bool started = false;
            if ((!sweepCritter(player, 0.0f, player->mPosition, player->mPosition + delta, &hit, 0x10) ||
                 16.0f < (hit.mPoint - player->mPosition).lengthSquared()) &&
                (!sweepCritter(critter, 0.0f, critter->mPosition, player->mPosition + delta, &hit, 0x10) ||
                 16.0f < (hit.mPoint - critter->mPosition).lengthSquared())) {
                started = true;
            } else if ((!sweepCritter(player, 0.0f, player->mPosition, player->mPosition - delta, &hit, 0x10) ||
                        16.0f < (hit.mPoint - player->mPosition).lengthSquared()) &&
                       (!sweepCritter(critter, 0.0f, critter->mPosition, player->mPosition - delta, &hit, 0x10) ||
                        16.0f < (hit.mPoint - critter->mPosition).lengthSquared())) {
                started = true;
                delta = -delta;
            }
            if (started) {
                mAI->mCritter->playAnim(0x2A, 2);
                Vec at(player->mPosition);
                at.mX += delta.mX;
                at.mY += delta.mY;
                at.mZ = delta.mZ + critter->mPosition.mZ;
                ai->walkTo(critter->mSpecies->mRunSpeed, 0.025f, at, 1);
                return 3;
            }
            mRetryFrames = randomInt(5);
        }
        mAI->mCritter->playAnim(1, 2);
        mStep = 0;
        return 3;
    } else {
        if (!critter->mOwner.mList) {
            return 1;
        }
        if (mStep == 0) {
            mAI->mCritter->playAnim(mAnim, 2);
            mStep++;
        }
        if (mStep != 1) {
            return 3;
        }
        Critter* self = mAI->mCritter;
        Vec delta = getPlayer()->mPosition - self->mPosition;
        float distSq = delta.lengthSquared();
        if (distSq <= mStopDist * mStopDist) {
            return 1;
        }
        if (critter->mAnim == 0x28) {
            if (fastSqrt(distSq) > mRunDist) {
                ai->playAnim(0x2A, 2);
            }
            if (critter->mAnim == 0x28) {
                scaleToLength(delta, mAI->mCritter->mSpecies->mWalkSpeed);
                critter->mAnimPlayer->setSpeed(critter->mSpecies->mWalkAnimSpeed);
                goto move;
            }
        }
        scaleToLength(delta, mAI->mCritter->mSpecies->mRunSpeed);
        critter->mAnimPlayer->setSpeed(critter->mSpecies->mRunAnimSpeed);
    move:
        delta *= mSpeedFactor;
        int done;
        Quat rot = mAI->turnAtSpeed(mAI->mCritter->getRotation(), delta, &done);
        ai->CritterController::mVelocity = delta;
        ai->moveWithGravity(rot, delta, 1, 0);
        return 3;
    }
}

// 0x8003AB58
void RunToPlayerTask::onResume()
{
    mAI->mCritter->playAnim(mAnim, 2);
}

// 0x8003AB88
// Runs towards the player
void startRunToPlayer(float run, float stop, CritterAI* ai, int anim, int speed)
{
    RunToPlayerTask* task = new RunToPlayerTask;
    task->mStep = 0;
    task->unk1C = 0;
    task->mSpeedFactor = speed;
    task->mAnim = anim;
    task->mRunDist = run;
    task->mStopDist = stop;
    task->mRetryFrames = randomInt(5);
    ai->addTask(task);
}

// Plays an animation, maybe moving with its root motion
class RootMotionAnimTask : public AITask {
public:
    // 0x8003AC28: the implicit destructor
    virtual int step();

    /* 0x14 */ int mAnim;
    /* 0x18 */ int mSound;
    /* 0x1C */ int mMode;
    /* 0x20 */ int mMovesWithAnim;  // moves with it
};

// 0x8001FAF0
int RootMotionAnimTask::step()
{
    // NON-MATCHING: only offsets or constants differ near the call to AnimPlayer::getRootMotion.
    if (mAnim) {
        CritterAI* ai = mAI;
        Critter* critter = ai->mCritter;
        if (mStep == 0) {
            critter->playAnimWithSound(mAnim, mSound, mMode);
            mStep++;
        }
        if (ai->isAnimDone()) {
            return 1;
        }
        if (mMovesWithAnim) {
            Vec vec;
            Vec pos = critter->mPosition;
            Quat rot;
            critter->mAnimPlayer->getRootMotion(ai->getManager()->mScaledFrameTime, &vec, &rot, 0);
            float timeStep = 0.016666668f / ai->getManager()->mScaledFrameTime;
            Vec vel = vec * timeStep * 60.0f;
            rot *= critter->getRotation();
            Mat matrix;
            rot.toMatrix(matrix);
            transformPoint(matrix, vel, vel);
            ai->CritterController::mVelocity = vel;
            ai->moveWithGravity(rot, vel, 1, 0);
        }
        return 3;
    }
    return 1;
}

// 0x8003AC58
// Plays one of the character's animations by name
void playAnimByName(CritterAI* ai, const char* name, int mode, int move)
{
    Species* species = ai->mCritter->mSpecies;
    RootMotionAnimTask* task = new RootMotionAnimTask;
    task->mAnim = (int)findSpeciesAnim(species, name);
    task->mSound = findSpeciesAnimSound(species, name);
    task->mMode = mode;
    task->mMovesWithAnim = move;
    ai->addTask(task);
}

AttackInfo* findAttack(Species* species, const char* name);  // an attack (jackmain/species.cpp)
void startSwitchSwords(CritterAI* ai, const char* name, int mode, float t, int a);

// Attacks: turns to the player if it may, then plays the attack by name
class AttackTask : public AITask {
public:
    // 0x8003ACF0: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ std::string mAttack;
    /* 0x24 */ float mTime;
    /* 0x28 */ int mTurnsFirst;
};

// 0x8001FC98
void startAttack(float time, CritterAI* ai, const char* name, int turn)
{
    AttackTask* task = new AttackTask;
    task->mAttack = name;
    task->mTurnsFirst = turn;
    ai->addTask(task);
}

// 0x8001FF14
int AttackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (!mTurnsFirst) {
        mStep++;
    }
    switch (mStep) {
    case 0: {
        float rate = critter->mSpecies->mTurnSpeed;
        if (!(!critter->mSpecies->mAnims[0xE2])) {
            ai->playAnim(0xE2, 4);
            rate = fabsf(angleToPlayer(critter)) / (critter->mAnimPlayer->getLength() * ai->Task::mManager->mScaledFrameTime);
        } else {
            ai->playAnim(1, 4);
        }
        if (rate >= critter->mSpecies->mTurnSpeed * 0.5f) {
            ai->facePlayerAhead(rate, 0.0f, 1);
        }
        mStep++;
        return 0;
    }
    case 1: {
        AttackInfo* attack = findAttack(critter->mSpecies, mAttack.c_str());
        critter->mAttackInfo = attack;
        int count = attack ? attack->mTrackPlayer : 0;
        startSwitchSwords(ai, mAttack.c_str(), 4, mTime, count);
        mStep++;
        return 0;
    }
    }
    critter->mAttackInfo = 0;
    return 1;
}

// 0x8003AD5C
void AttackTask::onResume()
{
    mStep = 2;
}

// Attacks with a combo: "<name>_1", "<name>_2", ... while the player is close
class ComboAttackTask : public AITask {
public:
    // 0x8003AD68: the implicit destructor
    virtual int step();

    /* 0x14 */ int mTurn;
    /* 0x18 */ int mMaxAttacks;  // the most attacks
    /* 0x1C */ float mTime;
    /* 0x20 */ char mComboName[0x50];
};

// 0x8002006C
int ComboAttackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (0 < critter2->mHealth) {
        float distSq = (critter2->mPosition - critter->mPosition).lengthSquared();
        if (distSq > 100.0f || (mMaxAttacks && mStep > mMaxAttacks)) {
            critter->mAIState = 1;
            return 1;
        }
        char name[256];
        sprintf(name, "%s_%d", mComboName, ++mStep);
        if (!findSpeciesAnim(critter->mSpecies, name)) {
            return 1;
        }
        startAttack(mTime, ai, name, mTurn);
        return 0;
    }
    return 1;
}

// 0x8003AD98
// Attacks with a combo
void startComboAttack(float time, CritterAI* ai, const char* name, int count, int turn)
{
    ComboAttackTask* task = new ComboAttackTask;
    __typeof__(task->mComboName)& r_unk20 = task->mComboName;
    r_unk20[0] = '\0';
    task->mMaxAttacks = count;
    if (name) {
        strlcpy(r_unk20, name, 0x50);
    } else {
        r_unk20[0] = '\0';
    }
    task->mTime = time;
    task->mTurn = turn;
    ai->addTask(task);
}

// Waits until the player is in reach and in front of a bone
class WaitInReachTask : public AITask {
public:
    // 0x8003AE3C: the implicit destructor
    virtual int step();

    /* 0x14 */ float mAngle;
    /* 0x18 */ const char* mBone;
    /* 0x1C */ float mReach;
};

// 0x80020194
int WaitInReachTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 8 of 75 instructions differ (ours has 2 fewer), starting before the call to
    // playerInBoneAngle.
    Critter* critter = mAI->mCritter;
    float dist = distanceBetween(critter->mPosition, getPlayer()->mPosition);
    if (!(dist > mReach || !playerInBoneAngle(mAngle, critter, mBone, 1))) {
        return 1;
    }
    float time = dist / (getPlayer()->mSpecies->mRunSpeed + 10.0f);
    if (time < 0.1f) {
        time = 0.1f;
    }
    mAI->wait((int)(time * 60.0f), 0);
    return 0;
}

// 0x8003AE6C
// Waits until the player is in reach and in front of a bone
void startWaitInReach(float angle, float reach, CritterAI* ai, const char* bone)
{
    WaitInReachTask* task = new WaitInReachTask;
    task->mReach = reach;
    task->mBone = bone;
    task->mAngle = angle;
    ai->addTask(task);
}

int queueLine(const Vec& a, const Vec& b, const Vec4& c, int d);
extern Vec4 g_greenF;

// Walks (or runs) to a point, stopping at ledges
class WalkToTask : public AITask {
public:
    // 0x8003AEF0: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ Vec mTarget;  // where to
    /* 0x20 */ float mCloseEnough;  // how close is close enough (squared)
    /* 0x24 */ float mSpeed;
    /* 0x28 */ int mAnimBefore;
};

// 0x800202C0
int WalkToTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Species* species = critter->mSpecies;
    Vec pos = mTarget - critter->mPosition;
    pos[2] = 0.0f;
    float distSq = pos.lengthSquared();
    switch (mStep) {
    case 0:
        if (distSq > 100.0f) {
            ai->playAnim(0x2A, 2);
            mSpeed = species->mRunSpeed;
        } else {
            ai->playAnim(0x28, 2);
            mSpeed = species->mWalkSpeed;
        }
        mStep++;
        return 0;
    case 1:
        if (distSq > mCloseEnough) {
            int done;
            Quat rot = critter->getRotation();
            Quat newRot = turnTowards(species->mTurnSpeed, rot, pos, &done);
            Vec forward = critter->localToWorld(Vec(0.0f, mSpeed, 0.0f)) - critter->mPosition;
            forward.mZ = 0.0f;
            queueLine(critter->getCenter(), critter->getCenter() + forward, g_greenF, 1);
            SweepHit hit;
            Vec from = critter->getCenter();
            Vec ahead = critter->getCenter() + forward.normalized() * critter->getRadius();
            if (sweepCritter(critter, critter->getRadius() * 0.75f, from, ahead, &hit, 0x10) != 1) {
                ai->moveWithGravity(newRot, forward, 1, 0);
                return 3;
            }
        }
        mStep++;
        return 0;
    default:
        ai->playAnim(1, 2);
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003AF20
void WalkToTask::onSuspend()
{
    mAnimBefore = mAI->mCritter->mAnim;
}

// 0x8003AF34
void WalkToTask::onResume()
{
    mAI->mCritter->playAnim(mAnimBefore, 2);
}

// 0x8003AF64
// Walks to a point
void startWalkTo(float radiusSq, CritterAI* ai, const Vec& to)
{
    WalkToTask* task = new WalkToTask;
    task->mTarget = to;
    task->mCloseEnough = radiusSq;
    ai->addTask(task);
}

// Runs off sideways (or backwards) during an animation, facing the player
class SidestepTask : public AITask {
public:
    // 0x8003AFF0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mAnim;
};

// 0x800206A8
int SidestepTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 79 of 141 instructions differ
    // (ours has 1 fewer), starting before the call to MovementController::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    getPlayer()->mPosition - critter->mPosition;  // computed and dropped (a compiled-out debug print's argument?)
    if (mStep == 0) {
        ai->playAnim(mAnim, 4);
        mStep++;
    }
    if (!(ai->isAnimDone())) {
        Vec move = -critter->getRotation().getXAxis() * critter->mSpecies->mWalkSpeed;
        if (mAI->mCritter->mAnim == 0xCB) {
            move = -move;
        }
        Quat rot = rotationFromAngles(getHeading(getPlayer()->mPosition - critter->mPosition), 0.0f, 0.0f);
        ai->CritterController::mVelocity = move * 60.0f;
        ai->moveWithGravity(rot, move, 1, 0);
        return 3;
    }
    return 1;
}


// Switches swords during an animation, moving with its root motion
class SwitchSwordsTask : public AITask {
public:
    // 0x8003B020: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int stopHitEffect();
    int switchOver();

    /* 0x14 */ int mAnim;
    /* 0x18 */ int mSound;
    /* 0x1C */ int mMode;
    /* 0x20 */ float mTime;
    /* 0x24 */ int mFacesPlayer;
};

// 0x8003B0A4
int SwitchSwordsTask::switchOver()
{
    Critter* critter = mAI->mCritter;
    AnimPlayer* player = critter->mAnimPlayer;
    if (!player) {
        return 1;
    }
    int anim = critter->mResource;
    int done = 0;
    Vec start = player->getBonePositionAt(player->getTime(), "m_sword_switch", anim);
    if (mAI->isAnimDone() || 0.0f < start.mZ) {
        done = 1;
    }
    return done;
}

// 0x800208DC
int SwitchSwordsTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 88 of 217 instructions differ
    // (ours has 6 fewer), starting before the call to Critter::playAnimWithSound.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (critter->mWeaponTracker && mAnim) {
        if (mStep == 0) {
            critter->mWeaponTracker->forget(-1);
            critter->playAnimWithSound(mAnim, mSound, mMode);
            critter->mAnimPlayer->mBlendTime = ai->Task::mManager->mScaledFrameTime * 10.0f;
            mStep++;
        }
        if (critter->mResource == mAnim) {
            if (!switchOver()) {
                if (critter->mWeaponTracker) {
                    critter->mWeaponTracker->sweepBone(-1, 0);
                    if (critter->mWeaponTracker->getBoneRadius(2) != 0.0f || critter->mWeaponTracker->getBoneRadius(3) != 0.0f) {
                        critter->startHitEffect();
                    } else {
                        critter->stopHitEffect();
                    }
                }
                Vec vec;
                Quat rot;
                critter->mAnimPlayer->getRootMotion(ai->Task::mManager->mScaledFrameTime, &vec, &rot, 0);
                Vec vel = vec * (0.016666668f / ai->Task::mManager->mScaledFrameTime) * 60.0f;
                if (!mFacesPlayer) {
                    rot *= critter->getRotation();
                } else {
                    rot = rotationFromAngles(getHeading(getPlayer()->mPosition - critter->mPosition), 0.0f, 0.0f);
                }
                Mat matrix;
                rot.toMatrix(matrix);
                transformPoint(matrix, vel, vel);
                ai->CritterController::mVelocity = vel;
                ai->moveWithGravity(rot, vel, 1, 0);
                return 3;
            }
        }
        critter->stopHitEffect();
    }
    return 1;
}

// 0x8003B050
void SwitchSwordsTask::onResume()
{
    sendStackEvent(mStack, 0);
}

// 0x8003B078
int SwitchSwordsTask::stopHitEffect()
{
    mAI->mCritter->stopHitEffect();
    return 0;
}

// 0x8003B13C
// Switches swords during an animation by name
void startSwitchSwords(CritterAI* ai, const char* name, int mode, float time, int arg)
{
    Species* species = ai->mCritter->mSpecies;
    SwitchSwordsTask* task = new SwitchSwordsTask;
    task->mAnim = (int)findSpeciesAnim(species, name);
    task->mSound = findSpeciesAnimSound(species, name);
    task->mMode = mode;
    task->mTime = time;
    task->mFacesPlayer = arg;
    ai->addTask(task);
}

// 0x80020C40
// The hunter's weapon hits: objects get a blast, other enemies a big hit
void hunterWeaponHit(Critter* critter, int bone, SweepHit* hit)
{
    // NON-MATCHING: 9 of 100 instructions differ, starting before the call to strcmp.
    Vec pos = bonePos(critter, bone);
    Critter* other = (Critter*)hit->mThing->asCritter();
    if (!other) {
        BlastMessage blast((Critter*)hit->mThing, hit->mPoint);
        hit->mThing->handleMessage(&blast);
        return;
    }
    if (hit->mThing != getPlayer()) {
        Critter* who = (Critter*)hit->mThing->asCritter();
        if (strcmp(who->mSpecies->mName, critter->mSpecies->mName) != 0) {
            hit->mThing->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 0.0f, 1000, -1, 0)));
            return;
        }
    }
    newEnemyWeaponHit(critter, bone, hit);
}

// Gets knocked about (when hit from behind or while not blocking) or blocks
class KnockAboutTask : public AITask {
public:
    // 0x8003A924: the implicit destructor
    virtual int step();
};

// 0x8003A954
void startKnockAbout(CritterAI* ai)
{
    ai->addTask(new KnockAboutTask);
}

// 0x8003A9B0
int KnockAboutTask::step()
{
    // NON-MATCHING: ours has an extra `stw r31, 0x14(r30)`; ours has an extra `addi r9, r9,
    // _vt.14Class_8001D44C@l` near the call to CritterAI::addTask.
    CritterAI* ai = mAI;
    if (mStep != 0) {
        ai->playAnim(ai->pickAnimVariant(1, 1), 2);
    } else {
        mStep = 1;
        KnockedBackTask* task = new KnockedBackTask;
        task->mStep = 0;
        ai->addTask(task);
    }
    return 1;
}

// 0x80020DD0
// The new enemies' messages: hits make them block, stagger or fall; 0x24 plays an animation
void hunterMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            ai->addTask(new GetUpTask);
            break;
        }
        float valueA = getHeading(hit->mPoint - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        if (absValue(radius) < 1.5707964f) {
            if (critter->isBlocking()) {
                sendNodeEvent(ai, "BLOCK");
            } else {
                startBlockAndHit(ai, 1, 0.5f);
            }
        } else {
            if (critter->isBlocking()) {
                critter->setBlocking(0);
            }
            if (!critter->mInvulnerable) {
                critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
            } else {
                critter->setKnockback(hit->mKnockback * 0.25f);
            }
            ai->addTask(new KnockAboutTask);
        }
        break;
    }
    case 0x1D:
    case 0x1E:
    case 0x1F:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    }
}

// Turns back to the player after an animation
class TurnBackTask : public AITask {
public:
    // 0x8003B1E4: the implicit destructor
    virtual int step();
};

// Turns the character to the player, turning on the spot if it has the animation for it
static inline void turnToPlayer(CritterAI* ai, Critter* critter)
{
    float rate = critter->mSpecies->mTurnSpeed;
    if (critter->mSpecies->mAnims[0xE2]) {
        ai->playAnim(0xE2, 4);
        rate = fabsf(angleToPlayer(critter)) / (critter->mAnimPlayer->getLength() * ai->Task::mManager->mScaledFrameTime);
    } else {
        ai->playAnim(1, 4);
    }
    ai->facePlayerAhead(rate, 0.0f, 1);
}

// 0x80021150
int TurnBackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->playAnim(ai->pickAnimVariant(0xC, 1), 4);
        mStep++;
        return 0;
    case 1:
        ai->waitAnim();
        mStep++;
        return 0;
    case 2:
        turnToPlayer(ai, critter);
        mStep = 0;
        return 0;
    }
    return 1;
}

// A camera shake message
struct ShakeMessage {
    ShakeMessage(int frames, float amount) : mType(0x17), unk4(0), mFrames(frames), mAmount(amount) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float mAmount;
};

// Watches a bone of its character and shakes the camera when the bone moves
class BoneShakeWatcher : public Task {
public:
    BoneShakeWatcher(Critter* critter, const char* bone)
        : Task(critter->Task::mManager, 7), mCritter(critter), mBone(bone)
    {
        mFrame = mManager->mFrame + 1;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
    // 0x80039E00
    ~BoneShakeWatcher()
    {
        if (isScheduled()) {
            if (isScheduled()) {  // the original tests it twice
                unlink();
            }
        }
    }
    virtual void update();

    /* 0x18 */ WeakRef<Critter> mCritter;
    /* 0x20 */ const char* mBone;
};

// 0x80039EB4
void BoneShakeWatcher::update()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 32 of 148 instructions differ
    // (ours has 1 more), starting before the call to CameraStack::top.
    if (!mCritter.get() || mCritter->mHealth < 1) {
        return;
    }
    int bone = mCritter->findBone(mBone);
    if (bone) {
        BoneInfo boneInfo;
        mCritter->getBone(bone, &boneInfo);
        if (*(float*)((char*)&boneInfo + 0x58) != 0.0f) {
            Vec delta = ((Critter*)g_sim->cameraStack->top())->getCenter() - mCritter->getCenter();
            float distSq = delta.lengthSquared();
            float clamped = clampValue(distSq, 0.0f, 625.0f);
            float strength = 1.0f - clamped / 625.0f;
            ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, strength * 0.025f)));
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

extern float lbl_803BE39C;
void startHunterFight(CritterAI* ai);

// The hunter
class HunterTask : public AITask {
public:
    // 0x8003B214: the implicit destructor
    // 0x8003B2F8
    HunterTask(CritterAI* ai) : mRumble(ai->mCritter, "m_rumble") {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ BoneShakeWatcher mRumble;
    /* 0x38 */ float mReach;
    /* 0x3C */ int mFought;  // it has been in a fight
};

// 0x8002127C
static void makeHunter(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: 29 of 84 instructions differ (ours has 1 fewer), starting before the call to
    // __14Class_80184D48.
    HunterTask* task = new HunterTask(ai);
    Critter* critter = ai->mCritter;
    if (strlen(arg) == 0) {
        ai->mCritter->unk234 = 0;
    } else {
        ai->mCritter->unk234 = atoi(arg);
    }
    task->mFought = 0;
    task->mReach = 25.0f;
    critter->setFlags(ai->mCritter->mFlags | 0x200);
    ai->addTask(task);
}

// 0x800213CC
int HunterTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, hunterWeaponHit);
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[5] = "R_elbow";
            weapon->mBoneNames[4] = "L_elbow";
            weapon->mBoneNames[14] = "R_shoulder";
            weapon->mBoneNames[15] = "L_shoulder";
        }
        if (mFought) {
            ai->addTask(new TurnBackTask);
        } else {
            ai->addTask(new FidgetTask);
        }
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE39C, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startHunterFight(ai);
        mStep = 0;
        mFought = 1;
        return 0;
    }
    return 3;
}

// 0x8003B3E4
void HunterTask::onResume()
{
}

// 0x8003B3E8
int HunterTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}


// The hunter's fumble: attacks, stumbles, waits, gets up
class HunterFumbleTask : public AITask {
public:
    // 0x8003B438: the implicit destructor
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();
};

// 0x800221EC
int HunterFumbleTask::step()
{
    CritterAI* ai = mAI;
    const char* who = (const char*)ai->mCritter->mSpecies;
    int mode;
    switch (mStep) {
    case 0:
        startAttack(1.0f, ai, "att_combob_1", 0);
        mStep++;
        return 0;
    case 1:
        startAttack(1.0f, ai, "fumble_begin", 0);
        mStep++;
        return 0;
    case 2:
        mode = strcmp(who, "hunter_ultra") ? 3 : 2;
        playAnimByName(ai, "fumble_idle", mode, 1);
        mStep++;
        return 0;
    case 3:
        ai->waitSeconds(5.0f, 1);
        mStep++;
        return 0;
    case 4:
        mode = strcmp(who, "hunter_ultra") ? 3 : 2;
        playAnimByName(ai, "fumble_end", mode, 1);
        mStep++;
        return 0;
    default:
        return 1;
    }
}

// 0x8003B468
void HunterFumbleTask::onResume()
{
}

// 0x8003B46C
void HunterFumbleTask::onSuspend()
{
    sendStackEvent(mStack, "");
}

// The hunter fighting: closes in, turns to the player, then attacks or jumps
class HunterFightTask : public AITask {
public:
    // 0x8003B498: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x80022380
int HunterFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float distSq = (critter2->mPosition - critter->mPosition).lengthSquared();
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (distSq < 25.0f) {
            if (!facesPlayer(180.0f, critter, 0)) {
                turnToPlayer(ai, critter);
            } else {
                mStep++;
            }
            return 0;
        }
        startRunToPlayer(10.0f, 3.5f, ai, 0x28, 1);
        return 3;
    case 1:
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 0x1F);
        if (randomInt(100) < 0x14) {
            ai->addTask(new HunterFumbleTask);
            mStep = 0;
            return 0;
        }
        if (randomInt(1000) < 5 && facesPlayer(90.0f, critter, 0) && !playerSees(90.0f, critter, 0) &&
            (critter2->mAnim == 0x2A || critter2->mAnim == 0x27)) {
            startAttack(1.0f, ai, "att_jump", 0);
            mStep++;
            return 0;
        }
        mStep = 2;
        return 0;
    case 2:
        if ((int)randomInt(100) >= 0x33) {
            startComboAttack(1.0f, ai, "att_comboa", 3, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 3, 1);
        }
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003B4C8
void HunterFightTask::onResume()
{
    mStep = 0;
}

// 0x8003B4D4
int HunterFightTask::onEvent(const char* msg)
{
    const char* str = msg;
    mStep = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 2 : 0;
    return 1;
}

// 0x8003B528
// The hunter fights
void startHunterFight(CritterAI* ai)
{
    ai->addTask(new HunterFightTask);
}

void startShieldBreak(CritterAI* ai);
void startNewZombieDodge(CritterAI* ai);

// 0x80022DA8
// The hunter's messages
void zombieNew1Message(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3:
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            ai->addTask(new GetUpTask);
        } else if (*ai->mBehaviorState == 0) {
            if (hit->mDamage < 0x3C) {
                if (critter->isBlocking()) {
                    sendNodeEvent(ai, "BLOCK");
                } else {
                    startBlockAndHit(ai, 1, 0.5f);
                }
            } else {
                if (!critter->isBlocking()) {
                    ai->playAnim(0x52, 3);
                }
                startShieldBreak(ai);
            }
        } else if (!critter->isBlocking()) {
            if (!critter->mInvulnerable) {
                critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
            } else {
                critter->setKnockback(hit->mKnockback * 0.25f);
            }
            startNewZombieDodge(ai);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    }
}

// A bone of an animation player (its matrix and whether it is overridden)

extern Mat g_zeroMatrix;

// 0x8003B584
// The new zombie's weapon hits
void newZombieWeaponHit(Critter* critter, int arg, SweepHit* hit)
{
    newEnemyWeaponHit(critter, arg, hit);
}

// The new zombie's shield breaks: it stops blocking and its left hand lets go of the shield
class ShieldBreakTask : public AITask {
public:
    // 0x8003B5A4: the implicit destructor
    virtual int step();
};

// 0x80023070
int ShieldBreakTask::step()
{
    // NON-MATCHING: 62 of 706 instructions differ (ours has 4 fewer), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0: {
        ignoreMessageInline(ai, 3);
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 0x1F);
        critter->mFlashTime = 10;
        ai->playAnim(0x70, 4);
        EffectHandle effect;
        CellList cells(getThingCell(critter));
        effect.startNamedSim("characters/zombie_new_1/fx/fx_shieldbreak", &cells, 0,
                       static_cast<EffectHost*>(critter), 0, -1);
        JointState* hand = critter->mAnimPlayer->findJointState("m_hand_l");
        if (hand) {
            static Mat lbl_802CABE0 = hand->mLocal;
            hand->mSetOutside = 1;
            hand->mLocal = g_zeroMatrix;
        }
        *ai->mBehaviorState = 1;
        critter->setBlocking(0);
        mStep++;
        return 0;
    }
    case 1:
        if (critter->mFlashTime < 1) {
            for (int* ignored = ai->mIgnoredMessages.begin(); ignored != ai->mIgnoredMessages.end(); ignored++) {
                if (*ignored == 3) {
                    ai->mIgnoredMessages.erase(ignored);
                    break;
                }
            }
        }
        if (!ai->isAnimDone()) {
            return 3;
        }
        mStep++;
        return 0;
    case 2:
        ai->playAnim(ai->pickAnimVariant(1, 1), 4);
        ai->waitSeconds(0.5f, 0);
        mStep++;
        return 0;
    }
    ai->mIgnoredMessages.clear();
    return 1;
}

// 0x8003B5D4
// The new zombie's shield breaks
void startShieldBreak(CritterAI* ai)
{
    ai->addTask(new ShieldBreakTask);
}

void newZombieWeaponHit(Critter* c, int a, SweepHit* hit);
void startNewZombieFight(CritterAI* ai);

// The new zombie (with a shield)
class NewZombieTask : public AITask {
public:
    // 0x8003B630: the implicit destructor
    virtual int step();
    virtual int onEvent(const char* msg);

    /* 0x14 */ float mReach;
    /* 0x18 */ int mShieldBroken;  // its shield is broken
};

// 0x80023B78
int NewZombieTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, newZombieWeaponHit);
            weapon->mBoneNames[2] = "m_hand_l";
            weapon->mBoneNames[3] = "m_hand_r";
            weapon->mBoneNames[9] = "m_swordtip_L";
            weapon->mBoneNames[10] = "m_swordtip_R";
            weapon->mBoneNames[0] = "L_toe";
            weapon->mBoneNames[1] = "R_toe";
        }
        ai->addTask(new FidgetTask);
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(360.0f, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startNewZombieFight(ai);
        mStep = 0;
        return 0;
    }
    return 3;
}

// 0x8003B660
int NewZombieTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}

// 0x8003B6B0
void makeZombieNew1(CritterAI* ai, const char* arg)
{
    NewZombieTask* m = new NewZombieTask;  // real (assert)
    m->mShieldBroken = 0;
    ELEM_ASSERT(2489, m);
    if (strlen(arg) != 0) {
        m->mReach = atof(arg);
    } else {
        m->mReach = 25.0f;
    }
    ai->mBehaviorState = &m->mShieldBroken;
    ai->addTask(m);
}

// The new zombie fighting: closes in, then attacks or blocks
class NewZombieFightTask : public AITask {
public:
    // 0x8003B78C: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x8002494C
int NewZombieFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (mStep) {
    case 0: {
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            mStep++;
        } else {
            startRunToPlayer(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    }
    case 1: {
        int* blocked = ai->mBehaviorState;
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        if ((int)randomInt(100) < 0x32) {
            startComboAttack(1.0f, ai, "att_comboa", 0, 1);
        } else if (*blocked == 0) {
            startComboAttack(1.0f, ai, "att_block", 0, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 0, 1);
        }
        mStep++;
        return 0;
    }
    case 3: {
        startAnimTowardsPlayer(ai, 1, 2, 1.0f);
        mStep++;
        return 2;
    }
    case 4:
        ai->waitSeconds(1.0f, 1);
        mStep++;
        return 0;
    case 5:
        ai->dropOthers();
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003B7BC
void NewZombieFightTask::onResume()
{
    mStep = 0;
}

// 0x8003B7C8
int NewZombieFightTask::onEvent(const char* msg)
{
    mStep = 0;
    return 1;
}

// 0x8003B7D8
// The new zombie fights
void startNewZombieFight(CritterAI* ai)
{
    ai->addTask(new NewZombieFightTask);
}

// The new zombie dodging: gets knocked about, dodges, then attacks
class NewZombieDodgeTask : public AITask {
public:
    // 0x8003B834: the implicit destructor
    virtual int step();
};

// 0x800251C0
int NewZombieDodgeTask::step()
{
    CritterAI* ai = mAI;
    char unused[40];  // 40 bytes of the original's frame that no instruction touches; what they were is unknown
    if (mStep == 0) {
        ai->addTask(new KnockAboutTask);
        mStep++;
        return 1;
    }
    if (mStep == 1) {
        if ((int)randomInt(100) < 0x32) {
            dodgeLeft(ai);
        } else {
            dodgeRight(ai);
        }
        mStep++;
        return 0;
    }
    if (mStep == 2) {
        if ((int)randomInt(100) > 0x32) {
            startComboAttack(1.0f, ai, "att_comboa", 0, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 0, 1);
        }
        mStep++;
        return 0;
    }
    ai->mIgnoredMessages.clear();
    return 1;
}

// 0x8003B864
// The new zombie dodges
void startNewZombieDodge(CritterAI* ai)
{
    ai->addTask(new NewZombieDodgeTask);
}

// Asks the player whether it may block (message 0x2D)
struct MayBlockQuestion {
    MayBlockQuestion(Critter* from, int* answer) : mType(0x2D), mFrom(from), mAnswer(answer) {}

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ int* mAnswer;
};

// Blocks, if the player is close or lets it
class NewZombieBlockTask : public AITask {
public:
    // 0x8003B8C0: the implicit destructor
    virtual int step();
};

// 0x80025398
int NewZombieBlockTask::step()
{
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (!(critter->mAIState == 4 || 8 == critter->mAIState)) {
        Vec delta = player->mPosition - critter->mPosition;
        float distSq = delta.lengthSquared();
        if (mStep != 0) {
            return 1;
        }
        if (*ai->mBehaviorState != 0) {
            return 1;
        }
        if (!(distSq < 9.0f)) {
            int mayBlock = *ai->mBehaviorState;
            getPlayer()->handleMessage(tempPtr(MayBlockQuestion(critter, &mayBlock)));
            if (!mayBlock) {
                goto done;
            }
        }
        {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        mStep++;
        return 0;
    }
    return 1;
}

// 0x8002550C
// The third new zombie's weapon hits: its slam shakes the camera, the ground gets a blast,
// other enemies a big hit
void bigHitOthers(Critter* critter, int arg, SweepHit* hit)
{
    AttackInfo* atk = (AttackInfo*)critter->mAttackInfo;
    EffectHandle effect;
    Mat matrix;
    makeTranslation(matrix, hit->mPoint);
    if (atk && atk->mAnimName && strcmp(atk->mAnimName, "att_combob_1") == 0) {
        float distSq = (((Critter*)g_sim->cameraStack->top())->getCenter() - critter->getCenter()).lengthSquared();
        float time = clampValue(distSq, 0.0f, 625.0f);
        float factor = 1.0f - time / 625.0f;
        ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, factor * 0.25f)));
    }
    if (!hit->mThing->asCritter()) {
        {
            CellList cells(getThingCell(critter));
            effect.startNamedSim("characters/zombie_new_3/fx/fx_ground_hit", &cells, 1, 0, &matrix, -1);
        }
        hit->mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit->mThing, hit->mPoint)));
        return;
    }
    {
        CellList cells(getThingCell(critter));
        effect.startNamedSim("characters/jack3/fx/fx_spark_blade", &cells, 1, 0, &matrix, -1);
    }
    if (hit->mThing != getPlayer()) {
        Critter* who = (Critter*)hit->mThing->asCritter();
        if (strcmp(who->mSpecies->mName, critter->mSpecies->mName) != 0) {
            hit->mThing->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 0.0f, 1000, -1, 0)));
            return;
        }
    }
    newEnemyWeaponHit(critter, arg, hit);
}

// 0x80025978
// The third new zombie's messages
void zombieNew3Message(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            ai->addTask(new GetUpTask);
            break;
        }
        float valueA = getHeading(hit->mPoint - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        if (absValue(radius) < 1.5707964f) {
            if (critter->isBlocking()) {
                sendNodeEvent(ai, "BLOCK");
            } else {
                startBlockAndHit(ai, 1, 0.5f);
            }
        } else {
            if (critter->isBlocking()) {
                critter->setBlocking(0);
            }
            if (!critter->mInvulnerable) {
                critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
                critter->setKnockback(hit->mKnockback);
            } else {
                critter->setKnockback(hit->mKnockback * 0.25f);
            }
            ai->addTask(new KnockAboutTask);
        }
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    }
}

extern float lbl_803BE3A4;
void startNewZombie3Fight(CritterAI* ai);

// The third new zombie
class NewZombie3Task : public AITask {
public:
    // 0x8003B8F0: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ float mReach;
};

// 0x80025CF8
int NewZombie3Task::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, bigHitOthers);
            weapon->mBoneNames[3] = "m_hand_r";
            weapon->mBoneNames[9] = "m_swordtip";
        }
        ai->addTask(new FidgetTask);
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE3A4, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startNewZombie3Fight(ai);
        mStep = 0;
        return 0;
    }
    return 3;
}

// 0x8003B920
void NewZombie3Task::onResume()
{
}

// 0x8003B924
int NewZombie3Task::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}

// 0x8003B974
void makeZombieNew3(CritterAI* ai, const char* arg)
{
    NewZombie3Task* task = new NewZombie3Task;
    if (strlen(arg) != 0) {
        task->mReach = atof(arg);
    } else {
        task->mReach = 25.0f;
    }
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x200);
    ai->addTask(task);
}

// The third new zombie fighting: closes in, then attacks with one of three combos
class NewZombie3FightTask : public AITask {
public:
    // 0x8003BA10: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x80026278
int NewZombie3FightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 5.0f) {
            mStep++;
        } else {
            startRunToPlayer(10.0f, 3.5f, ai, 0x28, 1);
        }
        return 3;
    case 1:
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 0x1F);
        int result = randomInt(100);
        if (!(result < 0x43)) {
            startAttack(1.0f, ai, "att_comboa_1", 0);
        } else {
            if (result >= 0x22) {
                startAttack(1.0f, ai, "att_combob_1", 0);
            } else {
                startAttack(1.0f, ai, "att_comboc_1", 0);
            }
        }
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003BA40
void NewZombie3FightTask::onResume()
{
    mStep = 0;
}

// 0x8003BA4C
int NewZombie3FightTask::onEvent(const char* msg)
{
    const char* str = msg;
    mStep = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// 0x8003BAA0
// The third new zombie fights
void startNewZombie3Fight(CritterAI* ai)
{
    ai->addTask(new NewZombie3FightTask);
}

// 0x80026A98
// Mad Jack's weapon hits the player: sparks, and a hit (or a knockdown with a push)
void madJackWeaponHit(Critter* critter, int bone, SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 61 of 293 instructions differ,
    // starting before the call to makeTranslation.
    Vec pos = bonePos(critter, bone);
    if ((Critter*)hit->mThing->asCritter() != getPlayer()) {
        return;
    }
    float amount = 0.0f;
    Mat matrix;
    makeTranslation(matrix, hit->mPoint);
    EffectHandle effect;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    const char* name = names[randomInt(0, 4)];
    {
        CellList cells(getThingCell(critter));
        effect.startNamedSim(name, &cells, 1, 0, &matrix, -1);
    }
    if (critter->mAIState & 0x20) {
        amount = 1.0f;
    }
    int damage = getSpeciesDamage(critter->mSpecies);
    if (critter->mAIState & 0x20) {
        Vec delta = (getPlayer()->mPosition - critter->mPosition).normalized();
        Vec push = delta * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        getPlayer()->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, amount, damage, -1, 0)));
        getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
    } else {
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, amount, damage, -1, 0)));
    }
}

// 0x80026F2C
// Finds the living Mad Jack machine near the character
Critter* findMadJackMachine(CritterAI* ai)
{
    Critter* critter = ai->mCritter;
    BoxTreeLeafVector found(0);
    int count = findThingsInSphere((BoxTree*)g_sim->things, critter->mPosition, 200.0f, found);
    for (int i = 0; i < count; i++) {
        Thing* thing = (Thing*)found[i];
        Critter* critter2 = (Critter*)thing->asCritter();
        if (critter2 && 0 < critter2->mHealth && strcmp(critter2->mSpecies->mName, "madjackmachine") == 0) {
            return critter2;
        }
    }
    return 0;
}

extern SharedVarHandle g_spawnMadJack;  // "spawnMadJack"
void startMadJackDodge(CritterAI* ai);

// 0x8002706C
// Mad Jack's messages: dodges arrows, blocks hits in the direction they come from, sometimes
// gets hit (and tells the machine when he dies), dodges the player's attacks
void madJackMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: 10 of 315 instructions differ, starting before the call to randomInt.
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            ai->addTask(new GetUpTask);
            break;
        }
        float heading = getHeading(hit->mPoint - critter->mPosition);
        float facing = getHeading(critter->getRotation());
        float angle = wrapValue(heading - facing, -3.1415927f, 3.1415927f);
        if (critter->isBlocking()) {
            if (randomInt(100) < 10 && 0x14 < hit->mDamage) {
                critter->setBlocking(0);
            } else {
                const char* name;
                if (absValue(angle) < 0.7853982f) {
                    name = "BLOCK_F";
                } else if (absValue(angle) < 2.3561945f) {
                    name = angle > 0.0f ? "BLOCK_L" : "BLOCK_R";
                } else {
                    name = angle > 0.0f ? "BLOCK_BL" : "BLOCK_BR";
                }
                sendNodeEvent(ai, name);
                break;
            }
        } else {
            startBlockAndHit(ai, 0, 0.5f);
            break;
        }
        if (critter->isBlocking()) {
            critter->setBlocking(0);
        }
        if (!critter->mInvulnerable) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            critter->setKnockback(hit->mKnockback);
            if (critter->mHealth < 1) {
                Critter* machine = findMadJackMachine(ai);
                machine->handleMessage(tempPtr(SenderMessage(0x30, critter)));
                g_spawnMadJack.set(0.0f);
            }
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        startMadJackDodge(ai);
        break;
    }
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    case 0x2E: {
        int mayBlock = 0;
        getPlayer()->handleMessage(tempPtr(MayBlockQuestion(ai->mCritter, &mayBlock)));
        if (mayBlock && randomInt(100) < 0x28) {
            int anim = getPlayer()->mAnim;
            if (anim == 200) {
                dodgeLeft(ai);
            } else if (anim == 199) {
                dodgeRight(ai);
            } else if (anim == 0xC9) {
                dodgeBack(ai);
            }
        }
        break;
    }
    case 0x1F: {
        const ThrownAtMessage* thrown = (const ThrownAtMessage*)msg;
        if (critter->mAIState != 0 && thrown->mWeapon && strcmp(thrown->mWeapon, "arrow") == 0 &&
            ((int)randomInt(100) < 0x32 || !dodgeLeft(ai))) {
            dodgeRight(ai);
        }
        break;
    }
    }
}

void startMadJackFight(CritterAI* ai);

// Mad Jack
class MadJackTask : public AITask {
public:
    // 0x8003BAFC: the implicit destructor
    virtual int step();
    virtual int onEvent(const char* msg);

    /* 0x14 */ float mReach;
};

// 0x80027558
int MadJackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, madJackWeaponHit);
            weapon->mBoneNames[9] = "m_swordtip";
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[0] = "L_toe";
            weapon->mBoneNames[1] = "R_toe";
        }
        ai->addTask(new FidgetTask);
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(360.0f, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startMadJackFight(ai);
        mStep = 0;
        return 0;
    }
    return 3;
}

// 0x8003BB2C
int MadJackTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}

// 0x8003BB7C
void makeMadJack(CritterAI* ai, const char* arg)
{
    MadJackTask* task = new MadJackTask;
    if (strlen(arg) != 0) {
        task->mReach = atof(arg);
    } else {
        task->mReach = 50.0f;
    }
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x200);
    ai->addTask(task);
}

// Jumps away from a point (forwards, sideways or back, by where it is)
class JumpAwayTask : public AITask {
public:
    // 0x8003BC18: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ Vec mFrom;  // from where
};

// 0x80028118
int JumpAwayTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mStep == 0) {
        critter->startHitEffect();
        float valueA = getHeading(mFrom - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        if (absValue(radius) < 0.7853982f) {
            if (randomInt(100) < 0x32) {
                ai->rootMotion(0xD5, 5, 1.0f);
            } else {
                ai->rootMotion(0xD4, 5, 1.0f);
            }
        } else if (absValue(radius) < 2.3561945f) {
            if (radius > 0.0f) {
                ai->rootMotion(0xD6, 5, 1.0f);
            } else {
                ai->rootMotion(0xD7, 5, 1.0f);
            }
        } else if (radius > 0.0f) {
            ai->rootMotion(0xD8, 5, 1.0f);
        } else {
            ai->rootMotion(0xD9, 5, 1.0f);
        }
        mStep++;
        return 0;
    }
    critter->stopHitEffect();
    return 1;
}

// 0x8003BC48
void JumpAwayTask::onResume()
{
    mStep = 0;
}

// 0x8003BC54
int JumpAwayTask::onEvent(const char* msg)
{
    mStep = 0;
    return 1;
}

// Mad Jack fighting: closes in, attacks with a combo of one to three hits, dodges
class MadJackFightTask : public AITask {
public:
    // 0x8003BC64: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x800282FC
int MadJackFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (mStep) {
    case 0: {
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            mStep++;
        } else {
            startRunToPlayer(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    }
    case 1: {
        int result = randomInt(100);
        int count = randomInt(3) + 1;
        if (!(result < 0x4C)) {
            startComboAttack(1.0f, ai, "att_comboa", count, 1);
        } else {
            if (0x32 < result) {
                startComboAttack(1.0f, ai, "att_combob", count, 1);
            } else if (result >= 0x1A) {
                startComboAttack(1.0f, ai, "att_comboc", count, 1);
            } else {
                startComboAttack(1.0f, ai, "att_combod", count, 1);
            }
        }
        if (count >= 2) {
            mStep++;
        } else {
            mStep = 0;
        }
        return 0;
    }
    case 2:
        mStep = 3;
        if (dist < 3.0f) {
            dodgeBack(ai);
            return 0;
        }
        // fall through
    case 3:
        if ((int)randomInt(100) < 0x32) {
            dodgeLeft(ai);
        } else {
            dodgeRight(ai);
        }
        mStep = 0;
        return 0;
    case 4:
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ai->playAnim(10, 2);
        ai->wait(300, 0);
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003BC94
void MadJackFightTask::onResume()
{
    mStep = 0;
}

// 0x8003BCA0
int MadJackFightTask::onEvent(const char* msg)
{
    mStep = 0;
    return 1;
}

// 0x8003BCB0
// Mad Jack fights
void startMadJackFight(CritterAI* ai)
{
    ai->addTask(new MadJackFightTask);
}

// Mad Jack dodging: gets knocked about, dodges, then attacks with a four-hit combo
class MadJackDodgeTask : public AITask {
public:
    // 0x8003BD0C: the implicit destructor
    virtual int step();
};

// 0x800289F0
int MadJackDodgeTask::step()
{
    CritterAI* ai = mAI;
    if (mStep == 0) {
        ai->addTask(new KnockAboutTask);
        mStep++;
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 3);
        return 0;
    } else if (mStep == 1) {
        if ((int)randomInt(100) < 0x32) {
            dodgeLeft(ai);
        } else {
            dodgeRight(ai);
        }
        mStep++;
        return 0;
    } else if (mStep == 2) {
        int result = randomInt(100);
        int index = 4;
        if (result >= 0x4C) {
            startComboAttack(1.0f, ai, "att_comboa", index, 1);
        } else {
            if (0x32 < result) {
                startComboAttack(1.0f, ai, "att_combob", index, 1);
            } else if (0x19 < result) {
                startComboAttack(1.0f, ai, "att_comboc", index, 1);
            } else {
                startComboAttack(1.0f, ai, "att_combod", index, 1);
            }
        }
        mStep++;
    }
    ai->mIgnoredMessages.clear();
    return 1;
}

// 0x8003BD3C
// Mad Jack dodges
void startMadJackDodge(CritterAI* ai)
{
    ai->addTask(new MadJackDodgeTask);
}

// Blocks, if the player is close or lets it
class MadJackBlockTask : public AITask {
public:
    // 0x8003BD98: the implicit destructor
    virtual int step();
};

// 0x800290BC
int MadJackBlockTask::step()
{
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (!(critter->mAIState == 4 || critter->mAIState == 8 || critter->mAIState == 0x80)) {
        Vec delta = player->mPosition - critter->mPosition;
        float distSq = delta.lengthSquared();
        if (mStep != 0) {
            return 1;
        }
        if (!(distSq < 9.0f)) {
            int mayBlock = mStep;
            getPlayer()->handleMessage(tempPtr(MayBlockQuestion(critter, &mayBlock)));
            if (!mayBlock) {
                goto done;
            }
        }
        {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        mStep++;
        return 0;
    }
    return 1;
}

void startDeathAnim(CritterAI* ai);

// 0x80029228
// The scotsman's messages: hits knock him about (or kill him), he sometimes dodges the
// player's attacks
void scotsmanMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: only offsets or constants differ near the call to randomInt.
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            ai->addTask(new GetUpTask);
            return;
        }
        float heading = getHeading(hit->mPoint - critter->mPosition);
        float facing = getHeading(critter->getRotation());
        float angle = wrapValue(heading - facing, -3.1415927f, 3.1415927f);
        if (critter->isBlocking()) {
            critter->setBlocking(0);
        }
        if (!critter->mInvulnerable) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            critter->setKnockback(hit->mKnockback);
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        if (critter->mHealth < 1) {
            startDeathAnim(ai);
            return;
        }
        ai->addTask(new KnockAboutTask);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    case 0x2E: {
        int mayBlock = 0;
        getPlayer()->handleMessage(tempPtr(MayBlockQuestion(ai->mCritter, &mayBlock)));
        if (mayBlock && randomInt(100) < 0x14) {
            int anim = getPlayer()->mAnim;
            if (anim == 200) {
                dodgeLeft(ai);
            } else if (anim == 199) {
                dodgeRight(ai);
            }
        }
        break;
    }
    }
}

void scotsmanWeaponHit(Critter* c, int a, SweepHit* hit);
void startScotsmanFight(CritterAI* ai);

// 0x8003BDC8
// The scotsman's weapon hits
void scotsmanWeaponHit(Critter* critter, int arg, SweepHit* hit)
{
    newEnemyWeaponHit(critter, arg, hit);
}

// The scotsman
class ScotsmanTask : public AITask {
public:
    // 0x8003BDE8: the implicit destructor
    virtual int step();
    virtual int onEvent(const char* msg);

    /* 0x14 */ int mStep;
    /* 0x18 */ float mReach;
};

// 0x80029578
int ScotsmanTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, scotsmanWeaponHit);
            weapon->mBoneNames[9] = "m_swordtip";
            weapon->mBoneNames[10] = "m_gun";
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[0] = "L_toe";
            weapon->mBoneNames[1] = "R_toe";
            weapon->mBoneNames[8] = "head";
            weapon->mBoneNames[13] = "breathing";
        }
        ai->addTask(new FidgetTask);
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE39C, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startScotsmanFight(ai);
        mStep = 0;
        return 0;
    }
    return 3;
}

// 0x8003BE18
int ScotsmanTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}

// 0x8003BE68
void makeScotsmanNew(CritterAI* ai, const char* arg)
{
    ScotsmanTask* task = new ScotsmanTask;
    task->mStep = 0;
    if (strlen(arg) != 0) {
        task->mReach = atof(arg);
    } else {
        task->mReach = 25.0f;
    }
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x200);
    ai->addTask(task);
}

// The scotsman fighting: closes in, attacks with a combo of one to three hits, dodges
class ScotsmanFightTask : public AITask {
public:
    // 0x8003BF08: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x8002A770
int ScotsmanFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            mStep++;
        } else {
            startRunToPlayer(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        int result = randomInt(100);
        int count = randomInt(3) + 1;
        if (result >= 0x4C) {
            startComboAttack(1.0f, ai, "att_comboa", count, 1);
        } else {
            if (0x32 < result) {
                startComboAttack(1.0f, ai, "att_combob", count, 1);
            }
        }
        if (count >= 2) {
            mStep++;
        } else {
            mStep = 0;
        }
        return 0;
    }
    case 3:
        if ((int)randomInt(100) < 0x32) {
            dodgeLeft(ai);
        } else {
            dodgeRight(ai);
        }
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003BF38
void ScotsmanFightTask::onResume()
{
    mStep = 0;
}

// 0x8003BF44
int ScotsmanFightTask::onEvent(const char* msg)
{
    const char* str = msg;
    mStep = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// 0x8003BF98
// The scotsman fights
void startScotsmanFight(CritterAI* ai)
{
    ai->addTask(new ScotsmanFightTask);
}

// Plays the death animation (answering no messages), then goes
class DeathAnimTask : public AITask {
public:
    // 0x8003BFF4: the implicit destructor
    virtual int step();
};

// 0x8002AAA4
int DeathAnimTask::step()
{
    CritterAI* ai = mAI;
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
    if (mStep == 0) {
        ai->playAnim(0x67, 4);
        mStep++;
        return 0;
    }
    if (!ai->isAnimDone()) {
        return 3;
    }
    ai->mCritter->despawn(0);
    return 1;
}

// 0x8003C024
// Dies
void startDeathAnim(CritterAI* ai)
{
    ai->addTask(new DeathAnimTask);
}

// Blocks, if the player is close or lets it
class ScotsmanBlockTask : public AITask {
public:
    // 0x8003C080: the implicit destructor
    virtual int step();
};

// 0x8002AC7C
int ScotsmanBlockTask::step()
{
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (!(critter->mAIState == 4 || critter->mAIState == 8 || critter->mAIState == 0x80)) {
        Vec delta = player->mPosition - critter->mPosition;
        float distSq = delta.lengthSquared();
        if (mStep != 0) {
            return 1;
        }
        if (!(distSq < 9.0f)) {
            int mayBlock = mStep;
            getPlayer()->handleMessage(tempPtr(MayBlockQuestion(critter, &mayBlock)));
            if (!mayBlock) {
                goto done;
            }
        }
        {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        mStep++;
        return 0;
    }
    return 1;
}

// 0x8002ADE8
// The new sword minion's weapon hits the player: sparks, a knockdown if the attack does it,
// and a hit (with a push unless the attack doesn't push or the player blocks)
void swordMinionWeaponHit(Critter* critter, int bone, SweepHit* hit)
{
    // NON-MATCHING: 80 of 299 instructions differ (ours has 3 more), starting before the call to
    // makeTranslation.
    Vec pos = bonePos(critter, bone);
    if ((Critter*)hit->mThing->asCritter() != getPlayer()) {
        return;
    }
    float amount = 0.0f;
    AttackInfo* atk = (AttackInfo*)critter->mAttackInfo;
    Mat matrix;
    makeTranslation(matrix, hit->mPoint);
    EffectHandle effect;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    const char* name = names[randomInt(0, 4)];
    {
        CellList cells(getThingCell(critter));
        effect.startNamedSim(name, &cells, 1, 0, &matrix, -1);
    }
    int damage = atk->mDamage;
    if (atk->mUnblockable) {
        getPlayer()->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
    }
    if (atk->mKnockdown && !getPlayer()->isBlocking()) {
        Vec delta = (getPlayer()->mPosition - critter->mPosition).normalized();
        Vec push = delta * 8.0f + Vec(0.0f, 0.0f, fastSqrt(200.0f));
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, Vec(hit->mPoint), amount, damage, -1, 0)));
        getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
    } else {
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, amount, damage, -1, 0)));
    }
}

void startSwordMinionDodge(CritterAI* ai);
void startSwordMinionHit(CritterAI* ai);

// 0x8002B288
// The new sword minion's messages: blocks hits from the front (or gets hit hard), sometimes
// dodges, dodges arrows
void minionNewSwordMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            ai->addTask(new GetUpTask);
            break;
        }
        float valueA = getHeading(hit->mPoint - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        int* state = ai->mBehaviorState;
        if (absValue(radius) < 0.7853982f) {
            if (critter->isBlocking()) {
                if (0x3C < hit->mDamage) {
                    startSwordMinionDodge(ai);
                    return;
                }
                sendNodeEvent(ai, "BLOCK");
                return;
            }
            if (state[10] == 0 && randomInt(100) < 5) {
                startBlockAndHit(ai, 1, 1.0f);
                return;
            }
        }
        if (critter->isBlocking()) {
            critter->setBlocking(0);
        }
        if (!critter->mInvulnerable) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            critter->setKnockback(hit->mKnockback);
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        startSwordMinionHit(ai);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    case 0x1F: {
        const ThrownAtMessage* thrown = (const ThrownAtMessage*)msg;
        if (critter->mAIState != 0 && thrown->mWeapon && strcmp(thrown->mWeapon, "arrow") == 0 &&
            ((int)randomInt(100) < 0x32 || !dodgeLeft(ai))) {
            dodgeRight(ai);
        }
        break;
    }
    }
}

// The new sword minion's state, which its behaviours reach through the controller
struct SwordMinionState {
    SwordMinionState(TaskManager* const& manager) : mHitsInRow(0), mTimer(manager, 5), mDodged(0) {}
    ~SwordMinionState() { mTimer.stopTimer(); }

    /* 0x00 */ int mHitsInRow;  // hits taken in a row
    /* 0x04 */ FrameTimer mTimer;
    /* 0x28 */ int mDodged;  // it has dodged
};

// The new sword minion
class SwordMinionTask : public AITask {
public:
    // 0x8003C0B0: the implicit destructor
    // 0x8003C1AC
    SwordMinionTask(CritterAI* ai) : mSplashes(ai), mState(ai->Task::mManager) {}
    virtual int step();
    virtual int onEvent(const char* msg);

    /* 0x14 */ WadeTask mSplashes;
    /* 0x48 */ SwordMinionState mState;
    /* 0x74 */ float mReach;
};

// 0x8002B674
void makeMinionNewSword(CritterAI* ai, const char* arg)
{
    SwordMinionTask* task = new SwordMinionTask(ai);
    if (strlen(arg) != 0) {
        task->mReach = atof(arg);
    } else {
        task->mReach = 25.0f;
    }
    ai->addTask(task);
}

void startSwordMinionFight(CritterAI* ai);

// 0x8002B7C0
int SwordMinionTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        if (!ai->mBehaviorState) {
            ai->mBehaviorState = (int*)&mState;
        }
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, swordMinionWeaponHit);
            weapon->mBoneNames[2] = "m_gun_L";
            weapon->mBoneNames[3] = "m_gun_R";
            weapon->mBoneNames[9] = "m_swordtip_L";
            weapon->mBoneNames[10] = "m_swordtip_R";
            weapon->mBoneNames[0] = "L_toe";
            weapon->mBoneNames[1] = "R_toe";
        }
        ai->addTask(new FidgetTask);
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(360.0f, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startSwordMinionFight(ai);
        mStep = 0;
        return 0;
    }
    return 3;
}

// 0x8003C2B8
int SwordMinionTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}

// The new sword minion fighting: closes in, attacks with a combo of two or three hits, dodges
class SwordMinionFightTask : public AITask {
public:
    // 0x8003C308: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x8002C5A8
int SwordMinionFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            mStep++;
        } else {
            startRunToPlayer(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        int result = randomInt(100);
        int count = randomInt(2) + 2;
        if (result >= 0x33) {
            startComboAttack(1.0f, ai, "att_comboa", count, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", count, 1);
        }
        mStep++;
        return 0;
    }
    case 2:
        if (!dodgeLeft(ai) && !dodgeRight(ai)) {
            dodgeBack(ai);
        }
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003C338
void SwordMinionFightTask::onResume()
{
}

// 0x8003C33C
int SwordMinionFightTask::onEvent(const char* msg)
{
    mStep = 0;
    return 1;
}

// 0x8003C34C
// The new sword minion fights
void startSwordMinionFight(CritterAI* ai)
{
    ai->addTask(new SwordMinionFightTask);
}

// The new sword minion gets hit: after four hits in a row it stops answering and dodges, then
// attacks
class SwordMinionHitTask : public AITask {
public:
    // 0x8003C3A8: the implicit destructor
    virtual int step();
};

// 0x8002CD40
int SwordMinionHitTask::step()
{
    CritterAI* ai = mAI;
    SwordMinionState* state = (SwordMinionState*)ai->mBehaviorState;
    if (mStep == 0) {
        FrameTimer& timer = state->mTimer;
        if (timer.mState == 3) {
            state->mHitsInRow = 0;
            timer.stopTimer();
        }
        timer.startTimer(2.0f);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        if (ai->mCritter->mHealth < 1) {
            timer.stopTimer();
        }
        ai->addTask(new KnockAboutTask);
        if (++state->mHitsInRow >= 4) {
            ai->mIgnoredMessages.clear();
            ai->mIgnoredMessages.push_back(-1);
            state->mHitsInRow = 0;
            mStep++;
            return 0;
        }
        return 1;
    } else if (mStep == 1) {
        if (0x32 > (int)randomInt(100) || !dodgeLeft(ai)) {
            dodgeRight(ai);
        }
        mStep++;
        return 0;
    } else if (mStep == 2) {
        if (!((int)randomInt(100) < 0x33)) {
            startComboAttack(1.0f, ai, "att_comboa", 0, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 0, 1);
        }
        mStep++;
        return 0;
    } else {
        ai->mIgnoredMessages.clear();
        return 1;
    }
}

// 0x8003C3D8
// The new sword minion gets hit
void startSwordMinionHit(CritterAI* ai)
{
    ai->addTask(new SwordMinionHitTask);
}

// Blocks, if the player is close (or lets it) and in front
class SwordMinionBlockTask : public AITask {
public:
    // 0x8003C434: the implicit destructor
    virtual int step();
};

// 0x8002D3C0
int SwordMinionBlockTask::step()
{
    // NON-MATCHING: 44 of 102 instructions differ, starting before the call to facesPlayer.
    CritterAI* ai = mAI;
    Critter* player = getPlayer();
    Critter* critter = ai->mCritter;
    if (!(critter->mAIState == 4 || critter->mAIState == 8)) {
        Vec delta = player->mPosition - critter->mPosition;
        if (mStep != 0) {
            return 1;
        }
        if (9.0f <= delta.lengthSquared()) {
            int mayBlock = mStep;
            getPlayer()->handleMessage(tempPtr(MayBlockQuestion(critter, &mayBlock)));
            if (!mayBlock) {
                goto done;
            }
        }
        if (facesPlayer(90.0f, critter, 1) && playerSees(90.0f, critter, 0)) {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        mStep++;
        return 0;
    }
    return 1;
}

// The new sword minion dodges back (sideways one way or the other), then attacks or dodges
class SwordMinionDodgeTask : public AITask {
public:
    // 0x8003C464: the implicit destructor
    virtual int step();
    virtual void onSuspend();

    /* 0x14 */ int mStays;
};

// 0x8002D558
int SwordMinionDodgeTask::step()
{
    // NON-MATCHING: the original calls CritterAI::addTask where ours inlines it; an
    // if/else is laid out the other way round; 25 of 190 instructions differ (ours has 15 fewer),
    // starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    SwordMinionState* state = (SwordMinionState*)ai->mBehaviorState;
    if (mStep == 0) {
        critter->setBlocking(0);
        state->mDodged = 1;
        if (randomInt(100) < 0x32) {
            startAnimTowardsPlayer(ai, 0xAD, 5, 1.0f);
        } else {
            startAnimTowardsPlayer(ai, 0xAE, 5, 1.0f);
        }
    } else if (mStep == 1) {
        ai->playAnim(ai->pickAnimVariant(1, 1), 4);
        ai->waitSeconds(1.0f, 0);
    } else if (mStep == 2) {
        state->mDodged = 0;
        if (mStays) {
            return 1;
        }
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        if (((int)randomInt(100) < 0x32 || !dodgeLeft(ai)) && !dodgeRight(ai)) {
            dodgeBack(ai);
        }
    } else {
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003C494
void SwordMinionDodgeTask::onSuspend()
{
    mStays = 1;
}

// 0x8003C4A0
void startSwordMinionDodge(CritterAI* ai)
{
    SwordMinionDodgeTask* task = new SwordMinionDodgeTask;
    task->mStays = 0;
    ai->addTask(task);
}

// 0x8002D850
// The rock boss's fists hit: objects get a blast (and a fist pound), the player a hit (and
// maybe a knockdown or a push)
void rockBossFistHit(Critter* critter, int bone, SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 44 of 338 instructions differ
    // (ours has 1 fewer), starting before the call to __14Class_800FE1A0.
    Vec pos = bonePos(critter, bone);
    if (!hit->mThing->asCritter()) {
        hit->mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit->mThing, hit->mPoint)));
        EffectHandle unused;
        Mat matrix;
        makeTranslation(matrix, hit->mPoint);
        EffectHandle effect;
        CellList cells(getThingCell(critter));
        effect.startNamedSim("characters/boss_rock/fx/fx_fist_pound", &cells, 1, 0, &matrix, -1);
    }
    Critter* other = (Critter*)hit->mThing->asCritter();
    if (other != getPlayer()) {
        return;
    }
    AttackInfo* atk = (AttackInfo*)critter->mAttackInfo;
    if (!atk) {
        other->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 1.0f, getSpeciesDamage(critter->mSpecies), -1, 0)));
        return;
    }
    int damage = atk->mDamage;
    if (atk->mUnblockable != 0) {
        other->handleMessage(tempPtr(SenderMessage(0x2A, critter)));
    }
    if (atk->mKnockdown && !getPlayer()->isBlocking()) {
        Vec delta = (getPlayer()->mPosition - critter->mPosition).normalized();
        delta.mZ = 0.0f;
        Vec push = delta * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 1.0f, damage, -1, 0)));
        getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, damage)));
    } else {
        getPlayer()->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 1.0f, damage, -1, 0)));
    }
}

void startDie(CritterAI* ai);
void startRockBossRoll(CritterAI* ai);

// 0x8002DD98
// The rock boss's messages: a hit wakes it up; while it isn't blocking, only hits close to its
// "abs" bone hurt it
void rockBossMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 42 of 168 instructions differ
    // (ours has 3 fewer), starting before the call to Critter::stopHitEffect.
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3:
        if (critter->mAIState == 0) {
            sendNodeEvent(ai, "WAKE_UP");
            return;
        }
        if (!critter->isBlocking()) {
            if (critter->mInvulnerable) {
                return;
            }
            int bone = critter->findBone("abs");
            BoneInfo boneInfo;
            Mat matrix;
            critter->getBone(bone, &boneInfo);
            critter->getMatrix(matrix);
            PSMTX44Concat(boneInfo.mMatrix.mValues, matrix.mValues, matrix.mValues);
            Vec vec;
            transformPoint(matrix, Vec(0.0f, 0.0f, 0.0f), vec);
            if ((vec - hit->mPoint).lengthSquared() < 3.0) {
                critter->setKnockback(0.0f);
                critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
                if (critter->mHealth < 1) {
                    startDie(ai);
                    return;
                }
                startRockBossRoll(ai);
                return;
            }
            return;
        }
        // fall through
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    }
}

// The rock boss
class RockBossTask : public AITask {
public:
    // 0x8003C500: the implicit destructor
    // 0x8003C5E4
    RockBossTask(CritterAI* ai) : mRumble(ai->mCritter, "m_rumble") {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ BoneShakeWatcher mRumble;
    /* 0x38 */ float mReach;
};

// 0x8002E038
void makeBossRock(CritterAI* ai, const char* arg)
{
    RockBossTask* task = new RockBossTask(ai);
    if (strlen(arg) != 0) {
        task->mReach = atof(arg);
    } else {
        task->mReach = 25.0f;
    }
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x200);
    ai->addTask(task);
}

extern float lbl_803BE3B8;
void startMachineFight(CritterAI* ai);

// 0x8002E174
int RockBossTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (mStep) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, rockBossFistHit);
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[5] = "R_elbow";
            weapon->mBoneNames[4] = "L_elbow";
            weapon->mBoneNames[14] = "R_shoulder";
            weapon->mBoneNames[15] = "L_shoulder";
        }
        ai->addTask(new FidgetTask);
        mStep++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE3B8, mReach, ai, "head");
        mStep++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startMachineFight(ai);
        mStep = 0;
        return 0;
    }
    return 3;
}

// 0x8003C6D0
void RockBossTask::onResume()
{
}

// 0x8003C6D4
int RockBossTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        mStep = 2;
    }
    return 1;
}

// Dies: answers no messages, falls, then goes
class DieTask : public AITask {
public:
    // 0x8003C724: the implicit destructor
    virtual int step();
};

// 0x8002EF44
int DieTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        critter->mFlashTime = 10;
        ai->rootMotion(0x67, 4, 1.0f);
        mStep++;
        return 0;
    case 1:
        ai->startBreakApart();
        mStep++;
        return 0;
    }
    return 1;
}

// 0x8003C754
// Dies
void startDie(CritterAI* ai)
{
    ai->addTask(new DieTask);
}

// Whether an animation's time passed x since the last frame (it may have wrapped around)
static inline bool animPassed(float last, float now, float mark)
{
    int crossed = (last < mark) != (now < mark);
    if (now < last) {
        return !crossed;
    }
    return crossed;
}

extern float g_lastRollTime;  // the roll's animation time in the last frame

// The rock boss rolls at the player for a while, pounding the ground, and hits the player or
// objects in its way
class RockBossRollTask : public AITask {
public:
    // 0x8003C7B0: the implicit destructor
    // 0x8003C80C
    RockBossRollTask(CritterAI* ai) : mDuration(ai->Task::mManager, 7) {}
    virtual int step();

    /* 0x14 */ FrameTimer mDuration;  // how long it rolls
    /* 0x38 */ EffectHandle unk38;
};

// 0x8002F114
int RockBossRollTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes smaller; 187 of 650 instructions
    // differ (ours has 6 more), starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Critter* player = getPlayer();
    Species* params = critter->mSpecies;
    if (mStep == 0) {
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        ai->addTask(new KnockAboutTask);
        mStep++;
        return 0;
    } else if (mStep == 1) {
        playAnimByName(ai, "att_roll_start", 4, 1);
        mStep++;
        return 0;
    } else if (mStep == 2) {
        if (!ai->isAnimDone()) {
        } else {
            mStep++;
        }
        return 3;
    } else if (mStep == 3) {
        mDuration.startTimer(10.0f);
        playAnimByName(ai, "att_roll", 3, 1);
        mStep++;
        return 2;
    } else if (mStep == 4) {
        if (mDuration.mState == 3) {
            mStep = 5;
            g_lastRollTime = 0.0f;
        } else {
            float progress = critter->mAnimPlayer->getProgress();
            Mat matrix;
            makeTranslation(matrix, critter->getCenter() + Vec(0.0f, 0.0f, -critter->getRadius()));
            if (animPassed(g_lastRollTime, progress, 0.0f) || animPassed(g_lastRollTime, progress, 0.5f) != 0) {
                EffectHandle effect;
                CellList cells(getThingCell(critter));
                effect.startNamedSim("characters/boss_rock/fx/fx_fist_pound", &cells, 1, 0, &matrix, -1);
            }
            Vec delta = player->mPosition - critter->mPosition;
            SweepHit hit;
            g_lastRollTime = progress;
            if (sweepTree((BoxTree*)g_sim->things, mAI->mCritter, critter->mPosition, critter->mPosition + ai->CritterController::mVelocity * ai->getManager()->mScaledFrameTime, 0.0f, 4.0f, 4.0f, 0x8000, &hit)) {
                if (!hit.mThing->asCritter()) {
                    hit.mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit.mThing, Vec(hit.mPoint))));
                } else if (hit.mThing == getPlayer()) {
                    Vec dir = Vec(delta.mX, delta.mY, 0.0f).normalized();
                    Vec push = dir * 16.0f + Vec(0.0f, 0.0f, fastSqrt(400.0f));
                    getPlayer()->handleMessage(tempPtr(HitMessage(critter, Vec(critter->mPosition), 1.0f, 0x14, -1, 0)));
                    getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, 0x14)));
                    g_lastRollTime = 0.0f;
                    mStep++;
                }
            }
            int done;
            Quat rot = critter->getRotation();
            Quat newRot = turnTowards(params->mTurnSpeed, rot, delta, &done);
            ai->CritterController::mVelocity = delta;
            ai->moveWithGravity(newRot, delta, 1, 0);
        }
    }
    if (mStep == 5) {
        playAnimByName(ai, "att_roll_end", 5, 1);
        critter->mAnimPlayer->mBlendTime = 1.0f;
        mStep++;
    }
    if (mStep == 6 && ai->isAnimDone()) {
        return 1;
    }
    return 3;
}

// 0x8003C870
void startRockBossRoll(CritterAI* ai)
{
    ai->addTask(new RockBossRollTask(ai));
}

// The rock boss's projectile
static ProjectileDesc s_rockBossShot = {
    "characters/boss_rock/fx/fx_projectile",
    "characters/boss_rock/fx/fx_targethit",
    "characters/boss_rock/fx/fx_groundhit",
    "characters/boss_rock/fx/fx_groundhit",
    "characters/boss_rock/fx/fx_groundhit",
    0,
    30.0f,
    0,
    1,
    "stalactite",
    0,
};

// 0x8002FB24
// Drops a rock near where the player will be (now and then right on the player)
void dropRock(AITask* task)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 135 of 185 instructions differ
    // (ours has 13 fewer), starting before the call to randomFloat.
    CritterAI* ai = task->mAI;
    for (int i = 1; i != 0; i--) {
        Critter* critter = ai->mCritter;
        Vec jitter(randomFloat(-4.0f, 4.0f), randomFloat(-4.0f, 4.0f), randomFloat(-0.0f, 0.0f));
        if (randomInt(100) < 10) {
            jitter = Vec(0.0f, 0.0f, 0.0f);
        }
        CellPosition at;
        Critter* player = getPlayer();
        Vec ahead = player->getCenter() + player->getVelocity() * 45.0f * ai->Task::mManager->mScaledFrameTime;
        at.mPosition = jitter + (ahead + Vec(0.0f, 0.0f, 10.0f));
        at.mCell = getThingCell(getPlayer()).mIndex;
        Vec zero(0.0f, 0.0f, 0.0f);
        Vec gravity(0.0f, 0.0f, -50.0f);
        Projectile* proj = fireProjectile(&s_rockBossShot, critter, &at, &zero, &gravity, 0, 0.0f);
        if (proj) {
            proj->launch(s_rockBossShot.mEffect, 1, 0);
        }
    }
}

// The Mad Jack machine fighting: closes in, attacks, then rumbles until its timer runs out and
// is vulnerable for a while
class MachineFightTask : public AITask {
public:
    // 0x8003C9BC: the implicit destructor
    // 0x8003CA0C
    MachineFightTask(CritterAI* ai) : mDuration(ai->Task::mManager, 7) {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ FrameTimer mDuration;  // how long it fights
    /* 0x38 */ int unk38;
};

// Turns into a rock-dropping run
class RockDropTask : public AITask {
public:
    // 0x8003C8E4: the implicit destructor
    virtual int step();
};

// 0x8003C914
int RockDropTask::step()
{
    CritterAI* ai = mAI;
    if (0 < getPlayer()->mHealth) {
        switch (mStep) {
        case 0:
            dropRock(this);
            mStep++;
            return 0;
        case 1:
            ai->waitSeconds(randomFloat(0.125f, 0.25f), 0);
            mStep = 0;
            return 0;
        }
    }
    return 1;
}

// 0x8002FE08
int MachineFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mInvulnerable = 1;
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 6.0f) {
            mStep++;
        } else {
            startRunToPlayer(10.0f, 6.0f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        mDuration.startTimer(10.0f);
        unk38 = 0;
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 3);
        ignoreMessageInline(ai, 0x1F);
        int result = randomInt(100);
        int count = randomInt(1) + 2;
        if (result >= 0x33) {
            startComboAttack(1.0f, ai, "att_comboa", count, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", count, 1);
        }
        FrameTimer& frameTimer = mDuration;
        if (frameTimer.mState == 3) {
            frameTimer.stopTimer();
            mStep++;
        } else {
            mStep = 0;
        }
        return 0;
    }
    case 2:
        ai->addTask(new RockDropTask);
        mStep++;
        return 2;
    case 3: {
        FrameTimer& frameTimer = mDuration;
        frameTimer.startTimer(10.0f);
        startAttack(1.0f, ai, "att_rumble", 0);
        if (frameTimer.mState == 3) {
            ai->dropOthers();
            frameTimer.stopTimer();
            mStep++;
        }
        return 3;
    }
    case 4:
        for (int* out = ai->mIgnoredMessages.begin(); out != ai->mIgnoredMessages.end(); out++) {
            if (*out == 3) {
                ai->mIgnoredMessages.erase(out);
                break;
            }
        }
        critter->mInvulnerable = 0;
        playAnimByName(ai, "vulnerable", 4, 1);
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003CA68
void MachineFightTask::onResume()
{
    mStep = 0;
}

// 0x8003CA74
int MachineFightTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "BREAK_PLATFORM") == 0) {
        mStep = 1;
    }
    if (mStep == 4) {
        unk38 = 1;
    }
    return 1;
}

// 0x8003CAD8
void startMachineFight(CritterAI* ai)
{
    ai->addTask(new MachineFightTask(ai));
}

// The Mad Jack machine's projectile: it waits, then flies to Mad Jack's gun, faster and faster
class MachineShot : public EffectHost, public Task {
public:
    // 0x8003CB48
    MachineShot(Critter* owner, const Vec& pos, const Vec& vel, const Vec& from)
        : Task(g_sim->scheduler, 5), mOwner(owner), mArrived(0), mDuration(1.5f), mVelocity(vel),
          mAt(pos, getThingCell(getPlayer()).mIndex), mAcceleration(from), mStart(pos), unk70(0.0f)
    {
        scheduleNextFrame(this);
    }
    // 0x8003CCEC
    ~MachineShot()
    {
        if (isScheduled()) {
            if (isScheduled()) {  // the original tests it twice
                unlink();
            }
        }
    }
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    int hasArrived();
    void moveEffect();  // moves its effect

    /* 0x20 */ WeakRef<Thing> mOwner;
    /* 0x28 */ EffectHandle mEffect;
    /* 0x34 */ int mArrived;  // it has arrived
    /* 0x38 */ float mDuration;  // how long it waits
    /* 0x3C */ Vec mVelocity;
    /* 0x48 */ CellPosition mAt;  // where it is, and its cell
    /* 0x58 */ Vec mAcceleration;
    /* 0x64 */ Vec mStart;  // where it started
    /* 0x70 */ float unk70;
};

// 0x80030A2C
void MachineShot::fn_v02(CellList& out)
{
    CellList cells(getThingCell(getPlayer()));
    out = cells;
}

// 0x8003CB44
void MachineShot::getControls(float* values)
{
}

// 0x8003CDF8
int MachineShot::hasArrived()
{
    return mArrived;
}

// 0x8003CE00
void MachineShot::moveEffect()
{
    Mat matrix;
    makeTranslation(matrix, mAt.mPosition);
    mEffect.setMatrix(matrix);
}

// 0x80030B3C
void MachineShot::update()
{
    // NON-MATCHING: the original computes the first cell list's address before getThingCell and
    // schedules the vector maths differently
    if (0.0f < mDuration) {
        mDuration -= getManager()->mScaledFrameTime;
        scheduleNextFrame(this);
        return;
    }
    if (mEffect.isEmpty()) {
        Mat matrix;
        makeTranslation(matrix, Vec(mAt.mPosition));
        CellList cells(getThingCell(mOwner.get()));
        mEffect.startNamedSim("characters/madjack/fx/fx_projectile", &cells, 0, 0, &matrix, -1);
    }
    Vec from = mAt.mPosition;
    float top = fastSqrt(120.0f);
    mVelocity += mAcceleration * getManager()->mScaledFrameTime;
    float distSq = mVelocity.lengthSquared();
    if (distSq > top * top && distSq != 0.0f) {
        mVelocity *= top * fastRsqrt(distSq);
    }
    Vec gun = getBoneWorldPos((Critter*)mOwner.get(), "m_gun");
    float accel = fastSqrt(mAcceleration.lengthSquared());
    mAcceleration = gun - from;
    float accelSq = mAcceleration.lengthSquared();
    if (accelSq != 0.0f) {
        mAcceleration *= fastRsqrt(accelSq) * (accel + 2.0f);
    }
    if (8000.0f < accel) {
        mVelocity = mAcceleration * getManager()->mScaledFrameTime;
        float accelSq2 = mAcceleration.lengthSquared();
        if (accelSq2 != 0.0f) {
            mAcceleration *= fastRsqrt(accelSq2) * 8000.0f;
        }
    }
    Vec vec;
    float gunDistSq = (mAt.mPosition - gun).lengthSquared();
    if (gunDistSq < 1.0f) {
        vec = mAt.mPosition + (gun - mAt.mPosition) * getManager()->mScaledFrameTime * 32.0f;
    } else {
        vec = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
    }
    mAt.mPosition = vec;
    moveEffect();
    if (gunDistSq < 0.25f) {
        mEffect.stop(0);
        mEffect.release();
        Mat transMat;
        makeTranslation(transMat, mAt.mPosition);
        EffectHandle effect;
        {
            CellList cells(getThingCell(mOwner.get()));
            effect.startNamedSim("characters/madjack/fx/fx_muzzle", &cells, 1, 0, &transMat, -1);
        }
        mArrived = 1;
    } else {
        scheduleNextFrame(this);
    }
}

// Waits for its projectile to arrive
class WaitForShotTask : public AITask {
public:
    // 0x80039BEC: the implicit destructor
    WaitForShotTask(Critter* owner, Vec pos, Vec vel, Vec from) : mShot(owner, pos, vel, from) {}
    virtual int step();

    /* 0x14 */ MachineShot mShot;
};

// 0x8003D1E0
int WaitForShotTask::step()
{
    CritterAI* ai = mAI;
    if (mStep == 0) {
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        if (!mShot.hasArrived()) {
            return 3;
        }
        mStep++;
        return 0;
    }
    if (mStep == 1) {
        ai->mBehaviorState[10] = 1;
    }
    ai->mIgnoredMessages.clear();
    return 1;
}

void startMachineHit(CritterAI* ai);
void waitForShot(CritterAI* ai, const Vec& p, const Vec& v, const Vec& a);

// The Mad Jack machine's force field state, which its behaviours reach through the controller
class ForceFieldState : public Task {
public:
    ForceFieldState(Critter* critter)
        : Task(critter->getManager(), 7), mFlicker(0), mTarget(0.0f), mLevel(0.0f), unk28(0),
          mOwner(critter)
    {
        mFrame = 1 + mManager->mFrame;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
    // 0x8003CE40
    ~ForceFieldState()
    {
        if (isScheduled()) {
            if (isScheduled()) {  // the original tests it twice
                unlink();
            }
        }
    }
    virtual void update();
    void showField(int now);  // shows the force field
    void hideField(int now);  // hides the force field

    /* 0x18 */ int mFlicker;  // how much it flickers
    /* 0x1C */ float mTarget;
    /* 0x20 */ float mLevel;
    /* 0x24 */ SharedVarHandle* mDisableVar;  // "disableForceField_<n>"
    /* 0x28 */ int unk28;
    /* 0x2C */ WeakRef<Thing> mOwner;
};

void moveTowards(float* v, float to, float timeStep, float rate);  // moves v towards to

static inline Vec4 operator*(const Vec4& v, float s)
{
    return Vec4(v.mX * s, v.mY * s, v.mZ * s, v.mW * s);
}

// 0x8003CEF4
void ForceFieldState::update()
{
    if (!mOwner.get() || 1 > ((Critter*)mOwner.get())->mHealth) {
        return;
    }
    if (unk28) {
        showField(1);
    } else {
        hideField(1);
    }
    AnimPlayer* player = ((Critter*)mOwner.get())->mAnimPlayer;
    if (!player) {
        return;
    }
    moveTowards(&mLevel, mTarget, mManager->mScaledFrameTime, 8.0f);
    float factor = 1.0f;
    if (randomInt(100) < mFlicker) {
        factor = 0.0f;
    }
    JointState* joint = player->findJointState("madjack");
    if (joint) {
        static Mat s_jointRest = joint->mLocal;
        joint->mSetOutside = 1;
        *(Vec4*)joint->mLocal[0] = *(const Vec4*)s_jointRest[0] * factor * mLevel;
        *(Vec4*)joint->mLocal[1] = *(const Vec4*)s_jointRest[1] * factor;
        *(Vec4*)joint->mLocal[2] = *(const Vec4*)s_jointRest[2] * factor;
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x80031274
// The Mad Jack machine's messages: hits hurt it while it's vulnerable; when Mad Jack dies it
// throws him a projectile and its force field goes down
void madJackMachineMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    switch (msg[0]) {
    case 3:
        if (!critter->mInvulnerable) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            critter->setKnockback(0.0f);
            startMachineHit(ai);
        }
        break;
    case 0x30: {
        const SenderMessage* sender = (const SenderMessage*)msg;
        Critter* other = (Critter*)sender->mFrom->asCritter();
        if (!other || strcmp(other->mSpecies->mName, "madjack") != 0) {
            break;
        }
        Vec dir = directionFromAngles(randomFloat(-3.1415927f, 3.1415927f), 0.0f);
        Vec gravity(0.0f, 0.0f, -20.0f);
        Vec push = dir * 10.0f + Vec(0.0f, 0.0f, 5.0f);
        Vec at = other->mPosition;
        waitForShot(ai, at, Vec(push), Vec(gravity));
        ((ForceFieldState*)ai->mBehaviorState)->mDisableVar->set(1.0f);
        break;
    }
    }
}

// 0x80031484
void waitForShot(CritterAI* ai, const Vec& pos, const Vec& vel, const Vec& from)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; the original copies a struct
    // field by field where ours copies words; 41 of 151 instructions differ (ours has 18 fewer),
    // starting before the call to __builtin_new.
    ai->addTask(new WaitForShotTask(ai->mCritter, pos, vel, from));
}

extern SharedVarHandle g_disableForceField1;  // "disableForceField_1"
extern SharedVarHandle g_disableForceField2;  // "disableForceField_2"
extern SharedVarHandle g_disableForceField3;  // "disableForceField_3"

// The Mad Jack machine
class MachineTask : public AITask {
public:
    // 0x8003D3A8: the implicit destructor
    // 0x8003D49C
    MachineTask(Critter* critter) : mTimer(critter->getManager(), 7), unk48(0), mForceField(critter) {}
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int unk14;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ FrameTimer mTimer;
    /* 0x48 */ int unk48;
    /* 0x4C */ ForceFieldState mForceField;
};

// 0x800316E0
void makeMadJackMachine(CritterAI* ai, const char* arg)
{
    MachineTask* task = new MachineTask(ai->mCritter);
    ai->mBehaviorState = (int*)&task->mForceField;
    if (strlen(arg) != 0) {
        switch (atoi(arg)) {
        case 1:
            task->mForceField.mDisableVar = &g_disableForceField1;
            break;
        case 2:
            task->mForceField.mDisableVar = &g_disableForceField2;
            break;
        case 3:
            task->mForceField.mDisableVar = &g_disableForceField3;
            break;
        }
    } else {
        task->mForceField.mDisableVar = &g_disableForceField1;
    }
    task->unk1C = 1.0f;
    task->unk20 = 1.0f;
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1200);
    ai->addTask(task);
}

// 0x80031884
int MachineTask::step()
{
    CritterAI* ai = mAI;
    ForceFieldState* forceFieldState = (ForceFieldState*)ai->mBehaviorState;
    Critter* critter = ai->mCritter;
    if (forceFieldState->mDisableVar && forceFieldState->mDisableVar->get() != 0.0f) {
        FrameTimer& frameTimer = mTimer;
        critter->mInvulnerable = 0;
        ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1200);
        if (frameTimer.mState == 0) {
            frameTimer.startTimer(10.0f);
        } else if (frameTimer.mState == 3) {
            critter->mInvulnerable = 1;
            forceFieldState->mDisableVar->set(0.0f);
            forceFieldState->unk28 = 0;
            g_spawnMadJack.set(1.0f);
            frameTimer.stopTimer();
        }
    } else {
        critter->mInvulnerable = 1;
    }
    return 3;
}

// 0x8003D5A8
void MachineTask::onResume()
{
    unk14 = 0;
}


// The Mad Jack machine gets hit: it reels by how hurt it is, or dies and spawns Mad Jack again
class MachineHitTask : public AITask {
public:
    // 0x8003D668: the implicit destructor
    virtual int step();
    int hurtLevel();  // how hurt it is: 2 to 4
    int hurtAnim();  // the animation for how hurt it is
};

// 0x8003D5B4
int MachineHitTask::hurtLevel()
{
    Critter* critter = mAI->mCritter;
    int health = critter->mHealth;
    float value = (float)health / (float)getSpeciesHealth(critter->mSpecies);
    if (0.666f <= value) {
        return 2;
    }
    if (value >= 0.333f) {
        return 3;
    }
    return 4;
}

// 0x8003D698
int MachineHitTask::hurtAnim()
{
    Critter* critter = mAI->mCritter;
    int health = critter->mHealth;
    float value = (float)health / (float)getSpeciesHealth(critter->mSpecies);
    if (0.666f <= value) {
        return 0x71;
    }
    if (value >= 0.333f) {
        return 0x72;
    }
    return 0x73;
}

// 0x80031964
int MachineHitTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    ForceFieldState* forceFieldState = (ForceFieldState*)ai->mBehaviorState;
    switch (mStep) {
    case 0:
        if (critter->mHealth > 0) {
            int count = forceFieldState->mFlicker + 5;
            int value;
            if (count > 0) {
                value = 0x32;
                if (value > count) {
                    value = count;
                }
            } else {
                value = 0;
            }
            forceFieldState->mFlicker = value;
            ai->playAnim(hurtAnim(), 4);
            critter->mFlashTime = 0x14;
            mStep++;
            return 0;
        }
        g_spawnMadJack.set(1.0f);
        ai->startBreakApart();
        break;
    case 1:
        ai->waitAnim();
        mStep++;
        return 0;
    }
    return 1;
}

// 0x8003D74C
// The Mad Jack machine gets hit
void startMachineHit(CritterAI* ai)
{
    ai->addTask(new MachineHitTask);
}

// Aku changes into another form: the new character takes his place
class AkuChangeTask : public AITask {
public:
    // 0x80039D04: the implicit destructor
    AkuChangeTask() {}
    virtual int step();

    /* 0x14 */ std::string mAnim;  // the animation he plays
    /* 0x24 */ std::string mNewSpecies;  // what he changes into
    /* 0x34 */ char unk34[0x4];
    /* 0x38 */ int mWaitAnim;  // waits for the animation
    /* 0x3C */ WeakRef<Thing> mNewForm;
};

// 0x80031AD0
void startAkuChange(CritterAI* ai, const char* anim, const char* type, int wait)
{
    AkuChangeTask* task = new AkuChangeTask;
    task->mAnim = anim;
    task->mNewSpecies = type;
    task->mWaitAnim = wait;
    ai->addTask(task);
}

// 0x80031F70
int AkuChangeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes smaller; an if/else is laid out the
    // other way round; 65 of 638 instructions differ (ours has 4 more), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0: {
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        ai->fall(critter->getRotation());
        critter->mIntangible = 1;
        CritterDesc desc;
        std::string name(mNewSpecies + " aku_morphed");
        desc.mSpecies = loadSpecies(mNewSpecies.c_str());
        desc.mName = name.c_str();
        desc.mOwner = critter->mOwner.mList;
        desc.mOwnerIndex = critter->mOwnerIndex;
        desc.mNoEffects = 0;
        desc.mRotation = critter->getRotation();
        desc.mPosition = Vec(0.0f, 0.0f, 0.0f);
        desc.mCell = critter->mZone;
        Critter* made = desc.make(0);
        mNewForm.attach(made);
        Critter* newForm = (Critter*)mNewForm.get();
        newForm->setHealth(critter->mHealth);
        ((Critter*)mNewForm.get())->mInvulnerable = 0;
        ((Critter*)mNewForm.get())->mOpacity = 0.0f;
        Vec oldCenter = critter->getCenter();
        const Vec* oldBox = (const Vec*)critter;
        Vec oldSize = oldBox[1] - oldBox[0];
        const Vec* newBox = (const Vec*)mNewForm.get();
        Vec newSize = newBox[1] - newBox[0];
        float height = newSize.mZ * 0.5f + (oldCenter.mZ - oldSize.mZ * 0.5f);
        Vec center = critter->getCenter();
        Vec center2 = critter->getCenter();
        desc.mPosition = Vec(center.mX, center2.mY, height);
        ((Critter*)mNewForm.get())->moveTo(0.0f, desc.mPosition, desc.mRotation);
        mStep++;
        if (!mWaitAnim) {
            return 0;
        }
        return 3;
    }
    case 1:
        if (mWaitAnim) {
            ((Critter*)mNewForm.get())->mOpacity = 1.0f;
        }
        mStep++;
        playAnimByName(ai, mAnim.c_str(), 4, 0);
        return 3;
    }
    ((Critter*)mNewForm.get())->mOpacity = 1.0f;
    critter->mOpacity = 0.0f;
    critter->despawn(0);
    return 1;
}

TaskManager* getMainScheduler();  // jackmain/unk_80084xxx.cpp
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource

// The timer between Aku's lines
static inline FrameTimer& akuLineTimer()
{
    static FrameTimer s_akuLineTimer(getMainScheduler(), 5);
    return s_akuLineTimer;
}

// Plays a sound at a character
static inline void playSoundAt(Critter* critter, const char* const& name)
{
    const Vec& center = critter->getCenter();
    void* sound = findSoundResource(name, 0);
    if (sound != 0) {
        playSoundOnce((const SoundData*)sound, 0x20, 0, center);
    }
}

// Says one of Aku's lines at a character, unless he said one too recently
const char* g_akuFrustratedLines[] = {
    "characters/aku_legs_new/sounds/dialog/aku_frustrated",
};
float g_akuFrustratedPause = 2.0f;

// 0x80032958
// Aku is frustrated
void akuFrustrated(Critter* critter, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if (i < 0) {
        i = randomInt(1) % 1;
    }
    if (!force && akuLineTimer().mState != 0 && akuLineTimer().mState != 3) {
        return;
    }
    playSoundAt(critter, *(g_akuFrustratedLines + i));
    akuLineTimer().stopTimer();
    akuLineTimer().startTimer(g_akuFrustratedPause);
}

const char* g_akuLaughs[] = {
    "characters/aku_legs_new/sounds/dialog/aku_laugh",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_2",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_3",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_4",
};
float g_akuLaughPause = 3.0f;

// 0x80032AFC
// Aku laughs
void akuLaughs(Critter* critter, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if (i < 0) {
        i = randomInt(4) % 4;
    }
    if (!force && akuLineTimer().mState != 0 && akuLineTimer().mState != 3) {
        return;
    }
    playSoundAt(critter, *(g_akuLaughs + i));
    akuLineTimer().stopTimer();
    akuLineTimer().startTimer(g_akuLaughPause);
}

const char* g_akuTaunts[] = {
    "characters/aku_legs_new/sounds/dialog/aku_youwillneverdefeatme",
    "characters/aku_legs_new/sounds/dialog/aku_evilislaw",
    "characters/aku_legs_new/sounds/dialog/aku_worldmine",
    "characters/aku_legs_new/sounds/dialog/aku_wrathofaku",
};
float g_akuTauntPause = 3.0f;

// 0x80032CA4
// Aku taunts
void akuTaunts(Critter* critter, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if (i < 0) {
        i = randomInt(4) % 4;
    }
    if (!force && akuLineTimer().mState != 0 && akuLineTimer().mState != 3) {
        return;
    }
    playSoundAt(critter, *(g_akuTaunts + i));
    akuLineTimer().stopTimer();
    akuLineTimer().startTimer(g_akuTauntPause);
}

const char* g_akuOuches[] = {
    "characters/aku_legs_new/sounds/dialog/aku_ouch_1", "characters/aku_legs_new/sounds/dialog/aku_ouch_2",
    "characters/aku_legs_new/sounds/dialog/aku_ouch_3", "characters/aku_legs_new/sounds/dialog/aku_ouch_4",
    "characters/aku_legs_new/sounds/dialog/aku_ouch_5",
};
float g_akuOuchPause = 1.0f;

// 0x80032E4C
// Aku is hurt
void akuHurt(Critter* critter, unsigned long i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if ((int)i < 0) {
        i = randomInt(5) % 5;
    }
    if (!force && akuLineTimer().mState != 0 && akuLineTimer().mState != 3) {
        return;
    }
    playSoundAt(critter, *(g_akuOuches + i));
    akuLineTimer().stopTimer();
    akuLineTimer().startTimer(g_akuOuchPause);
}

// 0x8003300C
// Aku's legs hit: objects get a blast; he laughs when he hits the player
void akuLegsHit(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = bonePos(critter, arg);
    if (!hit->mThing->asCritter()) {
        hit->mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit->mThing, hit->mPoint)));
        return;
    }
    if (hit->mThing == getPlayer() && !getPlayer()->isBlocking()) {
        akuLaughs(critter, -1, 0);
    }
    newEnemyWeaponHit(critter, arg, hit);
}

extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);
void startAkuLegsDeath(CritterAI* ai);

// 0x80033128
// Aku's legs' messages: hits hurt him (blade hits only spark), he dodges the player's attacks
void akuLegsMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: 39 of 315 instructions differ (ours has 1 more), starting before the call to
    // Critter::stopHitEffect.
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            ai->addTask(new GetUpTask);
            return;
        }
        if (hit->mDamageType == 0x20) {
            if (5 > randomInt(100)) {
                akuLaughs(critter, -1, 0);
            }
            playSwordSparks(hit->mPoint);
            return;
        }
        Mat matrix;
        Mat transMat;
        makeTranslation(transMat, hit->mPoint);
        Mat scaleMat;
        PSMTX44Scale(scaleMat.mValues, 2.0f, 2.0f, 2.0f);
        matrix = matProduct(scaleMat, transMat);
        EffectHandle effect;
        {
            CellList cells(getThingCell(critter));
            effect.startNamedSim("characters/aku_legs_new/fx/fx_hit", &cells, 0, 0, &matrix, -1);
        }
        if (!critter->mInvulnerable) {
            critter->takeDamage((int)critter->adjustDamage(hit->mDamage, hit->mDamageType));
            critter->setKnockback(hit->mKnockback);
            akuHurt(critter, 0xFFFFFFFF, 0);
            if (critter->mHealth < 1) {
                startAkuLegsDeath(ai);
                return;
            }
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        ai->addTask(new KnockAboutTask);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    case 0x2E: {
        int mayBlock = 0;
        getPlayer()->handleMessage(tempPtr(MayBlockQuestion(ai->mCritter, &mayBlock)));
        if (mayBlock && randomInt(100) < 0x14) {
            int anim = getPlayer()->mAnim;
            if (anim == 200) {
                dodgeLeft(ai);
            } else if (anim == 199) {
                dodgeRight(ai);
            }
        }
        break;
    }
    }
}

void startAkuLegsFight(CritterAI* ai);
extern SharedVarHandle g_akuDefeated;  // "aku_defeated"

// Aku's legs form: morphs in (if he just morphed), then fights; when he loses this form he
// changes into the dragon
class AkuLegsTask : public AITask {
public:
    // 0x8003D7D4
    AkuLegsTask(CritterAI* ai) : mTimer(ai->Task::mManager, 5), mJustMorphed(0) {}
    // 0x8003D834
    ~AkuLegsTask() { mTimer.stopTimer(); }
    virtual int step();

    /* 0x14 */ FrameTimer mTimer;
    /* 0x38 */ int mJustMorphed;  // he just morphed
};

// 0x8003D89C
void makeAkuLegsNew(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original sets the flag with branches (li 1; beq; li 0), this with
    // subfic/adde
    AkuLegsTask* task = new AkuLegsTask(ai);
    if (arg) {
        task->mJustMorphed = strcmp(arg, "aku_morphed") == 0;
    }
    ai->mCritter->setBlocking(1);
    ai->addTask(task);
}

// 0x80033610
int AkuLegsTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mJustMorphed) {
        if (critter->mOpacity != 1.0f) {
            return 3;
        }
        if (mStep == 0) {
            if (critter->mHealth >= 1) {
                ai->mIgnoredMessages.clear();
                ai->mIgnoredMessages.push_back(-1);
                playAnimByName(ai, "morph_in", 5, 0);
                mStep++;
                return 0;
            }
            ai->mIgnoredMessages.clear();
            ai->mIgnoredMessages.push_back(-1);
            playAnimByName(ai, "morph_in_defeated", 5, 0);
            mStep = 3;
            return 0;
        }
    } else if (mStep == 0) {
        mStep = 1;
    }
    switch (mStep) {
    case 1:
        ai->mIgnoredMessages.clear();
        startAkuLegsFight(ai);
        mStep++;
        return 0;
    case 2:
        if (randomInt(100) < 0x32) {
            akuTaunts(critter, 0, 0);
        } else {
            akuLaughs(critter, -1, 0);
        }
        startAkuChange(ai, "morph_out", "aku_dragon_new", 0);
        return 1;
    case 3: {
        g_akuDefeated.set(1.0f);
        Critter* self = mAI->mCritter;
        Species* species = self->mSpecies;
        const char* name = "death_idle";
        self->playAnimWithSound((int)findSpeciesAnim(species, name), findSpeciesAnimSound(species, name), 2);
        ai->waitSeconds(10.0f, 0);
        mStep++;
        return 1;
    }
    }
    return 1;
}

int g_akuLegReach = 4;  // how close Aku's legs come

// Aku's legs fighting for a while: close in, turn to the player, attack, dodge
class AkuLegsFightTask : public AITask {
public:
    // 0x8003D948
    AkuLegsFightTask(CritterAI* ai) : mDuration(ai->Task::mManager, 5) {}
    // 0x8003D9A4
    ~AkuLegsFightTask() { mDuration.stopTimer(); }
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ FrameTimer mDuration;  // how long he fights
};

// 0x8003DA6C
void startAkuLegsFight(CritterAI* ai)
{
    ai->addTask(new AkuLegsFightTask(ai));
}

// 0x80033B30
int AkuLegsFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = getPlayer();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float distSq = (critter2->mPosition - critter->mPosition).lengthSquared();
    switch (mStep) {
    case 0: {
        FrameTimer& frameTimer = mDuration;
        frameTimer.startTimer(15.0f);
        if (frameTimer.mState == 3) {
            return 1;
        }
        ai->mIgnoredMessages.clear();
        if (critter->mWeaponTracker == 0) {
            WeaponTracker* weapon = new WeaponTracker(critter, akuLegsHit);
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[5] = "R_elbow";
            weapon->mBoneNames[4] = "L_elbow";
            weapon->mBoneNames[14] = "R_shoulder";
            weapon->mBoneNames[15] = "L_shoulder";
        }
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (distSq < (float)(g_akuLegReach * g_akuLegReach)) {
            if (!facesPlayer(180.0f, critter, 0)) {
                turnToPlayer(ai, critter);
            } else {
                mStep++;
            }
            return 0;
        }
        startRunToPlayer(10.0f, (float)g_akuLegReach, ai, 0x28, 1);
        return 3;
    }
    case 1:
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 0x1F);
        if (randomInt(100) < 0x28) {
            akuFrustrated(critter, -1, 0);
        }
        if ((int)randomInt(100) < 0x32) {
            startComboAttack(1.0f, ai, "att_comboa", 2, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 1, 1);
        }
        mStep++;
        return 0;
    case 2:
        if ((randomInt(100) < 0x32 || !dodgeLeft(ai)) && !dodgeRight(ai)) {
            dodgeBack(ai);
        }
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003DA0C
void AkuLegsFightTask::onResume()
{
    mStep = 0;
}

// 0x8003DA18
int AkuLegsFightTask::onEvent(const char* msg)
{
    const char* str = msg;
    mStep = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// Aku's legs die: he falls and lies there, and the level hears that he is defeated
class AkuLegsDeathTask : public AITask {
public:
    // 0x8003DAD8: the implicit destructor
    virtual int step();
};

// 0x8003DB08
void startAkuLegsDeath(CritterAI* ai)
{
    ai->addTask(new AkuLegsDeathTask);
}

// 0x800351DC
int AkuLegsDeathTask::step()
{
    CritterAI* ai = mAI;
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
    switch (mStep) {
    case 0:
        ai->playAnim(0x67, 4);
        mStep++;
        return 0;
    case 1:
        if (!ai->isAnimDone()) {
            return 3;
        }
        mStep++;
        return 0;
    case 2: {
        g_akuDefeated.set(1.0f);
        Critter* critter = mAI->mCritter;
        Species* species = critter->mSpecies;
        const char* name = "death_idle";
        critter->playAnimWithSound((int)findSpeciesAnim(species, name), findSpeciesAnimSound(species, name), 2);
        ai->waitSeconds(10.0f, 0);
        mStep++;
        return 0;
    }
    default:
        ai->mCritter->despawn(0);
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003543C
// The dragon's messages: only his own fireballs knock him down; blade hits spark
void akuDragonNewMessage(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3:
        if (hit->mWeapon && strcmp(hit->mWeapon, "aku_fireball") == 0) {
            akuHurt(critter, 0xFFFFFFFF, 0);
            critter->mFlashTime = 10;
            sendNodeEvent(ai, "FALL");
        } else if (hit->mDamageType == 0x20) {
            if (randomInt(100) < 5) {
                akuLaughs(critter, -1, 0);
            }
            playSwordSparks(hit->mPoint);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    }
}

// Follows the dragon (not scheduled until it is needed)
class DragonFollower : public Task {
public:
    DragonFollower(Critter* const& dragon) : Task(dragon->Task::mManager, 8), mDragon(dragon) {}
    // 0x8003DB64
    ~DragonFollower()
    {
        if (isScheduled()) {
            if (isScheduled()) {  // the original tests it twice
                unlink();
            }
        }
    }
    virtual void update();

    /* 0x18 */ WeakRef<Thing> mDragon;
    /* 0x20 */ float mDustTime;  // time to the next dust wave
};

extern Mat g_identity;

// 0x8003DC18
void DragonFollower::update()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; the original copies a struct
    // field by field where ours copies words; 129 of 266 instructions differ, starting before the
    // call to __14Class_800FE1A0.
    Critter* dragon = (Critter*)mDragon.get();
    if (!dragon) {
        return;
    }
    Critter* player = getPlayer();
    if ((player->mPosition - dragon->mPosition).lengthSquared() < 100.0f) {
        Vec delta = (player->mPosition - dragon->mPosition).normalized();
        Vec push = Vec(delta.mX, delta.mY, 0.0f) * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        getPlayer()->handleMessage(tempPtr(KnockbackMessage((Critter*)mDragon.get(), push, 10)));
    }
    mDustTime -= mManager->mScaledFrameTime;
    if (mDustTime <= 0.0f) {
        Mat matrix = g_identity;
        EffectHandle effect;
        {
            CellList cells(getThingCell(mDragon.get()));
            effect.startNamedSim("characters/aku_dragon_new/fx/fx_dust_wave", &cells, 0, 0, &matrix, -1);
        }
        mDustTime = 2.0f;
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// The dragon
class DragonTask : public AITask {
public:
    // 0x8003E040
    DragonTask(CritterAI* ai)
        : mRumble(ai->mCritter, "m_rumble"), mFollower(ai->mCritter), mTimer(ai->getManager(), 5),
          mShortTimer(ai->getManager(), 5)
    {
    }
    // 0x8003E1B0
    ~DragonTask() { mTimer.stopTimer(); }
    virtual int step();
    virtual int onEvent(const char* msg);

    /* 0x14 */ BoneShakeWatcher mRumble;
    /* 0x38 */ DragonFollower mFollower;
    /* 0x5C */ FrameTimer mTimer;
    /* 0x80 */ FrameTimer mShortTimer;
};

// 0x800355B0
void makeAkuDragonNew(CritterAI* ai, const char* arg)
{
    ai->addTask(new DragonTask(ai));
}

void startDragonMortar(CritterAI* ai);
void startDragonFireball(CritterAI* ai);

// 0x80035730
int DragonTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 71 of 813 instructions differ
    // (ours has 2 more), starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (critter->mOpacity != 1.0f) {
        return 3;
    }
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        playAnimByName(ai, "morph_in_from_aku", 5, 0);
        mStep++;
        return 0;
    case 1: {
        ai->playAnim(1, 2);
        Vec to(0.0f, 0.0f, critter->getCenter().mZ);
        ai->flyTo(critter->mSpecies->mWalkSpeed, 1.0f, to, 0);
        mStep++;
        return 0;
    }
    case 2:
        ai->mIgnoredMessages.clear();
        ignoreMessageInline(ai, 0x2E);
        ignoreMessageInline(ai, 0x1D);
        ignoreMessageInline(ai, 0x1E);
        ignoreMessageInline(ai, 0x1F);
        ai->playAnim(1, 2);
        mTimer.startTimer(15.0f);
        mShortTimer.stopTimer();
        mShortTimer.startTimer(1.0f);
        if (!mFollower.isScheduled()) {
            mFollower.start();
        }
        mStep++;
        return 0;
    case 3: {
        if (mTimer.mState == 3) {
            mStep = 4;
            return 0;
        }
        Vec delta = getPlayer()->getCenter() - critter->getCenter();
        int done;
        Quat from = critter->getRotation();
        Quat rot = turnTowards(critter->mSpecies->mTurnSpeed, from, delta, &done);
        ai->CritterController::mVelocity = delta;
        ai->moveWithGravity(rot, Vec(0.0f, 0.0f, 0.0f), 1, 1);
        if (mShortTimer.mState == 3) {
            if ((int)randomInt(100) < 0x32) {
                startDragonMortar(ai);
            } else {
                startDragonFireball(ai);
            }
            mStep = 2;
            return 3;
        }
        return 3;
    }
    case 4:
        mStep = 7;
        return 0;
    case 5: {
        critter->setFlags(critter->mFlags | 0x1000);
        if (mFollower.isScheduled()) {
            if (mFollower.isScheduled()) {
                mFollower.unlink();
            }
        }
        ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, 0.5f)));
        playAnimByName(ai, "fall", 5, 0);
        mStep++;
        return 0;
    }
    case 6:
        startAkuChange(ai, "morph_out_to_blob", "aku_blob", 1);
        return 1;
    case 7:
        ai->facePlayerAhead(0.0f, 0.0f, 1);
        mStep++;
        return 0;
    case 8:
        if (mFollower.isScheduled()) {
            if (mFollower.isScheduled()) {
                mFollower.unlink();
            }
        }
        akuFrustrated(critter, -1, 0);
        startAkuChange(ai, "morph_out_fish", "aku_piranha_new", 0);
        return 1;
    default:
        return 1;
    }
}

// 0x8003E368
int DragonTask::onEvent(const char* msg)
{
    const char* str = msg;
    if (str && strcmp(str, "FALL") == 0) {
        mStep = 5;
    }
    return 1;
}

// The dragon's mortar shots
static ProjectileDesc s_dragonMortar = {
    "characters/aku_dragon_new/fx/mortar/fx_projectile",
    "characters/aku_dragon_new/fx/mortar/fx_groundhit",
    "characters/aku_dragon_new/fx/mortar/fx_wallhit",
    "characters/aku_dragon_new/fx/mortar/fx_groundhit",
    "characters/aku_dragon_new/fx/mortar/fx_groundhit",
    0,
    30.0f,
    0,
    1,
    "aku_mortar",
    0,
};

// Turns the character to the player on the spot
static inline void turnToPlayerOnSpot(CritterAI* ai, Critter* critter)
{
    Vec delta = getPlayer()->getCenter() - critter->getCenter();
    int done;
    Quat rot = turnTowards(critter->mSpecies->mTurnSpeed, critter->getRotation(), delta, &done);
    ai->CritterController::mVelocity = delta;
    Vec zero(0.0f, 0.0f, 0.0f);
    ai->moveWithGravity(rot, zero, 1, 1);
}

// The dragon lobs five mortar shots at where the player is going
class DragonMortarTask : public AITask {
public:
    // 0x8003E3B8: the implicit destructor
    virtual int step();
};

// 0x800363DC
int DragonMortarTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    turnToPlayerOnSpot(ai, critter);
    switch (mStep) {
    case 0: {
        Species* species = critter->mSpecies;
        const char* str = "att_lob";
        critter->playAnimWithSound((int)findSpeciesAnim(species, str), findSpeciesAnimSound(species, str), 4);
        mStep++;
        return 0;
    }
    case 1:
        if (ai->mCritter->mAnimPlayer->getProgress() <= 0.625f) {
            return 3;
        }
        mStep++;
        return 0;
    case 2:
        for (int i = 5; i != 0; i--) {
            Vec jitter(randomFloat(-4.0f, 4.0f), randomFloat(-4.0f, 4.0f), randomFloat(-0.0f, 0.0f));
            if (randomInt(100) < 10) {
                jitter = Vec(0.0f, 0.0f, 0.0f);
            }
            CellPosition at;
            at.mPosition = getBoneWorldPos(critter, "m_gun");
            at.mCell = getThingCell(critter).mIndex;
            Critter* species = getPlayer();
            Vec target = species->getCenter() + species->getVelocity() * 0.5f;
            const Vec& center = target - critter->getCenter();
            Vec vel((float)(center.mX + randomFloat(-8.0f, 8.0f)), center.mY + randomFloat(-8.0f, 8.0f), 20.0f);
            Vec gravity(0.0f, 0.0f, -50.0f);
            Projectile* proj = fireProjectile(&s_dragonMortar, critter, &at, &vel, &gravity, 0, 0.0f);
            proj->mShake = 0.25f;
            proj->mHitsAll = 1;
            if (proj) {
                proj->launch(s_dragonMortar.mEffect, 1, 0);
            }
        }
        mStep++;
        return 0;
    case 3:
        if (!ai->isAnimDone()) {
            return 3;
        }
        mStep++;
        return 0;
    default:
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003E3E8
// The dragon lobs mortar shots
void startDragonMortar(CritterAI* ai)
{
    ai->addTask(new DragonMortarTask);
}

// The dragon's fireballs
static ProjectileDesc s_dragonFireball = {
    "characters/aku_dragon_new/fx/fireball/fx_projectile",
    "characters/aku_dragon_new/fx/fireball/fx_groundhit",
    "characters/aku_dragon_new/fx/fireball/fx_wallhit",
    "characters/aku_dragon_new/fx/fireball/fx_groundhit",
    "characters/aku_dragon_new/fx/fireball/fx_groundhit",
    0,
    30.0f,
    0,
    0,
    "aku_fireball",
    0,
};

// The dragon breathes a fireball at the player
class DragonFireballTask : public AITask {
public:
    // 0x8003E444: the implicit destructor
    virtual int step();
};

// 0x8003689C
int DragonFireballTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    turnToPlayerOnSpot(ai, critter);
    switch (mStep) {
    case 0: {
        Species* species = critter->mSpecies;
        const char* str = "att_charge";
        critter->playAnimWithSound((int)findSpeciesAnim(species, str), findSpeciesAnimSound(species, str), 4);
        mStep++;
        return 0;
    }
    case 1:
        if (ai->mCritter->mAnimPlayer->getProgress() <= 0.727f) {
            return 3;
        }
        mStep++;
        return 0;
    case 2: {
        CellPosition at;
        at.mPosition = getBoneWorldPos(critter, "m_gun");
        at.mCell = getThingCell(critter).mIndex;
        Vec toPlayer = getPlayer()->getCenter() - at.mPosition;
        scaleToLength(toPlayer, 20.0f);
        Vec zero(0.0f, 0.0f, 0.0f);
        Projectile* proj = fireProjectile(&s_dragonFireball, critter, &at, &toPlayer, &zero, 0, 0.0f);
        proj->mHitsAll = 1;
        proj->mShake = 0.25f;
        if (proj) {
            proj->launch(s_dragonFireball.mEffect, 1, 0);
        }
        mStep++;
        return 0;
    }
    case 3:
        if (!ai->isAnimDone()) {
            return 3;
        }
        mStep++;
        return 0;
    default:
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003E474
// The dragon breathes a fireball
void startDragonFireball(CritterAI* ai)
{
    ai->addTask(new DragonFireballTask);
}

// 0x80036BFC
// The blob's messages: hits hurt it (five times as much), blade hits spark; when it dies it
// changes back into Aku's legs.
void blobMessages(CritterAI* ai, const int* msg)
{
    const HitMessage* hit = (const HitMessage*)msg;
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 36 of 260 instructions differ
    // (ours has 1 more), starting before the call to randomInt.
    Critter* critter = ai->mCritter;
    switch (msg[0]) {
    case 3:
        if (hit->mDamageType == 0x20) {
            if (randomInt(100) < 5) {
                akuLaughs(critter, -1, 0);
            }
            playSwordSparks(hit->mPoint);
            break;
        }
        if (critter->mInvulnerable == 0) {
            critter->takeDamage((int)critter->adjustDamage((float)hit->mDamage * 5.0f, hit->mDamageType));
            critter->setKnockback(hit->mKnockback);
        } else {
            critter->setKnockback(hit->mKnockback * 0.25f);
        }
        if (critter->mHealth < 1) {
            //! @bug: the path has a typo ("aku_lags_new"), so the line is never heard
            const Vec& center = critter->getCenter();
            void* sound = findSoundResource("characters/aku_lags_new/sounds/dialog/aku_melt", 0);
            if (sound) {
                playSoundOnce((const SoundData*)sound, 0x20, 0, center);
            }
            startAkuChange(ai, "morph_out", "aku_legs_new", 1);
        } else {
            Mat matrix;
            Mat transMat;
            makeTranslation(transMat, hit->mPoint);
            Mat sound;
            PSMTX44Scale(sound.mValues, 2.0f, 2.0f, 2.0f);
            matrix = matProduct(sound, transMat);
            EffectHandle effect;
            {
                CellList cells(getThingCell(critter));
                effect.startNamedSim("characters/aku_legs_new/fx/fx_hit", &cells, 0, 0, &matrix, -1);
            }
            ai->addTask(new KnockAboutTask);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        const AnimMessage* animMsg = (const AnimMessage*)msg;
        startAnimTowardsPlayer(ai, animMsg->mAnim, animMsg->mMode, 1.0f);
        break;
    }
    }
}

// 0x80037008
// Spawns blob minions around a point, facing the player
void spawnBlobMinions(Critter* critter, const Vec& at, int count)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 37 of 96 instructions differ
    // (ours has 8 more), starting before the call to __15Struct_8006C170.
    if (!critter || count < 1) {
        return;
    }
    for (; count != 0; count--) {
        CritterDesc desc;
        desc.mSpecies = loadSpecies("aku_minion");
        desc.mName = "aku_blob_minion";
        desc.mOwner = critter->mOwner.mList;
        desc.mOwnerIndex = critter->mOwnerIndex;
        desc.mNoEffects = 0;
        Quat rot;
        rot = rotationFromAngles(getHeading(getPlayer()->getCenter() - at), 0.0f, 0.0f);
        desc.mPosition = at;
        desc.mRotation = rot;
        desc.mCell = critter->mZone;
        Critter* made = desc.make(0);
        made->setHealth(300);
        made->mInvulnerable = 0;
    }
}

// A blob spat by Aku's blob form: it flies, bounces off walls and characters, and turns into a
// minion where it lands
class Blob : public EffectHost, public Task {
public:
    Blob(Critter* owner, const Vec& p, const Vec& v, const Vec& a);
    // 0x8003E734
    ~Blob()
    {
        if (isScheduled()) {
            if (isScheduled()) {  // the original tests it twice
                unlink();
            }
        }
    }
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    void makeMatrix(Mat& m);  // facing where it flies
    void moveEffect();        // moves its effect
    int hitSomething(SweepHit* hit);  // it hits something; whether it is gone

    /* 0x20 */ WeakRef<Thing> mOwner;
    /* 0x28 */ EffectHandle mEffect;
    /* 0x34 */ Vec mVelocity;
    /* 0x40 */ CellPosition mAt;  // where it is, and its cell
    /* 0x50 */ Vec mAcceleration;
    /* 0x5C */ Vec mStart;  // where it started
};

// 0x8003E4D0
void Blob::getControls(float* values)
{
}

// 0x80037168
void Blob::update()
{
    // NON-MATCHING: 35 of 127 instructions differ (ours has 6 fewer), starting before the call to
    // sweepTree.
    float timeStep = getManager()->mScaledFrameTime;
    mVelocity += mAcceleration * timeStep;
    Vec to = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
    SweepHit hit;
    int found = sweepTree((BoxTree*)g_sim->things, mOwner.get(), mAt.mPosition, to, 0.0f, 1.0f, 1.0f, 0x2010, &hit);
    mAt.mPosition = to;
    moveEffect();
    if (found) {
        mAt.mPosition = hit.mPoint;
        if (hitSomething(&hit)) {
            return;
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x80037364
int Blob::hitSomething(SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 25 of 167 instructions differ
    // (ours has 1 fewer), starting before the call to makeTranslation.
    Thing* thing = hit->mThing;
    if (thing->isPlatform() || thing->asCritter() || hit->isSteep()) {
        mVelocity = -mVelocity * 0.5f;
        return 0;
    }
    Mat matrix;
    makeTranslation(matrix, mAt.mPosition);
    EffectHandle effect;
    {
        CellId id;
        id.set(mAt.mCell);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        effect.startNamed("characters/aku_blob/fx/aku_minion_spawn/fx_groundhit", &cells, 3, 0, &matrix, getMainScheduler(),
                       5);
    }
    Vec at = mAt.mPosition + Vec(0.0f, 0.0f, 2.0f);
    spawnBlobMinions((Critter*)mOwner.get(), at, 1);
    delete this;
    return 1;
}

// 0x80037600
void Blob::fn_v02(CellList& out)
{
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

int g_blobMinionCount = 0;  // how many blob minions there are

// A blob minion rises out of the ground, then fights as a sword minion
class BlobMinionTask : public AITask {
public:
    // 0x8003E9A0
    BlobMinionTask(CritterAI* ai) : mState(ai->Task::mManager), mRisen(0.0f) {}
    ~BlobMinionTask();
    virtual int step();

    /* 0x14 */ SwordMinionState mState;
    /* 0x40 */ float mRisen;  // how far it has risen
};

// 0x800376E4
int BlobMinionTask::step()
{
    // NON-MATCHING: 36 of 206 instructions differ (ours has 1 fewer), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
    critter->setFlags(critter->mFlags | 0x1000);
    switch (mStep) {
    case 0: {
        ai->fall(critter->getRotation());
        Species* species = critter->mSpecies;
        if (randomInt(100) < 0x32) {
            const char* str = "rise1";
            critter->playAnimWithSound((int)findSpeciesAnim(species, str), findSpeciesAnimSound(species, str), 2);
        } else {
            const char* str = "rise2";
            critter->playAnimWithSound((int)findSpeciesAnim(species, str), findSpeciesAnimSound(species, str), 2);
        }
        mStep++;
        return 0;
    }
    case 1: {
        float timeStep = ai->Task::mManager->mScaledFrameTime;
        float risen = timeStep + (mRisen + timeStep);
        float frac = clampValue(risen, 0.0f, 1.0f);
        mRisen = frac;
        critter->setScale(frac);
        if (mRisen >= 1.0f) {
            mStep++;
            return 0;
        }
        return 3;
    }
    case 2:
        ai->waitSeconds(1.0f, 0);
        mStep++;
        return 0;
    case 3:
        critter->setFlags(critter->mFlags & ~0x1000);
        ai->mIgnoredMessages.clear();
        makeMinionNewSword(ai, "");
        mStep++;
        return 0;
    default:
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003EA14
BlobMinionTask::~BlobMinionTask()
{
    g_blobMinionCount--;
}

// 0x8003EA88
void makeAkuBlobMinion(CritterAI* ai, const char* arg)
{
    BlobMinionTask* task = new BlobMinionTask(ai);
    ai->mBehaviorState = (int*)&task->mState;
    task->mRisen = 0.0f;
    ai->addTask(task);
}

void findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);  // what is in the box

// The blob's shockwave: pushes the player away when something around it is hit
class BlobShockwaveTask : public AITask {
public:
    // 0x8003EB10: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};

// 0x80037A1C
int BlobShockwaveTask::step()
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 107 of 315
    // instructions differ (ours has 5 more), starting before the call to __14Class_80191A44Ul.
    Critter* player = getPlayer();
    Critter* critter = mAI->mCritter;
    Vec delta = player->getCenter() - critter->getCenter();
    BoxTreeLeafVector found(0);
    AABox box;
    box.addPoint(critter->getCenter());
    box.grow(Vec(2.0f, 2.0f, 1.0f));
    findThingsInBox((BoxTree*)g_sim->things, box, found);
    if (found.mSize == 0) {
        return 3;
    }
    Sweep seg;
    seg.mMover = critter;
    seg.mOnPlatforms = 0.0f;
    seg.mTo = seg.mFrom = critter->getCenter();
    seg.mRadius = 2.0f;
    seg.mHeight = 1.0f;
    seg.mHeightRatio = 1.0f / 2.0f;
    seg.mRadiusRatio = 2.0f;
    seg.mMask = 0x8000;
    seg.mScaledFrom.set(seg.mFrom.mX, seg.mFrom.mY, seg.mFrom.mZ + seg.mFrom.mZ);
    seg.mScaledTo.set(seg.mTo.mX, seg.mTo.mY, seg.mTo.mZ + seg.mTo.mZ);
    for (unsigned long i = 0; i < found.mSize; i++) {
        Thing* thing = (Thing*)found[i];
        if (thing == critter) {
            continue;
        }
        SweepHit hit;
        if (thing->testSweep(&seg, &hit)) {
            Vec dir = delta.normalized();
            dir.mZ = 0.0f;
            Vec push = dir.normalized() * 16.0f + Vec(0.0f, 0.0f, fastSqrt(500.0f));
            player->handleMessage(tempPtr(KnockbackMessage(critter, push, 0x14)));
        }
    }
    return 3;
}

// 0x8003EB40
void BlobShockwaveTask::onResume()
{
    mStep = 0;
}

// 0x8003EB4C
int BlobShockwaveTask::onEvent(const char* msg)
{
    return 1;
}

// 0x8003E4D4
inline Blob::Blob(Critter* owner, const Vec& pos, const Vec& vel, const Vec& accel)
    : Task(g_sim->scheduler, 5), mOwner(owner), mVelocity(vel), mAt(pos, getThingCell(getPlayer())),
      mAcceleration(accel), mStart(pos)
{
    Mat matrix;
    makeMatrix(matrix);
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    mEffect.startNamed("characters/aku_blob/fx/aku_minion_spawn/fx_projectile", &cells, 1, this, &matrix,
                      getMainScheduler(), 5);
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x8003E840
void Blob::makeMatrix(Mat& matrix)
{
    makeTranslation(matrix, mAt.mPosition);
    if (mVelocity != Vec(0.0f, 0.0f, 0.0f)) {
        rotationFromDirection(mVelocity, 0.0f).toRotation(matrix);
    }
}

// 0x8003E8F0
void Blob::moveEffect()
{
    Mat matrix;
    makeMatrix(matrix);
    mEffect.setMatrix(matrix);
}

// Spits a blob that becomes a minion, if there aren't five already
class SpitBlobTask : public AITask {
public:
    // 0x8003EB54: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);
};


// 0x80037EF4
int SpitBlobTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (mStep) {
    case 0:
        if (g_blobMinionCount < 5) {
            ai->waitSeconds(1.0f, 0);
            mStep++;
            return 0;
        }
        return 3;
    case 1:
        g_blobMinionCount++;
        Vec delta = getPlayer()->getCenter() - critter->getCenter();
        float heading = getHeading(delta) + randomFloat(-0.7853982f, 0.7853982f);
        float angle = wrapValue(heading, -3.1415927f, 3.1415927f);
        Vec dir = directionFromAngles(angle, 0.0f);
        Vec at = mAI->mCritter->getCenter();
        Vec vel = dir * 7.5f + Vec(0.0f, 0.0f, 10.0f);
        Vec gravity(0.0f, 0.0f, -20.0f);
        new Blob(critter, Vec(at), Vec(vel), Vec(gravity));
        mStep = 0;
        return 0;
    }
    return 1;
}

// 0x8003EB84
void SpitBlobTask::onResume()
{
    mStep = 0;
}

// 0x8003EB90
int SpitBlobTask::onEvent(const char* msg)
{
    return 1;
}

void startWalkToMiddle(CritterAI* ai);

// Aku's blob form: morphs in, sends out a shockwave, spits blobs, fights until its timer runs
// out, then changes back into Aku's legs
class AkuBlobTask : public AITask {
public:
    // 0x8003EB98
    AkuBlobTask(CritterAI* ai) : mDuration(ai->getManager(), 5), mTimer(ai->getManager(), 5) {}
    // 0x8003EC08
    ~AkuBlobTask() {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(const char* msg);

    /* 0x14 */ FrameTimer mDuration;  // how long it stays a blob
    /* 0x38 */ FrameTimer mTimer;
};

// 0x800383A8
int AkuBlobTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    ai->fall(critter->getRotation());
    if (critter->mOpacity != 1.0f) {
        return 3;
    }
    switch (mStep) {
    case 0:
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        playAnimByName(ai, "morph_in", 5, 0);
        mStep++;
        return 0;
    case 1:
        ai->addTask(new BlobShockwaveTask);
        mStep++;
        return 2;
    case 2:
        ai->addTask(new SpitBlobTask);
        mStep++;
        return 2;
    case 3:
        ai->mIgnoredMessages.clear();
        ai->playAnim(1, 2);
        startWalkToMiddle(ai);
        mStep++;
        return 0;
    case 4:
        mDuration.startTimer(15.0f);
        mStep++;
        return 0;
    case 5:
        if (mDuration.mState == 3) {
            mStep = 6;
            return 0;
        }
        return 3;
    case 6:
        ai->dropOthers();
        if (randomInt(100) < 0x32) {
            akuTaunts(critter, 3, 0);
        } else {
            akuTaunts(critter, 1, 0);
        }
        startAkuChange(ai, "morph_out", "aku_legs_new", 1);
        return 1;
    default:
        return 1;
    }
    mStep++;
    return 0;
}

// 0x8003EC70
void AkuBlobTask::onResume()
{
}

// 0x8003EC74
int AkuBlobTask::onEvent(const char* msg)
{
    mStep = 3;
    return 1;
}

// 0x8003EC84
void makeAkuBlob(CritterAI* ai, const char* arg)
{
    ai->addTask(new AkuBlobTask(ai));
    ai->mCritter->setFlags(ai->mCritter->mFlags | 0x200);
}

// Walks back to the middle of the arena
class WalkToMiddleTask : public AITask {
public:
    // 0x8003ED14
    WalkToMiddleTask(CritterAI* ai) : mTimer(ai->Task::mManager, 5) {}
    // 0x8003ED70
    ~WalkToMiddleTask() {}
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ FrameTimer mTimer;
};

// 0x80038754
int WalkToMiddleTask::step()
{
    // NON-MATCHING: 67 of 105 instructions differ (ours has 1 fewer), starting before the call to
    // MovementController::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Species* species = critter->mSpecies;
    Vec to(0.0f, 0.0f, critter->mPosition.mZ);
    Vec pos = to - critter->mPosition;
    if (ai->mCritter->mAnim != 1) {
        ai->playAnim(1, 2);
    }
    if (pos.lengthSquared() > 0.25f) {
        scaleToLength(pos, species->mWalkSpeed);
        int done;
        Quat rot = turnTowards(species->mTurnSpeed, critter->getRotation(), pos, &done);
        ai->CritterController::mVelocity = pos;
        if (!ai->moveCritter(ai->Task::mManager->mScaledFrameTime, rot, pos, 1, 0)) {
            return 1;
        }
        return 3;
    }
    return 1;
}

// 0x8003EDCC
void WalkToMiddleTask::onSuspend()
{
}

// 0x8003EDD0
void WalkToMiddleTask::onResume()
{
}

// 0x8003EDD4
void startWalkToMiddle(CritterAI* ai)
{
    ai->addTask(new WalkToMiddleTask(ai));
}

void startPiranhaCharge(CritterAI* ai);

// The piranha: morphs in, charges a few times, then changes back into the blob
class PiranhaTask : public AITask {
public:
    // 0x8003EE40
    PiranhaTask(CritterAI* ai) : mTimer(ai->Task::mManager, 5) {}
    // 0x8003EE9C
    ~PiranhaTask() { mTimer.stopTimer(); }
    virtual int step();

    /* 0x14 */ FrameTimer mTimer;
};

// 0x800388F8
int PiranhaTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mInvulnerable = 1;
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
    if (critter->mOpacity != 1.0f) {
        return 3;
    }
    switch (mStep) {
    case 0:
        ai->playAnim(0xEC, 5);
        mStep++;
        return 0;
    case 2:
        startPiranhaCharge(ai);
        mStep++;
        return 0;
    case 3:
        ai->playAnim(0xEE, 5);
        mStep++;
        return 0;
    case 1:
    case 4:
        ai->waitAnim();
        mStep++;
        return 0;
    default:
        startAkuChange(ai, "morph_out", "aku_blob", 1);
        return 1;
    }
}

// 0x8003EF04
void makeAkuPiranhaNew(CritterAI* ai, const char* arg)
{
    ai->addTask(new PiranhaTask(ai));
}

// The piranha charges forward until it hits a wall (and is stunned, shaking the camera), an
// object (which gets a blast) or the player (who is hit and pushed)
class PiranhaChargeTask : public AITask {
public:
    // 0x8003EF70: the implicit destructor
    virtual int step();
};

// 0x80038B34
int PiranhaChargeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes smaller; 236 of 483 instructions
    // differ (ours has 13 more), starting before the call to MovementController::playAnim.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (critter->mOpacity != 1.0f) {
        return 3;
    }
    switch (mStep) {
    case 0:
        ai->playAnim(0xED, 2);
        mStep++;
        return 0;
    case 1: {
        SweepHit hit;
        Vec ctr = critter->getCenter();
        Vec fwd = critter->getRotation().getYAxis();
        scaleToLength(fwd, 4.0f);
        BoxTree* things = (BoxTree*)g_sim->things;
        Vec to = critter->mPosition + ai->CritterController::mVelocity * ai->getManager()->mScaledFrameTime;
        if (sweepTree(things, critter, critter->mPosition, to, 0.0f, critter->getRadius(), critter->getRadius(), 0x10, &hit)) {
            if (!hit.mThing->asCritter()) {
                if (hit.mThing->isPlatform()) {
                    ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, 0.5f)));
                    hit.mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit.mThing, Vec(hit.mPoint))));
                } else {
                    if (hit.isSteep()) {
                        ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, 0.5f)));
                        blastAround(4.0f, mAI->mCritter);
                        Vec center = critter->getCenter();
                        void* sound = findSoundResource("characters/aku_legs_new/sounds/dialog/aku_ouch_4", 0);
                        if (sound) {
                            playSoundOnce((const SoundData*)sound, 0x20, 0, center);
                        }
                        mStep++;
                    }
                }
            } else if (hit.mThing == getPlayer()) {
                Vec dir = (-Vec(fwd.mX, fwd.mY, 0.0f)).normalized();
                Vec push = dir * 30.0f + Vec(0.0f, 0.0f, fastSqrt(1000.0f));
                getPlayer()->handleMessage(tempPtr(HitMessage(critter, Vec(critter->mPosition), 1.0f, 0x14, -1, 0)));
                getPlayer()->handleMessage(tempPtr(KnockbackMessage(critter, push, 0x14)));
            }
        }
        scaleToLength(fwd, 50.0f);
        fwd.mZ = 0.0f;
        int done;
        Quat rot = turnTowards(critter->mSpecies->mTurnSpeed, critter->getRotation(), fwd, &done);
        ai->CritterController::mVelocity = fwd;
        float timeStep = ai->getManager()->mScaledFrameTime;
        Vec next = critter->getCenter() + ai->CritterController::mVelocity * ai->getManager()->mScaledFrameTime;
        critter->moveTo(timeStep, next, rot);
        return 3;
    }
    }
    return 1;
}

// 0x8003EFA0
// The piranha charges
void startPiranhaCharge(CritterAI* ai)
{
    ai->addTask(new PiranhaChargeTask);
}

// The piranha's rocks
static ProjectileDesc s_akuPiranhaShot = {
    "characters/aku_piranha_new/fx/fx_projectile",
    "characters/aku_piranha_new/fx/fx_targethit",
    "characters/aku_piranha_new/fx/fx_groundhit",
    "characters/aku_piranha_new/fx/fx_groundhit",
    "characters/aku_piranha_new/fx/fx_groundhit",
    0,
    30.0f,
    0,
    1,
    "stalactite",
    0,
};

// 0x8003928C
// The piranha drops five rocks near where the player will be (now and then right on the player)
void piranhaDropRocks(AITask* task)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 141 of 187 instructions differ
    // (ours has 13 fewer), starting before the call to randomFloat.
    CritterAI* ai = task->mAI;
    for (int i = 5; i != 0; i--) {
        Critter* critter = ai->mCritter;
        Vec jitter(randomFloat(-4.0f, 4.0f), randomFloat(-4.0f, 4.0f), randomFloat(-0.0f, 0.0f));
        if (randomInt(100) < 10) {
            jitter = Vec(0.0f, 0.0f, 0.0f);
        }
        CellPosition at;
        Critter* player = getPlayer();
        Vec ahead = player->getCenter() + player->getVelocity() * 45.0f * ai->Task::mManager->mScaledFrameTime;
        at.mPosition = jitter + (ahead + Vec(0.0f, 0.0f, 10.0f));
        at.mCell = getThingCell(getPlayer()).mIndex;
        Vec zero(0.0f, 0.0f, 0.0f);
        Vec gravity(0.0f, 0.0f, -50.0f);
        Projectile* proj = fireProjectile(&s_akuPiranhaShot, critter, &at, &zero, &gravity, 0, 0.0f);
        proj->mHitsAll = 1;
        if (proj) {
            proj->launch(s_akuPiranhaShot.mEffect, 1, 0);
        }
    }
}

// The piranha drops rocks, once
class PiranhaRocksTask : public AITask {
public:
    // 0x8003EFFC: the implicit destructor
    virtual int step();
};

// 0x8003F02C
int PiranhaRocksTask::step()
{
    if (getPlayer()->mHealth < 1) {
        return 1;
    }
    if (mStep == 0) {
        piranhaDropRocks(this);
        mStep++;
        return 0;
    }
    return 1;
}

// The behaviours of this file, and the level variables they set
JACK_BEHAVIOUR("hunter", makeHunter);
JACK_BEHAVIOUR("hunter_message", hunterMessage);
JACK_BEHAVIOUR("zombie_new_1", makeZombieNew1);
JACK_BEHAVIOUR("zombie_new_1_message", zombieNew1Message);
JACK_BEHAVIOUR("zombie_new_3", makeZombieNew3);
JACK_BEHAVIOUR("zombie_new_3_message", zombieNew3Message);
SharedVarHandle g_disableForceField1("disableForceField_1", 0.0f);
SharedVarHandle g_disableForceField2("disableForceField_2", 0.0f);
SharedVarHandle g_disableForceField3("disableForceField_3", 0.0f);
SharedVarHandle g_spawnMadJack("spawnMadJack", 1.0f);
JACK_BEHAVIOUR("madjack", makeMadJack);
JACK_BEHAVIOUR("madjack_message", madJackMessages);
JACK_BEHAVIOUR("scotsman_new", makeScotsmanNew);
JACK_BEHAVIOUR("scotsman_new_message", scotsmanMessages);
JACK_BEHAVIOUR("minion_new_sword", makeMinionNewSword);
JACK_BEHAVIOUR("minion_new_sword_message", minionNewSwordMessage);
JACK_BEHAVIOUR("boss_rock", makeBossRock);
JACK_BEHAVIOUR("boss_rock_message", rockBossMessages);
JACK_BEHAVIOUR("madjackmachine", makeMadJackMachine);
JACK_BEHAVIOUR("madjackmachine_message", madJackMachineMessages);
SharedVarHandle g_akuDefeated("aku_defeated", 0.0f);
JACK_BEHAVIOUR("aku_legs_new", makeAkuLegsNew);
JACK_BEHAVIOUR("aku_legs_new_message", akuLegsMessages);
JACK_BEHAVIOUR("aku_dragon_new", makeAkuDragonNew);
JACK_BEHAVIOUR("aku_dragon_new_message", akuDragonNewMessage);
JACK_BEHAVIOUR("aku_blob_minion", makeAkuBlobMinion);
JACK_BEHAVIOUR("aku_blob", makeAkuBlob);
JACK_BEHAVIOUR("aku_blob_message", blobMessages);
JACK_BEHAVIOUR("aku_piranha_new", makeAkuPiranhaNew);
JACK_BEHAVIOUR("aku_piranha_new_message", akuLegsMessages);

// 0x8003F208
// Defined last: the earlier functions call them (they are the file's last deferred functions)
void ForceFieldState::showField(int now)
{
    mTarget = 1.0f;
    if (!now) {
        mLevel = 1.0f;
    }
}

// 0x8003F224
void ForceFieldState::hideField(int now)
{
    mTarget = 0.0f;
    if (!now) {
        mLevel = 0.0f;
    }
}

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

#include "elem/unk_static88.h"
