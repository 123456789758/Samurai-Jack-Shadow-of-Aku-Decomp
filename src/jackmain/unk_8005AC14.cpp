#line 2 "c:/ad/jack/src/jackmain/unk_8005AC14.cpp"
// Behaviours of the factory's enemies and of the villagers: the gas plant, the slave driver (its
// electric blast and shock), the spiderbots and their tankbot, the drones, the villagers that run
// to a rescue node, and the chicken that grows when it is hit. Behaviour tasks of the AI
// controller, their factories and message handlers. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/unk_8008D2AC.h"
#include "elem/unk_8008D2AC.h"
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/unk_80149624.h"
#include "elem/unk_801435C8.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/mud/configtable.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/missiontracker.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_8006EC50.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/unk_8000E4D0.h"
#include "elem/unk_atof.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
unsigned long strlcpy(char* dst, const char* src, unsigned long size);  // strlcpy
CellId getThingCell(Thing* o);  // its cell
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void* fn_8000E418(const char* name, ResourceSet* a);  // a 'node' resource
void* fn_8000E4A4(const char* name, ResourceSet* a);  // a 'wave' resource
int fn_800D435C(Struct_800683D4_Params* p);  // its damage (jackmain/species.cpp)
void fn_8003A388(Class_80044144* ai, const char* event);  // jackmain/aicombat.cpp
void fn_80048EA0(Class_80044144* ai, const char* arg);   // "gas_plant" (jackmain/unk_8003F26C.cpp)
extern Mat g_identity;    // the identity
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" float ceilf(float x);

// Where a blast goes off
struct Struct_80054FE8_At {
    Struct_80054FE8_At(const Vec& p, const CellId& c) : unk0(p), unkC(c.mIndex) {}

    Vec unk0;
    unsigned long unkC;  // its cell
};

// What a character's unk17C points to: a base, at 0x3C, of a transform node it rides
class Class_8005A59C_Ride {
public:
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // a point

    int unk0;
};

// What makes a pickup (jackmain/pickup.cpp)
struct Struct_8009DE14 {
    Struct_8009DE14();
    ~Struct_8009DE14();

    int unk0;
    int unk4;
    int unk8;
    const char* unkC;  // its kind
    int unk10;
    void* unk14;  // its cell
    int unk18;
    Vec unk1C;   // position
    Quat unk28;  // rotation
};

class Class_8009B8BC {
public:
    Class_8009B8BC(const Struct_8009DE14& d, int* made);

    char unk0[200];
};

const char* fn_8009B7AC(const char* name);  // a pickup kind's name, if there is one (jackmain/pickup.cpp)

// A landing contact (type 2)
struct Struct_8005E540_Land {
    Struct_8005E540_Land(Class_800683D4* from, const Vec& p, const HitSurface* m) : unk8(p)
    {
        unk0 = 2;
        unk4 = from;
        unk14 = m;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;                         // the point
    const HitSurface* unk14;  // what it landed on
};

static inline Class_8005A59C_Ride* fn_8005AC14_inline(Class_800683D4* c)  // what it rides
{
    return (Class_8005A59C_Ride*)c->unk17C.mList;
}

// The gas plant's messages: a hit kills it when it runs out of health
void fn_800605CC(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    const Struct_80006514_Msg* m = (const Struct_80006514_Msg*)msg;
    if (*msg == 3 && c->unk23C == 0 && !c->unk1B8) {
        c->fn_8006B58C((int)c->fn_800685B8((float)m->unk18, m->unk1C));
        if (c->unk22C != 0) {
            fn_8004A328(ai, 0);
        } else {
            c->unk23C = 1;
            ai->fn_800606C0();
        }
    }
}

// The gas plant dies: it drops its pickups (honor coins by the player's missing health)
class Class_8005AC14 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
};

int Class_8005AC14::step()
{
    Class_800683D4* c = unkC->unk28;
    switch (unk14) {
    case 0:
        ((BoxTree*)g_sim->things)->removeLeaf((BoxTreeLeaf*)c);
        c->fn_8006AEFC(99, 4);
        unk14++;
        break;
    case 1:
        if (!unkC->fn_800063C4()) {
            break;
        }
        c->fn_8006BBD4(0, 0);
        Struct_8009DE14 d;
        d.unkC = fn_8009B7AC(c->unk134->unk210);
        if (d.unkC) {
            d.unk0 = (int)c->unk17C.mList;
            d.unk4 = c->unk184;
            d.unk1C = c->getCenter();
            d.unk28 = c->getRotation();
            d.unk8 = 0;
            d.unk14 = c->mZone;
            if (!strcmp(d.unkC, "honor_coin")) {
                ConfigTable t("controlSettings");
                int per = t.getInt("coinHonor", 2);
                int n = c->unk134->unk214;
                Class_800683D4* p = fn_8000E4D0_inline();
                int k = (int)ceilf((p->fn_8006B7F0() - fn_8000E4D0_inline()->unk230) / (float)per);
                if (k < n) {
                    n = k;
                }
                for (int i = 0; i < n; i++) {
                    new Class_8009B8BC(d, 0);
                }
            } else {
                new Class_8009B8BC(d, 0);
            }
        }
        c->fn_v22(0);
        return 1;
    }
    return 3;
}

void Class_80044144::fn_800606C0()
{
    Class_8005AC14* t = new Class_8005AC14;
    t->unk14 = 0;
    fn_8004E558(t);
}

// The slave driver's messages
void fn_8005AEB4(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    const Struct_80006514_Msg* m = (const Struct_80006514_Msg*)msg;
    switch (*msg) {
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
        if (c->unk23C != 3) {
            c->unk23C = 2;
            if (!c->unk1B8) {
                c->fn_8006B58C((int)c->fn_800685B8((float)m->unk18, m->unk1C));
                c->fn_8006B444(m->unk14);
            } else {
                c->fn_8006B444(m->unk14 * 0.25f);
            }
            fn_8004A328(ai, 0);
        }
        break;
    }
}

// "slave_driver_thunder": waits for the player to turn away, then sets off an electric blast
class Class_8005AFE8 : public Class_8000E4D0 {
public:
    virtual ~Class_8005AFE8();
    virtual int step();

    int unk14;
    float unk18;  // how close the player has to be
    Sound* unk1C;  // its shield's sound
    void* unk20;
};

void fn_80060720(Class_80044144* ai, const char* arg)
{
    Class_8005AFE8* t = new Class_8005AFE8;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 11.0f;
    }
    ai->unk28->unk23C = 1;
    t->unk1C = 0;
    t->unk20 = fn_8000E4A4("characters/slave_driver/fx/slave_sheild", 0);
    if (t->unk20 != 0) {
        t->unk1C = createSound((const SoundData*)t->unk20, 0x20, 0);
    }
    ai->fn_8004E558(t);
}

int Class_8005AFE8::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 258 instructions differ,
    // starting before the call to BehaviorScheduler::dropOthers.
    Class_800683D4* c = unkC->unk28;
    if (c->unk23C == 2) {
        unkC->dropOthers();
        c->unk23C = 1;
        unk14 = 0;
        return 0;
    }
    switch (unk14) {
    case 0:
        unkC->fn_80047944();
        unk14++;
        return 0;
    case 1:
        unkC->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2: {
        Class_800683D4* p = fn_8000E4D0_inline();
        if (fn_vecops_inline3(c->mPosition, p->mPosition) <= unk18) {
            Vec f = c->getRotation().getYAxis();
            Vec v = fn_8000E4D0_inline()->getVelocity();
            if (fn_vecops_inline(f, v) < 0.0f) {
                unk14++;
            }
        }
        return 3;
    }
    case 3:
        c->fn_8006AEFC(0x87, 4);
        unkC->fn_80047BE4(1.0f, 0);
        unk14++;
        return 0;
    case 4: {
        Struct_80054FE8_At blast(c->localToWorld(Vec(0.0f, 0.0f, 0.0f)), getThingCell(c));
        Class_8006F59C::fn_8006F780("characters/slave_driver/fx/fx_electro_blast", (const Struct_8006F56C*)&blast, c, 0, g_identity, (float)fn_800D435C(c->unk134), 0.8f, 1.0f, 1.0f)->fn_8006EC50();
        if (unk1C) {
            if (!unk1C->isPlaying()) {
                unk1C->play();
            }
            if (unk1C->is3D() != 0) {
                unk1C->setPosition(c->mPosition);
            }
        }
        unk14++;
    }
    case 5:
        c->unk23C = 3;
        unkC->fn_80047BE4(1.6f, 0);
        unk14++;
        return 0;
    default:
        return 3;
    case 6:
        c->fn_8006AEFC(2, 2);
        c->unk23C = 1;
        unkC->fn_80047BE4((float)randomInt(1, 3), 0);
        unk14++;
        return 0;
    case 7:
        unkC->dropOthers();
        unk14 = 0;
        return 0;
    }
    unk14++;
    return 0;
}

Class_8005AFE8::~Class_8005AFE8()
{
    if (unk1C) {
        unk1C->stop();
        unk1C->releaseWhenDone();
    }
}

// "slave_driver_guard": walks its path, guards the platform it stands on and shocks the player
class Class_8005B3F0 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    Class_800ECCE8* unk18;  // its path
};

int Class_8005B3F0::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 96 of 464 instructions differ
    // (ours has 2 fewer), starting before the call to Class_80044144::fn_800492B0.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (unk18) {
            ai->fn_800492B0(unk18);
            unk14++;
            return 2;
        }
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(7.0f);
        unk14++;
        return 0;
    case 2:
        ai->dropOthers();
        ai->fn_80047CFC(randomInt(1, 10), 0);
        unk14++;
        return 0;
    case 3: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        Class_8005A59C_Ride* r = fn_8005AC14_inline(c);
        if (!r) {
            return 1;
        }
        float dp = fn_vecops_inline3(pp, r->fn_v01(0));
        float dc = fn_vecops_inline3(cp, fn_8005AC14_inline(c)->fn_v01(0));
        if (dc < 5.0f || dp < dc) {
            float d = fn_vecops_inline3(pp, cp);
            if (d < 5.0f && fabsf(pp.mZ - cp.mZ) > 3.0f) {
                ai->dropOthers();
                unk14 = 0;
                return 3;
            }
            ai->fn_800483F8(2.0f, 0x85, 1);
            unk14 = 5;
            return 2;
        }
        ai->dropOthers();
        if (dp - dc > 5.0f) {
            unk14 = 4;
            return 3;
        }
        if (fn_vecops_inline3(pp, cp) < 2.0f) {
            if (randomInt(2)) {
                ai->fn_80044144(0.0f, 0.0f, 1);
                unk14 = 5;
                return 0;
            }
            unk14 = 9;
            return 3;
        }
        int done = 0;
        Quat q = ai->fn_80044144_inline(c->getRotation(), pp - cp, &done);
        c->fn_800683D4(c->Task::mManager->mScaledFrameTime, c->mPosition, q);
        return 3;
    }
    case 4: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        Class_8005A59C_Ride* r = fn_8005AC14_inline(c);
        if (!r) {
            return 1;
        }
        if (fn_vecops_inline3(pp, cp) > 3.5f) {
            Vec dir = r->fn_v01(0) - c->mPosition;
            dir.mZ = 0.0f;
            if (0.5f >= fn_vecops_inline(dir, dir)) {
                unk14 = 10;
                return 3;
            }
            int done;
            Quat q = ai->fn_80044144_inline(c->getRotation(), dir, &done);
            float s = ai->unk28->unk134->unk110 * c->unk144;
            Vec f = q.getYAxis();
            Vec v(f.mX * s, f.mY * s, f.mZ * s);
            ai->fn_80006310(q, v, 1, 0);
            return 3;
        }
        unk14 = 2;
        return 3;
    }
    case 5:
        unk14 = 6;
        ai->fn_800432F8(ai->unk28, 0, "characters/slave_driver/fx/fx_electro_shock", 0, "m_probe", 1, 0x75);
        return 2;
    case 6:
        unk14 = 7;
        ai->fn_80048DE0(0x85, 2);
        return 2;
    case 7:
        ai->fn_80047CFC(randomInt(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 8:
        if (ai->fn_800063C4()) {
            ai->dropOthers();
            ai->fn_800483F8(2.0f, 0x86, 1);
            unk14 = 9;
            return 2;
        }
        return 3;
    case 9:
        ai->fn_80048110(0x86, 0);
        unk14 = 10;
        return 3;
    case 10:
        ai->dropOthers();
        unk14 = 0;
        ai->fn_80044144(0.0f, 0.0f, 1);
        return 0;
    default:
        return 1;
    }
    unk14++;
    return 0;
}

void fn_800608B0(Class_80044144* ai, const char* arg)
{
    Class_8005B3F0* t = new Class_8005B3F0;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = fn_800ECCE8(arg);
    } else {
        t->unk18 = 0;
    }
    ai->unk28->unk23C = 0;
    ai->fn_8004E558(t);
}

// "slave_driver": paces, and shocks the player when it comes level with it
class Class_8005BB30 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
};

int Class_8005BB30::step()
{
    // NON-MATCHING: 40 of 206 instructions differ (ours has 4 more), starting before the call to
    // Class_80044144::fn_80044144.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        if (3.0f < fabsf(pp.mZ - cp.mZ)) {
            unk14 = 0;
            ai->fn_80044144(0.0f, 0.0f, 1);
            return 3;
        }
        ai->fn_80047CFC(randomInt(0x1E, 100), 0);
    }
        unk14++;
        return 0;
    case 3:
        ai->fn_800432F8(c, 0, "characters/slave_driver/fx/fx_electro_shock", 0, "m_probe", 0, 0x75);
        unk14++;
        return 2;
    case 4:
        ai->fn_800483F8(2.0f, 0x85, 1);
        unk14++;
        return 2;
    case 5:
        ai->fn_80048DE0(0x85, 2);
        unk14++;
        return 2;
    case 6:
        ai->fn_80047CFC(randomInt(0x3C, 0x78), 0);
        unk14++;
        return 0;
    case 7:
        if (c->unk18C && 1.0f < c->unk138->fn_800F4F54()) {
            return 3;
        }
        unk14++;
    case 8:
        ai->dropOthers();
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 9:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 10: {
        Vec pp = fn_8000E4D0_inline()->mPosition;
        Vec cp = c->mPosition;
        float d = fn_vecops_inline3(pp, cp);
        if (5.0f <= d || fabsf(pp.mZ - cp.mZ) <= 3.0f) {
            ai->fn_80048110(0x86, 1);
        }
        unk14 = 0;
        return 3;
    }
    default:
        return 3;
    }
    unk14++;
    return 0;
}

void fn_8006096C(Class_80044144* ai, const char* arg)
{
    Class_8005BB30* const t = new Class_8005BB30;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->unk28->unk23C = 0;
    ai->fn_8004E558(t);
}

// "spiderbot": walks off when it can't get through, otherwise comes at the player
class Class_8005BE58 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
    float unk1C;  // its distance from the origin last frame
    int unk20;    // frames it hasn't moved
};

int Class_8005BE58::step()
{
    // NON-MATCHING: 47 of 225 instructions differ, starting before the call to
    // Class_80044144::fn_80047944.
    Class_80044144* ai = unkC;
    Class_800683D4* const c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80060B00(unk18);
        unk14++;
        return 2;
    case 2:
        ai->fn_80047CFC(0x3C, 0);
        unk14++;
        return 0;
    case 3:
        ai->fn_80047E8C(10.0f);
        unk14++;
        return 0;
    case 4: {
        ai->dropOthers();
        SweepHit hit;
        Vec d = unkC->unk28->mPosition - fn_8000E4D0_inline()->mPosition;
        fn_vecops_inline2(d, 1.0f);
        if (fn_800476E4(c, 0.6f, unkC->unk28->mPosition, unkC->unk28->mPosition + d, &hit, 0x10)) {
            ai->dropOthers();
            unk20 = 0;
            unk14 = 1;
            return 3;
        }
        ai->fn_800483F8(0.0f, 0x2A, -1);
        unk14++;
        return 2;
    }
    case 5: {
        Class_800683D4* p = fn_8000E4D0_inline();
        float a = fn_vecops_inline3(c->mPosition, Vec(0.0f, 0.0f, 0.0f));
        float b = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (fabsf(a - unk1C) < 0.06 && ++unk20 > 0x3C) {
            unk14 = 6;
        }
        unk1C = a;
        if (10.0f < b) {
            unk14++;
        }
        return 3;
    }
    case 6:
        ai->dropOthers();
        unk20 = 0;
        unk14 = 0;
        return 3;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

void fn_80060A38(Class_80044144* ai, const char* arg)
{
    Class_8005BE58* const t = new Class_8005BE58;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    t->unk20 = 0;
    ai->fn_8004E558(t);
}

// Shoots at the player now and then
class Class_80060B70 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
};

void Class_80044144::fn_80060B00(float t)
{
    Class_80060B70* k = new Class_80060B70;
    k->unk14 = 0;
    k->unk18 = t;
    fn_8004E558(k);
}

int Class_80060B70::step()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 1:
        ai->fn_80048110(0x7B, 0);
        unk14++;
        return 0;
    case 2:
        ai->fn_800478DC(randomInt(2) ? 0x91 : 0x92);
        unk14++;
        return 0;
    case 3:
        ai->fn_80047CFC(randomInt(0x3C, 0xB4), 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

// "spiderbot_sniper"
class Class_8005C1DC : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
};

int Class_8005C1DC::step()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        ai->fn_80060B00(unk18 + 5.0f);
        unk14++;
        return 2;
    case 3:
        ai->fn_80047FE4(unk18 + 10.0f);
        unk14++;
        return 0;
    case 4:
        ai->dropOthers();
        unk14 = 0;
        return 3;
    }
    return 3;
}

void fn_80060C84(Class_80044144* ai, const char* arg)
{
    Class_8005C1DC* t = new Class_8005C1DC;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// "spiderbot_tankbot": rides out, then splits into a spiderbot and its exploding tank
class Class_8005C304 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
    Class_800683D4* unk1C;  // the spiderbot
    Class_800683D4* unk20;  // the tank
};

int Class_8005C304::step()
{
    Class_800683D4* c = unkC->unk28;
    switch (unk14) {
    case 0:
        unkC->fn_80047944();
        unk14++;
        return 0;
    case 1:
        unkC->fn_80060F54(unk18);
        unk14++;
        return 2;
    case 2:
        if (c && fn_8005AC14_inline(c)) {
            const Vec& cp = c->mPosition;
            if (6.0f < fn_vecops_inline3(cp, fn_8005AC14_inline(c)->fn_v01(0))) {
                unk14++;
            }
        }
        return 3;
    case 3:
        unkC->fn_80047E8C(10.0f);
        unk14++;
        return 0;
    case 4: {
        unkC->dropOthers();
        {
            Struct_8006C170 d;
            d.unk8 = fn_8006C2DC("spiderbot");
            d.unkC = "spiderbot_eject";
            d.unk0 = c->unk17C.mList;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            d.unk14 = c->getCenter();
            d.unk20 = c->getRotation();
            d.unk10 = c->mZone;
            unk1C = d.fn_8006C204(0);
        }
        {
            Struct_8006C170 d;
            d.unk8 = fn_8006C2DC("spiderbot_tankbot_explode");
            d.unkC = "tankbot_splode";
            d.unk0 = c->unk17C.mList;
            d.unk4 = c->unk184;
            d.unk38 = 0;
            d.unk14 = c->getCenter();
            d.unk20 = c->getRotation();
            d.unk10 = c->mZone;
            unk20 = d.fn_8006C204(0);
        }
        unk14++;
        return 3;
    }
    default:
        c->fn_v22(1);
        return 1;
    }
}

void fn_80060D44(Class_80044144* ai, const char* arg)
{
    Class_8005C304* t = new Class_8005C304;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 40.0f;
    }
    ai->fn_8004E558(t);
}

// "spiderbot_eject": jumps off its tank away from the player, then becomes a spiderbot
class Class_8005C648 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    char unk18[0x4];  // the size is 0x1C (new in the original)
};

int Class_8005C648::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Vec d = p->mPosition - c->mPosition;  // overwritten before its only use
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(0x9F, 4);
        unk14++;
    case 1:
        if (1.0f > c->unk138->fn_800F4FBC()) {
            if (c->unk138->fn_800F4F54() * 60.0f < 41.0f) {
                d = -(fn_8000E4D0_inline()->mPosition - unkC->unk28->mPosition);
                fn_vecops_inline2(d, 3.0f);
                ai->Class_8006BB78::unk0 = d;
                ai->fn_80006310(c->getRotation(), d, 1, 1);
            }
            return 3;
        }
        unk14++;
    case 2:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 3:
        ai->fn_80047CFC(0xB4, 0);
        unk14++;
        return 0;
    case 4:
        fn_80060A38(ai, "");
        unk14++;
        return 2;
    case 5:
        return 1;
    default:
        return 3;
    }
}

void fn_80060E04(Class_80044144* ai, const char* arg)
{
    Class_8005C648* t = new Class_8005C648;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// "tankbot_splode": rolls at the player and blows up
class Class_8005C95C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    EffectHandle unk18;  // its explosion
    Vec unk24;  // where it rolls
    int unk30;
};

int Class_8005C95C::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 27 of 393 instructions differ
    // (ours has 2 more), starting before the call to Class_80044144::fn_80047CFC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk30) {
    case 0:
        ai->fn_80047CFC(8, 0);
        unk30++;
        return 0;
    case 1:
        unk24 = fn_8000E4D0_inline()->mPosition - c->mPosition;
        fn_vecops_inline2(unk24, 20.0f);
        unk30++;
    case 2:
        c->fn_8006AEFC(0x28, 2);
        ai->fn_800494D0(3.0f, 1.0f, c->mPosition + unk24, 0);
        unk30++;
        return 2;
    case 3:
        ai->fn_80060FF4();
        unk30++;
        return 2;
    case 4:
        ai->fn_80047CFC(0xB4, 0);
        unk30++;
        return 0;
    case 5: {
        ai->dropOthers();
        Vec pos = c->mPosition;
        Mat m;
        char name[256];
        sprintf(name, "characters/%s/fx/fx_explode", (const char*)c->unk134);
        if (fn_8000E418(name, 0)) {
            EffectHandle& fx = unk18;
            pos.mZ -= c->getRadius() * c->unk134->unkF8;
            Quat q = c->getRotation();
            q.toTransform(pos, m);
            CellList cells(getThingCell(c));
            fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
        } else {
            EffectHandle& fx = unk18;
            Quat q = c->getRotation();
            q.toTransform(pos, m);
            CellList cells(getThingCell(c));
            fx.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
        }
        c->fn_8006BBD4(0, 0);
        unk30++;
    }
    case 6: {
        Class_800683D4* p = fn_8000E4D0_inline();
        if (fn_vecops_inline3(c->mPosition, p->mPosition) < 5.0f && 99 != p->unk18C && p->unk18C != 0x57 && !p->unk1B8) {
            p->handleMessage(tempPtr(Struct_8000E4D0_Msg(0x2A, c)));
            fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(c, c->mPosition, 0.4f, fn_800D435C(unkC->unk28->unk134), 0x40, 0)));
            unk30++;
            return 3;
        }
    }
    default:
        c->fn_v22(1);
        return 1;
    }
}

void fn_80060EB4(Class_80044144* ai, const char* arg)
{
    Class_8005C95C* t = new Class_8005C95C;
    t->unk30 = 0;
    t->unk14 = 1;
    ai->fn_8004E558(t);
}

// Rides out, runs at the player and shoots
class Class_8005CF78 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
};

int Class_8005CF78::step()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 1:
        ai->fn_80048488(randomInt(0x3C, 0xB4), 0x2A, 2.0f, 1, 0.0f);
        unk14++;
        return 3;
    case 2:
        ai->fn_80048110(0x86, 0);
        unk14++;
        return 3;
    case 3:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 4:
        ai->fn_80047CFC(0x3C, 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

void Class_80044144::fn_80060F54(float t)
{
    Class_8005CF78* k = new Class_8005CF78;
    k->unk14 = 0;
    k->unk18 = t;
    fn_8004E558(k);
}

// Blinks the character, faster and faster
class Class_8005D07C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    int unk18;  // frames
    int unk1C;  // frames left lit
};

int Class_8005D07C::step()
{
    Vec4 c1(0.0f, 0.0f, 0.0f, 0.0f);
    Vec4 c2(0.0f, 0.5f, 0.0f, 0.0f);
    int n = ++unk18;
    int every;
    if (n <= 0x3C) {
        every = 0x1E;
    } else if (n <= 0x78) {
        every = 0x14;
    } else {
        every = 10;
    }
    if (unk18 == unk18 / every * every) {
        unk1C = 3;
    }
    if (unk1C) {
        c1.set(0.5f, 0.0f, 0.0f, 1.0f);
        c2.set(0.5f, 0.0f, 0.0f, 1.0f);
        unk1C--;
    }
    Class_800F0F28* anim = unkC->unk28->unk138;
    anim->unk5C = c1;
    anim->unk6C = c2;
    return 3;
}

void Class_80044144::fn_80060FF4()
{
    Class_8005D07C* t = new Class_8005D07C;
    t->unk14 = 0;
    t->unk18 = 0;
    t->unk1C = 5;
    fn_8004E558(t);
}

// "drone": guards a point, flies at the player and punches
class Class_8005D1B4 : public Class_8000E4D0 {
public:
    virtual int step();
    virtual int onEvent(int msg);

    int unk14;
    float unk18;
    int unk1C;
    Vec unk20;  // where it guards
};

int Class_8005D1B4::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; an if/else is laid out the
    // other way round; 166 of 838 instructions differ (ours has 4 fewer), starting before the call
    // to Class_80044144::fn_80047944.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        if (!ai->fn_800063C4()) {
        } else {
            unk14++;
        }
        return 3;
    case 3: {
        if (fn_vecops_inline3(c->mPosition, unk20) > c->unk220 && fn_vecops_inline3(p->mPosition, unk20) > c->unk220) {
            c->fn_8006AEFC(2, 2);
            unk14 = 0;
            return 0;
        }
        Vec dir = fn_8000E4D0_inline()->mPosition - ai->unk28->mPosition;
        float d = fastSqrt(dir.lengthSquared());
        if (1.5 < d) {
            float s;
            if (7.0f > d) {
                c->fn_8006AEFC(0x28, 2);
                c->unk138->fn_800F4E98(c->unk134->unk114);
                s = unkC->unk28->unk134->unk110;
                unk1C = 1;
            } else {
                c->fn_8006AEFC(0x2A, 2);
                s = unkC->unk28->unk134->unk118;
                c->unk138->fn_800F4E98(c->unk134->unk11C);
                unk1C = 0;
                c->unk23C = 1;
            }
            int done;
            const Quat& q = unkC->fn_80044144_inline(unkC->unk28->getRotation(), dir, &done);
            dir = c->localToWorld(Vec(0.0f, 1.0f, 0.0f)) - c->mPosition;
            fn_vecops_inline2(dir, s);
            ai->Class_8006BB78::unk0 = dir;
            ai->fn_80006310(q, dir, 1, 0);
        }
    }
    case 4: {
        float d = fn_vecops_inline3(c->mPosition, p->mPosition);
        if (d < 2.5) {
            unk14 = 5;
            return 3;
        }
        if (d > 9.0f && randomInt(0xFA) == 1) {
            SweepHit hit;
            Vec dd = fn_8000E4D0_inline()->mPosition - unkC->unk28->mPosition;
            if (fn_80047740(unkC->unk28->mPosition, 0.3f, unkC->unk28->mPosition + dd, &hit) != 1) {
                ai->fn_8006133C();
                unk14 = 5;
                return 0;
            }
        }
        return 3;
    }
    case 5:
        if (!unk1C) {
            c->fn_8006AEFC(0x37, 4);
            c->unk23C = 2;
            unk1C = 1;
        }
        unk14++;
    case 6:
        ai->fn_80047CFC(0x1E, 0);
        if (3.0f > fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
            unk14++;
        } else {
            unk14 = 2;
        }
        return 0;
    case 7:
        ai->fn_80049644(Vec(p->mPosition));
        unk14++;
        return 0;
    case 8:
        if (!p->unk1B8) {
            SweepHit hit;
            if (fn_800476E4(ai->unk28, 0.15f, ai->unk28->mPosition, fn_8000E4D0_inline()->mPosition, &hit, 0x10) &&
                hit.mThing != fn_8000E4D0_inline()) {
                unk14 = 10;
                return 3;
            }
            c->fn_8006AEFC(ai->fn_80005A98(0x84, 0), 4);
            unk14++;
            return 3;
        }
        unk14 = 10;
        return 3;
    case 9: {
        SweepHit hit;
        Class_800F0F28* a = c->unk138;
        int anim = c->unk190;
        float t = a->fn_800F4F54() - 1.0f / 60.0f;
        if (t < 0.0f) {
            t = 0.0f;
        }
        Vec f1;
        Vec f0;
        f0 = a->fn_800F0F28(t, "m_fist", anim);
        f1 = a->fn_800F0F28(a->fn_800F4F54(), "m_fist", anim);
        Vec w1;
        Vec w0;
        Mat m;
        unkC->unk28->fn_8006ADEC(m);
        transformPoint(m, f1, w1);
        transformPoint(m, f0, w0);
        if (w0.mZ != 0.0f && w0 != w1) {
            if (fn_800476E4(unkC->unk28, 0.2f, w0, w1, &hit, 0x10) ||
                fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, w1) < fn_8000E4D0_inline()->getRadius()) {
                Class_800683D4* pl = fn_8000E4D0_inline();
                if (fn_vecops_inline3(pl->mPosition, w1) < pl->getRadius() ||
                    ((Thing*)hit.mThing)->asCritter() == (int)fn_8000E4D0_inline()) {
                    Class_800683D4* me = unkC->unk28;
                    int dmg = fn_800D435C(me->unk134);
                    if (me->unk18C == 0x87) {
                        Vec dir = (fn_8000E4D0_inline()->mPosition - me->mPosition).normalized();
                        Vec push = dir * 10.0f + Vec(0.0f, 0.0f, fastSqrt(500.0f));
                        fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_8000E52C_Push(me, push, dmg)));
                    }
                    fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(me, me->getCenter(), 0.0f, dmg, -1, 0)));
                    unk14++;
                    return 3;
                }
            }
        }
        if (unkC->unk28->unk138->fn_800F4FBC() < 1.0f) {
            return 3;
        }
        unk14++;
    }
    case 10:
        ai->fn_800478DC(0x91);
        unk14++;
        return 3;
    case 11:
        ai->fn_80047CFC(0x3C, 0);
        unk14 = 2;
        return 0;
    default:
        return 3;
    }
    unk14++;
    return 3;
}

int Class_8005D1B4::onEvent(int msg)
{
    unk14 = 2;
    return 1;
}

void fn_800610A0(Class_80044144* ai, const char* arg)
{
    Class_8005D1B4* const t = new Class_8005D1B4;
    t->unk14 = 0;
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    t->unk1C = 0;
    t->unk20 = fn_8005AC14_inline(ai->unk28)->fn_v01(0);
    ai->fn_8004E558(t);
}

// Flies at the player, walking or running by how far it is
class Class_8005DECC : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    int unk18;   // the animation
    int* unk1C;  // set to whether it walks
};

int Class_8005DECC::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (10.0f > fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
            unk18 = 0x28;
            *unk1C = 1;
        } else {
            unk18 = 0x2A;
            *unk1C = 0;
        }
        unk14++;
    case 1:
        ai->fn_800483F8(2.0f, unk18, 1);
        unk14++;
        return 3;
    case 2:
        return 3;
    }
    return 3;
}

void Class_80044144::fn_800611B0(int* out)
{
    Class_8005DECC* t = new Class_8005DECC;
    t->unk14 = 0;
    t->unk1C = out;
    t->unk18 = 0x28;
    fn_8004E558(t);
}

// The drone's messages
void fn_8005DFF4(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: register allocation differs near the call to Class_800683D4::fn_8006B858.
    Class_800683D4* c = ai->unk28;
    const Struct_80006514_Msg* m = (const Struct_80006514_Msg*)msg;
    int s;
    switch (*msg) {
    case 0x1D:
        if (c->unk23C == 8 || c->unk23C == 4) {
            return;
        }
        if (!(3.0f > fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition))) {
            return;
        }
        goto block;
    case 0x1E:
        if (!msg[2]) {
            return;
        }
        if (c->unk23C != 0x20) {
            return;
        }
        c->fn_8006B858(0);
        c->unk23C = 1;
        return;
    case 2:
        if (c->unk23C != 4) {
            return;
        }
        ai->fn_80061258();
        return;
    case 0x28:
        c->fn_8006B444(*(const float*)&msg[2]);
        fn_8004A290(ai, (Class_800683D4*)msg[3]);
        return;
    case 3:
        s = c->unk23C;
        if (s == 4) {
            ai->fn_80061258();
            return;
        }
        if (s == 8) {
            c->fn_8006B58C(m->unk18);
            c->unk254 = 0x14;
            if (c->unk22C > 0 && m->unk18 < 0x65) {
                return;
            }
            ai->fn_80046098();
            return;
        }
        if (randomInt(100) > 0x32 || (m->unk20 && !strcmp((const char*)m->unk20, "double_jump_attack"))) {
            c->fn_8006B444(m->unk14);
            ai->fn_80061258();
            return;
        }
        if (s == 0x20) {
            goto knocked;
        }
        goto fall;
    case 0x1F:
        if (c->unk23C == 4 || c->unk23C == 8) {
            return;
        }
        if (c->unk23C == 0x20) {
            goto knocked;
        }
        goto fall;
    default:
        return;
    }
    return;
knocked:
    fn_8003A388(ai, 0);
    c->fn_8006B858(1);
    c->fn_8006AEFC(0xCF, 4);
    return;
fall:
    fn_8003A388(ai, 0);
block:
    c->fn_8006B858(1);
    c->fn_8006AEFC(0x52, 2);
    c->unk23C = 0x20;
}

void fn_80061220(Class_80044144* ai, const int* msg)
{
}

void fn_80061224()
{
}

// The drone falls out of the air when it is hit
class Class_8005E25C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // the ground's height
    Vec unk1C;
};

int Class_8005E25C::step()
{
    // NON-MATCHING: the turn and the velocity get each other's saved registers, and the copy into
    // ai->unk0 reads v through its address register where the original reads the frame
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0: {
        c->unk23C = 8;
        unk14 = 3;
        SweepHit hit;
        SweepHit* h = &hit;
        Vec d(0.0f, 0.0f, -8.0f);
        Vec to = c->mPosition + d;
        if (fn_80047740(c->mPosition, 0.1f, to, h)) {
            unk18 = h->mPoint.mZ + 0.55f;
        }
        unk1C.set(0.0f, 0.0f, 0.0f);
        return 3;
    }
    case 2:
        c->unk23C = 8;
        c->fn_8006AEFC(0xDA, 4);
        unk14 = 3;
        return 0;
    case 3: {
        Vec mv;
        Quat tq;
        Quat r;
        r = c->getRotation();
        c->unk138->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &tq, 0);
        Vec v = mv * 60.0f;
        tq *= r;
        Mat m;
        tq.toMatrix(m);
        transformPoint(m, v, v);
        ai->Class_8006BB78::unk0 = v;
        ai->fn_80006310(r, v, 1, 0);
    }
    // fall through
    case 4:
        if (ai->fn_800063C4()) {
            c->fn_8006AEFC(0xDB, 2);
            ai->fn_80047CFC(0xF0, 0);
            unk14 = 5;
            return 0;
        }
        return 3;
    case 5:
        c->fn_8006AEFC(0xDC, 4);
        unk14 = 6;
        return 0;
    case 6:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        c->unk23C = 2;
        return 1;
    }
    return 3;
}

void Class_80044144::fn_80061258()
{
    Class_8005E25C* t = new Class_8005E25C;
    Class_800683D4* c = unk28;
    if (c->unk23C == 4) {
        t->unk14 = 0;
        c->fn_8006AEFC(0xDA, 4);
    } else {
        t->unk14 = 2;
    }
    t->unk18 = 0.2f;
    fn_8004E558(t);
}

// The drone dives on the player and lands
class Class_8005E540 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    Vec unk18;  // where it lands
    Vec unk24;  // velocity
    Vec unk30;  // acceleration
    int unk3C;  // hit the player
    EffectHandle unk40;  // its landing's effect
};

int Class_8005E540::step()
{
    // NON-MATCHING: ours calls memset where the original inlines it; the original's stack frame is
    // 0x8 bytes larger; the original copies a struct field by field where ours copies words; 334 of
    // 889 instructions differ (ours has 5 more), starting before the call to
    // Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (c->unk23C != 4) {
        c->unk23C = 1;
        unk14 = 6;
        return 1;
    }
    Quat q;  // case 2 moves with it unset (the original reads the uninitialized local)
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(0x58, 4);
        unk14 = 1;
        return 3;
    case 1: {
        int done = 0;
        q = ai->fn_80044144_inline3(0.5f, c->getRotation(), p->mPosition - c->mPosition, &done);
        Quat tq;
        Vec mv;
        c->unk138->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &tq, 0);
        Vec v(mv.mX * 60.0f, mv.mY * 60.0f, mv.mZ * 60.0f);
        tq *= q;
        Mat m;
        tq.toMatrix(m);
        transformPoint(m, v, v);
        ai->Class_8006BB78::unk0 = v;
        ai->fn_80005404(g_sim->scheduler->mScaledFrameTime, q, v, 1, 0);
    }
    case 2:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, c->mPosition, q);
        unk14 = 3;
        c->fn_8006AEFC(0x9E, 2);
        unk18 = p->mPosition;
        unk24 = unk18 - c->mPosition;
        unk30 = unk24;
        fn_vecops_inline2(unk24, 15.5f);
        fn_vecops_inline2(unk30, 50.0f);
        return 0;
    case 3: {
        unk24 += unk30 * g_sim->scheduler->mScaledFrameTime;
        Vec to = c->mPosition + unk24 * g_sim->scheduler->mScaledFrameTime;
        int done = 0;
        Vec at(c->mPosition.mX, c->mPosition.mY, unk18.mZ);
        q = ai->fn_80044144_inline2(c->getRotation(), unk18 - at, &done);
        SweepHit hit;
        if (fn_80047740(c->mPosition, 0.4f, to, &hit)) {
            c->handleMessage(tempPtr(Struct_8005E540_Land(c, hit.mPoint, &hit.mSurface)));
            return 3;
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, to, q);
    }
    case 4: {
        float d = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (!unk3C && d < ai->unk28->unk134->unk12C) {
            int dmg = fn_800D435C(c->unk134);
            Vec dir = (fn_8000E4D0_inline()->mPosition - c->mPosition).normalized();
            Vec push = dir * 16.0f + Vec(0.0f, 0.0f, fastSqrt(800.0f));
            fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_8000E52C_Push(c, push, dmg)));
            fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(c, c->getCenter(), 0.8f, dmg, -1, 0)));
            unk3C = 1;
        }
        if (1.0f > fn_vecops_inline3(unk18, c->mPosition)) {
            unk30.set(0.0f, 0.0f, -50.0f);
            SweepHit hit;
            Vec to = p->mPosition + Vec(0.0f, 0.0f, -10.0f);
            if (fn_80047740(p->mPosition, 0.3f, to, &hit)) {
                unk18 = hit.mPoint;
                unk18.mZ = unk18.mZ + 0.7;
            }
            unk14 = 5;
            return 0;
        }
        return 3;
    }
    case 5: {
        if (fabsf(c->mPosition.mZ - unk18.mZ) < 0.7) {
            Vec pos = c->mPosition;
            struct {
                int unk0;
                Class_800683D4* unk4;
                float unk8;
                Class_800683D4* unkC;
            } shake = {0x28, c, 2.8f, c};
            c->fn_80068834(4.0f, pos, &shake, 1);
            c->fn_8006AEFC(0x2C, 4);
            Mat m;
            PSMTX44Identity(m.mValues);
            CellList cells(getThingCell(c));
            unk40.fn_800FE2E8("characters/drone_lt/fx/fx_drone_land", &cells, 4,
                              static_cast<EffectHost*>(c), &m, -1);
            unk14 = 6;
            return 0;
        }
        Vec at(c->mPosition.mX, c->mPosition.mY, unk18.mZ);
        int done = 0;
        q = ai->fn_80044144_inline2(c->getRotation(), unk18 - at, &done);
        unk24 += unk30 * g_sim->scheduler->mScaledFrameTime;
        Vec to = c->mPosition + unk24 * g_sim->scheduler->mScaledFrameTime;
        SweepHit hit;
        if (fn_80047740(c->mPosition, 0.4f, to, &hit)) {
            c->handleMessage(tempPtr(Struct_8005E540_Land(c, Vec(hit.mPoint), &hit.mSurface)));
            return 3;
        }
        c->fn_800683D4(g_sim->scheduler->mScaledFrameTime, to, q);
        return 3;
    }
    case 6:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        c->unk23C = 1;
        return 1;
    default:
        return 3;
    }
}

void Class_80044144::fn_8006133C()
{
    Class_8005E540* t = new Class_8005E540;
    Class_800683D4* c = unk28;
    t->unk14 = 0;
    t->unk3C = 0;
    c->unk23C = 4;
    fn_8004E558(t);
}

// A villager runs along its path to the rescue node and is counted as rescued
class Class_8005F630 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    Class_800ECCE8* unk18;  // its path
    int unk1C;    // the animation it waits in
    float unk20;  // the rescue node's value that frees it
    SharedVarHandle unk24;  // "rescuenode"
    int unk28;    // the point of the path it runs to
    Stopwatch unk30;
};

void fn_8005F310(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 28 of 101 instructions differ
    // (ours has 1 more), starting before the call to __builtin_new.
    Class_8005F630* t = new Class_8005F630;
    FixedString<0x104> path(arg);
    const char* sp = strchr(path.mText, ' ');
    FixedString<0x104> rest(sp);
    FixedString<0x104> num;
    if (strlen(rest.mText)) {
        strlcpy(num.mText, rest.mText + 1, 0x104);
    }
    t->unk14 = 0;
    t->unk28 = 0;
    path.mText[strlen(path.mText) - strlen(rest.mText)] = 0;
    if (strlen(path.mText)) {
        t->unk18 = fn_800ECCE8(path.mText);
    } else {
        t->unk18 = 0;
    }
    if (strlen(num.mText)) {
        t->unk20 = (float)atof(num.mText);
    } else {
        t->unk20 = 1.0f;
    }
    t->unk1C = ai->fn_80005A98(1, 0);
    t->unk24.bind("rescuenode", 0.0f);
    ai->fn_8004E558(t);
}

void fn_8005F4A0(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 28 of 101 instructions differ
    // (ours has 1 more), starting before the call to __builtin_new.
    Class_8005F630* t = new Class_8005F630;
    FixedString<0x104> path(arg);
    const char* sp = strchr(path.mText, ' ');
    FixedString<0x104> rest(sp);
    FixedString<0x104> num;
    if (strlen(rest.mText)) {
        strlcpy(num.mText, rest.mText + 1, 0x104);
    }
    t->unk14 = 0;
    t->unk28 = 0;
    path.mText[strlen(path.mText) - strlen(rest.mText)] = 0;
    if (strlen(path.mText)) {
        t->unk18 = fn_800ECCE8(path.mText);
    } else {
        t->unk18 = 0;
    }
    if (strlen(num.mText)) {
        t->unk20 = (float)atof(num.mText);
    } else {
        t->unk20 = 1.0f;
    }
    t->unk1C = ai->fn_80005A98(0xA0, 0);
    t->unk24.bind("rescuenode", 0.0f);
    ai->fn_8004E558(t);
}

int Class_8005F630::step()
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
        if (unk24.get() == unk20) {
            g_pMissionTracker->fn_800938B8(1);
            ai->fn_80047CFC(randomInt(0x14), 0);
            unk14 = 2;
            return 0;
        }
        return 3;
    case 2:
        c->fn_8006AEFC(ai->fn_80005A98(0xA5, 0), 4);
        unk30.reset();
        unk14 = 3;
        return 3;
    case 3:
        if (ai->fn_800063C4()) {
            c->fn_8006AEFC(ai->fn_80005A98(1, 0), 2);
        }
        if (1.0f < unk30.elapsed()) {
            const Vec& cp = c->mPosition;
            float d = fn_vecops_inline3(cp, unk18->fn_v01(0).unk0);
            if (unk30.elapsed() > (d - 2.0f) / 1.5f + 1.0f) {
                unk30.reset();
                c->fn_8006AEFC(ai->fn_80005A98(0x2A, 0), 2);
                unk14 = 4;
                return 0;
            }
        }
        return 3;
    case 4:
        if (unk28 < path->fn_v00()) {
            Vec h = unk18->fn_v01(unk28).unk0;
            if (unk28 == 0) {
                h[2] = h[2] + 0.75;
            }
            ai->fn_8004A098(unkC->unk28->unk134->unk118, 0.4f, h, 1);
            unk28++;
            return 0;
        }
        unk14 = 5;
        return 3;
    case 5:
        c->fn_v22(1);
        return 1;
    }
    return 3;
}

// "chicken": wanders and pecks; hit, it grows huge, chases the player and shrinks back
class Class_8005F970 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;
    int unk1C;
    int unk20;  // frames left big
    int unk24;  // set up
};

void fn_80061414(Class_80044144* ai, const char* arg)
{
    Class_8005F970* t = new Class_8005F970;
    t->unk14 = 0;
    Class_800683D4* c = ai->unk28;
    c->setFlags(c->mFlags | 0x1000);
    if (strlen(arg)) {
        t->unk18 = (float)atof(arg);
    } else {
        t->unk18 = 7.0f;
    }
    t->unk24 = 0;
    if (0.0f > t->unk18) {
        t->unk24 = 1;
        t->unk18 = 7.0f;
    }
    ai->fn_8004E558(t);
}

int Class_8005F970::step()
{
    // NON-MATCHING: 14 of 330 instructions differ (ours has 1 fewer), starting before the call to
    // BehaviorScheduler::dropOthers.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (!unk24) {
        unk24 = 1;
        c->fn_8006B464(10000);
    }
    if (c->unk22C < 9999) {
        unk14 = 6;
    }
    switch (unk14) {
    case 0:
        ai->fn_800615A8();
        unk14++;
        return 2;
    case 1:
        ai->fn_80061518();
        unk14++;
        return 2;
    case 2:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 3:
        ai->dropOthers();
        ai->fn_800483F8(0.0f, 0x2A, -1);
        unk14++;
        return 2;
    case 4:
        if (unk18 + 1.0f < fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
            unk14 = 5;
            return 3;
        }
        return 3;
    case 5:
        ai->dropOthers();
        unk14 = 0;
        return 3;
    case 6:
        c->fn_8006B464(10000);
        unk20 = 600;
        ai->dropOthers();
        ai->fn_800483F8(-1.0f, 0x28, 1);
        unk14++;
        return 2;
    case 7:
        if (c->unk144 < 10.0f) {
            c->fn_8006AD64(c->unk144 + 0.2);
            Vec d = fn_8000E4D0_inline()->mPosition - c->mPosition;
            d[2] = 0.0f;
            fn_vecops_inline2(d, 0.15f);
            d[2] = 0.2f;
            Vec to = c->mPosition + d;
            c->fn_800683D4(0.0f, to, c->getRotation());
            ai->fn_80005318(c->getRotation());
            return 3;
        }
        unk14 = 8;
    case 8: {
        Class_800683D4* p = fn_8000E4D0_inline();
        if (fn_vecops_inline3(c->mPosition, p->mPosition) < 4.0f && p->unk18C != 99 && p->unk18C != 0x57 && !p->unk1B8) {
            int dmg = fn_800D435C(c->unk134);
            fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(c, c->getCenter(), 0.0f, dmg, -1, 0)));
        }
        if (--unk20 > 0) {
            return 3;
        }
        float s = c->unk144;
        float n = c->unk134->unk100;
        if (s > n) {
            c->fn_8006AD64(s - 0.4);
            return 3;
        }
        if (s < n) {
            c->fn_8006AD64(n);
        }
        ai->dropOthers();
        c->fn_8006AD64(c->unk134->unk100);
        unk14 = 0;
        return 3;
    }
    default:
        return 3;
    }
    unk14++;
    return 2;
}

// Wanders around the chicken's spot
class Class_8005FE98 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    char unk18[0x8];  // the size is 0x20 (new in the original)
};

int Class_8005FE98::step()
{
    Class_800683D4* c = unkC->unk28;
    switch (unk14) {
    case 0:
        unkC->fn_80047944();
        unk14++;
        return 3;
    case 1:
        unkC->fn_80047CFC(randomInt(300, 0x708), 0);
        unk14++;
        return 0;
    case 2: {
        Vec to = c->mPosition;
        to.mX += (float)randomInt(-8, 8);
        to.mY += (float)randomInt(-8, 8);
        unkC->fn_800494D0(unkC->unk28->unk134->unk110, 1.0f, to, 1);
        unk14 = 0;
        return 3;
    }
    }
    return 3;
}

void Class_80044144::fn_80061518()
{
    Class_8005FE98* t = new Class_8005FE98;
    t->unk14 = 0;
    fn_8004E558(t);
}

// Starts the chicken over when it is hit
class Class_80060004 : public Class_8000E4D0 {
public:
    virtual int step();
};

int Class_80060004::step()
{
    Class_80044144* ai = unkC;
    if (ai->unk28->unk22C < 9999) {
        ai->dropOthers();
        fn_80061414(ai, "-1");
        return 1;
    }
    return 3;
}

JACK_BEHAVIOUR("slave_driver", fn_8006096C);
JACK_BEHAVIOUR("slave_driver_guard", fn_800608B0);
JACK_BEHAVIOUR("slave_driver_thunder", fn_80060720);
JACK_BEHAVIOUR("slave_driver_message", fn_8005AEB4);
JACK_BEHAVIOUR("spiderbot", fn_80060A38);
JACK_BEHAVIOUR("spiderbot_sniper", fn_80060C84);
JACK_BEHAVIOUR("spiderbot_tankbot", fn_80060D44);
JACK_BEHAVIOUR("spiderbot_eject", fn_80060E04);
JACK_BEHAVIOUR("tankbot_splode", fn_80060EB4);
JACK_BEHAVIOUR("drone", fn_800610A0);
JACK_BEHAVIOUR("drone_lt", fn_800610A0);
JACK_BEHAVIOUR("drone_lt_message", fn_8005DFF4);
JACK_BEHAVIOUR("drone_message", fn_80061220);
JACK_BEHAVIOUR("villager_caged", fn_8005F310);
JACK_BEHAVIOUR("villager", fn_8005F310);
JACK_BEHAVIOUR("villager_trapped", fn_8005F4A0);
JACK_BEHAVIOUR("gas_plant", fn_80048EA0);
JACK_BEHAVIOUR("gas_plant_message", fn_800605CC);
JACK_BEHAVIOUR("chicken", fn_80061414);

void Class_80044144::fn_800615A8()
{
    fn_8004E558(new Class_80060004);
}

// This file's copies of the resource helpers (the calls go to jackmain/unk_80006514.cpp's)
void* fn_80061604(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), a);
}

void* fn_80061660(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE504 = 0;
int lbl_803BE508 = 0;
int lbl_803BE50C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
