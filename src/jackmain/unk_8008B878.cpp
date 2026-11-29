#line 2 "c:/ad/jack/src/jackmain/unk_8008B878.cpp"
// The game's platform types, made by name from the level's surfaces: shrines (buying health, zen,
// power and sword levels with essence), essence locks and locks (opened with a key), switches,
// ladders, relics, traps, respawn points and water. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: the original also has a copy of the overlay map's erase (first copy
// fn_8004C604, this one at 8008C258) from a header not identified yet, and 0x68 more .sbss bytes
// after lbl_803BFCD0.
#include <new>
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/platform.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/twig/restype.h"
#include "elem/unk_8008D2AC.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_800034C0.h"
#include "jackmain/unk_800DFF98.h"
#include "jackmain/missiontracker.h"
#include "jackmain/unk_800D46E4.h"
#include "elem/unk_basicstring.h"


extern Class_801053E8 lbl_803BFDA4;  // health bought (jackmain/missiontracker.cpp)
extern Class_801053E8 lbl_803BFDA8;  // power bought
extern Class_801053E8 lbl_803BFDAC;  // zen bought

// A message with a type, a sender and a value (0x20: the sword got better, 0x25: a switch or lock
// was used, 0x26: a shrine was used)
struct Struct_8008B878_Msg {
    Struct_8008B878_Msg(int type, Class_80149CAC* from, const int& value)
    {
        unk0 = type;
        unk4 = from;
        unk8 = value;
    }

    int unk0;
    Class_80149CAC* unk4;
    int unk8;
};

// A message with only a type and a sender (0x2F: a respawn point was reached)
struct Struct_8008D558_Msg {
    Struct_8008D558_Msg(int type, Class_80149CAC* from)
    {
        unk0 = type;
        unk4 = from;
    }

    int unk0;
    Class_80149CAC* unk4;
};

// A hit message (type 3)
struct Struct_8008D468_Hit {
    Struct_8008D468_Hit(Class_80149CAC* from, const Vec& p, float amount, int kind, int a, int b)
        : unk0(3), unk4(from), unk8(p), unk14(amount), unk18(kind), unk1C(a), unk20(b)
    {
    }

    int unk0;
    Class_80149CAC* unk4;
    Vec unk8;
    float unk14;
    int unk18;
    int unk1C;
    int unk20;
};

static inline Class_800683D4* fn_8008B878_inline()  // the player
{
    return (Class_800683D4*)lbl_803C020C->playerCritter;
}

// An essence lock: opened with a key by the player
class Class_8008CF1C : public Class_80126214 {
public:
    virtual ~Class_8008CF1C() {}
    virtual void fn_8008C5B4(int kind) { unk1D0 = kind; }
    int fn_8008C5BC() { return unk1D0; }
    Class_8008CF1C(const Struct_8012742C* p);
    virtual void fn_8014A464(const void* e);

    int unk1D0;  // which essence
    int unk1D4;  // locked
};

// A shrine: sells a health, zen, power or sword level for essence
class Class_8008D024 : public Class_80126214 {
public:
    virtual ~Class_8008D024() {}
    int fn_8008C5F4() { return unk1D0; }
    void fn_8008C5FC(int kind) { unk1D0 = kind; }
    void fn_8008C604(int a) { unk1D4 = a; }
    int fn_8008C60C() { return unk1D4; }
    Class_8008D024(const Struct_8012742C* p);
    virtual void fn_8014A464(const void* e);
    int fn_8008BA24();  // asks the player

    int unk1D0;  // 0 health, 1 zen, 2 power, 3 sword
    int unk1D4;  // the "not enough essence" message is up
};

// A switch: used once, or again after a delay
class Class_8008C664 : public Class_80126214 {
public:
    virtual ~Class_8008C664() {}
    Class_8008C664(const Struct_8012742C* p) : Class_80126214(p), unk1D4(0), unk1D8(unk8, 5) {}
    void fn_8008C6B8(float delay) { unk1D0 = delay; }
    void fn_8008C6C0(int a) { unk1D4 = a; }
    int fn_8008C6C8() { return unk1D4; }
    virtual void fn_8014A464(const void* e);

    float unk1D0;  // delay before it can be used again (0: never)
    int unk1D4;  // used
    Class_800DFF98 unk1D8;
    char unk1FC[4];  // the allocation is 0x200 (sim objects are sized to a multiple of 8)
};

// A lock: opened with a key
class Class_8008C700 : public Class_80126214 {
public:
    virtual ~Class_8008C700() {}
    Class_8008C700(const Struct_8012742C* p) : Class_80126214(p), unk1D0(0) {}
    void fn_8008C744(int a) { unk1D0 = a; }
    int fn_8008C74C() { return unk1D0; }
    virtual void fn_8014A464(const void* e);

    int unk1D0;  // open
    char unk1D4[4];  // the allocation is 0x1D8 (sim objects are sized to a multiple of 8)
};

// Hurts the player once when touched
class Class_8008C784 : public Class_80126214 {
public:
    virtual ~Class_8008C784() {}
    Class_8008C784(const Struct_8012742C* p) : Class_80126214(p), unk1D0(0) {}
    void fn_8008C7C8(int a) { unk1D0 = a; }
    int fn_8008C7D0() { return unk1D0; }
    virtual void fn_8014A464(const void* e);

    int unk1D0;  // done
};

// A respawn point
class Class_8008C808 : public Class_80126214 {
public:
    virtual ~Class_8008C808() {}
    Class_8008C808(const Struct_8012742C* p) : Class_80126214(p) {}
    virtual void fn_8014A464(const void* e);
};

// Water
class Class_8008D944 : public Class_80126214 {
public:
    Class_8008D944(const Struct_8012742C* p) : Class_80126214(p) {}
    virtual ~Class_8008D944() {}
    virtual void fn_8012883C(const Struct_8012883C* p)
    {
        unk198 = Struct_8012883C(0x8100);
    }
};

Class_800034C0* lbl_803BFCD0;  // the player's input
int lbl_803BE89C = 0;  // a shrine is asking
Class_8008D024* lbl_803BE8A0 = 0;  // the shrine that asked

void fn_8008D068(int yes);
void fn_8008D12C(int yes);
void fn_8008D1F0(int yes);

Class_80126214* fn_8008C844(const Struct_8012742C* p)  // water
{
    return fn_8008D688<Class_8008D944, Struct_8012742C>(p->unk1C, p);
}

Class_80126214* fn_8008C86C(const Struct_8012742C* p)
{
    Class_80126214* o = fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8012891C();
    }
    return o;
}

Class_80126214* fn_8008C8B0(const Struct_8012742C* p)  // trap
{
    Class_80126214* o = fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x400);
    }
    return o;
}

Class_80126214* fn_8008C8FC(const Struct_8012742C* p)  // lock
{
    Class_8008C700* o = fn_8008D688<Class_8008C700, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x100);
        o->unk8C |= 1;
    }
    return o;
}

Class_80126214* fn_8008C954(const Struct_8012742C* p)  // switch
{
    Class_8008C664* o = fn_8008D688<Class_8008C664, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x80);
        o->unk8C |= 1;
        o->fn_8008C6B8(0.0f);
    }
    return o;
}

Class_80126214* fn_8008C9B8(const Struct_8012742C* p)  // switch_reusable
{
    Class_8008C664* o = fn_8008D688<Class_8008C664, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x80);
        o->unk8C |= 1;
        o->fn_8008C6B8(3.0f);
    }
    return o;
}

Class_80126214* fn_8008CA1C(const Struct_8012742C* p)  // respawn
{
    Class_8008C808* o = fn_8008D688<Class_8008C808, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x800);
    }
    return o;
}

Class_80126214* fn_8008CA68(const Struct_8012742C* p)  // ladder_top
{
    Class_80126214* o = fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x20);
    }
    return o;
}

Class_80126214* fn_8008CAB4(const Struct_8012742C* p)  // ladder_bottom
{
    Class_80126214* o = fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 8);
    }
    return o;
}

Class_80126214* fn_8008CB00(const Struct_8012742C* p)  // ladder_rung
{
    Class_80126214* o = fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
    if (o) {
        o->fn_8014A8FC(o->unk88 | 0x10);
    }
    return o;
}

#define JACK_ESSENCE_LOCK(fn, kind)                                                            \
    Class_80126214* fn(const Struct_8012742C* p)                                               \
    {                                                                                          \
        Class_8008CF1C* o = fn_8008D688<Class_8008CF1C, Struct_8012742C>(p->unk1C, p);         \
        if (o) {                                                                               \
            o->fn_8008C5B4(kind);                                                              \
        }                                                                                      \
        return o;                                                                              \
    }

JACK_ESSENCE_LOCK(fn_8008CB4C, 2)  // essence_lock_wood
JACK_ESSENCE_LOCK(fn_8008CBA4, 1)  // essence_lock_water
JACK_ESSENCE_LOCK(fn_8008CBFC, 0)  // essence_lock_leaf
JACK_ESSENCE_LOCK(fn_8008CC54, 4)  // essence_lock_zombie
JACK_ESSENCE_LOCK(fn_8008CCAC, 5)  // essence_lock_shade
JACK_ESSENCE_LOCK(fn_8008CD04, 6)  // essence_lock_minion
JACK_ESSENCE_LOCK(fn_8008CD5C, 7)  // essence_lock_bounty_hunter
JACK_ESSENCE_LOCK(fn_8008CDB4, 3)  // essence_lock_slave_driver

#define JACK_SHRINE(fn, kind)                                                                  \
    Class_80126214* fn(const Struct_8012742C* p)                                               \
    {                                                                                          \
        Class_8008D024* o = fn_8008D688<Class_8008D024, Struct_8012742C>(p->unk1C, p);         \
        if (o) {                                                                               \
            o->fn_8008C5FC(kind);                                                              \
            o->unk8C |= 1;                                                                     \
        }                                                                                      \
        return o;                                                                              \
    }

JACK_SHRINE(fn_8008CE0C, 0)  // relic_boost_health
JACK_SHRINE(fn_8008CE50, 1)  // relic_boost_zen
JACK_SHRINE(fn_8008CE94, 2)  // relic_boost_power
JACK_SHRINE(fn_8008CED8, 3)  // sword_boost_power

Class_8008CF1C::Class_8008CF1C(const Struct_8012742C* p) : Class_80126214(p)
{
    unk1D4 = 1;
}

void Class_8008CF1C::fn_8014A464(const void* e)
{
    const Struct_800034C0_Msg0* m = (const Struct_800034C0_Msg0*)e;
    if (m->unk0 == 0) {
        if (unk1D4) {
            Class_800683D4* o = m->unk4 ? (Class_800683D4*)m->unk4->fn_8014A2D8() : 0;
            if (o == fn_8008B878_inline() && o->fn_8006B884() > 0) {
                o->fn_8006B868(-1);
                unk1D4 = 0;
                Class_80126214::fn_8014A464(e);
            }
        }
    } else {
        Class_80126214::fn_8014A464(e);
    }
}

Class_8008D024::Class_8008D024(const Struct_8012742C* p) : Class_80126214(p)
{
    unk1D4 = 0;
}

// The health shrine's answer
void fn_8008D068(int yes)
{
    lbl_803BE89C = 0;
    lbl_803BFCD0->unk1C = 1;
    lbl_803BFCD0->unk18 = 1;
    if (yes) {
        int price = g_pMissionTracker->unkF4[g_pMissionTracker->unk88 + 1];
        lbl_803BFDA4.fn_80105550(4.0f);
        fn_8008B878_inline()->fn_8006B668();
        g_pMissionTracker->unk84 += price;
        fn_8008B878_inline()->fn_8014A464(&Struct_8008B878_Msg(0x26, lbl_803BE8A0, 0));
    }
}

// The zen shrine's answer
void fn_8008D12C(int yes)
{
    lbl_803BE89C = 0;
    lbl_803BFCD0->unk1C = 1;
    lbl_803BFCD0->unk18 = 1;
    if (yes) {
        int price = g_pMissionTracker->unk114[g_pMissionTracker->unk90 + 1];
        lbl_803BFDAC.fn_80105550(4.0f);
        fn_8008B878_inline()->fn_8006B784();
        g_pMissionTracker->unk84 += price;
        fn_8008B878_inline()->fn_8014A464(&Struct_8008B878_Msg(0x26, lbl_803BE8A0, 1));
    }
}

// The power shrine's answer
void fn_8008D1F0(int yes)
{
    lbl_803BE89C = 0;
    lbl_803BFCD0->unk1C = 1;
    lbl_803BFCD0->unk18 = 1;
    if (yes) {
        int price = g_pMissionTracker->unk104[g_pMissionTracker->unk8C + 1];
        lbl_803BFDA8.fn_80105550(4.0f);
        g_pMissionTracker->unk84 += price;
        fn_8008B878_inline()->fn_8014A464(&Struct_8008B878_Msg(0x26, lbl_803BE8A0, 2));
    }
}

// The sword shrine's answer
void fn_8008B878(int yes)
{
    Class_80093A94* t = g_pMissionTracker;
    unsigned int element = t->m_whichRealm;
    lbl_803BE89C = 0;
    lbl_803BFCD0->unk1C = 1;
    lbl_803BFCD0->unk18 = 1;
    if (element < 4) {
        if (t->unk58 + t->unk64 > 29) {
            t->unk124[0] = 1;
            fn_8008B878_inline()->fn_8006B784();
            const char* names[4] = {"get_fire_sword_1", "get_crystal_sword_1", "get_ice_sword_1",
                                    "get_electric_sword_1"};
            fn_800D622C()->fn_800D60F0(names[element]);
            Struct_8008B878_Msg m(0x20, 0, 0);
            fn_8008B878_inline()->fn_8014A464(&m);
        }
        if (g_pMissionTracker->unk58 + g_pMissionTracker->unk64 > 59) {
            g_pMissionTracker->unk124[0] = 2;
            fn_8008B878_inline()->fn_8006B784();
            const char* names[4] = {"get_fire_sword_2", "get_crystal_sword_2", "get_ice_sword_2",
                                    "get_electric_sword_2"};
            fn_800D622C()->fn_800D60F0(names[element]);
            Struct_8008B878_Msg m(0x20, 0, 0);
            fn_8008B878_inline()->fn_8014A464(&m);
        }
    }
}

int Class_8008D024::fn_8008BA24()
{
    Class_8008D2AC<64> query;
    Class_8008D2AC<64>* q = &query;
    void (*answer)(int);
    lbl_803BE89C = 1;
    lbl_803BFCD0->unk1C = 0;
    lbl_803C020C->unkDC->unk14 = 0;
    switch (unk1D0) {
    case 0:
        q->fn_8008D2AC("health_%d_query", g_pMissionTracker->unk88 + 1);
        answer = fn_8008D068;
        break;
    case 1:
        q->fn_8008D2AC("zen_%d_query", g_pMissionTracker->unk90 + 1);
        answer = fn_8008D12C;
        break;
    case 2:
        q->fn_8008D2AC("power_%d_query", g_pMissionTracker->unk8C + 1);
        answer = fn_8008D1F0;
        break;
    case 3:
        q->fn_8008D2AC("sword_%d_query", g_pMissionTracker->unk8C + 1);
        answer = fn_8008B878;
        break;
    }
    lbl_803BE8A0 = this;
    fn_800D622C()->fn_800D4790(q->unk0, answer);
    return 1;
}

void Class_8008D024::fn_8014A464(const void* e)
{
    // NON-MATCHING: 21 of 235 instructions differ (ours has 2 more), starting before the call to
    // Class_80093A94::fn_80095838.
    const Struct_800034C0_Msg0* m = (const Struct_800034C0_Msg0*)e;
    if (lbl_803BE89C) {
        return;
    }
    if (m->unk0 == 0) {
        int price = 0;
        switch (unk1D0) {
        case 0:
            if (g_pMissionTracker->unk88 == 3) {
                return;
            }
            price = g_pMissionTracker->unkF4[g_pMissionTracker->unk88 + 1];
            break;
        case 1:
            if (g_pMissionTracker->unk90 == 3) {
                return;
            }
            price = g_pMissionTracker->unk114[g_pMissionTracker->unk90 + 1];
            break;
        case 2:
            if (g_pMissionTracker->unk8C == 3) {
                return;
            }
            price = g_pMissionTracker->unk104[g_pMissionTracker->unk8C + 1];
            break;
        case 3:
            if (g_pMissionTracker->fn_80095838() > 1) {
                return;
            }
            price = g_pMissionTracker->unk104[g_pMissionTracker->unk8C + 1];
            break;
        }
        Class_800683D4* o = m->unk4 ? (Class_800683D4*)m->unk4->fn_8014A2D8() : 0;
        if (o != fn_8008B878_inline()) {
            return;
        }
        if (g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84 >= price) {
            if (fn_800D622C()->unk30) {
                return;
            }
            fn_8008BA24();
        } else {
            lbl_803C020C->unkDC->unk14 = 0;
            switch (unk1D0) {
        case 0:
            if (unk1D4 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F4("health_shrine_declined");
                unk1D4 = 0;
            } else if (!fn_800D622C()->unk30 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F0("health_shrine_declined");
                unk1D4 = 1;
            }
            break;
        case 1:
            if (unk1D4 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F4("zen_shrine_declined");
                unk1D4 = 0;
            } else if (!fn_800D622C()->unk30 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F0("zen_shrine_declined");
                unk1D4 = 1;
            }
            break;
        case 2:
            if (unk1D4 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F4("power_shrine_declined");
                unk1D4 = 0;
            } else if (!fn_800D622C()->unk30 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F0("power_shrine_declined");
                unk1D4 = 1;
            }
            break;
        case 3:
            if (unk1D4 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F4("sword_shrine_declined");
                unk1D4 = 0;
            } else if (!fn_800D622C()->unk30 && m->unk8 != 0.0f) {
                fn_800D622C()->fn_800D60F0("sword_shrine_declined");
                unk1D4 = 1;
            }
            break;
            }
        }
        Class_80126214::fn_8014A464(e);
    } else {
        Class_80126214::fn_8014A464(e);
    }
}

// Class_800DFF98::fn_800DFF6C (the timer is done), inlined
static inline int fn_8008B878_inline2(const Class_800DFF98& t)
{
    return t.unk20 == 3;
}

void Class_8008C664::fn_8014A464(const void* e)
{
    const Struct_800034C0_Msg0* m = (const Struct_800034C0_Msg0*)e;
    if (m->unk0 == 0) {
        lbl_803BFCD0->unk1C = 1;
        lbl_803BFCD0->unk18 = 1;
        if (unk1D0 != 0.0f && fn_8008B878_inline2(unk1D8)) {
            unk1D8.fn_800E01F8();
            unk1D4 = 0;
        }
        Class_800683D4* o = m->unk4 ? (Class_800683D4*)m->unk4->fn_8014A2D8() : 0;
        if (!unk1D4 && o == fn_8008B878_inline()) {
            o->fn_8014A464(&Struct_8008B878_Msg(0x25, this, 0xDD));
            Class_80126214::fn_8014A464(e);
            if (unk1D0 != 0.0f) {
                unk1D8.fn_800E0068(unk1D0);
            }
            unk1D4 = 1;
        }
    } else {
        Class_80126214::fn_8014A464(e);
    }
}

void Class_8008C700::fn_8014A464(const void* e)
{
    const Struct_800034C0_Msg0* m = (const Struct_800034C0_Msg0*)e;
    if (m->unk0 == 0) {
        lbl_803BFCD0->unk1C = 1;
        lbl_803BFCD0->unk18 = 1;
        if (!unk1D0) {
            Class_800683D4* o = m->unk4 ? (Class_800683D4*)m->unk4->fn_8014A2D8() : 0;
            if (o->fn_8006B884() > 0 && o == fn_8008B878_inline()) {
                o->fn_8006B868(-1);
                o->fn_8014A464(&Struct_8008B878_Msg(0x25, this, 0xDE));
                Class_80126214::fn_8014A464(e);
                unk1D0 = 1;
            }
        }
    } else {
        Class_80126214::fn_8014A464(e);
    }
}

void Class_8008C784::fn_8014A464(const void* e)
{
    // NON-MATCHING: 14 of 60 instructions differ.
    const Struct_800034C0_Msg0* m = (const Struct_800034C0_Msg0*)e;
    if (m->unk0 != 2) {
        return;
    }
    Class_800683D4* o = m->unk4 ? (Class_800683D4*)m->unk4->fn_8014A2D8() : 0;
    if (o == fn_8008B878_inline() && !unk1D0) {
        o->fn_8014A464(&Struct_8008D468_Hit(this, unk7C, 0.0f, 0x19, 0, 0));
        unk1D0 = 1;
    }
}

void Class_8008C808::fn_8014A464(const void* e)
{
    const Struct_800034C0_Msg0* m = (const Struct_800034C0_Msg0*)e;
    if (m->unk0 != 2) {
        return;
    }
    Class_800683D4* o = m->unk4 ? (Class_800683D4*)m->unk4->fn_8014A2D8() : 0;
    if (o == fn_8008B878_inline()) {
        o->fn_8014A464(&Struct_8008D558_Msg(0x2F, 0));
    }
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

void fn_801260E4(const char* name, Func_80126214 f);  // elem/mud/platform.cpp

// Registers a platform type (like ELEM_RESTYPE)
class Class_801260E4_Reg {
public:
    Class_801260E4_Reg(const char* name, Func_80126214 f) { fn_801260E4(name, f); }
};

static Class_801260E4_Reg lbl_platform_0("essence_lock_wood", fn_8008CB4C);
static Class_801260E4_Reg lbl_platform_1("essence_lock_water", fn_8008CBA4);
static Class_801260E4_Reg lbl_platform_2("essence_lock_leaf", fn_8008CBFC);
static Class_801260E4_Reg lbl_platform_3("essence_lock_zombie", fn_8008CC54);
static Class_801260E4_Reg lbl_platform_4("essence_lock_shade", fn_8008CCAC);
static Class_801260E4_Reg lbl_platform_5("essence_lock_minion", fn_8008CD04);
static Class_801260E4_Reg lbl_platform_6("essence_lock_bounty_hunter", fn_8008CD5C);
static Class_801260E4_Reg lbl_platform_7("essence_lock_slave_driver", fn_8008CDB4);
static Class_801260E4_Reg lbl_platform_8("lock", fn_8008C8FC);
static Class_801260E4_Reg lbl_platform_9("switch", fn_8008C954);
static Class_801260E4_Reg lbl_platform_10("switch_reusable", fn_8008C9B8);
static Class_801260E4_Reg lbl_platform_11("ladder_top", fn_8008CA68);
static Class_801260E4_Reg lbl_platform_12("ladder_bottom", fn_8008CAB4);
static Class_801260E4_Reg lbl_platform_13("ladder_rung", fn_8008CB00);
static Class_801260E4_Reg lbl_platform_14("relic_boost_health", fn_8008CE0C);
static Class_801260E4_Reg lbl_platform_15("relic_boost_health_1", fn_8008CE0C);
static Class_801260E4_Reg lbl_platform_16("relic_boost_zen", fn_8008CE50);
static Class_801260E4_Reg lbl_platform_17("relic_boost_power", fn_8008CE94);
static Class_801260E4_Reg lbl_platform_18("sword_boost_power", fn_8008CED8);
static Class_801260E4_Reg lbl_platform_19("trap", fn_8008C8B0);
static Class_801260E4_Reg lbl_platform_20("respawn", fn_8008CA1C);
static Class_801260E4_Reg lbl_platform_21("water", fn_8008C844);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE8A4 = 0;
int lbl_803BE8A8 = 0;
int lbl_803BE8AC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
