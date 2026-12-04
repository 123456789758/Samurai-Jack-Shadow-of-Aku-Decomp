#line 2 "c:/ad/jack/src/game/unk_800F54D0.cpp"
// The cameras (game/unk_800F5AE0.h): the base camera's members, and the camera node's camera,
// which can turn each frame to look at the player. A camera's bounds are a box the size of the
// near plane around it. No node graph header (no "NULL" in .rodata). All names are placeholders
// (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/unk_nodealloc.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/twig/restype.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

// The parts of the sim (elem/mud/sim.h) used here
class Sim;
struct Struct_800F54D0_Sim {
    char unk0[0xB4];
    CameraStack* cameraStack;
    char unkB8[0xC];
    Thing* playerThing;
    char unkC8[0x14];
    int* unkDC;  // the camera's setting
};
extern Sim* g_sim;

// A sim object's state (elem/unk_8014928C.cpp)
struct ThingState {
    Vec unk0;   // position
    Quat unkC;  // rotation
    int unk1C;
    int unk20;
};

void moveThing(Thing* o, const Vec& to);  // moves it
void placeThing(Thing* o, const Vec& p, LevelCell* cell);  // places it
LevelCell* fn_80143410(Sim* sim, const CellId* id);  // a cell by id

float lbl_803C000C = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), 70.0f * 0.017453292f * 0.5f);  // the near plane's half width

void Class_800F5AE0::fn_800F54D0()
{
    // NON-MATCHING: the original builds one Vec of the half width (at 0x30) and grows the box
    // with it, reloading its y and z after the stores; with one named Vec (or the box's
    // grow) ours gives that shape but the function becomes deferred
    Vec p = mPosition;
    AABox box(p, p);
    float k = lbl_803C000C;
    box.mMin -= Vec(k, k, k);
    box.mMax += Vec(k, k, k);
    ((BoxTreeLeaf*)(void*)this)->setBounds(box);
}

void Class_800F5DFC::fn_8006F964(float dt)
{
    // NON-MATCHING: 16 of 62 instructions differ (ours has 2 fewer), starting before the call to
    // rotationFromDirection.
    Struct_800F54D0_Sim* sim = (Struct_800F54D0_Sim*)g_sim;
    *sim->unkDC = unkB8;
    if (unkBC && sim->playerThing) {
        ThingState s;
        sim->playerThing->getState(&s);
        Vec d(s.unk0.mX - mPosition.mX, s.unk0.mY - mPosition.mY, s.unk0.mZ - mPosition.mZ);
        if (d.lengthSquared() > 0.01f) {
            unk9C = rotationFromDirection(d, 0.0f);
        }
    }
}

Class_800F5AE0::Class_800F5AE0() : unk90(0.0f, 0.0f, 0.0f), unk9C(0.0f, 0.0f, 0.0f, 1.0f), unkAC(70.0f), unkB0(0)
{
    setFlags(0x2000000);
}

void Class_800F5AE0::fn_800F5B70(const Vec& p, const Quat& rot, LevelCell* cell)
{
    placeThing(this, p, cell);
    unk90 = p;
    Quat& r = unk9C;
    r.mX = rot.mX;
    r.mY = rot.mY;
    r.mZ = rot.mZ;
    r.mW = rot.mW;
    fn_800F54D0();
}

float Class_800F5AE0::fn_800F5BF0()
{
    return unkAC;
}

void Class_800F5AE0::fn_800F5BF8(Vec& pos, Quat& rot)
{
    rot = getRotation();
    Thing* t = (Thing*)getTarget();
    if (t) {
        ThingState s;
        t->getState(&s);
        pos = s.unk0;
    } else {
        pos = fn_800F59E4();
    }
}

void Class_800F5AE0::fn_800F5CEC()
{
    ((Struct_800F54D0_Sim*)g_sim)->cameraStack->push((StackCamera*)this);
    unkB0 = 1;
}

void Class_800F5AE0::fn_800F5D40()
{
    if (unkB0) {
        ((Struct_800F54D0_Sim*)g_sim)->cameraStack->remove((StackCamera*)this);
        unkB0 = 0;
    }
}

void Class_800F5AE0::fn_800F5DA0(int on)
{
    if (on) {
        fn_800F5CEC();
    } else {
        fn_800F5D40();
    }
}

Class_800F5DFC::Class_800F5DFC(int a) : unkB8(1), unkBC(0), unkC0(a)
{
}

void Class_800F5DFC::fn_800F5EAC(const CellId& cell)
{
    LevelCell* z = 0;
    if (cell.isValid()) {
        CellId id = cell;
        z = fn_80143410(g_sim, &id);
    }
    placeThing(this, mPosition, z);
}

void Class_800F5DFC::fn_800F5F1C(const Vec& p, const Quat& rot)
{
    if (unkC0) {
        placeThing(this, p, mZone);
    } else {
        moveThing(this, p);
    }
    unk90 = p;
    if (!unkBC) {
        Quat& r = unk9C;
        r.mX = rot.mX;
        r.mY = rot.mY;
        r.mZ = rot.mZ;
        r.mW = rot.mW;
    }
    fn_800F54D0();
}

int Class_800F5DFC::getTarget()
{
    if (unkBC) {
        return (int)((Struct_800F54D0_Sim*)g_sim)->playerThing;
    }
    return 0;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
