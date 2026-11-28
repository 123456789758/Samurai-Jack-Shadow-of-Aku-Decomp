#line 2 "c:/ad/jack/src/game/unk_800F54D0.cpp"
// The cameras (game/unk_800F5AE0.h): the base camera's members, and the camera node's camera,
// which can turn each frame to look at the player. A camera's bounds are a box the size of the
// near plane around it. No node graph header (no "NULL" in .rodata). All names are placeholders
// (see CLAUDE.md).
#include <new>
#include "elem/unk_nodealloc.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/twig/restype.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);

// The parts of the sim (elem/mud/sim.h) used here
class Class_80142760;
struct Struct_800F54D0_Sim {
    char unk0[0xB4];
    Class_800F67EC* cameraStack;
    char unkB8[0xC];
    Class_80149CAC* playerThing;
    char unkC8[0x14];
    int* unkDC;  // the camera's setting
};
extern Class_80142760* lbl_803C020C;

// A sim object's state (elem/unk_8014928C.cpp)
struct Struct_8014A904 {
    Vec unk0;   // position
    Quat unkC;  // rotation
    int unk1C;
    int unk20;
};

void fn_8014A5B8(Class_80149CAC* o, const Vec& to);  // moves it
void fn_8014A62C(Class_80149CAC* o, const Vec& p, Struct_80132914_Zone* cell);  // places it
Struct_80132914_Zone* fn_80143410(Class_80142760* sim, const Struct_800FB90C* id);  // a cell by id

float lbl_803C000C = fn_800F5AE0_inline(Struct_8014BD20(1.0f, 0.75f), 70.0f * 0.017453292f * 0.5f);  // the near plane's half width

void Class_800F5AE0::fn_800F54D0()
{
    // NON-MATCHING: the original builds one Vec of the half width (at 0x30) and grows the box
    // with it, reloading its y and z after the stores; with one named Vec (or the box's
    // fn_80039DD0_inline4) ours gives that shape but the function becomes deferred
    Vec p = unk7C;
    Class_80039DD0 box(p, p);
    float k = lbl_803C000C;
    box.unk0 -= Vec(k, k, k);
    box.unkC += Vec(k, k, k);
    ((Class_8017DEF8*)(void*)this)->fn_8017DEF8(box);
}

void Class_800F5DFC::fn_8006F964(float dt)
{
    // NON-MATCHING: first draft
    Struct_800F54D0_Sim* sim = (Struct_800F54D0_Sim*)lbl_803C020C;
    *sim->unkDC = unkB8;
    if (unkBC && sim->playerThing) {
        Struct_8014A904 s;
        sim->playerThing->fn_8014A904(&s);
        Vec d(s.unk0.unk0 - unk7C.unk0, s.unk0.unk4 - unk7C.unk4, s.unk0.unk8 - unk7C.unk8);
        if (d.fn_80194800_inline2() > 0.01f) {
            unk9C = fn_800FCBB8(d, 0.0f);
        }
    }
}

Class_800F5AE0::Class_800F5AE0() : unk90(0.0f, 0.0f, 0.0f), unk9C(0.0f, 0.0f, 0.0f, 1.0f), unkAC(70.0f), unkB0(0)
{
    // NON-MATCHING: first draft
    fn_8014A8FC(0x2000000);
}

void Class_800F5AE0::fn_800F5B70(const Vec& p, const Quat& rot, Struct_80132914_Zone* cell)
{
    // NON-MATCHING: first draft
    fn_8014A62C(this, p, cell);
    unk90 = p;
    Quat& r = unk9C;
    r.unk0 = rot.unk0;
    r.unk4 = rot.unk4;
    r.unk8 = rot.unk8;
    r.unkC = rot.unkC;
    fn_800F54D0();
}

float Class_800F5AE0::fn_800F5BF0()
{
    return unkAC;
}

void Class_800F5AE0::fn_800F5BF8(Vec& pos, Quat& rot)
{
    // NON-MATCHING: first draft
    rot = fn_8014A354();
    Class_80149CAC* t = (Class_80149CAC*)fn_8014A3B4();
    if (t) {
        Struct_8014A904 s;
        t->fn_8014A904(&s);
        pos = s.unk0;
    } else {
        pos = fn_800F59E4();
    }
}

void Class_800F5AE0::fn_800F5CEC()
{
    ((Struct_800F54D0_Sim*)lbl_803C020C)->cameraStack->fn_800F60D0((Class_800F60D0_Camera*)this);
    unkB0 = 1;
}

void Class_800F5AE0::fn_800F5D40()
{
    if (unkB0) {
        ((Struct_800F54D0_Sim*)lbl_803C020C)->cameraStack->fn_800F62BC((Class_800F60D0_Camera*)this);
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

void Class_800F5DFC::fn_800F5EAC(const Struct_800FB90C& cell)
{
    Struct_80132914_Zone* z = 0;
    if (cell.fn_800FB868_inline()) {
        Struct_800FB90C id = cell;
        z = fn_80143410(lbl_803C020C, &id);
    }
    fn_8014A62C(this, unk7C, z);
}

void Class_800F5DFC::fn_800F5F1C(const Vec& p, const Quat& rot)
{
    // NON-MATCHING: first draft
    if (unkC0) {
        fn_8014A62C(this, p, unk78);
    } else {
        fn_8014A5B8(this, p);
    }
    unk90 = p;
    if (!unkBC) {
        Quat& r = unk9C;
        r.unk0 = rot.unk0;
        r.unk4 = rot.unk4;
        r.unk8 = rot.unk8;
        r.unkC = rot.unkC;
    }
    fn_800F54D0();
}

int Class_800F5DFC::fn_8014A3B4()
{
    if (unkBC) {
        return (int)((Struct_800F54D0_Sim*)lbl_803C020C)->playerThing;
    }
    return 0;
}

#include "elem/unk_static48.h"
