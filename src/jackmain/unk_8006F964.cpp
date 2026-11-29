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

static inline Vec& fn_8006F964_inline3(Vec& a, const Vec& b)  // a += b
{
    a.unk0 += b.unk0;
    a.unk4 += b.unk4;
    a.unk8 += b.unk8;
    return a;
}

// A rotation by a angle about an axis
static inline Quat fn_8006F964_inline(const Vec& axis, float a)
{
    Quat q;
    Quat& r = q;
    float l = (axis.unk4 * axis.unk4) + (axis.unk0 * axis.unk0) + axis.unk8 * axis.unk8;
    if (fn_80194800_inline5(l * a) < 1.1754944e-38f) {
        r.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float h = a * 0.5f;
        float s = sinf(h);
        s *= fn_80194800_inline(l);
        r.fn_8018DD74_inline4(axis * s, cosf(h));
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
static inline int fn_8006F964_inline4(Class_80199134* pad, int i)
{
    int down = 0.0f < pad->unk18[i];
    if (down && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

void Class_800704C4::fn_8006F964(float dt)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 560 instructions differ
    // (ours has 4 more), starting before the call to fn_801967A8.
    Vec move;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    move.unk0 = pad->unk0[0].unk0;
    bool shift = pad->unk18[5] > 0.0f;
    if (shift) {
        move.unk4 = 0.0f;
        move.unk8 = pad->unk0[0].unk4;
        move.unk8 += pad->unk0[2].unk4;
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
    if (pad->fn_80199134_inline3(6)) {
        move *= 8.0f;
    }
    if (fn_8006F964_inline4(pad, 0)) {
        unkBC ^= 1;
    }
    bool reset = false;
    if (pad->fn_80199134_inline3(1)) {
        reset = !pad->unk64[1];
    }
    if (reset) {
        unkAC = unkB8;
        unk9C = fn_800FC630(fn_800FCC7C(unk9C), fn_800FCD0C(unk9C), 0.0f);
    }
    float s = 16.0f * dt;
    move *= s;
    if (move.fn_80194800_inline2() != 0.0f) {
        fn_8006F964_inline3(unk90, unk9C.fn_8018EECC() * move.unk0);
        fn_8006F964_inline3(unk90, unk9C.fn_8018EF1C() * move.unk4);
        fn_8006F964_inline3(unk90, unk9C.fn_8018EF6C() * move.unk8);
        fn_8014A5B8(this, unk90);
        fn_800F54D0();
    }
    float k = dt * 120.0f * 0.017453292f;
    turn *= k;
    if (0.0f != turn.fn_80194800_inline2()) {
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
    unkBC = 0;
    lbl_803C020C->cameraStack->fn_800F60D0((Class_800F60D0_Camera*)this);
    unkC0 = 1;
    unkB8 = unkAC;
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014B7DC(this);
}

Class_800704C4::~Class_800704C4()
{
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

#include "elem/unk_static88.h"
