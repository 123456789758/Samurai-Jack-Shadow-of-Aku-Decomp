#pragma implementation "reticle.h"
#line 2 "c:/ad/jack/src/jackmain/reticle.cpp"
// The file name is made up (the original's isn't known).
// The lock-on reticle: a task that looks for a target around its character (the nearest one, the
// one closest to where it faces, or a mix of both) and keeps the reticle effect on it, sized to
// stay the same on screen. The names are made up.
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
unsigned long findThingsInSphere(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
float moveTowards(float* x, float target, float timeStep, float speed);  // moves x towards target
int getSpeciesHealth(Species* species);  // its health (jackmain/species.cpp)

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
void Reticle::setVelocity(const Vec& vel)
{
    unk6C = vel;
}

// 0x8008F7FC
Vec Reticle::getVelocity()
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

// 0x8008DED0
// The target's damage (0 to 1, smoothed while it stays the same target) and how bad it is (0-2)
void Reticle::getControls(float* values)
{
    // NON-MATCHING: 15 of 130 instructions differ (ours has 1 more), starting before the call to
    // atexit.
    static WeakRef<Critter> last;
    static float damage;
    if (mTarget.operator->()) {
        int health = mTarget->mHealth;
        float lost = 1.0f - (float)health / (float)getSpeciesHealth(mTarget->mSpecies);
        if (mTarget.operator->() != last.operator->()) {
            damage = lost;
        } else {
            moveTowards(&damage, lost, mManager->mScaledFrameTime, 8.0f);
        }
        float dmg = damage;
        values[0] = dmg;
        if (dmg > 0.666666f) {
            values[1] = 2.0f;
        } else {
            values[1] = (dmg > 0.333333f ? 1.0f : 0.0f);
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
        findTarget();
    }
    moveReticle();
    scheduleNextFrame(this);
}

static inline float clampValue(float value, float low, float high)  // clamp
{
    return value > low ? (value < high ? value : high) : low;
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)  // transforms a point
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

// 0x8008E2C0
void Reticle::moveReticle()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 127 of 372 instructions
    // differ, starting before the call to EffectHandle::isEmpty.
    if (mEffect.isEmpty() || !mTarget.operator->()) {
        return;
    }
    int bone = mTarget->findBone("m_reticle");
    BoneInfo boneInfo;
    mTarget->getBone(bone, &boneInfo);
    Mat matrix;
    mTarget->getMatrix(matrix);
    Vec pos;
    if (bone) {
        PSMTX44Concat(&boneInfo.mMatrix, &matrix, &matrix);
        pos = transformedPoint(matrix, Vec(0.0f, 0.0f, 0.0f));
    } else {
        AnimPlayer* anims = mTarget->mAnimPlayer;
        Vec sum(0.0f, 0.0f, 0.0f);
        int count = anims->getJointCount();
        for (int i = 0; i < count; i++) {
            sum += Vec(TEMP_CAST(const Vec&, anims->mJoints[i].mWorld.getRow(3)));
        }
        float weight = 1.0f / (float)count;
        sum.mZ *= weight;
        sum.mX *= weight;
        sum.mY *= weight;
        pos = mTarget->localToWorld(sum);
    }
    Vec offset = mPosition - pos;
    if (offset.lengthSquared() < 25.0f) {
        moveTowards(&mPosition.mX, pos.mX, getManager()->mScaledFrameTime, 16.0f);
        moveTowards(&mPosition.mY, pos.mY, getManager()->mScaledFrameTime, 16.0f);
        moveTowards(&mPosition.mZ, pos.mZ, getManager()->mScaledFrameTime, 16.0f);
    } else {
        mPosition = pos;
    }

    // Its size: the same on screen at any distance
    Vec toCamera = ((Camera*)g_sim->cameraStack->top())->getCenter() - mPosition;
    float fov = ((Camera*)g_sim->cameraStack->top())->getFov();
    float dist = fastSqrt(toCamera.lengthSquared());
    float size = clampValue((dist * 1.3333334f) * tanf(fov * 0.5f * 0.017453292f), 0.0f, 1000.0f);
    float scale = size * 0.1f;

    const AABox* box = (const AABox*)(ThingLeaf*)mTarget.operator->();
    Vec off(0.0f, 0.0f, (box->mMax - box->mMin).mZ * 0.5f);
    off *= mTarget->mSpecies->mReticleOffsetScale;
    makeTranslation(matrix, mPosition + off);
    if (mHidden) {
        scale = 0.0f;
    }
    matrix.mValues[0][0] = scale;
    matrix.mValues[1][1] = scale;
    matrix.mValues[2][2] = scale;
    mEffect.setMatrix(matrix);
}

// 0x8008E890
void Reticle::setTarget(Critter* target)
{
    // NON-MATCHING: the original has `addi r31, r1, 0x8` where ours has `addi r3, r1, 0x18`; the
    // original has `addi r3, r1, 0x18` where ours has `li r4, 0x0` near the call to getThingCell.
    mTarget = target;
    if (mTarget.operator->() && mEffect.isEmpty()) {
        CellList cells(getThingCell(mTarget.operator->()));
        mEffect.startNamedSim("interface/fx_reticle_2", &cells, 0, this, 0, -1);
    }
}

// 0x8008EA30
void Reticle::findTarget()
{
    // NON-MATCHING: register allocation differs near the call to Reticle::setTarget.
    Quat facing(mHeading);
    float heading = getHeading(facing);
    Vec pos = mCritter->mPosition;
    BoxTreeLeafVector found(0);
    int count = findThingsInSphere((BoxTree*)g_sim->things, pos, mRange, found);
    float nearest = 3.4028235e38f;
    float closest = 3.4028235e38f;
    for (int i = 0; i < count; i++) {
        Thing* thing = (Thing*)found[i];
        Critter* critter = (Critter*)thing->asCritter();
        if (!critter || critter == mCritter.operator->() || critter->mSpecies->mFriendly || critter->mHealth <= 0 ||
            (critter->mFlags & 0x1000)) {
            continue;
        }
        Vec delta = critter->mPosition - pos;
        float turn = wrapValue(heading - getHeading(delta), -3.1415927f, 3.1415927f);
        float yaw = turn;
        turn = getPitch(delta);
        turn = wrapValue(getPitch(mHeading) - turn, -3.1415927f, 3.1415927f);
        float pitch = turn;

        // On screen?
        Camera* cam = (Camera*)g_sim->cameraStack->top();
        Vec fromCamera = critter->mPosition - cam->mPosition;
        Quat camRot = ((Camera*)g_sim->cameraStack->top())->getRotation();
        turn = wrapValue(getHeading(camRot) - getHeading(fromCamera), -3.1415927f, 3.1415927f);
        float view = turn;
        float halfFov = ((Camera*)g_sim->cameraStack->top())->getFov() * 0.5f * 0.017453292f;
        if (absValue(view) > halfFov ||
            absValue(pitch) > mMaxPitch ||
            absValue(yaw) > mMaxHeading) {
            continue;
        }
        float dist = delta.lengthSquared();
        if (dist < nearest && critter->mOpacity != 0.0f) {
            nearest = dist;
            mNearest = critter;
        }
        if (yaw < closest && critter->mOpacity != 0.0f) {
            closest = yaw;
            mClosestToHeading = critter;
        }
    }
    switch (mMode) {
    case 0:
        setTarget(mNearest.operator->());
        break;
    case 1:
        setTarget(mClosestToHeading.operator->());
        break;
    case 2:
        if (nearest / mRange > closest / mMaxHeading) {
            setTarget(mNearest.operator->());
        } else {
            setTarget(mClosestToHeading.operator->());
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
