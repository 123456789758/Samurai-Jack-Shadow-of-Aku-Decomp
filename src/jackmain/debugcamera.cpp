#line 2 "c:/ad/jack/src/jackmain/debugcamera.cpp"
// The file name is made up (the original's isn't known).
// A free-flying camera moved with the pad (a debug camera), more or less identical to the one in
// Azurik: Rise of Perathia, Adrenium Games' previous game. Nothing in the release creates it. The
// names are made up, and the unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/pad.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/angles.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/thing.h"
#include "game/camera.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

void moveThing(Thing* o, const Vec& to);  // moves it
extern int g_playerPad;

#include "elem/thingset.h"

class DebugCamera : public Camera {
public:
    DebugCamera();
    virtual ~DebugCamera();
    virtual int getTarget();
    virtual void fn_8006F964(float dt);
    virtual int fn_800704B4();
    virtual int fn_800704BC();
    void setFov(float fov);
    void fn_800704A4(int a);
    void leaveStack();  // leaves the camera stack

    /* 0xB8 */ float mStartFov;  // the field of view it starts with
    /* 0xBC */ int unkBC;
    /* 0xC0 */ int mOnStack;  // on the camera stack
};

static inline Vec& fn_8006F964_inline3(Vec& a, const Vec& b)  // a += b
{
    a.mX += b.mX;
    a.mY += b.mY;
    a.mZ += b.mZ;
    return a;
}

// A rotation by a angle about an axis
static inline Quat fn_8006F964_inline(const Vec& axis, float a)
{
    Quat q;
    Quat& r = q;
    float l = (axis.mY * axis.mY) + (axis.mX * axis.mX) + axis.mZ * axis.mZ;
    if (absValue(l * a) < 1.1754944e-38f) {
        r.set(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float h = a * 0.5f;
        float s = sinf(h);
        s *= fastRsqrt(l);
        r.set(axis * s, cosf(h));
    }
    return q;
}

static inline void fn_8006F964_inline2(float& v)  // squares it, keeping the sign
{
    if (v < 0.0f) {
        v = -v * v;
    } else {
        v = v * v;
    }
}

// Whether a button went down this frame
static inline int fn_8006F964_inline4(PadState* pad, int i)
{
    int down = 0.0f < pad->mButtons[i];
    if (down && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

void DebugCamera::fn_8006F964(float dt)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 560 instructions differ
    // (ours has 4 more), starting before the call to getPad.
    Vec move;
    PadState* pad = getPad(g_playerPad);
    move.mX = pad->mAxes[PAD_CONTROL_STICK].mX;
    bool shift = pad->mButtons[PAD_L] > 0.0f;
    if (shift) {
        move.mY = 0.0f;
        move.mZ = pad->mAxes[PAD_CONTROL_STICK].mY;
        move.mZ += pad->mAxes[PAD_DPAD].mY;
    } else {
        move.mY = pad->mAxes[PAD_CONTROL_STICK].mY;
        move.mZ = pad->mAxes[PAD_DPAD].mY;
    }
    Vec turn(-pad->mAxes[PAD_C_STICK].mY, 0.0f, -pad->mAxes[PAD_C_STICK].mX);
    float zoom = -pad->mAxes[PAD_DPAD].mX;
    fn_8006F964_inline2(move.mX);
    fn_8006F964_inline2(move.mY);
    fn_8006F964_inline2(move.mZ);
    fn_8006F964_inline2(turn.mX);
    fn_8006F964_inline2(turn.mY);
    fn_8006F964_inline2(turn.mZ);
    if (pad->isDown(PAD_R)) {
        move *= 8.0f;
    }
    if (fn_8006F964_inline4(pad, 0)) {
        unkBC ^= 1;
    }
    bool reset = false;
    if (pad->isDown(PAD_B)) {
        reset = !pad->mLocked[PAD_B];
    }
    if (reset) {
        mFov = mStartFov;
        mRotation = rotationFromAngles(getHeading(mRotation), getPitch(mRotation), 0.0f);
    }
    float s = 16.0f * dt;
    move *= s;
    if (move.lengthSquared() != 0.0f) {
        fn_8006F964_inline3(mEye, mRotation.getXAxis() * move.mX);
        fn_8006F964_inline3(mEye, mRotation.getYAxis() * move.mY);
        fn_8006F964_inline3(mEye, mRotation.getZAxis() * move.mZ);
        moveThing(this, mEye);
        fn_800F54D0();
    }
    float k = dt * 120.0f * 0.017453292f;
    turn *= k;
    if (0.0f != turn.lengthSquared()) {
        mRotation = fn_8006F964_inline(mRotation.getXAxis(), turn.mX) * mRotation;
        mRotation = fn_8006F964_inline(mRotation.getYAxis(), turn.mY) * mRotation;
        mRotation = fn_8006F964_inline(Vec(0.0f, 0.0f, 1.0f), turn.mZ) * mRotation;
    }
    float f = zoom * (dt * 45.0f);
    if (f != 0.0f) {
        f = mFov + f;
        float c = 1.0f;
        if (1.0f < f && (c = 179.0f, f < 179.0f)) {
            c = f;
        }
        mFov = c;
    }
}

// 0x80070498
void DebugCamera::setFov(float fov)
{
    mStartFov = fov;
    mFov = fov;
}

// 0x800704A4
void DebugCamera::fn_800704A4(int arg)
{
    unkBC = arg;
}

// 0x800704AC
int DebugCamera::getTarget()
{
    return 0;
}

// 0x800704B4
int DebugCamera::fn_800704B4()
{
    return 0;
}

// 0x800704BC
int DebugCamera::fn_800704BC()
{
    return unkBC;
}

// 0x800704C4
DebugCamera::DebugCamera()
{
    unkBC = 0;
    g_sim->cameraStack->push((StackCamera*)this);
    mOnStack = 1;
    mStartFov = mFov;
    g_sim->thingsToDelete->addThing(this);
}

// 0x8007054C
DebugCamera::~DebugCamera()
{
    if (mOnStack) {
        g_sim->cameraStack->remove((StackCamera*)this);
    }
    g_sim->thingsToDelete->removeThing(this);
}

// 0x800705E4
void DebugCamera::leaveStack()
{
    g_sim->cameraStack->remove((StackCamera*)this);
    mOnStack = 0;
    fn_80149D58();
}

#include "elem/unk_static88.h"
