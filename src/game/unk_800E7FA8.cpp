#line 2 "c:/ad/jack/src/game/unk_800E7FA8.cpp"
// A character's gun (game/unk_800E7FA8.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: first draft
#include <new>
#include <string>
#include <stdio.h>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_80107F98.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_800C1388.h"
#include "game/unk_800E7FA8.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

Class_80192DE8* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)
int fn_800D435C(Struct_800683D4_Params* p);  // its damage (jackmain/species.cpp)

Class_800E8328* Class_800E8328::fn_800E94A4(const char* name, Class_800683D4* c)
{
    // NON-MATCHING: first draft
    Struct_800E8328_Params* p = fn_800EB4BC(name);
    if (!p || !p->unk58) {
        return 0;
    }
    Class_800E8328* g = p->unk58(p, c);
    g->fn_800E81F4();
    return g;
}

Class_800E8328::Class_800E8328(Struct_800E8328_Params* p, Class_800683D4* c)
    : Class_80191558(fn_80084FBC(), 5), unk18(p), unk1C(c), unk48(fn_80084FBC(), 5)
{
    // NON-MATCHING: first draft
    unk3C = 0;
    unk40 = 0;
}

void Class_800E8328::fn_800E95C4(Class_800C1388* proj)
{
    Struct_800E8328_Params* p = unk18;
    if (p->unk34 == 0.0f) {
        if (p->unk30 == 0.0f) {
            proj->fn_800C1644(p->unkC, 4, (int)(p->unk38 * 60.0f));
        } else {
            proj->fn_800C1644(p->unkC, 1, (int)(p->unk38 / p->unk30 * 60.0f));
        }
    } else {
        proj->fn_800C1644(p->unkC, 1, 0);
    }
}

int Class_800E8328::fn_800E9674()
{
    int r = unk48.unk20 != 1;
    if (r) {
        unk48.fn_800E01F8();
        unk48.fn_800E0068(unk18->unk48 * (1.0f / 60.0f));
    }
    return r;
}

Class_800E8328::~Class_800E8328()
{
}

void Class_800E8328::fn_801916B8()
{
    // NON-MATCHING: first draft
    int done = 1;
    if (unk6C.get()) {
        if (unk6C->unk8.fn_800FE5E0()) {
            printf("deleting muzzleEffect\n");
            unk6C.reset();
        } else {
            done = 0;
        }
    }
    if (unk28.get()) {
        if (unk28->unk8.fn_800FE5E0()) {
            printf("deleting chargeEffect\n");
            unk28.reset();
        } else {
            done = 0;
        }
    }
    if (!done) {
        unkC = unk8->unk0 + 60;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
}

void Class_800E8328::fn_800E81F4()
{
    // NON-MATCHING: first draft
    if (!unk18) {
        if (unk24.get()) {
            unk24->fn_80108B4C();
            delete unk24.release();
        }
    } else {
        if (!unk24.get()) {
            std::auto_ptr<Class_801089B0> e(new Class_801089B0);
            unk24 = e;
        }
        Class_800683D4* c = fn_800E933C();
        unk24->fn_80108190(unk18->unk8, c ? static_cast<Class_800FDA70*>(c) : 0, "m_gun", 5);
    }
}

void Class_800E8328::fn_800E8328(int barrel)
{
    // NON-MATCHING: first draft
    if (unk18) {
        if (barrel == 0 || barrel == 1) {
            Class_800683D4* c = fn_800E933C();
            unk24->fn_80108190(unk18->unk8, c ? static_cast<Class_800FDA70*>(c) : 0, "m_gun", 5);
        } else {
            std::string name("m_gun_");
            if (barrel >= 0) {
                char buf[24];
                sprintf(buf, "%d", barrel);
                name += buf;
                Class_800683D4* c = fn_800E933C();
                unk24->fn_80108190(unk18->unk8, c ? static_cast<Class_800FDA70*>(c) : 0, name.c_str(), 5);
            }
        }
    }
}

void Class_800E8328::fn_800E85FC(const Vec* v, const Vec* a, int b, const Struct_800C1388_At* at)
{
    // NON-MATCHING: first draft
    printf("fire projectile.\n");
    Vec4 from = unk24->fn_801084EC("m_muzzle");
    if (at) {
        from = *(const Vec4*)at;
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
    int damage = p->unk44;
    if (damage < 1) {
        damage = fn_800D435C(fn_800E933C()->unk134);
    }
    d.unk18 = damage;
    d.unk1C = unk18->unk40;
    Class_800C1388* proj = fn_800C2FE0(unk18->unk3C, &d, fn_800E933C(), (const Struct_800C1388_At*)&from, v, a, b);
    if (unk40) {
        proj->fn_800C308C((Class_800683D4*)lbl_803C020C->playerCritter);
    }
    fn_800E95C4(proj);
}

void Class_800E8328::fn_800E8828()
{
    // NON-MATCHING: first draft
    if (!unk6C.get()) {
        std::auto_ptr<Class_801089B0> e(new Class_801089B0);
        unk6C = e;
    }
    unk6C->fn_80108190(unk18->unk20, unk24.get(), "m_muzzle", 5);
}

void Class_800E8328::fn_800E88F0()
{
    // NON-MATCHING: first draft
    if (!unk28.get()) {
        std::auto_ptr<Class_801089B0> e(new Class_801089B0);
        unk28 = e;
    }
    unk28->fn_80108190(unk18->unk24, unk24.get(), "m_muzzle", 5);
}

void Class_800E8328::fn_800E89B8()
{
    // NON-MATCHING: first draft
    if (fn_800E9674()) {
        fn_800E8828();
        Vec v(0.0f, 0.0f, unk3C ? -50.0f : 0.0f);
        float s = fn_80194800_inline6(unk18->unk30 * unk18->unk30 - unk2C * unk2C);
        Quat q = fn_800E933C()->fn_8014A354();
        Vec dir;
        q.fn_8018E92C(Vec(0.0f, s, unk2C), dir);
        Vec d(dir);
        fn_800E85FC(&unk30, &v, 0, 0);
        if (!fn_80191558_inline()) {
            unkC = unk8->unk0 + 60;
            fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
        }
    }
}

void Class_800E8328::fn_800E8BBC(const Struct_800C1388_At* at)
{
    // NON-MATCHING: first draft
    if (fn_800E9674()) {
        fn_800E8828();
        Vec v(0.0f, 0.0f, unk3C ? -50.0f : 0.0f);
        float s = fn_80194800_inline6(unk18->unk30 * unk18->unk30 - unk2C * unk2C);
        Quat q = fn_800E933C()->fn_8014A354();
        Vec dir;
        q.fn_8018E92C(Vec(0.0f, s, unk2C), dir);
        Vec d(dir);
        fn_800E85FC(&unk30, &v, 0, at);
        if (!fn_80191558_inline()) {
            unkC = unk8->unk0 + 60;
            fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
        }
    }
}

void Class_800E8328::fn_800E8DC4()
{
    // NON-MATCHING: first draft
    Vec v(0.0f, 0.0f, unk18->unk34 == 0.0f ? 0.0f : -25.0f);
    Vec a(0.0f, 0.0f, 1.0f);
    fn_800E85FC(&a, &v, 1, 0);
    if (!fn_80191558_inline()) {
        unkC = unk8->unk0 + 60;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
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
