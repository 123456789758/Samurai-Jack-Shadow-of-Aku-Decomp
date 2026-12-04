#line 2 "c:/ad/jack/src/jackmain/unk_800A0344.cpp"
// The follow camera: stays behind and above its target, turned with the right stick, kept out of
// walls by sweeps, with modes for a boss (looking at it), an orbit, a swing, a fixed side view and
// a reset behind the target ("camera/autoReset"). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: the unit also has a copy of a map<string, 4-byte value>'s _M_erase (800A46E4) and
// the __node_alloc pair and _M_deallocate that come with it, from a header not identified yet.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "elem/unk_80183234.h"
#include "elem/unk_nodealloc.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/pausemenu.h"
#include "jackmain/unk_8008DA04.h"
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

// A sim object's state (elem/unk_8014928C.cpp)
struct ThingState {
    Vec unk0;   // position
    Quat unkC;  // rotation
    int unk1C;  // nonzero: the camera may be turned
    int unk20;
};

// A bone of an animation player (jackmain/aicombat.cpp)



extern float lbl_803BFE2C;
extern SettingHandle lbl_803BFE30;
extern int lbl_803BFF44;  // the player's pad
extern SharedVarHandle lbl_803BFE98;  // a level variable (jackmain/unk_80065CA8.cpp)

float intersectFraction(const Vec4& plane, const Vec& a, const Vec& b);  // where a segment meets a plane
unsigned long randomInt(unsigned long n);  // a random number below n
void moveThing(Thing* o, LevelCell* cell, const Vec& from, const Vec& to);  // finds its cell
void moveThing(Thing* o, const Vec& to);  // moves it

class Class_800A0484 : public Class_800F5AE0 {
public:
    Class_800A0484();
    virtual ~Class_800A0484();
    virtual int getTarget();
    virtual void handleMessage(const void* e);
    virtual Vec fn_800F59E4();
    virtual void fn_800F5A34(const Quat& rot);
    virtual void fn_8006F964(float dt);
    virtual int fn_800704B4();
    virtual int fn_800704BC();
    virtual int fn_800A4954();
    virtual void fn_800A4A9C(Thing* target);
    virtual void fn_800A16CC(const ThingState& at, float dt, PadState* pad);  // picks the mode
    virtual void fn_800A24EC(const ThingState& at, float dt, PadState* pad);  // normal (or a boss)
    virtual void fn_800A0D10(float dt, const ThingState& at, PadState* pad);  // over the shoulder
    virtual void fn_800A4C74(float dt, const ThingState& at, PadState* pad);  // circles
    virtual void fn_800A30D4(float dt, const ThingState& at, PadState* pad);  // swings
    virtual void fn_800A1234(float dt, const ThingState& at, PadState* pad);  // turns behind it
    virtual void fn_800A2148(const ThingState& at, float dt, PadState* pad, int keep);  // orbits
    virtual void fn_800A267C(const ThingState& at, float dt, PadState* pad);  // follows
    virtual void fn_800A1C2C(float dt, const ThingState& at, PadState* pad);  // behind it
    virtual void fn_800A4BA0(float dt, const ThingState& at, PadState* pad);  // field of view
    virtual void fn_800A33F0(const ThingState& at, float dt, PadState* pad);  // where it looks
    virtual void fn_800A06D8(const Quat& rot);  // goes behind it

    void fn_800A0810(const Vec& at);  // takes its angles from where it is
    Vec fn_800A3254(float dt, float speed, const Vec& from, const Vec& to);
    int fn_800A3C1C(const Vec& at, Vec& to);
    int fn_800A3F04(const Vec& at, Vec& to);
    void fn_800A4268(const Vec& at, Vec& to);
    int fn_800A4948();
    void fn_800A4B04(const Vec& at, const Quat& rot);
    void fn_800A4B4C();
    void fn_800A4D44(const Vec& at);  // looks at it
    int fn_800A4DE8(const Vec& from, const Vec& to, SweepHit* hit, int a);

    Thing* unkB8;  // the target
    float unkBC;  // the field of view it moves to
    float unkC0;  // pitch
    float unkC4;  // distance
    float unkC8;  // heading
    char unkCC[0x8];
    float unkD4;  // heading offset
    float unkD8;
    char unkDC[0x8];
    int unkE4;  // frames of a wide view left
    int unkE8;  // shake phase
    float unkEC;  // shake strength
    float unkF0;  // the heading it turns to
    int unkF4;
    int unkF8;
    int unkFC;  // nonzero: no smoothing
    Vec unk100;  // where it looks
    Vec unk10C;  // last frame's position
    float unk118;  // near plane half width
    int unk11C;  // frames to an automatic reset
    float unk120;
    int unk124;  // mode
    float unk128;  // highest pitch
    float unk12C;  // lowest pitch
    float unk130;  // farthest heading from the target's
    int unk134;  // swing direction
    char unk138[0x8];
};

int lbl_803BEAA4 = 0;
int lbl_803BEAA8 = 300;  // frames without input before it turns behind the target
float lbl_803BEAAC = 16.0f;  // speed
float lbl_803BEAB0 = -0.21162117f;
float lbl_803BEAB4 = 0.0f;  // the orbit's last clear heading, pitch and distance
float lbl_803BEAB8 = 0.0f;
float lbl_803BEABC = 0.0f;
int lbl_803BEAC0 = 0;  // not looking at the boss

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

Class_800A0484::Class_800A0484()
{
    unkD4 = 0.0f;
    unkEC = 0.0f;
    unk120 = 1.0f;
    unk124 = 1;
    unkB8 = 0;
    unkE4 = 0;
    unkE8 = 0;
    unkF4 = 0;
    unkF8 = 0;
    unkFC = 0;
    unk11C = 0;
    unk134 = 0;
    unkAC = 80.0f;
    unkBC = 80.0f;
    unkC0 = -0.21162117f;
    unkC4 = 6.0f;
    unk118 = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), unkAC * 0.017453292f * 0.5f);
    unk128 = 0.3926991f;
    unk12C = -0.7853982f;
    unk130 = 3.1415927f;
    fn_800A06D8(unkB8 ? unkB8->getRotation() : Quat(0.0f, 0.0f, 0.0f, 1.0f));
    Vec p = unkB8 ? unkB8->getCenter() : Vec(0.0f, 0.0f, 0.0f);
    unk100 = p;
    g_sim->cameraStack->push((StackCamera*)this);
    lbl_803BEAA4 = 0;
    unk10C = unk90;
}

void Class_800A0484::fn_800A06D8(const Quat& rot)
{
    if (unkB8) {
        ThingState st;
        unkB8->getState(&st);
        Vec back = -directionFromAngles(getHeading(rot), -0.21162117f) * 6.0f;
        unk90 = st.unk0 + back;
        unk100 = st.unk0;
        unkEC = 0.0f;
        fn_800A0810(st.unk0);
        unk124 = 1;
    }
}

void Class_800A0484::fn_800A0810(const Vec& at)
{
    // NON-MATCHING: 26 of 135 instructions differ, starting before the call to getPitch.
    Vec d = unk90 - at;
    float l = d.lengthSquared();
    if (fastSqrt(l) < 6.0f && l != 0.0f) {
        d *= fastRsqrt(l) * 6.0f;
    }
    unk90 = at + d;
    unkC4 = fastSqrt(d.lengthSquared());
    unkC0 = getPitch(-d);
    unkC8 = fn_800A0344_inline(getHeading(-d), -3.1415927f, 3.1415927f);
}

void Class_800A0484::handleMessage(const void* e)
{
    const int* m = (const int*)e;
    const float* f = (const float*)e;
    ThingState st;
    unkB8->getState(&st);
    switch (m[0]) {
    case 0x17:  // shake
        if (!unkE8) {
            unkEC = 0.0f;
        }
        unkE8 = m[2];
        unkEC = fn_800A0344_inline3(unkEC + f[3], 0.0f, 1.0f);
        break;
    case 0x18:  // turn behind the target
        fn_800A0810(st.unk0);
        unkF0 = getHeading(unkB8->getRotation());
        unk124 |= 0x80;
        break;
    case 0x19:  // go here
        unk90 = *(const Vec*)&m[2];
        unk9C = *(const Quat*)&m[5];
        break;
    case 0x1B:  // pitch limits
        if (!m[4]) {
            unk128 = f[3];
            unk12C = f[2];
        } else {
            unk128 = 0.3926991f;
            unk12C = -0.7853982f;
        }
        break;
    case 0x1C:  // heading limit
        if (!m[3]) {
            unk130 = f[2];
        } else {
            unk130 = 3.1415927f;
        }
        break;
    case 0x1A:  // a mode
        if (m[2] == 0) {
            unkC8 = 0.0f;
            unkC4 = 6.0f;
            unkC0 = -0.21162117f;
            unk124 = 1;
            fn_800A06D8(unkB8->getRotation());
        } else if (m[2] == 1) {
            unk124 = 0x20;
        } else if (m[2] == 2) {
            fn_800A0810(st.unk0);
            unk124 = 0x10;
        } else if (m[2] == 3) {
            fn_800A0810(st.unk0);
            unk124 = 4;
            unk134 = randomInt(2) & 1;
        } else if (m[2] == 4) {
            fn_800A0810(st.unk0);
            unk124 = 0x40;
        }
        break;
    }
}

void Class_800A0484::fn_800A0D10(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 146 of 332 instructions
    // differ (ours has 3 more), starting before the call to getHeading.
    float heading = getHeading(unkB8->getRotation());
    Vec fwd = unkB8->getRotation().getYAxis();
    Vec side = unkB8->getRotation().getXAxis();
    Class_800F0F28* model = 0;
    if (unkB8) {
        model = ((Class_800683D4*)unkB8->asCritter())->unk138;
    }
    if (model) {
        Struct_800F5360* b = model->fn_800F4AFC("spine1");
        unkC4 = 2.5f;
        Vec x = -Quat(b->unk0).getXAxis();
        Vec d1 = directionFromAngles(heading, getPitch(x));
        Vec d2 = directionFromAngles(heading, getPitch(x));
        Vec off = side * 1.5f;
        off += -d2 * unkC4;
        SweepHit hit;
        float dist = unkC4;
        if (fn_800A4DE8(at.unk0, at.unk0 + off, &hit, 1)) {
            dist = fastSqrt((hit.mPoint - at.unk0).lengthSquared());
        }
        unk90 = fn_800A3254(dt, 24.0f, Vec(unk90), at.unk0 + off.normalized() * dist);
        Vec look = at.unk0 + (d1 * 50.0f);
        unk100 = fn_800A3254(dt, 24.0f, Vec(unk100), Vec(look));
        Vec v = unk90 - unk100;
        unk9C = rotationFromDirection(-v, 0.0f);
    }
}

void Class_800A0484::fn_800A1234(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 99 of 246 instructions differ,
    // starting before the call to getHeading.
    const PadAxis& s = pad->mAxes[1];
    if (fastSqrt(s.mX * s.mX + s.mY * s.mY) != 0.0f) {
        unk120 = 1.0f;
        unk124 &= ~0x80;
    } else {
        float diff = fn_800A0344_inline(unkF0 - getHeading(unk9C), -3.1415927f, 3.1415927f);
        unkC4 = 6.0f;
        float pitch = -0.21162117f;
        Vec t = at.unk0;
        Vec p = unk90;
        Vec d = p - t;
        SweepHit hit;
        Vec down = unkB8->mPosition + fn_800A0344_inline5();
        if (fn_800A4DE8(unkB8->mPosition, down, &hit, 0) && !hit.isSteep()) {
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
        unkC0 = fn_800A0344_inline(pitch + -0.21162117f, -3.1415927f, 3.1415927f);
        if (fabsf(diff) < 0.017453292f) {
            unkBC = 80.0f;
            unkC8 = unkF0;
            unk120 = 1.0f;
            unk124 &= ~0x80;
        } else {
            unkC8 += fn_800A0344_inline(unkF0 - unkC8, -3.1415927f, 3.1415927f) / (unk120 * 4.0f);
        }
        fn_800A2148(at, dt, pad, 0);
    }
}

int fn_800A160C(PadState* pad)  // any input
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
    for (int k = 0; k < 3; k++) {
        const PadAxis& s = pad->mAxes[k];
        if (0.0f < s.mX * s.mX + s.mY * s.mY) {
            return 1;
        }
    }
    return 0;
}

void Class_800A0484::fn_800A16CC(const ThingState& at, float dt, PadState* pad)
{
    if (unk124 & 0x80) {
        return;
    }
    if (unk124 == 0x10 && fn_800A160C(pad)) {
        unk124 = 1;
    }
    if (unk124 == 4) {
        return;
    }
    if (unk124 == 0x40) {
        return;
    }
    Vec d = unk90 - at.unk0;
    unsigned int anim = ((Class_800683D4*)unkB8->asCritter())->unk18C;
    bool busy = anim - 0xC6 <= 3;  // in one of four animations
    if (unk124 != 8 && pad->isDown(5)) {
        if (((Class_800683D4*)unkB8->asCritter())->fn_8006B860()) {
            fn_800A0810(at.unk0);
            unkF0 = getHeading(unkB8->getRotation());
            unk124 = 0x88;
            return;
        }
    }
    if (!busy && unk124 == 8) {
        if (!pad->isDown(5) || !((Class_800683D4*)unkB8->asCritter())->fn_8006B860()) {
            unk124 = 1;
            return;
        }
    }
    if (unk124 == 8) {
        return;
    }
    if (unk124 == 2) {
        const PadAxis& s = pad->mAxes[1];
        if (fastSqrt(s.mX * s.mX + s.mY * s.mY) == 0.0f) {
            unk124 = 1;
        }
    }
    if (at.unk1C) {
        if (fastSqrt(pad->mAxes[1].mX * pad->mAxes[1].mX + pad->mAxes[1].mY * pad->mAxes[1].mY) == 0.0f) {
            const PadAxis& t = pad->mAxes[2];
            if (fastSqrt(t.mX * t.mX + t.mY * t.mY) == 0.0f) {
                return;
            }
        }
        unk11C = lbl_803BEAA8;
        if (unk124 != 2) {
            unkC4 = fastSqrt(d.lengthSquared());
            unkC0 = getPitch(-d);
            unkC8 = fn_800A0344_inline(getHeading(-d), -3.1415927f, 3.1415927f);
            unk124 = 2;
        } else {
            unkC8 = fn_800A0344_inline(pad->mAxes[1].mX * 1.7453293f * dt + unkC8, -3.1415927f, 3.1415927f);
            float rel = fn_800A0344_inline(unkC8 - getHeading(unkB8->getRotation()), -3.1415927f,
                                           3.1415927f);
            float a = fabsf(rel);
            if (a > unk130) {
                unkC8 = fn_800A0344_inline(rel / a * unk130 + getHeading(unkB8->getRotation()),
                                           -3.1415927f, 3.1415927f);
            }
            float p = fn_800A0344_inline(-pad->mAxes[1].mY * 1.7453293f * dt + unkC0, -3.1415927f, 3.1415927f);
            unkC0 = fn_800A0344_inline2(p, unk12C, unk128);
            unkC4 = 6.0f;
        }
    }
}

void Class_800A0484::fn_800A1C2C(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 139 of 327 instructions differ
    // (ours has 2 fewer), starting before the call to Class_800A0484::fn_800A4DE8.
    Vec a = at.unk0;
    Vec p = unk90;
    Vec d = p - a;
    float pitch = -0.21162117f;
    SweepHit hit;
    Vec down = unkB8->mPosition + fn_800A0344_inline5();
    if (fn_800A4DE8(unkB8->mPosition, down, &hit, 0) && !hit.isSteep()) {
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
    unkC0 = fn_800A0344_inline(pitch + -0.21162117f, -3.1415927f, 3.1415927f);
    Vec off = -directionFromAngles(getHeading(unkB8->getRotation()), unkC0) * unkC4;
    float dist = unkC4;
    SweepHit hit2;
    if (fn_800A4DE8(a, a + off, &hit2, 1)) {
        dist = fastSqrt((hit2.mPoint - at.unk0).lengthSquared()) - 0.11f;
    }
    unk90 = fn_800A3254(dt, 16.0f, Vec(unk90), at.unk0 + off.normalized() * dist);
    fn_800A33F0(at, dt, pad);
}

void Class_800A0484::fn_800A2148(const ThingState& at, float dt, PadState* pad, int keep)
{
    bool blocked = false;
    Vec off = -directionFromAngles(unkC8, unkC0) * unkC4;
    float dist = unkC4;
    SweepHit hit;
    float h = unkC8;
    float p = unkC0;
    if (fn_800A4DE8(at.unk0, at.unk0 + off, &hit, 1)) {
        Vec a = at.unk0 - hit.mPoint;
        Vec b = at.unk0 - unk90;
        if (keep) {
            if (a.lengthSquared() < b.lengthSquared()) {
            if (a.lengthSquared() < 16.0f) {
                blocked = true;
            }
            Vec from = at.unk0 + off;
            if (fn_800A4DE8(from, at.unk0, &hit, 1)) {
                blocked = true;
            }
        }
        } else {
            dist = fastSqrt((hit.mPoint - at.unk0).lengthSquared()) - 0.11f;
        }
    }
    if (keep) {
        if (!blocked) {
            lbl_803BEAB4 = unkC8;
            lbl_803BEAB8 = unkC0;
            lbl_803BEABC = dist;
        } else {
            h = lbl_803BEAB4;
            p = lbl_803BEAB8;
            unkC8 = h;
            unkC0 = p;
            dist = lbl_803BEABC;
        }
    }
    Vec o = -directionFromAngles(h, p) * dist;
    unk90 = fn_800A3254(dt, lbl_803BEAAC, Vec(unk90), at.unk0 + o);
    fn_800A33F0(at, dt, pad);
}

void Class_800A0484::fn_800A24EC(const ThingState& at, float dt, PadState* pad)
{
    Class_800683D4* boss = lbl_803BEB9C->unk40.get();  // the locked-on target
    if (!boss || !boss->unk134->unk1C8) {
        fn_800A267C(at, dt, pad);
        lbl_803BEAC0 = 1;
    } else {
        if (lbl_803BEAC0) {
            fn_800A0810(at.unk0);
            lbl_803BEAC0 = 0;
        }
        Vec d = Vec(lbl_803BEB9C->unk88) - unkB8->getCenter();
        unkC8 = getHeading(d);
        unkC0 = fn_800A0344_inline2(getPitch(d), unk12C, 0.0f);
        fn_800A2148(at, dt, pad, 0);
    }
}

float lbl_803BEAD0 = -0.21162117f;  // the ground's pitch under the target

void Class_800A0484::fn_800A267C(const ThingState& at, float dt, PadState* pad)
{
    // NON-MATCHING: 243 of 662 instructions differ, starting before the call to
    // Class_800A0484::fn_800A4DE8.
    static Vec last(0.0f, 0.0f, 0.0f);
    Vec a;
    a = at.unk0;
    Vec p;
    p = unk90;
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
    float target = lbl_803BEAD0;
    Vec down = unkB8->mPosition + fn_800A0344_inline5();
    if (fn_800A4DE8(unkB8->mPosition, down, &hit, 0)) {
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
        float diff = fn_800A0344_inline(target - lbl_803BEAD0, -3.1415927f, 3.1415927f);
        lbl_803BEAD0 = fn_800A0344_inline(diff * dt + lbl_803BEAD0, -3.1415927f, 3.1415927f);
        if (fabsf(target + -0.21162117f - unkC0) < 0.17453292f) {
            lbl_803BEAD0 = unkC0 - -0.21162117f;
        }
    }
    unkC0 = fn_800A0344_inline((lbl_803BEAD0 + -0.21162117f - unkC0) * dt * 8.0f + unkC0, -3.1415927f,
                               3.1415927f);
    if (unkC0 < -(lbl_803BEAD0 + -0.21162117f)) {
        unkC0 = -(lbl_803BEAD0 + -0.21162117f);
    }
    if (unkC0 > (lbl_803BEAD0 + -0.21162117f)) {
        unkC0 = lbl_803BEAD0 + -0.21162117f;
    }
    float len = fastSqrt(d.lengthSquared());
    Vec off = -directionFromAngles(0.0f, unkC0) * len;
    d.mZ = off.mZ;
    Quat q = rotationFromAngles(unkD4, 0.0f, 0.0f);
    d = fn_800A0344_inline9(q, d);
    fn_vecops_inline2(d, len);
    SweepHit hit2;
    if (fn_800A4DE8(a, a + d, &hit2, 1)) {
        Vec ah = a - hit2.mPoint;
        Vec ap = a - unk90;
        const PadAxis& s = pad->mAxes[1];
        if (s.mX * s.mX + s.mY * s.mY == 0.0f && ah.lengthSquared() < ap.lengthSquared()) {
            Vec from = a + d;
            if (fn_800A4DE8(from, a, &hit2, 1)) {
                if (hit2.isSteep()) {
                Vec toLast = last - at.unk0;
                float hdiff = fn_800A0344_inline(getHeading(toLast) - getHeading(d), -3.1415927f,
                                                 3.1415927f);
                unkD4 = fn_800A0344_inline(hdiff * dt + unkD4, -3.1415927f, 3.1415927f);
            }
            } else {
                float hd = fastSqrt((hit2.mPoint - at.unk0).lengthSquared());
                fn_vecops_inline2(d, hd - 0.11f);
            }
        } else {
            float hd = fastSqrt((hit2.mPoint - at.unk0).lengthSquared());
            fn_vecops_inline2(d, hd - 0.11f);
        }
    } else {
        last = at.unk0;
    }
    Vec to = d + at.unk0;
    unk90 = fn_800A3254(dt, lbl_803BEAAC, Vec(unk90), to);
    fn_800A33F0(at, dt, pad);
    unkD4 *= 0.95f;
    unkD8 *= 0.95f;
}

void Class_800A0484::fn_800A30D4(float dt, const ThingState& at, PadState* pad)
{
    // NON-MATCHING: 10 of 97 instructions differ (ours has 1 more), starting before the call to
    // fmodf.
    if (lbl_803BFDC8 == 3) {
        unk124 = 1;
    }
    if (unk134 == 0) {
        unkC8 = fn_800A0344_inline(dt * 0.75f + unkC8, -3.1415927f, 3.1415927f);
        float s = cosf(unkC8) / 3.1415927f;
        unkC4 = 6.0f;
        unkC0 = s * (unk128 - unk12C);
    } else if (unk134 == 1) {
        unkC8 = fn_800A0344_inline(unkC8 - dt * 0.75f, -3.1415927f, 3.1415927f);
        float s = -cosf(unkC8) / 3.1415927f;
        unkC4 = 6.0f;
        unkC0 = s * (unk128 - unk12C);
    }
    fn_800A2148(at, dt, pad, 0);
}

Vec Class_800A0484::fn_800A3254(float dt, float speed, const Vec& from, const Vec& to)
{
    if (!unkFC) {
        Vec d = to - from;
        float half = fastSqrt(d.lengthSquared()) * 0.5f;
        float step = fn_800A0344_inline3(half * dt * speed, 0.0f, half);
        return from + d.normalized() * step;
    }
    return to;
}

void Class_800A0484::fn_800A33F0(const ThingState& at, float dt, PadState* pad)
{
    // NON-MATCHING: ours has an extra `lfs f13, 0x8(r4)`; the original has an extra `lfs f13,
    // 0x8(r4)` near the call to Class_800A0484::fn_800A3254.
    Vec t = at.unk0 + Vec(0.0f, 0.0f, -0.5f);
    unk100 = fn_800A3254(dt, lbl_803BEAAC, Vec(unk100), Vec(t));
    Vec look = unk90 - unk100;
    if (0.001f < unkEC) {
        float a = unkEC * sinf((float)unkE8);
        float b = unkEC * cosf((float)unkE8) * 0.25f;
        float c = unkEC * cosf((float)unkE8) * 0.25f;
        look += Vec(a, b, c);
        int n = (int)floorf(dt * 60.0f);
        unkE8 -= n;
        unkEC *= 0.9f;
    }
    unk9C = rotationFromDirection(-look, 0.0f);
}

void Class_800A0484::fn_8006F964(float dt)
{
    if (!unkB8) {
        return;
    }
    if (!unkB8->mZone) {
        return;
    }
    unk90 = unk10C;
    ThingState st;
    unkB8->getState(&st);
    if (unk124 == 0x20) {
        fn_800A4D44(st.unk0);
        if (fn_800A3F04(st.unk0, unk90)) {
            return;
        }
        fn_800A4268(st.unk0, unk90);
        return;
    }
    PadState* pad = getPad(lbl_803BFF44);
    if (0 < unkE4) {
        unkAC = 90.0f;
        lbl_803BEE8C->unk2D4 = 1;
        if (--unkE4 < 1) {
            lbl_803BEE8C->unk2D4 = 0;
        }
    }
    StackCamera* top = g_sim->cameraStack->top();
    if (top && top != (StackCamera*)this) {
        unk124 = -1;
        return;
    }
    if (unk124 == -1) {
        fn_800A06D8(unkB8->getRotation());
        unk124 = 1;
    }
    g_sim->requests->unk0 = 0;
    int r = g_sim->requests->unkC;
    if (r) {
        g_sim->requests->unkC = 0;
        fn_800A06D8(*(const Quat*)(r + 0xC));
    }
    if (unkB8->mFlags & 4) {
        fn_800A4D44(st.unk0);
        return;
    }
    if (lbl_803BFE30.getValue() && unk11C && --unk11C < 1) {
        fn_800A0810(st.unk0);
        unkF0 = getHeading(unkB8->getRotation());
        unk124 |= 0x80;
    }
    bool wide = false;
    if (lbl_803BFE98.get() != 0.0f || unk124 == 4) {
        wide = true;
    }
    fn_800A4BA0(dt, st, pad);
    fn_800A16CC(st, dt, pad);
    if (unk124 & 0x80) {
        fn_800A1234(dt, st, pad);
    } else {
        switch (unk124) {
        case 2:
            fn_800A2148(st, dt, pad, 0);
            break;
        case 0x40:
            fn_800A0D10(dt, st, pad);
            break;
        case 8:
            fn_800A1C2C(dt, st, pad);
            break;
        case 0x10:
            fn_800A4C74(dt, st, pad);
            break;
        case 4:
            fn_800A30D4(dt, st, pad);
            break;
        default:
            fn_800A24EC(st, dt, pad);
            break;
        }
    }
    if (wide) {
        unkBC = 120.0f;
        lbl_803BEE8C->unk2D4 = 1;
    } else {
        unkBC = 80.0f;
        lbl_803BEE8C->unk2D4 = 0;
    }
    float k = 0.0f;
    if (unkBC > unkAC) {
        k = (unkAC - 80.0f) / (unkBC - 80.0f) * 0.5f;
    } else if (unkBC < unkAC) {
        k = (1.0f - (unkAC - 120.0f) / (unkBC - 120.0f)) * 0.5f;
    }
    Vec n = unk90 + (st.unk0 - unk90) * k;
    unk10C = unk90;
    unk90 = n;
    if (!fn_800A3F04(st.unk0, unk90)) {
        fn_800A4268(st.unk0, unk90);
    }
}

int Class_800A0484::fn_800A3C1C(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 52 of 186 instructions
    // differ, starting before the call to intersectFraction.
    Vec from = mPosition;
    int i = 0;
    for (;;) {
        SweepHit hit;
        if (!fn_80149624((BoxTree*)g_sim->things, this, from, to, 0.0f, lbl_803BFE2C, lbl_803BFE2C, 0x140, &hit)) {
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

int Class_800A0484::fn_800A3F04(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 60 of 217 instructions
    // differ, starting before the call to intersectFraction.
    Vec from = mPosition;
    int i = 0;
    for (;;) {
        SweepHit hit;
        if (!fn_80149624((BoxTree*)g_sim->things, this, from, to, 0.0f, lbl_803BFE2C, lbl_803BFE2C, 0x140, &hit)) {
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
    moveThing(this, unkB8->mZone, Vec(unkB8->mPosition), a);
    moveThing(this, to);
    unk90 = to;
    fn_800F54D0();
    return 1;
}

void Class_800A0484::fn_800A4268(const Vec& at, Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 37 of 155 instructions differ
    // (ours has 1 more), starting before the call to fn_80149624.
    SweepHit hit;
    Vec from = unkB8->mPosition;
    Vec mid = at;
    if (fn_80149624((BoxTree*)g_sim->things, this, from, mid, 0.0f, lbl_803BFE2C, lbl_803BFE2C, 0x140, &hit)) {
        mid = from + (mid - from) * hit.mTime;
    }
    if (fn_80149624((BoxTree*)g_sim->things, this, mid, to, 0.0f, lbl_803BFE2C, lbl_803BFE2C, 0x140, &hit)) {
        to = mid + (to - mid) * hit.mTime;
    }
    moveThing(this, unkB8->mZone, from, mid);
    moveThing(this, to);
    unk90 = to;
    fn_800F54D0();
}

float lbl_803BFE2C = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), 80.0f * 0.017453292f * 0.5f);  // the sweeps' radius: the near plane's half width
SettingHandle lbl_803BFE30("camera/autoReset", 0, 0, 2, 0);

int Class_800A0484::getTarget()
{
    return (int)unkB8;
}

int Class_800A0484::fn_800704B4()
{
    return 1;
}

int Class_800A0484::fn_800704BC()
{
    return 0;
}

int Class_800A0484::fn_800A4948()
{
    return unk124 & ~0x80;
}

int Class_800A0484::fn_800A4954()
{
    return 2;
}

Class_800F5AE0* fn_800A495C()
{
    return new Class_800A0484;
}

Class_800A0484::~Class_800A0484()
{
    g_sim->cameraStack->remove((StackCamera*)this);
}

Vec Class_800A0484::fn_800F59E4()
{
    return unk90 - unk9C.getYAxis() * 0.11f;
}

void Class_800A0484::fn_800A4A9C(Thing* target)
{
    unkB8 = target;
}

void Class_800A0484::fn_800F5A34(const Quat& rot)
{
    ThingState st;
    unkB8->getState(&st);
    fn_800A4B04(st.unk0, rot);
}

void Class_800A0484::fn_800A4B04(const Vec& at, const Quat& rot)
{
    Quat& q = unk9C;
    q.mX = rot.mX;
    q.mY = rot.mY;
    q.mZ = rot.mZ;
    q.mW = rot.mW;
    fn_800A0810(at);
}

void Class_800A0484::fn_800A4B4C()
{
    unkF0 = getHeading(unkB8->getRotation());
}

void Class_800A0484::fn_800A4BA0(float dt, const ThingState& at, PadState* pad)
{
    if (unkBC != unkAC) {
        unkAC = (unkBC - unkAC) * dt * 4.0f + unkAC;
        unk118 = fn_800F5AE0_inline(Size2D(1.0f, 0.75f), unkAC * 0.017453292f * 0.5f);
    }
}

void Class_800A0484::fn_800A4C74(float dt, const ThingState& at, PadState* pad)
{
    unkC8 = fn_800A0344_inline(dt * 4.0f + unkC8, -3.1415927f, 3.1415927f);
    unkC0 = 0.0f;
    unkC4 = 3.0f;
    fn_800A2148(at, dt, pad, 0);
}

void Class_800A0484::fn_800A4D44(const Vec& at)
{
    unk9C = rotationFromDirection(at - mPosition, 0.0f);
    fn_800A0810(at);
}

int Class_800A0484::fn_800A4DE8(const Vec& from, const Vec& to, SweepHit* hit, int a)
{
    return fn_80149624((BoxTree*)g_sim->things, this, from, to, 0.0f, lbl_803BFE2C, lbl_803BFE2C, 0x140, hit);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header). This one
// has two such groups, one before the ground pitch (lbl_803BEAD0) and one after it.
int lbl_803BEAC4 = 0;
int lbl_803BEAC8 = 0;
int lbl_803BEACC = 0;
int lbl_803BEAD4 = 0;
int lbl_803BEAD8 = 0;
int lbl_803BEADC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
