#line 2 "c:/ad/jack/src/jackmain/unk_8000E52C.cpp"
// More enemy behaviours (the Scotsman, the cops, Aku's forms, the minions, the trapped kid) and
// the movement behaviours they share (paths, rescue nodes). Same structure as
// jackmain/unk_80006514.cpp. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/unk_8008D2AC.h"
#include <string>
#include <vector>
#include <memory>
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
#include "elem/mud/unk_801053E8.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/configtable.h"
#include "elem/mud/unk_80116DBC.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/unk_801084EC.h"
#include "elem/twig/restype.h"
#include "jackmain/missiontracker.h"
#include "jackmain/vecops.h"
#include "game/unk_8009F438.h"
#include "jackmain/unk_8006EC50.h"
#include "jackmain/unk_8003F26C.h"
#include "jackmain/unk_800C1388.h"
#include "elem/unk_atof.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

extern "C" long long OSGetTime(void);
class Class_8013EA5C;
int fn_801941FC(int lo, int hi);             // random in [lo, hi)
unsigned long fn_801941C0(unsigned long n);  // random in [0, n)
float fn_8019412C(float lo, float hi);
float fn_8018F0B0(const Quat& a, const Quat& b);  // the angle between them
Struct_800FB90C fn_8014A850(Class_80149CAC* o);   // its cell
int fn_800D435C(Struct_800683D4_Params* p);       // its damage (jackmain/species.cpp)
class Class_800ECCE8;
Class_800ECCE8* fn_800ECCE8(const char* name);  // a path
inline void* fn_8000E418(const char* name, Class_8013EA5C* a);  // a 'node' resource
inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource
int fn_8001DB2C(float r, Class_800683D4* c, const char* bone, int a);  // jackmain/aicombat.cpp
int fn_8001DDB4(float r, Class_800683D4* c, int a);
void fn_8000DC50(Class_80044144* ai);    // jackmain/unk_80006514.cpp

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
    Struct_80006514_Msg(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), unk14(amount), unk18(kind), unk1C(a), unk20(b)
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

// A knockback message (type 0x29)
struct Struct_8000E52C_Push {
    Struct_8000E52C_Push(Class_800683D4* from, const Vec& v, int damage) : unk0(0x29), unk4(from), unk8(v), unk14(damage), unk18(v)
    {
        
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    int unk14;
    Vec unk18;
};

static inline Class_800683D4* fn_8000E52C_inline()  // the player
{
    return (Class_800683D4*)lbl_803C020C->playerCritter;
}

// Walks to a rescue node and waits there until the node's variable is set, then runs off along a
// path
class Class_8000E6A4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    Class_800ECCE8* unk18;  // the path
    int unk1C;  // the animation it waits with
    float unk20;  // the value it waits for
    Class_801053E8 unk24;
    int unk28;  // the next point
};

static void fn_8000E52C(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 33 of 97 instructions differ
    // (ours has 3 more), starting before the call to __builtin_new.
    Class_8000E6A4* t = new Class_8000E6A4;
    Class_8008D2AC<0x104> name(arg);
    Class_8008D2AC<0x104> rest(strchr(name.unk0, ' '));
    Class_8008D2AC<0x104> num;
    if (strlen(rest.unk0) != 0) {
        num = rest.unk0 + 1;
    }
    t->unk14 = 0;
    t->unk28 = 0;
    name.unk0[strlen(name.unk0) - strlen(rest.unk0)] = 0;
    t->unk18 = strlen(name.unk0) ? fn_800ECCE8(name.unk0) : 0;
    if (strlen(num.unk0) != 0) {
        t->unk20 = atof(num.unk0);
    } else {
        t->unk20 = 1.0f;
    }
    t->unk1C = 0xA9;
    t->unk24.fn_80105488("rescuenode", 0.0f);
    ai->fn_8004E558(t);
}

int Class_8000E6A4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800ECCE8* path = unk18;
    Class_800683D4* c = ai->unk28;
    if (!path) {
        return 1;
    }
    switch (unk14) {
    case 0:
        ai->fn_800478DC(unk1C);
        unk14 = 1;
        return 3;
    case 1:
        if (unk24.fn_80105530() == unk20) {
            g_pMissionTracker->fn_800938B8(1);
            c->fn_8006AEFC(0xAA, 4);
            unk14 = 2;
            return 0;
        }
        break;
    case 2:
        if (ai->fn_800063C4()) {
            c->fn_8006AEFC(ai->fn_80005A98(0x2A, 0), 2);
            unk14 = 3;
            return 0;
        }
        break;
    case 3:
        if (unk28 < path->fn_v00()) {
            Class_80044144* a = unkC;
            Struct_8009F438 p = unk18->fn_v01(unk28);
            a->fn_800494D0(unkC->unk28->unk134->unk118, 0.4f, p.unk0, 0);
            unk28++;
            return 0;
        }
        unk14 = 4;
        return 3;
    case 4:
        c->fn_v22(1);
        return 1;
    }
    return 3;
}

// The cops' messages
static void fn_8000E868(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 56 of 218 instructions differ
    // (ours has 2 more), starting before the call to Class_800683D4::fn_8006B860.
    Class_800683D4* p = fn_8000E52C_inline();
    Class_800683D4* c = ai->unk28;
    int* state = &c->unk23C;
    if (msg[0] != 3) {
        if (msg[0] != 0x1E || *state == 4 || !c->fn_8006B860()) {
            return;
        }
        float d2 = (p->unk7C - c->unk7C).fn_80194800_inline2();
        c->fn_8006B858(0);
        if (msg[2] && d2 < 9.0f) {
            *state = 4;
        }
        return;
    }
    switch (*state) {
    case 4:
        if (fn_8001DB2C(40.0f, c, "head", 1) && fn_801941C0(2)) {
            return;
        }
    case 0:
    case 3: {
        float d = c->fn_800685B8(msg[6], msg[7]);
        *state = 1;
        c->fn_8006B444(((const float*)msg)[5]);
        c->fn_8006B58C((int)d);
        if (c->unk22C < 1) {
            ai->fn_80046098();
        } else {
            fn_8004A328(ai, 0);
            c->unk254 = 0x14;
        }
        break;
    }
    default: {
        const char* what = (const char*)msg[8];
        if (what && (strstr(what, "star") || strstr(what, "arrow"))) {
            float d = c->fn_800685B8(msg[6], msg[7]);
            *state = 1;
            c->fn_8006B444(((const float*)msg)[5]);
            c->fn_8006B58C((int)d);
            if (c->unk22C < 1) {
                ai->fn_80046098();
            } else {
                fn_8004A328(ai, 0);
                c->unk254 = 0x14;
            }
        } else {
            c->fn_8006B858(1);
            if (c->unk18C == 0xD1) {
                c->fn_8006AEFC(0xD0, 5);
            } else {
                c->fn_8006AEFC(0xD1, 5);
            }
            int done = 0;
            *state = 2;
            Quat q = fn_8003F3B0(360.0f, c->fn_8014A354(), p->unk7C - c->unk7C, &done);
            c->fn_800683D4(c->Class_80191558::unk8->unk18, c->unk7C, q);
        }
        break;
    }
    }
}

// The cops' whip and kick
// A bone's position, by value: the copy is filled frame-relative (a `Vec` local at the frame
// base goes through the copy constructor's `this` register). The other files return
// `r.fn_80086B44_inline()`, which reads the result through a register as the original does here
// too, but scores lower in fn_8000EBC8 for now (its frame is still 8 bytes too large)
static inline Vec fn_8000EBC8_inline(Class_800683D4* c, int a)
{
    const Struct_80086B44_Res& r = c->unk288->fn_80087250(a);
    return r.unk0;
}

static void fn_8000EBC8(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: 115 of 534 instructions differ (ours has 10 fewer), starting before the call to
    // fn_800D435C.
    Vec pos = fn_8000EBC8_inline(c, a);  // unused
    Class_800683D4* p = fn_8000E52C_inline();
    hit->unk3C->fn_8014A2D8();
    Class_800683D4* o = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
    if (o != p) {
        return;
    }
    if (a == 1 || a == 7) {
        int damage = fn_800D435C(c->unk134);
        Vec n = (p->unk7C - c->unk7C).fn_80194800_inline3();
        Vec v = n * 20.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(750.0f));
        p->fn_8014A464(&Struct_80006514_Msg(c, Vec(hit->unk0), 0.0f, damage, -1, 0));
        p->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
        return;
    }
    if (p->fn_8006B860()) {
        int msg[2];
        msg[0] = 0x2A;
        msg[1] = (int)c;
        p->fn_8014A464(msg);
        int damage = fn_800D435C(c->unk134);
        Vec n = (p->unk7C - c->unk7C).fn_80194800_inline3();
        Vec v;
        if (fn_80194800_inline5(p->unk7C.unk8 - c->unk7C.unk8) > 1.0f) {
            n.unk8 = 0.0f;
            v = n * 30.0f + Vec(0.0f, 0.0f, -1.0f);
        } else {
            v = n * 20.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(250.0f));
        }
        p->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
        return;
    }
    if (p->unk18C == 0xAC || (p->unk18C == 0xDB && p->unk254 > 0)) {
        return;
    }
    int damage = fn_800D435C(c->unk134);
    p->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 0.0f, damage, -1, 0));
    Vec n = (p->unk7C - c->unk7C).fn_80194800_inline3();
    Vec v;
    if (fn_80194800_inline5(p->unk7C.unk8 - c->unk7C.unk8) > 1.0f) {
        n.unk8 = 0.0f;
        v = n * 30.0f + Vec(0.0f, 0.0f, -1.0f);
    } else {
        v = n * 20.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(250.0f));
    }
    p->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
}

// A cop
class Class_8000F420 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
};

int Class_8000F420::fn_801849B8()
{
    // NON-MATCHING: the original calls Class_800683D4::fn_800683D4 where ours inlines it; an
    // if/else is laid out the other way round; 466 of 1609 instructions differ (ours has 13 more),
    // starting before the call to __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E52C_inline();
    Class_800683D4* c = ai->unk28;
    int* state = &c->unk23C;
    if (!c->unk288) {
        Class_80086B44* w = new Class_80086B44(ai->unk28, fn_8000EBC8);
        std::string* s = (std::string*)((char*)w + 0x318);
        *s = "R_foot";
        s = (std::string*)((char*)w + 0x2B8);
        *s = "R_knee";
        w->unk2A8[13] = "whip_1";
        s = (std::string*)((char*)w + 0x388);
        *s = "whip_2";
        s = (std::string*)((char*)w + 0x398);
        *s = "whip_3";
        s = (std::string*)((char*)w + 0x3A8);
        *s = "whip_4";
        s = (std::string*)((char*)w + 0x3B8);
        *s = "whip_5";
        s = (std::string*)((char*)w + 0x3C8);
        *s = "whip_6";
    }
    if (*state == 4) {
        if (unk14 == 8) {
            if (3.0f > fn_vecops_inline3(p->unk7C, c->unk7C)) {
                c->fn_8006AEFC(0xD3, 4);
                unk14 = 9;
                return 3;
            }
            unk14 = 2;
            c->fn_8006AEFC(2, 2);
            *state = 0;
            return 3;
        }
        if (unk14 == 9) {
            {
                int done = 0;
                Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
                c->fn_800683D4(c->Class_80191558::unk8->unk18, c->unk7C, q);
            }
            if (c->unk288 && c->unk288->fn_80086D70(-1, 0)) {
                unk14 = 2;
                *state = 0;
            }
            if (!ai->fn_800063C4()) {
                return 3;
            }
            unk14 = 2;
            c->fn_8006AEFC(2, 2);
            *state = 0;
            return 3;
        }
        unk14 = 8;
        return 3;
    }
    if (*state == 2) {
        {
            int done = 0;
            Quat q = fn_8003F3B0(360.0f, c->fn_8014A354(), p->unk7C - c->unk7C, &done);
            c->fn_800683D4(c->Class_80191558::unk8->unk18, c->unk7C, q);
        }
        c->fn_8006AEFC(2, 2);
        unk14 = 2;
    }
    if (*state == 1) {
        ai->fn_80005318(c->fn_8014A354());
        c->fn_8006AEFC(2, 2);
        unk14 = 2;
    }
    switch (unk14) {
    case 0:
        ai->fn_80005318(c->fn_8014A354());
        c->fn_8006AEFC(1, 2);
        ai->fn_80047E8C(13.0f);
        unk14 = 1;
        *state = 0;
        return 0;
    case 1:
        *state = 0;
        c->fn_8006AEFC(8, 4);
        unk14 = 2;
        return 3;
    case 2:
        ai->fn_801847B0();
        *state = 0;
        if (ai->fn_800063C4()) {
            c->fn_8006AEFC(2, 2);
            unk14++;
        }
        {
            int done = 0;
            Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
            c->fn_800683D4(c->Class_80191558::unk8->unk18, Vec(c->unk7C), q);
        }
        return 3;
    case 3: {
        int done = fn_8001DDB4(40.0f, c, 0);
        if (!done) {
            c->fn_8006AEFC(0xB2, 4);
            unk14 = 2;
            {
                int done = 0;
                Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
                c->fn_800683D4(ai->Class_80191558::unk8->unk18, Vec(c->unk7C), q);
            }
            return 3;
        }
    }
    case 6: {
        float d = fn_vecops_inline3(p->unk7C, c->unk7C);
        if (d < 3.0f) {
            ai->unk28->unk288->fn_800871B4(-1);
            *state = 3;
            c->fn_8006AEFC(0xD3, 4);
        } else if (d < 9.5 && fn_8001DDB4(40.0f, c, 1)) {
            ai->unk28->unk288->fn_800871B4(-1);
            *state = 3;
            c->fn_8006AEFC(0x84, 4);
            {
                int done = 0;
                Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
                c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
            }
        } else {
            if (d > 16.0f) {
                unk14 = 0;
                return 3;
            }
            return 3;
        }
        unk14 = 7;
        return 0;
    }
    case 7:
        if (c->unk288) {
            c->unk288->fn_80086D70(-1, 0);
        }
        if (ai->fn_800063C4()) {
            unk14 = 2;
            *state = 0;
            c->fn_8006AEFC(2, 2);
            ai->fn_80047CFC(0x28, 0);
            return 0;
        }
        {
            int done = 0;
            Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
            c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
        }
        return 3;
    }
    return 3;
}

// A cop on guard: attacks when the player comes close
class Class_80010D10 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
};

int Class_80010D10::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_800478DC(2);
        unk14++;
        return 3;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        fn_8000DC50(ai);
        unk14++;
        return 2;
    case 3:
        ai->fn_800483F8(2.0f, 0x2A, 1);
        unk14++;
        return 2;
    case 4:
        ai->fn_80047E8C(unk18 + 2.0f);
        unk14++;
        return 0;
    case 5:
        if (fabsf(fn_8018F0B0(c->fn_8014A354(), fn_8000E52C_inline()->fn_8014A354())) < 1.6) {
            ai->fn_801847B0();
            fn_8000DC50(ai);
            unk14++;
            return 2;
        }
        unk14 = 8;
        return 3;
    case 6: {
        Vec d = fn_8000E52C_inline()->unk7C - c->unk7C;
        fn_vecops_inline2(d, 1.3f);
        Vec to = c->unk7C + d;
        ai->fn_80049FC4(c->unk134->unk110, 0.2f, to, 0);
        unk14++;
        return 2;
    }
    case 7:
        ai->fn_80048110(0x87, 1);
        unk14 = 0xB;
        return 3;
    case 8:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 9:
        ai->fn_801847B0();
        fn_8000DC50(ai);
        unk14++;
        return 2;
    case 10:
        if (fn_801941FC(-1, 1) != 0) {
            ai->fn_80048110(0x85, 1);
        } else {
            ai->fn_80048110(0x86, 1);
        }
        unk14++;
        return 3;
    case 0xB:
        ai->fn_801847B0();
        fn_8000DC50(ai);
        unk14++;
        return 2;
    case 0xC:
        ai->fn_800478DC(0x91);
        unk14++;
        return 0;
    case 0xD:
        ai->fn_80047CFC(0x1E, 0);
        unk14++;
        return 0;
    case 0xE:
        unk14 = 0xF;
        return 3;
    case 0xF:
        if (fn_vecops_inline3(c->unk7C, fn_8000E52C_inline()->unk7C) <= unk18) {
            unk14 = 5;
        } else {
            unk14 = 3;
        }
        return 3;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

void fn_8001ABDC(Class_80044144* ai);

// The Scotsman
class Class_8001113C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;  // how close the player may come
    Class_80193504 unk20;
};

int Class_8001113C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E52C_inline();
    Class_800683D4* c = ai->unk28;
    switch (c->unk23C) {
    case 0:
        if (unk20.fn_80193504() > 1.5f) {
            unk20.fn_80193504_inline();
        }
        break;
    case 1: {
        int done = 0;
        Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
        c->fn_800683D4(c->Class_80191558::unk8->unk18, c->unk7C, q);
        break;
    }
    case 9:
        unk14 = 7;
        break;
    }
    switch (unk14) {
    case 0:
        ai->fn_800478DC(5);
        unk14 = 3;
        return 3;
    case 3:
        if (fn_vecops_inline3(c->unk7C, p->unk7C) <= unk18) {
            Struct_80149624_Hit hit;
            Vec d = p->unk7C - c->unk7C;
            Vec to = c->unk7C + d;
            if (fn_80047740(c->unk7C, 0.3f, to, &hit) != 1) {
                c->unk23C = 1;
                unk14 = 2;
                c->fn_8006AEFC(3, 2);
            }
        }
        return 3;
    case 2: {
        float d = fn_vecops_inline3(c->unk7C, p->unk7C);
        if (d <= unk18 - 2.0f) {
            unk14 = 4;
        } else if (d > unk18) {
            c->unk23C = 0;
            unk14 = 0;
        }
        return 3;
    }
    case 4:
        ai->fn_801847B0();
        c->fn_8006AEFC(0x36, 4);
        unk14 = 5;
        return 0;
    case 5:
        ai->fn_80049D84();
        unk14 = 6;
        return 0;
    case 6: {
        c->fn_8006AEFC(2, 2);
        Vec to = c->unk7C;
        to[2] += fn_801941FC(2, 3) / 1.5f;
        ai->fn_80049FC4(c->unk134->unk110 * 0.5f, 0.5f, to, 0);
        unk14 = 7;
        return 0;
    }
    case 7:
        fn_8001ABDC(ai);
        return 1;
    }
    return 3;
}

// Walks along a path, back and forth
class Class_800116C0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Class_800ECCE8* unk14;  // the path
    int unk18;  // the next point
    int unk1C;  // the direction
    int unk20;  // state
};

static void fn_80011598(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 33 of 76 instructions differ
    // (ours has 2 more), starting before the call to __builtin_new.
    Class_800116C0* const t = new Class_800116C0;
    Class_8008D2AC<0x104> name(arg);
    Class_8008D2AC<0x104> rest(strchr(name.unk0, ' '));
    Class_8008D2AC<0x104> num;
    if (strlen(rest.unk0) != 0) {
        num = rest.unk0 + 1;
    }
    t->unk18 = 0;
    t->unk20 = 0;
    name.unk0[strlen(name.unk0) - strlen(rest.unk0)] = 0;
    Class_800ECCE8* path;
    if (strlen(name.unk0)) {
        path = fn_800ECCE8(name.unk0);
    }
    t->unk14 = path;
    t->unk1C = 1;
    ai->fn_8004E558(t);
}

int Class_800116C0::fn_801849B8()
{
    // NON-MATCHING: an if/else is laid out the other way round; 28 of 245 instructions differ (ours
    // has 2 fewer), starting before the call to fn_8001ABDC.
    Class_80044144* ai = unkC;
    Class_800ECCE8* path = unk14;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E52C_inline();
    if (!path) {
        fn_8001ABDC(ai);
        return 1;
    }
    switch (unk20) {
    case 0:
        c->fn_8006AEFC(0x32, 2);
        unk20 = 1;
        return 3;
    case 1:
        unk20 = (unk18 >= path->fn_v00() || unk18 < 0) ? 3 : 2;
        break;
    case 2: {
        float dist = fn_vecops_inline3(p->unk7C, c->unk7C);
        if (dist < 8.0f) {
            fn_8001ABDC(ai);
            return 1;
        }
        Vec d = path->fn_v01(unk18).unk0 - c->unk7C;
        if (d.fn_80194800_inline2() > 0.4) {
            fn_vecops_inline2(d, unkC->unk28->unk134->unk110);
            Quat q;
            int done;
            if (dist < 15.0f) {
                q = unkC->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
            } else {
                q = unkC->fn_80044144_inline(c->fn_8014A354(), d, &done);
            }
            ai->Class_8006BB78::unk0 = d;
            ai->fn_80005404(lbl_803C020C->scheduler->unk18, q, d, 1, 0);
        } else {
            unk20 = 1;
            unk18 += unk1C;
        }
        break;
    }
    case 3:
        if (unk1C < 0) {
            unk18 = 0;
        } else {
            unk18 = path->fn_v00() - 1;
        }
        unk20 = 0;
        unk1C = -unk1C;
        break;
    }
    return 3;
}

// Falls (or flies) down to the player's height
class Class_80011A94 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // the height to get to
    int unk18;    // state
    float unk1C;  // how close the player has to be
    Vec unk20;    // velocity
};

int Class_80011A94::fn_801849B8()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 17 of 211 instructions differ (ours has 2 fewer), starting before the call to
    // Class_80044144::fn_80047CFC.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E52C_inline();
    Class_800683D4* c = ai->unk28;
    if (c->unk23C == 9) {
        unk18 = 5;
    }
    switch (unk18) {
    case 0:
        unkC->unk7C = 1;
        c->unk23C = 2;
        c->fn_8006AEFC(2, 2);
        unk18 = 1;
        break;
    case 1: {
        float d = fn_vecops_inline3(c->unk7C, p->unk7C);
        if (d <= unk1C) {
            unk18 = 2;
            return 3;
        }
        d = d / (p->unk134->unk118 + 0.1f);
        if (d < 0.1f) {
            d = 0.1f;
        }
        unkC->fn_80047CFC((int)(d * 60.0f), 0);
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        unk18 = 3;
        unk14 = fn_8000E52C_inline()->unk7C.unk8;
        unkC->unk7C = 1;
        return 0;
    case 3: {
        Vec pos = c->unk7C;
        if (pos.unk8 < unk14) {
            unk18 = 4;
            return 0;
        }
        float dz = pos.unk8 - unk14;
        if (dz < 1.0) {
            unk20.unk8 -= dz * 50.0f * c->fn_80191558_inline5()->unk18;
        } else {
            unk20.unk8 -= c->fn_80191558_inline5()->unk18 * 50.0f;
        }
        ai->Class_8006BB78::unk0 = unk20;
        float t = c->fn_80191558_inline5()->unk18;
        if (ai->fn_80005404(t, c->fn_8014A354(), unk20, 1, 0) == 1) {
            return 3;
        }
        unk18 = 4;
        return 0;
    }
    case 4: {
        c->fn_8006AEFC(0x32, 2);
        Vec to(c->unk7C.unk0, c->unk7C.unk4, unk14);
        ai->fn_80049FC4(c->unk134->unk110, 0.2f, to, 1);
        unk18 = 5;
        return 0;
    }
    case 5:
        fn_8001ABDC(ai);
        return 1;
    }
    return 3;
}

// A cop's laser
class Class_800125F0 : public Class_8000E4D0 {
public:
    Class_800125F0();
    virtual ~Class_800125F0();
    virtual int fn_801849B8();
    virtual void fn_80184D14();

    int unk14;  // step
    char unk18[0x4];
    Class_801991F8 unk1C[3];  // the beams' turning rates
    Class_801991F8 unk34[3];  // and how they change
    Vec unk4C;  // the muzzle
    Class_800FE1A0 unk58[3];  // the beams
    Class_800FE1A0 unk7C[3];  // the sparks
    float unkA0[3];  // the beams' headings
    float unkAC[3];  // and pitches
    Class_80193504 unkB8;
    float unkC0;
    Class_801452A8* unkC4;  // its sound
    void* unkC8;
    char unkCC[0x4];
    Class_80193504 unkD0;
};

// Makes the laser; the cop now answers the messages 0x1D, 0x1E, 0x11 and 0x13
static void fn_80011DE0(Class_80044144* ai, const char* arg)
{
    Class_800125F0* t = new Class_800125F0;
    t->unk14 = 0;
    t->unkC0 = fn_801941FC(2, 5);
    t->unkB8.fn_80193504_inline();
    ai->unk28->unk23C = 6;
    ai->unk7C = 1;
    fn_80022380_inline(ai, 0x1D);
    fn_80022380_inline(ai, 0x1E);
    fn_80022380_inline(ai, 0x11);
    fn_80022380_inline(ai, 0x13);
    t->unkC4 = 0;
    t->unkC8 = fn_8000E4A4("characters/cop/sounds/fx_laser_new_sfx", 0);
    if (t->unkC8) {
        t->unkC4 = fn_8014458C((const Struct_801500D4_Data*)t->unkC8, 0x30, 0);
    }
    ai->fn_8004E558(t);
}

Class_800125F0::~Class_800125F0()
{
    for (int i = 0; i < 3; i++) {
        if (!unk58[i].fn_800FE5E0()) {
            unk58[i].fn_800FE3B8(0);
        }
        if (!unk7C[i].fn_800FE5E0()) {
            unk7C[i].fn_800FE3B8(0);
        }
    }
    if (unkC4) {
        unkC4->fn_80144B5C();
        unkC4->fn_80144BEC();
    }
}

// An attachment point (elem/mud/unk_80107F98.cpp)
struct Struct_80107F98;

class Class_801089B0_Base {
public:
    int unk0;
    virtual void fn_v00();
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();
    virtual void fn_v06();
    virtual void fn_v07();
    virtual void fn_v08();
    virtual void fn_v09();
    virtual ~Class_801089B0_Base();
};

class Class_801089B0 : public Class_801089B0_Base {
public:
    Class_801089B0();
    Vec fn_801084EC(const char* bone);  // a bone's position
    void fn_80107F98(const char* name, const Struct_80107F98* at, unsigned long flags);  // plays an effect

    char unk8[0x1C];
};

// A character's gun: a task that fires its projectiles
struct Struct_800E8328_Params {
    char unk0[0x30];
    float unk30;  // the projectiles' speed
};

class Class_800E8328 : public Class_80191558 {
public:
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();  // fires

    void fn_800E8328(int barrel);

    Struct_800E8328_Params* unk18;
    char unk1C[0x8];
    Class_801089B0* unk24;
    char unk28[0x8];
    Vec unk30;  // the projectile's velocity
    int unk3C;
    char unk40[0x4];
    const char* unk44;  // what it fires
};

float fn_80084FE4();  // the difficulty's speed (jackmain/unk_80084FE4)
void fn_8019546C(Mat& m, const Vec& s);  // scale (elem/bent/unk_80194800.cpp)
void fn_801952B0(Mat& m, const Vec& t);  // translation
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// Stops the beams and the sound
static inline void fn_800125F0_inline(Class_800125F0* self)
{
    for (int i = 0; i < 3; i++) {
        if (!self->unk58[i].fn_800FE5E0()) {
            self->unk58[i].fn_800FE3B8(0);
        }
        if (!self->unk7C[i].fn_800FE5E0()) {
            self->unk7C[i].fn_800FE3B8(0);
        }
    }
    if (self->unkC4) {
        self->unkC4->fn_80144B5C();
        self->unkC4->fn_80144BEC();
    }
}

int Class_800125F0::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; 343 of 932 instructions differ (ours has 8 fewer),
    // starting before the call to Class_800FE1A0::fn_800FE5E0.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E52C_inline();
    Class_800683D4* c = ai->unk28;
    if (9 == c->unk23C) {
        fn_800125F0_inline(this);
        return 1;
    } else {
        if (unk14 > 5 && unkC0 * (1.0f / fn_80084FE4()) < unkB8.fn_80193504()) {
            fn_800125F0_inline(this);
            return 1;
        } else if (unk14 >= 1 && c->unk23C == 8) {
            fn_800125F0_inline(this);
            return 1;
        } else {
            switch (unk14) {
            case 0: {
                float a = fn_801941FC(0, 0x168) * 0.017453292f;
                unk4C.fn_80194800_inline4(cosf(a), sinf((float)(fn_801941FC(0, 0x168) * 0.017453292f)), 0.0f);
                fn_vecops_inline2(unk4C, fn_801941FC(4, 8));
                unk4C = p->unk7C + unk4C;
                unk4C.unk8 += fn_801941FC(3, 5);
                ai->fn_80049FC4(c->unk134->unk110, 0.5f, unk4C, 1);
                unk14 = 1;
                return 0;
            }
            case 1:
                unk4C = p->unk7C - c->unk7C;
                unk14 = 3;
            case 3: {
                int done;
                Quat q = ai->fn_80044144_inline(c->fn_8014A354(), unk4C, &done);
                c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
                if (done) {
                    unk14 = 4;
                }
                return 3;
            }
            case 4: {
                Mat m;
                PSMTX44Identity(m.unk0);
                Class_800FE1A0 fx;
                {
                    Class_80107BB0_Vec4 cells(fn_8014A850(c));
                    fx.fn_800FE2E8("characters/cop/fx/fx_laser_charge", &cells, 1,
                                   static_cast<Class_800FDA70*>(c), &m, -1);
                }
                ai->fn_80047CFC(0x46, 0);
                unk14 = 5;
                return 0;
            }
            case 5: {
                unkB8.fn_80193504_inline();
                unkD0.fn_80193504_inline();
                c->unk26C[0]->fn_800E8328(5);
                unk4C = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
                Mat m;
                PSMTX44Identity(m.unk0);
                for (int i = 0; i < 3; i++) {
                    unk1C[i].fn_80199134_inline2(fn_801941FC(-10, 10) / 20.0f, fn_801941FC(-10, 10) / 30.0f);
                    unk34[i].fn_80199134_inline2(fn_801941FC(-10, 10) / 50.0f, fn_801941FC(-10, 10) / 50.0f);
                    Vec f = c->fn_8014A354().fn_8018EF1C();
                    f.unk8 = fn_801941FC(-20, -10) / 40.0f;
                    unkA0[i] = fn_800FCC50(f);
                    unkAC[i] = fn_800FCCB4(f);
                    if (unk58[i].fn_800FE5E0()) {
                        Class_80107BB0_Vec4 cells(fn_8014A850(c));
                        unk58[i].fn_800FE2E8("characters/cop/fx/fx_laser_new", &cells, 1, 0, &m, -1);
                    }
                    if (unk7C[i].fn_800FE5E0()) {
                        Class_80107BB0_Vec4 cells(fn_8014A850(c));
                        unk7C[i].fn_800FE2E8("characters/cop/fx/fx_laser_spark", &cells, 1, 0, &m, -1);
                    }
                }
                unk14 = 8;
                return 3;
            }
            case 8: {
                for (unsigned int i = 0; i < 3; i++) {
                    Class_801991F8& rate = unk1C[i];
                    Class_801991F8& step = unk34[i];
                    unkA0[i] = rate.unk0 * ai->fn_80191558_inline5()->unk18 + unkA0[i];
                    unkAC[i] = ai->fn_80191558_inline5()->unk18 * rate.unk4 + unkAC[i];
                    rate.unk0 = step.unk0 * ai->fn_80191558_inline5()->unk18 + rate.unk0;
                    rate.unk4 = step.unk4 * ai->fn_80191558_inline5()->unk18 + rate.unk4;
                    if (0.0f < unkAC[i]) {
                        rate.unk4 = -rate.unk4;
                        step.unk4 = -step.unk4;
                    }
                    Vec d = fn_800FCD74(unkA0[i], unkAC[i]);
                    fn_vecops_inline2(d, 15.0f);
                    Struct_80149624_Hit stop;
                    float len = 15.0f;
                    if (fn_80047740(unk4C, 0.1f, unk4C + d, &stop)) {
                        Mat t2;
                        fn_801952B0(t2, stop.unk0);
                        unk7C[i].fn_800FE454(t2);
                        len = fn_vecops_inline3(unk4C, stop.unk0);
                        if (fn_800476E4(c, 0.1f, unk4C, stop.unk0, &stop, 0x10) && stop.unk3C == p) {
                            int msg[2];
                            msg[0] = 0x2A;
                            msg[1] = (int)c;
                            p->fn_8014A464(msg);
                            Struct_80006514_Msg m(c, c->fn_8014A2F0(), 0.3f, 3, 0x40, 0);
                            p->fn_8014A464(&m);
                        }
                    } else {
                        rate.unk4 = -rate.unk4;
                        rate.unk0 = -rate.unk0;
                        step.unk4 = -step.unk4;
                        step.unk0 = -step.unk0;
                    }
                    Quat q = fn_800FCBB8(d, 0.0f);
                    Mat m;
                    PSMTX44Identity(m.unk0);
                    fn_8019546C(m, Vec(1.0f, len, 1.0f));
                    Mat r;
                    PSMTX44Identity(r.unk0);
                    q.fn_8018DC18(r);
                    PSMTX44Concat(m.unk0, r.unk0, m.unk0);
                    m.fn_80194C2C_inline2(unk4C);
                    Class_80156C58* g = unk58[i].fn_800FE600();
                    if (g) {
                        Class_80110DEC* n = g->fn_8011144C("pCylinder");
                        Class_8011BA24* x = (Class_8011BA24*)n->fn_801109DC();
                        if (x) {
                            x->fn_8011BBA8(m);
                        }
                    }
                }
                if (!unkC4) {
                    return 3;
                }
                if (!unkC4->fn_80144B7C()) {
                    unkC4->fn_80144B28();
                }
                if (unkC4->fn_80144954()) {
                    unkC4->fn_80144AD0(c->unk7C);
                    return 3;
                }
                return 3;
            }
            }
            return 3;
        }
    }
}

// A flying cop circling the player and shooting
class Class_80013644 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;  // speed
    int unk1C;    // the next barrel
    Vec unk20;    // where it flies to
    float unk2C;  // its angle around the player
    float unk30;  // radius
    int unk34;    // the direction it circles in
    float unk38;  // height
    float unk3C;  // time since the last shot
    float unk40;  // time
    float unk44;  // time between shots
    float unk48;  // how long it circles
};

static void fn_80013480(Class_80044144* ai)
{
    // NON-MATCHING: 16 of 113 instructions differ (ours has 3 fewer), starting before the call to
    // fn_801941FC.
    Class_80013644* t = new Class_80013644;
    t->unk14 = 0;
    t->unk1C = 1;
    t->unk30 = fn_801941FC(7, 0xF);
    t->unk34 = fn_801941C0(2) == 1;
    t->unk2C = fn_801941FC(0, 0x168);
    t->unk3C = 0.0f;
    int level = g_pMissionTracker->unk4CF0;
    float f = 0.5f;
    if (level != 0) {
        f = 0.7f;
        if (level != 1) {
            f = 4.0f;
        }
    }
    t->unk44 = f;
    t->unk40 = 0.0f;
    t->unk48 = fn_801941FC(4, 7);
    t->unk38 = fn_801941FC(4, 0xD) / 5.0f + 2.5f;
    ai->unk28->unk23C = 5;
    ai->unk7C = 1;
    ai->fn_8004E558(t);
}

int Class_80013644::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes smaller; the original copies a struct
    // field by field where ours copies words; 209 of 540 instructions differ (ours has 8 fewer),
    // starting before the call to Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E52C_inline();
    Class_800683D4* c = ai->unk28;
    float t = ai->Class_80191558::unk8->unk18;
    unk40 += t;
    unk3C += t;
    if (unk40 > unk48) {
        c->fn_8006AEFC(2, 2);
        return 1;
    }
    if (c->unk23C == 8 || c->unk23C == 9) {
        c->fn_8006AEFC(2, 2);
        c->unk23C = 5;
        return 1;
    }
    Quat q = c->fn_8014A354();
    switch (unk14) {
    case 0: {
        unk20.fn_80194800_inline4(cosf(unk2C * 0.017453292f), sinf(unk2C * 0.017453292f), 0.0f);
        fn_vecops_inline2(unk20, unk30);
        unk2C = (float)(unk34 ? c->unk134->unk120 : -c->unk134->unk120) * lbl_803C020C->scheduler->unk18 + unk2C;
        unk20 = p->unk7C + unk20;
        unk20.unk8 += unk38;
        if (unk2C >= 360.0f) {
            unk2C = 0.0f;
        } else {
            if (unk2C < 0.0f) {
                unk2C = 360.0f;
            }
        }
        unk14 = 1;
        unk18 = fn_801941FC(2, 5) + c->unk134->unk110;
        return 3;
    }
    case 1: {
        Vec d = p->unk7C - c->unk7C;
        Vec e = unk20 - c->unk7C;
        if (!(e.unk0 * d.unk4 - e.unk4 * d.unk0 <= 0.0f)) {
            c->fn_8006AEFC(0x82, 2);
        } else {
            c->fn_8006AEFC(0x81, 2);
        }
        int done;
        q = unkC->fn_80044144_inline(c->fn_8014A354(), d, &done);
    }
    case 2: {
        Vec d = unk20 - c->unk7C;
        float l = d.fn_80194800_inline2();
        if (l < 0.8f) {
            unk14 = 0;
            return 3;
        }
        fn_vecops_inline2(d, unk18);
        ai->Class_8006BB78::unk0 = d;
        ai->fn_80005404(lbl_803C020C->scheduler->unk18, q, d, 1, 0);
        break;
    }
    case 3:
        break;
    default:
        return 3;
    }
    if (unk3C > unk44) {
        int level = g_pMissionTracker->unk4CF0;
        if (level != 0) {
            if (level != 1) {
            unk18 -= 0.2f;
            unk3C = -1.3f;
        } else {
            unk18 -= 0.5f;
            unk3C = -0.7f;
        }
        } else {
            unk18 -= 0.7f;
            unk3C = -1.0f;
        }
    }
    if (0.0f < unk3C) {
        Vec d = p->unk7C - c->unk7C;
        Vec n = d;
        fn_vecops_inline6(n);
        Vec f = c->fn_8014A354().fn_8018EF1C();
        if (fn_vecops_inline(n, f) > 0.7) {
            Struct_80149624_Hit hit;
            bool clear = false;
            Vec to = c->unk7C + d;
            if (!fn_800476E4(c, 0.1f, c->unk7C, to, &hit, 0x10) || hit.unk3C == fn_8000E52C_inline()) {
                clear = true;
            }
            if (clear) {
                c->unk26C[0]->fn_800E8328(unk1C);
                if (++unk1C > 4) {
                    unk1C = 1;
                }
                if (c->unk26C) {
                    Vec m = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
                    if (p) {
                        Vec v = p->unk7C - m;
                        fn_vecops_inline2(v, c->unk26C[0]->unk18->unk30);
                        Class_800E8328* g = c->unk26C[0].get();
                        g->unk30 = Vec(v);
                        g->fn_v03();
                        g->fn_v05();
                    }
                }
            }
        }
    }
    return 3;
}

void fn_8001ADC0(Class_80044144* ai, Class_800683D4* target, int a);

// A flying cop: circles, fires its laser or waits, then flies back to the player
class Class_80013EB4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;  // its height
    int unk1C;    // state
    char unk20[0x4];
    int unk24;    // the next barrel
    Vec unk28;    // where it flies to
    char unk34[0x4];
    Class_80193504 unk38;
    char unk40[0x8];  // the size is 0x48 (new in the original)
};

int Class_80013EB4::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 102 of 247 instructions differ (ours has 4 more), starting before the call
    // to fn_801941C0.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 4;
    switch (unk1C) {
    case 0: {
        unsigned long r = fn_801941C0(3);
        if (r < 2) {
            fn_80013480(ai);
        } else if (r == 2) {
            fn_80011DE0(ai, 0);
        } else {
            ai->fn_80047CFC(0x3C, 0);
        }
        return 0;
    }
    case 1: {
        ai->fn_801847B0();
        Class_800683D4* p = fn_8000E52C_inline();
        Vec d = p->unk7C - unk28;
        unk28 = p->unk7C + d;
        unk28.unk8 = unk18;
        Struct_80149624_Hit hit;
        if (fn_800476E4(c, 1.0f, c->unk7C, unk28, &hit, 0x10)) {
            unk28 = hit.unk0;
            unk28.unk8 = unk18;
        }
        ai->fn_80049FC4(c->unk134->unk118, 0.5f, unk28, 1);
        unk38.fn_80193504_inline();
        unk1C = 3;
        return 0;
    }
    case 2: {
        c->unk26C[0]->fn_800E8328(unk24);
        if (++unk24 > 4) {
            unk24 = 1;
        }
        fn_8001ADC0(ai, fn_8000E52C_inline(), 0);
        if (unk38.fn_80193504() > (1.0f / fn_80084FE4()) * 5.0f) {
            unk38.fn_80193504_inline();
            unk1C = 3;
            return 0;
        }
        Vec d = unk28 - c->unk7C;
        if (d.fn_80194800_inline2() <= 1.5) {
            unk1C = 3;
            return 0;
        }
        fn_vecops_inline2(d, c->unk134->unk118);
        ai->Class_8006BB78::unk0 = d;
        float t = lbl_803C020C->scheduler->unk18;
        ai->fn_80005404(t, c->fn_8014A354(), d, 1, 0);
        break;
    }
    case 3:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk1C = 0;
        return 0;
    }
    return 3;
}

// A pickup's description (jackmain/pignodes.cpp)
struct Struct_8009DE14 {
    Struct_8009DE14();
    ~Struct_8009DE14();

    int unk0;
    int unk4;
    int unk8;
    const char* unkC;  // its kind
    char unk10[0x4];
    void* unk14;  // its cell
    char unk18[0x4];
    Vec unk1C;
    Quat unk28;
};

const char* fn_8009B7AC(const char* name);  // a pickup kind's name, if there is one (jackmain/pickup.cpp)
class Class_8009B8BC {
public:
    Class_8009B8BC(const Struct_8009DE14& d, int* made);

    char unk0[0xC8];
};

// The flying cops' messages: when they die they explode and drop their pickups
static void fn_80014280(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 68 of 308 instructions differ
    // (ours has 1 fewer), starting before the call to Class_800683D4::fn_800685B8.
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 2:
        c->unk23C = 8;
        break;
    case 3: {
        float d = c->fn_800685B8(msg[6], msg[7]);
        c->unk23C = 9;
        if (msg[7] == 0x20 && 100.0f < d) {
            d = 20.0f;
        }
        if (1.0f > (float)c->unk22C - d) {
            c->fn_8006B58C((int)d);
            if (ai->unk7C) {
                Class_800FE1A0 fx;
                Mat m;
                c->fn_8014A354().fn_8018EDFC(c->unk7C, m);
                char name[256];
                sprintf(name, "characters/%s/fx/fx_air_break", (const char*)c->unk134);
                {
                    Class_80107BB0_Vec4 cells(fn_8014A850(c));
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                c->fn_8006BBD4(0, 0);
                Struct_8009DE14 drop;
                drop.unkC = fn_8009B7AC(c->unk134->unk210);
                if (drop.unkC) {
                    drop.unk0 = (int)c->unk17C.unk0;
                    drop.unk4 = c->unk184;
                    drop.unk1C = c->fn_8014A2F0();
                    drop.unk28 = c->fn_8014A354();
                    drop.unk8 = 0;
                    drop.unk14 = c->unk78;
                    if (strcmp(drop.unkC, "honor_coin") == 0) {
                        Class_800FBE84 cfg("controlSettings");
                        int per = cfg.fn_800FBE84_inline("coinHonor", 2);
                        int n = c->unk134->unk214;
                        int need = (int)ceilf((fn_8000E52C_inline()->fn_8006B7F0() - fn_8000E52C_inline()->unk230) / (float)per);
                        if (need < n) {
                            n = need;
                        }
                        for (int i = 0; i < n; i++) {
                            new Class_8009B8BC(drop, 0);
                        }
                    } else {
                        new Class_8009B8BC(drop, 0);
                    }
                }
                c->fn_v22(0);
            } else {
                ai->fn_80046098();
            }
        } else {
            c->fn_8006B58C((int)d);
            c->fn_8006B444(((const float*)msg)[5]);
            if (msg[7] == 0x20) {
                void fn_8001ACB0(Class_80044144 * ai);
                switch (c->unk18C) {
                case 0x5B:
                case 0x6D:
                case 0x6E:
                case 0x6F:
                case 0x70:
                    break;
                default:
                    if (ai->unk7C) {
                        fn_8001ACB0(ai);
                        return;
                    }
                }
            }
            c->unk254 = 0x14;
        }
        break;
    }
    }
}

// A flying cop landing: it drops down, fires its second gun into the air, then gets up
class Class_80014750 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x4];
    Class_800FE1A0 unk1C;
    int unk28;  // shots fired
    char unk2C[0x4];
    Class_80193504 unk30;
    Vec unk38;  // velocity
};

int Class_80014750::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; the original copies a struct
    // field by field where ours copies words; 179 of 421 instructions differ (ours has 2 fewer),
    // starting before the call to Class_80004D5C::fn_80005404.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk14 > 1) {
        unk38.unk8 -= c->Class_80191558::unk8->unk18 * 50.0f;
        ai->Class_8006BB78::unk0 = unk38;
        float t = ai->Class_80191558::unk8->unk18;
        ai->fn_80005404(t, c->fn_8014A354(), Vec(0.0f, 0.0f, 0.0f), 1, 1);
    }
    switch (unk14) {
    case 0: {
        Struct_80149624_Hit hit;
        Vec to(c->unk7C.unk0, c->unk7C.unk4, c->unk7C.unk8 - 10.0f);
        if (fn_800476E4(c, 0.5f, c->unk7C, to, &hit, 0x10) && c->unk7C.unk8 - hit.unk0.unk8 < 2.0f) {
            unk14 = 2;
            return 0;
        }
        c->fn_8006AEFC(0x70, 4);
        unk14++;
        return 0;
    }
    case 1:
        if (unkC->fn_800063C4()) {
            unk14 = 2;
            c->unk254 = 10;
        }
        break;
    case 2:
        c->fn_8006AEFC(0x5B, 2);
        unkC->unk7C = 0;
        unk14 = 3;
        return 0;
    case 3: {
        c->fn_8006AEFC(0x6D, 4);
        unk30.fn_80193504_inline();
        Mat m;
        PSMTX44Identity(m.unk0);
        char name[256];
        sprintf(name, "characters/%s/fx/fx_cop_land", (const char*)c->unk134);
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        unk1C.fn_800FE2E8(name, &cells, 4, static_cast<Class_800FDA70*>(c), &m, -1);
        unk14++;
        return 0;
    }
    case 4:
        if (unkC->fn_800063C4()) {
            unk14 = 5;
            c->unk254 = 10;
        }
        if (unk28 < 4 && OSGetTime() - unk30.unk0 > 0x2D) {
            Class_800E8328* g = c->unk26C[1].get();
            g->fn_800E8328(unk28 % 2 + 1);
            Vec m = c->unk26C[1]->unk24->fn_801084EC("m_muzzle");
            float x = fn_801941FC(-8, 8) * 2;
            float y = fn_801941FC(-8, 8) * 2;
            Vec v(0.0f, 0.0f, fn_801941FC(8, 0x18));
            if (x == 0.0f) {
                x += unk28 + 2;
            }
            v.unk0 = x;
            if (y == 0.0f) {
                y += unk28 + 2;
            }
            v.unk4 = y;
            fn_vecops_inline2(v, fn_801941FC(0xF, 0x16));
            g = c->unk26C[1].get();
            g->unk30 = Vec(v);
            c->unk26C[1]->unk3C = 1;
            g = c->unk26C[1].get();
            g->fn_v03();
            g->fn_v05();
            unk30.fn_80193504_inline();
            unk28++;
        }
        break;
    case 5:
        c->fn_8006AEFC(0x6E, 2);
        unkC->fn_80047DC0(0x3C, 0x78);
        unk14++;
        return 0;
    case 6:
        unkC->unk7C = 1;
        c->fn_8006AEFC(0x6F, 4);
        unkC->fn_80049D84();
        unk14++;
        return 0;
    case 7:
        unkC->fn_801847B0();
        c->fn_8006AEFC(0x32, 2);
        return 1;
    }
    return 3;
}

// Fires one of the character's guns ahead of it
class Class_80014DE4 : public Class_8000E4D0 {
public:
    Class_80014DE4() : unk14(0) {}
    virtual int fn_801849B8();

    Class_801960B8_Ref<Class_80149CAC> unk14;  // its target
    int unk1C;  // state
    int unk20;  // which gun
    Vec unk24;  // the projectile's velocity
};

int Class_80014DE4::fn_801849B8()
{
    // NON-MATCHING: 63 of 174 instructions differ (ours has 7 fewer), starting before the call to
    // Class_80044144::fn_80049870.
    Class_800683D4* c = unkC->unk28;
    if (unk1C == 0) {
        unk1C = 1;
    }
    if (unk1C == 1) {
        unkC->fn_80049870(0);
        unk1C++;
        return 0;
    }
    if (unk1C == 2) {
        Class_800E8328* g = c->unk26C[unk20].get();
        if (g) {
            Vec m = g->unk24->fn_801084EC("m_muzzle");
            Vec d = c->unk7C - m;
            fn_vecops_inline2(d, 0.1f);
            unk24 = c->fn_8014A354().fn_8018EF1C();
            float x = unk24.unk0 + d.unk0;
            unk24.unk8 = -0.5f;
            unk24.unk4 += d.unk4;
            unk24.unk0 = x;
            fn_vecops_inline2(unk24, c->unk26C[unk20]->unk18->unk30);
            c->unk26C[unk20]->unk30 = unk24;
            g = c->unk26C[unk20].get();
            g->fn_v03();
            g->fn_v05();
        }
    }
    return 1;
}

extern int lbl_803BE33C;  // Aku's piranhas
extern int lbl_803BE340;
Class_80192DE8* fn_80084FBC();  // the effects' timer manager

void fn_8001B1D0(Class_80044144* ai, Class_800ECCE8* path);
void fn_8001B270(Class_80044144* ai, Class_800ECCE8* path);
void fn_8001B30C(Class_80044144* ai);

// The Aku piranha: swims its path, bites, and splits into babies when it is hit
class Class_80015168 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x4];
    Class_800ECCE8* unk1C;  // its path
    int unk20;
    char unk24[0xC];
    Struct_80149624_Hit unk30;
    char unk7C[0x4];  // the size is 0x80 (new in the original)
};

static void fn_8001509C(Class_80044144* ai, const char* arg)
{
    Class_80015168* const t = new Class_80015168;
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x1000);
    t->unk14 = 0;
    t->unk1C = fn_800ECCE8(arg);
    t->unk20 = 0;
    ai->fn_8004E558(t);
}

int Class_80015168::fn_801849B8()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; 137 of 469 instructions differ
    // (ours has 9 fewer), starting before the call to fn_8001B1D0.
    int n = lbl_803BE33C;
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk1B8 = 0;
    if (n < 1) {
        c->fn_v22(0);
        return 1;
    }
    if (c->unk22C != (c->unk22C / 10000) * 10000 && unk14 < 0x14) {
        if (n < 2) {
            c->fn_v22(0);
            return 1;
        }
        unk14 = 0x14;
    }
    switch (unk14) {
    case 0:
        fn_8001B1D0(ai, unk1C);
        unk14++;
        return 2;
    case 1:
        fn_8001B30C(ai);
        unk14++;
        return 2;
    case 2:
        fn_8001B270(ai, unk1C);
        unk14++;
        return 2;
    case 3:
        if (20.0f < fn_vecops_inline3(c->unk7C, fn_8000E52C_inline()->unk7C)) {
            return 3;
        }
        unk14 = 4;
    case 4:
        ai->fn_801847B0();
        fn_8001B30C(ai);
        unk14++;
        return 2;
    case 5:
        fn_8001B1D0(ai, unk1C);
        unk14++;
        return 2;
    case 6: {
        Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
        if (l.unk4 > 0.0f) {
            float s = c->unk134->unk118;
            float v = s / lbl_803BE33C + 20.0f;
            ai->fn_80048488(0x3C, 0x84, 0.0f, 1, v > s ? s : v);
        } else {
            float s = c->unk134->unk118;
            float v = s / lbl_803BE33C + 20.0f;
            ai->fn_80048488(0x3C, 0x84, 0.0f, -1, v > s ? s : v);
        }
        unk14 = 2;
        return 0;
    }
    case 0x14: {
        Vec pos(c->unk7C.unk0, c->unk7C.unk4, c->unk134->unkFC * c->unk134->unk100 + c->unk7C.unk8);
        Mat m;
        fn_801952B0(m, pos);
        Class_800FE1A0 fx;
        {
            Class_80107BB0_Vec4 cells(fn_8014A850(c));
            fx.fn_800FE22C("characters/aku_piranha/fx/fx_piranha_big_smoke", &cells, 3, 0, &m, fn_80084FBC(), 5);
        }
        ai->fn_80047CFC(3, 0);
        unk14++;
        return 0;
    }
    case 0x15: {
        Vec pos = c->unk7C;
        Quat q = c->fn_8014A354();
        float s = fn_80194800_inline(q.fn_8018D71C_inline());
        if (q.unkC < 0.0f) {
            s = -s;
        }
        q.fn_8018DD74_inline3(q.unk0 * s, q.unk4 * s, q.unk8 * s, q.unkC * s);
        float step = 6.2831855f / lbl_803BE33C;
        lbl_803BE340 = 0;
        for (int i = 0; i < lbl_803BE33C;) {
            i++;
            Struct_8006C170 d;
            d.unk8 = fn_8006C2DC("aku_piranha");
            d.unkC = "aku_piranha_baby bosspath";
            d.unk0 = c->unk17C.unk0;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            float a = i * step * 0.5f;
            Quat r(0.0f, 0.0f, sinf(a), cosf(a));
            Vec off;
            r.fn_8018E92C(Vec(0.0f, 2.0f, 0.0f), off);
            d.unk20 = r;
            d.unk14.fn_80194800_inline4(pos.unk0 + off.unk0, pos.unk4 + off.unk4, pos.unk8);
            d.unk10 = c->unk78;
            Class_800683D4* e = d.fn_8006C204(0);
            e->fn_8006AD64(0.2f);
            e->fn_8006B464(0x14);
            e->unk220 = 200.0f;
            e->unk1B8 = 0;
        }
        c->fn_v22(1);
        unk14++;
        return 3;
    }
    default:
        return 3;
    }
    unk14++;
    return 2;
}

extern int lbl_803BE344;
extern int lbl_803BE348;

// Swims to a point
class Class_800158BC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();

    Vec unk14;    // where to
    float unk20;  // speed
    float unk24;  // how close is close enough (squared)
    int unk28;
    int unk2C;  // the animation it was playing
};

int Class_800158BC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_800683D4_Params* p = c->unk134;
    Vec d = unk14 - c->unk7C;
    d[2] = 0.0f;
    float d2 = d.fn_80194800_inline2();
    if (d2 > unk24) {
        float rate = p->unk120;
        float r = 180.0f / (fn_vecops_inline3(c->unk7C, unk14) / unk20);
        // NON-MATCHING: the original's clamp is the bso form (cror eq, lt), which every written-out
        // and inline form here turns into fsel
        if (rate < r) {
            r = rate;
        }
        int done;
        Quat q = fn_8003F3B0(r, c->fn_8014A354(), d, &done);
        if (done) {
            return 1;
        }
        Vec v = c->fn_8014A8DC(Vec(0.0f, unk20, 0.0f)) - c->unk7C;
        ai->fn_80006310(q, v, 1, 0);
        if (unk28) {
            Vec e = unk14 - c->unk7C;
            e[2] = 0.0f;
            float e2 = e.fn_80194800_inline2();
            if (e2 >= d2 && ++lbl_803BE348 > 5) {
                return 4;
            }
        }
        return 3;
    }
    return 4;
}

// Circles a point
class Class_80015B20 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // radius
    float unk18;  // angle
    Vec unk1C;  // the center
    int unk28;
};

static inline double fn_80015B20_inline(double x, double lo, double hi)  // wraps an angle
{
    double r = fmod(x - lo, hi - lo);
    if (r < 0.0) {
        r += hi - lo;
    }
    return r + lo;
}

int Class_80015B20::fn_801849B8()
{
    // NON-MATCHING: register allocation differs near the call to fn_8003F3B0.
    Class_800683D4* c = unkC->unk28;
    Vec off = c->unk7C - unk1C;
    float a = atan2f(off.unk4, off.unk0);
    unk18 = fn_80015B20_inline(a + 0.05, -3.141592653589793, 3.141592653589793);
    Vec d(cosf(unk18), sinf(unk18), 0.0f);
    fn_vecops_inline2(d, unk14);
    d += unk1C;
    Vec v = d - c->unk7C;
    v.unk8 = 0.0f;
    fn_vecops_inline2(v, c->unk134->unk118 / 60.0f);
    int done;
    Quat q = fn_8003F3B0(360.0f, c->fn_8014A354(), v, &done);
    c->fn_800683D4(lbl_803C020C->scheduler->unk18, c->unk7C + v, q);
    return 3;
}

void fn_8001B39C(Class_80044144* ai, Class_800ECCE8* path);

// A piranha baby swimming its path, until there are few enough of them
class Class_80015DAC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x4];
    int unk1C;  // the point it swims to
    Class_80193504 unk20;
    Class_800ECCE8* unk28;  // its path
    char unk2C[0xC];
    int unk38;
};

int Class_80015DAC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (lbl_803BE33C < 2) {
        ai->fn_801847B0();
        fn_8001509C(ai, "bosspath");
        return 1;
    }
    if (unk38 - 3 >= lbl_803BE33C || 10.0f < unk20.fn_80193504() || lbl_803BE344) {
        lbl_803BE344 = 1;
        c->unk1B8 = 1;
        ai->fn_801847B0();
        fn_8001B39C(ai, unk28);
        return 1;
    }
    switch (unk14) {
    case 0: {
        unk1C = fn_801941C0(unk28->fn_v00());
        const Struct_8009F438& pt = unk28->fn_v01(unk1C);
        float s = c->unk134->unk118;
        ai->fn_800494D0(s + s, 3.0f, pt.unk0, 1);
        unk14++;
        return 0;
    }
    case 1:
        fn_8001B30C(ai);
        unk14++;
        return 2;
    case 2:
        fn_8001B270(ai, unk28);
        unk14++;
        return 2;
    case 3:
        if (fn_vecops_inline3(c->unk7C, fn_8000E52C_inline()->unk7C) <= 7.0f) {
            unk14 = 4;
        } else {
            return 3;
        }
    case 4:
        ai->fn_801847B0();
        fn_8001B30C(ai);
        unk14++;
        return 2;
    case 5: {
        Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
        if (l.unk4 > 0.0f) {
            ai->fn_80048488(0x3C, 0x2A, 0.0f, 1, 0.0f);
        } else {
            ai->fn_80048488(0x3C, 0x2A, 0.0f, -1, 0.0f);
        }
        unk14++;
        return 0;
    }
    case 6:
        unk14 = 1;
        return 0;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

// Swims back to the start of its path, then becomes the piranha again
class Class_80016074 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x4];
    int unk1C;  // facing the point
    Class_800ECCE8* unk20;  // its path
};

int Class_80016074::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (fn_vecops_inline3(unk20->fn_v01(0).unk0, c->unk7C) > 15.0f) {
        ai->fn_801847B0();
        Quat q = fn_8003F3B0(270.0f, c->fn_8014A354(), unk20->fn_v01(0).unk0 - c->unk7C, &unk1C);
        Vec v = c->fn_8014A8DC(Vec(0.0f, c->unk134->unk110, 0.0f)) - c->unk7C;
        ai->fn_80006310(q, v, 1, 0);
        if (!unk1C) {
            return 3;
        }
    } else {
        if (unk1C) {
            return 3;
        }
    }
    fn_8001509C(ai, "bosspath");
    return 1;
}

// Swims to a random point of its path
class Class_80016294 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x8];
    int unk20;
    Class_800ECCE8* unk24;  // its path
};

int Class_80016294::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_800478DC(2);
        unk14++;
        return 3;
    case 1: {
        unk20 = fn_801941C0(unk24->fn_v00());
        const Struct_8009F438& p = unk24->fn_v01(unk20);
        float r = 3.0f;
        float s = c->unk134->unk110;
        Class_800158BC* t = new Class_800158BC;
        t->unk14 = p.unk0;
        t->unk20 = s;
        t->unk24 = r;
        t->unk28 = 1;
        ai->fn_8004E558(t);
        return 0;
    }
    }
    return 3;
}

// A piranha's bite: knocks the player back when it touches it
class Class_800163D0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
};

int Class_800163D0::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 145 of 282 instructions differ (ours has 8 more),
    // starting before the call to fn_800D435C.
    Class_800683D4* c = unkC->unk28;
    Class_800683D4* p = fn_8000E52C_inline();
    float d = fn_vecops_inline3(c->unk7C, p->unk7C);
    if (d < c->fn_8014A3BC() + fn_8000E52C_inline()->fn_8014A3BC() + 1.0f) {
        p = fn_8000E52C_inline();
        if (p->unk18C != 99 && p->unk18C != 0x57 && !p->unk1B8) {
            int damage = fn_800D435C(c->unk134);
            Vec v = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
            v.unk4 = fn_80194800_inline5(v.unk0) * 0.5f;
            v[2] = 0.0f;
            fn_vecops_inline2(v, 16.0f);
            if (c->unk22C < 1000) {
                fn_vecops_inline2(v, 12.0f);
            }
            v = c->fn_8014A8DC(v) - c->unk7C;
            v = v + Vec(0.0f, 0.0f, fn_80194800_inline6(800.0f));
            int msg[2];
            msg[0] = 0x2A;
            msg[1] = (int)c;
            fn_8000E52C_inline()->fn_8014A464(msg);
            fn_8000E52C_inline()->fn_8014A464(&Struct_80006514_Msg(c, c->fn_8014A2F0(), 0.8f, damage, -1, 0));
            fn_8000E52C_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, 0));
        }
    }
    return 3;
}

// The piranha babies coming together again
class Class_80016818 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x10];
    Class_800ECCE8* unk28;  // its path
    char unk2C[0x4];
    Class_80193504 unk30;
};

int Class_80016818::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80049644(Vec(unk28->fn_v01(0).unk0));
        unk14++;
        return 0;
    case 1: {
        ai->fn_801847B0();
        Vec to = unk28->fn_v01(0).unk0;
        to[2] = c->unk7C.unk8;
        ai->fn_8004A098(c->unk134->unk110, 40.0f, to, 0);
        unk14++;
        return 0;
    }
    case 2:
        c->fn_8006AEFC(0x58, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 3:
        if (lbl_803BE340) {
            lbl_803BE340++;
            c->fn_v22(1);
            return 1;
        }
        lbl_803BE340 = 1;
        c->unk1B8 = 1;
        unk14++;
    case 4: {
        c->fn_8006AEFC(2, 2);
        c->fn_8006AD64(lbl_803BE340 * c->unk134->unk100 / 9.0f);
        Vec at(unk28->fn_v01(0).unk0);
        at[2] += 1.0f;
        c->fn_8006B21C(0.0f, at, 0, at, c->fn_8014A354());
        ai->fn_80005318(c->fn_8014A354());
        if (lbl_803BE340 != lbl_803BE33C) {
            return 3;
        }
        c->fn_8006B464(lbl_803BE340 * 10000);
        fn_8001509C(ai, "bosspath");
        unk14++;
        return 0;
    }
    case 5:
        return 1;
    case 50:
        return 3;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

void fn_80016BF4(Class_80044144* ai);

// A piranha baby, hit
class Class_80016B04 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
};

int Class_80016B04::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (c->unk22C == 0) {
            fn_80016BF4(ai);
            lbl_803BE33C--;
            return 1;
        }
        if (c->unk22C > 1000) {
            ai->fn_801847B0();
            fn_8001509C(ai, "bosspath");
            c->unk1B8 = 1;
            return 1;
        }
        unk14 = 1;
    case 1:
        unk14 = 2;
    case 2:
        unkC->fn_80049D84();
        unk14++;
        return 0;
    case 3:
        c->unk1B8 = 0;
        return 1;
    }
    return 1;
}

// A piranha baby breaking up (like jackmain/unk_80006514.cpp's bat robot boss)
class Class_80016C98 : public Class_8000E4D0 {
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

void fn_80016BF4(Class_80044144* ai)
{
    Class_80016C98* t = new Class_80016C98;
    t->unk260 = ai->unk28->unk224 / 60.0f * 0.75f;
    t->unk264 = 0;
    t->unk250 = 1;
    ai->fn_8004E558(t);
}

// Plays the character's explosion (or break) effect where it is
static inline void fn_8000E52C_inline4(Class_800FE1A0& fx, Class_800683D4* c, const char* fmt)
{
    Vec pos = c->unk7C;
    char name[256];
    sprintf(name, fmt, (const char*)c->unk134);
    Mat m;
    if (fn_8000E418(name, 0)) {
        pos.unk8 = pos.unk8 - (c->fn_8014A3BC() * c->unk134->unkF8);
        c->fn_8014A354().fn_8018EDFC(pos, m);
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
    } else {
        c->fn_8014A354().fn_8018EDFC(pos, m);
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
    }
}

int Class_80016C98::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 96 of 190 instructions differ
    // (ours has 2 fewer), starting before the call to sprintf.
    Class_800683D4* c = unkC->unk28;
    if (unk264 == 0) {
        fn_8000E52C_inline4(unk254, c, "characters/%s/fx/fx_break");
        c->fn_8006BBD4(0, 0);
        unk264++;
    }
    if (--unk250 < 1) {
        c->fn_v22(1);
    }
    return 3;
}

extern Vec4 lbl_80389154;
extern Vec4 lbl_80389164;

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
    const char* fn_80016F90_inline_rel() const { return (const char*)this + unk0; }
    const char* fn_80016F90_inline() const
    {
        return unk0 == 1 ? 0 : fn_80016F90_inline_rel();
    }
    Struct_8000CF3C_Ptr& operator=(const Struct_8000CF3C_Ptr& o)
    {
        const char* p = o.fn_80016F90_inline();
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

// The rez/derez effect's settings (the same inline as jackmain/unk_80006514.cpp's)
struct Struct_8000CF3C {
    void fn_80016F90();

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

void Struct_8000CF3C::fn_80016F90()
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

// Hurts the player when it touches it (Aku's legs)
class Class_80017144 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x8];
};

int Class_80017144::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    float d = fn_vecops_inline3(c->unk7C, fn_8000E52C_inline()->unk7C);
    float r = c->fn_8014A3BC();
    if (d < r + fn_8000E52C_inline()->fn_8014A3BC() + 2.0f) {
        Class_800683D4* p = fn_8000E52C_inline();
        if (p->unk18C != 99 && p->unk18C != 0x57 && !p->unk1B8) {
            int damage = fn_800D435C(c->unk134);
            fn_8000E52C_inline()->fn_8014A464(&Struct_80006514_Msg(c, c->fn_8014A2F0(), 0.8f, damage, -1, 0));
        }
    }
    return 3;
}

void fn_8001B724(Class_80044144* ai, const Vec& at, int anim, int mode, int a);
void fn_8001B7EC(Class_80044144* ai, const Vec& at, int anim, int mode, int a);
void fn_8001B8B4(Class_80044144* ai, const Vec& at, int anim, int mode, int a, float t);
extern int lbl_803BE34C;

// Aku's legs: turns to face the player, then stomps, kicks or throws
class Class_80017300 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x4];
    int unk1C;  // the turning animation
    char unk20[0xC];
    float unk2C;
};

int Class_80017300::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk1B8 = 1;
    switch (unk14) {
    case 0:
        ai->unk7C = 1;
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2: {
        Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
        if (l.unk0 < -1.0f) {
            unk1C = 0x81;
            c->fn_8006AEFC(0x34, 2);
        } else if (l.unk0 > 1.0f) {
            unk1C = 0x82;
            c->fn_8006AEFC(0x35, 2);
        } else {
            unk1C = 0x7C;
            c->fn_8006AEFC(2, 2);
        }
        unk14 = 4;
        return 3;
    }
    case 4:
        if (5 >= lbl_803BE34C) {
            Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
            l.unk0 = 0.0f;
            fn_8001B724(ai, l, unk1C, 4, 1);
            lbl_803BE34C++;
            unk14 = 2;
            return 0;
        }
        if (fn_801941C0(10) < 3) {
            Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
            l.unk0 = 0.0f;
            fn_8001B7EC(ai, l, 0x7D, 4, 0);
        } else if (fn_801941C0(10) <= 4 && lbl_803BE34C != 6) {
            Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
            l.unk0 = 0.0f;
            fn_8001B724(ai, l, unk1C, 4, 1);
            lbl_803BE34C = 0;
        } else {
            ai->fn_801847B0();
            Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
            l.unk0 = 0.0f;
            fn_8001B8B4(ai, l, unk1C, 4, 2, unk2C);
            lbl_803BE34C = 10;
            unk14 = 1;
            return 0;
        }
        unk14 = 2;
        return 0;
    }
    return 3;
}

// Fires one of its guns at the player after an animation
class Class_8001761C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;  // where to aim
    int unk20;  // state
    int unk24;  // which gun
    int unk28;  // the animation
    int unk2C;
    Vec unk30;  // the projectile's velocity
};

// Aims a gun at the player
static inline void fn_8001761C_inline(Class_800683D4* c, const int& i, Vec& v)
{
    Vec m = c->unk26C[i]->unk24->fn_801084EC("m_muzzle");
    Vec a = m;
    a.unk8 = 0.0f;
    Vec b = fn_8000E52C_inline()->unk7C;
    b.unk8 = 0.0f;
    Vec aim(0.0f, fn_vecops_inline3(a, b), fn_8000E52C_inline()->unk7C.unk8 - m.unk8);  // unused: only its stores are left
    v = fn_8000E52C_inline()->unk7C - m;
    fn_vecops_inline2(v, c->unk26C[i]->unk18->unk30);
}

static inline void fn_8001761C_inline2(Class_800683D4* c, const int& i, Vec v)  // fires it
{
    c->unk26C[i]->unk30 = v;
    Class_800E8328* g = c->unk26C[i].get();
    g->fn_v03();
    g->fn_v05();
}

int Class_8001761C::fn_801849B8()
{
    // NON-MATCHING: 94 of 183 instructions differ (ours has 2 fewer), starting before the call to
    // Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk20 == 0) {
        c->fn_8006AEFC(unk28, unk2C);
        unk20++;
    }
    if (unk20 == 1) {
        if (unk24 == 0) {
            ai->fn_80047CFC(0x50, 0);
        } else if (unk24 == 1) {
            ai->fn_80047CFC(0x1C, 0);
        } else {
            ai->fn_80047CFC(0x1C, 0);
        }
        unk20++;
        return 0;
    }
    if (unk20 == 2 && c->unk26C[unk24].get()) {
        fn_8001761C_inline(c, unk24, unk30);
        fn_8001761C_inline2(c, unk24, unk30);
    }
    ai->fn_80047CFC(0xF, 0);
    return 1;
}

// The same, with a fireball
class Class_800178F8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;  // where to aim
    int unk20;  // state
    int unk24;  // which gun
    int unk28;  // the animation
    int unk2C;
    Vec unk30;  // the projectile's velocity
};

int Class_800178F8::fn_801849B8()
{
    // NON-MATCHING: 100 of 190 instructions differ (ours has 7 fewer), starting before the call to
    // Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk20 == 0) {
        c->fn_8006AEFC(unk28, unk2C);
        unk20++;
    }
    if (unk20 == 1) {
        if (unk24 == 0) {
            ai->fn_80047CFC(0x50, 0);
        } else {
            ai->fn_80047CFC(0x1C, 0);
        }
        unk20++;
        return 0;
    }
    if (unk20 == 2 && c->unk26C[unk24].get()) {
        fn_8001761C_inline(c, unk24, unk30);
        c->unk26C[unk24]->unk44 = "fireball";
        fn_8001761C_inline2(c, unk24, unk30);
    }
    ai->fn_80047CFC(0x1E, 0);
    return 1;
}

// Turns, then fires a gun at a point ahead of it
class Class_80017BF0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;  // where to aim
    int unk20;  // state
    int unk24;  // which gun
    int unk28;  // the animation
    int unk2C;
    Vec unk30;  // the projectile's velocity
    float unk3C;
};

int Class_80017BF0::fn_801849B8()
{
    // NON-MATCHING: the original calls Class_80044144::fn_80047CFC where ours inlines it; the
    // original's stack frame is 0x10 bytes larger; an if/else is laid out the other way round; 128
    // of 191 instructions differ (ours has 3 fewer), starting before the call to
    // Class_80044144::fn_80044144.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk20 == 0) {
        ai->fn_80044144(c->unk134->unk120, 3.0f, 1);
    } else if (unk20 == 1) {
        c->fn_8006AEFC(unk28, unk2C);
        if (unk24 != 0) {
            if (unk24 == 1) {
            ai->fn_80047CFC(0x1C, 0);
        } else {
            ai->fn_80047CFC(0x1C, 0);
        }
        } else {
            ai->fn_80047CFC(0x50, 0);
        }
    } else {
        if (unk20 == 2 && c->unk26C[unk24].get()) {
            Vec m = c->unk26C[unk24]->unk24->fn_801084EC("m_muzzle");
            Vec a = m;  // unused: only its stores are left
            a.unk8 = 0.0f;
            Vec b = fn_8000E52C_inline()->unk7C;  // unused
            b.unk8 = 0.0f;
            Vec to = c->fn_8014A8DC(Vec(0.0f, unk3C, fn_8000E52C_inline()->unk7C.unk8 - m.unk8 - 1.0f));
            unk30 = to - c->unk7C;
            fn_vecops_inline2(unk30, c->unk26C[unk24]->unk18->unk30);
            fn_8001761C_inline2(c, unk24, unk30);
        }
        ai->fn_80047CFC(0x14, 0);
        return 1;
    }
    unk20++;
    return 0;
}

// Aku, hit
class Class_80017EEC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
};

int Class_80017EEC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        c->fn_8006B58C((int)c->unk230);
        if (!c->unk22C) {
            c->fn_v22(0);
            return 1;
        }
        unk14++;
    case 1:
        c->fn_8006AEFC(0x71, 4);
        unk14++;
    case 2:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 3:
        c->unk1B8 = 1;
        return 1;
    }
    return 1;
}

extern int lbl_803BE350;
extern int lbl_803BE354;
extern int lbl_803BE358;
extern int lbl_803BE35C;
extern int lbl_803BE360;
extern int lbl_803BE364;
void fn_8001BD64(Class_80044144* ai);
void fn_8001BDF4(Class_80044144* ai);
void fn_8001BEA4(Class_80044144* ai);
void fn_8001BF5C(float t, Class_80044144* ai);
void fn_8001C018(Class_80044144* ai);
void fn_8001C498(Class_80044144* ai, int anim, int mode);

// Aku: alternates his attacks with turning to the player
class Class_80017FE8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x10];  // the size is 0x28 (new in the original)
};

int Class_80017FE8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk1B8 = 1;
    switch (unk14) {
    case 0:
        fn_8001BF5C(15.0f, ai);
        unk14++;
        return 2;
    case 1:
        lbl_803BE364 = 0;
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 2;
    case 2:
        if (lbl_803BE358) {
            lbl_803BE358 = 0;
            c->fn_8006AEFC(0x9C, 4);
            ai->fn_80049D84();
            unk14++;
            return 0;
        }
        unk14 = 3;
    case 3:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 4: {
        float t = ai->Class_80191558::unk8->unk18;
        ai->fn_80047DC0((int)(t * 30.0f), (int)(t * 60.0f));
        unk14++;
        return 0;
    }
    case 5:
        fn_8001BD64(ai);
        unk14++;
        return 0;
    case 6:
        lbl_803BE364 = 0;
        lbl_803BE35C += fn_801941FC(1, 3);
        unk14 = 1;
        return 3;
    case 7:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 2;
    case 8:
    case 100:
        fn_8001C018(ai);
        unk14++;
        return 1;
    }
    return 3;
}

// Where an effect plays
struct Struct_8006F780_Pos {
    Struct_8006F780_Pos(const Vec& p, int cell) : unk0(p), unkC(cell) {}

    Vec unk0;
    int unkC;  // its cell
};

// Aku's attack choice: flame wave, stomp, fireballs, or the puddle
class Class_800181FC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x4];
    Vec unk1C;  // where the wave starts
};

int Class_800181FC::fn_801849B8()
{
    // NON-MATCHING: the shared `return 1` block is the early exit's; in the original it is case
    // 0x19's, after its call (a goto there splits case 11's cross-jumped tail)
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (3 < lbl_803BE35C) {
        return 1;
    }
    lbl_803BE364 = 1;
    switch (unk14) {
    case 0:
        if (!(c->unk224 < 1.0f)) {
            if (lbl_803BE350 + lbl_803BE354 >= 3) {
                unk14 = 0x32;
            } else {
                int n = fn_801941FC(1, 5) * 10;
                unk14 = n;
                if (n == lbl_803BE360) {
                    if (n != 10) {
                        unk14 = n - 10;
                    } else {
                        unk14 = fn_801941FC(2, 5) * 10;
                    }
                }
            }
            lbl_803BE360 = unk14;
            return 3;
        }
        return 1;
    case 10:
        c->fn_8006AEFC(0x85, 4);
        unk14++;
    case 11: {
        unk1C = c->unk7C;
        unk1C.unk8 = c->unk134->unkFC * c->unk134->unk100 + unk1C.unk8;
        Struct_800FB90C id = fn_8014A850(c);
        Struct_8006F780_Pos at(unk1C, id.unk0);
        Class_8006F59C::fn_8006F780("characters/aku_legs/fx/fx_flame_wave", (const Struct_8006F56C*)&at, c, 1, lbl_8038AE7C, 1.0f, 30.0f, 0.6f, 2.0f)->fn_8006EC50();
        ai->fn_80049D84();
        return 1;
    }
    case 0x14:
        c->unk26C[1]->fn_800E8328(1);
        unk14++;
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
        fn_8001C498(ai, 0x86, 3);
        unk14++;
        return 3;
    case 0x1E:
        c->fn_8006AEFC(0x87, 4);
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
        fn_8001BDF4(ai);
        unk14++;
        return 2;
    case 0x19:
    case 0x26:
        ai->fn_80049D84();
        return 1;
    case 0x28:
        if (fn_801941FC(0, 2)) {
            unk14 = 0;
            return 3;
        }
        c->unk26C[0]->fn_800E8328(2);
        fn_8001C498(ai, 0x88, 2);
        return 1;
    case 0x32:
        c->unk26C[3]->fn_800E8328(2);
        c->unk26C[4]->fn_800E8328(2);
        fn_8001BEA4(ai);
        return 1;
    }
    return 3;
}

// What a gun fires (game/unk_800E9838.cpp)
Struct_800E8328_Params* fn_800EB4BC(const char* name);
static inline void fn_800184F8_inline(Struct_800C2FE0& d, const Struct_800E8328_Params* g, Class_800683D4* c)
{
    const int* p = (const int*)g;
    d.unk0 = (const char*)p[3];
    d.unk8 = (const char*)p[4];
    d.unkC = (const char*)p[5];
    d.unk4 = (const char*)p[6];
    d.unk20 = p[0x14];
    d.unk28 = p[0x15];
    if (p[0x11] > 0) {
        d.unk18 = p[0x11];
    } else {
        d.unk18 = fn_800D435C(c->unk134);
    }
    d.unk1C = ((const float*)p)[0x10];
}

static inline void fn_800184F8_inline2(Class_800C1388* proj, const Struct_800E8328_Params* g)
{
    const float* f = (const float*)g;
    if (!proj) {
        return;
    }
    if (f[0xC] != 0.0f) {
        proj->fn_800C1644(((const char* const*)g)[3], 1, (int)(f[0xE] / f[0xC] * 60.0f));
    } else {
        proj->fn_800C1644((*(((const char* const*)g) + 3)), 1, (int)(60.0f * f[0xE]));
    }
}

// Throws stars at the player
class Class_800184F8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    Struct_801084EC_At unk18;  // where they come from, and its cell
};

int Class_800184F8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        unk14 = 1;
        ai->fn_80047DC0(1, 0x5A);
        return 0;
    case 1: {
        Class_800683D4* p = fn_8000E52C_inline();
        Vec l = p->fn_8014A8BC(p->unk7C);
        l.unk0 += fn_8019412C(-2.0f, 2.0f);
        l.unk4 += fn_8019412C(3.0f, 6.0f);
        l[2] += fn_8019412C(0.5f, 3.0f);
        unk18.unk0 = c->fn_8014A8DC(l);
        unk18.unkC = fn_8014A850(c).unk0;
        {
            std::auto_ptr<Class_801089B0> a(new Class_801089B0);
            a->fn_80107F98(*(const char**)((const char*)fn_800EB4BC("stars") + 0x24), (const Struct_80107F98*)&unk18, 5);
        }
        ai->fn_80047CFC(*(int*)((char*)c->unk134 + 0x200), 0);
        unk14++;
        return 0;
    }
    case 2: {
        Struct_800E8328_Params* g = fn_800EB4BC("stars");
        Struct_800C2FE0 d;
        fn_800184F8_inline(d, g, c);
        Vec v = fn_8000E52C_inline()->unk7C - unk18.unk0;
        fn_vecops_inline2(v, g->unk30);
        Vec w(0.0f, 0.0f, 0.0f);
        fn_800184F8_inline2(fn_800C2FE0(&d, c, (const Struct_800C1388_At*)&unk18, &v, &w, 0, ((const float*)g)[0xF]), g);
        return 1;
    }
    }
    return 3;
}

// Fires two shots from one of the guns, slightly apart
class Class_800188C4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    Struct_801084EC_At unk18;
    int unk28;  // which gun
};

int Class_800188C4::fn_801849B8()
{
    // NON-MATCHING: 72 of 330 instructions differ (ours has 2 more), starting before the call to
    // Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(0x89, 4);
        unk14++;
        ai->fn_80047CFC(*(int*)((char*)c->unk134 + 0x208), 0);
        return 3;
    case 1: {
        if (!(!lbl_803BE354 || (lbl_803BE350 <= lbl_803BE354 && lbl_803BE350))) {
            unk28 = 4;
        } else {
            unk28 = 3;
        }
        Vec m = c->unk26C[unk28]->unk24->fn_801084EC("m_muzzle");
        Vec v = fn_8000E52C_inline()->unk7C - m;
        fn_vecops_inline2(v, c->unk26C[unk28]->unk18->unk30);
        fn_8001761C_inline2(c, unk28, v);
        if (lbl_803BE350 > lbl_803BE354) {
            unk28 = 3;
        } else {
            unk28 = 4;
        }
        Struct_800E8328_Params* g = c->unk26C[unk28]->unk18;
        Struct_800C2FE0 d;
        fn_800184F8_inline(d, g, c);
        v.unk8 = v.unk8 - 0.1;
        v.unk0 += 1.0f;
        fn_vecops_inline2(v, g->unk30);
        Vec w(0.0f, 0.0f, 0.0f);
        fn_800184F8_inline2(fn_800C2FE0(&d, c, (const Struct_800C1388_At*)&m, &v, &w, 0, ((const float*)g)[0xF]), g);
        v.unk0 -= 2.0f;
        fn_vecops_inline2(v, g->unk30);
        w.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
        fn_800184F8_inline2(fn_800C2FE0(&d, c, (const Struct_800C1388_At*)&m, &v, &w, 0, ((const float*)g)[0xF]), g);
        lbl_803BE350 = 0;
        lbl_803BE354 = 0;
        ai->fn_80049D84();
        unk14++;
    }
    }
    return 1;
}

// Aku fading out, flying to another point of his path and fading in again
class Class_80018DE4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;  // how far from the player he goes
    Class_800ECCE8* unk1C;  // his path
    char unk20[0xC];
    float unk2C;  // his opacity
};

int Class_80018DE4::fn_801849B8()
{
    // NON-MATCHING: 23 of 200 instructions differ (ours has 1 fewer), starting before the call to
    // fn_801941FC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    const Vec& cp = c->unk7C;
    float d = fn_vecops_inline3(cp, fn_8000E52C_inline()->unk7C);
    switch (unk14) {
    case 0:
        if (unk2C < 1.0f) {
            unk2C += 0.016666668f;
            c->unk224 = unk2C;
            return 3;
        }
        c->unk224 = 1.0f;
        unk14++;
    case 1:
        if ((d <= unk18 || 3 < lbl_803BE35C) && !lbl_803BE364) {
            unk14++;
            return 0;
        }
        return 3;
    case 2:
        if (0.0f < unk2C) {
            unk2C -= 0.016666668f;
            c->unk224 = unk2C;
            return 3;
        }
        c->unk224 = 0.0f;
        unk14 = 3;
        return 3;
    case 3: {
        Vec p = fn_8000E52C_inline()->unk7C;
        if (0.0f < unk18) {
            do {
                p = unk1C->fn_v01(fn_801941FC(0, unk1C->fn_v00())).unk0;
            } while (fn_vecops_inline3(fn_8000E52C_inline()->unk7C, p) < unk18);
        }
        p[2] = cp.unk8;
        ai->fn_8004A098(100.0f, 1.0f, p, 0);
        unk14++;
        return 0;
    }
    case 4:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 5:
        if (unk2C < 1.0f) {
            unk2C += 0.016666668f;
            c->unk224 = unk2C;
            return 3;
        }
        c->unk224 = 1.0f;
        lbl_803BE35C = 0;
        unk14 = 1;
        return 3;
    case 6:
        return 1;
    case 10:
        unk14 = 1;
        break;
    }
    return 3;
}

// Aku turning into the puddle
class Class_80019104 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x10];  // the size is 0x28 (new in the original)
};

int Class_80019104::fn_801849B8()
{
    Class_80044144* const ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        {
            Struct_8006C170 d;
            d.unk8 = fn_8006C2DC("aku_puddle");
            d.unkC = "aku_puddle";
            d.unk0 = c->unk17C.unk0;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            d.unk20 = c->fn_8014A354();
            Vec p = c->fn_8014A2F0();
            d.unk14 = p;
            d.unk14.unk8 = c->unk134->unkFC * c->unk134->unk100 + d.unk14.unk8 - d.unk8->unkFC * d.unk8->unk100;
            d.unk10 = c->unk78;
            d.unk3C = 1;
            Class_800683D4* e = d.fn_8006C204(0);
            e->fn_8006AEFC(0x9C, 4);
            e->unk1B8 = 0;
        }
        c->fn_8006AEFC(0x9D, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 1:
        c->fn_v22(1);
        return 1;
    }
    return 3;
}

// Aku turning into his legs
class Class_800192B4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x10];  // the size is 0x28 (new in the original)
};

int Class_800192B4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk1B8 = 1;
    switch (unk14) {
    case 0:
        {
            Struct_8006C170 d;
            d.unk8 = fn_8006C2DC("aku_legs");
            d.unkC = "aku_legs";
            d.unk0 = c->unk17C.unk0;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            d.unk20 = c->fn_8014A354();
            Vec p = c->fn_8014A2F0();
            d.unk14 = p;
            d.unk14.unk8 = c->unk134->unkFC * c->unk134->unk100 + d.unk14.unk8 - d.unk8->unkFC * d.unk8->unk100;
            d.unk10 = c->unk78;
            d.unk3C = 1;
            d.fn_8006C204(0)->fn_8006AEFC(0x9C, 4);
        }
        lbl_803BE358 = 1;
        c->fn_8006AEFC(0x9D, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 1:
        c->fn_v22(1);
        return 1;
    }
    return 3;
}

extern int lbl_803BE368;
void fn_8001C1EC(float t, Class_80044144* ai);
void fn_8001C28C(Class_80044144* ai, int frames);

// Aku's puddle when it is hit
class Class_8001C2F8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    int unk18;  // frames left
};

// Aku's puddle: spreads, moves around and turns back into Aku's legs near the player
class Class_80019464 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    char unk18[0x10];
    Class_800ECCE8* unk28;  // its path
};

int Class_80019464::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (lbl_803BE368) {
        lbl_803BE368 = 0;
        ai->fn_801847B0();
        unk14 = 10;
    }
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(0x9C, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 1:
        ai->fn_800432F8(c, 0, "characters/aku_puddle/fx/fx_puddle", 0, 0, 1, 10000);
        unk14++;
        return 2;
    case 2:
        fn_8001C1EC(5.0f, ai);
        unk14++;
        return 2;
    case 3:
        fn_8001C28C(ai, 600);
        unk14++;
        return 2;
    case 4:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 5: {
        Vec p = unk28->fn_v01(fn_801941FC(0, unk28->fn_v00())).unk0;
        p[2] = c->unk7C.unk8;
        ai->fn_8004A098(c->unk134->unk110, 1.0f, p, 0);
        unk14++;
        return 0;
    }
    case 6:
        ai->fn_80047DC0(0x3C, 0xB4);
        unk14++;
        return 0;
    case 7:
        if (10.0f > fn_vecops_inline3(c->unk7C, fn_8000E52C_inline()->unk7C) && fn_801941FC(0, 5) >= 3) {
            unk14++;
        } else {
            unk14 = 3;
        }
        return 3;
    case 8: {
        Vec l = c->fn_8014A8BC(fn_8000E52C_inline()->unk7C);
        if (l.unk4 > 0.0f) {
            ai->fn_80048DE0(0x85, 4);
        } else {
            ai->fn_80048DE0(0x86, 4);
        }
        unk14 = 4;
        return 0;
    }
    case 10: {
        Class_800192B4* t = new Class_800192B4;
        t->unk14 = 0;
        ai->fn_8004E558(t);
        unk14++;
        return 1;
    }
    default:
        return 3;
    }
    unk14++;
    return 0;
}

// Aku's puddle hurts the player and pushes it away when it touches it
class Class_800197E8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;
    char unk1C[0xC];
};

int Class_800197E8::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 57 of 203 instructions differ
    // (ours has 1 fewer), starting before the call to fn_800D435C.
    Class_800683D4* c = unkC->unk28;
    if (c->unk1B8 == 0) {
        float d = fn_vecops_inline3(c->unk7C, fn_8000E52C_inline()->unk7C);
        float r = c->fn_8014A3BC();
        if (d < r + fn_8000E52C_inline()->fn_8014A3BC()) {
            Class_800683D4* p = fn_8000E52C_inline();
            if (p->unk18C == 0x48) {
            } else if (p->unk18C == 0x49) {
            } else {
                p->fn_8014A464(&Struct_80006514_Msg(c, c->unk7C, 0.0f, fn_800D435C(c->unk134), -1, 0));
                Vec v = (fn_8000E52C_inline()->unk7C - c->unk7C).fn_80194800_inline3();
                v = v * 10.0f + Vec(0.0f, 0.0f, 25.0f);
                fn_8000E52C_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, fn_800D435C(c->unk134)));
            }
        }
    }
    return 1;
}

// Aku's puddle, hit: it fades and Aku's legs come back at the point of his path farthest from
// the player
class Class_80019B14 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    float unk18;  // its opacity
    Class_800ECCE8* unk1C;  // the path
};

int Class_80019B14::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 80 of 211 instructions differ,
    // starting before the call to Class_800683D4::fn_8006B58C.
    Class_800683D4* c = unkC->unk28;
    if (c->unk22C == 0) {
        c->fn_v22(0);
    }
    switch (unk14) {
    case 0:
        c->fn_8006B58C((int)c->unk230);
        c->fn_8006AEFC(0x70, 4);
        unk14++;
    case 1:
        if (0.0f < unk18) {
            unk18 -= 0.016666668f;
            c->unk224 = unk18;
            return 3;
        }
        unk14++;
    case 2:
        break;
    default:
        return 1;
    }
    lbl_803BE358 = 0;
    Struct_8006C170 d;
    d.unk8 = fn_8006C2DC("aku_legs");
    d.unkC = "aku_legs bosspath";
    d.unk0 = c->unk17C.unk0;
    d.unk4 = c->unk184;
    d.unk38 = 0;
    d.unk20 = c->fn_8014A354();
    float best = 0.0f;
    Vec at = fn_8000E52C_inline()->unk7C;
    for (int i = 0; i < unk1C->fn_v00(); i++) {
        float dist = fn_vecops_inline3(fn_8000E52C_inline()->unk7C, unk1C->fn_v01(i).unk0);
        if (dist > best) {
            at = unk1C->fn_v01(i).unk0;
            best = dist;
        }
    }
    at.unk8 = c->unk134->unk100 * c->unk134->unkFC + at.unk8 - d.unk8->unkFC * d.unk8->unk100;
    d.unk14 = at;
    d.unk10 = c->unk78;
    d.unk3C = 1;
    d.fn_8006C204(0)->unk224 = 1.0f;
    c->fn_v22(1);
    return 1;
}

// Fires the gun that goes with the mode at the player, or plays the animation if it can't
class Class_80019E60 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
    int unk18;  // the animation
    int unk1C;  // the mode
};

int Class_80019E60::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    int g = 0;
    if (unk14 == 0) {
        unkC->fn_80044144(0.0f, 0.0f, 1);
        unk14 = 1;
        return 3;
    }
    if (unk14 == 1) {
        switch (unk1C) {
        case 3:
            g = 1;
            if (c->unk26C[1].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 4:
            g = 2;
            if (c->unk26C[2].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 5:
            g = 3;
            if (c->unk26C[3].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 6:
            g = 4;
            if (!c->unk26C[4].get()) {
                unk14 = 3;
            } else {
                unk14 = 2;
            }
            break;
        case 1:
            unk14 = 3;
            break;
        case 2:
        default:
            unk14 = unkC->unk28->unk26C[0].get() ? 2 : 3;
            break;
        }
    }
    if (unk14 == 2) {
        Struct_80149624_Hit hit;
        Vec m = c->unk26C[g]->unk24->fn_801084EC("m_muzzle");
        Vec to = fn_8000E52C_inline()->unk7C;
        if (fn_800476E4(c, 0.1f, m, to, &hit, 0x10) && hit.unk3C == fn_8000E52C_inline()) {
            unkC->fn_80049944((Class_800683D4*)hit.unk3C, unk18, 4, g, 0, 0);
            c->unk1B8 = 0;
            unk14 = 4;
            return 0;
        }
        return 1;
    } else if (unk14 == 3) {
        unkC->fn_80048DE0(unk18, 4);
        c->unk1B8 = 0;
        unk14 = 4;
        return 3;
    } else if (unk14 == 4) {
        unkC->fn_80049D84();
        unk14++;
        return 0;
    }
    return 1;
}

// Aku, hit by a baseball
class Class_8001BBE4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // step
};

// The behaviours' registrations (the factories and handlers are below)
static void fn_8001A664(Class_80044144* ai, const char* arg);
static void fn_8001A6F4(Class_80044144* ai, const char* arg);
static void fn_8001A7B4(Class_80044144* ai, const char* arg);
static void fn_8001A900(Class_80044144* ai, const char* arg);
static void fn_8001B0F8(Class_80044144* ai, const char* arg);
void fn_8001B4F0(Class_80044144* ai, const char* arg);
static void fn_8001B428(Class_80044144* ai, const int* msg);
static void fn_8001B668(Class_80044144* ai, const char* arg);
void fn_8001BA40(Class_80044144* ai, const char* arg);
static void fn_8001B95C(Class_80044144* ai, const int* msg);
static void fn_8001BCC0(Class_80044144* ai, const char* arg);
static void fn_8001C138(Class_80044144* ai, const char* arg);
void fn_8001BB84(Class_80044144* ai, const char* arg);
static void fn_8001BAA0(Class_80044144* ai, const int* msg);
void fn_8001C3EC(Class_80044144* ai, const char* arg);
static void fn_8001C31C(Class_80044144* ai, const int* msg);

JACK_BEHAVIOUR("scotsman", fn_8001A6F4);
JACK_BEHAVIOUR("cop_sit", fn_8001A7B4);
JACK_BEHAVIOUR("cop", fn_8001A900);
JACK_BEHAVIOUR("cop_path", fn_80011598);
JACK_BEHAVIOUR("cop_message", fn_80014280);
JACK_BEHAVIOUR("aku_piranha", fn_8001509C);
JACK_BEHAVIOUR("aku_piranha_baby", fn_8001B0F8);
JACK_BEHAVIOUR("aku_piranha_baby_ouch", fn_8001B4F0);
JACK_BEHAVIOUR("aku_piranha_baby_ouch_message", fn_8001B428);
JACK_BEHAVIOUR("aku_dragon", fn_8001B668);
JACK_BEHAVIOUR("aku_dragon_ouch", fn_8001BA40);
JACK_BEHAVIOUR("aku_dragon_ouch_message", fn_8001B95C);
JACK_BEHAVIOUR("aku_legs", fn_8001BCC0);
JACK_BEHAVIOUR("aku_puddle", fn_8001C138);
JACK_BEHAVIOUR("aku_ouch", fn_8001BB84);
JACK_BEHAVIOUR("aku_ouch_message", fn_8001BAA0);
JACK_BEHAVIOUR("aku_puddle_ouch", fn_8001C3EC);
JACK_BEHAVIOUR("aku_puddle_ouch_message", fn_8001C31C);
JACK_BEHAVIOUR("minion_new", fn_8001A664);
JACK_BEHAVIOUR("whip_minion_message", fn_8000E868);
JACK_BEHAVIOUR("kid_trapped", fn_8000E52C);

int lbl_803BE33C = 9;  // Aku's piranhas
int lbl_803BE340 = 9;
int lbl_803BE344 = 0;
int lbl_803BE348 = 0;
int lbl_803BE34C = 0;
int lbl_803BE350 = 0;  // stars that hit Aku
int lbl_803BE354 = 0;  // arrows that hit Aku
int lbl_803BE358 = 0;
int lbl_803BE35C = 0;
int lbl_803BE360 = 0;  // Aku's last attack
int lbl_803BE364 = 0;
int lbl_803BE368 = 0;

static void fn_8001A664(Class_80044144* ai, const char* arg)
{
    Class_8000F420* t = new Class_8000F420;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

static void fn_8001A6F4(Class_80044144* ai, const char* arg)
{
    Class_80010D10* t = new Class_80010D10;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 25.0f;
    }
    ai->fn_8004E558(t);
}

static void fn_8001A7B4(Class_80044144* ai, const char* arg)
{
    Class_8001113C* t = new Class_8001113C;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = fn_801941FC(0xF, 0x11);
    }
    ai->unk28->unk23C = 0;
    ai->unk28->fn_8006AEFC(4, 2);
    t->unk20.fn_80193504_inline();
    ai->fn_8004E558(t);
}

static void fn_8001A900(Class_80044144* ai, const char* arg)
{
    Class_80011A94* t = new Class_80011A94;
    if (strlen(arg) != 0) {
        t->unk1C = atof(arg) + fn_801941FC(0, 2);
    } else {
        t->unk1C = fn_801941FC(0xF, 0x14);
    }
    t->unk18 = 0;
    t->unk20.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    t->unk14 = 0.0f;
    ai->fn_8004E558(t);
}

Class_800125F0::Class_800125F0()
{
}

void Class_800125F0::fn_80184D14()
{
    for (int i = 0; i < 3; i++) {
        if (!unk58[i].fn_800FE5E0()) {
            unk58[i].fn_800FE3B8(0);
        }
        if (!unk7C[i].fn_800FE5E0()) {
            unk7C[i].fn_800FE3B8(0);
        }
    }
    if (unkC4) {
        unkC4->fn_80144B5C();
    }
}

void fn_8001ABD8()
{
}

void fn_8001ABDC(Class_80044144* ai)
{
    Class_80013EB4* t = new Class_80013EB4;
    t->unk1C = 0;
    t->unk18 = 0.0f;
    t->unk24 = 1;
    ai->unk7C = 1;
    ai->fn_8004E558(t);
}

void fn_8001ACB0(Class_80044144* ai)
{
    Class_80014750* t = new Class_80014750;
    t->unk14 = 0;
    *(int*)t->unk18 = ai->unk28->unk18C;
    t->unk28 = 0;
    t->unk38.fn_80194800_inline4(0.0f, 0.0f, -50.0f);
    ai->fn_8004E558(t);
}

void fn_8001ADC0(Class_80044144* ai, Class_800683D4* target, int a)
{
    Class_80014DE4* t = new Class_80014DE4;
    t->unk14.fn_801960B8_inline3(target);
    t->unk20 = a;
    t->unk1C = 0;
    ai->fn_8004E558(t);
}

void Class_800158BC::fn_80184D14()
{
    unk2C = unkC->unk28->unk18C;
}

void Class_800158BC::fn_80184D18()
{
    unkC->unk28->fn_8006AEFC(unk2C, 2);
}

void fn_8001AF48(float speed, float r2, Class_80044144* ai, const Vec& to, int a)
{
    Class_800158BC* t = new Class_800158BC;
    t->unk14 = to;
    t->unk20 = speed;
    t->unk24 = r2;
    t->unk28 = a;
    ai->fn_8004E558(t);
}

void fn_8001B01C(float r, Class_80044144* ai, const Vec& center)
{
    Class_80015B20* t = new Class_80015B20;
    t->unk28 = 0;
    t->unk14 = r;
    t->unk18 = 0.0f;
    t->unk1C = center;
    ai->unk28->fn_8006AEFC(0x28, 2);
    ai->fn_8004E558(t);
}

static void fn_8001B0F8(Class_80044144* ai, const char* arg)
{
    Class_80015DAC* t = new Class_80015DAC;
    Class_800683D4* c = ai->unk28;
    c->fn_8014A8FC(c->unk88 | 0x1000);
    t->unk14 = 0;
    t->unk28 = fn_800ECCE8(arg);
    t->unk1C = 0;
    t->unk20.fn_80193504_inline();
    t->unk38 = lbl_803BE33C;
    lbl_803BE344 = 0;
    ai->fn_8004E558(t);
}

void fn_8001B1D0(Class_80044144* ai, Class_800ECCE8* path)
{
    Class_80016074* t = new Class_80016074;
    t->unk14 = 0;
    t->unk20 = path;
    t->unk1C = 1;
    ai->fn_8004E558(t);
}

void fn_8001B270(Class_80044144* ai, Class_800ECCE8* path)
{
    Class_80016294* t = new Class_80016294;
    t->unk24 = path;
    t->unk14 = 0;
    t->unk20 = 0;
    ai->fn_8004E558(t);
}

void fn_8001B30C(Class_80044144* ai)
{
    Class_800163D0* t = new Class_800163D0;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_8001B39C(Class_80044144* ai, Class_800ECCE8* path)
{
    Class_80016818* t = new Class_80016818;
    t->unk28 = path;
    *(int*)(t->unk18 + 8) = lbl_803BE33C;
    t->unk14 = 0;
    t->unk30.fn_80193504_inline();
    *(int*)(t->unk18 + 0xC) = 0;
    ai->fn_8004E558(t);
}

static void fn_8001B428(Class_80044144* ai, const int* msg)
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
        fn_8001B4F0(ai, 0);
    }
}

void fn_8001B4F0(Class_80044144* ai, const char* arg)
{
    Class_80016B04* t = new Class_80016B04;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_8001B5D0(Class_80044144* ai)
{
    Class_80017144* t = new Class_80017144;
    t->unk14 = 0;
    *(int*)((char*)t + 0x1C) = 3;
    ai->fn_8004E558(t);
}

static void fn_8001B668(Class_80044144* ai, const char* arg)
{
    Class_80017300* t = new Class_80017300;
    Class_800683D4* c = ai->unk28;
    c->fn_8014A8FC(c->unk88 | 0x1000);
    t->unk14 = 0;
    t->unk1C = 2;
    t->unk2C = atof(arg);
    ai->fn_8004E558(t);
}

void fn_8001B724(Class_80044144* ai, const Vec& at, int anim, int mode, int a)
{
    Class_8001761C* t = new Class_8001761C;
    t->unk14 = at;
    t->unk20 = 0;
    t->unk24 = a;
    t->unk28 = anim;
    t->unk2C = mode;
    ai->fn_8004E558(t);
}

void fn_8001B7EC(Class_80044144* ai, const Vec& at, int anim, int mode, int a)
{
    Class_800178F8* t = new Class_800178F8;
    t->unk14 = at;
    t->unk20 = 0;
    t->unk24 = a;
    t->unk28 = anim;
    t->unk2C = mode;
    ai->fn_8004E558(t);
}

void fn_8001B8B4(Class_80044144* ai, const Vec& at, int anim, int mode, int a, float d)
{
    Class_80017BF0* t = new Class_80017BF0;
    t->unk14 = at;
    t->unk20 = 0;
    t->unk24 = a;
    t->unk28 = anim;
    t->unk2C = mode;
    t->unk3C = d;
    ai->fn_8004E558(t);
}

static void fn_8001B95C(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3 && (const char*)msg[8] && strcmp("fireball", (const char*)msg[8]) == 0) {
        c->unk230 = msg[6];
        c->fn_8006B444(0.0f);
        c->fn_8006B918((const Vec*)(msg + 2), 0);
        fn_8001BA40(ai, 0);
    }
}

void fn_8001BA40(Class_80044144* ai, const char* arg)
{
    Class_80017EEC* t = new Class_80017EEC;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

static void fn_8001BAA0(Class_80044144* ai, const int* msg)
{
    if (msg[0] == 3 && (const char*)msg[8]) {
        if (strcmp("star", (const char*)msg[8]) == 0) {
            lbl_803BE350++;
        } else if (strcmp("arrow", (const char*)msg[8]) == 0) {
            lbl_803BE354++;
        } else if (strcmp("baseball", (const char*)msg[8]) == 0) {
            fn_8001BB84(ai, 0);
        }
    }
}

void fn_8001BB84(Class_80044144* ai, const char* arg)
{
    Class_8001BBE4* t = new Class_8001BBE4;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

int Class_8001BBE4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(0x70, 4);
        unk14++;
    case 1:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 2:
        ai->fn_801847B0();
        fn_8001C018(ai);
        unk14++;
        return 1;
    }
    return 1;
}

static void fn_8001BCC0(Class_80044144* ai, const char* arg)
{
    Class_80017FE8* t = new Class_80017FE8;
    Class_800683D4* c = ai->unk28;
    c->fn_8014A8FC(c->unk88 | 0x1000);
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_8001BD64(Class_80044144* ai)
{
    Class_800181FC* t = new Class_800181FC;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_8001BDF4(Class_80044144* ai)
{
    Class_800184F8* t = new Class_800184F8;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_8001BEA4(Class_80044144* ai)
{
    Class_800188C4* t = new Class_800188C4;
    t->unk14 = 0;
    t->unk28 = 3;
    ai->fn_8004E558(t);
}

void fn_8001BF5C(float t2, Class_80044144* ai)
{
    Class_80018DE4* t = new Class_80018DE4;
    t->unk14 = 0;
    t->unk18 = t2;
    t->unk1C = fn_800ECCE8("bosspath");
    t->unk2C = 0.0f;
    ai->fn_8004E558(t);
}

void fn_8001C018(Class_80044144* ai)
{
    Class_80019104* t = new Class_80019104;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_8001C0A8(Class_80044144* ai)
{
    Class_800192B4* t = new Class_800192B4;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

static void fn_8001C138(Class_80044144* ai, const char* arg)
{
    Class_80019464* t = new Class_80019464;
    Class_800683D4* c = ai->unk28;
    c->fn_8014A8FC(c->unk88 | 0x1000);
    t->unk14 = 0;
    t->unk28 = fn_800ECCE8("bosspath");
    ai->fn_8004E558(t);
}

void fn_8001C1EC(float t2, Class_80044144* ai)
{
    Class_800197E8* t = new Class_800197E8;
    t->unk14 = 0;
    t->unk18 = t2;
    ai->fn_8004E558(t);
}

void fn_8001C28C(Class_80044144* ai, int frames)
{
    Class_8001C2F8* t = new Class_8001C2F8;
    t->unk18 = frames;
    t->unk14 = 0;
    lbl_803BE368 = 0;
    ai->fn_8004E558(t);
}

int Class_8001C2F8::fn_801849B8()
{
    if (--unk18 < 1) {
        lbl_803BE368 = 1;
    }
    return 3;
}

static void fn_8001C31C(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3 && !c->unk1B8 && (const char*)msg[8] &&
        strcmp("double_jump_attack", (const char*)msg[8]) == 0) {
        c->unk230 = 500.0f;
        c->fn_8006B444(0.0f);
        c->fn_8006B918((const Vec*)(msg + 2), 0);
        fn_8001C3EC(ai, 0);
    }
}

void fn_8001C3EC(Class_80044144* ai, const char* arg)
{
    Class_80019B14* t = new Class_80019B14;
    t->unk14 = 0;
    t->unk18 = 1.0f;
    t->unk1C = fn_800ECCE8("bosspath");
    ai->fn_8004E558(t);
}

void fn_8001C498(Class_80044144* ai, int anim, int mode)
{
    Class_80019E60* t = new Class_80019E60;
    t->unk14 = 0;
    t->unk18 = anim;
    t->unk1C = mode;
    ai->fn_8004E558(t);
}

// The resource lookups' copies (the calls go to the first ones)
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource

inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

inline void* fn_8000E418(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'node', a);
}

#include "elem/unk_static88.h"
