#line 2 "c:/ad/jack/src/jackmain/followcamera.cpp"
// The file name is made up (the original's isn't known).
// The follow camera: stays behind and above its target, turned with the right stick, kept out of
// walls by sweeps, with modes for a boss (looking at it), an orbit, a swing, a fixed side view and
// a reset behind the target ("camera/autoReset"). The names are made up, and the unmatched
// functions keep their address names.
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

// A sim object's state (elem/thing.cpp)
struct ThingState {
    /* 0x00 */ Vec mPos;
    /* 0x0C */ Quat mRot;
    /* 0x1C */ int mCameraTurnable;  // nonzero: the camera may be turned
    /* 0x20 */ int unk20;
};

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
    virtual Vec fn_800F59E4();
    virtual void fn_800F5A34(const Quat& rot);
    virtual void fn_8006F964(float dt);
    virtual int fn_800704B4();
    virtual int fn_800704BC();
    virtual int fn_800A4954();
    virtual void setTarget(Thing* target);
    virtual void pickMode(const ThingState& at, float dt, PadState* pad);
    virtual void followNormal(const ThingState& at, float dt, PadState* pad);  // normal (or a boss)
    virtual void fn_800A0D10(float dt, const ThingState& at, PadState* pad);  // over the shoulder
    virtual void circle(float dt, const ThingState& at, PadState* pad);  // circles
    virtual void fn_800A30D4(float dt, const ThingState& at, PadState* pad);  // swings
    virtual void fn_800A1234(float dt, const ThingState& at, PadState* pad);  // turns behind it
    virtual void orbit(const ThingState& at, float dt, PadState* pad, int keep);
    virtual void fn_800A267C(const ThingState& at, float dt, PadState* pad);  // follows
    virtual void fn_800A1C2C(float dt, const ThingState& at, PadState* pad);  // behind it
    virtual void updateFov(float dt, const ThingState& at, PadState* pad);  // field of view
    virtual void fn_800A33F0(const ThingState& at, float dt, PadState* pad);  // where it looks
    virtual void goBehind(const Quat& rot);

    void fn_800A0810(const Vec& at);  // takes its angles from where it is
    Vec fn_800A3254(float dt, float speed, const Vec& from, const Vec& to);
    int fn_800A3C1C(const Vec& at, Vec& to);
    int fn_800A3F04(const Vec& at, Vec& to);
    void fn_800A4268(const Vec& at, Vec& to);
    int getMode();
    void placeAt(const Vec& at, const Quat& rot);
    void resetHeading();
    void fn_800A4D44(const Vec& at);  // looks at it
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

static inline float fn_800A0344_inline(float a, float lo, float hi)  // wraps an angle
{
    float r = fmodf(a - lo, hi - lo);
    if (0.0f > r) {
        r += hi - lo;
    }
    return r + lo;
}

static inline float fn_800A0344_inline3(float x, float lo, float hi)  // clamps (the bound set in an else)
{
    float c;
    if (x > lo) {
        if (x < hi) {
            c = x;
        } else {
            c = hi;
        }
    } else {
        c = lo;
    }
    return c;
}

static inline float fn_800A0344_inline2(float x, float lo, float hi)  // clamps
{
    float c;
    if (x > lo) {
        if (x < hi) {
            c = x;
        } else {
            c = hi;
        }
    } else {
        c = lo;
    }
    return c;
}

static inline Vec fn_800A0344_inline5() { return Vec(0.0f, 0.0f, -1.0f); }  // down

static inline Vec fn_800A0344_inline6() { return Vec(0.0f, 0.0f, 1.0f); }  // up

static inline Vec fn_800A0344_inline7(const Vec& a, const Vec& b, float t)  // from a to b
{
    return a + (b - a) * t;
}

static inline Vec fn_800A0344_inline9(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

static inline Vec fn_800A0344_inline4(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, b.mX * a.mZ - a.mX * b.mZ,
               a.mX * b.mY - a.mY * b.mX);
}

static inline void fn_800A0344_inline10(PadAxis& p, float len)  // scales it to that length
{
    float l = p.mX * p.mX + p.mY * p.mY;
    if (l != 0.0f) {
        p *= fastRsqrt(l) * len;
    }
}

Vec fn_800A0344(const Vec& v)
{
    // NON-MATCHING: 30 of 80 instructions differ.
    float x = v.mX;
    float y = v.mY;
    float z = v.mZ;
    float h = x * x + y * y;
    float zz = z * z;
    float l = h + zz;
    if (36.0f < l) {
        if (zz >= 36.0f) {
            return Vec(0.0f, 0.0f, z);
        }
        float s = fastSqrt((36.0f - zz) / h);
        return Vec(x * s, y * s, z);
    }
    if (l < 16.0f) {
        PadAxis p;
        p.set(x, y);
        fn_800A0344_inline10(p, 4.0f);
        return Vec(p.mX, p.mY, v.mZ);
    }
    return v;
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
    mNearHalfWidth = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), mFov * 0.017453292f * 0.5f);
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
        ThingState st;
        mTarget->getState(&st);
        Vec back = -directionFromAngles(getHeading(rot), -0.21162117f) * 6.0f;
        mEye = st.mPos + back;
        mLookAt = st.mPos;
        mShakeStrength = 0.0f;
        fn_800A0810(st.mPos);
        mMode = 1;
    }
}

void FollowCamera::fn_800A0810(const Vec& at)
{
    // NON-MATCHING: 26 of 135 instructions differ, starting before the call to getPitch.
    Vec d = mEye - at;
    float l = d.lengthSquared();
    if (fastSqrt(l) < 6.0f && l != 0.0f) {
        d *= fastRsqrt(l) * 6.0f;
    }
    mEye = at + d;
    mDist = fastSqrt(d.lengthSquared());
    mPitch = getPitch(-d);
    mHeading = fn_800A0344_inline(getHeading(-d), -3.1415927f, 3.1415927f);
}

// 0x800A0A2C
void FollowCamera::handleMessage(const void* entry)
{
    const int* out = (const int*)entry;
    const float* values = (const float*)entry;
    ThingState st;
    mTarget->getState(&st);
    switch (out[0]) {
    case 0x17:  // shake
        if (!mShakePhase) {
            mShakeStrength = 0.0f;
        }
        mShakePhase = out[2];
        mShakeStrength = fn_800A0344_inline3(mShakeStrength + values[3], 0.0f, 1.0f);
        break;
    case 0x18:  // turn behind the target
        fn_800A0810(st.mPos);
        mTargetHeading = getHeading(mTarget->getRotation());
        mMode |= 0x80;
        break;
    case 0x19:  // go here
        mEye = *(const Vec*)&out[2];
        mRotation = *(const Quat*)&out[5];
        break;
    case 0x1B:  // pitch limits
        if (!out[4]) {
            mHighestPitch = values[3];
            mLowestPitch = values[2];
        } else {
            mHighestPitch = 0.3926991f;
            mLowestPitch = -0.7853982f;
        }
        break;
    case 0x1C:  // heading limit
        if (!out[3]) {
            mMaxHeadingOffset = values[2];
        } else {
            mMaxHeadingOffset = 3.1415927f;
        }
        break;
    case 0x1A:  // a mode
        if (out[2] == 0) {
            mHeading = 0.0f;
            mDist = 6.0f;
            mPitch = -0.21162117f;
            mMode = 1;
            goBehind(mTarget->getRotation());
        } else if (out[2] == 1) {
            mMode = 0x20;
        } else if (out[2] == 2) {
            fn_800A0810(st.mPos);
            mMode = 0x10;
        } else if (out[2] == 3) {
            fn_800A0810(st.mPos);
            mMode = 4;
            mSwingDir = randomInt(2) & 1;
        } else if (out[2] == 4) {
            fn_800A0810(st.mPos);
            mMode = 0x40;
        }
        break;
    }
}

void FollowCamera::fn_800A0D10(float dt, const ThingState& at, PadState* pad)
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
        JointState* b = model->fn_800F4AFC("spine1");
        mDist = 2.5f;
        Vec x = -Quat(b->mLocal).getXAxis();
        Vec d1 = directionFromAngles(heading, getPitch(x));
        Vec d2 = directionFromAngles(heading, getPitch(x));
        Vec off = side * 1.5f;
        off += -d2 * mDist;
        SweepHit hit;
        float dist = mDist;
        if (sweep(at.mPos, at.mPos + off, &hit, 1)) {
            dist = fastSqrt((hit.mPoint - at.mPos).lengthSquared());
        }
        mEye = fn_800A3254(dt, 24.0f, Vec(mEye), at.mPos + off.normalized() * dist);
        Vec look = at.mPos + (d1 * 50.0f);
        mLookAt = fn_800A3254(dt, 24.0f, Vec(mLookAt), Vec(look));
        Vec v = mEye - mLookAt;
        mRotation = rotationFromDirection(-v, 0.0f);
    }
}

void FollowCamera::fn_800A1234(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 99 of 246 instructions differ,
    // starting before the call to getHeading.
    const PadAxis& s = pad->mAxes[PAD_C_STICK];
    if (fastSqrt(s.mX * s.mX + s.mY * s.mY) != 0.0f) {
        unk120 = 1.0f;
        mMode &= ~0x80;
    } else {
        float diff = fn_800A0344_inline(mTargetHeading - getHeading(mRotation), -3.1415927f, 3.1415927f);
        mDist = 6.0f;
        float pitch = -0.21162117f;
        Vec t = at.mPos;
        Vec p = mEye;
        Vec d = p - t;
        SweepHit hit;
        Vec down = mTarget->mPosition + fn_800A0344_inline5();
        if (sweep(mTarget->mPosition, down, &hit, 0) && !hit.isSteep()) {
            Vec a = fn_800A0344_inline4(hit.mNormal, fn_800A0344_inline6());
            Vec b = fn_800A0344_inline4(hit.mNormal, a);
            float slope;
            if (b.lengthSquared() != 0.0f) {
                slope = getPitch(b) * -fn_vecops_inline(d, hit.mNormal);
            } else {
                slope = 0.0f;
            }
            pitch = fn_800A0344_inline2(slope, -1.5707964f, 1.5707964f);
        }
        mPitch = fn_800A0344_inline(pitch + -0.21162117f, -3.1415927f, 3.1415927f);
        if (fabsf(diff) < 0.017453292f) {
            mTargetFov = 80.0f;
            mHeading = mTargetHeading;
            unk120 = 1.0f;
            mMode &= ~0x80;
        } else {
            mHeading += fn_800A0344_inline(mTargetHeading - mHeading, -3.1415927f, 3.1415927f) / (unk120 * 4.0f);
        }
        orbit(at, dt, pad, 0);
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
void FollowCamera::pickMode(const ThingState& at, float dt, PadState* pad)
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
        if (((Critter*)mTarget->asCritter())->fn_8006B860()) {
            fn_800A0810(at.mPos);
            mTargetHeading = getHeading(mTarget->getRotation());
            mMode = 0x88;
            return;
        }
    }
    if (!busy && mMode == 8) {
        if (!pad->isDown(PAD_L) || !((Critter*)mTarget->asCritter())->fn_8006B860()) {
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
    if (at.mCameraTurnable) {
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
            mHeading = fn_800A0344_inline(getHeading(-delta), -3.1415927f, 3.1415927f);
            mMode = 2;
        } else {
            mHeading = fn_800A0344_inline(pad->mAxes[PAD_C_STICK].mX * 1.7453293f * dt + mHeading, -3.1415927f, 3.1415927f);
            float rel = fn_800A0344_inline(mHeading - getHeading(mTarget->getRotation()), -3.1415927f,
                                           3.1415927f);
            float valueA = fabsf(rel);
            if (valueA > mMaxHeadingOffset) {
                mHeading = fn_800A0344_inline(rel / valueA * mMaxHeadingOffset + getHeading(mTarget->getRotation()),
                                           -3.1415927f, 3.1415927f);
            }
            float progress = fn_800A0344_inline(-pad->mAxes[PAD_C_STICK].mY * 1.7453293f * dt + mPitch, -3.1415927f, 3.1415927f);
            mPitch = fn_800A0344_inline2(progress, mLowestPitch, mHighestPitch);
            mDist = 6.0f;
        }
    }
}

void FollowCamera::fn_800A1C2C(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 139 of 327 instructions differ
    // (ours has 2 fewer), starting before the call to FollowCamera::sweep.
    Vec a = at.mPos;
    Vec p = mEye;
    Vec d = p - a;
    float pitch = -0.21162117f;
    SweepHit hit;
    Vec down = mTarget->mPosition + fn_800A0344_inline5();
    if (sweep(mTarget->mPosition, down, &hit, 0) && !hit.isSteep()) {
        Vec c1 = fn_800A0344_inline4(hit.mNormal, fn_800A0344_inline6());
        Vec c2 = fn_800A0344_inline4(hit.mNormal, c1);
        float slope;
        if (c2.lengthSquared() != 0.0f) {
            slope = getPitch(c2) * -fn_vecops_inline(d, hit.mNormal);
        } else {
            slope = 0.0f;
        }
        pitch = fn_800A0344_inline2(slope, -1.5707964f, 1.5707964f);
    }
    mPitch = fn_800A0344_inline(pitch + -0.21162117f, -3.1415927f, 3.1415927f);
    Vec off = -directionFromAngles(getHeading(mTarget->getRotation()), mPitch) * mDist;
    float dist = mDist;
    SweepHit hit2;
    if (sweep(a, a + off, &hit2, 1)) {
        dist = fastSqrt((hit2.mPoint - at.mPos).lengthSquared()) - 0.11f;
    }
    mEye = fn_800A3254(dt, 16.0f, Vec(mEye), at.mPos + off.normalized() * dist);
    fn_800A33F0(at, dt, pad);
}

// 0x800A2148
void FollowCamera::orbit(const ThingState& at, float dt, PadState* pad, int keep)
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
    mEye = fn_800A3254(dt, g_cameraSpeed, Vec(mEye), at.mPos + offset);
    fn_800A33F0(at, dt, pad);
}

// 0x800A24EC
void FollowCamera::followNormal(const ThingState& at, float dt, PadState* pad)
{
    Critter* boss = g_reticle->mTarget.get();  // the locked-on target
    if (!boss || !boss->mSpecies->mCameraLOSFade) {
        fn_800A267C(at, dt, pad);
        g_notLookingAtBoss = 1;
    } else {
        if (g_notLookingAtBoss) {
            fn_800A0810(at.mPos);
            g_notLookingAtBoss = 0;
        }
        Vec delta = Vec(g_reticle->mPosition) - mTarget->getCenter();
        mHeading = getHeading(delta);
        mPitch = fn_800A0344_inline2(getPitch(delta), mLowestPitch, 0.0f);
        orbit(at, dt, pad, 0);
    }
}

float g_targetGroundPitch = -0.21162117f;  // the ground's pitch under the target

void FollowCamera::fn_800A267C(const ThingState& at, float dt, PadState* pad)
{
    // NON-MATCHING: 243 of 662 instructions differ, starting before the call to
    // FollowCamera::sweep.
    static Vec last(0.0f, 0.0f, 0.0f);
    Vec a;
    a = at.mPos;
    Vec p;
    p = mEye;
    Vec d = p - a;
    float l = d.lengthSquared();
    if (36.0f < l && l != 0.0f) {
        d *= fastRsqrt(l) * 6.0f;
    }
    l = d.lengthSquared();
    if (l < 16.0f && l != 0.0f) {
        d *= fastRsqrt(l) * 4.0f;
    }
    SweepHit hit;
    float target = g_targetGroundPitch;
    Vec down = mTarget->mPosition + fn_800A0344_inline5();
    if (sweep(mTarget->mPosition, down, &hit, 0)) {
        if (!hit.isSteep()) {
            Vec c1 = fn_800A0344_inline4(hit.mNormal, fn_800A0344_inline6());
            Vec c2 = fn_800A0344_inline4(hit.mNormal, c1);
            float slope;
            if (c2.lengthSquared() != 0.0f) {
                slope = getPitch(c2) * -fn_vecops_inline(d, hit.mNormal);
            } else {
                slope = 0.0f;
            }
            target = fn_800A0344_inline2(slope, -1.5707964f, 1.5707964f);
        }
        float diff = fn_800A0344_inline(target - g_targetGroundPitch, -3.1415927f, 3.1415927f);
        g_targetGroundPitch = fn_800A0344_inline(diff * dt + g_targetGroundPitch, -3.1415927f, 3.1415927f);
        if (fabsf(target + -0.21162117f - mPitch) < 0.17453292f) {
            g_targetGroundPitch = mPitch - -0.21162117f;
        }
    }
    mPitch = fn_800A0344_inline((g_targetGroundPitch + -0.21162117f - mPitch) * dt * 8.0f + mPitch, -3.1415927f,
                               3.1415927f);
    if (mPitch < -(g_targetGroundPitch + -0.21162117f)) {
        mPitch = -(g_targetGroundPitch + -0.21162117f);
    }
    if (mPitch > (g_targetGroundPitch + -0.21162117f)) {
        mPitch = g_targetGroundPitch + -0.21162117f;
    }
    float len = fastSqrt(d.lengthSquared());
    Vec off = -directionFromAngles(0.0f, mPitch) * len;
    d.mZ = off.mZ;
    Quat q = rotationFromAngles(mHeadingOffset, 0.0f, 0.0f);
    d = fn_800A0344_inline9(q, d);
    fn_vecops_inline2(d, len);
    SweepHit hit2;
    if (sweep(a, a + d, &hit2, 1)) {
        Vec ah = a - hit2.mPoint;
        Vec ap = a - mEye;
        const PadAxis& s = pad->mAxes[PAD_C_STICK];
        if (s.mX * s.mX + s.mY * s.mY == 0.0f && ah.lengthSquared() < ap.lengthSquared()) {
            Vec from = a + d;
            if (sweep(from, a, &hit2, 1)) {
                if (hit2.isSteep()) {
                Vec toLast = last - at.mPos;
                float hdiff = fn_800A0344_inline(getHeading(toLast) - getHeading(d), -3.1415927f,
                                                 3.1415927f);
                mHeadingOffset = fn_800A0344_inline(hdiff * dt + mHeadingOffset, -3.1415927f, 3.1415927f);
            }
            } else {
                float hd = fastSqrt((hit2.mPoint - at.mPos).lengthSquared());
                fn_vecops_inline2(d, hd - 0.11f);
            }
        } else {
            float hd = fastSqrt((hit2.mPoint - at.mPos).lengthSquared());
            fn_vecops_inline2(d, hd - 0.11f);
        }
    } else {
        last = at.mPos;
    }
    Vec to = d + at.mPos;
    mEye = fn_800A3254(dt, g_cameraSpeed, Vec(mEye), to);
    fn_800A33F0(at, dt, pad);
    mHeadingOffset *= 0.95f;
    unkD8 *= 0.95f;
}

void FollowCamera::fn_800A30D4(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: 10 of 97 instructions differ (ours has 1 more), starting before the call to
    // fmodf.
    if (g_pauseChoice == 3) {
        mMode = 1;
    }
    if (mSwingDir == 0) {
        mHeading = fn_800A0344_inline(dt * 0.75f + mHeading, -3.1415927f, 3.1415927f);
        float s = cosf(mHeading) / 3.1415927f;
        mDist = 6.0f;
        mPitch = s * (mHighestPitch - mLowestPitch);
    } else if (mSwingDir == 1) {
        mHeading = fn_800A0344_inline(mHeading - dt * 0.75f, -3.1415927f, 3.1415927f);
        float s = -cosf(mHeading) / 3.1415927f;
        mDist = 6.0f;
        mPitch = s * (mHighestPitch - mLowestPitch);
    }
    orbit(at, dt, pad, 0);
}

// 0x800A3254
Vec FollowCamera::fn_800A3254(float dt, float speed, const Vec& from, const Vec& to)
{
    if (!mNoSmoothing) {
        Vec delta = to - from;
        float half = fastSqrt(delta.lengthSquared()) * 0.5f;
        float step = fn_800A0344_inline3(half * dt * speed, 0.0f, half);
        return from + delta.normalized() * step;
    }
    return to;
}

void FollowCamera::fn_800A33F0(const ThingState& at, float dt, PadState* pad)
{
    // NON-MATCHING: ours has an extra `lfs f13, 0x8(r4)`; the original has an extra `lfs f13,
    // 0x8(r4)` near the call to FollowCamera::fn_800A3254.
    Vec t = at.mPos + Vec(0.0f, 0.0f, -0.5f);
    mLookAt = fn_800A3254(dt, g_cameraSpeed, Vec(mLookAt), Vec(t));
    Vec look = mEye - mLookAt;
    if (0.001f < mShakeStrength) {
        float a = mShakeStrength * sinf((float)mShakePhase);
        float b = mShakeStrength * cosf((float)mShakePhase) * 0.25f;
        float c = mShakeStrength * cosf((float)mShakePhase) * 0.25f;
        look += Vec(a, b, c);
        int n = (int)floorf(dt * 60.0f);
        mShakePhase -= n;
        mShakeStrength *= 0.9f;
    }
    mRotation = rotationFromDirection(-look, 0.0f);
}

// 0x800A36A4
void FollowCamera::fn_8006F964(float dt)
{
    if (!mTarget) {
        return;
    }
    if (!mTarget->mZone) {
        return;
    }
    mEye = mLastPos;
    ThingState st;
    mTarget->getState(&st);
    if (mMode == 0x20) {
        fn_800A4D44(st.mPos);
        if (fn_800A3F04(st.mPos, mEye)) {
            return;
        }
        fn_800A4268(st.mPos, mEye);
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
    int result = g_sim->requests->unkC;
    if (result) {
        g_sim->requests->unkC = 0;
        goBehind(*(const Quat*)(result + 0xC));
    }
    if (mTarget->mFlags & 4) {
        fn_800A4D44(st.mPos);
        return;
    }
    if (g_cameraAutoReset.getValue() && mResetFrames && --mResetFrames < 1) {
        fn_800A0810(st.mPos);
        mTargetHeading = getHeading(mTarget->getRotation());
        mMode |= 0x80;
    }
    bool wide = false;
    if (g_sakaiMode.get() != 0.0f || mMode == 4) {
        wide = true;
    }
    updateFov(dt, st, pad);
    pickMode(st, dt, pad);
    if (mMode & 0x80) {
        fn_800A1234(dt, st, pad);
    } else {
        switch (mMode) {
        case 2:
            orbit(st, dt, pad, 0);
            break;
        case 0x40:
            fn_800A0D10(dt, st, pad);
            break;
        case 8:
            fn_800A1C2C(dt, st, pad);
            break;
        case 0x10:
            circle(dt, st, pad);
            break;
        case 4:
            fn_800A30D4(dt, st, pad);
            break;
        default:
            followNormal(st, dt, pad);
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
    Vec normal = mEye + (st.mPos - mEye) * factor;
    mLastPos = mEye;
    mEye = normal;
    if (!fn_800A3F04(st.mPos, mEye)) {
        fn_800A4268(st.mPos, mEye);
    }
}

int FollowCamera::fn_800A3C1C(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 52 of 186 instructions
    // differ, starting before the call to intersectFraction.
    Vec from = mPosition;
    int i = 0;
    for (;;) {
        SweepHit hit;
        if (!fn_80149624((BoxTree*)g_sim->things, this, from, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
            break;
        }
        if (4 < i) {
            return 0;
        }
        Vec p = from + (to - from) * hit.mTime;
        Vec n = hit.mNormal.normalized();
        float t = intersectFraction(Vec4(n, -fn_vecops_inline(n, p)), at, to);
        if (!(0.0f < t && t <= 1.0f)) {
            return 0;
        }
        i++;
        from = p;
        to = fn_800A0344_inline7(at, to, t) + hit.mNormal * 0.01f;
    }
    return 1;
}

int FollowCamera::fn_800A3F04(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 60 of 217 instructions
    // differ, starting before the call to intersectFraction.
    Vec from = mPosition;
    int i = 0;
    for (;;) {
        SweepHit hit;
        if (!fn_80149624((BoxTree*)g_sim->things, this, from, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
            break;
        }
        if (4 < i) {
            return 0;
        }
        Vec p = from + (to - from) * hit.mTime;
        Vec n = hit.mNormal.normalized();
        float t = intersectFraction(Vec4(n, -fn_vecops_inline(n, p)), at, to);
        if (!(0.0f < t && t <= 1.0f)) {
            return 0;
        }
        i++;
        from = p;
        to = fn_800A0344_inline7(at, to, t) + hit.mNormal * 0.01f;
    }
    Vec a = at;
    moveThing(this, mTarget->mZone, Vec(mTarget->mPosition), a);
    moveThing(this, to);
    mEye = to;
    fn_800F54D0();
    return 1;
}

void FollowCamera::fn_800A4268(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 37 of 155 instructions differ
    // (ours has 1 more), starting before the call to fn_80149624.
    SweepHit hit;
    Vec from = mTarget->mPosition;
    Vec mid = at;
    if (fn_80149624((BoxTree*)g_sim->things, this, from, mid, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
        mid = from + (mid - from) * hit.mTime;
    }
    if (fn_80149624((BoxTree*)g_sim->things, this, mid, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, &hit)) {
        to = mid + (to - mid) * hit.mTime;
    }
    moveThing(this, mTarget->mZone, from, mid);
    moveThing(this, to);
    mEye = to;
    fn_800F54D0();
}

float g_sweepRadius = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), 80.0f * 0.017453292f * 0.5f);  // the sweeps' radius: the near plane's half width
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
Vec FollowCamera::fn_800F59E4()
{
    return mEye - mRotation.getYAxis() * 0.11f;
}

// 0x800A4A9C
void FollowCamera::setTarget(Thing* target)
{
    mTarget = target;
}

// 0x800A4AA4
void FollowCamera::fn_800F5A34(const Quat& rot)
{
    ThingState st;
    mTarget->getState(&st);
    placeAt(st.mPos, rot);
}

// 0x800A4B04
void FollowCamera::placeAt(const Vec& at, const Quat& rot)
{
    Quat& rot2 = mRotation;
    rot2.mX = rot.mX;
    rot2.mY = rot.mY;
    rot2.mZ = rot.mZ;
    rot2.mW = rot.mW;
    fn_800A0810(at);
}

// 0x800A4B4C
void FollowCamera::resetHeading()
{
    mTargetHeading = getHeading(mTarget->getRotation());
}

// 0x800A4BA0
void FollowCamera::updateFov(float dt, const ThingState& at, PadState* pad)
{
    if (mTargetFov != mFov) {
        mFov = (mTargetFov - mFov) * dt * 4.0f + mFov;
        mNearHalfWidth = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), mFov * 0.017453292f * 0.5f);
    }
}

// 0x800A4C74
void FollowCamera::circle(float dt, const ThingState& at, PadState* pad)
{
    mHeading = fn_800A0344_inline(dt * 4.0f + mHeading, -3.1415927f, 3.1415927f);
    mPitch = 0.0f;
    mDist = 3.0f;
    orbit(at, dt, pad, 0);
}

void FollowCamera::fn_800A4D44(const Vec& at)
{
    mRotation = rotationFromDirection(at - mPosition, 0.0f);
    fn_800A0810(at);
}

// 0x800A4DE8
int FollowCamera::sweep(const Vec& from, const Vec& to, SweepHit* hit, int arg)
{
    return fn_80149624((BoxTree*)g_sim->things, this, from, to, 0.0f, g_sweepRadius, g_sweepRadius, 0x140, hit);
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
