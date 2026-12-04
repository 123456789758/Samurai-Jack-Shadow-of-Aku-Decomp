#line 2 "c:/ad/jack/src/jackmain/unk_8006F964.cpp"
// A free-flying camera moved with the pad (a debug camera). All names are placeholders (see
// CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/unk_801960B8.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_80149CAC.h"
#include "game/unk_800F5AE0.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

void moveThing(Thing* o, const Vec& to);  // moves it
extern int lbl_803BFF44;  // the player's pad

#include "elem/unk_8014AA04.h"

class Class_800704C4 : public Class_800F5AE0 {
public:
    Class_800704C4();
    virtual ~Class_800704C4();
    virtual int getTarget();
    virtual void fn_8006F964(float dt);
    virtual int fn_800704B4();
    virtual int fn_800704BC();
    void fn_80070498(float fov);
    void fn_800704A4(int a);
    void fn_800705E4();  // leaves the camera stack

    float unkB8;  // the field of view it starts with
    int unkBC;
    int unkC0;  // on the camera stack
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

void Class_800704C4::fn_8006F964(float dt)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 560 instructions differ
    // (ours has 4 more), starting before the call to getPad.
    Vec move;
    PadState* pad = getPad(lbl_803BFF44);
    move.mX = pad->mAxes[0].mX;
    bool shift = pad->mButtons[5] > 0.0f;
    if (shift) {
        move.mY = 0.0f;
        move.mZ = pad->mAxes[0].mY;
        move.mZ += pad->mAxes[2].mY;
    } else {
        move.mY = pad->mAxes[0].mY;
        move.mZ = pad->mAxes[2].mY;
    }
    Vec turn(-pad->mAxes[1].mY, 0.0f, -pad->mAxes[1].mX);
    float zoom = -pad->mAxes[2].mX;
    fn_8006F964_inline2(move.mX);
    fn_8006F964_inline2(move.mY);
    fn_8006F964_inline2(move.mZ);
    fn_8006F964_inline2(turn.mX);
    fn_8006F964_inline2(turn.mY);
    fn_8006F964_inline2(turn.mZ);
    if (pad->isDown(6)) {
        move *= 8.0f;
    }
    if (fn_8006F964_inline4(pad, 0)) {
        unkBC ^= 1;
    }
    bool reset = false;
    if (pad->isDown(1)) {
        reset = !pad->mLocked[1];
    }
    if (reset) {
        unkAC = unkB8;
        unk9C = rotationFromAngles(getHeading(unk9C), getPitch(unk9C), 0.0f);
    }
    float s = 16.0f * dt;
    move *= s;
    if (move.lengthSquared() != 0.0f) {
        fn_8006F964_inline3(unk90, unk9C.getXAxis() * move.mX);
        fn_8006F964_inline3(unk90, unk9C.getYAxis() * move.mY);
        fn_8006F964_inline3(unk90, unk9C.getZAxis() * move.mZ);
        moveThing(this, unk90);
        fn_800F54D0();
    }
    float k = dt * 120.0f * 0.017453292f;
    turn *= k;
    if (0.0f != turn.lengthSquared()) {
        unk9C = fn_8006F964_inline(unk9C.getXAxis(), turn.mX) * unk9C;
        unk9C = fn_8006F964_inline(unk9C.getYAxis(), turn.mY) * unk9C;
        unk9C = fn_8006F964_inline(Vec(0.0f, 0.0f, 1.0f), turn.mZ) * unk9C;
    }
    float f = zoom * (dt * 45.0f);
    if (f != 0.0f) {
        f = unkAC + f;
        float c = 1.0f;
        if (1.0f < f && (c = 179.0f, f < 179.0f)) {
            c = f;
        }
        unkAC = c;
    }
}

void Class_800704C4::fn_80070498(float fov)
{
    unkB8 = fov;
    unkAC = fov;
}

void Class_800704C4::fn_800704A4(int a)
{
    unkBC = a;
}

int Class_800704C4::getTarget()
{
    return 0;
}

int Class_800704C4::fn_800704B4()
{
    return 0;
}

int Class_800704C4::fn_800704BC()
{
    return unkBC;
}

Class_800704C4::Class_800704C4()
{
    unkBC = 0;
    g_sim->cameraStack->push((StackCamera*)this);
    unkC0 = 1;
    unkB8 = unkAC;
    g_sim->thingsToDelete->addThing(this);
}

Class_800704C4::~Class_800704C4()
{
    if (unkC0) {
        g_sim->cameraStack->remove((StackCamera*)this);
    }
    g_sim->thingsToDelete->removeThing(this);
}

void Class_800704C4::fn_800705E4()
{
    g_sim->cameraStack->remove((StackCamera*)this);
    unkC0 = 0;
    fn_80149D58();
}

#include "elem/unk_static88.h"
