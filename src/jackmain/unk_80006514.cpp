#line 2 "c:/ad/jack/src/jackmain/unk_80006514.cpp"
// The enemies' behaviours (zombies, the shade, ants, the bat robots, the rokrakadon and its
// eyeballs): behaviour tasks of the AI controller, which run a step machine each frame, the
// factories that make them from the level's behaviour names and the message handlers. All
// names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/unk_80149624.h"
#include "elem/unk_801435C8.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "game/unk_8009F438.h"
#include "jackmain/unk_8006EC50.h"
#include "jackmain/unk_8003F26C.h"
#include "elem/unk_atof.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" long long OSGetTime(void);
class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
int fn_801941FC(int lo, int hi);    // random in [lo, hi)
unsigned long fn_801941C0(unsigned long n);  // random in [0, n)
float fn_8019412C(float lo, float hi);
float fn_8018F0B0(const Quat& a, const Quat& b);  // the angle between them
Struct_800FB90C fn_8014A850(Class_80149CAC* o);   // its cell
int fn_800D435C(Struct_800683D4_Params* p);       // its damage (jackmain/species.cpp)
class Class_800ECCE8;
Class_800ECCE8* fn_800ECCE8(const char* name);  // a path
void* fn_8000E418(const char* name, Class_8013EA5C* a);  // a 'node' resource
void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource
void fn_8000DA14(Class_80044144* ai);
void fn_8000DBAC(Class_80044144* ai, int a, int b);
void fn_8000DC50(Class_80044144* ai);
void fn_8000E018(Class_80044144* ai, const char* arg);
void fn_8000E154(Class_80044144* ai, const char* arg);
void fn_8000E324(Class_80044144* ai, const char* arg);

extern Vec4 lbl_80389154;
extern Vec4 lbl_80389164;

// A timer (elem/bent/timer.cpp)
class Class_80193504 {
public:
    Class_80193504() { unk0 = OSGetTime(); }
    float fn_80193504();  // seconds since it was set
    void fn_80193504_inline() { unk0 = OSGetTime(); }

    long long unk0;
};

// A path
class Class_800ECCE8 {
public:
    virtual int fn_v00();  // points
    virtual Struct_8009F438 fn_v01(int i);  // a point and its cell
};

// A hit message (type 3)
struct Struct_80006514_Msg {
    Struct_80006514_Msg(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b) : unk0(3), unk4(from), unk8(p), unk14(amount), unk18(kind), unk1C(a), unk20(b)
    {
        
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    float unk14;  // damage
    int unk18;
    int unk1C;
    int unk20;
};

int lbl_803BE2F8 = 0;  // the rokrakadon
int lbl_803BE2FC = 0;  // ants attacking
int lbl_803BE300 = 0;  // bat robots out
int lbl_803BE304 = 0;
int lbl_803BE308 = 0;  // the rokrakadon's eyes that are out
int lbl_803BE30C = 0;
extern Class_80193504 lbl_803BF980;

static inline float fn_80006514_inline4(const Vec& a, const Vec& b)  // squared distance
{
    return (a.unk0 - b.unk0) * (a.unk0 - b.unk0) + (a.unk4 - b.unk4) * (a.unk4 - b.unk4) +
           (a.unk8 - b.unk8) * (a.unk8 - b.unk8);
}

static inline Class_800683D4* fn_80006514_inline()  // the player
{
    return (Class_800683D4*)lbl_803C020C->playerCritter;
}

// Plays the character's explosion (or break) effect where it is and hides it
static inline void fn_80006514_inline2(Class_800FE1A0& fx, Class_800683D4* c, const char* fmt)
{
    Vec pos = c->unk7C;
    char name[256];
    sprintf(name, fmt, (const char*)c->unk134);
    Mat m;
    if (fn_8000E418(name, 0)) {
        pos.unk8 -= c->fn_8014A3BC() * c->unk134->unkF8;
        c->fn_8014A354().fn_8018EDFC(pos, m);
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
    } else {
        c->fn_8014A354().fn_8018EDFC(pos, m);
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
    }
}

class Class_80006514 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
    Vec unk1C;  // its direction
    Vec unk28;
    Class_800FE1A0 unk34;
};

int Class_80006514::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x60 bytes smaller; 81 of 643 instructions
    // differ, starting before the call to Class_800683D4::fn_8006AEFC.
    Class_80044144* const ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(2, 2);
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        c->fn_8006AEFC(3, 2);
        unk14++;
        return 0;
    case 3:
        ai->fn_80047E8C(unk18 - 2.0f);
        unk14++;
        return 0;
    case 4:
        ai->unk7C = 1;
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 5:
        c->fn_8006AEFC(0x9E, 4);
        unk14++;
        return 0;
    case 6:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 7: {
        Vec p = c->fn_8014A8DC(Vec(0.0f, 0.0f, c->unk144 * -2.0f));
        c->fn_800683D4(0.0f, p, c->fn_8014A354());
        c->fn_8006AEFC(0xA1, 3);
        unk14++;
    }
    case 8: {
        float pz = fn_80006514_inline()->unk7C.unk8;
        float cz = c->unk7C.unk8;
        float z = pz - cz + fn_801941FC(0, 10) / 10.0f;
        Vec p = c->fn_8014A8DC(Vec(0.0f, 0.0f, z));
        ai->fn_8004A098(5.0f, 1.0f, p, 0);
        unk14++;
        return 0;
    }
    case 9:
        ai->fn_80047CFC(fn_801941FC(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 10:
        c->fn_8006AEFC(0xA3, 4);
        unk14++;
    case 11:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 12: {
        ai->fn_801847B0();
        c->fn_8006AEFC(0x2A, 2);
        unk1C = fn_80006514_inline()->unk7C - c->unk7C;
        fn_vecops_inline2(unk1C, 2000.0f);
        Vec to = c->unk7C + unk1C;
        ai->fn_80049FC4(c->unk134->unk118, 1.0f, to, 0);
        unk14++;
        return 2;
    }
    case 13: {
        unk1C.unk8 = 0.0f;
        fn_vecops_inline2(unk1C, 0.5f);
        Struct_80149624_Hit hit;
        Vec to = c->unk7C + unk1C;
        if (fn_800476E4(c, c->fn_8014A3BC(), c->unk7C, to, &hit, 0x10) == 0) {
            if (fn_vecops_inline3(unk28, c->unk7C) >= (c->unk134->unk110 / 120.0f)) {
                unk28 = c->unk7C;
                return 3;
            }
        }
        unk14++;
        return 3;
    }
    case 14:
        ai->fn_801847B0();
        fn_80006514_inline2(unk34, c, "characters/%s/fx/fx_explode");
        c->fn_8006BBD4(0, 0);
        unk14++;
    case 15: {  // hits the player if it is close, then (case 16) removes the character
        Class_800683D4* p = fn_80006514_inline();
        float d = fn_vecops_inline3(c->unk7C, p->unk7C);
        if (d < 4.0f && 99 != p->unk18C && 0x57 != p->unk18C && !p->unk1B8) {
            p->fn_8014A464(&Struct_80006514_Msg(c, c->unk7C, 0.4f, fn_800D435C(unkC->unk28->unk134), 0x40, 0));
            unk14++;
            return 3;
        }
    }
    case 16:
        c->fn_v22(1);
        return 1;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

class Class_80006F20 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
};

int Class_80006F20::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(2, 2);
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        c->fn_8006AEFC(3, 2);
        unk14++;
        return 0;
    case 3:
        ai->fn_80047CFC(fn_801941FC(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 4:
        ai->unk7C = 1;
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 5:
        c->fn_8006AEFC(0x9E, 4);
        unk14++;
        return 0;
    case 6:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 7: {
        Vec p = c->fn_8014A8DC(Vec(0.0f, 0.0f, c->unk144 * -2.0f));
        c->fn_800683D4(0.0f, p, c->fn_8014A354());
        c->fn_8006AEFC(0xA1, 3);
        unk14++;
    }
    case 8: {
        float pz = fn_80006514_inline()->unk7C.unk8;
        float cz = c->unk7C.unk8;
        float z = pz - cz + fn_801941FC(0, 10) / 10.0f;
        Vec p = c->fn_8014A8DC(Vec(0.0f, 0.0f, z));
        ai->fn_8004A098(5.0f, 1.0f, p, 0);
        unk14++;
        return 0;
    }
    case 9:
        ai->fn_80047CFC(fn_801941FC(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 10:
        ai->fn_800481B0(30.0f, 0x91);
        unk14++;
        return 2;
    case 11:
        fn_8000DA14(ai);
        unk14++;
        return 2;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

class Class_80007258 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
    Vec unk1C;  // its direction
    int unk28;
    Class_800FE1A0 unk2C;
};

int Class_80007258::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x60 bytes smaller; 87 of 538 instructions differ
    // (ours has 2 fewer), starting before the call to Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* const c = ai->unk28;
    switch (unk14) {
    case 0:
        unk28 = 0;
        ai->unk7C = 1;
        c->fn_8006AEFC(0xA1, 2);
        fn_8000DA14(ai);
        unk14++;
        return 2;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 3:
        unk1C = fn_80006514_inline()->unk7C - c->unk7C;
        unk14++;
    case 4: {
        ai->fn_801847B0();
        Vec d = unk1C;
        fn_vecops_inline2(d, 10.0f);
        Vec l = c->fn_8014A8BC(d);
        l.unk0 += fn_801941FC(-1000, 1001) / 900.0f;
        l.unk8 += fn_801941FC(-1000, 1001) / 900.0f;
        d = c->fn_8014A8DC(l);
        Vec to = c->unk7C + d;
        ai->fn_80049FC4(c->unk134->unk118, 1.0f, to, 0);
        unk14++;
        return 2;
    }
    case 5: {
        if (300 < ++unk28) {
            unk14++;
            return 3;
        }
        Vec d(unk1C.unk0, unk1C.unk4, 0.0f);
        fn_vecops_inline2(d, 0.5f);
        Struct_80149624_Hit hit;
        Vec to = c->unk7C + d;
        if (!fn_800476E4(c, c->fn_8014A3BC(), c->unk7C, to, &hit, 0x10)) {
            unk14 = 4;
            return 3;
        }
        unk14++;
        return 3;
    }
    case 6:
        ai->fn_801847B0();
        fn_80006514_inline2(unk2C, c, "characters/%s/fx/fx_break");
        c->fn_8006BBD4(0, 0);
        unk14++;
    case 7: {  // hits the player if it is close, then (case 8) removes the character
        Class_800683D4* p = fn_80006514_inline();
        float d = fn_vecops_inline3(c->unk7C, p->unk7C);
        if (d < 5.0f && 99 != p->unk18C && 0x57 != p->unk18C && !p->unk1B8) {
            p->fn_8014A464(&Struct_80006514_Msg(c, c->unk7C, 0.4f, fn_800D435C(unkC->unk28->unk134), 0x40, 0));
            unk14++;
            return 3;
        }
    }
    case 8:
        c->fn_v22(1);
        return 1;
    }
    return 3;
}

class Class_80007AC0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
};

int Class_80007AC0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->unk7C = 1;
        c->fn_8006AEFC(0xA1, 2);
        unk14++;
        return 3;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2:
        ai->fn_800481B0(30.0f, 0xA1);
        unk14++;
        return 2;
    case 3:
        fn_8000DA14(ai);
        unk14++;
        return 2;
    }
    return 1;
}

class Class_80007B94 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
};

int Class_80007B94::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->unk7C = 1;
        c->fn_8006AEFC(0xA1, 2);
        unk14++;
        return 0;
    case 1: {
        Vec p = c->fn_8014A8DC(Vec((float)(fn_801941FC(-5, 5)), (float)(20.0f / c->unk134->unk100 + fn_801941FC(0, 5) / c->unk134->unk100), fn_801941FC(-3, 3)));
        ai->fn_8004A098(15.0f, 1.0f, p, 0);
        unk14++;
        return 3;
    }
    case 2:
        ai->fn_80047CFC(0xF, 0);
        unk14++;
        return 0;
    case 3: {
        Struct_80149624_Hit hit;
        Vec to = c->unk7C + Vec(0.0f, 0.0f, -100.0f);
        fn_800476E4(c, 0.3f, c->unk7C, to, &hit, 0x10);
        hit.unk0.unk8 += fn_801941FC(0, 0x14) / 10.0f;
        ai->fn_8004A098(3.0f, 0.3f, hit.unk0, 0);
        unk14++;
        return 2;
    }
    case 4:
        ai->fn_80047CFC(fn_801941FC(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 5:
        ai->fn_800481B0(30.0f, 0x91);
        unk14++;
        return 2;
    case 6:
        fn_8000DA14(ai);
        unk14++;
        return 2;
    }
    return 3;
}

class Class_80007EC0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
    Vec unk1C;  // its direction
    Vec unk28;  // where it is
    float unk34;  // its highest point
};

int Class_80007EC0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80047CFC(fn_801941FC(0x78, 0xF0), 0);
        unk14++;
        return 0;
    case 1:
        unk28 = c->unk7C;
        unk1C = Vec(0.0f, 0.0f, 0.0f);
        unk1C.unk0 += fn_8019412C(-2.0f, 2.0f);
        unk1C.unk4 += fn_8019412C(-2.0f, 2.0f);
        unk1C.unk8 += fn_8019412C(-2.0f, 2.0f);
        if (unk28.unk8 + unk1C.unk8 > unk34) {
            unk1C.unk8 = unk34 - fn_8019412C(0.0f, 2.0f);
        }
        unk14++;
    case 2: {
        Struct_80149624_Hit hit;
        const Vec& a = unk28;
        Vec to = a + unk1C;
        if (!fn_800476E4(c, c->fn_8014A3BC(), unk28, to, &hit, 0x10)) {
            unk14 = 4;
        } else {
            unk14 = 1;
        }
        return 3;
    }
    case 3: {
        Vec d = -unk1C;
        fn_vecops_inline2(d, 0.25f);
        Vec to = unk28 + d;
        ai->fn_80049FC4(c->unk134->unk110, 1.0f, to, 1);
        unk14++;
        return 0;
    }
    case 4:
        fn_vecops_inline2(unk1C, 2.0f);
        ai->fn_80049FC4(2.0f, 1.0f, unk28 + unk1C, 0);
        unk14 = 0;
        return 0;
    case 5: {
        Vec d = -unk1C;
        fn_vecops_inline2(d, 0.25f);
        Vec to = unk28 + d;
        ai->fn_80049FC4(c->unk134->unk110, 1.0f, to, 1);
        unk14 = 0;
        return 0;
    }
    }
    return 3;
}

// The zombies' weapon hit
// A bone's position, by value (as in unk_8000E52C.cpp)
static inline Vec fn_8000EBC8_inline(Class_800683D4* c, int a)
{
    const Struct_80086B44_Res& r = c->unk288->fn_80087250(a);
    return r.fn_80086B44_inline();
}

static void fn_800083AC(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    Vec pos = fn_8000EBC8_inline(c, a);
    Class_800683D4* p = fn_80006514_inline();
    hit->unk3C->fn_8014A2D8();
    Class_800683D4* o = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
    if (o == p) {
        if (o->fn_8006B860()) {
            c->fn_8006AEFC(0xAC, 4);
        }
        int damage = fn_800D435C(c->unk134);
        o->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 0.0f, damage, -1, 0));
    }
}

// A zombie
class Class_800084EC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);

    int unk14;  // step
    float unk18;
    float unk1C;  // its angle
};

int Class_800084EC::fn_801849B8()
{
    // NON-MATCHING: 172 of 702 instructions differ, starting before the call to strlen.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_80006514_inline();
    Class_800683D4* c = ai->unk28;
    if (!c->unk288) {
        Class_80086B44* w = new Class_80086B44(ai->unk28, fn_800083AC);
        w->unk2A8[9] = "m_Swordtip";
        w->unk2A8[3] = "m_hand_r";
    }
    switch (unk14) {
    case 0:
        ai->fn_801847B0();
        ai->fn_800478DC(2);
        unk14 = 1;
        return 3;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14 = 3;
        return 0;
    case 2: {
        Vec d(cosf(unk1C * 0.017453292f), sinf(unk1C * 0.017453292f), 0.0f);
        fn_vecops_inline2(d, 5.0f);
        Vec mid = (p->unk7C + c->unk7C) / 2.0f;
        d = mid + d;
        c->fn_8006AEFC(0x28, 2);
        ai->fn_800494D0(c->unk134->unk118, 1.0f / 2.0f, d, 1);
        unk14 = 3;
        return 0;
    }
    case 3: {
        Vec d = p->unk7C - c->unk7C;
        float dist = fn_80194800_inline6(d.fn_80194800_inline2());
        if (5.0f > dist) {
            c->fn_8006AEFC(0x28, 2);
            fn_vecops_inline2(d, unkC->unk28->unk134->unk110);
            c->unk138->fn_800F4E98(c->unk134->unk114);
            Struct_80149624_Hit hit;
            if (fn_800476E4(c, 0.1f, c->unk7C, p->unk7C, &hit, 0x10) && hit.unk3C != p) {
                unk14 = 2;
            }
        } else {
            c->fn_8006AEFC(0x2A, 2);
            fn_vecops_inline2(d, unkC->unk28->unk134->unk118);
            c->unk138->fn_800F4E98(c->unk134->unk11C);
        }
        int done;
        const Quat& q = unkC->fn_80044144_inline(c->fn_8014A354(), d, &done);
        d = c->fn_8014A8DC(Vec(0.0f, 1.0f, 0.0f)) - c->unk7C;
        fn_vecops_inline2(d, c->unk134->unk118);
        ai->Class_8006BB78::unk0 = d;
        ai->fn_80006310(q, d, 1, 0);
        if (!(3.0f <= dist)) {
            c->unk288->fn_800871B4(-1);
            if ((int)fn_801941C0(100) > 0x32) {
                fn_8003AD98(1.0f, ai, "att_comboa", fn_801941C0(2) + 1, 1);
            } else {
                fn_8003AD98(1.0f, ai, "att_combob", fn_801941C0(3) + 1, 1);
            }
            unk14 = 5;
            return 0;
        }
        if (dist > 15.0f) {
            unk14 = 0;
        }
        return 3;
    }
    case 5:
        c->fn_8006AEFC(1, 4);
        ai->fn_80047CFC(fn_801941FC(0x32, 100), 0);
        unk14 = 3;
        return 0;
    default:
        return 3;
    }
    unk14 = 3;
    return 0;
}

class Class_80008FE4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    int unk18;
    int unk1C;
    int unk20;
};

int Class_80008FE4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    float reach = c->unk134->unk12C;
    int wait;
    switch (unk14) {
    case 0:
        ai->fn_800483F8(2.0f, unk1C, 1);
        unk14++;
        return 2;
    case 1:
        ai->fn_80047E8C(reach + 2.0f);
        unk14++;
        return 0;
    case 2:
        if (fabsf(fn_8018F0B0(c->fn_8014A354(), fn_80006514_inline()->fn_8014A354())) < 1.6) {
            ai->fn_801847B0();
            fn_8000DC50(ai);
            unk14++;
            return 2;
        }
        unk14 = 6;
        return 3;
    case 3:
        wait = 0x1E;
        ai->fn_80047DC0(0xF, wait);
        unk14++;
        return 0;
    case 4: {
        Vec d = fn_80006514_inline()->unk7C - c->unk7C;
        fn_vecops_inline2(d, 1.3f);
        Vec to = c->unk7C + d;
        ai->fn_80049FC4(c->unk134->unk110, 0.2f, to, 0);
        unk14++;
        return 2;
    }
    case 5:
        ai->fn_80048110(0x87, 1);
        unk14 = 9;
        return 3;
    case 6:
        ai->fn_80047E8C(reach);
        unk14++;
        return 0;
    case 7:
        ai->fn_801847B0();
        fn_8000DC50(ai);
        unk14++;
        return 2;
    case 8:
        if (fn_801941FC(-1, 1) != 0) {
            ai->fn_80048110(0x85, 1);
        } else {
            ai->fn_80048110(0x86, 1);
        }
        unk14 = 10;
        return 3;
    case 9:
        fn_8000DC50(ai);
        unk14++;
        return 2;
    case 10:
        ai->fn_800478DC(0x91);
        unk14++;
        return 3;
    case 11:
        wait = 0x3C;
        ai->fn_80047DC0(0xF, wait);
        unk14++;
        return 0;
    case 12:
        if (fn_vecops_inline3(c->unk7C, fn_80006514_inline()->unk7C) <= reach) {
            unk14 = 2;
        } else {
            unk14 = 0;
        }
        return 3;
    }
    return 3;
}

void fn_8000DBAC(Class_80044144* ai, int a, int b)
{
    Class_80008FE4* t = new Class_80008FE4;
    t->unk1C = a;
    t->unk20 = b;
    t->unk14 = 0;
    t->unk18 = 0;
    ai->fn_8004E558(t);
}

class Class_800093D0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    int unk18;  // frames left
};

int Class_800093D0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (c->fn_8006B860()) {
            if ((unsigned long)(c->unk18C - 0x85) > 2) {
                ai->fn_801847B0();
                c->unk1B8 = 1;
                unk18 = fn_801941FC(0x3C, 0xB4);
                unk14++;
            } else {
                c->unk1B8 = 0;
                return 3;
            }
        } else {
            c->unk1B8 = 0;
            return 3;
        }
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2:
        ai->fn_800478DC(ai->fn_80005A98(0x52, 1));
        unk14++;
        return 3;
    case 3:
        if (c->unk18C == 0xAC) {
            unk14 = 2;
        }
        if (fn_vecops_inline3(c->unk7C, fn_80006514_inline()->unk7C) > c->unk134->unk12C + 2.0f) {
            c->fn_8006B858(0);
        }
        if (--unk18 < 0) {
            c->fn_8006B858(0);
        }
        if (!c->fn_8006B860()) {
            c->unk1B8 = 0;
            fn_8000DBAC(ai, 0x2A, 0x86);
            unk14 = 0;
            return 1;
        }
        break;
    }
    return 3;
}

// The zombies' messages
static void fn_80009610(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 0x1D:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(1);
        }
        break;
    case 0x1E:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(0);
        }
        break;
    case 3:
        if (!c->fn_8006B860() || msg[7] == 2) {
            if (!c->unk1B8) {
                c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
                c->fn_8006B444(((const float*)msg)[5]);
                if (!c->unk22C && !(c->unk88 & 0x1000000)) {
                    ai->fn_801847B0();
                    ai->fn_80046098();
                    return;
                }
            } else {
                c->fn_8006B444(((const float*)msg)[5] * 0.25f);
            }
            fn_8004A328(ai, 0);
        } else {
            fn_8003AAAC(ai, ai->fn_80005A98(0xCF, 0), 5, 1.0f);
        }
        break;
    }
}

// The shade
class Class_80009C40 : public Class_8000E4D0 {
public:
    virtual ~Class_80009C40();
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
    Class_801452A8* unk1C;  // its scream
    void* unk20;
};

// Makes the shade's behaviour, with a scream for the shade itself
static void fn_800097A0(Class_80044144* ai, const char* arg)
{
    Class_80009C40* t = new Class_80009C40;
    t->unk14 = 0;
    t->unk1C = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 7.0f;
    }
    if (strcmp((const char*)ai->unk28->unk134, "shade") == 0) {
        std::string name;
        if (fn_801941C0(3) == 1) {
            name = "characters/shade/sounds/scream";
        } else {
            name = "characters/shade/sounds/scream_1";
        }
        t->unk20 = fn_8000E4A4(name.c_str(), 0);
        if (t->unk20) {
            t->unk1C = fn_8014458C((const Struct_801500D4_Data*)t->unk20, 0x20, 0);
        }
    }
    ai->fn_8004E558(t);
}

int Class_80009C40::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 161 of 516 instructions differ,
    // starting before the call to Class_80044144::fn_80047944.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_80006514_inline();
    Class_800683D4* c = ai->unk28;
    if (!c->unk17C.unk0) {
        return 1;
    }
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        c->unk224 = 0.0f;
        unk14 = 1;
        ai->unk7C = 1;
        return 2;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14 = 2;
        return 0;
    case 7:
        ai->fn_80047CFC(fn_801941FC(0x78, 600), 0);
        unk14 = 2;
        return 0;
    case 2: {
        float a = fn_801941FC(0, 0x168);
        Vec d(cosf(a), sinf(a), 0.0f);
        d = d * fn_801941FC(3, 7);
        d[2] = fn_801941C0(0x32) / 20.0f;
        float m;
        if (0.0 < d[2]) {
            m = 2.5f;
            if (d[2] < 2.5f) {
                m = d[2];
            }
        } else {
            m = 0.0f;
        }
        d[2] = m;
        d = p->unk7C + d;
        Struct_80149624_Hit hit;
        if (fn_80047740(d, 0.1f, p->unk7C, &hit)) {
            d = hit.unk0;
        }
        int done = 0;
        Quat q = unkC->fn_80044144_inline2(c->fn_8014A354(), fn_80006514_inline()->unk7C - d, &done);
        c->fn_800683D4(0.0f, d, q);
        unk14 = 4;
        return 0;
    }
    case 3: {
        Vec d = c->unk7C - p->unk7C;
        d.unk0 += fn_801941FC(-0x46, 0x46) / 6.0f;
        d.unk4 += fn_801941FC(-0x46, 0x46) / 6.0f;
        d[2] += fn_801941FC(0, 0x1E) / 12.0f;
        d = fn_80006514_inline()->unk7C - d;
        c->fn_8006AEFC(0x2A, 2);
        ai->fn_8004A098(c->unk134->unk118, 1.0f, d, 0);
        unk14 = 8;
        return 2;
    }
    case 4:
        ai->fn_800489D8(c->unk134->unk1D8, 0.8f);
        unk14 = 5;
        return 2;
    case 5: {
        Vec d = p->unk7C - c->unk7C;
        int done = 0;
        Quat q = unkC->fn_80044144_inline3(0.5f, c->fn_8014A354(), d, &done);
        c->fn_800683D4(lbl_803C020C->scheduler->unk18, c->unk7C, q);
        if (!done) {
            return 3;
        }
        c->fn_8006AEFC(0x86, 4);
        if (unk1C) {
            if (unk1C->fn_80144954()) {
                unk1C->fn_80144AD0(c->unk7C);
            }
            if (!unk1C->fn_80144B7C()) {
                unk1C->fn_80144B28();
            }
        }
        unk14 = 6;
        return 0;
    }
    case 6: {
        int done = ai->fn_800063C4();
        if (done) {
            unk14 = 0xB;
        } else {
            Vec d = fn_80006514_inline()->unk7C - c->unk7C;
            Quat q = unkC->fn_80044144_inline3(0.5f, c->fn_8014A354(), d, &done);
            c->fn_800683D4(lbl_803C020C->scheduler->unk18, c->unk7C, q);
        }
        return 3;
    }
    case 11:
        ai->fn_800416E4(0);
        unk14 = 0xC;
        return 0;
    case 8:
        ai->fn_800489D8(c->unk134->unk1D8, 0.6f);
        unk14 = 0xC;
        return 0;
    case 12:
        ai->fn_80048ACC(c->unk134->unk1D8, 0.0f);
        unk14 = 0xD;
        return 0;
    case 13:
        ai->fn_801847B0();
        unk14 = 2;
        return 0;
    default:
        return 3;
    }
    unk14 = 2;
    return 0;
}

class Class_8000A450 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
};

int Class_8000A450::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        c->unk224 = 0.0f;
        ai->unk7C = 1;
        unk14 = 1;
        return 2;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14 = 2;
        return 3;
    case 2:
        ai->fn_80048680(unk18, 1, 1);
        unk14 = 3;
        return 2;
    case 3:
        ai->fn_80047DC0(0x78, 0x1E0);
        unk14 = 4;
        return 0;
    case 4:
        ai->fn_800489D8(c->unk134->unk1D8, 0.5f);
        unk14 = 5;
        return 2;
    case 5:
        ai->fn_80047DC0(300, 600);
        unk14 = 6;
        return 0;
    case 6:
        ai->fn_801847B0();
        ai->fn_80049798(0.0f, 1);
        c->fn_8006AEFC(0x85, 4);
        unk14 = 7;
        return 0;
    case 7:
        ai->fn_80049D84();
        unk14 = 8;
        return 0;
    case 8:
        ai->fn_801847B0();
        ai->fn_800416E4(0);
        unk14 = 9;
        return 0;
    case 9:
        ai->fn_801847B0();
        unk14 = 2;
        return 0;
    }
    return 3;
}

// The ants' bite
static void fn_8000A624(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    Vec pos = fn_8000EBC8_inline(c, a);
    Class_800683D4* p = fn_80006514_inline();
    hit->unk3C->fn_8014A2D8();
    Class_800683D4* o = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
    if (o == p && (unsigned long)(o->unk18C - 0x70) > 9) {
        int damage = fn_800D435C(c->unk134);
        o->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 0.0f, damage, -1, 0));
    }
}

// An ant
class Class_8000A758 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
    int unk1C;
    int unk20;
    Class_80193504 unk28;
};

int Class_8000A758::fn_801849B8()
{
    // NON-MATCHING: 59 of 875 instructions differ (ours has 5 fewer), starting before the call to
    // Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_80006514_inline();
    Class_800683D4* c = ai->unk28;
    if (lbl_803BF980.fn_80193504() > 4.0f) {
        if (lbl_803BE2FC > 0) {
            lbl_803BE2FC--;
        }
        lbl_803BF980.fn_80193504_inline();
    }
    if (!ai->unk28->unk288) {
        Class_80086B44* w = new Class_80086B44(ai->unk28, fn_8000A624);
        w->unk2A8[13] = "L_drill_bit";
    }
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk20 = 0xF0;
        unk14++;
        return 0;
    case 2: {
        Class_800683D4* me = unkC->unk28;
        Vec d = p->unk7C - me->unk7C;
        float dist = fn_80194800_inline6(d.fn_80194800_inline2());
        if (dist < 5.0f) {
            c->fn_8006AEFC(0x28, 2);
            fn_vecops_inline2(d, unkC->unk28->unk134->unk110);
            c->unk138->fn_800F4E98(c->unk134->unk114);
        } else {
            c->fn_8006AEFC(0x2A, 2);
            fn_vecops_inline2(d, unkC->unk28->unk134->unk118);
            c->unk138->fn_800F4E98(c->unk134->unk11C);
        }
        int done;
        Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), d, &done);
        ai->Class_8006BB78::unk0 = d;
        if (unk20 < 1) {
            unk14 = 0xC;
            return 3;
        }
        unk20--;
        if (ai->fn_80006310(q, d, 1, 0)) {
            unk14 = 0xC;
            break;
        }
        if (dist < 2.0f) {
            ai->fn_80049644(Vec(p->unk7C));
            unk14 = 4;
            unk1C = 1;
            unk28.fn_80193504_inline();
            return 0;
        }
        if (12.0f > dist) {
            Struct_80149624_Hit hit;
            if (fn_800476E4(c, 0.1f, c->unk7C, fn_80006514_inline()->unk7C, &hit, 0x10) &&
                hit.unk3C != fn_80006514_inline()) {
                unk14 = 0xC;
                break;
            }
            unk14 = 7;
        } else {
            if (dist > 20.0f) {
                unk14 = 0;
            }
        }
        break;
    }
    case 4: {
        if (p->unk1B8) {
            unk14 = 8;
        }
        Struct_80149624_Hit hit;
        Class_800683D4* me = unkC->unk28;
        if (fn_800476E4(me, 0.15f, me->unk7C, p->unk7C, &hit, 0x10) && hit.unk3C != p) {
            unk14 = 8;
        }
        c->fn_8006AEFC(0x85, 4);
        unk14 = 5;
    }
    case 5: {
        if (c->unk288) {
            c->unk288->fn_80086D70(-1, 0);
        }
        long long t = OSGetTime() - unk28.unk0;
        if (t % 30 < 5) {
            c->unk288->fn_800871B4(-1);
        }
        if (ai->fn_800063C4()) {
            unk14 = 8;
        }
        return 3;
    }
    case 7:
        if (fn_801941C0(5) == 1 || lbl_803BE2FC >= 3) {
            unk14 = 3;
            c->fn_8006AEFC(0x83, 4);
            return 3;
        }
        if (fn_801941C0(9) == 1) {
            unk14 = 2;
            return 3;
        }
        ai->fn_80049B38(7.0f, fn_801941FC(1, 4), 25.0f, fn_80006514_inline(), 0);
        lbl_803BE2FC++;
        unk1C = 2;
        unk14 = 9;
        return 0;
    case 3:
        if (ai->fn_800063C4()) {
            ai->fn_80048110(0x7D, 3);
            unk1C = 3;
            unk14 = 9;
        }
        return 3;
    case 8:
        ai->fn_800478DC(1);
        unk14 = 10;
        return 3;
    case 9:
        c->fn_8006AEFC(0x91, 4);
        if (unk1C == 2 && lbl_803BE2FC > 0) {
            lbl_803BE2FC--;
        }
        unk14 = 10;
        return 3;
    case 10:
        if (ai->fn_800063C4()) {
            unk20 = 0xF0;
            if (unk1C == 2 && fn_801941C0(5) == 1) {
                unk14 = 0xC;
            } else {
                ai->fn_80047CFC((int)((fn_801941FC(0, 2) * 0x3C) / 3.5f), 0);
                unk14 = 2;
            }
            return 0;
        }
        return 3;
    case 12: {
        int i = 0;
        Vec pos(fn_801941FC(-5, 5), fn_801941FC(-5, 5), 0.0f);
        Vec mid = (fn_80006514_inline()->unk7C + c->unk7C) / 2.0f;
        pos = mid + pos;
        Struct_80149624_Hit out;
        Struct_80149624_Hit out2;
        while (fn_80047740(pos, 0.01f, fn_80006514_inline()->unk7C, &out) ||
               fn_80047740(pos, 0.01f, c->unk7C, &out2)) {
            if (i > 4) {
                c->fn_8006AEFC(0x2A, 2);
                unk14 = 2;
                unk20 = 0xF0;
                return 3;
            }
            i++;
            pos.fn_80194800_inline4(fn_801941FC(-5 - i, 5 + i), fn_801941FC(-5 - i, 5 + i), 0.0f);
            mid = (fn_80006514_inline()->unk7C + c->unk7C) / 2.0f;
            pos = mid + pos;
        }
        c->fn_8006AEFC(0x2A, 2);
        ai->fn_800494D0(c->unk134->unk118, 0.5f, pos, 1);
        unk14 = 2;
        unk20 = 0xF0;
        return 0;
    }
    }
    return 3;
}

// Where an effect plays
struct Struct_8006F780_Pos {
    Struct_8006F780_Pos(const Vec& p, int cell) : unk0(p), unkC(cell) {}

    Vec unk0;
    int unkC;  // its cell
};

// The rokrakadon
class Class_8000B5C0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    int unk18;
    Vec unk1C;  // where its fist is
    Struct_80149624_Hit unk28;
    int unk74;
    Class_800ECCE8* unk78;  // the points its eyes can come out at
    int unk7C;  // the point it picked
    float unk80;
};

static void fn_8000B504(Class_80044144* ai, const char* arg)
{
    Class_8000B5C0* t = new Class_8000B5C0;
    t->unk80 = 0.0f;
    t->unk14 = 0;
    t->unk78 = fn_800ECCE8(arg);
    t->unk7C = 0;
    ai->fn_8004E558(t);
}

int Class_8000B5C0::fn_801849B8()
{
    // NON-MATCHING: the eyeball loop keeps the 1 in a saved register in the original, and case 3's
    // store is cross-jumped with another case's
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk1B8 = 1;
    switch (unk14) {
    case 0: {
        lbl_803BE2F8 = (int)c;
        for (int i = 0; 3 > i;) {
            Struct_8006C170 d;
            char name[20];
            d.unk8 = fn_8006C2DC("rokrakadon_eyeball");
            sprintf(name, "rokrakadon_eyeball %d", i);
            i++;
            d.unkC = name;
            d.unk0 = c->unk17C.unk0;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            d.unk20 = c->fn_8014A354();
            Vec p = c->fn_8014A2F0();
            p.unk8 += 2.0f;
            d.unk14 = p;
            d.unk10 = c->unk78;
            d.fn_8006C204(0)->unk1B8 = 1;
        }
        ai->fn_800478DC(2);
        unk14++;
        return 0;
    }
    case 1:
        c->fn_8006AEFC(2, 2);
        ai->fn_80047CFC(0x3C, 0);
        unk14++;
        return 0;
    case 2:
        if (fn_801941FC(0, 10) != 5) {
            unk14 = 3;
            return 3;
        }
        unk14 = 1;
        c->fn_8006AEFC(3, 4);
        ai->fn_80049D84();
        return 0;
    case 3:
        if (fn_801941FC(0, 2) == -1 && lbl_803BE300 < 2) {
            unk14 = 0x1E;
        } else if (fn_801941FC(0, 3) != 5) {
            if (fn_80006514_inline4(c->unk7C, fn_80006514_inline()->unk7C) < 80.0f) {
                unk14 = 0x28;
            } else {
                unk14 = 0x32;
            }
        } else {
            unk14 = 0x32;
        }
        return 3;
    case 0x1E:
        c->fn_8006AEFC(0x86, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 0x1F:
        c->fn_8006AEFC(0x92, 2);
        unk14++;
    case 0x20:
        ai->fn_80047CFC(10, 0);
        unk14++;
        return 0;
    case 0x21: {
        {
            Struct_8006C170 d;
            d.unk8 = fn_8006C2DC("bat_robot_boss");
            d.unkC = "bat_robot_emit";
            d.unk0 = c->unk17C.unk0;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            d.unk20 = c->fn_8014A354();
            d.unk14 = c->fn_8014A8DC(Vec(0.0f, -10.0f, 5.0f));
            d.unk10 = c->unk78;
            d.fn_8006C204(0)->fn_8006B58C(0);
            lbl_803BE300++;
        }
        if (lbl_803BE300 < 6) {
            ai->fn_80047CFC(10, 0);
            unk14 = 0x20;
            return 3;
        }
        unk14++;
    }
    case 0x22:
        ai->fn_80047CFC(0x78, 0);
        unk14++;
        return 0;
    case 0x23:
        c->fn_8006AEFC(0x95, 4);
        ai->fn_80049D84();
        unk14 = 1;
        return 0;
    case 0x28:
        c->fn_8006AEFC(0x85, 4);
        unk14++;
        return 3;
    case 0x29: {
        if (c->unk138->fn_800F4F54() * 60.0f > 171.0f) {
            unk1C = c->unk7C;
            unk1C.unk8 = c->unk134->unk100 * c->unk134->unkFC + unk1C.unk8;
            Struct_800FB90C id = fn_8014A850(c);
            Struct_8006F780_Pos at(unk1C, id.unk0);
            Class_8006F59C::fn_8006F780("characters/rokrakadon/fx/fx_head_pound", (const Struct_8006F56C*)&at, c, 1, lbl_8038AE7C, 30.0f, 0.6f, 1.0f, 1.0f)->fn_8006EC50();
            ai->fn_80049D84();
            unk14++;
            return 0;
        }
        return 3;
    }
    case 0x2A:
        c->fn_8006AEFC(0x91, 4);
        ai->fn_80047CFC(0xF, 0);
        unk14++;
        return 0;
    case 0x2B:
        if (0x70 < c->unk18C) {
            if (c->unk18C < 0x74) {
                unk14 = 0x2C;
                goto counted;
            }
        }
        unk14 = 0x2A;
    counted:
        if (++lbl_803BE30C > 0x14) {
            unk14 = 0x2C;
            lbl_803BE30C = 0;
        }
        return 3;
    case 0x2C:
        c->fn_8006AEFC(0x94, 4);
        ai->fn_80049D84();
        unk14 = 1;
        return 0;
    case 0x32:
        c->fn_8006AEFC(0x99, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 0x33: {
        unk7C = 1;
        float best = 100.0f;
        for (int i = 1; i < unk78->fn_v00(); i++) {
            if ((lbl_803BE308 & 1) && ((unsigned long)(i - 1) <= 1 || i == 10)) {
                continue;
            }
            if ((lbl_803BE308 & 2) && ((unsigned long)(i - 3) <= 2 || i == 9)) {
                continue;
            }
            if ((lbl_803BE308 & 4) && (unsigned long)(i - 6) <= 2) {
                continue;
            }
            float d = fn_vecops_inline3(unk78->fn_v01(i).unk0, fn_80006514_inline()->unk7C);
            if (d < 2.0f) {
                unk7C = i;
                break;
            }
            if (d < best) {
                unk7C = i;
                best = d;
            }
        }
        c->fn_8006AEFC(unk7C + 0x86, 4);
        unk14++;
    }
    case 0x34: {
        Class_800F0F28* a = c->unk138;
        int x = unkC->unk28->unk190;
        unk1C = c->fn_8014A8DC(a->fn_800F0F28(a->fn_800F4F54(), "m_fist", x));
        if (unk1C.unk8 - c->unk7C.unk8 < 2.0f) {
            unk14++;
            unk1C.unk8 = c->unk7C.unk8 - 5.0f;
        } else {
            return 3;
        }
    }
    case 0x35: {
        if (fn_801941FC(0, 3) < 2) {
            unk14 = 0x37;
        } else {
            unk14++;
        }
        Struct_800FB90C id = fn_8014A850(c);
        Struct_8006F780_Pos at(unk1C, id.unk0);
        Class_8006F59C::fn_8006F780("characters/rokrakadon/fx/fx_eye_pound", (const Struct_8006F56C*)&at, c, 0, lbl_8038AE7C, 30.0f, 0.6f, 1.0f, 1.0f)->fn_8006EC50();
        ai->fn_80049D84();
        return 3;
    }
    case 0x36:
        c->fn_8006AEFC(0x93, 2);
        ai->fn_80047CFC(fn_801941FC(0xF, 0x1E), 0);
        unk14 = 0x33;
        return 0;
    case 0x37:
        c->fn_8006AEFC(0x96, 4);
        ai->fn_80049D84();
        unk14 = 1;
        return 0;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

// The rokrakadon's messages
static void fn_8000BF60(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3) {
        const Vec& b = c->unk7C;
        const Vec& p = *(const Vec*)(msg + 2);
        if (5.0f < fn_vecops_inline3(p, b)) {
            c->fn_8006B444(0.0f);
            c->fn_8006B918(&p, 0);
            c->unk230 = msg[6];
            fn_8000E018(ai, 0);
        }
    }
}

// The rokrakadon, hit
class Class_8000C060 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    int unk14;  // step
};

int Class_8000C060::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0: {
        if (!c->unk22C && !(c->unk88 & 0x1000000)) {
            lbl_803BE304 = 0;
            c->fn_v22(0);
        }
        float dx = c->unk7C.unk0 - fn_80006514_inline()->unk7C.unk0;
        if (dx < -5.0f) {
            if (c->unk230 < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                c->fn_8006AEFC(0x74, 4);
            } else {
                lbl_803BE304 = 0;
                c->fn_8006AEFC(0x71, 4);
            }
        } else if (dx > 5.0f) {
            if (c->unk230 < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                c->fn_8006AEFC(0x76, 4);
            } else {
                lbl_803BE304 = 0;
                c->fn_8006AEFC(0x73, 4);
            }
        } else {
            if (c->unk230 < 30.0f && lbl_803BE304 <= 2) {
                lbl_803BE304++;
                c->fn_8006AEFC(0x75, 4);
            } else {
                lbl_803BE304 = 0;
                c->fn_8006AEFC(0x72, 4);
            }
        }
        ai->fn_80049D84();
        unk14++;
        return 3;
    }
    case 1:
        c->fn_8006AEFC(0x91, 2);
        break;
    }
    return 1;
}

static inline void fn_8000C228_inline(Class_800683D4* c, Class_800683D4* to)  // passes the hit on
{
    to->fn_8014A464(&Struct_80006514_Msg(c, c->fn_8014A2F0(), 0.0f, (int)c->unk230, -1, 0));
}

// A rokrakadon eyeball, hit: the next one comes out, the last one hurts the rokrakadon
class Class_8000C228 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    int unk14;  // step
};

int Class_8000C228::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 117 of 276 instructions
    // differ (ours has 5 fewer), starting before the call to strcmp.
    Class_800683D4* c = unkC->unk28;
    Class_800683D4* r = (Class_800683D4*)lbl_803BE2F8;
    if (!c->unk22C && !(c->unk88 & 0x1000000)) {
        char name[0x40];
        const char* id = (const char*)c->unk134;
        if (strcmp(id, "rokrakadon_eyeball") == 0) {
            sprintf(name, "rokrakadon_eyeball_2");
        } else if (strcmp(id, "rokrakadon_eyeball_2") == 0) {
            sprintf(name, "rokrakadon_eyeball_3");
        } else if (r) {
            r->fn_8006B58C(1);
            Vec l = r->fn_8014A8BC(c->unk7C);
            if (l.unk0 < -3.0f) {
                r->unk138->fn_800F51C0("L_eye_1", 1);
                lbl_803BE308 |= 1;
            } else if (l.unk0 <= 3.0f) {
                r->unk138->fn_800F51C0("C_eye_1", 1);
                lbl_803BE308 |= 2;
            } else {
                r->unk138->fn_800F51C0("R_eye_1", 1);
                lbl_803BE308 |= 4;
            }
            fn_8000C228_inline(c, r);
            c->fn_v22(1);
            return 1;
        }
        c->fn_v22(1);
        Struct_8006C170 d;
        d.unk8 = fn_8006C2DC(name);
        Vec l = r->fn_8014A8BC(c->unk7C);
        if (l.unk0 < -3.0f) {
            d.unkC = "rokrakadon_eyeball 0";
        } else if (l.unk0 > 3.0f) {
            d.unkC = "rokrakadon_eyeball 2";
        } else {
            d.unkC = "rokrakadon_eyeball 1";
        }
        d.unk0 = c->unk17C.unk0;
        d.unk4 = c->unk184;
        d.unk38 = 0;
        d.unk20 = c->fn_8014A354();
        Vec p = c->fn_8014A2F0();
        p.unk8 += 2.0f;
        d.unk14 = p;
        d.unk10 = c->unk78;
        d.fn_8006C204(0)->unk1B8 = 1;
    }
    if (r) {
        fn_8000C228_inline(c, r);
    }
    c->unk1B8 = 1;
    return 1;
}

// A rokrakadon eyeball, at its eyelid
class Class_8000C678 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    int unk18;  // which eye
};

int Class_8000C678::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 83 of 118 instructions differ (ours has 4 more), starting before the call to
    // PSMTX44Concat.
    Class_800683D4* c = unkC->unk28;
    Class_800683D4* r = (Class_800683D4*)lbl_803BE2F8;
    if (!r) {
        return 3;
    }
    if (r->unk18C == 0x91) {
        c->unk134->unkF4 = 1.0f;
    } else {
        c->unk134->unkF4 = 0.0f;
    }
    int bone = 0;
    if (unk18 == 0) {
        bone = r->fn_800FDAD4("L_upper_eyelid");
    } else if (unk18 != 1) {
        if (unk18 == 2) {
        bone = r->fn_800FDAD4("R_upper_eyelid");
    }
    } else {
        bone = r->fn_800FDAD4("Cntr_upper_eyelid");
    }
    Mat m;
    Struct_800FDADC b;
    r->fn_800FDADC(bone, &b);
    r->fn_800FDAEC(m);
    PSMTX44Concat(b.unk0.unk0, m.unk0, m.unk0);
    Vec p;
    fn_80195C18(m, Vec(0.0f, 0.0f, 0.0f), p);
    Vec pos = p;
    c->fn_8006B21C(0.0f, pos, 0, pos, c->fn_8014A354());
    if (r->unk18C == 0x91) {
        c->unk1B8 = 0;
    }
    return 3;
}

static void fn_8000CBA0(Class_80044144* ai);

// The bat robot boss, hit
class Class_8000C840 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    int unk14;  // step
};

int Class_8000C840::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 74 of 216 instructions differ
    // (ours has 1 fewer), starting before the call to fn_8000CBA0.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (!c->unk22C && !(c->unk88 & 0x1000000)) {
            fn_8000CBA0(ai);
            Class_800FE1A0 fx;
            fn_80006514_inline2(fx, c, "characters/%s/fx/fx_explode");
            lbl_803BE300--;
            return 1;
        } else {
            c->fn_8006AEFC(0x71, 4);
            unk14++;
        }
    case 1:
        unk14 = 2;
    case 2:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 3:
        c->unk1B8 = 0;
        return 1;
    }
    return 1;
}

// The bat robot boss breaking up
class Class_8000CC44 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    Mat unk18[4];  // an array of four (an empty counted loop in the constructor)
    char unk118[0x138];
    int unk250;  // frames left
    Class_800FE1A0 unk254;
    float unk260;
    int unk264;
};

static void fn_8000CBA0(Class_80044144* ai)
{
    Class_8000CC44* t = new Class_8000CC44;
    t->unk260 = ai->unk28->unk224 / 60.0f * 0.75f;
    t->unk264 = 0;
    t->unk250 = 1;
    ai->fn_8004E558(t);
}

int Class_8000CC44::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 96 of 190 instructions differ
    // (ours has 2 fewer), starting before the call to sprintf.
    Class_800683D4* c = unkC->unk28;
    if (0 == unk264) {
        fn_80006514_inline2(unk254, c, "characters/%s/fx/fx_break");
        c->fn_8006BBD4(0, 0);
        unk264++;
    }
    if (--unk250 < 1) {
        c->fn_v22(1);
    }
    return 3;
}

// A pointer stored as an offset from itself (1 for none)
struct Struct_8000CF3C_Ptr {
    Struct_8000CF3C_Ptr(const char* p)
    {
        if (p) {
            unk0 = p - (const char*)this;
        } else {
            unk0 = 1;
        }
    }
    const char* fn_8000CF3C_inline_rel() const { return (const char*)this + unk0; }
    const char* fn_8000CF3C_inline() const
    {
        return unk0 == 1 ? 0 : fn_8000CF3C_inline_rel();
    }
    Struct_8000CF3C_Ptr& operator=(const Struct_8000CF3C_Ptr& o)
    {
        const char* p = o.fn_8000CF3C_inline();
        if (p) {
            unk0 = p - (const char*)this;
        } else {
            unk0 = 1;
        }
        return *this;
    }

    int unk0;
};

// A pair of floats copied whole
struct Struct_8000CF3C_Pair {
    Struct_8000CF3C_Pair() {}
    Struct_8000CF3C_Pair(float x, float y) : unk0(x), unk4(y) {}
    Struct_8000CF3C_Pair(const Struct_8000CF3C_Pair& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;
    float unk4;
};

// The rez/derez effect's noise
struct Struct_8000CF3C_Noise {
    int unk0;
    Struct_8000CF3C_Ptr unk4;  // its noise texture
    float unk8;
    float unkC;
    int unk10;
    int unk14;
    float unk18;
    float unk1C;
    Struct_8000CF3C_Pair unk20;
    Struct_8000CF3C_Pair unk28;
    char unk30[0x4];
    int unk34;
};

// The rez/derez effect's settings
struct Struct_8000CF3C {
    void fn_8000CF3C();

    char unk0[0x14];
    int unk14;
    int unk18;
    Vec unk1C;
    Vec unk28;
    Vec unk34;
    Vec unk40;
    float unk4C;
    int unk50;
    float unk54;
    int unk58;
    float unk5C;
    int unk60;
    int unk64;
    int unk68;
    Struct_8000CF3C_Noise unk6C;
};

void Struct_8000CF3C::fn_8000CF3C()
{
    unk18 = 0;
    unk14 = 1;
    unk1C = Vec(*(const Vec*)&lbl_80389154);
    unk40 = Vec(*(const Vec*)&lbl_80389164);
    unk28 = unk40;
    unk34 = unk28;
    unk4C = 0.0f;
    unk5C = 0.5f;
    unk58 = 5;
    unk64 = 500;
    unk50 = 0;
    unk54 = 1.0f;
    unk60 = 0;
    unk68 = 1;
    Struct_8000CF3C_Noise& n = unk6C;
    n.unk18 = 1.0f;
    n.unkC = 0.0f;
    n.unk8 = 0.0f;
    n.unk1C = 0.0f;
    n.unk20 = n.unk28 = Struct_8000CF3C_Pair(0.0f, 0.0f);
    n.unk34 = 0;
    n.unk14 = 0;
    n.unk10 = 0;
    n.unkC = 0.0f;
    n.unk8 = 30.0f;
    n.unk0 = 1;
    n.unk4 = Struct_8000CF3C_Ptr("interface/rez_derez/noise_000.tif");
}

// The behaviours' registrations (the factories and handlers are below)
void fn_8000D624(Class_80044144* ai, const char* arg);
static void fn_8000D6EC(Class_80044144* ai, const char* arg);
static void fn_8000D7CC(Class_80044144* ai, const char* arg);
static void fn_8000D894(Class_80044144* ai, const char* arg);
static void fn_8000D954(Class_80044144* ai, const char* arg);
static void fn_8000DAC0(Class_80044144* ai, const char* arg);
static void fn_8000DD78(Class_80044144* ai, const char* arg);
static void fn_8000DEA0(Class_80044144* ai, const char* arg);
static void fn_8000E078(Class_80044144* ai, const int* msg);
static void fn_8000E1E4(Class_80044144* ai, const char* arg);
static void fn_8000E25C(Class_80044144* ai, const int* msg);

JACK_BEHAVIOUR("zombie_1", fn_8000DAC0);
JACK_BEHAVIOUR("zombie_2", fn_8000DAC0);
JACK_BEHAVIOUR("zombie_new_2", fn_8000DAC0);
JACK_BEHAVIOUR("zombie_3", fn_8000DAC0);
JACK_BEHAVIOUR("zombie_lt", fn_8000DAC0);
JACK_BEHAVIOUR("zombie_message", fn_80009610);
JACK_BEHAVIOUR("shade_lt", fn_8000DD78);
JACK_BEHAVIOUR("shade", fn_800097A0);
JACK_BEHAVIOUR("ant", fn_8000DEA0);
JACK_BEHAVIOUR("bat_robot", fn_8000D7CC);
JACK_BEHAVIOUR("bat_robot_shoot", fn_8000D6EC);
JACK_BEHAVIOUR("bat_robot_hover", fn_8000D7CC);
JACK_BEHAVIOUR("bat_robot_hover_shoot", fn_8000D894);
JACK_BEHAVIOUR("bat_robot_emit", fn_8000D954);
JACK_BEHAVIOUR("bat_robot_boss_ouch", fn_8000E324);
JACK_BEHAVIOUR("bat_robot_boss_ouch_message", fn_8000E25C);
JACK_BEHAVIOUR("rokrakadon", fn_8000B504);
JACK_BEHAVIOUR("rokrakadon_ouch", fn_8000E018);
JACK_BEHAVIOUR("rokrakadon_ouch_message", fn_8000BF60);
JACK_BEHAVIOUR("rokrakadon_eyeball", fn_8000E1E4);
JACK_BEHAVIOUR("rokrakadon_eyeball_ouch", fn_8000E154);
JACK_BEHAVIOUR("rokrakadon_eyeball_ouch_message", fn_8000E078);

Class_80193504 lbl_803BF980;  // when an ant last attacked


void fn_8000D624(Class_80044144* ai, const char* arg)
{
    Class_80006514* const t = new Class_80006514;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 16.0f;
    }
    ai->fn_8004E558(t);
}

static void fn_8000D6EC(Class_80044144* ai, const char* arg)
{
    Class_80006F20* const t = new Class_80006F20;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 16.0f;
    }
    ai->fn_8004E558(t);
}

static void fn_8000D7CC(Class_80044144* ai, const char* arg)
{
    Class_80007258* const t = new Class_80007258;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 30.0f;
    }
    ai->fn_8004E558(t);
}

static void fn_8000D894(Class_80044144* ai, const char* arg)
{
    Class_80007AC0* const t = new Class_80007AC0;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 16.0f;
    }
    ai->fn_8004E558(t);
}

static void fn_8000D954(Class_80044144* ai, const char* arg)
{
    Class_80007B94* const t = new Class_80007B94;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 16.0f;
    }
    ai->fn_8004E558(t);
}

void fn_8000DA14(Class_80044144* ai)
{
    Class_80007EC0* t = new Class_80007EC0;
    t->unk14 = 0;
    t->unk34 = ai->unk28->unk7C.unk8;
    ai->fn_8004E558(t);
}

int Class_800084EC::fn_80184D1C(int msg)
{
    unk14 = 0;
    return 1;
}

static void fn_8000DAC0(Class_80044144* ai, const char* arg)
{
    Class_800084EC* const t = new Class_800084EC;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 25.0f;
    }
    t->unk1C = fn_801941C0(0x168);
    ai->fn_8004E558(t);
}

void fn_8000DC50(Class_80044144* ai)
{
    Class_800093D0* t = new Class_800093D0;
    t->unk14 = 0;
    t->unk18 = 0x78;
    ai->fn_8004E558(t);
}

Class_80009C40::~Class_80009C40()
{
    if (unk1C) {
        unk1C->fn_80144B5C();
        unk1C->fn_80144BEC();
    }
}

static void fn_8000DD78(Class_80044144* ai, const char* arg)
{
    Class_8000A450* t = new Class_8000A450;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg) + fn_801941FC(0, 2);
    } else {
        t->unk18 = fn_801941FC(7, 10);
    }
    ai->fn_8004E558(t);
}

static void fn_8000DEA0(Class_80044144* ai, const char* arg)
{
    Class_8000A758* t = new Class_8000A758;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg) + fn_801941FC(0, 2);
    } else {
        t->unk18 = fn_801941FC(0x14, 0x19);
    }
    t->unk1C = 3;
    lbl_803BF980.fn_80193504_inline();
    ai->fn_8004E558(t);
}

void fn_8000E018(Class_80044144* ai, const char* arg)
{
    Class_8000C060* t = new Class_8000C060;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

static void fn_8000E078(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3 && !c->unk1B8) {
        c->fn_8006B58C(msg[6]);
        c->fn_8006B444(0.0f);
        c->fn_8006B918((const Vec*)(msg + 2), 0);
        c->unk230 = msg[6];
        fn_8000E154(ai, 0);
    }
}

void fn_8000E154(Class_80044144* ai, const char* arg)
{
    Class_8000C228* t = new Class_8000C228;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

static void fn_8000E1E4(Class_80044144* ai, const char* arg)
{
    Class_8000C678* t = new Class_8000C678;
    t->unk14 = 0;
    if (arg) {
        t->unk18 = atoi(arg);
    }
    ai->fn_8004E558(t);
}

static void fn_8000E25C(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3) {
        if (!c->unk1B8) {
            c->fn_8006B58C(msg[6]);
            c->fn_8006B444(((const float*)msg)[5]);
        } else {
            c->fn_8006B444(((const float*)msg)[5] * 0.25f);
        }
        c->fn_8006B918((const Vec*)(msg + 2), 0);
        fn_8000E324(ai, 0);
    }
}

void fn_8000E324(Class_80044144* ai, const char* arg)
{
    Class_8000C840* t = new Class_8000C840;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void* fn_8000E418(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'node', a);
}

void* fn_8000E4A4(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

#include "elem/unk_static88.h"
