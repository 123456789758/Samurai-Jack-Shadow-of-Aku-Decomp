#line 2 "c:/ad/jack/src/game/unk_800E7FA8.cpp"
// A character's gun (game/unk_800E7FA8.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 1 of 35 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_80107F98.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_800C1388.h"
#include "game/unk_800E7FA8.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

TaskManager* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)
int fn_800D435C(Struct_800683D4_Params* p);  // its damage (jackmain/species.cpp)

Class_800E8328* Class_800E8328::fn_800E94A4(const char* name, Class_800683D4* c)
{
    Struct_800E8328_Params* p = fn_800EB4BC(name);
    if (p && p->unk58) {
        Class_800E8328* g = p->unk58(p, c);
        g->fn_800E81F4();
        return g;
    }
    return 0;
}

Class_800E8328::Class_800E8328(Struct_800E8328_Params* p, Class_800683D4* c)
    : Task(fn_80084FBC(), 5), unk18(p), unk1C(c), unk3C(0), unk40(0), unk48(fn_80084FBC(), 5)
{
}

void Class_800E8328::fn_800E95C4(Class_800C1388* proj)
{
    Struct_800E8328_Params* p = unk18;
    if (p->unk34 != 0.0f) {
        proj->fn_800C1644(p->unkC, 1, 0);
    } else {
        if (p->unk30 != 0.0f) {
            proj->fn_800C1644(p->unkC, 1, (int)(p->unk38 / p->unk30 * 60.0f));
        } else {
            proj->fn_800C1644(p->unkC, 4, (int)(p->unk38 * 60.0f));
        }
    }
}

int Class_800E8328::fn_800E9674()
{
    // NON-MATCHING: the original's own copy lays out the else arm first (`if (t.unk20 != 1)`
    // gives that), while the two callers that inline it need this order
    Class_800DFF98& t = unk48;
    int r;
    if (t.unk20 == 1) {
        r = 0;
    } else {
        t.fn_800E01F8();
        t.fn_800E0068(unk18->unk48 * (1.0f / 60.0f));
        r = 1;
    }
    return r;
}

Class_800E8328::~Class_800E8328()
{
}

void Class_800E8328::update()
{
    int done = 1;
    if (unk6C.get()) {
        if (unk6C->mEffect.isEmpty()) {
            printf("deleting muzzleEffect\n");
            unk6C.reset();
        } else {
            done = 0;
        }
    }
    if (unk28.get()) {
        if (unk28->mEffect.isEmpty()) {
            printf("deleting chargeEffect\n");
            unk28.reset();
        } else {
            done = 0;
        }
    }
    if (!done) {
        mFrame = mManager->mFrame + 60;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
}

void Class_800E8328::fn_800E81F4()
{
    if (unk18) {
        if (!unk24.get()) {
            std::auto_ptr<AttachedEffect> e(new AttachedEffect);
            unk24 = e;
        }
        unk24->attach(unk18->unk8, fn_800E933C(), "m_gun", 5);
    } else {
        if (unk24.get()) {
            unk24->stop();
            delete unk24.release();
        }
    }
}

void Class_800E8328::fn_800E8328(int barrel)
{
    if (unk18) {
        if (barrel == 0 || barrel == 1) {
            unk24->attach(unk18->unk8, fn_800E933C(), "m_gun", 5);
        } else {
            std::string name = "m_gun_";
            if (barrel < 0) {
                return;
            }
            char buf[24];
            sprintf(buf, "%d", barrel);
            name += buf;
            unk24->attach(unk18->unk8, fn_800E933C(), name.c_str(), 5);
        }
    }
}

void Class_800E8328::fn_800E85FC(const Vec* v, const Vec* a, int b, const Struct_800C1388_At* at)
{
    printf("fire projectile.\n");
    NodePosition from = unk24->getNodePosition("m_muzzle");
    if (at != 0) {
        *(Struct_800C1388_At*)&from = *at;
    }
    Struct_800E8328_Params* p = unk18;
    Struct_800C2FE0 d;
    d.unk0 = p->unkC;
    d.unk8 = p->unk10;
    d.unkC = p->unk14;
    d.unk4 = p->unk18;
    d.unk10 = p->unk1C;
    d.unk20 = p->unk50;
    d.unk24 = p->unk28;
    d.unk28 = p->unk54;
    if (0 < p->unk44) {
        d.unk18 = p->unk44;
    } else {
        d.unk18 = fn_800D435C(fn_800E933C()->unk134);
    }
    d.unk1C = unk18->unk40;
    Class_800C1388* proj = fn_800C2FE0(&d, fn_800E933C(), (const Struct_800C1388_At*)&from, v, a, b, unk18->unk3C);
    if (unk40) {
        proj->fn_800C308C((Class_800683D4*)g_sim->playerCritter);
    }
    fn_800E95C4(proj);
}

static inline Vec fn_800E7FA8_inline(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

void Class_800E8328::fn_800E8828()
{
    if (!unk6C.get()) {
        std::auto_ptr<AttachedEffect> e(new AttachedEffect);
        unk6C = e;
    }
    unk6C->attach(unk18->unk20, unk24.get(), "m_muzzle", 5);
}

void Class_800E8328::fn_800E88F0()
{
    if (!unk28.get()) {
        std::auto_ptr<AttachedEffect> e(new AttachedEffect);
        unk28 = e;
    }
    unk28->attach(unk18->unk24, unk24.get(), "m_muzzle", 5);
}

void Class_800E8328::fn_800E89B8()
{
    if (fn_800E9674()) {
        fn_800E8828();
        Vec v = unk3C ? Vec(0.0f, 0.0f, -50.0f) : Vec(0.0f, 0.0f, 0.0f);
        float s = fastSqrt(unk18->unk30 * unk18->unk30 - unk2C * unk2C);
        Vec d = fn_800E7FA8_inline(fn_800E933C()->getRotation(), Vec(0.0f, s, unk2C));
        fn_800E85FC(&unk30, &v, 0, 0);
        if (!isScheduled()) {
            mFrame = mManager->mFrame + 60;
            linkBefore(&mManager->mFrameLists[mFrame & 63]);
        }
    }
}

void Class_800E8328::fn_800E8BBC(const Struct_800C1388_At* at)
{
    if (fn_800E9674()) {
        fn_800E8828();
        Vec v = unk3C ? Vec(0.0f, 0.0f, -50.0f) : Vec(0.0f, 0.0f, 0.0f);
        float s = fastSqrt(unk18->unk30 * unk18->unk30 - unk2C * unk2C);
        Vec d = fn_800E7FA8_inline(fn_800E933C()->getRotation(), Vec(0.0f, s, unk2C));
        fn_800E85FC(&unk30, &v, 0, at);
        if (!isScheduled()) {
            mFrame = mManager->mFrame + 60;
            linkBefore(&mManager->mFrameLists[mFrame & 63]);
        }
    }
}

void Class_800E8328::fn_800E8DC4()
{
    Vec v = unk18->unk34 != 0.0f ? Vec(0.0f, 0.0f, -25.0f) : Vec(0.0f, 0.0f, 0.0f);
    Vec a(0.0f, 0.0f, 1.0f);
    fn_800E85FC(&a, &v, 1, 0);
    if (!isScheduled()) {
        mFrame = mManager->mFrame + 60;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
}

Class_800E8328* fn_800E9700(Struct_800E8328_Params* p, Class_800683D4* c)
{
    return new Class_800E8328(p, c);
}

// Registers a gun type's factory
struct Struct_800E9940_Reg {
    Struct_800E9940_Reg(const char* name, Class_800E8328* (*fn)(Struct_800E8328_Params* p, Class_800683D4* c))
    {
        fn_800E9940(name, fn);
    }
};

static Struct_800E9940_Reg lbl_800E9940_reg("default", fn_800E9700);

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
