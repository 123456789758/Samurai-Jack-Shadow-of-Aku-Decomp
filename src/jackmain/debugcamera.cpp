#line 2 "c:/ad/jack/src/jackmain/debugcamera.cpp"
// The file name is made up (the original's isn't known).
// A free-flying camera moved with the pad (a debug camera), more or less identical to the one in
// Azurik: Rise of Perathia, Adrenium Games' previous game. Nothing in the release creates it. The
// names are made up; the functions whose purpose is unknown keep their address names.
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
#ifdef DEBUG
bool isDebugMenuOpen();  // not from the original (jackmain/debugmenu.cpp's DEBUG code)
#endif
extern int g_playerPad;

#include "elem/thingset.h"

class DebugCamera : public Camera {
public:
    DebugCamera();
    virtual ~DebugCamera();
    virtual int getTarget();
    virtual void updateCamera(float timeStep);
    virtual int fn_800704B4();
    virtual int fn_800704BC();
    void setFov(float fov);
    void fn_800704A4(int a);
    void leaveStack();  // leaves the camera stack

    /* 0xB8 */ float mStartFov;  // the field of view it starts with
    /* 0xBC */ int unkBC;
    /* 0xC0 */ int mOnStack;  // on the camera stack
};

static inline Vec& addInPlace(Vec& left, const Vec& right)  // a += b
{
    left.mX += right.mX;
    left.mY += right.mY;
    left.mZ += right.mZ;
    return left;
}

// A rotation by a angle about an axis
static inline Quat axisRotation(const Vec& axis, float angle)
{
    Quat result;
    Quat& ref = result;
    float lengthSq = (axis.mY * axis.mY) + (axis.mX * axis.mX) + axis.mZ * axis.mZ;
    if (absValue(lengthSq * angle) < 1.1754944e-38f) {
        ref.set(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float half = angle * 0.5f;
        float sine = sinf(half);
        sine *= fastRsqrt(lengthSq);
        ref.set(axis * sine, cosf(half));
    }
    return result;
}

static inline void signedSquare(float& value)  // squares it, keeping the sign
{
    if (value < 0.0f) {
        value = -value * value;
    } else {
        value = value * value;
    }
}

// Whether a button went down this frame
static inline int pressedButton(PadState* pad, int i)
{
    int down = 0.0f < pad->mButtons[i];
    if (down && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

// 0x8006F964
void DebugCamera::updateCamera(float timeStep)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 560 instructions differ
    // (ours has 4 more), starting before the call to getPad.
#ifdef DEBUG
    // Not from the original: the debug menu (made up, jackmain/debugmenu.cpp) reads the same
    // pad, so the camera keeps still while it is open (tools/debug_camera.s's camera_guard)
    if (isDebugMenuOpen()) {
        return;
    }
#endif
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
    signedSquare(move.mX);
    signedSquare(move.mY);
    signedSquare(move.mZ);
    signedSquare(turn.mX);
    signedSquare(turn.mY);
    signedSquare(turn.mZ);
    if (pad->isDown(PAD_R)) {
        move *= 8.0f;
    }
    if (pressedButton(pad, 0)) {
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
    float speed = 16.0f * timeStep;
    move *= speed;
    if (move.lengthSquared() != 0.0f) {
        addInPlace(mEye, mRotation.getXAxis() * move.mX);
        addInPlace(mEye, mRotation.getYAxis() * move.mY);
        addInPlace(mEye, mRotation.getZAxis() * move.mZ);
        moveThing(this, mEye);
        updateBounds();
    }
    float turnStep = timeStep * 120.0f * 0.017453292f;
    turn *= turnStep;
    if (0.0f != turn.lengthSquared()) {
        mRotation = axisRotation(mRotation.getXAxis(), turn.mX) * mRotation;
        mRotation = axisRotation(mRotation.getYAxis(), turn.mY) * mRotation;
        mRotation = axisRotation(Vec(0.0f, 0.0f, 1.0f), turn.mZ) * mRotation;
    }
    float zoomStep = zoom * (timeStep * 45.0f);
    if (zoomStep != 0.0f) {
        zoomStep = mFov + zoomStep;
        float scale = 1.0f;
        if (1.0f < zoomStep && (scale = 179.0f, zoomStep < 179.0f)) {
            scale = zoomStep;
        }
        mFov = scale;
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
    queueDelete();
}

#include "elem/unk_static88.h"
