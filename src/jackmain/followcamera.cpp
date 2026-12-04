#line 2 "c:/ad/jack/src/jackmain/followcamera.cpp"
// The file name is made up (the original's isn't known).
// The follow camera: stays behind and above its target, turned with the right stick, kept out of
// walls by sweeps, with modes for a boss (looking at it), an orbit, a swing, a fixed side view and
// a reset behind the target ("camera/autoReset"). The names are made up; the functions whose
// purpose is unknown keep their address names.
// NON-MATCHING: the unit also has a copy of a map<string, 4-byte value>'s _M_erase (800A46E4) and
// the __node_alloc pair and _M_deallocate that come with it, from a header not identified yet.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/angles.h"
#include "elem/mud/sharedvar.h"
#include "elem/twig/restype.h"
#include "elem/sweep.h"
#include "elem/settings.h"
#include "elem/unk_nodealloc.h"
#include "game/camera.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/pausemenu.h"
#include "jackmain/reticle.h"
#include "jackmain/ui.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

// A bone of an animation player (jackmain/aicombat.cpp)



extern float g_sweepRadius;
extern SettingHandle g_cameraAutoReset;
extern int g_playerPad;
extern SharedVarHandle g_sakaiMode;  // a level variable (jackmain/critter.cpp)

float intersectFraction(const Vec4& plane, const Vec& a, const Vec& b);  // where a segment meets a plane
unsigned long randomInt(unsigned long n);  // a random number below n
void moveThing(Thing* o, LevelCell* cell, const Vec& from, const Vec& to);  // finds its cell
void moveThing(Thing* o, const Vec& to);  // moves it

class FollowCamera : public Camera {
public:
    FollowCamera();
    virtual ~FollowCamera();
    virtual int getTarget();
    virtual void handleMessage(const void* e);
    virtual Vec getEye();
    virtual void setRotation(const Quat& rot);
    virtual void updateCamera(float timeStep);
    virtual int fn_800704B4();
    virtual int fn_800704BC();
    virtual int fn_800A4954();
    virtual void setTarget(Thing* target);
    virtual void pickMode(const ThingState& at, float timeStep, PadState* pad);
    virtual void followNormal(const ThingState& at, float timeStep, PadState* pad);  // normal (or a boss)
    virtual void updateOverShoulder(float timeStep, const ThingState& at, PadState* pad);  // over the shoulder
    virtual void circle(float timeStep, const ThingState& at, PadState* pad);  // circles
    virtual void updateSwing(float timeStep, const ThingState& at, PadState* pad);  // swings
    virtual void updateTurnBehind(float timeStep, const ThingState& at, PadState* pad);  // turns behind it
    virtual void orbit(const ThingState& at, float timeStep, PadState* pad, int keep);
    virtual void updateFollow(const ThingState& at, float timeStep, PadState* pad);  // follows
    virtual void updateBehind(float timeStep, const ThingState& at, PadState* pad);  // behind it
    virtual void updateFov(float timeStep, const ThingState& at, PadState* pad);  // field of view
    virtual void updateLook(const ThingState& at, float timeStep, PadState* pad);  // where it looks
    virtual void goBehind(const Quat& rot);

    void takeAnglesFrom(const Vec& at);  // takes its angles from where it is
    Vec approach(float timeStep, float speed, const Vec& from, const Vec& to);
    int slideToward(const Vec& at, Vec& to);
    int slideAndMove(const Vec& at, Vec& to);
    void sweepInTwo(const Vec& at, Vec& to);
    int getMode();
    void placeAt(const Vec& at, const Quat& rot);
    void resetHeading();
    void lookAt(const Vec& at);  // looks at it
    int sweep(const Vec& from, const Vec& to, SweepHit* hit, int a);

    /* 0x0B8 */ Thing* mTarget;
    /* 0x0BC */ float mTargetFov;  // the field of view it moves to
    /* 0x0C0 */ float mPitch;
    /* 0x0C4 */ float mDist;
    /* 0x0C8 */ float mHeading;
    /* 0x0CC */ char unkCC[0x8];
    /* 0x0D4 */ float mHeadingOffset;
    /* 0x0D8 */ float unkD8;
    /* 0x0DC */ char unkDC[0x8];
    /* 0x0E4 */ int mWideViewFrames;  // frames of a wide view left
    /* 0x0E8 */ int mShakePhase;
    /* 0x0EC */ float mShakeStrength;
    /* 0x0F0 */ float mTargetHeading;  // the heading it turns to
    /* 0x0F4 */ int unkF4;
    /* 0x0F8 */ int unkF8;
    /* 0x0FC */ int mNoSmoothing;  // nonzero: no smoothing
    /* 0x100 */ Vec mLookAt;  // where it looks
    /* 0x10C */ Vec mLastPos;  // last frame's position
    /* 0x118 */ float mNearHalfWidth;  // near plane half width
    /* 0x11C */ int mResetFrames;  // frames to an automatic reset
    /* 0x120 */ float unk120;
    /* 0x124 */ int mMode;
    /* 0x128 */ float mHighestPitch;
    /* 0x12C */ float mLowestPitch;
    /* 0x130 */ float mMaxHeadingOffset;  // farthest heading from the target's
    /* 0x134 */ int mSwingDir;
    /* 0x138 */ char unk138[0x8];
};

int g_hidePlayer = 0;
int g_idleTurnFrames = 300;  // frames without input before it turns behind the target
float g_cameraSpeed = 16.0f;  // speed
float lbl_803BEAB0 = -0.21162117f;
float g_orbitHeading = 0.0f;  // the orbit's last clear heading, pitch and distance
float g_orbitPitch = 0.0f;
float g_orbitDistance = 0.0f;
int g_notLookingAtBoss = 0;

static inline float wrapAngle(float angle, float low, float high)  // wraps an angle
{
    float wrapped = fmodf(angle - low, high - low);
    if (0.0f > wrapped) {
        wrapped += high - low;
    }
    return wrapped + low;
}

static inline float clampElse(float value, float low, float high)  // clamps (the bound set in an else)
{
    float clamped;
    if (value > low) {
        if (value < high) {
            clamped = value;
        } else {
            clamped = high;
        }
    } else {
        clamped = low;
    }
    return clamped;
}

static inline float clampValue(float value, float low, float high)  // clamps
{
    float clamped;
    if (value > low) {
        if (value < high) {
            clamped = value;
        } else {
            clamped = high;
        }
    } else {
        clamped = low;
    }
    return clamped;
}

static inline Vec downVec() { return Vec(0.0f, 0.0f, -1.0f); }  // down

static inline Vec upVec() { return Vec(0.0f, 0.0f, 1.0f); }  // up

static inline Vec lerpVec(const Vec& from, const Vec& to, float frac)  // from a to b
{
    return from + (to - from) * frac;
}

static inline Vec rotateByQuat(const Quat& rot, const Vec& vec)  // rotates v
{
    Vec result;
    rot.rotate(vec, result);
    return result;
}

static inline Vec crossOf(const Vec& left, const Vec& right)  // cross product
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, right.mX * left.mZ - left.mX * right.mZ,
               left.mX * right.mY - left.mY * right.mX);
}

static inline void scaleAxis(PadAxis& axis, float len)  // scales it to that length
{
    float lenSq = axis.mX * axis.mX + axis.mY * axis.mY;
    if (lenSq != 0.0f) {
        axis *= fastRsqrt(lenSq) * len;
    }
}

// 0x800A0344
Vec clampOffset(const Vec& offset)
{
    // NON-MATCHING: 30 of 80 instructions differ.
    float offX = offset.mX;
    float offY = offset.mY;
    float offZ = offset.mZ;
    float flatSq = offX * offX + offY * offY;
    float heightSq = offZ * offZ;
    float lenSq = flatSq + heightSq;
    if (36.0f < lenSq) {
        if (heightSq >= 36.0f) {
            return Vec(0.0f, 0.0f, offZ);
        }
        float scale = fastSqrt((36.0f - heightSq) / flatSq);
        return Vec(offX * scale, offY * scale, offZ);
    }
    if (lenSq < 16.0f) {
        PadAxis flat;
        flat.set(offX, offY);
        scaleAxis(flat, 4.0f);
        return Vec(flat.mX, flat.mY, offset.mZ);
    }
    return offset;
}

// 0x800A0484
FollowCamera::FollowCamera()
{
    mHeadingOffset = 0.0f;
    mShakeStrength = 0.0f;
    unk120 = 1.0f;
    mMode = 1;
    mTarget = 0;
    mWideViewFrames = 0;
    mShakePhase = 0;
    unkF4 = 0;
    unkF8 = 0;
    mNoSmoothing = 0;
    mResetFrames = 0;
    mSwingDir = 0;
    mFov = 80.0f;
    mTargetFov = 80.0f;
    mPitch = -0.21162117f;
    mDist = 6.0f;
    mNearHalfWidth = nearHalfWidth(Size2D(1.0f, 0.75f), mFov * 0.017453292f * 0.5f);
    mHighestPitch = 0.3926991f;
    mLowestPitch = -0.7853982f;
    mMaxHeadingOffset = 3.1415927f;
    goBehind(mTarget ? mTarget->getRotation() : Quat(0.0f, 0.0f, 0.0f, 1.0f));
    Vec pos = mTarget ? mTarget->getCenter() : Vec(0.0f, 0.0f, 0.0f);
    mLookAt = pos;
    g_sim->cameraStack->push((StackCamera*)this);
    g_hidePlayer = 0;
    mLastPos = mEye;
}

// 0x800A06D8
void FollowCamera::goBehind(const Quat& rot)
{
    if (mTarget) {
        ThingState state;
        mTarget->getState(&state);
        Vec back = -directionFromAngles(getHeading(rot), -0.21162117f) * 6.0f;
        mEye = state.mPos + back;
        mLookAt = state.mPos;
        mShakeStrength = 0.0f;
        takeAnglesFrom(state.mPos);
        mMode = 1;
    }
}

// 0x800A0810
void FollowCamera::takeAnglesFrom(const Vec& at)
{
    // NON-MATCHING: 26 of 135 instructions differ, starting before the call to getPitch.
    Vec away = mEye - at;
    float distSq = away.lengthSquared();
    if (fastSqrt(distSq) < 6.0f && distSq != 0.0f) {
        away *= fastRsqrt(distSq) * 6.0f;
    }
    mEye = at + away;
    mDist = fastSqrt(away.lengthSquared());
    mPitch = getPitch(-away);
    mHeading = wrapAngle(getHeading(-away), -3.1415927f, 3.1415927f);
}

// The messages the camera reads (their senders build them with types of their own)

// Shake (0x17: jackmain/aicombat.cpp, projectile.cpp, playercontroller.cpp)
struct ShakeMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float mAmount;  // added to the strength (at most 1)
};

// Go to a place (0x19)
struct PlaceMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ Vec mEye;
    /* 0x14 */ Quat mRotation;
};

// A mode (0x1A, jackmain/playercontroller.cpp)
struct CameraModeMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mMode;  // 0: behind the target; 1-4: the modes 0x20, 0x10, 4 (swinging) and 0x40
};

// The pitch's limits (0x1B, jackmain/playercontroller.cpp's ladders)
struct PitchLimitsMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ float mLowest;
    /* 0x0C */ float mHighest;
    /* 0x10 */ int mReset;  // back to the defaults instead
};

// How far the heading may turn from the target's (0x1C, the ladders too)
struct HeadingLimitMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ float mMaxOffset;
    /* 0x0C */ int mReset;  // no limit instead
};

// 0x800A0A2C
void FollowCamera::handleMessage(const void* entry)
{
    ThingState state;
    mTarget->getState(&state);
    switch (*(const int*)entry) {
    case 0x17: {  // shake
        const ShakeMessage* shake = (const ShakeMessage*)entry;
        if (!mShakePhase) {
            mShakeStrength = 0.0f;
        }
        mShakePhase = shake->mFrames;
        mShakeStrength = clampElse(mShakeStrength + shake->mAmount, 0.0f, 1.0f);
        break;
    }
    case 0x18:  // turn behind the target
        takeAnglesFrom(state.mPos);
        mTargetHeading = getHeading(mTarget->getRotation());
        mMode |= 0x80;
        break;
    case 0x19: {  // go here
        const PlaceMessage* place = (const PlaceMessage*)entry;
        mEye = place->mEye;
        mRotation = place->mRotation;
        break;
    }
    case 0x1B: {  // pitch limits
        const PitchLimitsMessage* limits = (const PitchLimitsMessage*)entry;
        if (!limits->mReset) {
            mHighestPitch = limits->mHighest;
            mLowestPitch = limits->mLowest;
        } else {
            mHighestPitch = 0.3926991f;
            mLowestPitch = -0.7853982f;
        }
        break;
    }
    case 0x1C: {  // heading limit
        const HeadingLimitMessage* limit = (const HeadingLimitMessage*)entry;
        if (!limit->mReset) {
            mMaxHeadingOffset = limit->mMaxOffset;
        } else {
            mMaxHeadingOffset = 3.1415927f;
        }
        break;
    }
    case 0x1A: {  // a mode
        int mode = ((const CameraModeMessage*)entry)->mMode;
        if (mode == 0) {
            mHeading = 0.0f;
            mDist = 6.0f;
            mPitch = -0.21162117f;
            mMode = 1;
            goBehind(mTarget->getRotation());
        } else if (mode == 1) {
            mMode = 0x20;
        } else if (mode == 2) {
            takeAnglesFrom(state.mPos);
            mMode = 0x10;
        } else if (mode == 3) {
            takeAnglesFrom(state.mPos);
            mMode = 4;
            mSwingDir = randomInt(2) & 1;
        } else if (mode == 4) {
            takeAnglesFrom(state.mPos);
            mMode = 0x40;
        }
        break;
    }
    }
}

// 0x800A0D10
void FollowCamera::updateOverShoulder(float timeStep, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 146 of 332 instructions
    // differ (ours has 3 more), starting before the call to getHeading.
    float heading = getHeading(mTarget->getRotation());
    Vec fwd = mTarget->getRotation().getYAxis();
    Vec side = mTarget->getRotation().getXAxis();
    AnimPlayer* model = 0;
    if (mTarget) {
        model = ((Critter*)mTarget->asCritter())->mAnimPlayer;
    }
    if (model) {
        JointState* spine = model->findJointState("spine1");
        mDist = 2.5f;
        Vec spineSide = -Quat(spine->mLocal).getXAxis();
        Vec dir1 = directionFromAngles(heading, getPitch(spineSide));
        Vec dir2 = directionFromAngles(heading, getPitch(spineSide));
        Vec off = side * 1.5f;
        off += -dir2 * mDist;
        SweepHit hit;
        float dist = mDist;
        if (sweep(at.mPos, at.mPos + off, &hit, 1)) {
            dist = fastSqrt((hit.mPoint - at.mPos).lengthSquared());
        }
        mEye = approach(timeStep, 24.0f, Vec(mEye), at.mPos + off.normalized() * dist);
        Vec look = at.mPos + (dir1 * 50.0f);
        mLookAt = approach(timeStep, 24.0f, Vec(mLookAt), Vec(look));
        Vec back = mEye - mLookAt;
        mRotation = rotationFromDirection(-back, 0.0f);
    }
}

// 0x800A1234
void FollowCamera::updateTurnBehind(float timeStep, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 99 of 246 instructions differ,
    // starting before the call to getHeading.
    const PadAxis& stick = pad->mAxes[PAD_C_STICK];
    if (fastSqrt(stick.mX * stick.mX + stick.mY * stick.mY) != 0.0f) {
        unk120 = 1.0f;
        mMode &= ~0x80;
    } else {
        float diff = wrapAngle(mTargetHeading - getHeading(mRotation), -3.1415927f, 3.1415927f);
        mDist = 6.0f;
        float pitch = -0.21162117f;
        Vec target = at.mPos;
        Vec eye = mEye;
        Vec away = eye - target;
        SweepHit hit;
        Vec down = mTarget->mPosition + downVec();
        if (sweep(mTarget->mPosition, down, &hit, 0) && !hit.isSteep()) {
            Vec along = crossOf(hit.mNormal, upVec());
            Vec across = crossOf(hit.mNormal, along);
            float slope;
            if (across.lengthSquared() != 0.0f) {
                slope = getPitch(across) * -dotProduct(away, hit.mNormal);
            } else {
                slope = 0.0f;
            }
            pitch = clampValue(slope, -1.5707964f, 1.5707964f);
        }
        mPitch = wrapAngle(pitch + -0.21162117f, -3.1415927f, 3.1415927f);
        if (fabsf(diff) < 0.017453292f) {
            mTargetFov = 80.0f;
            mHeading = mTargetHeading;
            unk120 = 1.0f;
            mMode &= ~0x80;
        } else {
            mHeading += wrapAngle(mTargetHeading - mHeading, -3.1415927f, 3.1415927f) / (unk120 * 4.0f);
        }
        orbit(at, timeStep, pad, 0);
    }
}

// 0x800A160C
int anyInput(PadState* pad)
{
    for (int i = 0; i < 9; i++) {
        bool pressed;
        if (!(!pad->isDown(i) || pad->mLocked[i])) {
            pad->mLocked[i] = 1;
            pressed = true;
        } else {
            pressed = false;
        }
        if (pressed) {
            return 1;
        }
        if (pad->isDown(i)) {
            return 1;
        }
    }
    for (int index = 0; index < 3; index++) {
        const PadAxis& padAxis = pad->mAxes[index];
        if (0.0f < padAxis.mX * padAxis.mX + padAxis.mY * padAxis.mY) {
            return 1;
        }
    }
    return 0;
}

// 0x800A16CC
void FollowCamera::pickMode(const ThingState& at, float timeStep, PadState* pad)
{
    if (mMode & 0x80) {
        return;
    }
    if (mMode == 0x10 && anyInput(pad)) {
        mMode = 1;
    }
    if (mMode == 4) {
        return;
    }
    if (mMode == 0x40) {
        return;
    }
    Vec delta = mEye - at.mPos;
    unsigned int anim = ((Critter*)mTarget->asCritter())->mAnim;
    bool busy = anim - 0xC6 <= 3;  // in one of four animations
    if (mMode != 8 && pad->isDown(PAD_L)) {
        if (((Critter*)mTarget->asCritter())->isBlocking()) {
            takeAnglesFrom(at.mPos);
            mTargetHeading = getHeading(mTarget->getRotation());
            mMode = 0x88;
            return;
        }
    }
    if (!busy && mMode == 8) {
        if (!pad->isDown(PAD_L) || !((Critter*)mTarget->asCritter())->isBlocking()) {
            mMode = 1;
            return;
        }
    }
    if (mMode == 8) {
        return;
    }
    if (mMode == 2) {
        const PadAxis& padAxis = pad->mAxes[PAD_C_STICK];
        if (fastSqrt(padAxis.mX * padAxis.mX + padAxis.mY * padAxis.mY) == 0.0f) {
            mMode = 1;
        }
    }
    if (at.mPlayerControl) {
        if (fastSqrt(pad->mAxes[PAD_C_STICK].mX * pad->mAxes[PAD_C_STICK].mX + pad->mAxes[PAD_C_STICK].mY * pad->mAxes[PAD_C_STICK].mY) == 0.0f) {
            const PadAxis& padAxis2 = pad->mAxes[PAD_DPAD];
            if (fastSqrt(padAxis2.mX * padAxis2.mX + padAxis2.mY * padAxis2.mY) == 0.0f) {
                return;
            }
        }
        mResetFrames = g_idleTurnFrames;
        if (mMode != 2) {
            mDist = fastSqrt(delta.lengthSquared());
            mPitch = getPitch(-delta);
            mHeading = wrapAngle(getHeading(-delta), -3.1415927f, 3.1415927f);
            mMode = 2;
        } else {
            mHeading = wrapAngle(pad->mAxes[PAD_C_STICK].mX * 1.7453293f * timeStep + mHeading, -3.1415927f, 3.1415927f);
            float rel = wrapAngle(mHeading - getHeading(mTarget->getRotation()), -3.1415927f,
                                           3.1415927f);
            float valueA = fabsf(rel);
            if (valueA > mMaxHeadingOffset) {
                mHeading = wrapAngle(rel / valueA * mMaxHeadingOffset + getHeading(mTarget->getRotation()),
                                           -3.1415927f, 3.1415927f);
            }
            float progress = wrapAngle(-pad->mAxes[PAD_C_STICK].mY * 1.7453293f * timeStep + mPitch, -3.1415927f, 3.1415927f);
            mPitch = clampValue(progress, mLowestPitch, mHighestPitch);
            mDist = 6.0f;
        }
    }
}

// 0x800A1C2C
void FollowCamera::updateBehind(float timeStep, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 139 of 327 instructions differ
    // (ours has 2 fewer), starting before the call to FollowCamera::sweep.
    Vec target = at.mPos;
    Vec eye = mEye;
    Vec away = eye - target;
    float pitch = -0.21162117f;
    SweepHit hit;
    Vec down = mTarget->mPosition + downVec();
    if (sweep(mTarget->mPosition, down, &hit, 0) && !hit.isSteep()) {
        Vec along = crossOf(hit.mNormal, upVec());
        Vec across = crossOf(hit.mNormal, along);
        float slope;
        if (across.lengthSquared() != 0.0f) {
            slope = getPitch(across) * -dotProduct(away, hit.mNormal);
        } else {
            slope = 0.0f;
        }
        pitch = clampValue(slope, -1.5707964f, 1.5707964f);
    }
    mPitch = wrapAngle(pitch + -0.21162117f, -3.1415927f, 3.1415927f);
    Vec off = -directionFromAngles(getHeading(mTarget->getRotation()), mPitch) * mDist;
    float dist = mDist;
    SweepHit hit2;
    if (sweep(target, target + off, &hit2, 1)) {
        dist = fastSqrt((hit2.mPoint - at.mPos).lengthSquared()) - 0.11f;
    }
    mEye = approach(timeStep, 16.0f, Vec(mEye), at.mPos + off.normalized() * dist);
    updateLook(at, timeStep, pad);
}

// 0x800A2148
void FollowCamera::orbit(const ThingState& at, float timeStep, PadState* pad, int keep)
{
    bool blocked = false;
    Vec off = -directionFromAngles(mHeading, mPitch) * mDist;
    float dist = mDist;
    SweepHit hit;
    float height = mHeading;
    float progress = mPitch;
    if (sweep(at.mPos, at.mPos + off, &hit, 1)) {
        Vec from2 = at.mPos - hit.mPoint;
        Vec to = at.mPos - mEye;
        if (keep) {
            if (from2.lengthSquared() < to.lengthSquared()) {
            if (from2.lengthSquared() < 16.0f) {
                blocked = true;
            }
            Vec from = at.mPos + off;
            if (sweep(from, at.mPos, &hit, 1)) {
                blocked = true;
            }
        }
        } else {
            dist = fastSqrt((hit.mPoint - at.mPos).lengthSquared()) - 0.11f;
        }
    }
    if (keep) {
        if (!blocked) {
            g_orbitHeading = mHeading;
            g_orbitPitch = mPitch;
            g_orbitDistance = dist;
        } else {
            height = g_orbitHeading;
            progress = g_orbitPitch;
            mHeading = height;
            mPitch = progress;
            dist = g_orbitDistance;
        }
    }
    Vec offset = -directionFromAngles(height, progress) * dist;
    mEye = approach(timeStep, g_cameraSpeed, Vec(mEye), at.mPos + offset);
    updateLook(at, timeStep, pad);
}

// 0x800A24EC
void FollowCamera::followNormal(const ThingState& at, float timeStep, PadState* pad)
{
    Critter* boss = g_reticle->mTarget.get();  // the locked-on target
    if (!boss || !boss->mSpecies->mCameraLOSFade) {
        updateFollow(at, timeStep, pad);
        g_notLookingAtBoss = 1;
    } else {
        if (g_notLookingAtBoss) {
            takeAnglesFrom(at.mPos);
            g_notLookingAtBoss = 0;
        }
        Vec delta = Vec(g_reticle->mPosition) - mTarget->getCenter();
        mHeading = getHeading(delta);
        mPitch = clampValue(getPitch(delta), mLowestPitch, 0.0f);
        orbit(at, timeStep, pad, 0);
    }
}

float g_targetGroundPitch = -0.21162117f;  // the ground's pitch under the target

// 0x800A267C
void FollowCamera::updateFollow(const ThingState& at, float timeStep, PadState* pad)
{
    // NON-MATCHING: 243 of 662 instructions differ, starting before the call to
    // FollowCamera::sweep.
    static Vec last(0.0f, 0.0f, 0.0f);
    Vec vec;
    vec = at.mPos;
    Vec eye;
    eye = mEye;
    Vec away = eye - vec;
    float distSq = away.lengthSquared();
    if (36.0f < distSq && distSq != 0.0f) {
        away *= fastRsqrt(distSq) * 6.0f;
    }
    distSq = away.lengthSquared();
    if (distSq < 16.0f && distSq != 0.0f) {
        away *= fastRsqrt(distSq) * 4.0f;
    }
    SweepHit hit;
    float target = g_targetGroundPitch;
    Vec down = mTarget->mPosition + downVec();
    if (sweep(mTarget->mPosition, down, &hit, 0)) {
        if (!hit.isSteep()) {
            Vec along = crossOf(hit.mNormal, upVec());
            Vec across = crossOf(hit.mNormal, along);
            float slope;
            if (across.lengthSquared() != 0.0f) {
                slope = getPitch(across) * -dotProduct(away, hit.mNormal);
            } else {
                slope = 0.0f;
            }
            target = clampValue(slope, -1.5707964f, 1.5707964f);
        }
        float diff = wrapAngle(target - g_targetGroundPitch, -3.1415927f, 3.1415927f);
        g_targetGroundPitch = wrapAngle(diff * timeStep + g_targetGroundPitch, -3.1415927f, 3.1415927f);
        if (fabsf(target + -0.21162117f - mPitch) < 0.17453292f) {
            g_targetGroundPitch = mPitch - -0.21162117f;
        }
    }
    mPitch = wrapAngle((g_targetGroundPitch + -0.21162117f - mPitch) * timeStep * 8.0f + mPitch, -3.1415927f,
                               3.1415927f);
    if (mPitch < -(g_targetGroundPitch + -0.21162117f)) {
        mPitch = -(g_targetGroundPitch + -0.21162117f);
    }
    if (mPitch > (g_targetGroundPitch + -0.21162117f)) {
        mPitch = g_targetGroundPitch + -0.21162117f;
    }
    float len = fastSqrt(away.lengthSquared());
    Vec off = -directionFromAngles(0.0f, mPitch) * len;
    away.mZ = off.mZ;
    Quat rot = rotationFromAngles(mHeadingOffset, 0.0f, 0.0f);
    away = rotateByQuat(rot, away);
    scaleToLength(away, len);
    SweepHit hit2;
    if (sweep(vec, vec + away, &hit2, 1)) {
        Vec fromHit = vec - hit2.mPoint;
        Vec fromEye = vec - mEye;
        const PadAxis& stick = pad->mAxes[PAD_C_STICK];
        if (stick.mX * stick.mX + stick.mY * stick.mY == 0.0f && fromHit.lengthSquared() < fromEye.lengthSquared()) {
            Vec from = vec + away;
            if (sweep(from, vec, &hit2, 1)) {
                if (hit2.isSteep()) {
                Vec toLast = last - at.mPos;
                float hdiff = wrapAngle(getHeading(toLast) - getHeading(away), -3.1415927f,
                                                 3.1415927f);
                mHeadingOffset = wrapAngle(hdiff * timeStep + mHeadingOffset, -3.1415927f, 3.1415927f);
            }
            } else {
                float hitDist = fastSqrt((hit2.mPoint - at.mPos).lengthSquared());
                scaleToLength(away, hitDist - 0.11f);
            }
        } else {
            float hitDist = fastSqrt((hit2.mPoint - at.mPos).lengthSquared());
            scaleToLength(away, hitDist - 0.11f);
        }
    } else {
        last = at.mPos;
    }
    Vec to = away + at.mPos;
    mEye = approach(timeStep, g_cameraSpeed, Vec(mEye), to);
    updateLook(at, timeStep, pad);
    mHeadingOffset *= 0.95f;
    unkD8 *= 0.95f;
}

// 0x800A30D4
void FollowCamera::updateSwing(float timeStep, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: 10 of 97 instructions differ (ours has 1 more), starting before the call to
    // fmodf.
    if (g_pauseChoice == 3) {
        mMode = 1;
    }
    if (mSwingDir == 0) {
        mHeading = wrapAngle(timeStep * 0.75f + mHeading, -3.1415927f, 3.1415927f);
        float swing = cosf(mHeading) / 3.1415927f;
        mDist = 6.0f;
        mPitch = swing * (mHighestPitch - mLowestPitch);
    } else if (mSwingDir == 1) {
        mHeading = wrapAngle(mHeading - timeStep * 0.75f, -3.1415927f, 3.1415927f);
        float swing = -cosf(mHeading) / 3.1415927f;
        mDist = 6.0f;
        mPitch = swing * (mHighestPitch - mLowestPitch);
    }
    orbit(at, timeStep, pad, 0);
}

// 0x800A3254
Vec FollowCamera::approach(float timeStep, float speed, const Vec& from, const Vec& to)
{
    if (!mNoSmoothing) {
        Vec delta = to - from;
        float half = fastSqrt(delta.lengthSquared()) * 0.5f;
        float step = clampElse(half * timeStep * speed, 0.0f, half);
        return from + delta.normalized() * step;
    }
    return to;
}

// 0x800A33F0
void FollowCamera::updateLook(const ThingState& at, float timeStep, PadState* pad)
{
    // NON-MATCHING: ours has an extra `lfs f13, 0x8(r4)`; the original has an extra `lfs f13,
    // 0x8(r4)` near the call to FollowCamera::approach.
    Vec target = at.mPos + Vec(0.0f, 0.0f, -0.5f);
    mLookAt = approach(timeStep, g_cameraSpeed, Vec(mLookAt), Vec(target));
    Vec look = mEye - mLookAt;
    if (0.001f < mShakeStrength) {
        float shakeX = mShakeStrength * sinf((float)mShakePhase);
        float shakeY = mShakeStrength * cosf((float)mShakePhase) * 0.25f;
        float shakeZ = mShakeStrength * cosf((float)mShakePhase) * 0.25f;
        look += Vec(shakeX, shakeY, shakeZ);
        int frames = (int)floorf(timeStep * 60.0f);
        mShakePhase -= frames;
        mShakeStrength *= 0.9f;
    }
    mRotation = rotationFromDirection(-look, 0.0f);
}

// 0x800A36A4
void FollowCamera::updateCamera(float timeStep)
{
    if (!mTarget) {
        return;
    }
    if (!mTarget->mZone) {
        return;
    }
    mEye = mLastPos;
    ThingState state;
    mTarget->getState(&state);
    if (mMode == 0x20) {
        lookAt(state.mPos);
        if (slideAndMove(state.mPos, mEye)) {
            return;
        }
        sweepInTwo(state.mPos, mEye);
        return;
    }
    PadState* pad = getPad(g_playerPad);
    if (0 < mWideViewFrames) {
        mFov = 90.0f;
        g_hud->mLetterboxOn = 1;
        if (--mWideViewFrames < 1) {
            g_hud->mLetterboxOn = 0;
        }
    }
    StackCamera* top = g_sim->cameraStack->top();
    if (top && top != (StackCamera*)this) {
        mMode = -1;
        return;
    }
    if (mMode == -1) {
        goBehind(mTarget->getRotation());
        mMode = 1;
    }
    g_sim->requests->unk0 = 0;
    PlayerReset* reset = g_sim->requests->mResetPoint;
    if (reset) {
        g_sim->requests->mResetPoint = 0;
        goBehind(reset->mRotation);
    }
    if (mTarget->mFlags & 4) {
        lookAt(state.mPos);
        return;
    }
    if (g_cameraAutoReset.getValue() && mResetFrames && --mResetFrames < 1) {
        takeAnglesFrom(state.mPos);
        mTargetHeading = getHeading(mTarget->getRotation());
        mMode |= 0x80;
    }
    bool wide = false;
    if (g_sakaiMode.get() != 0.0f || mMode == 4) {
        wide = true;
    }
    updateFov(timeStep, state, pad);
    pickMode(state, timeStep, pad);
    if (mMode & 0x80) {
        updateTurnBehind(timeStep, state, pad);
    } else {
        switch (mMode) {
        case 2:
            orbit(state, timeStep, pad, 0);
            break;
        case 0x40:
            updateOverShoulder(timeStep, state, pad);
            break;
        case 8:
            updateBehind(timeStep, state, pad);
            break;
        case 0x10:
            circle(timeStep, state, pad);
            break;
        case 4:
            updateSwing(timeStep, state, pad);
            break;
        default:
            followNormal(state, timeStep, pad);
            break;
        }
    }
    if (wide) {
        mTargetFov = 120.0f;
        g_hud->mLetterboxOn = 1;
    } else {
        mTargetFov = 80.0f;
        g_hud->mLetterboxOn = 0;
    }
    float factor = 0.0f;
    if (mTargetFov > mFov) {
        factor = (mFov - 80.0f) / (mTargetFov - 80.0f) * 0.5f;
    } else if (mTargetFov < mFov) {
        factor = (1.0f - (mFov - 120.0f) / (mTargetFov - 120.0f)) * 0.5f;
    }
    Vec normal = mEye + (state.mPos - mEye) * factor;
    mLastPos = mEye;
    mEye = normal;
    if (!slideAndMove(state.mPos, mEye)) {
        sweepInTwo(state.mPos, mEye);
    }
}

// 0x800A3C1C
int FollowCamera::slideToward(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 52 of 186 instructions
    // differ, starting before the call to intersectFraction.
    Vec from = mPosition;
    int i = 0;
    for (;;) {
        SweepHit hit;
        if (!sweepTree((BoxTree*)g_sim->things, this, from, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
            break;
        }
        if (4 < i) {
            return 0;
        }
        Vec point = from + (to - from) * hit.mTime;
        Vec dir = hit.mNormal.normalized();
        float frac = intersectFraction(Vec4(dir, -dotProduct(dir, point)), at, to);
        if (!(0.0f < frac && frac <= 1.0f)) {
            return 0;
        }
        i++;
        from = point;
        to = lerpVec(at, to, frac) + hit.mNormal * 0.01f;
    }
    return 1;
}

// 0x800A3F04
int FollowCamera::slideAndMove(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 60 of 217 instructions
    // differ, starting before the call to intersectFraction.
    Vec from = mPosition;
    int i = 0;
    for (;;) {
        SweepHit hit;
        if (!sweepTree((BoxTree*)g_sim->things, this, from, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
            break;
        }
        if (4 < i) {
            return 0;
        }
        Vec point = from + (to - from) * hit.mTime;
        Vec dir = hit.mNormal.normalized();
        float frac = intersectFraction(Vec4(dir, -dotProduct(dir, point)), at, to);
        if (!(0.0f < frac && frac <= 1.0f)) {
            return 0;
        }
        i++;
        from = point;
        to = lerpVec(at, to, frac) + hit.mNormal * 0.01f;
    }
    Vec atCopy = at;
    moveThing(this, mTarget->mZone, Vec(mTarget->mPosition), atCopy);
    moveThing(this, to);
    mEye = to;
    updateBounds();
    return 1;
}

// 0x800A4268
void FollowCamera::sweepInTwo(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 37 of 155 instructions differ
    // (ours has 1 more), starting before the call to sweepTree.
    SweepHit hit;
    Vec from = mTarget->mPosition;
    Vec mid = at;
    if (sweepTree((BoxTree*)g_sim->things, this, from, mid, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
        mid = from + (mid - from) * hit.mTime;
    }
    if (sweepTree((BoxTree*)g_sim->things, this, mid, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
        to = mid + (to - mid) * hit.mTime;
    }
    moveThing(this, mTarget->mZone, from, mid);
    moveThing(this, to);
    mEye = to;
    updateBounds();
}

float g_sweepRadius = nearHalfWidth(Size2D(1.0f, 0.75f), 80.0f * 0.017453292f * 0.5f);  // the sweeps' radius: the near plane's half width
SettingHandle g_cameraAutoReset("camera/autoReset", 0, 0, 2, 0);

// 0x800A4930
int FollowCamera::getTarget()
{
    return (int)mTarget;
}

// 0x800A4938
int FollowCamera::fn_800704B4()
{
    return 1;
}

// 0x800A4940
int FollowCamera::fn_800704BC()
{
    return 0;
}

// 0x800A4948
int FollowCamera::getMode()
{
    return mMode & ~0x80;
}

// 0x800A4954
int FollowCamera::fn_800A4954()
{
    return 2;
}

// 0x800A495C
Camera* newFollowCamera()
{
    return new FollowCamera;
}

// 0x800A4984
FollowCamera::~FollowCamera()
{
    g_sim->cameraStack->remove((StackCamera*)this);
}

// 0x800A4A00
Vec FollowCamera::getEye()
{
    return mEye - mRotation.getYAxis() * 0.11f;
}

// 0x800A4A9C
void FollowCamera::setTarget(Thing* target)
{
    mTarget = target;
}

// 0x800A4AA4
void FollowCamera::setRotation(const Quat& rot)
{
    ThingState state;
    mTarget->getState(&state);
    placeAt(state.mPos, rot);
}

// 0x800A4B04
void FollowCamera::placeAt(const Vec& at, const Quat& rot)
{
    Quat& rot2 = mRotation;
    rot2.mX = rot.mX;
    rot2.mY = rot.mY;
    rot2.mZ = rot.mZ;
    rot2.mW = rot.mW;
    takeAnglesFrom(at);
}

// 0x800A4B4C
void FollowCamera::resetHeading()
{
    mTargetHeading = getHeading(mTarget->getRotation());
}

// 0x800A4BA0
void FollowCamera::updateFov(float timeStep, const ThingState& at, PadState* pad)
{
    if (mTargetFov != mFov) {
        mFov = (mTargetFov - mFov) * timeStep * 4.0f + mFov;
        mNearHalfWidth = nearHalfWidth(Size2D(1.0f, 0.75f), mFov * 0.017453292f * 0.5f);
    }
}

// 0x800A4C74
void FollowCamera::circle(float timeStep, const ThingState& at, PadState* pad)
{
    mHeading = wrapAngle(timeStep * 4.0f + mHeading, -3.1415927f, 3.1415927f);
    mPitch = 0.0f;
    mDist = 3.0f;
    orbit(at, timeStep, pad, 0);
}

// 0x800A4D44
void FollowCamera::lookAt(const Vec& at)
{
    mRotation = rotationFromDirection(at - mPosition, 0.0f);
    takeAnglesFrom(at);
}

// 0x800A4DE8
int FollowCamera::sweep(const Vec& from, const Vec& to, SweepHit* hit, int arg)
{
    return sweepTree((BoxTree*)g_sim->things, this, from, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, hit);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header). This one
// has two such groups, one before the ground pitch (g_targetGroundPitch) and one after it.
int lbl_803BEAC4 = 0;
int lbl_803BEAC8 = 0;
int lbl_803BEACC = 0;
int lbl_803BEAD4 = 0;
int lbl_803BEAD8 = 0;
int lbl_803BEADC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
