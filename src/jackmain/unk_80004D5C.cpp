#line 2 "c:/ad/jack/src/jackmain/unk_80004D5C.cpp"
// A character's movement controller: it moves the character through the mover (the collision
// solve in jackmain/unk_80099B2C.cpp), snaps it to the ground, rides what it stands on (turning
// with it when that object moves) and picks animation variants. The class is abstract (its task
// has no update); the controllers of the player and the enemies derive from it. All names are
// placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/unk_80149CAC.h"
#include "elem/unk_801960B8_list.h"
#include "elem/bent/unk_8017CF2C.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80004D5C.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

int randomInt(int lo, int hi);  // random in [lo, hi)
unsigned long fn_800F4F2C(void* a);

Class_80004D5C::Class_80004D5C()
    : unk2C(0), unk34(0.0f, 0.0f, 0.0f), unk40(0.0f, 0.0f, 0.0f), unk4C(0.0f, 0.0f, 0.0f, 1.0f),
      unk70(0.0f, 0.0f, 1.0f), unk7C(0), unk80(0)
{
}

void Class_80004D5C::fn_80004E38()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 200 instructions differ
    // (ours has 6 fewer), starting before the call to fn_80149624.
    Class_800683D4* c = unk28;
    Vec from = c->mPosition + Vec(0.0f, 0.0f, 2.0f);
    Vec to = from - Vec(0.0f, 0.0f, 10.0f);
    Struct_800683D4_Params* p = c->unk134;
    float r = c->getRadius();
    SweepHit hit;
    if (fn_80149624((BoxTree*)g_sim->things, c, from, to, 0.0f, r, r * p->unkF8, 0x2010, &hit)) {
        unk2C = hit.mThing;
        unk40 = hit.mPoint;
        unk34 = unk2C.get()->worldToLocal(unk40);
        unk70 = hit.mNormal;
        Vec pos = from + (to - from) * hit.mTime;
        c->fn_800683D4(0.0f, pos, unk28->getRotation());
    }
}

// A character's position, by value (as in unk_800A4E94.cpp)
static inline Vec fn_800BE6BC_inline(const Class_800683D4* c)
{
    return c->mPosition;
}

void Class_80004D5C::fn_80005158(const Quat& rot)
{
    Class_800683D4* c = unk28;
    bool moved = false;
    if (unk2C.get() && (unk2C.get()->mFlags & 0x20000000)) {
        float h = c->getRadius() * c->unk134->unkF8;
        Vec p = unk2C.get()->localToWorld(unk34);
        if (p != unk40) {
            unk40 = p;
            c->fn_800683D4(0.0f, unk40 + Vec(0.0f, 0.0f, h), rot);
            moved = true;
        }
    }
    if (!moved) {
        c->fn_800683D4(0.0f, fn_800BE6BC_inline(unk28), rot);
    }
}

void Class_80004D5C::fn_80005318(const Quat& rot)
{
    if (unk28->unk134->unk118 == 0.0f && unk2C.get()) {
        fn_80005158(rot);
        return;
    }
    if (unk7C) {
        Class_8006BB78::unk0.set(0.0f, 0.0f, 0.0f);
        unk28->fn_8006B21C(0.0f, unk28->mPosition, 0, unk28->mPosition, rot);
    } else {
        Vec v(0.0f, 0.0f, 0.0f);
        Class_8006BB78::unk0.mZ -= 50.0f;
        fn_80005404(mManager->mScaledFrameTime, rot, v, 1, 1);
    }
}

int Class_80004D5C::fn_80005404(float t, const Quat& rot, const Vec& v, int a, int b)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 161 of 334 instructions differ (ours has 4 fewer), starting before the call
    // to __15Struct_80099B2C.
    Class_800683D4* c = unk28;
    float r = c->getRadius();
    float h = r * c->unk134->unkF8;
    Struct_80099B2C m;
    m.unk4 = r;
    m.unk8 = h;
    m.unk0 = unk28;
    m.unk1C = Class_8006BB78::unk0;
    m.unk10 = unk28->mPosition;
    m.unk28 = v;
    m.unkC = t;
    m.unk38 = 0;
    m.unk3C = unk2C.get();
    m.unk40 = unk40;
    m.unk4C = unk34;
    m.unk34 = b;
    Vec start = m.unk10;
    m.fn_80099B2C();
    Quat q = rot;
    if (m.unk3C) {
        if (m.unk3C->mFlags & 0x20000000) {
            if (unk2C.get() == m.unk3C) {
                Quat g = unk2C.get()->getRotation();
                Quat d = g * unk4C.inverse() * q;
                float s = fastRsqrt(d.lengthSquared());
                if (d.mW < 0.0f) {
                    s = -s;
                }
                q.set(d.mX * s, d.mY * s, d.mZ * s, d.mW * s);
            }
            unk4C = m.unk3C->getRotation();
        } else {
            unk4C = m.unk3C->getRotation();
        }
    }
    Class_8006BB78::unk0 = m.unk64;
    unk2C = m.unk3C;
    unk34 = m.unk4C;
    unk40 = m.unk40;
    unk70 = m.unk84.mNormal;
    unk5C = m.unk70;
    if (!a) {
        t = 0.0f;
    }
    c->fn_800683D4(t, m.unk58, q);
    if (unk2C.get()) {
        unk2C.get()->handleMessage(tempPtr(Struct_80004D5C_Msg(unk28, unk40, &unk5C)));
    }
    return m.unk168 ^ 1;
}

void Class_80004D5C::fn_8000593C(float t, float g, Struct_80099B2C* m, const Vec& pos, const Vec& v)
{
    // NON-MATCHING: largely different code; the original's stack frame is 0x30 bytes larger; the
    // original copies a struct field by field where ours copies words; 90 of 87 instructions differ
    // (ours has 1 fewer), starting before the call to Struct_80099B2C::fn_80099B2C.
    m->unk0 = unk28;
    m->unk4 = 0.5f;
    m->unk8 = 1.0f;
    m->unk34 = 0;
    m->unk10 = pos;
    m->unk1C = Class_8006BB78::unk0 - Vec(0.0f, 0.0f, t * g);
    m->unkC = t;
    m->unk28 = v;
    m->unk38 = 0;
    m->unk3C = 0;
    m->unk40 = Vec(0.0f, 0.0f, 0.0f);
    m->unk4C = Vec(0.0f, 0.0f, 0.0f);
    m->unk38 = 1;
    m->fn_80099B2C();
}

int Class_80004D5C::fn_80005A98(int anim, int keep)
{
    // NON-MATCHING: the two array tests after the switch load the element into r9 and index
    // with r0; the original the other way round.
    Struct_800683D4_Params* p = unk28->unk134;
    int lo;
    int hi;
    switch (anim) {
    case 1:
        lo = 1;
        hi = 7;
        break;
    case 0xC:
        lo = 0xC;
        hi = 0x1C;
        break;
    case 0x1D:
        lo = 0x1D;
        hi = 0x20;
        break;
    case 0x84:
        lo = 0x84;
        hi = 0x90;
        break;
    case 0x52:
        lo = 0x52;
        hi = 0x54;
        break;
    case 0x70:
        lo = 0x70;
        hi = 0x79;
        break;
    case 0x2A:
        return p->unk254[0x2A] ? 0x2A : 0x28;
    case 99:
        lo = 99;
        hi = 0x66;
        break;
    case 0xA5:
        lo = 0xA5;
        hi = 0xA7;
        break;
    case 0xCF:
        lo = 0xCF;
        hi = 0xD2;
        break;
    case 0xA2:
    case 0xA3:
        if (!p->unk254[anim]) {
            return 0xA1;
        }
    default:
        return anim;
    }
    int cur;
    if (keep && (cur = unk28->unk18C) >= lo && cur <= hi && p->unk254[cur]) {
        return cur;
    }
    if (!p->unk254[lo]) {
        lo++;
    }
    int n = lo;
    while (n <= hi && p->unk254[n]) {
        n++;
    }
    if (lo != n) {
        return randomInt(lo, n);
    }
    return anim;
}

void Class_80004D5C::fn_8000610C(int a)
{
    unk7C = a;
}

int Class_80004D5C::fn_80006114() const
{
    return unk7C;
}

Class_800683D4* Class_80004D5C::fn_8000611C() const
{
    return unk28;
}

Quat Class_80004D5C::fn_80006124() const
{
    return unk28->getRotation();
}

Vec Class_80004D5C::fn_8000616C() const
{
    return unk28->mPosition;
}

void* Class_80004D5C::fn_80006194() const
{
    return unk28->unk138;
}

void* Class_80004D5C::fn_800061A0()
{
    return unk28->unk138;
}

float Class_80004D5C::fn_800061AC() const
{
    return getHeading(unk28->getRotation());
}

Struct_800683D4_Params* Class_80004D5C::fn_800061F0() const
{
    return unk28->unk134;
}

int Class_80004D5C::fn_800061FC() const
{
    return unk28->unk18C;
}

Thing* Class_80004D5C::fn_80006208()
{
    return unk2C.get();
}

void Class_80004D5C::fn_80006220(Class_800683D4* c, const Struct_8006C170* desc)
{
    if (c) {
        setManager(c->Task::mManager);
        setPriority(5);
        unk80 = getManager()->mFrame;
    }
    unk28 = c;
}

float Class_80004D5C::fn_80006278() const
{
    return (unsigned long)(mManager->mFrame - unk80) * mManager->mScaledFrameTime;
}

void Class_80004D5C::fn_800062BC()
{
    fn_80005158(unk28->getRotation());
}

int Class_80004D5C::fn_80006310(const Quat& rot, const Vec& v, int a, int b)
{
    Class_8006BB78::unk0.mZ -= 50.0f;
    return fn_80005404(mManager->mScaledFrameTime, rot, v, a, b);
}

void Class_80004D5C::fn_80006350(Thing* o, const Vec& p, int x)
{
    if (o) {
        o->handleMessage(tempPtr(Struct_80004D5C_Msg(unk28, p, (const void*)x)));
    }
}

int Class_80004D5C::fn_800063C4() const
{
    if (!unk28->unk138) {
        return 1;
    }
    unsigned long f = fn_800F4F2C(unk28->unk138);
    unsigned long m = (f & 0x20) ? 0x40 : 0x10;
    if (f & m) {
        return 1;
    }
    if ((f & 0x1000)) {
        return 0;
    }
    return 1;
}

void Class_80004D5C::fn_80006428(int anim, int mode)
{
    unk28->fn_8006AEFC(anim, mode);
}

void Class_80004D5C::fn_8000644C(float speed)
{
    if (unk28->unk138) {
        unk28->unk138->fn_800F4E98(speed);
    }
}

// An animation id (the switch below is on an enum: its decision tree is the plain median one)
enum Enum_8000647C {};

float Class_80004D5C::fn_8000647C(float d, int anim) const
{
    switch ((Enum_8000647C)anim) {
    case 0x28:
    case 0x30:
        return d / (unk28->unk134->unk114 * unk28->unk144);
    case 0x2A:
    case 0x31:
        return d / (unk28->unk134->unk11C * unk28->unk144);
    }
    return 1.0f;
}

#include "elem/unk_static88.h"
