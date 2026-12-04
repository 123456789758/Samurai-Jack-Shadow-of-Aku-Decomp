#line 2 "c:/ad/jack/src/jackmain/JackArmor.cpp"
// Jack's armor (jackmain/JackArmor.h): its effects, its levels and the bones it hides.
// NON-MATCHING: the original also has copies of __node_alloc's pair and of a map<string, 4-byte>
// erase (first copy fn_8004C604) from a header not identified yet (game.cpp lacks them too).
// All names are placeholders (see CLAUDE.md), except those from its asserts.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8003F26C.h"
#include "jackmain/JackArmor.h"
#include "elem/unk_basicstring.h"

// From the assert "armorType<JACK_ARMOR_TYPE_COUNT && armorType >= JACK_ARMOR_NONE"
enum {
    JACK_ARMOR_NONE = -1,
    JACK_ARMOR_TYPE_COUNT = 4
};

// A bone of an animation player (its matrix and whether it is overridden)

CellId getThingCell(Thing* o);  // its cell
TaskManager* fn_80084FB4();  // the game's scheduler (jackmain/game.cpp)
void makeTranslation(Mat& m, const Vec& t);  // translation (elem/bent/unk_80194800.cpp)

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
    // NON-MATCHING: 52 of 147 instructions differ (ours has 1 more), starting before the call to
    // fn_801967E8.
    if (!unk1C.operator->()) {
        return;
    }
    ELEM_ASSERT(55, armorType<JACK_ARMOR_TYPE_COUNT && armorType >= JACK_ARMOR_NONE);
    if (unk0) {
        unk10.stop(1);
        unk10.release();
    }
    unk4 = armorType;
    if (armorType == -1) {
        fn_800893AC();
        unk0 = 0;
        unk8 = 0;
    } else {
        fn_80088D94();
        const Struct_802622F0* typeInfo = &lbl_802622F0[armorType];
        unk0 = typeInfo;
        ELEM_ASSERT(75, typeInfo);
        unkC = 0;
        unk8 = 3;
        const char* name = unk0->unk0;
        Class_800683D4* p = unk1C.operator->();
        CellList cells(getThingCell(p));
        unk10.fn_800FE22C(name, &cells, 8, p, 0, fn_80084FB4(), 8);
    }
}

void Class_80088784::fn_800889CC(int level)
{
    // NON-MATCHING: an if/else is laid out the other way round; 16 of 178 instructions differ (ours
    // has 4 more), starting before the call to getThingCell.
    unk8 = level;
    if (!unk0) {
        return;
    }
    const char* name = 0;
    switch (level) {
    case 3:
        name = unk0->unk0;
        break;
    case 2:
        name = unk0->unk4;
        break;
    case 1:
        name = unk0->unk8;
        break;
    }
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
    Mat m;
    makeTranslation(m, p->getCenter());
    EffectHandle fx;
    {
        const char* hit = unk0->unkC;
        CellList cells;
        CellId id = getThingCell(p);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        fx.fn_800FE22C(hit, &cells, 9, 0, &m, fn_80084FB4(), 8);
    }
    unk10.stop(1);
    unk10.release();
    if (name) {
        CellId id = getThingCell(p);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        unk10.fn_800FE22C(name, &cells, 8, p, 0, fn_80084FB4(), 8);
    } else {
        fn_800893AC();
        unk4 = -1;
        unk0 = 0;
        unk8 = 0;
    }
    unkC = 0;
}

int Class_80088784::fn_80088C84(int damage)
{
    if (!unk0) {
        return damage;
    }
    damage = (int)floorf((float)damage * (1.0f - unk0->unk14) + 0.5f);
    Class_800DFF98& t = unk24;
    if (t.unk20 == 0 || t.unk20 == 3) {
        unkC++;
        t.fn_800E01F8();
        t.fn_800E0068(1.0f);
    }
    if (unkC >= unk0->unk10) {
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
    m[0][0] *= s;
    m[0][1] *= s;
    m[0][2] *= s;
    m[0][3] *= s;
    m[1][0] *= s;
    m[1][1] *= s;
    m[1][2] *= s;
    m[1][3] *= s;
    m[2][0] *= s;
    m[2][1] *= s;
    m[2][2] *= s;
    m[2][3] *= s;
}

// Scales a bone away (hides it)
static inline void fn_80088D94_inline2(Struct_800F5360* b)
{
    if (b) {
        fn_80088D94_inline(b->unk0, 0.0f);
        *(Vec4*)b->unk0[3] = Vec4(0.0f, 0.0f, 0.0f, 1.0f);
        b->unkBC = 1;
    }
}

void Class_80088784::fn_80088D94()
{
    // NON-MATCHING: 136 of 390 instructions differ (ours has 10 fewer), starting before the call to
    // Class_800F0F28::fn_800F4AFC.
    if (!unk1C.operator->()) {
        return;
    }
    Class_800F0F28* a = unk1C->unk138;
    if (!a) {
        return;
    }
    fn_80088D94_inline2(a->fn_800F4AFC("R_LowArmScale1"));
    fn_80088D94_inline2(a->fn_800F4AFC("R_LowArmScale2"));
    fn_80088D94_inline2(a->fn_800F4AFC("L_LowArmScale1"));
    fn_80088D94_inline2(a->fn_800F4AFC("L_LowArmScale2"));
    Struct_800F5360* hair = a->fn_800F4AFC("hair");
    if (hair) {
        fn_80088D94_inline(hair->unk0, 0.0f);
        hair->unkBC = 1;
    }
    fn_80088D94_inline2(a->fn_800F4AFC("pony1"));
}

void Class_80088784::fn_800893AC()
{
    if (!unk1C.operator->()) {
        return;
    }
    Class_800F0F28* a = unk1C->unk138;
    if (!a) {
        return;
    }
    Struct_800F5360* b;
    if ((b = a->fn_800F4AFC("R_LowArmScale1")) != 0) {
        b->unkBC = 0;
    }
    if ((b = a->fn_800F4AFC("R_LowArmScale2")) != 0) {
        b->unkBC = 0;
    }
    if ((b = a->fn_800F4AFC("L_LowArmScale1")) != 0) {
        b->unkBC = 0;
    }
    if ((b = a->fn_800F4AFC("L_LowArmScale2")) != 0) {
        b->unkBC = 0;
    }
    if ((b = a->fn_800F4AFC("hair")) != 0) {
        *(Vec4*)b->unk0[0] = g_identity.getRow(0);
        *(Vec4*)b->unk0[1] = g_identity.getRow(1);
        *(Vec4*)b->unk0[2] = g_identity.getRow(2);
        b->unkBC = 0;
    }
    if ((b = a->fn_800F4AFC("pony1")) != 0) {
        b->unkBC = 0;
    }
    if ((b = a->fn_800F4AFC("pony2")) != 0) {
        b->unkBC = 0;
    }
}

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
    if (unk4 > -1) {
        fn_80088D94();
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE818 = 0;
int lbl_803BE81C = 0;
int lbl_803BE820 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
