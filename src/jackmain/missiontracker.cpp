#line 2 "c:/ad/jack/src/jackmain/missiontracker.cpp"
// The missions and the player's progress. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: the unit has a copy of a map<string, 4-byte value>'s _M_erase (80095550, first copy
// fn_8004C604) and the __node_alloc pair and _M_deallocate that come with it, from a header not
// identified yet; and an unreferenced "basic_string" in .rodata.
#include <new>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/elua.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/configtable.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegame.h"

extern "C" int strcasecmp(const char* a, const char* b);

// The settings' class (elem/bent/unk_801831B8.cpp)
class Class_80184180 {
public:
    void fn_801841AC(int value);
};
extern Class_80183234 lbl_803BFC94;  // jackmain/game.cpp
extern Class_801053E8 lbl_803BFDA0;  // "rescued_villagers"
extern Class_801053E8 lbl_803BFDA4;  // "health_boost"
extern Class_801053E8 lbl_803BFDA8;  // "power_boost"
extern Class_801053E8 lbl_803BFDAC;  // "zen_boost"

// The game's dialog (jackmain/unk_800D622C.cpp)
class Class_800D622C {
public:
    virtual void fn_v00();
    virtual void fn_v01(const char* text);  // shows a message
};
Class_800D622C* fn_800D622C();
void fn_8007BDA0();  // jackmain/game.cpp

// A save slot (jackmain/savegame.cpp)

// What the player gets with a sword
struct Struct_800938B8_Msg {
    Struct_800938B8_Msg(int type, int a, int b) : unk0(type), unk4(a), unk8(b) {}
    int unk0;
    int unk4;
    int unk8;
};

inline void fn_8006211C(char* buf, const char* fmt, ...);
inline void fn_8007B264(char* buf, const char* fmt, ...);
inline void fn_8006523C(char* buf, const char* fmt, ...);

int lbl_8026D7A8[4] = {1, 2, 4, 0};  // each realm's sword (0: perma zen)
const char* lbl_8026D7B8[4] = {"village", "grove", "cave", "city"};  // the realms
int lbl_8026D7C8[32] = {0};

// The missions' names, by realm
struct Struct_802D0710 {
    Struct_802D0710() { unk0[0] = 0; }
    char unk0[100];
};
Struct_802D0710 lbl_802D0710[4][5];
int lbl_802D0EE0[4];  // the missions in each realm

void Class_80093A94::fn_80095754(int level)
{
    unk88 = level;
    lbl_803BFDA4.fn_80105550((float)level);
}

void Class_80093A94::fn_800957A0(int level)
{
    unk8C = level;
    lbl_803BFDA8.fn_80105550((float)level);
}

void Class_80093A94::fn_800957EC(int level)
{
    unk90 = level;
    lbl_803BFDAC.fn_80105550((float)level);
}

int Class_80093A94::fn_80095838()
{
    if (m_whichRealm > 3) {
        return 0;
    }
    return unk124[lbl_8026D7A8[m_whichRealm]];
}

void Class_80093A94::fn_8009586C(int mission)
{
    unk4CF0 = mission;
}

Class_80093A94::~Class_80093A94()
{
}

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline void fn_8007B264(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x28, fmt, ap);
    va_end(ap);
    buf[0x27] = 0;
}

const char* Class_80093A94::fn_80095A04(const char* level)
{
    const char* movies[14] = {
        "levels/movies/archeologist_intro", "levels/cave/cave_1b",
        "levels/movies/city_intro", "levels/city/city_1",
        "levels/movies/extor", "levels/city/city_3b",
        "levels/movies/meet_king", "levels/village/village_2a",
        "levels/movies/village_outro", "levels/village/village_boss",
        "levels/movies/tree_spirit", "levels/grove/grove_3c",
        "levels/movies/cave_outro", "levels/cave/cave_boss",
    };
    for (int i = 0; i < 7; i++) {
        if (!strcmp(level, movies[i * 2])) {
            return movies[i * 2 + 1];
        }
    }
    return level;
}

void Class_80093A94::fn_800938B8(int n)
{
    // NON-MATCHING: first draft
    unk58 += n;
    lbl_803BFDA0.fn_80105550((float)unk58);
    Class_80142760* sim = lbl_803C020C;
    if (m_whichRealm < 4) {
        int sword = lbl_8026D7A8[m_whichRealm];
        int need = sword ? 30 : 60;
        int total = unk58 + unk64;
        if (total >= need && total - n < need) {
            if (!sword) {
                unk4CF4 = 1;
                ((Class_800683D4*)sim->playerCritter)->fn_8006B784();
                fn_800D622C()->fn_v01("get_perma_zen");
            } else {
                unk124[sword] = 2;
                ((Class_800683D4*)sim->playerCritter)->fn_8006B784();
                const char* names[3] = {"get_fire_sword_2", "get_crystal_sword_2", "get_electric_sword_2"};
#line 77
                ELEM_ASSERT(m_whichRealm<3);
                fn_800D622C()->fn_v01(names[m_whichRealm]);
                Struct_800938B8_Msg m(0x20, 0, sword);
                ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
            }
        }
    }
}

Class_80093A94::Class_80093A94()
{
    // NON-MATCHING: first draft
    unk90 = 0;
    m_whichRealm = -1;
    unk58 = 0;
    unk5C = 0;
    unk60 = 0;
    unk68 = 0;
    unk6C = 0;
    unk70 = 0;
    unk74 = 0;
    unk78 = 0;
    unk7C = 0;
    unk80 = 0;
    unk84 = 0;
    unk88 = 0;
    unk8C = 0;
    unk1D64[0] = 0;
    unk4CF4 = 0;
    unk4CF0 = 0;
    fn_80093D94();
    fn_80094238();
    fn_80093EEC();
    fn_80094390();
    fn_80094478();
    for (int i = 0; i < 75; i++) {
        unk6C += unk144[i].unk5C;
        unk80 += unk144[i].unk58;
    }
    for (int i = 4; i >= 0; i--) {
        unk124[i] = 0;
    }
    for (int i = PD_MAX_PICKUP_TYPES - 1; i >= 0; i--) {
        unk1DB4[i] = 0;
    }
    for (int r = 0; r < 4; r++) {
        for (int m = 4; m >= 0; m--) {
            unk0[r][m] = 0;
        }
    }
}

void Class_80093A94::fn_80093C14(int difficulty, int slot)
{
    // NON-MATCHING: first draft
    unk58 = 0;
    unk5C = 0;
    unk60 = 0;
    unk64 = 0;
    unk70 = 0;
    unk74 = 0;
    unk78 = 0;
    unk138[0] = 0;
    unk138[1] = 0;
    unk138[2] = 0;
    unk84 = 0;
    fn_80095754(0);
    fn_800957EC(0);
    fn_800957A0(0);
    unk4CF0 = difficulty;
    m_whichRealm = -1;
    for (int i = 4; i >= 0; i--) {
        unk124[i] = 0;
    }
    for (int i = PD_MAX_PICKUP_TYPES - 1; i >= 0; i--) {
        unk1DB4[i] = 0;
    }
    for (int i = 0; i < 75; i++) {
        unk144[i].fn_80096218();
    }
    fn_8007BDA0();
    for (int r = 0; r < 4; r++) {
        for (int m = 4; m >= 0; m--) {
            unk0[r][m] = 0;
        }
    }
    Struct_800C6E18* s = fn_800C6E18(slot);
    memset(s, 0, sizeof(Struct_800C6E18));
    fn_80094F98(s);
}

void Class_80093A94::fn_80093D94()
{
    // NON-MATCHING: first draft
    lua_State* L = lbl_803C00A4;
    char name[256];
    name[0] = 0;
    lua_pushstring(L, "maxvillagers");
    lua_gettable(L, LUA_GLOBALSINDEX);
    for (int r = 0; r < 4; r++) {
        lua_pushstring(L, lbl_8026D7B8[r]);
        lua_rawget(L, -2);
        lua_pushnil(L);
        while (lua_next(L, -2)) {
            const char* level = lua_tostring(L, -2);
            unsigned int n = (unsigned int)lua_tonumber(L, -1);
            fn_8006211C(name, "levels/%s/%s", lbl_8026D7B8[r], level);
            unk144[fn_80095AD0(name)].unk5C = n;
            lua_settop(L, -2);
        }
        lua_settop(L, 1);
    }
    lua_settop(L, 0);
}

void Class_80093A94::fn_80093EEC()
{
    // NON-MATCHING: first draft
    Class_800FBE84 t("relicPowerups");
    unk94[0] = t.fn_800FC214("healthBoost0", 0.0f);
    unk94[1] = t.fn_800FC214("healthBoost1", 0.0f);
    unk94[2] = t.fn_800FC214("healthBoost2", 0.0f);
    unk94[3] = t.fn_800FC214("healthBoost3", 0.0f);
    unkA4[0] = t.fn_800FC214("powerBoost0", 0.0f);
    unkA4[1] = t.fn_800FC214("powerBoost1", 0.0f);
    unkA4[2] = t.fn_800FC214("powerBoost2", 0.0f);
    unkA4[3] = t.fn_800FC214("powerBoost3", 0.0f);
    unkB4[0] = t.fn_800FC214("zenBoost0", 0.0f);
    unkB4[1] = t.fn_800FC214("zenBoost1", 0.0f);
    unkB4[2] = t.fn_800FC214("zenBoost2", 0.0f);
    unkB4[3] = t.fn_800FC214("zenBoost3", 0.0f);
    unkC4[0] = t.fn_800FC214("zenCost0", 0.0f);
    unkC4[1] = t.fn_800FC214("zenCost1", 0.0f);
    unkC4[2] = t.fn_800FC214("zenCost2", 0.0f);
    unkC4[3] = t.fn_800FC214("zenCost3", 0.0f);
    // NON-MATCHING: the prices' default 0 goes through an int-to-float conversion in the original
    unkF4[0] = 0;
    unkF4[1] = (int)t.fn_800FC214("healthLevel1", 0.0f);
    unkF4[2] = (int)t.fn_800FC214("healthLevel2", 0.0f);
    unkF4[3] = (int)t.fn_800FC214("healthLevel3", 0.0f);
    unk104[0] = 0;
    unk104[1] = (int)t.fn_800FC214("powerLevel1", 0.0f);
    unk104[2] = (int)t.fn_800FC214("powerLevel2", 0.0f);
    unk104[3] = (int)t.fn_800FC214("powerLevel3", 0.0f);
    unk114[0] = 0;
    unk114[1] = (int)t.fn_800FC214("zenLevel1", 0.0f);
    unk114[2] = (int)t.fn_800FC214("zenLevel2", 0.0f);
    unk114[3] = (int)t.fn_800FC214("zenLevel3", 0.0f);
}

void Class_80093A94::fn_80094238()
{
    // NON-MATCHING: first draft
    lua_State* L = lbl_803C00A4;
    char name[256];
    name[0] = 0;
    lua_pushstring(L, "maxrelics");
    lua_gettable(L, LUA_GLOBALSINDEX);
    for (int r = 0; r < 4; r++) {
        lua_pushstring(L, lbl_8026D7B8[r]);
        lua_rawget(L, -2);
        lua_pushnil(L);
        while (lua_next(L, -2)) {
            const char* level = lua_tostring(L, -2);
            unsigned int n = (unsigned int)lua_tonumber(L, -1);
            fn_8006211C(name, "levels/%s/%s", lbl_8026D7B8[r], level);
            unk144[fn_80095AD0(name)].unk58 = n;
            lua_settop(L, -2);
        }
        lua_settop(L, 1);
    }
    lua_settop(L, 0);
}

void Class_80093A94::fn_80094390()
{
    // NON-MATCHING: first draft (deferred here, not in the original; the fn_8007B264 copy moves too)
    Class_800FBE84 t("missionnames");
    char key[0x28];
    for (int r = 0; r < 4; r++) {
        for (int m = 0; m < 5; m++) {
            key[0] = 0;
            fn_8007B264(key, "%s_%d", lbl_8026D7B8[r], m);
            const char* s = t.fn_800FC2A4(key, 0);
            if (s) {
                lbl_802D0EE0[r] = m + 1;
                fn_80191BC0(lbl_802D0710[r][m].unk0, s, 100);
            }
        }
    }
}

void Class_80093A94::fn_80094478()
{
    Class_800FBE84 t("swordPowerups");
    unkD4[0] = t.fn_800FC214("flameLevel1", 1.0f);
    unkD4[1] = t.fn_800FC214("flameLevel2", 1.0f);
    unkD4[2] = t.fn_800FC214("crystalLevel1", 1.0f);
    unkD4[3] = t.fn_800FC214("crystalLevel2", 1.0f);
    unkD4[4] = t.fn_800FC214("iceLevel1", 1.0f);
    unkD4[5] = t.fn_800FC214("iceLevel2", 1.0f);
    unkD4[6] = t.fn_800FC214("elecLevel1", 1.0f);
    unkD4[7] = t.fn_800FC214("elecLevel2", 1.0f);
}

int Class_80093A94::fn_80094580(const char* a, const char* b)
{
    // NON-MATCHING: first draft
    a = fn_80095A04(a);
    b = fn_80095A04(b);
    int n = strlen(a);
    if (isalpha(a[n - 1])) {
        n--;
    }
    return strncmp(a, b, n) == 0;
}

int Class_80093A94::fn_8009472C(const char* level)
{
    // NON-MATCHING: first draft
    level = fn_80095A04(level);
    if (strlen(level) > strlen("levels/") && !strncmp(level, "levels/", strlen("levels/"))) {
        for (int r = 0; r < 4; r++) {
            if (!strncmp(level + strlen("levels/"), lbl_8026D7B8[r], strlen(lbl_8026D7B8[r]))) {
                return r;
            }
        }
    }
    return -1;
}

int Class_80093A94::fn_80094894(const char* level)
{
    // NON-MATCHING: first draft
    level = fn_80095A04(level);
    const char* u = strchr(level, '_');
    if (!u) {
        return -1;
    }
    if (!strcasecmp(u + 1, "boss")) {
        return lbl_802D0EE0[fn_8009472C(level)] - 1;
    }
    if ((unsigned int)(u[1] - '1') < 5) {
        return u[1] - '1';
    }
    return -1;
}

int Class_80093A94::fn_800949D4(const char* a, const char* b)
{
    // NON-MATCHING: first draft
    a = fn_80095A04(a);
    b = fn_80095A04(b);
    if (fn_8009472C(a) == fn_8009472C(b) && fn_8009472C(a) != -1) {
        return 1;
    }
    return 0;
}

void Class_80093A94::fn_80094B7C(const char* level)
{
    // NON-MATCHING: first draft
    if (level) {
        fn_80191BC0(unk1D64, level, 0x50);
    } else {
        unk1D64[0] = 0;
    }
    m_whichRealm = fn_8009472C(level);
    unk54 = fn_80094894(level);
    if (unk54 < 5) {
        unk0[m_whichRealm][unk54] = 1;
    }
    unk7C = 0;
    unk58 = 0;
    unk70 = 0;
    unk5C = 0;
    unk60 = 0;
    unk64 = 0;
    unk74 = 0;
    unk78 = 0;
    unk68 = 0;
    for (int i = 0; i < 75 && strlen(unk144[i].unk0); i++) {
        Struct_800961F4& e = unk144[i];
        if (!strcmp(e.unk0, level)) {
            unk58 = e.unk54;
            unk70 = e.unk50;
            unk68 += e.unk5C;
            unk7C += e.unk58;
        } else {
            unk60 += e.unk54;
            unk78 += e.unk50;
            if (fn_80094580(unk1D64, e.unk0)) {
                unk5C += e.unk54;
                unk74 += e.unk50;
                unk68 += e.unk5C;
                unk7C += e.unk58;
            }
            if (fn_800949D4(unk1D64, e.unk0)) {
                unk64 += e.unk54;
            }
        }
    }
}

void Class_80093A94::fn_80094D4C(const Struct_800C6E18* s)
{
    // NON-MATCHING: first draft
    for (int i = 0; i < 75 && strlen(s->unk1B4[i]); i++) {
        int k = fn_80095B74(s->unk1B4[i]);
        if (k >= 0) {
            unk144[k].unk54 = s->unk10542[i];
            unk144[k].unk50 = s->unk105D8[i];
        }
    }
    unk4CF0 = s->unk48;
    ((Class_80184180*)lbl_803BFC94.unk0)->fn_801841AC(s->unk48);
    unk88 = s->unk51;
    unk8C = s->unk52;
    unk90 = s->unk53;
    unk84 = s->unk54;
    lbl_803BFDA4.fn_80105550((float)unk88);
    lbl_803BFDAC.fn_80105550((float)unk90);
    lbl_803BFDA8.fn_80105550((float)unk8C);
    for (int i = 0; i < 5; i++) {
        unk124[i] = s->unk4C[i];
    }
    for (int r = 0; r < 4; r++) {
        for (int m = 0; m < 5; m++) {
            unk0[r][m] = s->unk58[r][m];
        }
    }
    for (int i = 0; i < PD_MAX_PICKUP_TYPES; i++) {
        unk1DB4[i] = s->unkA8[i];
    }
    for (int i = 0; i < 3; i++) {
        unk138[i] = s->unk10670[i];
    }
    unk4CF4 = s->unk1067C;
    int k = fn_80095B74(unk1D64);
    if (k >= 0) {
        unk58 = unk144[k].unk54;
        unk70 = unk144[k].unk50;
    }
}

void Class_80093A94::fn_80094F98(Struct_800C6E18* s)
{
    // NON-MATCHING: first draft
    s->unk48 = unk4CF0;
    int k = fn_80095B74(unk1D64);
    if (k < 0) {
        return;
    }
    unk144[k].unk54 = unk58;
    unk144[k].unk50 = unk70;
    int saveIndex = fn_800C6D48(s, unk1D64, 1);
#line 641
    ELEM_ASSERT(saveIndex>=0);
    int i;
    for (i = 0; i < 75 && strlen(s->unk1B4[i]); i++) {
        int j = fn_80095B74(s->unk1B4[i]);
        if (j >= 0) {
            s->unk10542[i] = unk144[j].unk54;
            s->unk105D8[i] = unk144[j].unk50;
        }
    }
    for (i = 0; i < 5; i++) {
        s->unk4C[i] = unk124[i];
    }
    s->unk51 = unk88;
    s->unk52 = unk8C;
    s->unk53 = unk90;
    s->unk54 = unk84;
    s->unk1067C = unk4CF4;
    for (int r = 0; r < 4; r++) {
        for (int m = 0; m < 5; m++) {
            s->unk58[r][m] = unk0[r][m];
        }
    }
    for (i = 0; i < PD_MAX_PICKUP_TYPES; i++) {
        s->unkA8[i] = unk1DB4[i];
    }
    for (i = 0; i < 3; i++) {
        s->unk10670[i] = unk138[i];
    }
}

int Class_80093A94::fn_800951B0(int realm, int mission, int* villagers, int* maxVillagers, int* relics,
                                int* maxRelics)
{
    // NON-MATCHING: first draft (deferred here, not in the original; the fn_8006523C copy moves too)
    *maxRelics = 0;
    *relics = 0;
    *maxVillagers = 0;
    *villagers = 0;
    if (mission == lbl_802D0EE0[realm] - 1) {
        *maxRelics = -1;
        *relics = -1;
        *maxVillagers = -1;
        *villagers = -1;
        return 1;
    }
    char name[80];
    name[0] = 0;
    fn_8006523C(name, "levels/%s/%s_%d", lbl_8026D7B8[realm], lbl_8026D7B8[realm], mission + 1);
    if (fn_80094580(name, unk1D64)) {
        *villagers = unk58 + unk5C;
        *maxVillagers = unk68;
        *relics = unk70 + unk74;
        *maxRelics = unk7C;
    } else {
        for (int i = 0; i < 75 && strlen(unk144[i].unk0); i++) {
            if (fn_80094580(name, unk144[i].unk0)) {
                *villagers += unk144[i].unk54;
                *maxVillagers += unk144[i].unk5C;
                *relics += unk144[i].unk50;
                *maxRelics += unk144[i].unk58;
            }
        }
    }
    return 1;
}

int Class_80093A94::fn_80095AD0(const char* level)
{
    // NON-MATCHING: first draft
    char* s = unk144[0].unk0;
    int i = 0;
    while (strcmp(s, level)) {
        if (!strlen(s)) {
            if (level) {
                fn_80191BC0(s, level, 0x50);
            } else {
                *s = 0;
            }
            return i;
        }
        i++;
        s += sizeof(Struct_800961F4);
        if (i > 74) {
            return -1;
        }
    }
    return i;
}

int Class_80093A94::fn_80095B74(const char* level)
{
    for (int i = 0; i < 75; i++) {
        if (!strcmp(unk144[i].unk0, level)) {
            return i;
        }
    }
    return -1;
}

float Class_80093A94::fn_80095BD4()
{
    if (unk124[1]) {
        return unkD4[unk124[1] - 1];
    }
    return 1.0f;
}

float Class_80093A94::fn_80095C00()
{
    if (unk124[2]) {
        return unkD4[2 + unk124[2] - 1];
    }
    return 1.0f;
}

float Class_80093A94::fn_80095C2C()
{
    if (unk124[3]) {
        return unkD4[4 + unk124[3] - 1];
    }
    return 1.0f;
}

float Class_80093A94::fn_80095C58()
{
    if (unk124[4]) {
        return unkD4[6 + unk124[4] - 1];
    }
    return 1.0f;
}

void Class_80093A94::fn_80095C84(unsigned int index, int show)
{
    // NON-MATCHING: first draft
    const char* names[PD_MAX_PICKUP_TYPES] = {
        "first_relic", "first_honor_spark", "first_honor_coin", "first_health_squid",
        "first_health_sushi", "first_armor", "first_stars", "first_arrows", "first_key",
        "attack_scroll1", "attack_scroll2", "attack_scroll3", "attack_scroll4", "attack_scroll5",
        "attack_scroll6", "attack_scroll7", "attack_scroll8", "attack_scroll9", "attack_scroll10",
        "attack_scroll11", "attack_scroll12", "first_checkpoint", "first_map_tablet",
    };
#line 780
    ELEM_ASSERT(index>=0&&index<PD_MAX_PICKUP_TYPES);
    if (!unk1DB4[index]) {
        if (show) {
            fn_800D622C()->fn_v01(names[index]);
        }
        unk1DB4[index] = 1;
    }
}

void Class_80093A94::fn_80095DB8()
{
    fn_80095DE4();
    for (int i = 0; i < 75; i++) {
    }
}

void Class_80093A94::fn_80095DE4()
{
    for (int i = 0; i < 75; i++) {
        Struct_800961F4& e = unk144[i];
        sprintf(unk1E10[i], "%36.36s%4d%4d%4d%4d", e.unk0, e.unk50, e.unk54, e.unk58, e.unk5C);
    }
}

const char* Class_80093A94::fn_80095E50(int i)
{
    if (i >= 0) {
        return unk1E10[i];
    }
    return "                        Mission Name  cR  cV  mR  mV";
}

int Class_80093A94::fn_80095E78()
{
    return (unk58 + unk60 + unk70 + unk78) * 100 / (unk6C + unk80);
}

int Class_80093A94::fn_80095EAC(unsigned int realm)
{
#line 833
    ELEM_ASSERT((realm>=0) && (realm<4));
    return lbl_802D0EE0[realm];
}

const char* Class_80093A94::fn_80095F28(unsigned int realm, unsigned int mission)
{
#line 839
    ELEM_ASSERT((realm>=0) && (realm<4));
    ELEM_ASSERT((mission>=0) && (mission<5));
    return lbl_802D0710[realm][mission == lbl_802D0EE0[realm] - 1 ? 0 : mission + 1].unk0;
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

int Class_80093A94::fn_800960D0(const char* level, int villagers, int relics)
{
    int i = fn_80095B74(level);
    if (i >= 0) {
        unk144[i].unk50 = relics;
        unk144[i].unk54 = villagers;
    }
    return i >= 0;
}

void Class_80093A94::fn_80096164(int movie, int seen)
{
    unk138[movie] = seen;
    for (int slot = 0; slot < 4; slot++) {
        Struct_800C6E18* s = fn_800C6E18(slot);
        s->unk10670[movie] = s->unk10670[movie] || seen;
    }
}

Struct_800961F4::Struct_800961F4()
{
    unk5C = 0;
    unk0[0] = 0;
    unk50 = 0;
    unk54 = 0;
    unk58 = 0;
}

void Struct_800961F4::fn_80096218()
{
    unk54 = 0;
    unk50 = 0;
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
Class_801053E8 lbl_803BFDA0("rescued_villagers", 0.0f);
Class_801053E8 lbl_803BFDA4("health_boost", 0.0f);
Class_801053E8 lbl_803BFDA8("power_boost", 0.0f);
Class_801053E8 lbl_803BFDAC("zen_boost", 0.0f);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE9AC = 0;
int lbl_803BE9B0 = 0;
int lbl_803BE9B4 = 0;

#include "elem/unk_static48.h"
