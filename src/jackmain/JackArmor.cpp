#line 2 "c:/ad/jack/src/jackmain/JackArmor.cpp"
// Jack's armor (jackmain/JackArmor.h): its effects, its levels and the bones it hides.
// NON-MATCHING: the original also has copies of __node_alloc's pair and of a map<string, 4-byte>
// erase (first copy fn_8004C604) from a header not identified yet (game.cpp lacks them too).
// All names are placeholders (see CLAUDE.md), except those from its asserts.
#include <new>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80194800.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8003F26C.h"
#include "jackmain/JackArmor.h"

// From the assert "armorType<JACK_ARMOR_TYPE_COUNT && armorType >= JACK_ARMOR_NONE"
enum {
    JACK_ARMOR_NONE = -1,
    JACK_ARMOR_TYPE_COUNT = 4
};

// A bone of an animation player (its matrix and whether it is overridden)
struct Struct_800F4AFC {
    Mat unk0;
    char unk40[0x7C];
    char unkBC;  // overridden
};

Struct_800F4AFC* fn_800F4AFC(Class_800F0F28* a, const char* bone);
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
Class_80192DE8* fn_80084FB4();  // the game's scheduler (jackmain/game.cpp)
void fn_801952B0(Mat& m, const Vec& t);  // translation (elem/bent/unk_80194800.cpp)

Struct_802622F0 lbl_802622F0[4] = {
    {"characters/jack3/fx/fx_armor_bamboo_1", "characters/jack3/fx/fx_armor_bamboo_2",
     "characters/jack3/fx/fx_armor_bamboo_3", "characters/jack3/fx/fx_armor_bamboo_break", 2, 1.0f},
    {"characters/jack3/fx/fx_armor_rock_1", "characters/jack3/fx/fx_armor_rock_2",
     "characters/jack3/fx/fx_armor_rock_3", "characters/jack3/fx/fx_armor_rock_break", 3, 1.0f},
    {"characters/jack3/fx/fx_armor_leather_1", "characters/jack3/fx/fx_armor_leather_2",
     "characters/jack3/fx/fx_armor_leather_3", "characters/jack3/fx/fx_armor_leather_break", 1, 1.0f},
    {"characters/jack3/fx/fx_armor_urban_1", "characters/jack3/fx/fx_armor_urban_2",
     "characters/jack3/fx/fx_armor_urban_3", "characters/jack3/fx/fx_armor_urban_break", 4, 1.0f},
};

// 0x40 unreferenced zero bytes after the table (an explicitly initialized object)
float lbl_80262350[16] = {0.0f};

void Class_80088784::fn_80088784(int armorType)
{
    // NON-MATCHING: first draft
    if (!unk1C.operator->()) {
        return;
    }
#line 55
    ELEM_ASSERT(armorType<JACK_ARMOR_TYPE_COUNT && armorType >= JACK_ARMOR_NONE);
    if (unk0) {
        unk10.fn_800FE3B8(1);
        unk10.fn_800FDDC8();
    }
    unk4 = armorType;
    if (armorType == -1) {
        fn_800893AC();
        unk8 = 0;
        unk0 = 0;
    } else {
        fn_80088D94();
        const Struct_802622F0* typeInfo = &lbl_802622F0[armorType];
        unk0 = typeInfo;
#line 75
        ELEM_ASSERT(typeInfo);
        unkC = 0;
        unk8 = 3;
        const char* name = unk0->unk0;
        Class_800683D4* p = unk1C.operator->();
        Struct_800FB90C id = fn_8014A850(p);
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk10.fn_800FE22C(name, &cells, 8, p, 0, fn_80084FB4(), 8);
    }
}

void Class_80088784::fn_800889CC(int level)
{
    // NON-MATCHING: first draft
    unk8 = level;
    if (!unk0) {
        return;
    }
    const char* name = 0;
    switch (level) {
    case 1:
        name = unk0->unk8;
        break;
    case 2:
        name = unk0->unk4;
        break;
    case 3:
        name = unk0->unk0;
        break;
    }
    Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
    Mat m;
    fn_801952B0(m, p->fn_8014A2F0());
    Class_800FE1A0 fx;
    {
        const char* hit = unk0->unkC;
        Struct_800FB90C id = fn_8014A850(p);
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        fx.fn_800FE22C(hit, &cells, 9, 0, &m, fn_80084FB4(), 8);
    }
    unk10.fn_800FE3B8(1);
    unk10.fn_800FDDC8();
    if (!name) {
        fn_800893AC();
        unk8 = 0;
        unk4 = -1;
        unk0 = 0;
    } else {
        Struct_800FB90C id = fn_8014A850(p);
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk10.fn_800FE22C(name, &cells, 8, p, 0, fn_80084FB4(), 8);
    }
    unkC = 0;
}

int Class_80088784::fn_80088C84(int damage)
{
    // NON-MATCHING: first draft (deferred here, not in the original)
    if (!unk0) {
        return damage;
    }
    damage = (int)floorf((float)damage * (1.0f - unk0->unk14) + 0.5f);
    if (unk24.unk20 == 0 || unk24.unk20 == 3) {
        unkC++;
        unk24.fn_800E01F8();
        unk24.fn_800E0068(1.0f);
    }
    if (unk0->unk10 <= unkC) {
        if (unk1C.operator->()) {
            fn_800889CC(unk8 - 1);
        }
        damage = 0;
    }
    return damage;
}

// Scales a bone's first three rows
static inline void fn_80088D94_inline(Mat& m, float s)
{
    m.unk0[0][0] *= s;
    m.unk0[0][1] *= s;
    m.unk0[0][2] *= s;
    m.unk0[0][3] *= s;
    m.unk0[1][0] *= s;
    m.unk0[1][1] *= s;
    m.unk0[1][2] *= s;
    m.unk0[1][3] *= s;
    m.unk0[2][0] *= s;
    m.unk0[2][1] *= s;
    m.unk0[2][2] *= s;
    m.unk0[2][3] *= s;
}

// Scales a bone away (hides it)
static inline void fn_80088D94_inline2(Struct_800F4AFC* b, float s)
{
    if (b) {
        fn_80088D94_inline(b->unk0, s);
        b->unk0.unk0[3][0] = s;
        b->unk0.unk0[3][1] = s;
        b->unk0.unk0[3][2] = s;
        b->unk0.unk0[3][3] = 1.0f;
        b->unkBC = 1;
    }
}

void Class_80088784::fn_80088D94()
{
    // NON-MATCHING: first draft
    if (!unk1C.operator->()) {
        return;
    }
    Class_800F0F28* a = unk1C->unk138;
    if (!a) {
        return;
    }
    fn_80088D94_inline2(fn_800F4AFC(a, "R_LowArmScale1"), 0.0f);
    fn_80088D94_inline2(fn_800F4AFC(a, "R_LowArmScale2"), 0.0f);
    fn_80088D94_inline2(fn_800F4AFC(a, "L_LowArmScale1"), 0.0f);
    fn_80088D94_inline2(fn_800F4AFC(a, "L_LowArmScale2"), 0.0f);
    Struct_800F4AFC* hair = fn_800F4AFC(a, "hair");
    if (hair) {
        fn_80088D94_inline(hair->unk0, 0.0f);
        hair->unkBC = 1;
    }
    fn_80088D94_inline2(fn_800F4AFC(a, "pony1"), 0.0f);
}

void Class_80088784::fn_800893AC()
{
    // NON-MATCHING: first draft
    if (!unk1C.operator->()) {
        return;
    }
    Class_800F0F28* a = unk1C->unk138;
    if (!a) {
        return;
    }
    Struct_800F4AFC* b;
    if ((b = fn_800F4AFC(a, "R_LowArmScale1")) != 0) {
        b->unkBC = 0;
    }
    if ((b = fn_800F4AFC(a, "R_LowArmScale2")) != 0) {
        b->unkBC = 0;
    }
    if ((b = fn_800F4AFC(a, "L_LowArmScale1")) != 0) {
        b->unkBC = 0;
    }
    if ((b = fn_800F4AFC(a, "L_LowArmScale2")) != 0) {
        b->unkBC = 0;
    }
    if ((b = fn_800F4AFC(a, "hair")) != 0) {
        ((Vec4*)b->unk0.unk0)[0] = ((const Vec4*)lbl_8038AE7C.unk0)[0];
        ((Vec4*)b->unk0.unk0)[1] = ((const Vec4*)lbl_8038AE7C.unk0)[1];
        ((Vec4*)b->unk0.unk0)[2] = ((const Vec4*)lbl_8038AE7C.unk0)[2];
        b->unkBC = 0;
    }
    if ((b = fn_800F4AFC(a, "pony1")) != 0) {
        b->unkBC = 0;
    }
    if ((b = fn_800F4AFC(a, "pony2")) != 0) {
        b->unkBC = 0;
    }
}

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

void Class_80088784::fn_8008995C()
{
    if (unk1C.operator->()) {
        fn_800889CC(unk8 - 1);
    }
}

int Class_80088784::fn_800899A0()
{
    return unkC;
}

int Class_80088784::fn_800899A8()
{
    return lbl_802622F0[unk4].unk10 * 3;
}

int Class_80088784::fn_800899CC()
{
    return unk8 * lbl_802622F0[unk4].unk10 - unkC;
}

void Class_80088784::fn_800899F8()
{
    if (unk4 >= 0) {
        fn_80088D94();
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE818 = 0;
int lbl_803BE81C = 0;
int lbl_803BE820 = 0;

#include "elem/unk_static48.h"
