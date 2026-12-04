#line 2 "c:/ad/jack/src/jackmain/pickup.cpp"
// The pickups: the kinds (name, effect, what the mission tracker counts them as), a pickup in the
// world, and the task that tosses a new one out and lets it fall (or, for honor, flies it to the
// player). The names are made up.
#include "elem/macros.h"
#include <new>
#include <list>
#include <string>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"
#include "elem/bent/boxtree.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/angles.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/cellposition.h"
#include "elem/twig/restype.h"
#include "elem/sweep.h"
#include "jackmain/vecops.h"
#include "jackmain/critter.h"
#include "jackmain/missiontracker.h"
#include "jackmain/pickup.h"
#include "elem/fixedstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
void playSoundOnce(void* sound, int a, int b, const Vec& pos);  // plays it
void makeTranslation(Mat& m, const Vec& t);
CellId getThingCell(Thing* o);  // its cell
float randomFloat(float lo, float hi);  // random in [lo, hi)
#include "elem/thingset.h"
struct Contact;
int sweepSpheres(float radiusA, float radiusB, const Vec& fromA, const Vec& toA, const Vec& fromB, const Vec& toB, Contact* out);

// The names of the pickup kinds
std::list<char*> g_pickupKindNames;

// A pickup kind
struct PickupKind {
    PickupKind(int kind, const char* name, const char* effect, int type);

    /* 0x000 */ int mKind;  // what it is
    /* 0x004 */ FixedString<0x50> mName;
    /* 0x054 */ FixedString<0x100> mEffect;
    /* 0x154 */ int mTrackerKind;  // what the mission tracker counts it as
};

extern PickupKind g_pickupKinds[30];

// A pickup kind's name in the list of names
class PickupKindName {
public:
    PickupKindName(const char* name);
    ~PickupKindName();

    /* 0x00 */ char mName[0x50];
};

// What a pickup tells what touched it
struct PickupMessage {
    PickupMessage(int type, Thing* from) : mType(type), mFrom(from) {}

    /* 0x00 */ int mType;  // 2: taken
    /* 0x04 */ Thing* mFrom;  // who took it
};

// What it asks what took it
struct PickupQuestion {
    PickupQuestion(int kind, int* answer, int spotName) : mType(0xF), mArg(0), mKind(kind), mAnswer(answer), mSpotName(spotName) {}

    /* 0x00 */ int mType;  // 0xF
    /* 0x04 */ int mArg;
    /* 0x08 */ int mKind;
    /* 0x0C */ int* mAnswer;  // nonzero if it won't take it
    /* 0x10 */ int mSpotName;
};

// The task that moves a new pickup (a transform node: the pickup's effect is attached to it)
class PickupMover : public EffectHost, public Task {
public:
    PickupMover(Pickup* pickup, Vec pos, Vec vel, Vec accel, int fly);
    ~PickupMover();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    void placeEffect();  // places the effect

    /* 0x20 */ WeakRef<Pickup> mPickup;
    /* 0x28 */ int mFliesToPlayer;
    /* 0x2C */ float mScale;
    /* 0x30 */ Vec mVelocity;
    /* 0x3C */ CellPosition mAt;  // position, and the player's cell
    /* 0x4C */ Vec mAcceleration;
    /* 0x58 */ int mLanded;
    /* 0x5C */ float mAge;
    /* 0x60 */ Vec mStart;  // where it started
    /* 0x6C */ int mBlinks;
    /* 0x70 */ int mNextBlink;  // when it blinks next
};

// 0x8009D974
float Pickup::getRadius()
{
    return 1.0f;
}

// 0x8009D980
void PickupMover::getControls(float* values)
{
}

// 0x8009D984
inline PickupMover::PickupMover(Pickup* pickup, Vec pos, Vec vel, Vec accel, int fly)
    : Task(g_sim->scheduler, 5), mFliesToPlayer(fly), mScale(1.0f), mVelocity(vel),
      mAt(pos, getThingCell((Thing*)g_sim->playerCritter).mIndex), mAcceleration(accel), mLanded(0), mAge(0.0f),
      mStart(pos), mBlinks(0), mNextBlink(0)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 66 of 168 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80191558P14Class_80192DE8i.
    mPickup.attach(pickup);
    pickup->mLocked = 1;
    scheduleNextFrame(this);
    Vec extent(1.0f, 1.0f, 1.0f);
    ((BoxTreeLeaf*)mPickup.operator->())->setBounds(AABox(mAt.mPosition - extent, mAt.mPosition + extent));
}

// 0x8009DC24
inline PickupMover::~PickupMover()
{
    if (isScheduled()) {
        if (isScheduled()) {  // the original tests it twice
            unlink();
        }
    }
}

// 0x8009AA9C
void PickupMover::placeEffect()
{
    // The matrix is never set to the identity: the original scales whatever is on the stack
    Mat matrix;
    float scale = mScale;
    float* radii = matrix[0];
    radii[0] *= scale;
    radii[1] *= scale;
    radii[2] *= scale;
    radii[3] *= scale;
    radii = matrix[1];
    radii[0] *= scale;
    radii[1] *= scale;
    radii[2] *= scale;
    radii[3] *= scale;
    radii = matrix[2];
    radii[0] *= scale;
    radii[1] *= scale;
    radii[2] *= scale;
    radii[3] *= scale;
    makeTranslation(matrix, mAt.mPosition);
    mPickup->mEffect.setMatrix(matrix);
}

// 0x8009AB90
void PickupMover::fn_v02(CellList& out)
{
    CellList cells(getThingCell((Thing*)g_sim->playerCritter));
    out = cells;
}

// 0x8009ACA0
void PickupMover::update()
{
    // NON-MATCHING: 219 of 711 instructions differ (ours has 4 more), starting before the call to
    // PickupMover::placeEffect.
    const float full = 1.0f;
    Pickup* pickup = mPickup.operator->();
    if (!pickup) {
        delete this;
        return;
    }
    mAge += getManager()->mScaledFrameTime;
    mScale = mAge + mAge;
    if (mScale > full) {
        mScale = full;
    }
    if (mAge > 14.0f) {
        if (mAge > (float)mNextBlink) {
            if (mBlinks) {
                mBlinks++;
                mScale = 0.0f;
            } else {
                mScale = full;
                mBlinks = -1;
            }
            placeEffect();
            mNextBlink = (int)(mAge + (float)(int)floorf((15.0f - mAge) / 360.0f * 15.0f));
        }
    } else if (mAge > 0.5f) {
        mPickup->mLocked = 0;
    }
    if (!mFliesToPlayer) {
        if (!mLanded) {
            Vec from = mAt.mPosition;
            float timeStep = getManager()->mScaledFrameTime;
            mVelocity += mAcceleration * timeStep;
            Vec to = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
            SweepHit hit;
            int hitSomething = sweepTree((BoxTree*)g_sim->things, ((Thing*)g_sim->playerCritter), from, to, 0.0f, 0.5f, 0.5f, 0x10, &hit);
            mAt.mPosition = to;
            placeEffect();
            if (mAt.mPosition.mZ < ((Thing*)g_sim->playerCritter)->getCenter().mZ - 100.0f) {
                mAt.mPosition.mZ = ((Thing*)g_sim->playerCritter)->getCenter().mZ - 100.0f;
                mVelocity = hit.mPointVelocity;
            }
            if (hitSomething && !hit.mThing->asCritter()) {
                mVelocity = hit.mNormal.normalized();
                float lengthSq = mVelocity.lengthSquared();
                if (lengthSq != 0.0) {
                    mVelocity *= fastRsqrt(lengthSq) * 0.5;
                }
            }
            Vec extent(1.0f, 1.0f, 1.0f);
            ((BoxTreeLeaf*)mPickup.operator->())->setBounds(AABox(mAt.mPosition - extent, mAt.mPosition + extent));
        }
    } else {
        float top = fastSqrt(120.0f);
        mPickup->mLocked = 1;
        Vec from = mAt.mPosition;
        float timeStep = getManager()->mScaledFrameTime;
        mVelocity += mAcceleration * timeStep;
        float lengthSq = mVelocity.lengthSquared();
        if (lengthSq > top * top && lengthSq != 0.0f) {
            mVelocity *= top * fastRsqrt(lengthSq);
        }
        Vec target = ((Thing*)g_sim->playerCritter)->mPosition;
        float accel = fastSqrt(mAcceleration.lengthSquared());
        mAcceleration = target - from;
        lengthSq = mAcceleration.lengthSquared();
        if (lengthSq != 0.0f) {
            mAcceleration *= fastRsqrt(lengthSq) * (accel + 1.0f);
        }
        if (accel > 8000.0f) {
            mVelocity = mAcceleration * getManager()->mScaledFrameTime;
            lengthSq = mAcceleration.lengthSquared();
            if (lengthSq != 0.0f) {
                mAcceleration *= fastRsqrt(lengthSq) * 8000.0f;
            }
        }
        Vec step;
        float distSq = (mAt.mPosition - ((Thing*)g_sim->playerCritter)->mPosition).lengthSquared();
        if (distSq < 1.0f) {
            step = mAt.mPosition + (target - mAt.mPosition) * getManager()->mScaledFrameTime * 32.0f;
        } else {
            step = mAt.mPosition + mVelocity * getManager()->mScaledFrameTime;
        }
        mAt.mPosition = step;
        placeEffect();
        if (distSq < 0.25f) {
            Vec extent(0.0f, 0.0f, 0.0f);
            ((BoxTreeLeaf*)mPickup.operator->())->setBounds(AABox(mAt.mPosition - extent, mAt.mPosition + extent));
            mPickup->handleMessage(tempPtr(PickupMessage(2, (Thing*)g_sim->playerCritter)));
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x8009B7AC
const char* findPickupKindName(const char* name)
{
    std::list<char*>::iterator it;
    for (it = g_pickupKindNames.begin(); it != g_pickupKindNames.end(); ++it) {
        char* name2 = *it;
        if (!strcmp(name2, name)) {
            return name2;
        }
    }
    return 0;
}

// 0x8009B83C
PickupKindName::PickupKindName(const char* name)
{
    // NON-MATCHING: out of line and called in the original; here it is small enough (72 RTL insns,
    // limit 80) to be deferred and inlined into listKindNames.
    if (name) {
        strlcpy(mName, name, 0x50);
    } else {
        mName[0] = 0;
    }
    g_pickupKindNames.push_back(mName);
}

// 0x8009B8BC
Pickup::Pickup(const PickupDesc& desc, int* made)
    : unk90(desc.mOwner), mOwnerIndex(desc.mOwnerIndex), mTellOwner(desc.mTellOwner)
{
    // NON-MATCHING: ours calls BoxTreeLeaf::setBounds where the original inlines it; the
    // original's stack frame is 0x18 bytes smaller; 360 of 609 instructions differ (ours has 11
    // fewer), starting before the call to __14Class_80149CAC.
    int fresh = 1;
    if (desc.mOwner && desc.mOwner->fn_v05(desc.mOwnerIndex)) {
        mLocked = 0;
        fresh = 0;
    }
    if (made) {
        *made = 1;
    }
    Mat matrix;
    desc.mRotation.toTransform(desc.mPosition, matrix);
    const char* effect = 0;
    for (int i = 0; i < 30; i++) {
        if (!strcmp(desc.mKind, g_pickupKinds[i].mName.mText)) {
            effect = g_pickupKinds[i].mEffect.mText;
            mKind = g_pickupKinds[i].mKind;
            break;
        }
    }
    Vec extent(1.0f, 1.0f, 1.0f);
    ((BoxTreeLeaf*)this)->setBounds(AABox(desc.mPosition - extent, desc.mPosition + extent));
    if (effect) {
        PickupMover* mover = 0;
        if (fresh) {
            Vec dir = directionFromAngles(randomFloat(-3.1415927f, 3.1415927f), 0.0f);
            Vec accel(0.0f, 0.0f, -20.0f);
            if (!strcmp(desc.mKind, "honor_coin")) {
                Vec vel = dir * 7.0f;
                float jitterX = randomFloat(-5.0f, 5.0f);
                float jitterY = randomFloat(-5.0f, 5.0f);
                vel += Vec(jitterX, jitterY, 5.0f);
                mover = new PickupMover(this, Vec(desc.mPosition), vel, accel, 1);
            } else {
                Vec playerPos = ((Thing*)g_sim->playerThing)->getCenter();
                Vec vel = Vec(playerPos.mX - desc.mPosition.mX, playerPos.mY - desc.mPosition.mY, 0.0f) * 0.0f + Vec(0.0f, 0.0f, 10.0f);
                mover = new PickupMover(this, desc.mPosition, vel, accel, 0);
            }
        }
        CellList cells;
        CellId id;
        id.set(desc.mCell);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        mEffect.startNamedSim(effect, &cells, 0, mover, &matrix, -1);
    }
    mSpotName = desc.mSpotName;
    g_sim->thingsToDelete->addThing(this);
}

static inline Vec operator*(const Vec& a, const Vec& b)  // component by component
{
    return Vec(a.mX * b.mX, a.mY * b.mY, a.mZ * b.mZ);
}

// 0x8009C240
int Pickup::testSweep(const void* sweepData, void* hitData)
{
    // NON-MATCHING: the original keeps 0.0f in a saved FPR from before the position call (used by
    // the surface and the normalization), and loads `to` after the stores of `from`
    const Sweep* sweep = (const Sweep*)sweepData;
    SweepHit* hit = (SweepHit*)hitData;
    if (!(sweep->mMask & 0x80) || mLocked) {
        return 0;
    }
    getRadius();
    float squash = (sweep->mRadius + 0.1f) / (sweep->mHeight + 0.1f);
    const Vec& from = sweep->mFrom;
    Vec scaledFrom(from.mX, from.mY, from.mZ * squash);
    const Vec& to = sweep->mTo;
    Vec scaledTo(to.mX, to.mY, to.mZ * squash);
    Vec at = getCenter() * Vec(1.0f, 1.0f, squash);
    if (!sweepSpheres(sweep->mRadius, 0.1f, scaledFrom, scaledTo, at, at, (Contact*)hit)) {
        return 0;
    }
    hit->mSurface = SurfaceInfo(0x8011);
    hit->mPoint.mZ *= 1.0f / squash;
    hit->mPointVelocity.mZ *= 1.0f / squash;
    hit->mNormal.mZ *= squash;
    float lengthSq = hit->mNormal.lengthSquared();
    if (lengthSq != 0.0f) {
        hit->mNormal *= fastRsqrt(lengthSq);
    }
    return 1;
}

// 0x8009C488
void Pickup::handleMessage(const void* message)
{
    // NON-MATCHING: 12 of 409 instructions differ, starting before the call to strlen.
    const PickupMessage* msg = (const PickupMessage*)message;
    if (msg->mType != 2) {
        return;
    }
    Thing* who = (Thing*)msg->mFrom->asCritter();
    int refused = 0;
    PickupQuestion ask(mKind, &refused, mSpotName);
    who->handleMessage(&ask);
    if (refused) {
        return;
    }
    std::string effect;
    int i;
    for (i = 0; i < 30; i++) {
        if (mKind == g_pickupKinds[i].mKind) {
            effect = g_pickupKinds[i].mEffect.mText;
            effect += "_burst";
            break;
        }
    }
    int type = g_pickupKinds[i].mTrackerKind;
    ELEM_ASSERT(605, g_pMissionTracker);
    g_pMissionTracker->pickupSeen(type, 1);
    Vec pos = getCenter();
    Mat matrix;
    makeTranslation(matrix, pos);
    CellId id = getThingCell(who);
    {
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        mBurst.startNamedSim(effect.c_str(), &cells, 1, 0, &matrix, -1);
    }
    mEffect.stop(1);
    mEffect.release();
    if (unk90.operator->() && mTellOwner) {
        unk90->fn_v02(mOwnerIndex);
    }
    queueDelete();
}

// 0x8009DD24
PickupKind::PickupKind(int kind, const char* name, const char* effect, int type)
    : mKind(kind), mName(name), mEffect(effect), mTrackerKind(type)
{
}

// 0x8009DD9C
void listKindNames()  // puts every kind's name in the list
{
    // NON-MATCHING: ours inlines the name's constructor, which the original calls (see the
    // constructor).
    for (PickupKind* kind = g_pickupKinds; kind < g_pickupKinds + 30; kind++) {
        new PickupKindName(kind->mName.mText);
    }
}

// 0x8009DDEC
PickupKindName::~PickupKindName()
{
}

// 0x8009DE14
PickupDesc::PickupDesc() : mCell(0), mOwner(0), mKind(0), mSpotName(0), mZone(0), mPosition(Vec(0.0f, 0.0f, 0.0f)), mRotation(Quat(0.0f, 0.0f, 0.0f, 1.0f))
{
    
}

// 0x8009DE68
PickupDesc::~PickupDesc()
{
}

// 0x8009DE90
Pickup::~Pickup()
{
    g_sim->thingsToDelete->removeThing(this);
}

// 0x8009DF34
void playPickupSound(const char* name)  // plays a sound
{
    void* src = findSoundResource(name, 0);
    if (src) {
        playSoundOnce(src, 0, 0, Vec(0.0f, 0.0f, 0.0f));
    }
}

PickupKind g_pickupKinds[30] = {
    PickupKind(0, "honor_coin", "powerups/honor_coin/fx_honor_trail", 1),
    PickupKind(1, "full_honor", "powerups/honor_coin/fx_honor_coin", 2),
    PickupKind(2, "squid_special", "powerups/squid_special/fx_squid_special", 3),
    PickupKind(0xF, "key", "powerups/key/fx_key", 8),
    PickupKind(3, "armor_leather", "powerups/armor_leather/fx_armor_leather", 5),
    PickupKind(4, "armor_bamboo", "powerups/armor_bamboo/fx_armor_bamboo", 5),
    PickupKind(5, "armor_rock", "powerups/armor_rock/fx_armor_rock", 5),
    PickupKind(6, "armor_urban", "powerups/armor_urban/fx_armor_urban", 5),
    PickupKind(7, "stars_small", "powerups/stars/fx_stars_small", 6),
    PickupKind(8, "stars_large", "powerups/stars/fx_stars_large", 6),
    PickupKind(9, "arrows_small", "powerups/arrow/fx_arrow_small", 7),
    PickupKind(10, "arrows_large", "powerups/arrow/fx_arrow_large", 7),
    PickupKind(0xB, "sushi", "powerups/sushi/fx_sushi", 4),
    PickupKind(0xC, "relic_small", "powerups/relic_small/fx_relic_small", 0),
    PickupKind(0xD, "relic_medium", "powerups/relic_medium/fx_relic_medium", 0),
    PickupKind(0xE, "relic_large", "powerups/relic_large/fx_relic_large", 0),
    PickupKind(0x10, "scroll_combo_1", "powerups/scroll_combo_1/fx_scroll_combo_1", 9),
    PickupKind(0x11, "scroll_combo_2", "powerups/scroll_combo_1/fx_scroll_combo_1", 10),
    PickupKind(0x12, "scroll_combo_3", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xB),
    PickupKind(0x13, "scroll_combo_4", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xC),
    PickupKind(0x14, "scroll_combo_5", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xD),
    PickupKind(0x15, "scroll_combo_6", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xE),
    PickupKind(0x16, "scroll_combo_7", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xF),
    PickupKind(0x17, "scroll_combo_8", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x10),
    PickupKind(0x18, "scroll_combo_9", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x11),
    PickupKind(0x19, "scroll_combo_10", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x12),
    PickupKind(0x1A, "scroll_combo_11", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x13),
    PickupKind(0x1B, "scroll_combo_12", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x14),
    PickupKind(0x1C, "checkpoint", "powerups/checkpoint/fx_checkpoint", 0x15),
    PickupKind(0x1D, "map_tablet", "powerups/map_tablet/fx_map_tablet", 0x16),
};

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header); this one
// has a fourth
int lbl_803BEA48 = 0;
int lbl_803BEA4C = 0;
int lbl_803BEA50 = 0;
int lbl_803BEA54 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
