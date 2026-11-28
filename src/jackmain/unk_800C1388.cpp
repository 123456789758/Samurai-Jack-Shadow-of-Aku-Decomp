#line 2 "c:/ad/jack/src/jackmain/unk_800C1388.cpp"
// Projectiles (shuriken, arrows, the enemies' shots): a transform node that carries the effect and
// a task that moves it, homes in on a target, and hits characters or walls. All names are
// placeholders (see CLAUDE.md).
// NON-MATCHING: first draft (fn_v02 and fn_800C2528 come out deferred, so the timeout inlines the
// latter; the unit's .rodata also has an unreferenced "basic_string" after the 48 zero bytes)
#include <new>
#include <string.h>
#include <stdio.h>
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8006EC50.h"
#include "jackmain/unk_800C1388.h"
#include "jackmain/vecops.h"

extern "C" void PSMTX44Identity(float m[4][4]);
void fn_801952B0(Mat& m, const Vec& t);  // translation (elem/bent/unk_80194800.cpp)
Quat fn_800FCBB8(const Vec& dir, float roll);
float fn_8019412C(float lo, float hi);
unsigned long fn_8014949C(float r, Class_8017D3F8* tree, const Vec& p, Class_8017D3F8_Vec& out);
Class_80192DE8* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

class Class_8008A768;
extern Class_8008A768* lbl_803BEB90;  // the sword (its element is at 0x50)

// A hit message (type 3)
struct Struct_800C1388_Hit {
    Struct_800C1388_Hit(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
    {
        unk0 = 3;
        unk4 = from;
        unk8.unk0 = p.unk0;
        unk8.unk4 = p.unk4;
        unk8.unk8 = p.unk8;
        unk14 = amount;
        unk18 = kind;
        unk1C = a;
        unk20 = b;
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

Class_800C1388* fn_800C2FE0(float r, const Struct_800C2FE0* desc, Class_800683D4* owner,
                            const Struct_800C1388_At* at, const Vec* v, const Vec* a, int b)
{
    // NON-MATCHING: first draft
    return new Class_800C1388(r, desc, owner, at, v, a, b);
}

void Class_800C1388::fn_800C3050()
{
    unk54.fn_800FE3B8(1);
    unkA8 = 1;
}

int Class_800C1388::fn_800C308C(Class_800683D4* c)
{
    // NON-MATCHING: first draft
    if (!c->fn_8014A2D8()) {
        unk88 = 0;
        return 0;
    }
    unk88 = 1;
    unk8C = c;
    unk94 = c->unk7C;
    return 1;
}

Class_800C1388::Class_800C1388(float r, const Struct_800C2FE0* desc, Class_800683D4* owner,
                               const Struct_800C1388_At* at, const Vec* v, const Vec* a, int b)
    : Class_80191558(fn_80084FBC(), 5), unk20(*desc), unk4C(owner), unk60(*at), unk70(*v), unk7C(*a), unk88(0)
{
    // NON-MATCHING: first draft
    unkAC = b;
    unkB0 = r;
    unkB4 = 0.0f;
    unkA0 = 0;
    unkB8 = 0;
    unkA4 = 0.0f;
    unkA8 = 0;
}

void Class_800C1388::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    Struct_800FB90C id;
    id.fn_800FB868_inline2(unk60.unkC);
    Class_80107BB0_Vec4 cells;
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    out = cells;
}

void Class_800C1388::fn_800C1644(const char* fx, unsigned long flags, int frames)
{
    // NON-MATCHING: first draft
    unkA0 = frames != 0;
    if (frames) {
        unkA4 = frames * (1.0f / 60.0f);
    }
    Mat m;
    fn_800C3278(m);
    {
        // NON-MATCHING: the original loads the cell as a word (lwz 0x6c) and has 8 more bytes of
        // locals, as if the id came from an inline taking it as an unsigned long; the push then
        // keeps a null test the original doesn't have.
        Class_800FE1A0* e = fn_800C2E48();
        Struct_800FB90C id;
        id.fn_800FB868_inline2(unk60.unkC);
        Class_80107BB0_Vec4 cells;
        if (id.fn_800FB868_inline()) {
            cells.fn_80107BB0_inline2(id);
        }
        e->fn_800FE22C(fx, &cells, flags, this, &m, fn_80084FBC(), 5);
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

int Class_800C1388::fn_800C17CC(float r)
{
    // NON-MATCHING: first draft
    Class_8017D3F8_Vec found(0);
    int n = fn_8014949C(r, (Class_8017D3F8*)lbl_803C020C->things, unk60.unk0, found);
    if (n) {
        for (int i = 0; i < n; i++) {
            Class_800683D4* c = (Class_800683D4*)found.fn_80191A44_inline2()[i];
            if (c->fn_8014A2D8() && c != unk4C.operator->()) {
                unk88 = 1;
                unk8C = c;
                unk94 = c->unk7C;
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
    q.fn_8018E92C(v, r);
    return r;
}

void Class_800C1388::fn_800C19DC()
{
    // NON-MATCHING: first draft
    Vec d(0.0f, 0.0f, 0.0f);
    if (unk8C->unk88 & 4) {
        unk88 = 0;
        return;
    }
    float speed = fn_80194800_inline6(unk70.fn_80194800_inline2());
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
    Struct_800C1C2C_Touch(int type, Class_80149CAC* by, const Vec& at) : unk0(type), unk4(by), unk8(at) {}

    int unk0;
    Class_80149CAC* unk4;
    Vec unk8;
};

// Sword element (message 0x21)
struct Struct_800C1C2C_Element {
    Struct_800C1C2C_Element(int type, int a, int element) : unk0(type), unk4(a), unk8(element) {}

    int unk0;
    int unk4;
    int unk8;
};

int Class_800C1388::fn_800C1C2C(Struct_80149624_Hit* hit)
{
    // NON-MATCHING: first draft
    Class_80149CAC* thing = hit->unk3C;
    if (unkB4 > 0.0f) {
        float t;
        {
            Class_80149CAC* cam = (Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C();
            Vec d = cam->fn_8014A2F0() - unk60.unk0;
            float l = fn_vecops_inline(d, d);
            t = fn_800C1C2C_inline(l, 0.0f, 625.0f);
        }
        float s = 1.0f - t / 625.0f;
        Class_80149CAC* cam2 = (Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C();
        cam2->fn_8014A464(&Struct_800C1C2C_Shake(s * unkB4));
    }
    Class_800683D4* c = (Class_800683D4*)thing->fn_8014A2D8();
    if (c) {
        if (c == unk4C.operator->()) {
            return 0;
        }
        float damage = unk20.unk18;
        if (c->unk88 & 0x1000000) {
            if (unk20.unk20) {
                ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&Struct_800C1388_Msg(0x2A, unk4C.operator->()));
            }
            bool back = false;
            if (((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B860()) {
                unk70 = -unk70 + Vec(fn_8019412C(-1.0f, 1.0f), fn_8019412C(-1.0f, 1.0f), fn_8019412C(-1.0f, 1.0f));
                float f = 10.0f;
                if (unk4C.operator->()) {
                    f = unk4C->unk264;
                }
                unk20.unk18 = (int)(unk20.unk18 * f);
                unk4C.fn_801960B8_inline3((Class_800683D4*)lbl_803C020C->playerCritter);
                back = true;
            } else {
                fn_800C2620();
            }
            Struct_800C1388_Hit m(unk4C.operator->(), hit->unk0, unk20.unk1C, (int)damage, 0x20, 0);
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
            if (unk20.unk28) {
                ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&Struct_800C1388_Msg(0x2B, 0));
            }
            if (back) {
                return 0;
            }
        } else if (!c->unk134->unk1B4) {
            if (c->unk134->unk22C && c->fn_8006B860()) {
                unk70 = -unk70 * 0.25f + Vec(fn_8019412C(-50.0f, 50.0f), fn_8019412C(-50.0f, 50.0f), fn_8019412C(-50.0f, 50.0f));
                unk4C = c;
                Struct_800C1388_Hit m(unk4C.operator->(), hit->unk0, unk20.unk1C, 0, 0x20, 0);
                c->fn_8014A464(&m);
                return 0;
            }
            fn_800C2620();
            if (unk20.unk24) {
                if (strcmp(unk20.unk24, "star") && strcmp(unk20.unk24, "arrow")) {
                    ((Class_800683D4*)lbl_803C020C->playerCritter)
                        ->fn_8014A464(&Struct_800C1C2C_Element(0x21, 0, *(int*)((char*)lbl_803BEB90 + 0x50)));
                }
                Struct_800C1388_Hit m(unk4C.operator->(), hit->unk0, unk20.unk1C, (int)damage,
                                      *(int*)((char*)lbl_803BEB90 + 0x50) + 0x20, (int)unk20.unk24);
                c->fn_8014A464(&m);
            } else {
                Struct_800C1388_Hit m(unk4C.operator->(), hit->unk0, unk20.unk1C, (int)damage, 0x20, 0);
                c->fn_8014A464(&m);
            }
        }
    } else {
        if (hit->unk3C->fn_8014A2D8() || unkB8) {
            hit->unk3C->fn_8014A464(&Struct_800C1C2C_Touch(3, hit->unk3C, hit->unk0));
        }
        if (!(hit->unkC.unk8 <= 0.8f)) {
            fn_800C31E0();
        } else {
            fn_800C2528(hit->unkC);
        }
    }
    if (!unkAC) {
        fn_800C33D8();
    }
    return 1;
}

void Class_800C1388::fn_800C2528(const Vec& n)
{
    // NON-MATCHING: first draft
    Class_800FE1A0 e;
    Mat m;
    PSMTX44Identity(m.unk0);
    if (n.unk0 == 0.0f && n.unk4 == 0.0f && n.unk8 == 0.0f) {
        fn_800C3278(m);
    } else {
        fn_800FCBB8(n, 0.0f).fn_8018ED5C(m);
    }
    if (unk20.unk8) {
        Class_8006F59C::fn_8006F780(unk20.unk8, (const Struct_8006F56C*)&unk60, unk4C.operator->(), 0, m, unk20.unk18, unk20.unk1C, 1.0f, 1.0f)->fn_8006EC50();
    }
}

void Class_800C1388::fn_800C2620()
{
    // NON-MATCHING: first draft
    Class_800FE1A0 e;
    Mat m;
    fn_800C3278(m);
    const char* fx = unk20.unk4;
    Class_80107BB0_Vec4 cells;
    Struct_800FB90C id;
    id.fn_800FB868_inline2(unk60.unkC);
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    e.fn_800FE22C(fx, &cells, 3, 0, &m, fn_80084FBC(), 5);
}

void Class_800C1388::fn_800C2730()
{
    // NON-MATCHING: first draft
    Class_800FE1A0 e;
    Mat m;
    fn_800C3278(m);
    const char* fx = unk20.unk10;
    Class_80107BB0_Vec4 cells;
    Struct_800FB90C id;
    id.fn_800FB868_inline2(unk60.unkC);
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    e.fn_800FE22C(fx, &cells, 3, 0, &m, fn_80084FBC(), 5);
}

void Class_800C1388::fn_801916B8()
{
    // NON-MATCHING: first draft
    if (unk54.fn_800FE5E0()) {
        unkA8 = 1;
        return;
    }
    if (unkA8) {
        return;
    }
    if (unkA0) {
        unkA4 -= fn_80191558_inline5()->unk18;
        if (unkA4 < 0.0f) {
            fn_800C317C();
            return;
        }
    }
    if (unk88) {
        fn_800C19DC();
    }
    unk70 += unk7C * fn_80191558_inline5()->unk18;
    Vec to = unk60.unk0 + unk70 * fn_80191558_inline5()->unk18;
    Struct_80149624_Hit hit;
    int r;
    if (!unkAC) {
        r = fn_80149624(0.0f, unkB0, unkB0, (Class_8017D3F8*)lbl_803C020C->things, unk4C.operator->(), unk60.unk0,
                        to, 0x10, &hit);
        unk60.unk0 = to;
        fn_800C3328();
    } else {
        r = fn_80149624(0.0f, 2.0f, 2.0f, (Class_8017D3F8*)lbl_803C020C->things, unk4C.operator->(), unk60.unk0,
                        to, 0x10, &hit);
    }
    if (r) {
        unk60.unk0 = hit.unk0;
        if (fn_800C1C2C(&hit)) {
            return;
        }
    }
    fn_80191558_inline7(this);
}

void Class_800C1388::fn_800C317C()
{
    // NON-MATCHING: first draft
    printf("Timed out.\n");
    fn_800C2528(Vec(0.0f, 0.0f, 0.0f));
    fn_800C33D8();
}

void Class_800C1388::fn_800C31E0()
{
    // NON-MATCHING: first draft
    Class_800FE1A0 e;
    Mat m;
    fn_801952B0(m, unk60.unk0);
    if (unk20.unkC) {
        Class_8006F59C::fn_8006F780(unk20.unkC, (const Struct_8006F56C*)&unk60, unk4C.operator->(), 0, lbl_8038AE7C, unk20.unk18, unk20.unk1C, 1.0f, 1.0f)->fn_8006EC50();
    }
}

void Class_800C1388::fn_800C3278(Mat& m)
{
    // NON-MATCHING: first draft
    fn_801952B0(m, unk60.unk0);
    bool moving = false;
    if (unk70.unk0 != 0.0f || unk70.unk4 != 0.0f || unk70.unk8 != 0.0f) {
        moving = true;
    }
    if (moving) {
        fn_800FCBB8(unk70, 0.0f).fn_8018ED5C(m);
    }
}

void Class_800C1388::fn_800C3328()
{
    // NON-MATCHING: first draft
    Mat m;
    fn_800C3278(m);
    unk54.fn_800FE454(m);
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
