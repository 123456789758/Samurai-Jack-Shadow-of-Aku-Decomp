#pragma implementation "reticle.h"
#line 2 "c:/ad/jack/src/jackmain/reticle.cpp"
// The file name is made up (the original's isn't known).
// The lock-on reticle: a task that looks for a target around its character (the nearest one, the
// one closest to where it faces, or a mix of both) and keeps the reticle effect on it, sized to
// stay the same on screen. The names are made up, and the unmatched functions keep their address
// names.
// NON-MATCHING: 4 of 29 functions still differ (each has a note), and the unit's .sbss has 0x24
// unreferenced bytes after the static float (803BFD4C-803BFD70).
#include "elem/macros.h"
#include <new>
#include "elem/bent/vecmath.h"
#include "elem/bent/boxtree.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/angles.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "game/camera.h"
#include "jackmain/vecops.h"
#include "jackmain/critter.h"
#include "jackmain/reticle.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
extern "C" float tanf(float x);
void makeTranslation(Mat& m, const Vec& t);
CellId getThingCell(Thing* o);  // its cell
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
float moveTowards(float* x, float target, float dt, float speed);  // moves x towards target
int getSpeciesHealth(Species* p);  // its health (jackmain/species.cpp)

// 0x8008F794
void Reticle::setLookInterval(int frames)
{
    mLookInterval = frames;
}

// 0x8008F79C
void Reticle::setHeading(const Quat& rot)
{
    Quat& rot2 = mHeading;
    rot2.mX = rot.mX;
    rot2.mY = rot.mY;
    rot2.mZ = rot.mZ;
    rot2.mW = rot.mW;
}

// 0x8008F7C4
Critter* Reticle::getTarget()
{
    return mTarget.operator->();
}

// 0x8008F7DC
void Reticle::fn_8008F7DC(const Vec& vel)
{
    unk6C = vel;
}

// 0x8008F7FC
Vec Reticle::fn_8008F7FC()
{
    return unk6C;
}

// 0x8008F820
Vec Reticle::getPosition()
{
    return mPosition;
}

// 0x8008F844
void Reticle::show()
{
    mHidden = 0;
}

// 0x8008F850
void Reticle::hide()
{
    mHidden = 1;
}

// 0x8008DA04
Reticle::Reticle(Critter* critter)
    : Task(critter->Task::mManager, 8), mMaxPitch(0.3926991f), mMaxHeading(1.5707964f), mCritter(critter),
      mOn(0), mMode(0), mRange(30.0f), mFramesSinceLook(0), mLookInterval(30), mHidden(0), mPosition(0.0f, 0.0f, 0.0f)
{
    turnOn();
    scheduleNextFrame(this);
}

// 0x8008DB6C
Reticle::~Reticle()
{
    turnOff();
}

// 0x8008DCD0
void Reticle::fn_v02(CellList& out)
{
    if (mTarget.operator->()) {
        CellList cells(getThingCell(mTarget.operator->()));
        out = cells;
    } else {
        CellList cells(g_noCell);
        out = cells;
    }
}

// The target's damage (0 to 1, smoothed while it stays the same target) and how bad it is (0-2)
void Reticle::getControls(float* v)
{
    // NON-MATCHING: 15 of 130 instructions differ (ours has 1 more), starting before the call to
    // atexit.
    static WeakRef<Critter> last;
    static float damage;
    if (mTarget.operator->()) {
        int hp = mTarget->mHealth;
        float d = 1.0f - (float)hp / (float)getSpeciesHealth(mTarget->mSpecies);
        if (mTarget.operator->() != last.operator->()) {
            damage = d;
        } else {
            moveTowards(&damage, d, mManager->mScaledFrameTime, 8.0f);
        }
        float s = damage;
        v[0] = s;
        if (s > 0.666666f) {
            v[1] = 2.0f;
        } else {
            v[1] = (s > 0.333333f ? 1.0f : 0.0f);
        }
        last.attach(mTarget.operator->());
    }
}

// 0x8008F898
int Reticle::timeToLook()
{
    if (mFramesSinceLook++ > mLookInterval) {
        mFramesSinceLook = 0;
        return 1;
    }
    return 0;
}

// 0x8008F8D0
int Reticle::hasTarget()
{
    if (mTarget.operator->()) {
        return 1;
    }
    return 0;
}

// 0x8008E0D4
void Reticle::update()
{
    if (!mTarget.operator->() || timeToLook()) {
        forgetTargets();
        fn_8008EA30();
    }
    fn_8008E2C0();
    scheduleNextFrame(this);
}

static inline float fn_8008E2C0_inline2(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

static inline Vec fn_8008E2C0_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

void Reticle::fn_8008E2C0()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 127 of 372 instructions
    // differ, starting before the call to EffectHandle::isEmpty.
    if (mEffect.isEmpty() || !mTarget.operator->()) {
        return;
    }
    int bone = mTarget->findBone("m_reticle");
    BoneInfo b;
    mTarget->getBone(bone, &b);
    Mat m;
    mTarget->getMatrix(m);
    Vec p;
    if (bone) {
        PSMTX44Concat(&b.mMatrix, &m, &m);
        p = fn_8008E2C0_inline(m, Vec(0.0f, 0.0f, 0.0f));
    } else {
        AnimPlayer* a = mTarget->mAnimPlayer;
        Vec sum(0.0f, 0.0f, 0.0f);
        int n = a->getJointCount();
        for (int i = 0; i < n; i++) {
            sum += Vec((const Vec&)a->mJoints[i].mWorld.getRow(3));
        }
        float k = 1.0f / (float)n;
        sum.mZ *= k;
        sum.mX *= k;
        sum.mY *= k;
        p = mTarget->localToWorld(sum);
    }
    Vec d = mPosition - p;
    if (d.lengthSquared() < 25.0f) {
        moveTowards(&mPosition.mX, p.mX, getManager()->mScaledFrameTime, 16.0f);
        moveTowards(&mPosition.mY, p.mY, getManager()->mScaledFrameTime, 16.0f);
        moveTowards(&mPosition.mZ, p.mZ, getManager()->mScaledFrameTime, 16.0f);
    } else {
        mPosition = p;
    }

    // Its size: the same on screen at any distance
    Vec c = ((Camera*)g_sim->cameraStack->top())->getCenter() - mPosition;
    float fov = ((Camera*)g_sim->cameraStack->top())->getFov();
    float dist = fastSqrt(c.lengthSquared());
    float s = fn_8008E2C0_inline2((dist * 1.3333334f) * tanf(fov * 0.5f * 0.017453292f), 0.0f, 1000.0f);
    float scale = s * 0.1f;

    const AABox* box = (const AABox*)(ThingLeaf*)mTarget.operator->();
    Vec off(0.0f, 0.0f, (box->mMax - box->mMin).mZ * 0.5f);
    off *= mTarget->mSpecies->mReticleOffsetScale;
    makeTranslation(m, mPosition + off);
    if (mHidden) {
        scale = 0.0f;
    }
    m.mValues[0][0] = scale;
    m.mValues[1][1] = scale;
    m.mValues[2][2] = scale;
    mEffect.setMatrix(m);
}

void Reticle::fn_8008E890(Critter* t)
{
    // NON-MATCHING: the original has `addi r31, r1, 0x8` where ours has `addi r3, r1, 0x18`; the
    // original has `addi r3, r1, 0x18` where ours has `li r4, 0x0` near the call to getThingCell.
    mTarget = t;
    if (mTarget.operator->() && mEffect.isEmpty()) {
        CellList cells(getThingCell(mTarget.operator->()));
        mEffect.fn_800FE2E8("interface/fx_reticle_2", &cells, 0, this, 0, -1);
    }
}

void Reticle::fn_8008EA30()
{
    // NON-MATCHING: register allocation differs near the call to Reticle::fn_8008E890.
    Quat q0(mHeading);
    float heading = getHeading(q0);
    Vec p = mCritter->mPosition;
    BoxTreeLeafVector found(0);
    int n = fn_8014949C((BoxTree*)g_sim->things, p, mRange, found);
    float nearest = 3.4028235e38f;
    float closest = 3.4028235e38f;
    for (int i = 0; i < n; i++) {
        Thing* o = (Thing*)found[i];
        Critter* t = (Critter*)o->asCritter();
        if (!t || t == mCritter.operator->() || t->mSpecies->mFriendly || t->mHealth <= 0 ||
            (t->mFlags & 0x1000)) {
            continue;
        }
        Vec d = t->mPosition - p;
        float r = wrapValue(heading - getHeading(d), -3.1415927f, 3.1415927f);
        float yaw = r;
        r = getPitch(d);
        r = wrapValue(getPitch(mHeading) - r, -3.1415927f, 3.1415927f);
        float pitch = r;

        // On screen?
        Camera* cam = (Camera*)g_sim->cameraStack->top();
        Vec e = t->mPosition - cam->mPosition;
        Quat q = ((Camera*)g_sim->cameraStack->top())->getRotation();
        r = wrapValue(getHeading(q) - getHeading(e), -3.1415927f, 3.1415927f);
        float view = r;
        float k = ((Camera*)g_sim->cameraStack->top())->getFov() * 0.5f * 0.017453292f;
        if (absValue(view) > k ||
            absValue(pitch) > mMaxPitch ||
            absValue(yaw) > mMaxHeading) {
            continue;
        }
        float dist = d.lengthSquared();
        if (dist < nearest && t->mOpacity != 0.0f) {
            nearest = dist;
            mNearest = t;
        }
        if (yaw < closest && t->mOpacity != 0.0f) {
            closest = yaw;
            mClosestToHeading = t;
        }
    }
    switch (mMode) {
    case 0:
        fn_8008E890(mNearest.operator->());
        break;
    case 1:
        fn_8008E890(mClosestToHeading.operator->());
        break;
    case 2:
        if (nearest / mRange > closest / mMaxHeading) {
            fn_8008E890(mNearest.operator->());
        } else {
            fn_8008E890(mClosestToHeading.operator->());
        }
        break;
    }
}

// 0x8008F8F8
void Reticle::turnOn()
{
    mOn = 1;
}

// 0x8008F904
void Reticle::turnOff()
{
    mOn = 0;
    if (!mEffect.isEmpty()) {
        mEffect.stop(0);
        mEffect.release();
    }
}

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

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE8D0 = 0;
int lbl_803BE8D4 = 0;
int lbl_803BE8D8 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
