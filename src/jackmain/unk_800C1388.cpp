#line 2 "c:/ad/jack/src/jackmain/unk_800C1388.cpp"
// Projectiles (shuriken, arrows, the enemies' shots): a transform node that carries the effect and
// a task that moves it, homes in on a target, and hits characters or walls. All names are
// placeholders (see CLAUDE.md).
// NON-MATCHING: 5 of 37 functions still differ (each has a note). Also, fn_v02 and fn_800C2528 come
// out deferred, so the timeout inlines the latter.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdio.h>
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8006EC50.h"
#include "jackmain/unk_800C1388.h"
#include "jackmain/vecops.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Identity(float m[4][4]);
void makeTranslation(Mat& m, const Vec& t);  // translation (elem/bent/unk_80194800.cpp)
Quat rotationFromDirection(const Vec& dir, float roll);
float randomFloat(float lo, float hi);
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
TaskManager* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

class Class_8008A768;
extern Class_8008A768* lbl_803BEB90;  // the sword (its element is at 0x50)

// A hit message (type 3)
struct Struct_800C1388_Hit {
    Struct_800C1388_Hit(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), unk14(amount), unk18(kind), unk1C(a), unk20(b)
    {
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    float unk14;
    int unk18;  // damage
    int unk1C;
    int unk20;
};

// A message with only a type and a sender (0x2A: knocked down)
struct Struct_800C1388_Msg {
    Struct_800C1388_Msg(int type, Class_800683D4* from)
    {
        unk0 = type;
        unk4 = from;
    }

    int unk0;
    Class_800683D4* unk4;
};

Class_800C1388* fn_800C2FE0(const Struct_800C2FE0* desc, Class_800683D4* owner,
                            const Struct_800C1388_At* at, const Vec* v, const Vec* a, int b, float r)
{
    return new Class_800C1388(desc, owner, at, v, a, b, r);
}

void Class_800C1388::fn_800C3050()
{
    unk54.stop(1);
    unkA8 = 1;
}

int Class_800C1388::fn_800C308C(Class_800683D4* c)
{
    if (!c->asCritter()) {
        unk88 = 0;
        return 0;
    }
    unk88 = 1;
    unk8C = c;
    const Vec* p = &c->mPosition;
    unk94 = *p;
    return 1;
}

Class_800C1388::Class_800C1388(const Struct_800C2FE0* desc, Class_800683D4* owner,
                               const Struct_800C1388_At* at, const Vec* v, const Vec* a, int b, float r)
    : Task(fn_80084FBC(), 5), unk20(*desc), unk4C(owner), unk60(*at), unk70(*v), unk7C(*a), unk88(0)
{
    unkAC = b;
    unkA0 = 0;
    unkB0 = r;
    unkA4 = 0.0f;
    unkB4 = 0.0f;
    unkA8 = 0;
    unkB8 = 0;
}

void Class_800C1388::fn_v02(CellList& out)
{
    CellId id;
    id.set(unk60.unkC);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

void Class_800C1388::fn_800C1644(const char* fx, unsigned long flags, int frames)
{
    // NON-MATCHING: the list's storage address is computed into r30 directly in the original
    // (ours copies it from r11 after the constructor's store)
    unkA0 = frames != 0;
    if (frames) {
        unkA4 = frames * (1.0f / 60.0f);
    }
    Mat m;
    fn_800C3278(m);
    {
        EffectHandle* e = fn_800C2E48();
        CellId id;
        CellList cells;
        id.set(unk60.unkC);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        e->fn_800FE22C(fx, &cells, flags, this, &m, fn_80084FBC(), 5);
    }
    scheduleNextFrame(this);
}

int Class_800C1388::fn_800C17CC(float r)
{
    // NON-MATCHING: an if/else is laid out the other way round; 35 of 132 instructions differ (ours
    // has 12 fewer), starting before the call to __14Class_80191A44Ul.
    BoxTreeLeafVector found(0);
    int n = fn_8014949C((BoxTree*)g_sim->things, unk60.unk0, r, found);
    if (n) {
        for (int i = 0; i < n; i++) {
            Class_800683D4* c = (Class_800683D4*)found[i];
            if (c->asCritter() && c != unk4C.operator->()) {
                unk88 = 1;
                unk8C = c;
                unk94 = c->mPosition;
                return 1;
            }
        }
    }
    unk88 = 0;
    return 0;
}

static inline Vec fn_800C19DC_inline(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

void Class_800C1388::fn_800C19DC()
{
    Vec d(0.0f, 0.0f, 0.0f);
    if (unk8C->mFlags & 4) {
        unk88 = 0;
        return;
    }
    float speed = fastSqrt(unk70.lengthSquared());
    d = unk94 - unk60.unk0;
    Vec n;
    Quat q = (const Quat&)d;
    n = fn_800C19DC_inline(q, d);
    fn_vecops_inline2(n, 1.0f);
    unk70 += n;
    fn_vecops_inline2(unk70, speed);
}

static inline float fn_800C1C2C_inline(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// A camera shake (message 0x17)
struct Struct_800C1C2C_Shake {
    Struct_800C1C2C_Shake(float s)
    {
        unk0 = 0x17;
        unk4 = 0;
        unk8 = 0x3C;
        unkC = s;
    }

    int unk0;
    int unk4;
    int unk8;  // frames
    float unkC;
};

// What a hit tells something that isn't a character
struct Struct_800C1C2C_Touch {
    Struct_800C1C2C_Touch(int type, Thing* by, const Vec& at) : unk0(type), unk4(by), unk8(at) {}

    int unk0;
    Thing* unk4;
    Vec unk8;
};

// Sword element (message 0x21)
struct Struct_800C1C2C_Element {
    Struct_800C1C2C_Element(int type, int a, int element) : unk0(type), unk4(a), unk8(element) {}

    int unk0;
    int unk4;
    int unk8;
};

int Class_800C1388::fn_800C1C2C(SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 185 of 575 instructions differ
    // (ours has 8 fewer), starting before the call to CameraStack::top.
    Thing* thing = hit->mThing;
    if (unkB4 > 0.0f) {
        float t;
        {
            Thing* cam = (Thing*)g_sim->cameraStack->top();
            Vec d = cam->getCenter() - unk60.unk0;
            float l = fn_vecops_inline(d, d);
            t = fn_800C1C2C_inline(l, 0.0f, 625.0f);
        }
        float s = 1.0f - t / 625.0f;
        Thing* cam2 = (Thing*)g_sim->cameraStack->top();
        cam2->handleMessage(tempPtr(Struct_800C1C2C_Shake(s * unkB4)));
    }
    Class_800683D4* c = (Class_800683D4*)thing->asCritter();
    if (c) {
        if (c == unk4C.operator->()) {
            return 0;
        }
        float damage = unk20.unk18;
        if (c->mFlags & 0x1000000) {
            if (unk20.unk20) {
                ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_800C1388_Msg(0x2A, unk4C.operator->())));
            }
            bool back = false;
            if (((Class_800683D4*)g_sim->playerCritter)->fn_8006B860()) {
                unk70 = -unk70 + Vec(randomFloat(-1.0f, 1.0f), randomFloat(-1.0f, 1.0f), randomFloat(-1.0f, 1.0f));
                float f = 10.0f;
                if (unk4C.operator->()) {
                    f = unk4C->unk264;
                }
                unk20.unk18 = (int)(unk20.unk18 * f);
                unk4C.attach((Class_800683D4*)g_sim->playerCritter);
                back = true;
            } else {
                fn_800C2620();
            }
            Struct_800C1388_Hit m(unk4C.operator->(), hit->mPoint, unk20.unk1C, (int)damage, 0x20, 0);
            ((Class_800683D4*)g_sim->playerCritter)->handleMessage(&m);
            if (unk20.unk28) {
                ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_800C1388_Msg(0x2B, 0)));
            }
            if (back) {
                return 0;
            }
        } else if (!c->unk134->unk1B4) {
            if (c->unk134->unk22C && c->fn_8006B860()) {
                unk70 = -unk70 * 0.25f + Vec(randomFloat(-50.0f, 50.0f), randomFloat(-50.0f, 50.0f), randomFloat(-50.0f, 50.0f));
                unk4C = c;
                Struct_800C1388_Hit m(unk4C.operator->(), hit->mPoint, unk20.unk1C, 0, 0x20, 0);
                c->handleMessage(&m);
                return 0;
            }
            fn_800C2620();
            if (unk20.unk24) {
                if (strcmp(unk20.unk24, "star") && strcmp(unk20.unk24, "arrow")) {
                    ((Class_800683D4*)g_sim->playerCritter)
                        ->handleMessage(tempPtr(Struct_800C1C2C_Element(0x21, 0, *(int*)((char*)lbl_803BEB90 + 0x50))));
                }
                Struct_800C1388_Hit m(unk4C.operator->(), hit->mPoint, unk20.unk1C, (int)damage,
                                      *(int*)((char*)lbl_803BEB90 + 0x50) + 0x20, (int)unk20.unk24);
                c->handleMessage(&m);
            } else {
                Struct_800C1388_Hit m(unk4C.operator->(), hit->mPoint, unk20.unk1C, (int)damage, 0x20, 0);
                c->handleMessage(&m);
            }
        }
    } else {
        if (hit->mThing->asCritter() || unkB8) {
            hit->mThing->handleMessage(tempPtr(Struct_800C1C2C_Touch(3, hit->mThing, hit->mPoint)));
        }
        if (hit->mNormal.mZ <= 0.8f) {
            fn_800C2528(hit->mNormal);
        } else {
            fn_800C31E0();
        }
    }
    if (!unkAC) {
        fn_800C33D8();
    }
    return 1;
}

void Class_800C1388::fn_800C2528(const Vec& n)
{
    // NON-MATCHING: 30 of 62 instructions differ, starting before the call to __14Class_800FE1A0.
    EffectHandle e;
    Mat m;
    PSMTX44Identity(m.mValues);
    if (n.mX == 0.0f && n.mY == 0.0f && n.mZ == 0.0f) {
        fn_800C3278(m);
    } else {
        rotationFromDirection(n, 0.0f).toRotation(m);
    }
    if (unk20.unk8) {
        Class_8006F59C::fn_8006F780(unk20.unk8, (const Struct_8006F56C*)&unk60, unk4C.operator->(), 0, m, unk20.unk18, unk20.unk1C, 1.0f, 1.0f)->fn_8006EC50();
    }
}

void Class_800C1388::fn_800C2620()
{
    EffectHandle e;
    Mat m;
    fn_800C3278(m);
    const char* fx = unk20.unk4;
    CellId id;
    id.set(unk60.unkC);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    e.fn_800FE22C(fx, &cells, 3, 0, &m, fn_80084FBC(), 5);
}

void Class_800C1388::fn_800C2730()
{
    EffectHandle e;
    Mat m;
    fn_800C3278(m);
    const char* fx = unk20.unk10;
    CellId id;
    id.set(unk60.unkC);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    e.fn_800FE22C(fx, &cells, 3, 0, &m, fn_80084FBC(), 5);
}

void Class_800C1388::update()
{
    // NON-MATCHING: 25 of 186 instructions differ (ours has 6 fewer), starting before the call to
    // Class_800C1388::fn_800C19DC.
    if (unk54.isEmpty()) {
        unkA8 = 1;
        return;
    }
    if (unkA8) {
        return;
    }
    if (unkA0) {
        unkA4 -= getManager()->mScaledFrameTime;
        if (unkA4 < 0.0f) {
            fn_800C317C();
            return;
        }
    }
    if (unk88) {
        fn_800C19DC();
    }
    unk70 += unk7C * getManager()->mScaledFrameTime;
    Vec to = unk60.unk0 + unk70 * getManager()->mScaledFrameTime;
    SweepHit hit;
    int r;
    if (!unkAC) {
        r = fn_80149624((BoxTree*)g_sim->things, unk4C.operator->(), unk60.unk0, to, 0.0f, unkB0, unkB0, 0x10, &hit);
        unk60.unk0 = to;
        fn_800C3328();
    } else {
        r = fn_80149624((BoxTree*)g_sim->things, unk4C.operator->(), unk60.unk0, to, 0.0f, 2.0f, 2.0f, 0x10, &hit);
    }
    if (r) {
        unk60.unk0 = hit.mPoint;
        if (fn_800C1C2C(&hit)) {
            return;
        }
    }
    scheduleNextFrame(this);
}

void Class_800C1388::fn_800C317C()
{
    printf("Timed out.\n");
    fn_800C2528(Vec(0.0f, 0.0f, 0.0f));
    fn_800C33D8();
}

void Class_800C1388::fn_800C31E0()
{
    EffectHandle e;
    Mat m;
    makeTranslation(m, unk60.unk0);
    if (unk20.unkC) {
        Class_8006F59C::fn_8006F780(unk20.unkC, (const Struct_8006F56C*)&unk60, unk4C.operator->(), 0, g_identity, unk20.unk18, unk20.unk1C, 1.0f, 1.0f)->fn_8006EC50();
    }
}

void Class_800C1388::fn_800C3278(Mat& m)
{
    makeTranslation(m, unk60.unk0);
    if (unk70 != Vec(0.0f, 0.0f, 0.0f)) {
        rotationFromDirection(unk70, 0.0f).toRotation(m);
    }
}

void Class_800C1388::fn_800C3328()
{
    Mat m;
    fn_800C3278(m);
    unk54.setMatrix(m);
}

void Class_800C1388::fn_800C33D8()
{
    delete this;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BECE4 = 0;
int lbl_803BECE8 = 0;
int lbl_803BECEC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
