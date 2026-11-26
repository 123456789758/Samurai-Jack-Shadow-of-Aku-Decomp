#ifndef JACKMAIN_JACKARMOR_H
#define JACKMAIN_JACKARMOR_H
// Jack's armor (jackmain/JackArmor.cpp): an armor type (bamboo, rock, leather, urban; -1 none)
// worn at a level of 3 down to 1, losing a level after a number of hits. All names are
// placeholders (see CLAUDE.md), except those from its asserts (armorType, typeInfo).
#include "elem/mud/unk_800FDB24.h"
#include "elem/unk_801960B8_list.h"
#include "elem/unk_8014928C.h"
#include "jackmain/unk_800DFF98.h"
#include "jackmain/unk_80065CA8.h"

class Class_800683D4;

// An armor type (lbl_802622F0)
struct Struct_802622F0 {
    const char* unk0;  // its effect at level 3
    const char* unk4;  // level 2
    const char* unk8;  // level 1
    const char* unkC;  // losing a level
    int unk10;  // hits per level
    float unk14;  // how much of the damage it takes
};

class Class_80088784 {
public:
    Class_80088784(Class_800683D4* player)
        : unk0(0), unk4(-1), unk8(0), unkC(0), unk1C(player), unk24(player->fn_80191558_inline5(), 5)
    {
    }
    void fn_80088784(int armorType);  // puts it on (-1: takes it off)
    void fn_800889CC(int level);
    int fn_80088C84(int damage);  // takes a hit: the damage that gets through
    void fn_80088D94();  // hides the bones under the armor
    void fn_800893AC();  // shows them again
    void fn_8008995C();  // loses a level
    int fn_800899A0();  // hits taken at this level
    int fn_800899A8();  // most hits it can take
    int fn_800899CC();  // hits it can still take
    void fn_800899F8();  // hides the bones again if it is worn

    const Struct_802622F0* unk0;  // typeInfo
    int unk4;  // armorType
    int unk8;  // level
    int unkC;  // hits taken at this level
    Class_800FE1A0 unk10;  // its effect
    Class_801960B8_Ref<Class_800683D4> unk1C;  // the player
    Class_800DFF98 unk24;  // hit cooldown
};

extern Class_80088784* lbl_803BEB98;

#endif
