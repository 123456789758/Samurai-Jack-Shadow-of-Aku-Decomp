#line 2 "c:/ad/jack/src/jackmain/unk_8006F964.cpp"
// A free-flying camera moved with the pad (a debug camera). All names are placeholders (see
// CLAUDE.md).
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

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);

void fn_8014A5B8(Class_80149CAC* o, const Vec& to);  // moves it
extern int lbl_803BFF44;  // the player's pad

// The objects that are deleted at the end of the frame, and the sim's object list
class Class_8014AA04 {
public:
    void fn_8014AA04(Class_80149CAC* o);  // takes it out
    void fn_8014B7DC(Class_80149CAC* o);  // puts it in
};

class Class_800704C4 : public Class_800F5AE0 {
public:
    Class_800704C4();
    virtual ~Class_800704C4();
    virtual int fn_8014A3B4();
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

// A rotation by a angle about an axis
static inline Quat fn_8006F964_inline(const Vec& axis, float a)
{
    const float l = (axis.unk0 * axis.unk0) + (axis.unk8 * axis.unk8) + axis.unk4 * axis.unk4;
    if (1.1754944e-38f <= fabs(a * l)) {
        float h = a * 0.5f;
        float s = sinf(h) * fn_80194800_inline(l);
        return Quat(axis.unk0 * s, axis.unk4 * s, axis.unk8 * s, cosf(h));
    }
    return Quat(0.0f, 0.0f, 0.0f, 1.0f);
}

static inline void fn_8006F964_inline2(float& v)  // squares it, keeping the sign
{
    float a = v;
    if (v < 0.0f) {
        a = -v;
    }
    v = v * a;
}

void Class_800704C4::fn_8006F964(float dt)
{
    // NON-MATCHING: first draft
    Vec move;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    move.unk0 = pad->unk0[0].unk0;
    bool shift = 0.0f < pad->unk18[5];
    if (shift) {
        move.unk4 = 0.0f;
        move.unk8 = pad->unk0[0].unk4 + pad->unk0[2].unk4;
    } else {
        move.unk4 = pad->unk0[0].unk4;
        move.unk8 = pad->unk0[2].unk4;
    }
    Vec turn(-pad->unk0[1].unk4, 0.0f, -pad->unk0[1].unk0);
    float zoom = -pad->unk0[2].unk0;
    fn_8006F964_inline2(move.unk0);
    fn_8006F964_inline2(move.unk4);
    fn_8006F964_inline2(move.unk8);
    fn_8006F964_inline2(turn.unk0);
    fn_8006F964_inline2(turn.unk4);
    fn_8006F964_inline2(turn.unk8);
    if (0.0f < pad->unk18[6]) {
        move.unk0 *= 8.0f;
        move.unk4 *= 8.0f;
        move.unk8 *= 8.0f;
    }
    bool toggle;
    if (pad->unk18[0] > 0.0f && !pad->unk64[0]) {
        toggle = true;
        pad->unk64[0] = 1;
    } else {
        toggle = false;
    }
    if (toggle) {
        unkBC ^= 1;
    }
    bool reset = false;
    if (0.0f < pad->unk18[1]) {
        reset = !pad->unk64[1];
    }
    if (reset) {
        unkAC = unkB8;
        unk9C = fn_800FC630(fn_800FCC7C(unk9C), fn_800FCD0C(unk9C), 0.0f);
    }
    float s = 16.0f * dt;
    move.unk0 = move.unk0 * s;
    move.unk4 *= s;
    move.unk8 *= s;
    if (move.unk8 * move.unk8 + move.unk0 * move.unk0 + move.unk4 * move.unk4 != 0.0f) {
        Vec d = unk9C.fn_8018EECC() * move.unk0;
        unk90.unk0 += d.unk0;
        unk90.unk4 += d.unk4;
        unk90.unk8 += d.unk8;
        d = unk9C.fn_8018EF1C() * move.unk4;
        unk90.unk0 += d.unk0;
        unk90.unk4 += d.unk4;
        unk90.unk8 += d.unk8;
        d = unk9C.fn_8018EF6C() * move.unk8;
        unk90.unk0 += d.unk0;
        unk90.unk4 += d.unk4;
        unk90.unk8 += d.unk8;
        fn_8014A5B8(this, unk90);
        fn_800F54D0();
    }
    float k = dt * 120.0f * 0.017453292f;
    turn.unk0 *= k;
    turn.unk4 *= k;
    turn.unk8 *= k;
    if (turn.unk8 * turn.unk8 + turn.unk0 * turn.unk0 + turn.unk4 * turn.unk4 != 0.0f) {
        unk9C = fn_8006F964_inline(unk9C.fn_8018EECC(), turn.unk0) * unk9C;
        unk9C = fn_8006F964_inline(unk9C.fn_8018EF1C(), turn.unk4) * unk9C;
        unk9C = fn_8006F964_inline(Vec(0.0f, 0.0f, 1.0f), turn.unk8) * unk9C;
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

int Class_800704C4::fn_8014A3B4()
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
    // NON-MATCHING: first draft
    unkBC = 0;
    lbl_803C020C->cameraStack->fn_800F60D0((Class_800F60D0_Camera*)this);
    unkC0 = 1;
    unkB8 = unkAC;
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014B7DC(this);
}

Class_800704C4::~Class_800704C4()
{
    // NON-MATCHING: first draft
    if (unkC0) {
        lbl_803C020C->cameraStack->fn_800F62BC((Class_800F60D0_Camera*)this);
    }
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014AA04(this);
}

void Class_800704C4::fn_800705E4()
{
    lbl_803C020C->cameraStack->fn_800F62BC((Class_800F60D0_Camera*)this);
    unkC0 = 0;
    fn_80149D58();
}
