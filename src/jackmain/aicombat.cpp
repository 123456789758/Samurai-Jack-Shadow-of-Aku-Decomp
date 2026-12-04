#line 2 "c:/ad/jack/src/jackmain/aicombat.cpp"
// The newer enemies' combat (the hunter, the new zombies, Mad Jack and his machine, the Scotsman,
// the sword minions, the rock boss and Aku's new forms): combat helpers (facing and line-of-sight
// tests, bone positions, sparks and water effects) and behaviour tasks of the AI controller, with
// their factories and message handlers. The names are made up, and the unmatched functions keep
// their address names.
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
int getSpeciesDamage(Species* p);      // its damage (jackmain/species.cpp)
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
void makeTranslation(Mat& m, const Vec& t);
void fn_801948A8(Mat& m, const Vec& axis, float a);  // rotation about an axis
void startAttack(float t, CritterAI* ai, const char* name, int a);
void* fn_800D408C(Species* p, const char* name);  // an animation by name
int fn_800D4114(Species* p, const char* name);
int getSpeciesHealth(Species* p);  // its health (jackmain/species.cpp)

static inline float fn_aicombat_inline(float x, float lo, float hi)  // clamps
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// Plays one of Jack's sword sparks at p
void fn_8001C5D0(const Vec& p)
{
    // NON-MATCHING: 26 of 92 instructions differ (ours has 4 more), starting before the call to
    // randomInt.
    Mat m;
    makeTranslation(m, p);
    EffectHandle fx;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    CellList cells;
    const char* name = names[randomInt(0, 4)];
    CellId id = getThingCell(fn_8000E4D0_inline());
    if (id.isValid()) {
        cells.pushBack(id);
    }
    fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
}

// A blast message: something exploded at a point
struct BlastMessage {
    BlastMessage(Critter* from, const Vec& p) : unk0(3), unk8(p.mX, p.mY, p.mZ)
    {
        unk4 = from;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
};

// 0x8001C730
// Tells everything within r of the character that isn't a character about a blast
void blastAround(float radius, Critter* critter)
{
    BoxTreeLeafVector found(0);
    unsigned long count = fn_8014949C((BoxTree*)g_sim->things, critter->mPosition, radius, found);
    for (unsigned long i = 0; i < count; i++) {
        Thing* thing = (Thing*)found[i];
        if (!thing->asCritter()) {
            const Vec& pos = critter->mPosition;
            thing->handleMessage(tempPtr(BlastMessage(critter, pos)));
        }
    }
}

// A bone's position in the world
static inline Vec fn_8001C858_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec p;
    transformPoint(m, v, p);
    return p;
}

// 0x8001C858
Vec fn_8001C858(Critter* critter, const char* bone)
{
    if (!critter) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    int valueB = critter->findBone(bone);
    BoneInfo bm;
    Mat matrix;
    critter->getBone(valueB, &bm);
    critter->getMatrix(matrix);
    PSMTX44Concat(bm.mMatrix.mValues, matrix.mValues, matrix.mValues);
    Vec pos = fn_8001C858_inline(matrix, Vec(0.0f, 0.0f, 0.0f));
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
static inline Mat fn_8001C964_inline2(const Mat& a, const Mat& b)
{
    Mat m;
    PSMTX44Concat(a.mValues, b.mValues, m.mValues);
    return m;
}

// The character (its reference, read again at each use)
static inline Critter* fn_8001C964_inline(const WadeTask* t)
{
    return (Critter*)t->mThing.get();
}

void WadeTask::update()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 111 of 698 instructions differ (ours has 4 fewer),
    // starting before the call to fn_8001C858.
    if (!fn_8001C964_inline(this)) {
        return;
    }
    Vec at;
    int in = 0;
    Vec base = fn_8001C964_inline(this)->mPosition - Vec(0.0f, 0.0f, 1.0f);
    Vec lo(base.mX, base.mY, base.mZ + 0.5f);  // unused
    Vec hi(base.mX, base.mY, base.mZ + 2.5f);  // unused
    Vec p = fn_8001C858(fn_8001C964_inline(this), "root");
    SweepHit hit;
    if (fn_80149624((BoxTree*)g_sim->things, fn_8001C964_inline(this), p + Vec(0.0f, 0.0f, 2.0f), p - Vec(0.0f, 0.0f, 1.0f), 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
        at = hit.mPoint;
        g_wadeRippleFrames++;
        Vec v = *mThingVelocity;
        if (v.lengthSquared() == 0.0f) {
            Vec d;
            Quat q;
            fn_8001C964_inline(this)->mAnimPlayer->fn_800F109C(fn_8001C964_inline(this)->Task::mManager->mScaledFrameTime, &d, &q, 0);
            d *= (1.0f / fn_8001C964_inline(this)->Task::mManager->mScaledFrameTime * 60.0f);
            v = d * fn_8001C964_inline(this)->mSpecies->mRunSpeed;
        }
        float s = fastSqrt(v.lengthSquared());
        float speed = 0.0f;
        if (0.0f < s) {
            speed = fn_8001C964_inline(this)->mSpecies->mRunSpeed;
            if (s < speed) {
                speed = s;
            }
        }
        float f = speed / fn_8001C964_inline(this)->mSpecies->mRunSpeed;
        if (g_wadeRippleFrames > 20.0f - f * 18.0f) {
            g_wadeRippleFrames = 0;
            Mat t;
            makeTranslation(t, at);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), rand());
            t = fn_8001C964_inline2(r, t);
            EffectHandle fx;
            {
                CellList cells(getThingCell(fn_8001C964_inline(this)));
                fx.fn_800FE2E8("fx/fx_ripple", &cells, 0, 0, &t, -1);
            }
            fx.stop(0);
            {
                CellList cells(getThingCell(fn_8001C964_inline(this)));
                fx.setCells(cells);
            }
        }
        in = 1;
        if (!mWasInWater && 0.5f < f) {
            Mat t;
            makeTranslation(t, at);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), rand());
            t = fn_8001C964_inline2(r, t);
            EffectHandle fx;
            {
                CellList cells(getThingCell(fn_8001C964_inline(this)));
                fx.fn_800FE2E8("fx/fx_splash", &cells, 0, 0, &t, -1);
            }
            fx.stop(0);
            {
                CellList cells(getThingCell(fn_8001C964_inline(this)));
                fx.setCells(cells);
            }
        }
    }
    mWasInWater = in;
    mLastPos = fn_8001C964_inline(this)->getCenter();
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

int KnockedBackTask::step()
{
    // NON-MATCHING: 25 of 253 instructions differ, starting before the call to sweepCritter.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (mStep) {
    case 0:
        if (!c->unk1B8) {
            if (!c->mHealth && !(c->mFlags & 0x1000000)) {
                ai->startBreakApart();
                return 1;
            }
            c->playAnim(ai->fn_80005A98(0x70, 0), 4);
            mStep++;
        } else {
            if (c->mAnim != 0x53) {
                return 1;
            }
            c->playAnim(0xAC, 4);
            mStep++;
        }
    case 1:
        if (c->mKnockback != 0.0f) {
            Vec d = fn_8000E4D0_inline()->mPosition - c->mPosition;
            d[2] = 0.0f;
            fn_vecops_inline2(d, c->mSpecies->mKnockback * c->mKnockback);
            SweepHit hit;
            {
                Vec to = c->mPosition - d;
                if (sweepCritter(c, c->getRadius(), c->mPosition, to, &hit, 0x10)) {
                    float l = fn_vecops_inline3(c->mPosition, hit.mPoint);
                    if (l < c->mKnockback * c->mSpecies->mKnockback) {
                        fn_vecops_inline2(d, l);
                    }
                }
            }
            Vec pos = c->mPosition - d;
            c->fn_800683D4(0.0f, pos, c->getRotation());
            ai->fn_80005318(c->getRotation());
            mStep++;
            return 3;
        }
        c->mFlashTime = 0x14;
        mStep = 2;
    case 2:
        if (mAI->fn_800063C4()) {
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
        sendStackEvent(mStack, (int)"");
    }
}

// 0x8001D840
// The angle between where the character faces and the player
float angleToPlayer(Critter* critter)
{
    float valueA = getHeading(critter->getRotation().getYAxis());
    const Vec& pos = critter->mPosition;
    float valueB = getHeading(fn_8000E4D0_inline()->mPosition - pos);
    return wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
}

// 0x8001D934
// The angle between where the player faces and the character
float angleFromPlayer(Critter* critter)
{
    float valueA = getHeading(fn_8000E4D0_inline()->getRotation().getYAxis());
    const Vec& pos = critter->mPosition;
    float valueB = getHeading(pos - fn_8000E4D0_inline()->mPosition);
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
        if (sweepCritter(critter, 1.0f, critter->mPosition, fn_8000E4D0_inline()->mPosition, &hit, 0x10) &&
            hit.mThing != fn_8000E4D0_inline()) {
            return 0;
        }
    }
    return 1;
}

// Whether the player is within an angle (degrees) of where a bone of the character points
int fn_8001DB2C(float deg, Critter* c, const char* bone, int clear)
{
    // NON-MATCHING: ours calls Quat::setFromMatrix where the original inlines it; the
    // original's stack frame is 0x10 bytes smaller; 79 of 165 instructions differ (ours has 3
    // more), starting before the call to strlen.
    if (strlen(bone) == 0) {
        return 0;
    }
    int b = c->findBone(bone);
    BoneInfo bm;
    Mat m;
    c->getBone(b, &bm);
    c->getMatrix(m);
    PSMTX44Concat(bm.mMatrix.mValues, m.mValues, m.mValues);
    Vec at;
    transformPoint(m, Vec(0.0f, 0.0f, 0.0f), at);
    Vec p = at;
    Quat q = c->getRotation();
    q *= Quat(m);
    float a = getHeading(q.getYAxis());
    float d = getHeading(fn_8000E4D0_inline()->mPosition - p);
    float r = wrapValue(a - d, -3.1415927f, 3.1415927f);
    if (absValue(r) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        SweepHit hit;
        if (sweepCritter(c, 1.0f, p, fn_8000E4D0_inline()->mPosition, &hit, 0x10) &&
            hit.mThing != fn_8000E4D0_inline()) {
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
        if (sweepCritter(critter, 1.0f, critter->mPosition, fn_8000E4D0_inline()->mPosition, &hit, 0x10) &&
            hit.mThing != fn_8000E4D0_inline()) {
            return 0;
        }
    }
    return 1;
}

// Dodges (backwards, sideways) if there is room
int fn_8001DEB0(CritterAI* ai)
{
    Critter* c = ai->mCritter;
    float r = c->getRadius();
    const Vec& p = c->mPosition;
    SweepHit hit;
    Vec to = p + -c->getRotation().getXAxis() * 2.0f;
    if (sweepCritter(c, r, p, to, &hit, 0x10) == 1) {
        return 0;
    }
    startAnimTowardsPlayer(ai, 200, 5, 1.0f);
    return 1;
}

int fn_8001E018(CritterAI* ai)
{
    Critter* c = ai->mCritter;
    float r = c->getRadius();
    const Vec& p = c->mPosition;
    SweepHit hit;
    Vec to = p + c->getRotation().getXAxis() * 2.0f;
    if (sweepCritter(c, r, p, to, &hit, 0x10) == 1) {
        return 0;
    }
    startAnimTowardsPlayer(ai, 199, 5, 1.0f);
    return 1;
}

int fn_8001E168(CritterAI* ai)
{
    Critter* c = ai->mCritter;
    float r = c->getRadius();
    const Vec& p = c->mPosition;
    SweepHit hit;
    Vec to = p + -c->getRotation().getYAxis() * 2.0f;
    if (sweepCritter(c, r, p, to, &hit, 0x10) == 1) {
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
static inline Vec fn_8000EBC8_inline(Critter* c, int a)
{
    const WeaponBone& r = c->mWeaponTracker->fn_80087250(a);
    return r.fn_80086B44_inline();
}

// The new enemies' weapon hits
void fn_8001E2D0(Critter* c, int a, SweepHit* hit)
{
    // NON-MATCHING: 22 of 246 instructions differ, starting before the call to
    // Critter::fn_8006B860.
    Vec pos = fn_8000EBC8_inline(c, a);
    Critter* o = (Critter*)hit->mThing->asCritter();
    if (o != fn_8000E4D0_inline()) {
        return;
    }
    WeaponHitSettings* w = (WeaponHitSettings*)c->unk208;
    if (!w) {
        o->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 1.0f, getSpeciesDamage(c->mSpecies), -1, 0)));
        return;
    }
    int damage = w->mDamage;
    if (w->mKnocksDown) {
        SenderMessage m(0x2A, c);
        o->handleMessage(&m);
    }
    if (w->mOnlyWhenDown && !fn_8000E4D0_inline()->fn_8006B860()) {
        Vec d = (fn_8000E4D0_inline()->mPosition - c->mPosition).normalized();
        d.mZ = 0.0f;
        Vec v = d * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 1.0f, damage, -1, 0)));
        fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
    } else {
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 1.0f, damage, -1, 0)));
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
        unkC = 1.0f;
        unk0 = 0x17;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float unkC;
};

int RumbleBoneTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 31 of 57 instructions differ
    // (ours has 2 fewer), starting before the call to CameraStack::top.
    Critter* c = mAI->mCritter;
    int b = c->findBone("m_rumble");
    if (b) {
        BoneInfo m;
        c->getBone(b, &m);
        if (m.mMatrix.mValues[3][1] != 0.0f) {
            Critter* o = ((Critter*)g_sim->cameraStack->top());
            BoneShakeMessage msg;
            o->handleMessage(&msg);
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
    switch (unk10) {
    case 0:
        mFrames = 0;
        ai->playAnimAndWait(2);
        unk10++;
        return 3;
    case 1: {
        int result = randomInt(1000);
        if (300 < mFrames++ && result < 10) {
            unk10++;
        }
        return 3;
    }
    case 2:
        ai->playAnim(ai->fn_80005A98(0xC, 0), 4);
        unk10++;
        return 0;
    case 3:
        if (ai->fn_800063C4()) {
            unk10 = 0;
            return 0;
        }
        return 3;
    }
    return 1;
}

// Makes the controller answer every message
static inline void fn_8001E89C_inline(CritterAI* ai)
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
    if (unk10 == 0) {
        fn_8001E89C_inline(ai);
        startAnimTowardsPlayer(ai, mAnim, 5, 1.0f);
        unk10++;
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
    if (unk10 == 0) {
        if (25.0f < (critter->mPosition - fn_8000E4D0_inline()->mPosition).lengthSquared()) {
            startAnimTowardsPlayer(mAI, 0x4A, 5, 1.0f);
        }
        unk10++;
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
    virtual int onEvent(int msg);
    int blockAnim();  // the block animation for the direction

    /* 0x14 */ int mBlockAttack;  // plays the block as an attack
    /* 0x18 */ float mTimeLeft;
    /* 0x1C */ float unk1C;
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
    switch (unk10) {
    case 0: {
        mTimeLeft = 0.5f;
        if (!critter->fn_8006B860()) {
            critter->fn_8006B858(1);
        }
        int anim = ai->fn_80005A98(0x52, 0);
        if (mBlockAttack != 0) {
            startAnimTowardsPlayer(ai, anim, 2, 1.0f);
        } else {
            ai->rootMotion(anim, 2, 1.0f);
        }
        critter->mAnimPlayer->mBlendTime = 0.0033333336f;
        unk10++;
        return 3;
    }
    case 1:
        if (critter->fn_8006B860()) {
            mTimeLeft -= ai->Task::mManager->mScaledFrameTime;
            if (mTimeLeft <= 0.0f) {
                critter->fn_8006B858(0);
                critter->mAIState = 1;
                ai->playAnim(1, 2);
            } else {
                return 3;
            }
        }
        break;
    case 2: {
        mTimeLeft = 0.5f;
        critter->fn_800696B0();
        if (mHitFrom == -1) {
            startAnimTowardsPlayer(ai, ai->fn_80005A98(0xCF, 0), 4, 1.0f);
        } else {
            ai->rootMotion(blockAnim(), 5, 1.0f);
        }
        unk10 = 3;
        return 0;
    }
    case 3:
        critter->stopHitEffect();
        unk10 = 1;
        return 0;
    }
    return 1;
}

// 0x8003A5C0
int BlockAndHitTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str) {
        if (strcmp(str, "BLOCK") == 0) {
            unk10 = 2;
            mHitFrom = -1;
        } else if (strcmp(str, "BLOCK_F") == 0) {
            unk10 = 2;
            mHitFrom = 0;
        } else if (strcmp(str, "BLOCK_L") == 0) {
            unk10 = 2;
            mHitFrom = 1;
        } else if (strcmp(str, "BLOCK_R") == 0) {
            unk10 = 2;
            mHitFrom = 2;
        } else if (strcmp(str, "BLOCK_BL") == 0) {
            unk10 = 2;
            mHitFrom = 3;
        } else if (strcmp(str, "BLOCK_BR") == 0) {
            unk10 = 2;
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
    task->unk1C = time;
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
    if (unk10 != 0) {
        return 1;
    }
    startAnimTowardsPlayer(ai, ai->fn_80005A98(0xCF, 0), 4, 1.0f);
    unk10++;
    return 0;
}

// Blocks, then counters with the "att_block" attack
class BlockCounterTask : public AITask {
public:
    // 0x8003A850: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ float unk18;
};

// 0x8001ED74
int BlockCounterTask::step()
{
    CritterAI* ai = mAI;
    if (unk10 == 0) {
        startBlockAndHit(ai, unk14, unk18);
        unk10++;
        return 0;
    }
    if (unk10 == 1) {
        fn_8001E89C_inline(ai);
        startAttack(1.0f, ai, "att_block", 0);
        unk10++;
        return 0;
    }
    return 1;
}

// 0x8003A880
// Blocks, then counters
void startBlockCounter(float time, CritterAI* ai, int attack)
{
    BlockCounterTask* task = new BlockCounterTask;
    task->unk14 = attack;
    task->unk18 = time;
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
    sendStackEvent(task->mStack, (int)event);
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
    switch (unk10) {
    case 0:
        critter->mFlashTime = 10;
        if (critter->mHealth <= 0) {
            ai->startBreakApart();
            break;
        }
        ai->rootMotion(ai->fn_80005A98(0x70, 0), 4, 1.0f);
        unk10++;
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

int AnimTowardsPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 55 of 148 instructions differ
    // (ours has 7 more), starting before the call to Critter::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (unk10 == 0) {
        c->playAnim(mAnim, mMode);
        unk10 = 1;
    }
    if (ai->mCritter->mAnim != mAnim || ai->fn_800063C4() || 1 < unk10) {
        ai->playAnim(1, 2);
        return 1;
    }
    Vec d;
    Vec pos = c->mPosition;
    Quat q;
    c->mAnimPlayer->fn_800F109C(c->getManager()->mScaledFrameTime, &d, &q, 0);
    float k = 1.0f / c->getManager()->mScaledFrameTime * 60.0f;
    Vec v(d.mX * k * mDistance, d.mY * k * mDistance, d.mZ * k * mDistance);
    float h = getHeading(fn_8000E4D0_inline()->mPosition - pos);
    Quat r;
    int done;
    r = turnToHeading(h, c->mSpecies->mTurnSpeed, c->getRotation(), &done);
    q *= r;
    Mat m;
    q.toMatrix(m);
    transformPoint(m, v, v);
    ai->CritterController::mVelocity = v;
    ai->moveWithGravity(q, v, 1, 0);
    return 3;
}

// 0x8003AA80
void AnimTowardsPlayerTask::onSuspend()
{
    sendStackEvent(mStack, (int)"");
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

int RunToPlayerTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 245 of 535 instructions differ (ours has 5 more), starting before the call
    // to sweepCritter.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E4D0_inline();
    SweepHit hit;
    if (sweepCritter(c, 0.0f, c->mPosition, p->mPosition, &hit, 0x10) && hit.mThing != p) {
        if (--mRetryFrames <= 0) {
            Vec s = c->mPosition - p->mPosition;
            s[2] = 0.0f;
            s = fn_vecops_inline4(s, Vec(0.0f, 0.0f, 1.0f));
            fn_vecops_inline2(s, 8.0f);
            bool go = false;
            if ((!sweepCritter(p, 0.0f, p->mPosition, p->mPosition + s, &hit, 0x10) ||
                 16.0f < (hit.mPoint - p->mPosition).lengthSquared()) &&
                (!sweepCritter(c, 0.0f, c->mPosition, p->mPosition + s, &hit, 0x10) ||
                 16.0f < (hit.mPoint - c->mPosition).lengthSquared())) {
                go = true;
            } else if ((!sweepCritter(p, 0.0f, p->mPosition, p->mPosition - s, &hit, 0x10) ||
                        16.0f < (hit.mPoint - p->mPosition).lengthSquared()) &&
                       (!sweepCritter(c, 0.0f, c->mPosition, p->mPosition - s, &hit, 0x10) ||
                        16.0f < (hit.mPoint - c->mPosition).lengthSquared())) {
                go = true;
                s = -s;
            }
            if (go) {
                mAI->mCritter->playAnim(0x2A, 2);
                Vec at(p->mPosition);
                at.mX += s.mX;
                at.mY += s.mY;
                at.mZ = s.mZ + c->mPosition.mZ;
                ai->walkTo(c->mSpecies->mRunSpeed, 0.025f, at, 1);
                return 3;
            }
            mRetryFrames = randomInt(5);
        }
        mAI->mCritter->playAnim(1, 2);
        mStep = 0;
        return 3;
    } else {
        if (!c->mOwner.mList) {
            return 1;
        }
        if (mStep == 0) {
            mAI->mCritter->playAnim(mAnim, 2);
            mStep++;
        }
        if (mStep != 1) {
            return 3;
        }
        Critter* me = mAI->mCritter;
        Vec d = fn_8000E4D0_inline()->mPosition - me->mPosition;
        float d2 = d.lengthSquared();
        if (d2 <= mStopDist * mStopDist) {
            return 1;
        }
        if (c->mAnim == 0x28) {
            if (fastSqrt(d2) > mRunDist) {
                ai->playAnim(0x2A, 2);
            }
            if (c->mAnim == 0x28) {
                fn_vecops_inline2(d, mAI->mCritter->mSpecies->mWalkSpeed);
                c->mAnimPlayer->setSpeed(c->mSpecies->mWalkAnimSpeed);
                goto move;
            }
        }
        fn_vecops_inline2(d, mAI->mCritter->mSpecies->mRunSpeed);
        c->mAnimPlayer->setSpeed(c->mSpecies->mRunAnimSpeed);
    move:
        d *= mSpeedFactor;
        int done;
        Quat q = mAI->fn_80044144_inline(mAI->mCritter->getRotation(), d, &done);
        ai->CritterController::mVelocity = d;
        ai->moveWithGravity(q, d, 1, 0);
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
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int mMovesWithAnim;  // moves with it
};

int RootMotionAnimTask::step()
{
    // NON-MATCHING: only offsets or constants differ near the call to AnimPlayer::fn_800F109C.
    if (mAnim) {
        CritterAI* ai = mAI;
        Critter* c = ai->mCritter;
        if (unk10 == 0) {
            c->playAnimWithSound(mAnim, unk18, unk1C);
            unk10++;
        }
        if (ai->fn_800063C4()) {
            return 1;
        }
        if (mMovesWithAnim) {
            Vec d;
            Vec pos = c->mPosition;
            Quat q;
            c->mAnimPlayer->fn_800F109C(ai->getManager()->mScaledFrameTime, &d, &q, 0);
            float k = 0.016666668f / ai->getManager()->mScaledFrameTime;
            Vec v = d * k * 60.0f;
            q *= c->getRotation();
            Mat m;
            q.toMatrix(m);
            transformPoint(m, v, v);
            ai->CritterController::mVelocity = v;
            ai->moveWithGravity(q, v, 1, 0);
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
    task->mAnim = (int)fn_800D408C(species, name);
    task->unk18 = fn_800D4114(species, name);
    task->unk1C = mode;
    task->mMovesWithAnim = move;
    ai->addTask(task);
}

AttackInfo* findAttack(Species* p, const char* name);  // an attack (jackmain/species.cpp)
void startSwitchSwords(CritterAI* ai, const char* name, int mode, float t, int a);

// Attacks: turns to the player if it may, then plays the attack by name
class AttackTask : public AITask {
public:
    // 0x8003ACF0: the implicit destructor
    virtual int step();
    virtual void onResume();

    /* 0x14 */ std::string mAttack;
    /* 0x24 */ float unk24;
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
        unk10++;
    }
    switch (unk10) {
    case 0: {
        float rate = critter->mSpecies->mTurnSpeed;
        if (!(!critter->mSpecies->mAnims[0xE2])) {
            ai->playAnim(0xE2, 4);
            rate = fabsf(angleToPlayer(critter)) / (critter->mAnimPlayer->getLength() * ai->Task::mManager->mScaledFrameTime);
        } else {
            ai->playAnim(1, 4);
        }
        if (rate >= critter->mSpecies->mTurnSpeed * 0.5f) {
            ai->fn_80044144(rate, 0.0f, 1);
        }
        unk10++;
        return 0;
    }
    case 1: {
        AttackInfo* attack = findAttack(critter->mSpecies, mAttack.c_str());
        critter->unk208 = attack;
        int count = attack ? attack->mTrackPlayer : 0;
        startSwitchSwords(ai, mAttack.c_str(), 4, unk24, count);
        unk10++;
        return 0;
    }
    }
    critter->unk208 = 0;
    return 1;
}

// 0x8003AD5C
void AttackTask::onResume()
{
    unk10 = 2;
}

// Attacks with a combo: "<name>_1", "<name>_2", ... while the player is close
class ComboAttackTask : public AITask {
public:
    // 0x8003AD68: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
    /* 0x18 */ int mMaxAttacks;  // the most attacks
    /* 0x1C */ float unk1C;
    /* 0x20 */ char mComboName[0x50];
};

// 0x8002006C
int ComboAttackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (0 < critter2->mHealth) {
        float d2 = (critter2->mPosition - critter->mPosition).lengthSquared();
        if (d2 > 100.0f || (mMaxAttacks && unk10 > mMaxAttacks)) {
            critter->mAIState = 1;
            return 1;
        }
        char name[256];
        sprintf(name, "%s_%d", mComboName, ++unk10);
        if (!fn_800D408C(critter->mSpecies, name)) {
            return 1;
        }
        startAttack(unk1C, ai, name, unk14);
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
    task->unk1C = time;
    task->unk14 = turn;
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

int WaitInReachTask::step()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 8 of 75 instructions differ (ours has 2 fewer), starting before the call to
    // fn_8001DB2C.
    Critter* c = mAI->mCritter;
    float d = fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition);
    if (!(d > mReach || !fn_8001DB2C(mAngle, c, mBone, 1))) {
        return 1;
    }
    float t = d / (fn_8000E4D0_inline()->mSpecies->mRunSpeed + 10.0f);
    if (t < 0.1f) {
        t = 0.1f;
    }
    mAI->wait((int)(t * 60.0f), 0);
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

int WalkToTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Species* p = c->mSpecies;
    Vec d = mTarget - c->mPosition;
    d[2] = 0.0f;
    float d2 = d.lengthSquared();
    switch (unk10) {
    case 0:
        if (d2 > 100.0f) {
            ai->playAnim(0x2A, 2);
            mSpeed = p->mRunSpeed;
        } else {
            ai->playAnim(0x28, 2);
            mSpeed = p->mWalkSpeed;
        }
        unk10++;
        return 0;
    case 1:
        if (d2 > mCloseEnough) {
            int done;
            Quat r = c->getRotation();
            Quat q = turnTowards(p->mTurnSpeed, r, d, &done);
            Vec v = c->localToWorld(Vec(0.0f, mSpeed, 0.0f)) - c->mPosition;
            v.mZ = 0.0f;
            queueLine(c->getCenter(), c->getCenter() + v, g_greenF, 1);
            SweepHit hit;
            Vec from = c->getCenter();
            Vec ahead = c->getCenter() + v.normalized() * c->getRadius();
            if (sweepCritter(c, c->getRadius() * 0.75f, from, ahead, &hit, 0x10) != 1) {
                ai->moveWithGravity(q, v, 1, 0);
                return 3;
            }
        }
        unk10++;
        return 0;
    default:
        ai->playAnim(1, 2);
        return 1;
    }
    unk10++;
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
void startWalkTo(float r2, CritterAI* ai, const Vec& to)
{
    WalkToTask* task = new WalkToTask;
    task->mTarget = to;
    task->mCloseEnough = r2;
    ai->addTask(task);
}

// Runs off sideways (or backwards) during an animation, facing the player
class SidestepTask : public AITask {
public:
    // 0x8003AFF0: the implicit destructor
    virtual int step();

    /* 0x14 */ int mAnim;
};

int SidestepTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 79 of 141 instructions differ
    // (ours has 1 fewer), starting before the call to MovementController::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    fn_8000E4D0_inline()->mPosition - c->mPosition;  // computed and dropped (a compiled-out debug print's argument?)
    if (unk10 == 0) {
        ai->playAnim(mAnim, 4);
        unk10++;
    }
    if (!(ai->fn_800063C4())) {
        Vec d = -c->getRotation().getXAxis() * c->mSpecies->mWalkSpeed;
        if (mAI->mCritter->mAnim == 0xCB) {
            d = -d;
        }
        Quat q = rotationFromAngles(getHeading(fn_8000E4D0_inline()->mPosition - c->mPosition), 0.0f, 0.0f);
        ai->CritterController::mVelocity = d * 60.0f;
        ai->moveWithGravity(q, d, 1, 0);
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
    virtual int fn_8003B078();
    int switchOver();

    /* 0x14 */ int mAnim;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ int mFacesPlayer;
};

// 0x8003B0A4
int SwitchSwordsTask::switchOver()
{
    Critter* me = mAI->mCritter;
    AnimPlayer* player = me->mAnimPlayer;
    if (!player) {
        return 1;
    }
    int anim = me->mResource;
    int done = 0;
    Vec start = player->fn_800F0F28(player->getTime(), "m_sword_switch", anim);
    if (mAI->fn_800063C4() || 0.0f < start.mZ) {
        done = 1;
    }
    return done;
}

int SwitchSwordsTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 88 of 217 instructions differ
    // (ours has 6 fewer), starting before the call to Critter::playAnimWithSound.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (c->mWeaponTracker && mAnim) {
        if (unk10 == 0) {
            c->mWeaponTracker->forget(-1);
            c->playAnimWithSound(mAnim, unk18, unk1C);
            c->mAnimPlayer->mBlendTime = ai->Task::mManager->mScaledFrameTime * 10.0f;
            unk10++;
        }
        if (c->mResource == mAnim) {
            if (!switchOver()) {
                if (c->mWeaponTracker) {
                    c->mWeaponTracker->fn_80086D70(-1, 0);
                    if (c->mWeaponTracker->getBoneRadius(2) != 0.0f || c->mWeaponTracker->getBoneRadius(3) != 0.0f) {
                        c->fn_800696B0();
                    } else {
                        c->stopHitEffect();
                    }
                }
                Vec d;
                Quat q;
                c->mAnimPlayer->fn_800F109C(ai->Task::mManager->mScaledFrameTime, &d, &q, 0);
                Vec v = d * (0.016666668f / ai->Task::mManager->mScaledFrameTime) * 60.0f;
                if (!mFacesPlayer) {
                    q *= c->getRotation();
                } else {
                    q = rotationFromAngles(getHeading(fn_8000E4D0_inline()->mPosition - c->mPosition), 0.0f, 0.0f);
                }
                Mat m;
                q.toMatrix(m);
                transformPoint(m, v, v);
                ai->CritterController::mVelocity = v;
                ai->moveWithGravity(q, v, 1, 0);
                return 3;
            }
        }
        c->stopHitEffect();
    }
    return 1;
}

// 0x8003B050
void SwitchSwordsTask::onResume()
{
    sendStackEvent(mStack, 0);
}

// 0x8003B078
int SwitchSwordsTask::fn_8003B078()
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
    task->mAnim = (int)fn_800D408C(species, name);
    task->unk18 = fn_800D4114(species, name);
    task->unk1C = mode;
    task->unk20 = time;
    task->mFacesPlayer = arg;
    ai->addTask(task);
}

// The hunter's weapon hits: objects get a blast, other enemies a big hit
void fn_80020C40(Critter* c, int a, SweepHit* hit)
{
    // NON-MATCHING: 9 of 100 instructions differ, starting before the call to strcmp.
    Vec pos = fn_8000EBC8_inline(c, a);
    Critter* o = (Critter*)hit->mThing->asCritter();
    if (!o) {
        BlastMessage m((Critter*)hit->mThing, hit->mPoint);
        hit->mThing->handleMessage(&m);
        return;
    }
    if (hit->mThing != fn_8000E4D0_inline()) {
        Critter* who = (Critter*)hit->mThing->asCritter();
        if (strcmp((const char*)who->mSpecies, (const char*)c->mSpecies) != 0) {
            hit->mThing->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 0.0f, 1000, -1, 0)));
            return;
        }
    }
    fn_8001E2D0(c, a, hit);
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

int KnockAboutTask::step()
{
    // NON-MATCHING: ours has an extra `stw r31, 0x14(r30)`; ours has an extra `addi r9, r9,
    // _vt.14Class_8001D44C@l` near the call to CritterAI::addTask.
    CritterAI* ai = mAI;
    if (unk10 != 0) {
        ai->playAnim(ai->fn_80005A98(1, 1), 2);
    } else {
        unk10 = 1;
        KnockedBackTask* t = new KnockedBackTask;
        t->mStep = 0;
        ai->addTask(t);
    }
    return 1;
}

// 0x80020DD0
// The new enemies' messages: hits make them block, stagger or fall; 0x24 plays an animation
void hunterMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
            ai->addTask(new GetUpTask);
            break;
        }
        float valueA = getHeading(*(const Vec*)(msg + 2) - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        if (absValue(radius) < 1.5707964f) {
            if (critter->fn_8006B860()) {
                sendNodeEvent(ai, "BLOCK");
            } else {
                startBlockAndHit(ai, 1, 0.5f);
            }
        } else {
            if (critter->fn_8006B860()) {
                critter->fn_8006B858(0);
            }
            if (!critter->unk1B8) {
                critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
                critter->setKnockback(((const float*)msg)[5]);
            } else {
                critter->setKnockback(((const float*)msg)[5] * 0.25f);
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
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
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
static inline void fn_80021150_inline(CritterAI* ai, Critter* c)
{
    float rate = c->mSpecies->mTurnSpeed;
    if (c->mSpecies->mAnims[0xE2]) {
        ai->playAnim(0xE2, 4);
        rate = fabsf(angleToPlayer(c)) / (c->mAnimPlayer->getLength() * ai->Task::mManager->mScaledFrameTime);
    } else {
        ai->playAnim(1, 4);
    }
    ai->fn_80044144(rate, 0.0f, 1);
}

// 0x80021150
int TurnBackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    switch (unk10) {
    case 0:
        ai->playAnim(ai->fn_80005A98(0xC, 1), 4);
        unk10++;
        return 0;
    case 1:
        ai->waitAnim();
        unk10++;
        return 0;
    case 2:
        fn_80021150_inline(ai, critter);
        unk10 = 0;
        return 0;
    }
    return 1;
}

// A camera shake message
struct ShakeMessage {
    ShakeMessage(int frames, float k) : unk0(0x17), unk4(0), mFrames(frames), unkC(k) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float unkC;
};

// Watches a bone of its character and shakes the camera when the bone moves
class BoneShakeWatcher : public Task {
public:
    BoneShakeWatcher(Critter* c, const char* bone)
        : Task(c->Task::mManager, 7), unk18(c), unk20(bone)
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

    /* 0x18 */ WeakRef<Critter> unk18;
    /* 0x20 */ const char* unk20;
};

void BoneShakeWatcher::update()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 32 of 148 instructions differ
    // (ours has 1 more), starting before the call to CameraStack::top.
    if (!unk18.get() || unk18->mHealth < 1) {
        return;
    }
    int b = unk18->findBone(unk20);
    if (b) {
        BoneInfo m;
        unk18->getBone(b, &m);
        if (*(float*)((char*)&m + 0x58) != 0.0f) {
            Vec d = ((Critter*)g_sim->cameraStack->top())->getCenter() - unk18->getCenter();
            float d2 = d.lengthSquared();
            float t = fn_aicombat_inline(d2, 0.0f, 625.0f);
            float k = 1.0f - t / 625.0f;
            ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, k * 0.025f)));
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
    HunterTask(CritterAI* ai) : unk14(ai->mCritter, "m_rumble") {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);

    /* 0x14 */ BoneShakeWatcher unk14;
    /* 0x38 */ float mReach;
    /* 0x3C */ int mFought;  // it has been in a fight
};

static void fn_8002127C(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: 29 of 84 instructions differ (ours has 1 fewer), starting before the call to
    // __14Class_80184D48.
    HunterTask* t = new HunterTask(ai);
    Critter* c = ai->mCritter;
    if (strlen(arg) == 0) {
        ai->mCritter->unk234 = 0;
    } else {
        ai->mCritter->unk234 = atoi(arg);
    }
    t->mFought = 0;
    t->mReach = 25.0f;
    c->setFlags(ai->mCritter->mFlags | 0x200);
    ai->addTask(t);
}

// 0x800213CC
int HunterTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, fn_80020C40);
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
        unk10++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE39C, mReach, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startHunterFight(ai);
        unk10 = 0;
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
int HunterTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        unk10 = 2;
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
    switch (unk10) {
    case 0:
        startAttack(1.0f, ai, "att_combob_1", 0);
        unk10++;
        return 0;
    case 1:
        startAttack(1.0f, ai, "fumble_begin", 0);
        unk10++;
        return 0;
    case 2:
        mode = strcmp(who, "hunter_ultra") ? 3 : 2;
        playAnimByName(ai, "fumble_idle", mode, 1);
        unk10++;
        return 0;
    case 3:
        ai->waitSeconds(5.0f, 1);
        unk10++;
        return 0;
    case 4:
        mode = strcmp(who, "hunter_ultra") ? 3 : 2;
        playAnimByName(ai, "fumble_end", mode, 1);
        unk10++;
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
    sendStackEvent(mStack, (int)"");
}

// The hunter fighting: closes in, turns to the player, then attacks or jumps
class HunterFightTask : public AITask {
public:
    // 0x8003B498: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);
};

// 0x80022380
int HunterFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float d2 = (critter2->mPosition - critter->mPosition).lengthSquared();
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (d2 < 25.0f) {
            if (!facesPlayer(180.0f, critter, 0)) {
                fn_80021150_inline(ai, critter);
            } else {
                unk10++;
            }
            return 0;
        }
        startRunToPlayer(10.0f, 3.5f, ai, 0x28, 1);
        return 3;
    case 1:
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        if (randomInt(100) < 0x14) {
            ai->addTask(new HunterFumbleTask);
            unk10 = 0;
            return 0;
        }
        if (randomInt(1000) < 5 && facesPlayer(90.0f, critter, 0) && !playerSees(90.0f, critter, 0) &&
            (critter2->mAnim == 0x2A || critter2->mAnim == 0x27)) {
            startAttack(1.0f, ai, "att_jump", 0);
            unk10++;
            return 0;
        }
        unk10 = 2;
        return 0;
    case 2:
        if ((int)randomInt(100) >= 0x33) {
            startComboAttack(1.0f, ai, "att_comboa", 3, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 3, 1);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003B4C8
void HunterFightTask::onResume()
{
    unk10 = 0;
}

// 0x8003B4D4
int HunterFightTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    unk10 = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 2 : 0;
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
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3:
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
            ai->addTask(new GetUpTask);
        } else if (*ai->unkA8 == 0) {
            if ((*(msg + 6)) < 0x3C) {
                if (critter->fn_8006B860()) {
                    sendNodeEvent(ai, "BLOCK");
                } else {
                    startBlockAndHit(ai, 1, 0.5f);
                }
            } else {
                if (!critter->fn_8006B860()) {
                    ai->playAnim(0x52, 3);
                }
                startShieldBreak(ai);
            }
        } else if (!critter->fn_8006B860()) {
            if (!critter->unk1B8) {
                critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
                critter->setKnockback(((const float*)msg)[5]);
            } else {
                critter->setKnockback(((const float*)msg)[5] * 0.25f);
            }
            startNewZombieDodge(ai);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24:
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
}

// A bone of an animation player (its matrix and whether it is overridden)

extern Mat g_zeroMatrix;

// 0x8003B584
// The new zombie's weapon hits
void newZombieWeaponHit(Critter* critter, int arg, SweepHit* hit)
{
    fn_8001E2D0(critter, arg, hit);
}

// The new zombie's shield breaks: it stops blocking and its left hand lets go of the shield
class ShieldBreakTask : public AITask {
public:
    // 0x8003B5A4: the implicit destructor
    virtual int step();
};

int ShieldBreakTask::step()
{
    // NON-MATCHING: 62 of 706 instructions differ (ours has 4 fewer), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk10) {
    case 0: {
        fn_80022380_inline(ai, 3);
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        c->mFlashTime = 10;
        ai->playAnim(0x70, 4);
        EffectHandle fx;
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8("characters/zombie_new_1/fx/fx_shieldbreak", &cells, 0,
                       static_cast<EffectHost*>(c), 0, -1);
        JointState* hand = c->mAnimPlayer->fn_800F4AFC("m_hand_l");
        if (hand) {
            static Mat lbl_802CABE0 = hand->mLocal;
            hand->mSetOutside = 1;
            hand->mLocal = g_zeroMatrix;
        }
        *ai->unkA8 = 1;
        c->fn_8006B858(0);
        unk10++;
        return 0;
    }
    case 1:
        if (c->mFlashTime < 1) {
            for (int* p = ai->mIgnoredMessages.begin(); p != ai->mIgnoredMessages.end(); p++) {
                if (*p == 3) {
                    ai->mIgnoredMessages.erase(p);
                    break;
                }
            }
        }
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    case 2:
        ai->playAnim(ai->fn_80005A98(1, 1), 4);
        ai->waitSeconds(0.5f, 0);
        unk10++;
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
    virtual int onEvent(int msg);

    /* 0x14 */ float mReach;
    /* 0x18 */ int mShieldBroken;  // its shield is broken
};

// 0x80023B78
int NewZombieTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (unk10) {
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
        unk10++;
        return 2;
    case 1: {
        startWaitInReach(360.0f, mReach, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startNewZombieFight(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

// 0x8003B660
int NewZombieTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        unk10 = 2;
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
    ai->unkA8 = &m->mShieldBroken;
    ai->addTask(m);
}

// The new zombie fighting: closes in, then attacks or blocks
class NewZombieFightTask : public AITask {
public:
    // 0x8003B78C: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);
};

// 0x8002494C
int NewZombieFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (unk10) {
    case 0: {
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            unk10++;
        } else {
            startRunToPlayer(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    }
    case 1: {
        int* blocked = ai->unkA8;
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        if ((int)randomInt(100) < 0x32) {
            startComboAttack(1.0f, ai, "att_comboa", 0, 1);
        } else if (*blocked == 0) {
            startComboAttack(1.0f, ai, "att_block", 0, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 0, 1);
        }
        unk10++;
        return 0;
    }
    case 3: {
        startAnimTowardsPlayer(ai, 1, 2, 1.0f);
        unk10++;
        return 2;
    }
    case 4:
        ai->waitSeconds(1.0f, 1);
        unk10++;
        return 0;
    case 5:
        ai->dropOthers();
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003B7BC
void NewZombieFightTask::onResume()
{
    unk10 = 0;
}

// 0x8003B7C8
int NewZombieFightTask::onEvent(int msg)
{
    unk10 = 0;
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
    if (unk10 == 0) {
        ai->addTask(new KnockAboutTask);
        unk10++;
        return 1;
    }
    if (unk10 == 1) {
        if ((int)randomInt(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10++;
        return 0;
    }
    if (unk10 == 2) {
        if ((int)randomInt(100) > 0x32) {
            startComboAttack(1.0f, ai, "att_comboa", 0, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 0, 1);
        }
        unk10++;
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
    MayBlockQuestion(Critter* from, int* answer) : unk0(0x2D), unk4(from), unk8(answer) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ int* unk8;
};

// Blocks, if the player is close or lets it
class NewZombieBlockTask : public AITask {
public:
    // 0x8003B8C0: the implicit destructor
    virtual int step();
};

int NewZombieBlockTask::step()
{
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (!(c->mAIState == 4 || 8 == c->mAIState)) {
        Vec d = p->mPosition - c->mPosition;
        float d2 = d.lengthSquared();
        if (unk10 != 0) {
            return 1;
        }
        if (*ai->unkA8 != 0) {
            return 1;
        }
        if (!(d2 < 9.0f)) {
            int ok = *ai->unkA8;
            fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(c, &ok)));
            if (!ok) {
                goto done;
            }
        }
        {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

// 0x8002550C
// The third new zombie's weapon hits: its slam shakes the camera, the ground gets a blast,
// other enemies a big hit
void bigHitOthers(Critter* critter, int arg, SweepHit* hit)
{
    AttackInfo* atk = (AttackInfo*)critter->unk208;
    EffectHandle fx;
    Mat matrix;
    makeTranslation(matrix, hit->mPoint);
    if (atk && atk->mAnimName && strcmp(atk->mAnimName, "att_combob_1") == 0) {
        float d2 = (((Critter*)g_sim->cameraStack->top())->getCenter() - critter->getCenter()).lengthSquared();
        float time = fn_aicombat_inline(d2, 0.0f, 625.0f);
        float factor = 1.0f - time / 625.0f;
        ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, factor * 0.25f)));
    }
    if (!hit->mThing->asCritter()) {
        {
            CellList cells(getThingCell(critter));
            fx.fn_800FE2E8("characters/zombie_new_3/fx/fx_ground_hit", &cells, 1, 0, &matrix, -1);
        }
        hit->mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit->mThing, hit->mPoint)));
        return;
    }
    {
        CellList cells(getThingCell(critter));
        fx.fn_800FE2E8("characters/jack3/fx/fx_spark_blade", &cells, 1, 0, &matrix, -1);
    }
    if (hit->mThing != fn_8000E4D0_inline()) {
        Critter* who = (Critter*)hit->mThing->asCritter();
        if (strcmp((const char*)who->mSpecies, (const char*)critter->mSpecies) != 0) {
            hit->mThing->handleMessage(tempPtr(HitMessage(critter, hit->mPoint, 0.0f, 1000, -1, 0)));
            return;
        }
    }
    fn_8001E2D0(critter, arg, hit);
}

// 0x80025978
// The third new zombie's messages
void zombieNew3Message(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
            ai->addTask(new GetUpTask);
            break;
        }
        float valueA = getHeading(*(const Vec*)(msg + 2) - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        if (absValue(radius) < 1.5707964f) {
            if (critter->fn_8006B860()) {
                sendNodeEvent(ai, "BLOCK");
            } else {
                startBlockAndHit(ai, 1, 0.5f);
            }
        } else {
            if (critter->fn_8006B860()) {
                critter->fn_8006B858(0);
            }
            if (!critter->unk1B8) {
                critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
                critter->setKnockback(((const float*)msg)[5]);
            } else {
                critter->setKnockback(((const float*)msg)[5] * 0.25f);
            }
            ai->addTask(new KnockAboutTask);
        }
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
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
    virtual int onEvent(int msg);

    /* 0x14 */ float mReach;
};

// 0x80025CF8
int NewZombie3Task::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (unk10) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, bigHitOthers);
            weapon->mBoneNames[3] = "m_hand_r";
            weapon->mBoneNames[9] = "m_swordtip";
        }
        ai->addTask(new FidgetTask);
        unk10++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE3A4, mReach, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startNewZombie3Fight(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

// 0x8003B920
void NewZombie3Task::onResume()
{
}

// 0x8003B924
int NewZombie3Task::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        unk10 = 2;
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
    virtual int onEvent(int msg);
};

// 0x80026278
int NewZombie3FightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 5.0f) {
            unk10++;
        } else {
            startRunToPlayer(10.0f, 3.5f, ai, 0x28, 1);
        }
        return 3;
    case 1:
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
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
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003BA40
void NewZombie3FightTask::onResume()
{
    unk10 = 0;
}

// 0x8003BA4C
int NewZombie3FightTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    unk10 = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// 0x8003BAA0
// The third new zombie fights
void startNewZombie3Fight(CritterAI* ai)
{
    ai->addTask(new NewZombie3FightTask);
}

// Mad Jack's weapon hits the player: sparks, and a hit (or a knockdown with a push)
void fn_80026A98(Critter* c, int a, SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 61 of 293 instructions differ,
    // starting before the call to makeTranslation.
    Vec pos = fn_8000EBC8_inline(c, a);
    if ((Critter*)hit->mThing->asCritter() != fn_8000E4D0_inline()) {
        return;
    }
    float amount = 0.0f;
    Mat m;
    makeTranslation(m, hit->mPoint);
    EffectHandle fx;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    const char* name = names[randomInt(0, 4)];
    {
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
    }
    if (c->mAIState & 0x20) {
        amount = 1.0f;
    }
    int damage = getSpeciesDamage(c->mSpecies);
    if (c->mAIState & 0x20) {
        Vec d = (fn_8000E4D0_inline()->mPosition - c->mPosition).normalized();
        Vec v = d * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        fn_8000E4D0_inline()->handleMessage(tempPtr(SenderMessage(0x2A, c)));
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, amount, damage, -1, 0)));
        fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
    } else {
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, amount, damage, -1, 0)));
    }
}

// 0x80026F2C
// Finds the living Mad Jack machine near the character
Critter* findMadJackMachine(CritterAI* ai)
{
    Critter* critter = ai->mCritter;
    BoxTreeLeafVector found(0);
    int count = fn_8014949C((BoxTree*)g_sim->things, critter->mPosition, 200.0f, found);
    for (int i = 0; i < count; i++) {
        Thing* thing = (Thing*)found[i];
        Critter* critter2 = (Critter*)thing->asCritter();
        if (critter2 && 0 < critter2->mHealth && strcmp((const char*)critter2->mSpecies, "madjackmachine") == 0) {
            return critter2;
        }
    }
    return 0;
}

extern SharedVarHandle g_spawnMadJack;  // "spawnMadJack"
void startMadJackDodge(CritterAI* ai);

// Mad Jack's messages: dodges arrows, blocks hits in the direction they come from, sometimes
// gets hit (and tells the machine when he dies), dodges the player's attacks
void fn_8002706C(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: 10 of 315 instructions differ, starting before the call to randomInt.
    Critter* c = ai->mCritter;
    c->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (c->mAIState == 0) {
            ai->addTask(new GetUpTask);
            break;
        }
        float a = getHeading(*(const Vec*)(msg + 2) - c->mPosition);
        float b = getHeading(c->getRotation());
        float r = wrapValue(a - b, -3.1415927f, 3.1415927f);
        if (c->fn_8006B860()) {
            if (randomInt(100) < 10 && 0x14 < msg[6]) {
                c->fn_8006B858(0);
            } else {
                const char* name;
                if (absValue(r) < 0.7853982f) {
                    name = "BLOCK_F";
                } else if (absValue(r) < 2.3561945f) {
                    name = r > 0.0f ? "BLOCK_L" : "BLOCK_R";
                } else {
                    name = r > 0.0f ? "BLOCK_BL" : "BLOCK_BR";
                }
                sendNodeEvent(ai, name);
                break;
            }
        } else {
            startBlockAndHit(ai, 0, 0.5f);
            break;
        }
        if (c->fn_8006B860()) {
            c->fn_8006B858(0);
        }
        if (!c->unk1B8) {
            c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
            c->setKnockback(((const float*)msg)[5]);
            if (c->mHealth < 1) {
                Critter* m = findMadJackMachine(ai);
                m->handleMessage(tempPtr(SenderMessage(0x30, c)));
                g_spawnMadJack.set(0.0f);
            }
        } else {
            c->setKnockback(((const float*)msg)[5] * 0.25f);
        }
        startMadJackDodge(ai);
        break;
    }
    case 0x24: {
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x2E: {
        int ok = 0;
        fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(ai->mCritter, &ok)));
        if (ok && randomInt(100) < 0x28) {
            int anim = fn_8000E4D0_inline()->mAnim;
            if (anim == 200) {
                fn_8001DEB0(ai);
            } else if (anim == 199) {
                fn_8001E018(ai);
            } else if (anim == 0xC9) {
                fn_8001E168(ai);
            }
        }
        break;
    }
    case 0x1F:
        if (c->mAIState != 0 && (const char*)msg[2] && strcmp((const char*)msg[2], "arrow") == 0 &&
            ((int)randomInt(100) < 0x32 || !fn_8001DEB0(ai))) {
            fn_8001E018(ai);
        }
        break;
    }
}

void startMadJackFight(CritterAI* ai);

// Mad Jack
class MadJackTask : public AITask {
public:
    // 0x8003BAFC: the implicit destructor
    virtual int step();
    virtual int onEvent(int msg);

    /* 0x14 */ float mReach;
};

// 0x80027558
int MadJackTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->mAIState = 0;
    switch (unk10) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, fn_80026A98);
            weapon->mBoneNames[9] = "m_swordtip";
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[0] = "L_toe";
            weapon->mBoneNames[1] = "R_toe";
        }
        ai->addTask(new FidgetTask);
        unk10++;
        return 2;
    case 1: {
        startWaitInReach(360.0f, mReach, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startMadJackFight(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

// 0x8003BB2C
int MadJackTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        unk10 = 2;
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
    virtual int onEvent(int msg);

    /* 0x14 */ Vec mFrom;  // from where
};

// 0x80028118
int JumpAwayTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (unk10 == 0) {
        critter->fn_800696B0();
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
        unk10++;
        return 0;
    }
    critter->stopHitEffect();
    return 1;
}

// 0x8003BC48
void JumpAwayTask::onResume()
{
    unk10 = 0;
}

// 0x8003BC54
int JumpAwayTask::onEvent(int msg)
{
    unk10 = 0;
    return 1;
}

// Mad Jack fighting: closes in, attacks with a combo of one to three hits, dodges
class MadJackFightTask : public AITask {
public:
    // 0x8003BC64: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);
};

// 0x800282FC
int MadJackFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (unk10) {
    case 0: {
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            unk10++;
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
            unk10++;
        } else {
            unk10 = 0;
        }
        return 0;
    }
    case 2:
        unk10 = 3;
        if (dist < 3.0f) {
            fn_8001E168(ai);
            return 0;
        }
        // fall through
    case 3:
        if ((int)randomInt(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10 = 0;
        return 0;
    case 4:
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        ai->playAnim(10, 2);
        ai->wait(300, 0);
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003BC94
void MadJackFightTask::onResume()
{
    unk10 = 0;
}

// 0x8003BCA0
int MadJackFightTask::onEvent(int msg)
{
    unk10 = 0;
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
    if (unk10 == 0) {
        ai->addTask(new KnockAboutTask);
        unk10++;
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 3);
        return 0;
    } else if (unk10 == 1) {
        if ((int)randomInt(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10++;
        return 0;
    } else if (unk10 == 2) {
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
        unk10++;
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

int MadJackBlockTask::step()
{
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (!(c->mAIState == 4 || c->mAIState == 8 || c->mAIState == 0x80)) {
        Vec d = p->mPosition - c->mPosition;
        float d2 = d.lengthSquared();
        if (unk10 != 0) {
            return 1;
        }
        if (!(d2 < 9.0f)) {
            int ok = unk10;
            fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(c, &ok)));
            if (!ok) {
                goto done;
            }
        }
        {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

void startDeathAnim(CritterAI* ai);

// The scotsman's messages: hits knock him about (or kill him), he sometimes dodges the
// player's attacks
void fn_80029228(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: only offsets or constants differ near the call to randomInt.
    Critter* c = ai->mCritter;
    c->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (c->mAIState == 0) {
            c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
            ai->addTask(new GetUpTask);
            return;
        }
        float a = getHeading(*(const Vec*)(msg + 2) - c->mPosition);
        float b = getHeading(c->getRotation());
        float r = wrapValue(a - b, -3.1415927f, 3.1415927f);
        if (c->fn_8006B860()) {
            c->fn_8006B858(0);
        }
        if (!c->unk1B8) {
            c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
            c->setKnockback(((const float*)msg)[5]);
        } else {
            c->setKnockback(((const float*)msg)[5] * 0.25f);
        }
        if (c->mHealth < 1) {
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
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x2E: {
        int ok = 0;
        fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(ai->mCritter, &ok)));
        if (ok && randomInt(100) < 0x14) {
            int anim = fn_8000E4D0_inline()->mAnim;
            if (anim == 200) {
                fn_8001DEB0(ai);
            } else if (anim == 199) {
                fn_8001E018(ai);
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
    fn_8001E2D0(critter, arg, hit);
}

// The scotsman
class ScotsmanTask : public AITask {
public:
    // 0x8003BDE8: the implicit destructor
    virtual int step();
    virtual int onEvent(int msg);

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
int ScotsmanTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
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
    virtual int onEvent(int msg);
};

// 0x8002A770
int ScotsmanFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            unk10++;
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
            unk10++;
        } else {
            unk10 = 0;
        }
        return 0;
    }
    case 3:
        if ((int)randomInt(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003BF38
void ScotsmanFightTask::onResume()
{
    unk10 = 0;
}

// 0x8003BF44
int ScotsmanFightTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    unk10 = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 1 : 0;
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
    if (unk10 == 0) {
        ai->playAnim(0x67, 4);
        unk10++;
        return 0;
    }
    if (!ai->fn_800063C4()) {
        return 3;
    }
    ai->mCritter->fn_v22(0);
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

int ScotsmanBlockTask::step()
{
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (!(c->mAIState == 4 || c->mAIState == 8 || c->mAIState == 0x80)) {
        Vec d = p->mPosition - c->mPosition;
        float d2 = d.lengthSquared();
        if (unk10 != 0) {
            return 1;
        }
        if (!(d2 < 9.0f)) {
            int ok = unk10;
            fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(c, &ok)));
            if (!ok) {
                goto done;
            }
        }
        {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

// The new sword minion's weapon hits the player: sparks, a knockdown if the attack does it,
// and a hit (with a push unless the attack doesn't push or the player blocks)
void fn_8002ADE8(Critter* c, int a, SweepHit* hit)
{
    // NON-MATCHING: 80 of 299 instructions differ (ours has 3 more), starting before the call to
    // makeTranslation.
    Vec pos = fn_8000EBC8_inline(c, a);
    if ((Critter*)hit->mThing->asCritter() != fn_8000E4D0_inline()) {
        return;
    }
    float amount = 0.0f;
    AttackInfo* atk = (AttackInfo*)c->unk208;
    Mat m;
    makeTranslation(m, hit->mPoint);
    EffectHandle fx;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    const char* name = names[randomInt(0, 4)];
    {
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
    }
    int damage = atk->mDamage;
    if (atk->mUnblockable) {
        fn_8000E4D0_inline()->handleMessage(tempPtr(SenderMessage(0x2A, c)));
    }
    if (atk->mKnockdown && !fn_8000E4D0_inline()->fn_8006B860()) {
        Vec d = (fn_8000E4D0_inline()->mPosition - c->mPosition).normalized();
        Vec v = d * 8.0f + Vec(0.0f, 0.0f, fastSqrt(200.0f));
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, Vec(hit->mPoint), amount, damage, -1, 0)));
        fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
    } else {
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, amount, damage, -1, 0)));
    }
}

void startSwordMinionDodge(CritterAI* ai);
void startSwordMinionHit(CritterAI* ai);

// 0x8002B288
// The new sword minion's messages: blocks hits from the front (or gets hit hard), sometimes
// dodges, dodges arrows
void minionNewSwordMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (critter->mAIState == 0) {
            critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
            ai->addTask(new GetUpTask);
            break;
        }
        float valueA = getHeading(*(const Vec*)(msg + 2) - critter->mPosition);
        float valueB = getHeading(critter->getRotation());
        float radius = wrapValue(valueA - valueB, -3.1415927f, 3.1415927f);
        int* state = ai->unkA8;
        if (absValue(radius) < 0.7853982f) {
            if (critter->fn_8006B860()) {
                if (0x3C < msg[6]) {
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
        if (critter->fn_8006B860()) {
            critter->fn_8006B858(0);
        }
        if (!critter->unk1B8) {
            critter->takeDamage((int)critter->adjustDamage(msg[6], msg[7]));
            critter->setKnockback(((const float*)msg)[5]);
        } else {
            critter->setKnockback(((const float*)msg)[5] * 0.25f);
        }
        startSwordMinionHit(ai);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x1F:
        if (critter->mAIState != 0 && (const char*)msg[2] && strcmp((const char*)msg[2], "arrow") == 0 &&
            ((int)randomInt(100) < 0x32 || !fn_8001DEB0(ai))) {
            fn_8001E018(ai);
        }
        break;
    }
}

// The new sword minion's state, which its behaviours reach through the controller
struct SwordMinionState {
    SwordMinionState(TaskManager* const& s) : mHitsInRow(0), unk4(s, 5), mDodged(0) {}
    ~SwordMinionState() { unk4.stopTimer(); }

    /* 0x00 */ int mHitsInRow;  // hits taken in a row
    /* 0x04 */ FrameTimer unk4;
    /* 0x28 */ int mDodged;  // it has dodged
};

// The new sword minion
class SwordMinionTask : public AITask {
public:
    // 0x8003C0B0: the implicit destructor
    // 0x8003C1AC
    SwordMinionTask(CritterAI* ai) : mSplashes(ai), unk48(ai->Task::mManager) {}
    virtual int step();
    virtual int onEvent(int msg);

    /* 0x14 */ WadeTask mSplashes;
    /* 0x48 */ SwordMinionState unk48;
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
    switch (unk10) {
    case 0:
        if (!ai->unkA8) {
            ai->unkA8 = (int*)&unk48;
        }
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, fn_8002ADE8);
            weapon->mBoneNames[2] = "m_gun_L";
            weapon->mBoneNames[3] = "m_gun_R";
            weapon->mBoneNames[9] = "m_swordtip_L";
            weapon->mBoneNames[10] = "m_swordtip_R";
            weapon->mBoneNames[0] = "L_toe";
            weapon->mBoneNames[1] = "R_toe";
        }
        ai->addTask(new FidgetTask);
        unk10++;
        return 2;
    case 1: {
        startWaitInReach(360.0f, mReach, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startSwordMinionFight(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

// 0x8003C2B8
int SwordMinionTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}

// The new sword minion fighting: closes in, attacks with a combo of two or three hits, dodges
class SwordMinionFightTask : public AITask {
public:
    // 0x8003C308: the implicit destructor
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);
};

// 0x8002C5A8
int SwordMinionFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 3.0f) {
            unk10++;
        } else {
            startRunToPlayer(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        int result = randomInt(100);
        int count = randomInt(2) + 2;
        if (result >= 0x33) {
            startComboAttack(1.0f, ai, "att_comboa", count, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", count, 1);
        }
        unk10++;
        return 0;
    }
    case 2:
        if (!fn_8001DEB0(ai) && !fn_8001E018(ai)) {
            fn_8001E168(ai);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003C338
void SwordMinionFightTask::onResume()
{
}

// 0x8003C33C
int SwordMinionFightTask::onEvent(int msg)
{
    unk10 = 0;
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

int SwordMinionHitTask::step()
{
    CritterAI* ai = mAI;
    SwordMinionState* s = (SwordMinionState*)ai->unkA8;
    if (unk10 == 0) {
        FrameTimer& t = s->unk4;
        if (t.mState == 3) {
            s->mHitsInRow = 0;
            t.stopTimer();
        }
        t.startTimer(2.0f);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        if (ai->mCritter->mHealth < 1) {
            t.stopTimer();
        }
        ai->addTask(new KnockAboutTask);
        if (++s->mHitsInRow >= 4) {
            ai->mIgnoredMessages.clear();
            ai->mIgnoredMessages.push_back(-1);
            s->mHitsInRow = 0;
            unk10++;
            return 0;
        }
        return 1;
    } else if (unk10 == 1) {
        if (0x32 > (int)randomInt(100) || !fn_8001DEB0(ai)) {
            fn_8001E018(ai);
        }
        unk10++;
        return 0;
    } else if (unk10 == 2) {
        if (!((int)randomInt(100) < 0x33)) {
            startComboAttack(1.0f, ai, "att_comboa", 0, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 0, 1);
        }
        unk10++;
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

int SwordMinionBlockTask::step()
{
    // NON-MATCHING: 44 of 102 instructions differ, starting before the call to facesPlayer.
    CritterAI* ai = mAI;
    Critter* p = fn_8000E4D0_inline();
    Critter* c = ai->mCritter;
    if (!(c->mAIState == 4 || c->mAIState == 8)) {
        Vec d = p->mPosition - c->mPosition;
        if (unk10 != 0) {
            return 1;
        }
        if (9.0f <= d.lengthSquared()) {
            int ok = unk10;
            fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(c, &ok)));
            if (!ok) {
                goto done;
            }
        }
        if (facesPlayer(90.0f, c, 1) && playerSees(90.0f, c, 0)) {
            startBlockAndHit(ai, 0, 0.5f);
        }
    done:
        unk10++;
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

int SwordMinionDodgeTask::step()
{
    // NON-MATCHING: the original calls CritterAI::addTask where ours inlines it; an
    // if/else is laid out the other way round; 25 of 190 instructions differ (ours has 15 fewer),
    // starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    SwordMinionState* s = (SwordMinionState*)ai->unkA8;
    if (unk10 == 0) {
        c->fn_8006B858(0);
        s->mDodged = 1;
        if (randomInt(100) < 0x32) {
            startAnimTowardsPlayer(ai, 0xAD, 5, 1.0f);
        } else {
            startAnimTowardsPlayer(ai, 0xAE, 5, 1.0f);
        }
    } else if (unk10 == 1) {
        ai->playAnim(ai->fn_80005A98(1, 1), 4);
        ai->waitSeconds(1.0f, 0);
    } else if (unk10 == 2) {
        s->mDodged = 0;
        if (mStays) {
            return 1;
        }
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        if (((int)randomInt(100) < 0x32 || !fn_8001DEB0(ai)) && !fn_8001E018(ai)) {
            fn_8001E168(ai);
        }
    } else {
        return 1;
    }
    unk10++;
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

// The rock boss's fists hit: objects get a blast (and a fist pound), the player a hit (and
// maybe a knockdown or a push)
void fn_8002D850(Critter* c, int a, SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 44 of 338 instructions differ
    // (ours has 1 fewer), starting before the call to __14Class_800FE1A0.
    Vec pos = fn_8000EBC8_inline(c, a);
    if (!hit->mThing->asCritter()) {
        hit->mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit->mThing, hit->mPoint)));
        EffectHandle unused;
        Mat t;
        makeTranslation(t, hit->mPoint);
        EffectHandle fx;
        CellList cells(getThingCell(c));
        fx.fn_800FE2E8("characters/boss_rock/fx/fx_fist_pound", &cells, 1, 0, &t, -1);
    }
    Critter* o = (Critter*)hit->mThing->asCritter();
    if (o != fn_8000E4D0_inline()) {
        return;
    }
    AttackInfo* atk = (AttackInfo*)c->unk208;
    if (!atk) {
        o->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 1.0f, getSpeciesDamage(c->mSpecies), -1, 0)));
        return;
    }
    int damage = atk->mDamage;
    if (atk->mUnblockable != 0) {
        o->handleMessage(tempPtr(SenderMessage(0x2A, c)));
    }
    if (atk->mKnockdown && !fn_8000E4D0_inline()->fn_8006B860()) {
        Vec d = (fn_8000E4D0_inline()->mPosition - c->mPosition).normalized();
        d.mZ = 0.0f;
        Vec v = d * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 1.0f, damage, -1, 0)));
        fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, damage)));
    } else {
        fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, hit->mPoint, 1.0f, damage, -1, 0)));
    }
}

void startDie(CritterAI* ai);
void startRockBossRoll(CritterAI* ai);

// The rock boss's messages: a hit wakes it up; while it isn't blocking, only hits close to its
// "abs" bone hurt it
void fn_8002DD98(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 42 of 168 instructions differ
    // (ours has 3 fewer), starting before the call to Critter::stopHitEffect.
    Critter* c = ai->mCritter;
    c->stopHitEffect();
    switch (msg[0]) {
    case 3:
        if (c->mAIState == 0) {
            sendNodeEvent(ai, "WAKE_UP");
            return;
        }
        if (!c->fn_8006B860()) {
            if (c->unk1B8) {
                return;
            }
            int b = c->findBone("abs");
            BoneInfo bm;
            Mat m;
            c->getBone(b, &bm);
            c->getMatrix(m);
            PSMTX44Concat(bm.mMatrix.mValues, m.mValues, m.mValues);
            Vec p;
            transformPoint(m, Vec(0.0f, 0.0f, 0.0f), p);
            if ((p - *(const Vec*)(msg + 2)).lengthSquared() < 3.0) {
                c->setKnockback(0.0f);
                c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
                if (c->mHealth < 1) {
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
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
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
    RockBossTask(CritterAI* ai) : unk14(ai->mCritter, "m_rumble") {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);

    /* 0x14 */ BoneShakeWatcher unk14;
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
    switch (unk10) {
    case 0:
        if (!critter->mWeaponTracker) {
            WeaponTracker* weapon = new WeaponTracker(critter, fn_8002D850);
            weapon->mBoneNames[2] = "L_hand";
            weapon->mBoneNames[3] = "R_hand";
            weapon->mBoneNames[5] = "R_elbow";
            weapon->mBoneNames[4] = "L_elbow";
            weapon->mBoneNames[14] = "R_shoulder";
            weapon->mBoneNames[15] = "L_shoulder";
        }
        ai->addTask(new FidgetTask);
        unk10++;
        return 2;
    case 1: {
        startWaitInReach(lbl_803BE3B8, mReach, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->dropOthers();
        startMachineFight(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

// 0x8003C6D0
void RockBossTask::onResume()
{
}

// 0x8003C6D4
int RockBossTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "WAKE_UP") == 0) {
        unk10 = 2;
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
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        critter->mFlashTime = 10;
        ai->rootMotion(0x67, 4, 1.0f);
        unk10++;
        return 0;
    case 1:
        ai->startBreakApart();
        unk10++;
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
static inline bool fn_8002F114_inline2(float last, float t, float x)
{
    int crossed = (last < x) != (t < x);
    if (t < last) {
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

int RockBossRollTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes smaller; 187 of 650 instructions
    // differ (ours has 6 more), starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Critter* p = fn_8000E4D0_inline();
    Species* params = c->mSpecies;
    if (unk10 == 0) {
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        ai->addTask(new KnockAboutTask);
        unk10++;
        return 0;
    } else if (unk10 == 1) {
        playAnimByName(ai, "att_roll_start", 4, 1);
        unk10++;
        return 0;
    } else if (unk10 == 2) {
        if (!ai->fn_800063C4()) {
        } else {
            unk10++;
        }
        return 3;
    } else if (unk10 == 3) {
        mDuration.startTimer(10.0f);
        playAnimByName(ai, "att_roll", 3, 1);
        unk10++;
        return 2;
    } else if (unk10 == 4) {
        if (mDuration.mState == 3) {
            unk10 = 5;
            g_lastRollTime = 0.0f;
        } else {
            float t = c->mAnimPlayer->getProgress();
            Mat m;
            makeTranslation(m, c->getCenter() + Vec(0.0f, 0.0f, -c->getRadius()));
            if (fn_8002F114_inline2(g_lastRollTime, t, 0.0f) || fn_8002F114_inline2(g_lastRollTime, t, 0.5f) != 0) {
                EffectHandle fx;
                CellList cells(getThingCell(c));
                fx.fn_800FE2E8("characters/boss_rock/fx/fx_fist_pound", &cells, 1, 0, &m, -1);
            }
            Vec d = p->mPosition - c->mPosition;
            SweepHit hit;
            g_lastRollTime = t;
            if (fn_80149624((BoxTree*)g_sim->things, mAI->mCritter, c->mPosition, c->mPosition + ai->CritterController::mVelocity * ai->getManager()->mScaledFrameTime, 0.0f, 4.0f, 4.0f, 0x8000, &hit)) {
                if (!hit.mThing->asCritter()) {
                    hit.mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit.mThing, Vec(hit.mPoint))));
                } else if (hit.mThing == fn_8000E4D0_inline()) {
                    Vec n = Vec(d.mX, d.mY, 0.0f).normalized();
                    Vec v = n * 16.0f + Vec(0.0f, 0.0f, fastSqrt(400.0f));
                    fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, Vec(c->mPosition), 1.0f, 0x14, -1, 0)));
                    fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, 0x14)));
                    g_lastRollTime = 0.0f;
                    unk10++;
                }
            }
            int done;
            Quat r = c->getRotation();
            Quat q = turnTowards(params->mTurnSpeed, r, d, &done);
            ai->CritterController::mVelocity = d;
            ai->moveWithGravity(q, d, 1, 0);
        }
    }
    if (unk10 == 5) {
        playAnimByName(ai, "att_roll_end", 5, 1);
        c->mAnimPlayer->mBlendTime = 1.0f;
        unk10++;
    }
    if (unk10 == 6 && ai->fn_800063C4()) {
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

// Drops a rock near where the player will be (now and then right on the player)
void fn_8002FB24(AITask* task)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 135 of 185 instructions differ
    // (ours has 13 fewer), starting before the call to randomFloat.
    CritterAI* ai = task->mAI;
    for (int i = 1; i != 0; i--) {
        Critter* c = ai->mCritter;
        Vec r(randomFloat(-4.0f, 4.0f), randomFloat(-4.0f, 4.0f), randomFloat(-0.0f, 0.0f));
        if (randomInt(100) < 10) {
            r = Vec(0.0f, 0.0f, 0.0f);
        }
        CellPosition at;
        Critter* p = fn_8000E4D0_inline();
        Vec ahead = p->getCenter() + p->getVelocity() * 45.0f * ai->Task::mManager->mScaledFrameTime;
        at.mPosition = r + (ahead + Vec(0.0f, 0.0f, 10.0f));
        at.mCell = getThingCell(fn_8000E4D0_inline()).mIndex;
        Vec v(0.0f, 0.0f, 0.0f);
        Vec g(0.0f, 0.0f, -50.0f);
        Projectile* o = fireProjectile(&s_rockBossShot, c, &at, &v, &g, 0, 0.0f);
        if (o) {
            o->fn_800C1644(s_rockBossShot.mEffect, 1, 0);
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
    virtual int onEvent(int msg);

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
    if (0 < fn_8000E4D0_inline()->mHealth) {
        switch (unk10) {
        case 0:
            fn_8002FB24(this);
            unk10++;
            return 0;
        case 1:
            ai->waitSeconds(randomFloat(0.125f, 0.25f), 0);
            unk10 = 0;
            return 0;
        }
    }
    return 1;
}

// 0x8002FE08
int MachineFightTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float dist = fastSqrt((critter2->mPosition - critter->mPosition).lengthSquared());
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        critter->unk1B8 = 1;
        critter->mAIState = 1;
        ai->playAnim(1, 2);
        if (dist < 6.0f) {
            unk10++;
        } else {
            startRunToPlayer(10.0f, 6.0f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        mDuration.startTimer(10.0f);
        unk38 = 0;
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 3);
        fn_80022380_inline(ai, 0x1F);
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
            unk10++;
        } else {
            unk10 = 0;
        }
        return 0;
    }
    case 2:
        ai->addTask(new RockDropTask);
        unk10++;
        return 2;
    case 3: {
        FrameTimer& frameTimer = mDuration;
        frameTimer.startTimer(10.0f);
        startAttack(1.0f, ai, "att_rumble", 0);
        if (frameTimer.mState == 3) {
            ai->dropOthers();
            frameTimer.stopTimer();
            unk10++;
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
        critter->unk1B8 = 0;
        playAnimByName(ai, "vulnerable", 4, 1);
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003CA68
void MachineFightTask::onResume()
{
    unk10 = 0;
}

// 0x8003CA74
int MachineFightTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "BREAK_PLATFORM") == 0) {
        unk10 = 1;
    }
    if (unk10 == 4) {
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
          mAt(pos, getThingCell(fn_8000E4D0_inline()).mIndex), mAcceleration(from), mStart(pos), unk70(0.0f)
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
    CellList cells(getThingCell(fn_8000E4D0_inline()));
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
        Mat m;
        makeTranslation(m, Vec(mAt.mPosition));
        CellList cells(getThingCell(mOwner.get()));
        mEffect.fn_800FE2E8("characters/madjack/fx/fx_projectile", &cells, 0, 0, &m, -1);
    }
    Vec from = mAt.mPosition;
    float top = fastSqrt(120.0f);
    mVelocity += mAcceleration * getManager()->mScaledFrameTime;
    float v2 = mVelocity.lengthSquared();
    if (v2 > top * top && v2 != 0.0f) {
        mVelocity *= top * fastRsqrt(v2);
    }
    Vec gun = fn_8001C858((Critter*)mOwner.get(), "m_gun");
    float a = fastSqrt(mAcceleration.lengthSquared());
    mAcceleration = gun - from;
    float l2 = mAcceleration.lengthSquared();
    if (l2 != 0.0f) {
        mAcceleration *= fastRsqrt(l2) * (a + 2.0f);
    }
    if (8000.0f < a) {
        mVelocity = mAcceleration * getManager()->mScaledFrameTime;
        float m2 = mAcceleration.lengthSquared();
        if (m2 != 0.0f) {
            mAcceleration *= fastRsqrt(m2) * 8000.0f;
        }
    }
    Vec p;
    float d2 = (mAt.mPosition - gun).lengthSquared();
    if (d2 < 1.0f) {
        p = mAt.mPosition + (gun - mAt.mPosition) * getManager()->mScaledFrameTime * 32.0f;
    } else {
        p = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
    }
    mAt.mPosition = p;
    moveEffect();
    if (d2 < 0.25f) {
        mEffect.stop(0);
        mEffect.release();
        Mat t;
        makeTranslation(t, mAt.mPosition);
        EffectHandle fx;
        {
            CellList cells(getThingCell(mOwner.get()));
            fx.fn_800FE2E8("characters/madjack/fx/fx_muzzle", &cells, 1, 0, &t, -1);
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
    WaitForShotTask(Critter* owner, Vec pos, Vec vel, Vec from) : unk14(owner, pos, vel, from) {}
    virtual int step();

    /* 0x14 */ MachineShot unk14;
};

// 0x8003D1E0
int WaitForShotTask::step()
{
    CritterAI* ai = mAI;
    if (unk10 == 0) {
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        if (!unk14.hasArrived()) {
            return 3;
        }
        unk10++;
        return 0;
    }
    if (unk10 == 1) {
        ai->unkA8[10] = 1;
    }
    ai->mIgnoredMessages.clear();
    return 1;
}

void startMachineHit(CritterAI* ai);
void fn_80031484(CritterAI* ai, const Vec& p, const Vec& v, const Vec& a);

// The Mad Jack machine's force field state, which its behaviours reach through the controller
class ForceFieldState : public Task {
public:
    ForceFieldState(Critter* c)
        : Task(c->getManager(), 7), mFlicker(0), unk1C(0.0f), unk20(0.0f), unk28(0),
          unk2C(c)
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
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ SharedVarHandle* mDisableVar;  // "disableForceField_<n>"
    /* 0x28 */ int unk28;
    /* 0x2C */ WeakRef<Thing> unk2C;
};

void moveTowards(float* v, float to, float dt, float rate);  // moves v towards to

static inline Vec4 operator*(const Vec4& v, float s)
{
    return Vec4(v.mX * s, v.mY * s, v.mZ * s, v.mW * s);
}

// 0x8003CEF4
void ForceFieldState::update()
{
    if (!unk2C.get() || 1 > ((Critter*)unk2C.get())->mHealth) {
        return;
    }
    if (unk28) {
        showField(1);
    } else {
        hideField(1);
    }
    AnimPlayer* player = ((Critter*)unk2C.get())->mAnimPlayer;
    if (!player) {
        return;
    }
    moveTowards(&unk20, unk1C, mManager->mScaledFrameTime, 8.0f);
    float factor = 1.0f;
    if (randomInt(100) < mFlicker) {
        factor = 0.0f;
    }
    JointState* joint = player->fn_800F4AFC("madjack");
    if (joint) {
        static Mat s_jointRest = joint->mLocal;
        joint->mSetOutside = 1;
        *(Vec4*)joint->mLocal[0] = *(const Vec4*)s_jointRest[0] * factor * unk20;
        *(Vec4*)joint->mLocal[1] = *(const Vec4*)s_jointRest[1] * factor;
        *(Vec4*)joint->mLocal[2] = *(const Vec4*)s_jointRest[2] * factor;
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// The Mad Jack machine's messages: hits hurt it while it's vulnerable; when Mad Jack dies it
// throws him a projectile and its force field goes down
void fn_80031274(CritterAI* ai, const int* msg)
{
    Critter* c = ai->mCritter;
    switch (msg[0]) {
    case 3:
        if (!c->unk1B8) {
            c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
            c->setKnockback(0.0f);
            startMachineHit(ai);
        }
        break;
    case 0x30: {
        Critter* o = (Critter*)((Thing*)msg[1])->asCritter();
        if (!o || strcmp((const char*)o->mSpecies, "madjack") != 0) {
            break;
        }
        Vec dir = directionFromAngles(randomFloat(-3.1415927f, 3.1415927f), 0.0f);
        Vec g(0.0f, 0.0f, -20.0f);
        Vec v = dir * 10.0f + Vec(0.0f, 0.0f, 5.0f);
        Vec at = o->mPosition;
        fn_80031484(ai, at, Vec(v), Vec(g));
        ((ForceFieldState*)ai->unkA8)->mDisableVar->set(1.0f);
        break;
    }
    }
}

void fn_80031484(CritterAI* ai, const Vec& p, const Vec& v, const Vec& a)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; the original copies a struct
    // field by field where ours copies words; 41 of 151 instructions differ (ours has 18 fewer),
    // starting before the call to __builtin_new.
    ai->addTask(new WaitForShotTask(ai->mCritter, p, v, a));
}

extern SharedVarHandle g_disableForceField1;  // "disableForceField_1"
extern SharedVarHandle g_disableForceField2;  // "disableForceField_2"
extern SharedVarHandle g_disableForceField3;  // "disableForceField_3"

// The Mad Jack machine
class MachineTask : public AITask {
public:
    // 0x8003D3A8: the implicit destructor
    // 0x8003D49C
    MachineTask(Critter* critter) : unk24(critter->getManager(), 7), unk48(0), unk4C(critter) {}
    virtual int step();
    virtual void onResume();

    /* 0x14 */ int unk14;
    /* 0x18 */ char unk18[0x4];
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ FrameTimer unk24;
    /* 0x48 */ int unk48;
    /* 0x4C */ ForceFieldState unk4C;
};

// 0x800316E0
void makeMadJackMachine(CritterAI* ai, const char* arg)
{
    MachineTask* task = new MachineTask(ai->mCritter);
    ai->unkA8 = (int*)&task->unk4C;
    if (strlen(arg) != 0) {
        switch (atoi(arg)) {
        case 1:
            task->unk4C.mDisableVar = &g_disableForceField1;
            break;
        case 2:
            task->unk4C.mDisableVar = &g_disableForceField2;
            break;
        case 3:
            task->unk4C.mDisableVar = &g_disableForceField3;
            break;
        }
    } else {
        task->unk4C.mDisableVar = &g_disableForceField1;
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
    ForceFieldState* forceFieldState = (ForceFieldState*)ai->unkA8;
    Critter* critter = ai->mCritter;
    if (forceFieldState->mDisableVar && forceFieldState->mDisableVar->get() != 0.0f) {
        FrameTimer& frameTimer = unk24;
        critter->unk1B8 = 0;
        ai->mCritter->setFlags(ai->mCritter->mFlags | 0x1200);
        if (frameTimer.mState == 0) {
            frameTimer.startTimer(10.0f);
        } else if (frameTimer.mState == 3) {
            critter->unk1B8 = 1;
            forceFieldState->mDisableVar->set(0.0f);
            forceFieldState->unk28 = 0;
            g_spawnMadJack.set(1.0f);
            frameTimer.stopTimer();
        }
    } else {
        critter->unk1B8 = 1;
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
    int hp = critter->mHealth;
    float value = (float)hp / (float)getSpeciesHealth(critter->mSpecies);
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
    int hp = critter->mHealth;
    float value = (float)hp / (float)getSpeciesHealth(critter->mSpecies);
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
    ForceFieldState* forceFieldState = (ForceFieldState*)ai->unkA8;
    switch (unk10) {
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
            unk10++;
            return 0;
        }
        g_spawnMadJack.set(1.0f);
        ai->startBreakApart();
        break;
    case 1:
        ai->waitAnim();
        unk10++;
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

int AkuChangeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes smaller; an if/else is laid out the
    // other way round; 65 of 638 instructions differ (ours has 4 more), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk10) {
    case 0: {
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        ai->fn_80005318(c->getRotation());
        c->unk28C = 1;
        CritterDesc d;
        std::string name(mNewSpecies + " aku_morphed");
        d.mSpecies = loadSpecies(mNewSpecies.c_str());
        d.mName = name.c_str();
        d.mOwner = c->mOwner.mList;
        d.mOwnerIndex = c->mOwnerIndex;
        d.unk38 = 0;
        d.mRotation = c->getRotation();
        d.mPosition = Vec(0.0f, 0.0f, 0.0f);
        d.mCell = c->mZone;
        Critter* o = d.make(0);
        mNewForm.attach(o);
        Critter* n = (Critter*)mNewForm.get();
        n->setHealth(c->mHealth);
        ((Critter*)mNewForm.get())->unk1B8 = 0;
        ((Critter*)mNewForm.get())->mOpacity = 0.0f;
        Vec ctr = c->getCenter();
        const Vec* cb = (const Vec*)c;
        Vec cs = cb[1] - cb[0];
        const Vec* nb = (const Vec*)mNewForm.get();
        Vec ns = nb[1] - nb[0];
        float z = ns.mZ * 0.5f + (ctr.mZ - cs.mZ * 0.5f);
        Vec a = c->getCenter();
        Vec b = c->getCenter();
        d.mPosition = Vec(a.mX, b.mY, z);
        ((Critter*)mNewForm.get())->fn_800683D4(0.0f, d.mPosition, d.mRotation);
        unk10++;
        if (!mWaitAnim) {
            return 0;
        }
        return 3;
    }
    case 1:
        if (mWaitAnim) {
            ((Critter*)mNewForm.get())->mOpacity = 1.0f;
        }
        unk10++;
        playAnimByName(ai, mAnim.c_str(), 4, 0);
        return 3;
    }
    ((Critter*)mNewForm.get())->mOpacity = 1.0f;
    c->mOpacity = 0.0f;
    c->fn_v22(0);
    return 1;
}

TaskManager* getMainScheduler();  // jackmain/unk_80084xxx.cpp
inline void* findSoundResource(const char* name, ResourceSet* a);  // a 'wave' resource

// The timer between Aku's lines
static inline FrameTimer& fn_80032958_inline()
{
    static FrameTimer s_akuLineTimer(getMainScheduler(), 5);
    return s_akuLineTimer;
}

// Plays a sound at a character
static inline void fn_80032958_inline2(Critter* c, const char* const& name)
{
    const Vec& p = c->getCenter();
    void* s = findSoundResource(name, 0);
    if (s != 0) {
        playSoundOnce((const SoundData*)s, 0x20, 0, p);
    }
}

// Says one of Aku's lines at a character, unless he said one too recently
const char* g_akuFrustratedLines[] = {
    "characters/aku_legs_new/sounds/dialog/aku_frustrated",
};
float g_akuFrustratedPause = 2.0f;

// Aku is frustrated
void fn_80032958(Critter* c, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if (i < 0) {
        i = randomInt(1) % 1;
    }
    if (!force && fn_80032958_inline().mState != 0 && fn_80032958_inline().mState != 3) {
        return;
    }
    fn_80032958_inline2(c, *(g_akuFrustratedLines + i));
    fn_80032958_inline().stopTimer();
    fn_80032958_inline().startTimer(g_akuFrustratedPause);
}

const char* g_akuLaughs[] = {
    "characters/aku_legs_new/sounds/dialog/aku_laugh",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_2",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_3",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_4",
};
float g_akuLaughPause = 3.0f;

// Aku laughs
void fn_80032AFC(Critter* c, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if (i < 0) {
        i = randomInt(4) % 4;
    }
    if (!force && fn_80032958_inline().mState != 0 && fn_80032958_inline().mState != 3) {
        return;
    }
    fn_80032958_inline2(c, *(g_akuLaughs + i));
    fn_80032958_inline().stopTimer();
    fn_80032958_inline().startTimer(g_akuLaughPause);
}

const char* g_akuTaunts[] = {
    "characters/aku_legs_new/sounds/dialog/aku_youwillneverdefeatme",
    "characters/aku_legs_new/sounds/dialog/aku_evilislaw",
    "characters/aku_legs_new/sounds/dialog/aku_worldmine",
    "characters/aku_legs_new/sounds/dialog/aku_wrathofaku",
};
float g_akuTauntPause = 3.0f;

// Aku taunts
void fn_80032CA4(Critter* c, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if (i < 0) {
        i = randomInt(4) % 4;
    }
    if (!force && fn_80032958_inline().mState != 0 && fn_80032958_inline().mState != 3) {
        return;
    }
    fn_80032958_inline2(c, *(g_akuTaunts + i));
    fn_80032958_inline().stopTimer();
    fn_80032958_inline().startTimer(g_akuTauntPause);
}

const char* g_akuOuches[] = {
    "characters/aku_legs_new/sounds/dialog/aku_ouch_1", "characters/aku_legs_new/sounds/dialog/aku_ouch_2",
    "characters/aku_legs_new/sounds/dialog/aku_ouch_3", "characters/aku_legs_new/sounds/dialog/aku_ouch_4",
    "characters/aku_legs_new/sounds/dialog/aku_ouch_5",
};
float g_akuOuchPause = 1.0f;

// Aku is hurt
void fn_80032E4C(Critter* c, unsigned long i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to findSoundResource.
    if ((int)i < 0) {
        i = randomInt(5) % 5;
    }
    if (!force && fn_80032958_inline().mState != 0 && fn_80032958_inline().mState != 3) {
        return;
    }
    fn_80032958_inline2(c, *(g_akuOuches + i));
    fn_80032958_inline().stopTimer();
    fn_80032958_inline().startTimer(g_akuOuchPause);
}

// 0x8003300C
// Aku's legs hit: objects get a blast; he laughs when he hits the player
void akuLegsHit(Critter* critter, int arg, SweepHit* hit)
{
    Vec pos = fn_8000EBC8_inline(critter, arg);
    if (!hit->mThing->asCritter()) {
        hit->mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit->mThing, hit->mPoint)));
        return;
    }
    if (hit->mThing == fn_8000E4D0_inline() && !fn_8000E4D0_inline()->fn_8006B860()) {
        fn_80032AFC(critter, -1, 0);
    }
    fn_8001E2D0(critter, arg, hit);
}

extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);
void startAkuLegsDeath(CritterAI* ai);

// Aku's legs' messages: hits hurt him (blade hits only spark), he dodges the player's attacks
void fn_80033128(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: 39 of 315 instructions differ (ours has 1 more), starting before the call to
    // Critter::stopHitEffect.
    Critter* c = ai->mCritter;
    c->stopHitEffect();
    switch (msg[0]) {
    case 3: {
        if (c->mAIState == 0) {
            c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
            ai->addTask(new GetUpTask);
            return;
        }
        if (msg[7] == 0x20) {
            if (5 > randomInt(100)) {
                fn_80032AFC(c, -1, 0);
            }
            fn_8001C5D0(*(const Vec*)(msg + 2));
            return;
        }
        Mat m;
        Mat t;
        makeTranslation(t, *(const Vec*)(msg + 2));
        Mat s;
        PSMTX44Scale(s.mValues, 2.0f, 2.0f, 2.0f);
        m = fn_8001C964_inline2(s, t);
        EffectHandle fx;
        {
            CellList cells(getThingCell(c));
            fx.fn_800FE2E8("characters/aku_legs_new/fx/fx_hit", &cells, 0, 0, &m, -1);
        }
        if (!c->unk1B8) {
            c->takeDamage((int)c->adjustDamage(msg[6], msg[7]));
            c->setKnockback(((const float*)msg)[5]);
            fn_80032E4C(c, 0xFFFFFFFF, 0);
            if (c->mHealth < 1) {
                startAkuLegsDeath(ai);
                return;
            }
        } else {
            c->setKnockback(((const float*)msg)[5] * 0.25f);
        }
        ai->addTask(new KnockAboutTask);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x2E: {
        int ok = 0;
        fn_8000E4D0_inline()->handleMessage(tempPtr(MayBlockQuestion(ai->mCritter, &ok)));
        if (ok && randomInt(100) < 0x14) {
            int anim = fn_8000E4D0_inline()->mAnim;
            if (anim == 200) {
                fn_8001DEB0(ai);
            } else if (anim == 199) {
                fn_8001E018(ai);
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
    AkuLegsTask(CritterAI* ai) : unk14(ai->Task::mManager, 5), mJustMorphed(0) {}
    // 0x8003D834
    ~AkuLegsTask() { unk14.stopTimer(); }
    virtual int step();

    /* 0x14 */ FrameTimer unk14;
    /* 0x38 */ int mJustMorphed;  // he just morphed
};

void fn_8003D89C(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: the original sets the flag with branches (li 1; beq; li 0), this with
    // subfic/adde
    AkuLegsTask* t = new AkuLegsTask(ai);
    if (arg) {
        t->mJustMorphed = strcmp(arg, "aku_morphed") == 0;
    }
    ai->mCritter->fn_8006B858(1);
    ai->addTask(t);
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
        if (unk10 == 0) {
            if (critter->mHealth >= 1) {
                ai->mIgnoredMessages.clear();
                ai->mIgnoredMessages.push_back(-1);
                playAnimByName(ai, "morph_in", 5, 0);
                unk10++;
                return 0;
            }
            ai->mIgnoredMessages.clear();
            ai->mIgnoredMessages.push_back(-1);
            playAnimByName(ai, "morph_in_defeated", 5, 0);
            unk10 = 3;
            return 0;
        }
    } else if (unk10 == 0) {
        unk10 = 1;
    }
    switch (unk10) {
    case 1:
        ai->mIgnoredMessages.clear();
        startAkuLegsFight(ai);
        unk10++;
        return 0;
    case 2:
        if (randomInt(100) < 0x32) {
            fn_80032CA4(critter, 0, 0);
        } else {
            fn_80032AFC(critter, -1, 0);
        }
        startAkuChange(ai, "morph_out", "aku_dragon_new", 0);
        return 1;
    case 3: {
        g_akuDefeated.set(1.0f);
        Critter* me = mAI->mCritter;
        Species* species = me->mSpecies;
        const char* name = "death_idle";
        me->playAnimWithSound((int)fn_800D408C(species, name), fn_800D4114(species, name), 2);
        ai->waitSeconds(10.0f, 0);
        unk10++;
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
    virtual int onEvent(int msg);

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
    Critter* critter2 = fn_8000E4D0_inline();
    Critter* critter = ai->mCritter;
    if (critter2->mHealth < 1) {
        ai->playAnim(1, 2);
        return 3;
    }
    float d2 = (critter2->mPosition - critter->mPosition).lengthSquared();
    switch (unk10) {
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
        if (d2 < (float)(g_akuLegReach * g_akuLegReach)) {
            if (!facesPlayer(180.0f, critter, 0)) {
                fn_80021150_inline(ai, critter);
            } else {
                unk10++;
            }
            return 0;
        }
        startRunToPlayer(10.0f, (float)g_akuLegReach, ai, 0x28, 1);
        return 3;
    }
    case 1:
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        if (randomInt(100) < 0x28) {
            fn_80032958(critter, -1, 0);
        }
        if ((int)randomInt(100) < 0x32) {
            startComboAttack(1.0f, ai, "att_comboa", 2, 1);
        } else {
            startComboAttack(1.0f, ai, "att_combob", 1, 1);
        }
        unk10++;
        return 0;
    case 2:
        if ((randomInt(100) < 0x32 || !fn_8001DEB0(ai)) && !fn_8001E018(ai)) {
            fn_8001E168(ai);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003DA0C
void AkuLegsFightTask::onResume()
{
    unk10 = 0;
}

// 0x8003DA18
int AkuLegsFightTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    unk10 = str && strcmp(str, "BREAK_PLATFORM") == 0 ? 1 : 0;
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
    switch (unk10) {
    case 0:
        ai->playAnim(0x67, 4);
        unk10++;
        return 0;
    case 1:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    case 2: {
        g_akuDefeated.set(1.0f);
        Critter* me = mAI->mCritter;
        Species* species = me->mSpecies;
        const char* name = "death_idle";
        me->playAnimWithSound((int)fn_800D408C(species, name), fn_800D4114(species, name), 2);
        ai->waitSeconds(10.0f, 0);
        unk10++;
        return 0;
    }
    default:
        ai->mCritter->fn_v22(0);
        return 1;
    }
    unk10++;
    return 0;
}

// 0x8003543C
// The dragon's messages: only his own fireballs knock him down; blade hits spark
void akuDragonNewMessage(CritterAI* ai, const int* msg)
{
    Critter* critter = ai->mCritter;
    critter->stopHitEffect();
    switch (msg[0]) {
    case 3:
        if ((const char*)msg[8] && strcmp((const char*)msg[8], "aku_fireball") == 0) {
            fn_80032E4C(critter, 0xFFFFFFFF, 0);
            critter->mFlashTime = 10;
            sendNodeEvent(ai, "FALL");
        } else if (msg[7] == 0x20) {
            if (randomInt(100) < 5) {
                fn_80032AFC(critter, -1, 0);
            }
            fn_8001C5D0(*(const Vec*)(msg + 2));
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
    }
}

// Follows the dragon (not scheduled until it is needed)
class DragonFollower : public Task {
public:
    DragonFollower(Critter* const& c) : Task(c->Task::mManager, 8), unk18(c) {}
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

    /* 0x18 */ WeakRef<Thing> unk18;
    /* 0x20 */ float mDustTime;  // time to the next dust wave
};

extern Mat g_identity;

void DragonFollower::update()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; the original copies a struct
    // field by field where ours copies words; 129 of 266 instructions differ, starting before the
    // call to __14Class_800FE1A0.
    Critter* c = (Critter*)unk18.get();
    if (!c) {
        return;
    }
    Critter* p = fn_8000E4D0_inline();
    if ((p->mPosition - c->mPosition).lengthSquared() < 100.0f) {
        Vec d = (p->mPosition - c->mPosition).normalized();
        Vec v = Vec(d.mX, d.mY, 0.0f) * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
        fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage((Critter*)unk18.get(), v, 10)));
    }
    mDustTime -= mManager->mScaledFrameTime;
    if (mDustTime <= 0.0f) {
        Mat m = g_identity;
        EffectHandle fx;
        {
            CellList cells(getThingCell(unk18.get()));
            fx.fn_800FE2E8("characters/aku_dragon_new/fx/fx_dust_wave", &cells, 0, 0, &m, -1);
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
        : unk14(ai->mCritter, "m_rumble"), unk38(ai->mCritter), unk5C(ai->getManager(), 5),
          unk80(ai->getManager(), 5)
    {
    }
    // 0x8003E1B0
    ~DragonTask() { unk5C.stopTimer(); }
    virtual int step();
    virtual int onEvent(int msg);

    /* 0x14 */ BoneShakeWatcher unk14;
    /* 0x38 */ DragonFollower unk38;
    /* 0x5C */ FrameTimer unk5C;
    /* 0x80 */ FrameTimer unk80;
};

// 0x800355B0
void makeAkuDragonNew(CritterAI* ai, const char* arg)
{
    ai->addTask(new DragonTask(ai));
}

void startDragonMortar(CritterAI* ai);
void startDragonFireball(CritterAI* ai);

int DragonTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 71 of 813 instructions differ
    // (ours has 2 more), starting before the call to __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (c->mOpacity != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        playAnimByName(ai, "morph_in_from_aku", 5, 0);
        unk10++;
        return 0;
    case 1: {
        ai->playAnim(1, 2);
        Vec to(0.0f, 0.0f, c->getCenter().mZ);
        ai->fn_8004A098(c->mSpecies->mWalkSpeed, 1.0f, to, 0);
        unk10++;
        return 0;
    }
    case 2:
        ai->mIgnoredMessages.clear();
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        ai->playAnim(1, 2);
        unk5C.startTimer(15.0f);
        unk80.stopTimer();
        unk80.startTimer(1.0f);
        if (!unk38.isScheduled()) {
            unk38.start();
        }
        unk10++;
        return 0;
    case 3: {
        if (unk5C.mState == 3) {
            unk10 = 4;
            return 0;
        }
        Vec d = fn_8000E4D0_inline()->getCenter() - c->getCenter();
        int done;
        Quat from = c->getRotation();
        Quat q = turnTowards(c->mSpecies->mTurnSpeed, from, d, &done);
        ai->CritterController::mVelocity = d;
        ai->moveWithGravity(q, Vec(0.0f, 0.0f, 0.0f), 1, 1);
        if (unk80.mState == 3) {
            if ((int)randomInt(100) < 0x32) {
                startDragonMortar(ai);
            } else {
                startDragonFireball(ai);
            }
            unk10 = 2;
            return 3;
        }
        return 3;
    }
    case 4:
        unk10 = 7;
        return 0;
    case 5: {
        c->setFlags(c->mFlags | 0x1000);
        if (unk38.isScheduled()) {
            if (unk38.isScheduled()) {
                unk38.unlink();
            }
        }
        ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, 0.5f)));
        playAnimByName(ai, "fall", 5, 0);
        unk10++;
        return 0;
    }
    case 6:
        startAkuChange(ai, "morph_out_to_blob", "aku_blob", 1);
        return 1;
    case 7:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk10++;
        return 0;
    case 8:
        if (unk38.isScheduled()) {
            if (unk38.isScheduled()) {
                unk38.unlink();
            }
        }
        fn_80032958(c, -1, 0);
        startAkuChange(ai, "morph_out_fish", "aku_piranha_new", 0);
        return 1;
    default:
        return 1;
    }
}

// 0x8003E368
int DragonTask::onEvent(int msg)
{
    const char* str = (const char*)msg;
    if (str && strcmp(str, "FALL") == 0) {
        unk10 = 5;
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
static inline void fn_800363DC_inline(CritterAI* ai, Critter* c)
{
    Vec d = fn_8000E4D0_inline()->getCenter() - c->getCenter();
    int done;
    Quat q = turnTowards(c->mSpecies->mTurnSpeed, c->getRotation(), d, &done);
    ai->CritterController::mVelocity = d;
    Vec v(0.0f, 0.0f, 0.0f);
    ai->moveWithGravity(q, v, 1, 1);
}

// The dragon lobs five mortar shots at where the player is going
class DragonMortarTask : public AITask {
public:
    // 0x8003E3B8: the implicit destructor
    virtual int step();
};

int DragonMortarTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    fn_800363DC_inline(ai, c);
    switch (unk10) {
    case 0: {
        Species* p = c->mSpecies;
        const char* n = "att_lob";
        c->playAnimWithSound((int)fn_800D408C(p, n), fn_800D4114(p, n), 4);
        unk10++;
        return 0;
    }
    case 1:
        if (ai->mCritter->mAnimPlayer->getProgress() <= 0.625f) {
            return 3;
        }
        unk10++;
        return 0;
    case 2:
        for (int i = 5; i != 0; i--) {
            Vec r(randomFloat(-4.0f, 4.0f), randomFloat(-4.0f, 4.0f), randomFloat(-0.0f, 0.0f));
            if (randomInt(100) < 10) {
                r = Vec(0.0f, 0.0f, 0.0f);
            }
            CellPosition at;
            at.mPosition = fn_8001C858(c, "m_gun");
            at.mCell = getThingCell(c).mIndex;
            Critter* p = fn_8000E4D0_inline();
            Vec target = p->getCenter() + p->getVelocity() * 0.5f;
            const Vec& d = target - c->getCenter();
            Vec v((float)(d.mX + randomFloat(-8.0f, 8.0f)), d.mY + randomFloat(-8.0f, 8.0f), 20.0f);
            Vec g(0.0f, 0.0f, -50.0f);
            Projectile* o = fireProjectile(&s_dragonMortar, c, &at, &v, &g, 0, 0.0f);
            o->mShake = 0.25f;
            o->mHitsAll = 1;
            if (o) {
                o->fn_800C1644(s_dragonMortar.mEffect, 1, 0);
            }
        }
        unk10++;
        return 0;
    case 3:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    default:
        return 1;
    }
    unk10++;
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

int DragonFireballTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    fn_800363DC_inline(ai, c);
    switch (unk10) {
    case 0: {
        Species* p = c->mSpecies;
        const char* n = "att_charge";
        c->playAnimWithSound((int)fn_800D408C(p, n), fn_800D4114(p, n), 4);
        unk10++;
        return 0;
    }
    case 1:
        if (ai->mCritter->mAnimPlayer->getProgress() <= 0.727f) {
            return 3;
        }
        unk10++;
        return 0;
    case 2: {
        CellPosition at;
        at.mPosition = fn_8001C858(c, "m_gun");
        at.mCell = getThingCell(c).mIndex;
        Vec v = fn_8000E4D0_inline()->getCenter() - at.mPosition;
        fn_vecops_inline2(v, 20.0f);
        Vec g(0.0f, 0.0f, 0.0f);
        Projectile* o = fireProjectile(&s_dragonFireball, c, &at, &v, &g, 0, 0.0f);
        o->mHitsAll = 1;
        o->mShake = 0.25f;
        if (o) {
            o->fn_800C1644(s_dragonFireball.mEffect, 1, 0);
        }
        unk10++;
        return 0;
    }
    case 3:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    default:
        return 1;
    }
    unk10++;
    return 0;
}

// 0x8003E474
// The dragon breathes a fireball
void startDragonFireball(CritterAI* ai)
{
    ai->addTask(new DragonFireballTask);
}

// The blob's messages: hits hurt it (five times as much), blade hits spark; when it dies it
// changes back into Aku's legs.
void fn_80036BFC(CritterAI* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 36 of 260 instructions differ
    // (ours has 1 more), starting before the call to randomInt.
    Critter* c = ai->mCritter;
    switch (msg[0]) {
    case 3:
        if (msg[7] == 0x20) {
            if (randomInt(100) < 5) {
                fn_80032AFC(c, -1, 0);
            }
            fn_8001C5D0(*(const Vec*)(msg + 2));
            break;
        }
        if (c->unk1B8 == 0) {
            c->takeDamage((int)c->adjustDamage((float)msg[6] * 5.0f, msg[7]));
            c->setKnockback(((const float*)msg)[5]);
        } else {
            c->setKnockback(((const float*)msg)[5] * 0.25f);
        }
        if (c->mHealth < 1) {
            //! @bug: the path has a typo ("aku_lags_new"), so the line is never heard
            const Vec& p = c->getCenter();
            void* s = findSoundResource("characters/aku_lags_new/sounds/dialog/aku_melt", 0);
            if (s) {
                playSoundOnce((const SoundData*)s, 0x20, 0, p);
            }
            startAkuChange(ai, "morph_out", "aku_legs_new", 1);
        } else {
            Mat m;
            Mat t;
            makeTranslation(t, *(const Vec*)(msg + 2));
            Mat s;
            PSMTX44Scale(s.mValues, 2.0f, 2.0f, 2.0f);
            m = fn_8001C964_inline2(s, t);
            EffectHandle fx;
            {
                CellList cells(getThingCell(c));
                fx.fn_800FE2E8("characters/aku_legs_new/fx/fx_hit", &cells, 0, 0, &m, -1);
            }
            ai->addTask(new KnockAboutTask);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        startAnimTowardsPlayer(ai, msg[2], msg[3], 1.0f);
        break;
    }
    }
}

// Spawns blob minions around a point, facing the player
void fn_80037008(Critter* c, const Vec& at, int n)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 37 of 96 instructions differ
    // (ours has 8 more), starting before the call to __15Struct_8006C170.
    if (!c || n < 1) {
        return;
    }
    for (; n != 0; n--) {
        CritterDesc d;
        d.mSpecies = loadSpecies("aku_minion");
        d.mName = "aku_blob_minion";
        d.mOwner = c->mOwner.mList;
        d.mOwnerIndex = c->mOwnerIndex;
        d.unk38 = 0;
        Quat q;
        q = rotationFromAngles(getHeading(fn_8000E4D0_inline()->getCenter() - at), 0.0f, 0.0f);
        d.mPosition = at;
        d.mRotation = q;
        d.mCell = c->mZone;
        Critter* o = d.make(0);
        o->setHealth(300);
        o->unk1B8 = 0;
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
    int fn_80037364(SweepHit* hit);  // it hits something; whether it is gone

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

void Blob::update()
{
    // NON-MATCHING: 35 of 127 instructions differ (ours has 6 fewer), starting before the call to
    // fn_80149624.
    float dt = getManager()->mScaledFrameTime;
    mVelocity += mAcceleration * dt;
    Vec to = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
    SweepHit hit;
    int n = fn_80149624((BoxTree*)g_sim->things, mOwner.get(), mAt.mPosition, to, 0.0f, 1.0f, 1.0f, 0x2010, &hit);
    mAt.mPosition = to;
    moveEffect();
    if (n) {
        mAt.mPosition = hit.mPoint;
        if (fn_80037364(&hit)) {
            return;
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

int Blob::fn_80037364(SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 25 of 167 instructions differ
    // (ours has 1 fewer), starting before the call to makeTranslation.
    Thing* o = hit->mThing;
    if (o->isPlatform() || o->asCritter() || hit->isSteep()) {
        mVelocity = -mVelocity * 0.5f;
        return 0;
    }
    Mat m;
    makeTranslation(m, mAt.mPosition);
    EffectHandle fx;
    {
        CellId id;
        id.set(mAt.mCell);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        fx.fn_800FE22C("characters/aku_blob/fx/aku_minion_spawn/fx_groundhit", &cells, 3, 0, &m, getMainScheduler(),
                       5);
    }
    Vec at = mAt.mPosition + Vec(0.0f, 0.0f, 2.0f);
    fn_80037008((Critter*)mOwner.get(), at, 1);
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
    BlobMinionTask(CritterAI* ai) : unk14(ai->Task::mManager), mRisen(0.0f) {}
    ~BlobMinionTask();
    virtual int step();

    /* 0x14 */ SwordMinionState unk14;
    /* 0x40 */ float mRisen;  // how far it has risen
};

int BlobMinionTask::step()
{
    // NON-MATCHING: 36 of 206 instructions differ (ours has 1 fewer), starting before the call to
    // __builtin_new.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
    c->setFlags(c->mFlags | 0x1000);
    switch (unk10) {
    case 0: {
        ai->fn_80005318(c->getRotation());
        Species* p = c->mSpecies;
        if (randomInt(100) < 0x32) {
            const char* n = "rise1";
            c->playAnimWithSound((int)fn_800D408C(p, n), fn_800D4114(p, n), 2);
        } else {
            const char* n = "rise2";
            c->playAnimWithSound((int)fn_800D408C(p, n), fn_800D4114(p, n), 2);
        }
        unk10++;
        return 0;
    }
    case 1: {
        float dt = ai->Task::mManager->mScaledFrameTime;
        float t = dt + (mRisen + dt);
        float k = fn_aicombat_inline(t, 0.0f, 1.0f);
        mRisen = k;
        c->setScale(k);
        if (mRisen >= 1.0f) {
            unk10++;
            return 0;
        }
        return 3;
    }
    case 2:
        ai->waitSeconds(1.0f, 0);
        unk10++;
        return 0;
    case 3:
        c->setFlags(c->mFlags & ~0x1000);
        ai->mIgnoredMessages.clear();
        makeMinionNewSword(ai, "");
        unk10++;
        return 0;
    default:
        return 1;
    }
    unk10++;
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
    ai->unkA8 = (int*)&task->unk14;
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
    virtual int onEvent(int msg);
};

int BlobShockwaveTask::step()
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 107 of 315
    // instructions differ (ours has 5 more), starting before the call to __14Class_80191A44Ul.
    Critter* p = fn_8000E4D0_inline();
    Critter* c = mAI->mCritter;
    Vec d = p->getCenter() - c->getCenter();
    BoxTreeLeafVector found(0);
    AABox box;
    box.fn_8017EA60(c->getCenter());
    box.grow(Vec(2.0f, 2.0f, 1.0f));
    findThingsInBox((BoxTree*)g_sim->things, box, found);
    if (found.mSize == 0) {
        return 3;
    }
    Sweep seg;
    seg.mMover = c;
    seg.mOnPlatforms = 0.0f;
    seg.mTo = seg.mFrom = c->getCenter();
    seg.mRadius = 2.0f;
    seg.mHeight = 1.0f;
    seg.mHeightRatio = 1.0f / 2.0f;
    seg.mRadiusRatio = 2.0f;
    seg.mMask = 0x8000;
    seg.mScaledFrom.set(seg.mFrom.mX, seg.mFrom.mY, seg.mFrom.mZ + seg.mFrom.mZ);
    seg.mScaledTo.set(seg.mTo.mX, seg.mTo.mY, seg.mTo.mZ + seg.mTo.mZ);
    for (unsigned long i = 0; i < found.mSize; i++) {
        Thing* o = (Thing*)found[i];
        if (o == c) {
            continue;
        }
        SweepHit hit;
        if (o->testSweep(&seg, &hit)) {
            Vec a = d.normalized();
            a.mZ = 0.0f;
            Vec v = a.normalized() * 16.0f + Vec(0.0f, 0.0f, fastSqrt(500.0f));
            p->handleMessage(tempPtr(KnockbackMessage(c, v, 0x14)));
        }
    }
    return 3;
}

// 0x8003EB40
void BlobShockwaveTask::onResume()
{
    unk10 = 0;
}

// 0x8003EB4C
int BlobShockwaveTask::onEvent(int msg)
{
    return 1;
}

inline Blob::Blob(Critter* owner, const Vec& p, const Vec& v, const Vec& a)
    : Task(g_sim->scheduler, 5), mOwner(owner), mVelocity(v), mAt(p, getThingCell(fn_8000E4D0_inline())),
      mAcceleration(a), mStart(p)
{
    Mat m;
    makeMatrix(m);
    CellId id;
    id.set(mAt.mCell);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    mEffect.fn_800FE22C("characters/aku_blob/fx/aku_minion_spawn/fx_projectile", &cells, 1, this, &m,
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
    virtual int onEvent(int msg);
};


int SpitBlobTask::step()
{
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    switch (unk10) {
    case 0:
        if (g_blobMinionCount < 5) {
            ai->waitSeconds(1.0f, 0);
            unk10++;
            return 0;
        }
        return 3;
    case 1:
        g_blobMinionCount++;
        Vec d = fn_8000E4D0_inline()->getCenter() - c->getCenter();
        float a = getHeading(d) + randomFloat(-0.7853982f, 0.7853982f);
        float r = wrapValue(a, -3.1415927f, 3.1415927f);
        Vec dir = directionFromAngles(r, 0.0f);
        Vec at = mAI->mCritter->getCenter();
        Vec v = dir * 7.5f + Vec(0.0f, 0.0f, 10.0f);
        Vec g(0.0f, 0.0f, -20.0f);
        new Blob(c, Vec(at), Vec(v), Vec(g));
        unk10 = 0;
        return 0;
    }
    return 1;
}

// 0x8003EB84
void SpitBlobTask::onResume()
{
    unk10 = 0;
}

// 0x8003EB90
int SpitBlobTask::onEvent(int msg)
{
    return 1;
}

void startWalkToMiddle(CritterAI* ai);

// Aku's blob form: morphs in, sends out a shockwave, spits blobs, fights until its timer runs
// out, then changes back into Aku's legs
class AkuBlobTask : public AITask {
public:
    // 0x8003EB98
    AkuBlobTask(CritterAI* ai) : mDuration(ai->getManager(), 5), unk38(ai->getManager(), 5) {}
    // 0x8003EC08
    ~AkuBlobTask() {}
    virtual int step();
    virtual void onResume();
    virtual int onEvent(int msg);

    /* 0x14 */ FrameTimer mDuration;  // how long it stays a blob
    /* 0x38 */ FrameTimer unk38;
};

// 0x800383A8
int AkuBlobTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    ai->fn_80005318(critter->getRotation());
    if (critter->mOpacity != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->mIgnoredMessages.clear();
        ai->mIgnoredMessages.push_back(-1);
        playAnimByName(ai, "morph_in", 5, 0);
        unk10++;
        return 0;
    case 1:
        ai->addTask(new BlobShockwaveTask);
        unk10++;
        return 2;
    case 2:
        ai->addTask(new SpitBlobTask);
        unk10++;
        return 2;
    case 3:
        ai->mIgnoredMessages.clear();
        ai->playAnim(1, 2);
        startWalkToMiddle(ai);
        unk10++;
        return 0;
    case 4:
        mDuration.startTimer(15.0f);
        unk10++;
        return 0;
    case 5:
        if (mDuration.mState == 3) {
            unk10 = 6;
            return 0;
        }
        return 3;
    case 6:
        ai->dropOthers();
        if (randomInt(100) < 0x32) {
            fn_80032CA4(critter, 3, 0);
        } else {
            fn_80032CA4(critter, 1, 0);
        }
        startAkuChange(ai, "morph_out", "aku_legs_new", 1);
        return 1;
    default:
        return 1;
    }
    unk10++;
    return 0;
}

// 0x8003EC70
void AkuBlobTask::onResume()
{
}

// 0x8003EC74
int AkuBlobTask::onEvent(int msg)
{
    unk10 = 3;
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
    WalkToMiddleTask(CritterAI* ai) : unk14(ai->Task::mManager, 5) {}
    // 0x8003ED70
    ~WalkToMiddleTask() {}
    virtual int step();
    virtual void onSuspend();
    virtual void onResume();

    /* 0x14 */ FrameTimer unk14;
};

int WalkToMiddleTask::step()
{
    // NON-MATCHING: 67 of 105 instructions differ (ours has 1 fewer), starting before the call to
    // MovementController::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Species* p = c->mSpecies;
    Vec to(0.0f, 0.0f, c->mPosition.mZ);
    Vec d = to - c->mPosition;
    if (ai->mCritter->mAnim != 1) {
        ai->playAnim(1, 2);
    }
    if (d.lengthSquared() > 0.25f) {
        fn_vecops_inline2(d, p->mWalkSpeed);
        int done;
        Quat q = turnTowards(p->mTurnSpeed, c->getRotation(), d, &done);
        ai->CritterController::mVelocity = d;
        if (!ai->fn_80005404(ai->Task::mManager->mScaledFrameTime, q, d, 1, 0)) {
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
    PiranhaTask(CritterAI* ai) : unk14(ai->Task::mManager, 5) {}
    // 0x8003EE9C
    ~PiranhaTask() { unk14.stopTimer(); }
    virtual int step();

    /* 0x14 */ FrameTimer unk14;
};

// 0x800388F8
int PiranhaTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    critter->unk1B8 = 1;
    ai->mIgnoredMessages.clear();
    ai->mIgnoredMessages.push_back(-1);
    if (critter->mOpacity != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->playAnim(0xEC, 5);
        unk10++;
        return 0;
    case 2:
        startPiranhaCharge(ai);
        unk10++;
        return 0;
    case 3:
        ai->playAnim(0xEE, 5);
        unk10++;
        return 0;
    case 1:
    case 4:
        ai->waitAnim();
        unk10++;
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

int PiranhaChargeTask::step()
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes smaller; 236 of 483 instructions
    // differ (ours has 13 more), starting before the call to MovementController::playAnim.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    if (c->mOpacity != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->playAnim(0xED, 2);
        unk10++;
        return 0;
    case 1: {
        SweepHit hit;
        Vec ctr = c->getCenter();
        Vec fwd = c->getRotation().getYAxis();
        fn_vecops_inline2(fwd, 4.0f);
        BoxTree* things = (BoxTree*)g_sim->things;
        Vec to = c->mPosition + ai->CritterController::mVelocity * ai->getManager()->mScaledFrameTime;
        if (fn_80149624(things, c, c->mPosition, to, 0.0f, c->getRadius(), c->getRadius(), 0x10, &hit)) {
            if (!hit.mThing->asCritter()) {
                if (hit.mThing->isPlatform()) {
                    ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, 0.5f)));
                    hit.mThing->handleMessage(tempPtr(BlastMessage((Critter*)hit.mThing, Vec(hit.mPoint))));
                } else {
                    if (hit.isSteep()) {
                        ((Critter*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x3C, 0.5f)));
                        blastAround(4.0f, mAI->mCritter);
                        Vec p = c->getCenter();
                        void* s = findSoundResource("characters/aku_legs_new/sounds/dialog/aku_ouch_4", 0);
                        if (s) {
                            playSoundOnce((const SoundData*)s, 0x20, 0, p);
                        }
                        unk10++;
                    }
                }
            } else if (hit.mThing == fn_8000E4D0_inline()) {
                Vec n = (-Vec(fwd.mX, fwd.mY, 0.0f)).normalized();
                Vec v = n * 30.0f + Vec(0.0f, 0.0f, fastSqrt(1000.0f));
                fn_8000E4D0_inline()->handleMessage(tempPtr(HitMessage(c, Vec(c->mPosition), 1.0f, 0x14, -1, 0)));
                fn_8000E4D0_inline()->handleMessage(tempPtr(KnockbackMessage(c, v, 0x14)));
            }
        }
        fn_vecops_inline2(fwd, 50.0f);
        fwd.mZ = 0.0f;
        int done;
        Quat q = turnTowards(c->mSpecies->mTurnSpeed, c->getRotation(), fwd, &done);
        ai->CritterController::mVelocity = fwd;
        float dt = ai->getManager()->mScaledFrameTime;
        Vec np = c->getCenter() + ai->CritterController::mVelocity * ai->getManager()->mScaledFrameTime;
        c->fn_800683D4(dt, np, q);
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

// The piranha drops five rocks near where the player will be (now and then right on the player)
void fn_8003928C(AITask* task)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 141 of 187 instructions differ
    // (ours has 13 fewer), starting before the call to randomFloat.
    CritterAI* ai = task->mAI;
    for (int i = 5; i != 0; i--) {
        Critter* c = ai->mCritter;
        Vec r(randomFloat(-4.0f, 4.0f), randomFloat(-4.0f, 4.0f), randomFloat(-0.0f, 0.0f));
        if (randomInt(100) < 10) {
            r = Vec(0.0f, 0.0f, 0.0f);
        }
        CellPosition at;
        Critter* p = fn_8000E4D0_inline();
        Vec ahead = p->getCenter() + p->getVelocity() * 45.0f * ai->Task::mManager->mScaledFrameTime;
        at.mPosition = r + (ahead + Vec(0.0f, 0.0f, 10.0f));
        at.mCell = getThingCell(fn_8000E4D0_inline()).mIndex;
        Vec v(0.0f, 0.0f, 0.0f);
        Vec g(0.0f, 0.0f, -50.0f);
        Projectile* o = fireProjectile(&s_akuPiranhaShot, c, &at, &v, &g, 0, 0.0f);
        o->mHitsAll = 1;
        if (o) {
            o->fn_800C1644(s_akuPiranhaShot.mEffect, 1, 0);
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
    if (fn_8000E4D0_inline()->mHealth < 1) {
        return 1;
    }
    if (unk10 == 0) {
        fn_8003928C(this);
        unk10++;
        return 0;
    }
    return 1;
}

// The behaviours of this file, and the level variables they set
JACK_BEHAVIOUR("hunter", fn_8002127C);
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
JACK_BEHAVIOUR("madjack_message", fn_8002706C);
JACK_BEHAVIOUR("scotsman_new", makeScotsmanNew);
JACK_BEHAVIOUR("scotsman_new_message", fn_80029228);
JACK_BEHAVIOUR("minion_new_sword", makeMinionNewSword);
JACK_BEHAVIOUR("minion_new_sword_message", minionNewSwordMessage);
JACK_BEHAVIOUR("boss_rock", makeBossRock);
JACK_BEHAVIOUR("boss_rock_message", fn_8002DD98);
JACK_BEHAVIOUR("madjackmachine", makeMadJackMachine);
JACK_BEHAVIOUR("madjackmachine_message", fn_80031274);
SharedVarHandle g_akuDefeated("aku_defeated", 0.0f);
JACK_BEHAVIOUR("aku_legs_new", fn_8003D89C);
JACK_BEHAVIOUR("aku_legs_new_message", fn_80033128);
JACK_BEHAVIOUR("aku_dragon_new", makeAkuDragonNew);
JACK_BEHAVIOUR("aku_dragon_new_message", akuDragonNewMessage);
JACK_BEHAVIOUR("aku_blob_minion", makeAkuBlobMinion);
JACK_BEHAVIOUR("aku_blob", makeAkuBlob);
JACK_BEHAVIOUR("aku_blob_message", fn_80036BFC);
JACK_BEHAVIOUR("aku_piranha_new", makeAkuPiranhaNew);
JACK_BEHAVIOUR("aku_piranha_new_message", fn_80033128);

// 0x8003F208
// Defined last: the earlier functions call them (they are the file's last deferred functions)
void ForceFieldState::showField(int now)
{
    unk1C = 1.0f;
    if (!now) {
        unk20 = 1.0f;
    }
}

// 0x8003F224
void ForceFieldState::hideField(int now)
{
    unk1C = 0.0f;
    if (!now) {
        unk20 = 0.0f;
    }
}

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* a);

inline void* findSoundResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

#include "elem/unk_static88.h"
