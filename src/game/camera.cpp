#line 2 "c:/ad/jack/src/game/camera.cpp"
// The file name is made up (the original's isn't known).
// The cameras (game/camera.h): the base camera's members, and the camera node's camera, which
// can turn each frame to look at the player. A camera's bounds are a box the size of the near plane
// around it. No node graph header (no "NULL" in .rodata). The names are made up, and the unmatched
// functions keep their address names.
#include "elem/macros.h"
#include <new>
#include "elem/unk_nodealloc.h"
#include "elem/bent/boxtree.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/angles.h"
#include "elem/twig/restype.h"
#include "game/camera.h"
#include "jackmain/vecops.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

// The parts of the sim (elem/mud/sim.h) used here
class Sim;
struct Struct_800F54D0_Sim {
    /* 0x00 */ char unk0[0xB4];
    /* 0xB4 */ CameraStack* cameraStack;
    /* 0xB8 */ char unkB8[0xC];
    /* 0xC4 */ Thing* playerThing;
    /* 0xC8 */ char unkC8[0x14];
    /* 0xDC */ int* mCameraSetting;
};
extern Sim* g_sim;

// A sim object's state (elem/thing.cpp)
struct ThingState {
    /* 0x00 */ Vec mPos;
    /* 0x0C */ Quat mRot;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

void moveThing(Thing* o, const Vec& to);  // moves it
void placeThing(Thing* o, const Vec& p, LevelCell* cell);  // places it
LevelCell* fn_80143410(Sim* sim, const CellId* id);  // a cell by id

float g_nearHalfWidth = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), 70.0f * 0.017453292f * 0.5f);  // the near plane's half width

void Camera::fn_800F54D0()
{
    // NON-MATCHING: the original builds one Vec of the half width (at 0x30) and grows the box
    // with it, reloading its y and z after the stores; with one named Vec (or the box's
    // grow) ours gives that shape but the function becomes deferred
    Vec p = mPosition;
    AABox box(p, p);
    float k = g_nearHalfWidth;
    box.mMin -= Vec(k, k, k);
    box.mMax += Vec(k, k, k);
    ((BoxTreeLeaf*)(void*)this)->setBounds(box);
}

void NodeCamera::fn_8006F964(float dt)
{
    // NON-MATCHING: 16 of 62 instructions differ (ours has 2 fewer), starting before the call to
    // rotationFromDirection.
    Struct_800F54D0_Sim* sim = (Struct_800F54D0_Sim*)g_sim;
    *sim->mCameraSetting = unkB8;
    if (mLooksAtPlayer && sim->playerThing) {
        ThingState s;
        sim->playerThing->getState(&s);
        Vec d(s.mPos.mX - mPosition.mX, s.mPos.mY - mPosition.mY, s.mPos.mZ - mPosition.mZ);
        if (d.lengthSquared() > 0.01f) {
            mRotation = rotationFromDirection(d, 0.0f);
        }
    }
}

// 0x800F5AE0
Camera::Camera() : mEye(0.0f, 0.0f, 0.0f), mRotation(0.0f, 0.0f, 0.0f, 1.0f), mFov(70.0f), mOnStack(0)
{
    setFlags(0x2000000);
}

// 0x800F5B70
void Camera::place(const Vec& pos, const Quat& rot, LevelCell* cell)
{
    placeThing(this, pos, cell);
    mEye = pos;
    Quat& rot2 = mRotation;
    rot2.mX = rot.mX;
    rot2.mY = rot.mY;
    rot2.mZ = rot.mZ;
    rot2.mW = rot.mW;
    fn_800F54D0();
}

// 0x800F5BF0
float Camera::getFov()
{
    return mFov;
}

// 0x800F5BF8
void Camera::getListener(Vec& pos, Quat& rot)
{
    rot = getRotation();
    Thing* thing = (Thing*)getTarget();
    if (thing) {
        ThingState state;
        thing->getState(&state);
        pos = state.mPos;
    } else {
        pos = fn_800F59E4();
    }
}

// 0x800F5CEC
void Camera::pushOnStack()
{
    ((Struct_800F54D0_Sim*)g_sim)->cameraStack->push((StackCamera*)this);
    mOnStack = 1;
}

// 0x800F5D40
void Camera::popOffStack()
{
    if (mOnStack) {
        ((Struct_800F54D0_Sim*)g_sim)->cameraStack->remove((StackCamera*)this);
        mOnStack = 0;
    }
}

// 0x800F5DA0
void Camera::setActive(int on)
{
    if (on) {
        pushOnStack();
    } else {
        popOffStack();
    }
}

// 0x800F5DFC
NodeCamera::NodeCamera(int arg) : unkB8(1), mLooksAtPlayer(0), mKeepsCell(arg)
{
}

// 0x800F5EAC
void NodeCamera::moveToCell(const CellId& cell)
{
    LevelCell* z = 0;
    if (cell.isValid()) {
        CellId id = cell;
        z = fn_80143410(g_sim, &id);
    }
    placeThing(this, mPosition, z);
}

// 0x800F5F1C
void NodeCamera::moveTo(const Vec& pos, const Quat& rot)
{
    if (mKeepsCell) {
        placeThing(this, pos, mZone);
    } else {
        moveThing(this, pos);
    }
    mEye = pos;
    if (!mLooksAtPlayer) {
        Quat& rot2 = mRotation;
        rot2.mX = rot.mX;
        rot2.mY = rot.mY;
        rot2.mZ = rot.mZ;
        rot2.mW = rot.mW;
    }
    fn_800F54D0();
}

// 0x800F5FC4
int NodeCamera::getTarget()
{
    if (mLooksAtPlayer) {
        return (int)((Struct_800F54D0_Sim*)g_sim)->playerThing;
    }
    return 0;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
