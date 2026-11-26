#line 2 "c:/ad/jack/src/jackmain/ui.cpp"
// The HUD (jackmain/ui.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: first draft (also, the unit's .rodata has an unreferenced "basic_string" after the
// 48 zero bytes)
#include <new>
#include "elem/unk_8008D2AC.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/resourcemanager.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/unk_801435C8.h"
#include "elem/unk_80149CAC.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"
#include "elem/unk_nodealloc.h"
#include "game/unk_800E7480.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/options.h"
#include "jackmain/unk_80087C70.h"
#include "jackmain/ui.h"

class Class_8013EA5C;
Class_80192DE8* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)
void fn_80072400();  // (jackmain/frontend.cpp)
int fn_80084E54();  // whether the disc is fine (jackmain/game.cpp)
void fn_80081D70();  // the disc error messages (jackmain/game.cpp)
void fn_8015DA50(float a, const Vec4& color, void* tex, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a textured rectangle
void fn_8015E858(float x, float y, float w, float h, float u0, float v0, float u1, float v1);
void fn_8015E3B8();  // draws the batch
void fn_80169674();
void fn_801465C0(float t);  // fades the music out
int fn_80146FA0();  // whether the music is still playing
float* fn_801692BC();  // the screen size
extern float lbl_803BE958;  // frames per second
extern void* lbl_803BF118;  // the default pool (elem/mud/ResourceFile.cpp)
extern int lbl_803BFF44;  // the player's pad

// A movie's placement (elem/mud/gamecube/unk_8014FA34.cpp)
struct Struct_8014FBB8 {
    float unk0;
    float unk4;
    float unk8;  // scale
    float unkC;
    void* unk10;  // its memory
};
int fn_8014FBB8(const Struct_8014FBB8* ctx, const char* name);  // opens a movie
float fn_8014FE60(const Struct_8014FBB8* ctx);  // its width
float fn_8014FEA8(const Struct_8014FBB8* ctx);  // its height
void fn_8014FFA4();  // stops it
bool fn_8014FFD0();  // whether it is playing
void fn_8014FFFC(const Struct_8014FBB8* ctx);  // shows its next frame

inline void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture (defined at the end)
inline void* fn_800625E8(const char* name, Class_8013EA5C* a);  // a font

// Messages that ask the player for values
struct Struct_800E0E98_Msg {
    Struct_800E0E98_Msg(int type) : unk0(type), unk4(0) {}

    int unk0;
    int unk4;
};

struct Struct_800E0E98_Msg1 : public Struct_800E0E98_Msg {
    Struct_800E0E98_Msg1(int type, int* a) : Struct_800E0E98_Msg(type), unk8(a) {}

    int* unk8;
};

struct Struct_800E0E98_Msg2 : public Struct_800E0E98_Msg {
    Struct_800E0E98_Msg2(int type, int* a, int* b) : Struct_800E0E98_Msg(type), unk8(0), unkC(a), unk10(b) {}

    int unk8;
    int* unkC;
    int* unk10;
};

// Draws a string with a font, returning where it ends
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Class_800FFE88* font, const Struct_80078F5C& at, T s)
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    while (*s) {
        const Struct_80100058& g = font->fn_80100324(*s);
        fn_80100058(g, p, up, right);
        p.unk0 = scale * g.unk18 + p.unk0;
        s++;
    }
    Struct_80078F5C r;
    r.unk0 = p.unk0;
    r.unk4 = p.unk4;
    return r;
}

// How visible a counter is, t frames after it changed: it fades in, stays, then fades out
static inline float fn_800E0E98_inline(int t);

int fn_800E698C(int armorType)
{
    switch (armorType) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 0;
    case 3:
        return 3;
    default:
#line 119
        ELEM_ASSERT(!"Fell through armor type");
        return -1;
    }
}

Class_800E0E98* lbl_803BEE8C = 0;
float lbl_803BEE90 = 300.0f;  // how long a counter stays
float lbl_803BEE94 = 5.0f;  // how long it fades in
float lbl_803BEE98 = 30.0f;  // how long it fades out
int lbl_803BEE9C = 1;  // the counters fade
int lbl_803BEEA0 = 1;  // the counters slide
float lbl_803BEEA4 = 0.25714f;  // the health bar's start
float lbl_803BEEA8 = 0.00292f;  // its length per point
float lbl_803BEEAC = 0.32143f;  // the honor bar's
float lbl_803BEEB0 = 0.0002493f;

Class_800E0E98::Class_800E0E98() : Class_80191558(fn_80084FBC(), 3)
{
    // NON-MATCHING: first draft
    unk12C = 0;
    unk20 = 0;
    unk2CC = 0;
    unk2D0 = 0;
    unk2D4 = 0;
    unk2D8 = 0;
    unk2DC = 0;
    unk370 = 1;
    unk2C8 = 1;
    Class_800FBE84 t("uiSettings");
    unk18 = t.fn_800FC214("iconVelocity", 6.0f);
    unk1C = t.fn_800FBE84_inline("iconSize", 64);
    unk2C4 = t.fn_800FC214("healthDangerLevel", 0.0f);
    t.fn_800FC0D4("uiSettings.hud");
    unk20 = new Class_80088214(t);
    t.fn_800FBD6C("bar");
    Vec4 c(1.0f, 1.0f, 0.0f, 1.0f);
    unk1DC[2].unk10 = 1.0f;
    unk1DC[0].unk0 = c;
    unk1DC[0].unk10 = 1.0f;
    unk1DC[1].unk0 = c;
    unk1DC[1].unk10 = 1.0f;
    unk1DC[2].unk0 = c;
    fn_800E1240();
    unk368 = 0;
    unk374 = 0;
    unk378 = 0;
    unk2E0.unk0 = 0;
    unk2E0.unk8 = 0;
    unk2E0.unk4 = 0;
    unk364 = 0;
    unk2EC.unk0 = 50;
    unk2EC.unk8 = 0;
    unk2EC.unk4 = 50;
    unk2F8.unk0 = 0;
    unk2F8.unk8 = 0;
    unk2F8.unk4 = 0;
    unk304.unk0 = 50;
    unk304.unk4 = 50;
    unk304.unk8 = 0;
    unk310.unk0 = 0;
    unk310.unk8 = 0;
    unk310.unk4 = 0;
    Struct_800E0E98_Count& ref = unk31C;
    ref.unk0 = 30;
    ref.unk8 = 0;
    ref.unk4 = 30;
    int relics = g_pMissionTracker ? g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84 : 0;
    Struct_800E0E98_Count& r = unk328;
    r.unk4 = relics;
    r.unk0 = relics;
    r.unk8 = 0;
    unk340.unk0 = 0;
    unk340.unk8 = 0;
    unk340.unk4 = 0;
    fn_800E56F8();
    unk1D0[1].unk0 = 0.0f;
    unk1D0[0].unk0 = 0.0f;
    fn_80191BC0(unk130[0].unk0, "", 0x50);
    fn_80191BC0(unk130[1].unk0, "", 0x50);
    fn_80072400();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

void Class_800E0E98::fn_800E1240()
{
    // NON-MATCHING: first draft
    unk218 = -330.0f;
    unk21C = 110.0f;
    unk220 = 512.0f;
    unk224 = 128.0f;
    unk228 = -330.0f + 117.0f;
    unk22C = 157.0f;
    unk230 = 256.0f;
    unk234 = 64.0f;
    unk238 = 216.0f;
    unk23C = 150.0f - 90.0f;
    unk240 = 216.0f;
    unk244 = 150.0f - (90.0f + 90.0f);
    unk248 = 216.0f;
    unk24C = 150.0f;
    unk250 = 216.0f - 120.0f;
    unk254 = 150.0f;
    unk258 = 120.0f;
    unk25C = 0.0f;
    unk260 = 120.0f;
    unk264 = 0.0f;
    unk268 = 0.0f;
    unk26C = 80.0f;
    unk270 = 0.0f;
    unk274 = 80.0f;
    unk278 = 35.0f;
    unk27C = 8.0f;
    unk280 = -290.0f;
    unk284 = 50.0f;
    unk288 = -290.0f;
    unk28C = -10.0f;
    unk290 = 64.0f;
    unk294 = 64.0f;
    unk298 = -120.0f;
    unk29C = 0.0f;
    unk2A0.unk0 = 0.0f;
    unk2A0.unk4 = -200.0f;
    unk2A8.unk0 = -100.0f;
    unk2A8.unk4 = -200.0f;
    unk2B0.unk0 = 100.0f;
    unk2B0.unk4 = -200.0f;
    unk2B8 = 0.55f;
    unk2BC = 1.0f;
    unk2C0 = 1.0f;
    unk220 *= unk2B8;
    unk224 *= unk2B8;
    unk230 *= unk2B8;
    unk234 *= unk2B8;
    Class_800FBE84 t("uiSettings");
    unk3B8 = t.fn_800FC214("rescueX", 75.0f);
    unk3BC = t.fn_800FC214("rescueY", 78.0f);
    unk3C0 = t.fn_800FC214("relicX", 75.0f);
    unk3C4 = t.fn_800FC214("relicY", 24.0f);
    unk2D4 = 0;
    Struct_8014BD20 s = fn_8014BD20();
    float h = (s.unk4 - s.unk0 * 0.5405405f) * 0.5f + 1.0f;
    if (unk2D8) {
        unk2D8->unk8 = -s.unk0 * 0.5f;
        unk2D8->unkC = s.unk4 * 0.5f;
    }
    if (unk2DC) {
        unk2DC->unk8 = -s.unk0 * 0.5f;
        unk2DC->unkC = -s.unk4 * 0.5f - h;
    }
}

void Class_800E0E98::fn_800E168C()
{
    // NON-MATCHING: first draft
    int now = fn_80192DE8()->unk0;
    if (lbl_803C020C && lbl_803C020C->playerCritter) {
        Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
        unk20->unk74 = p->unk22C;
        unk20->unk80 = p->unk230;
        int stars, maxStars;
        {
            Struct_800E0E98_Msg2 m(0x11, &stars, &maxStars);
            p->fn_8014A464(&m);
        }
        unk2E0.unk4 = unk2E0.unk0;
        unk2E0.unk0 = stars;
        if (stars != unk2E0.unk4) {
            unk2E0.unk8 = (int)((float)now - lbl_803BEE94);
        }
        unk2EC.unk4 = unk2EC.unk0;
        unk2EC.unk0 = maxStars;
        if (maxStars != unk2EC.unk4) {
            unk2EC.unk8 = (int)((float)now - lbl_803BEE94);
        }
        int arrows, maxArrows;
        {
            Struct_800E0E98_Msg2 m(0x13, &arrows, &maxArrows);
            p->fn_8014A464(&m);
        }
        unk2F8.unk4 = unk2F8.unk0;
        unk2F8.unk0 = arrows;
        if (arrows != unk2F8.unk4) {
            unk2F8.unk8 = (int)((float)now - lbl_803BEE94);
        }
        unk304.unk4 = unk304.unk0;
        unk304.unk0 = maxArrows;
        if (maxArrows != unk304.unk4) {
            unk304.unk8 = (int)((float)now - lbl_803BEE94);
        }
        {
            Struct_800E0E98_Msg1 m(0x15, &unk34C);
            p->fn_8014A464(&m);
        }
        unk310.unk4 = unk310.unk0;
        unk310.unk0 = g_pMissionTracker->unk58 + g_pMissionTracker->unk64;
        if (unk310.unk0 != unk310.unk4) {
            unk310.unk8 = (int)((float)now - lbl_803BEE94);
        }
        unk328.unk4 = unk328.unk0;
        unk328.unk0 = g_pMissionTracker->unk78 + g_pMissionTracker->unk70 - g_pMissionTracker->unk84;
        if (unk328.unk0 != unk328.unk4) {
            unk328.unk8 = (int)((float)now - lbl_803BEE94);
        }
        Class_80088784* armor = lbl_803BEB98;
        if (armor) {
            unk350 = armor->unk4;
            if (unk350 == -1) {
                unk354 = 0;
                unk358 = 0;
            } else {
                unk354 = armor->unk8;
                unk358 = armor->fn_800899CC();
            }
        } else {
            unk354 = 0;
        }
        unk374 = g_pMissionTracker->unk88;
        unk378 = g_pMissionTracker->unk90;
        unk360 = g_pMissionTracker->unkB4[g_pMissionTracker->unk90];
        unk35C = g_pMissionTracker->unk94[g_pMissionTracker->unk88];
        int sword;
        {
            Struct_800E0E98_Msg1 m(0x22, &sword);
            p->fn_8014A464(&m);
        }
        unk340.unk4 = unk340.unk0;
        unk340.unk0 = sword;
        if (sword != unk340.unk4) {
            unk340.unk8 = (int)((float)now - lbl_803BEE94);
        }
    }
}

void Class_800E0E98::fn_800E1B30()
{
    // NON-MATCHING: first draft
    fn_800E56F8();
    fn_800E1240();
    unkA4 = fn_800625BC("interface/hud_2/villager_icon.tif", 0);
    unkA8 = fn_800625BC("interface/hud_2/gnome_icon.tif", 0);
    unkAC = fn_800625BC("interface/hud_2/kid_icon.tif", 0);
    const char* bars[4] = {
        "dynamichud/village_armor/armor_bar_1.tif",
        "dynamichud/grove_armor/armor_bar_2.tif",
        "dynamichud/cave_armor/armor_bar_3.tif",
        "dynamichud/city_armor/armor_bar_4.tif",
    };
    const char* glows[12] = {
        "dynamichud/common/armor_glow_01.tif", "dynamichud/common/armor_glow_02.tif",
        "dynamichud/common/armor_glow_03.tif", "dynamichud/common/armor_glow_04.tif",
        "dynamichud/common/armor_glow_05.tif", "dynamichud/common/armor_glow_06.tif",
        "dynamichud/common/armor_glow_07.tif", "dynamichud/common/armor_glow_08.tif",
        "dynamichud/common/armor_glow_09.tif", "dynamichud/common/armor_glow_10.tif",
        "dynamichud/common/armor_glow_11.tif", "dynamichud/common/armor_glow_12.tif",
    };
    int i;
    for (i = 0; i < 4; i++) {
        unk24[i] = fn_800625BC(bars[i], 0);
    }
    for (i = 0; i < 12; i++) {
        unk34[i] = fn_800625BC(glows[i], 0);
    }
    const char* healthFaces[4] = {
        "dynamichud/health1/hud_face_health_1.tif",
        "dynamichud/health2/hud_face_health_2.tif",
        "dynamichud/health3/hud_face_health_3.tif",
        "dynamichud/health4/hud_face_health_4.tif",
    };
    const char* healthBacks[4] = {
        "dynamichud/health1/hud_back_health_1.tif",
        "dynamichud/health2/hud_back_health_2.tif",
        "dynamichud/health3/hud_back_health_3.tif",
        "dynamichud/health4/hud_back_health_4.tif",
    };
    for (i = 0; i < 4; i++) {
        unk64[i] = fn_800625BC(healthFaces[i], 0);
        unk74[i] = fn_800625BC(healthBacks[i], 0);
    }
    const char* honorFaces[4] = {
        "dynamichud/zen1/hud_face_honor_1.tif",
        "dynamichud/zen2/hud_face_honor_2.tif",
        "dynamichud/zen3/hud_face_honor_3.tif",
        "dynamichud/zen4/hud_face_honor_4.tif",
    };
    const char* honorBacks[4] = {
        "dynamichud/zen1/hud_back_honor_1.tif",
        "dynamichud/zen2/hud_back_honor_2.tif",
        "dynamichud/zen3/hud_back_honor_3.tif",
        "dynamichud/zen4/hud_back_honor_4.tif",
    };
    for (i = 0; i < 4; i++) {
        unk84[i] = fn_800625BC(honorFaces[i], 0);
        unk94[i] = fn_800625BC(honorBacks[i], 0);
    }
    unkB0 = fn_800625BC("interface/hud_2/star_icon.tif", 0);
    unkB4 = fn_800625BC("interface/hud_2/arrow_icon.tif", 0);
    unkB8 = fn_800625BC("interface/hud_2/relic_icon.tif", 0);
    unkBC = fn_800625BC("interface/hud_2/key_icon.tif", 0);
    unkC8 = fn_800625BC("dynamichud/common/hud_health_bar_long.tif", 0);
    unkCC = fn_800625BC("dynamichud/common/hud_health_bar_back_long.tif", 0);
    unkD0 = fn_800625BC("dynamichud/common/hud_honor_bar_long.tif", 0);
    unkD4 = fn_800625BC("dynamichud/common/hud_honor_bar_back_long.tif", 0);
    unkD8 = fn_800625BC("dynamichud/common/hud_honor_icon_glow.tif", 0);
    unkDC = fn_800625BC("dynamichud/common/hud_jack_icon_glow_yellow.tif", 0);
    unkE0[0] = fn_800625BC("interface/hud_2/hud_sword_default.tif", 0);
    unkE0[1] = fn_800625BC("interface/hud_2/hud_sword_fire.tif", 0);
    unkE0[2] = fn_800625BC("interface/hud_2/hud_sword_crystal.tif", 0);
    unkE0[3] = fn_800625BC("interface/hud_2/hud_sword_ice.tif", 0);
    unkE0[4] = fn_800625BC("interface/hud_2/hud_sword_lightning.tif", 0);
    mStarFont = (Class_800FFE88*)fn_800625E8("font/quagmiremedium32", 0);
#line 462
    ELEM_ASSERT(mStarFont);
    unk20->unk6C = 0.0f;
    if (lbl_803C020C) {
        Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
        if (p && p->unk134) {
            unk20->unk70 = p->unk134->unk198;
        }
    }
    unk20->unk78 = 0.0f;
    if (lbl_803C020C) {
        Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
        if (p && p->unk134) {
            unk20->unk7C = p->unk134->unk1BC;
        }
    }
    int relics = g_pMissionTracker ? g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84 : 0;
    Struct_800E0E98_Count& r = unk328;
    r.unk0 = relics;
    r.unk8 = 0;
    r.unk4 = relics;
    int villagers = g_pMissionTracker ? g_pMissionTracker->unk58 + g_pMissionTracker->unk64 : 0;
    unk310.unk0 = villagers;
    unk310.unk4 = villagers;
    Struct_800E0E98_Count& ref = unk2E0;
    ref.unk8 = 0;
    ref.unk4 = 0;
    unk2F8.unk0 = 0;
    unk2F8.unk8 = 0;
    unk2F8.unk4 = 0;
    unk310.unk8 = 0;
    ref.unk0 = 0;
    fn_800E168C();
}

// The deferred members defined before the draws
Class_800E0E98::~Class_800E0E98()
{
    if (unk20) {
        delete unk20;
        unk20 = 0;
    }
    delete unk2D8;
    delete unk2DC;
    unk2DC = 0;
    unk2D8 = 0;
}

void Class_800E0E98::fn_800E6B1C(int a, const char* name)
{
    // NON-MATCHING: first draft
    Struct_800E7D00_Icon* p = (Struct_800E7D00_Icon*)operator new(sizeof(Struct_800E7D00_Icon));
    float size = unk1C;
    new (p) Class_800E7D00(0.0f, 0.0f, size, size, name, 0x12);
    p->unk2C = size;
    p->unk30 = 0;
    p->unk34 = 0.0f;
    p->unk28 = size;
    ((Class_800E7D00*)p)->fn_800E7E3C(unk1C / 2, unk1C / 2);
    fn_800E6C10(a);
}

void Class_800E0E98::fn_800E6C10(int a)
{
}

void Class_800E0E98::fn_800E6C14()
{
}

void Class_800E0E98::fn_800E6C18()
{
    unk2CC = 1;
}

inline void fn_800E6C24(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x14, fmt, ap);
    va_end(ap);
    buf[0x13] = 0;
}

void Class_800E0E98::fn_800E2088()
{
    // NON-MATCHING: first draft
    fn_801002D4(mStarFont, &unk1DC[0].unk0);
    Struct_80078F5C at;
    at.unk0 = unk3B8;
    at.unk4 = unk3BC;
    Class_8008D2AC<20> buf;
    int max = g_pMissionTracker->unk68;
    int n = g_pMissionTracker->unk5C + g_pMissionTracker->unk58;
    if (max) {
        int pct = (int)floorf((float)n / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            n = max;
        }
        fn_800E6C24(buf.unk0, "%2d / %2d (%d%%)", n, max, pct);
        fn_800E2980(unk1DC[0].unk0, at, buf.unk0);
        fn_8015E3B8();
    }
    Struct_80078F5C at2;
    at2.unk0 = unk3C0;
    at2.unk4 = unk3C4;
    Class_8008D2AC<20> buf2;
    max = g_pMissionTracker->unk7C;
    n = g_pMissionTracker->unk74 + g_pMissionTracker->unk70;
    if (max) {
        unsigned int pct = (int)floorf((float)n / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            n = max;
        }
        fn_800E6C24(buf2.unk0, "%2d / %2d (%d%%)", n, max, pct);
        fn_800E2980(unk1DC[0].unk0, at2, buf2.unk0);
        fn_8015E3B8();
    }
}

inline void fn_800E6CD8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0xC, fmt, ap);
    va_end(ap);
    buf[0xB] = 0;
}

void Class_800E0E98::fn_800E2304(void* tex, const float* at, const Vec4& color, int n, int max, float alpha)
{
    // NON-MATCHING: first draft
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, alpha), tex, 0xC0000, 0);
    fn_8015E284(at[0], at[1], 64.0f, 64.0f);
    char buf[0xC];
    buf[0] = 0;
    if (max) {
        fn_800E6CD8(buf, "%d / %d", n, max);
    } else {
        fn_800E6CD8(buf, "%d", n);
    }
    {
        Vec4 c(0.0f, 0.0f, 0.0f, alpha);
        fn_801002D4(mStarFont, &c);
    }
    Class_800FFE88* font = mStarFont;
    Struct_80078F5C p;
    p.unk0 = at[0] + unk278;
    p.unk4 = at[1] + unk27C;
    float w = font->fn_801003C8(buf);
    Struct_80078F5C q;
    q.unk0 = p.unk0 + (2.0f - w);
    q.unk4 = p.unk4 + -2.0f;
    fn_80078F5C(1.0f, font, q, (const char*)buf);
    fn_8015E3B8();
    {
        Vec4 c(color.unk0, color.unk4, color.unk8, alpha);
        fn_801002D4(mStarFont, &c);
    }
    font = mStarFont;
    p.unk0 = at[0] + unk278;
    p.unk4 = at[1] + unk27C;
    w = font->fn_801003C8(buf);
    q.unk0 = (-w) + p.unk0;
    q.unk4 = p.unk4 + 0.0f;
    fn_80078F5C(1.0f, font, q, (const char*)buf);
    fn_8015E3B8();
}

void Class_800E0E98::fn_800E2544()
{
    // NON-MATCHING: first draft
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk100, 0xC0000, 0);
    fn_8015E284(-320.0f, -240.0f, 640.0f, 480.0f);
    int has[4];
    memset(has, 0, sizeof(has));
    int i;
    for (i = 0; i < 4; i++) {
        for (unsigned int j = 0; j < 5; j++) {
            if ((*(g_pMissionTracker->unk0 + i))[j]) {
                (*(has + i)) = 1;
                break;
            }
        }
    }
    float rects[4][4] = {
        {-301.0f, 99.0f, 136.0f, 102.0f},
        {-148.0f, 98.0f, 136.0f, 102.0f},
        {4.0f, 97.0f, 136.0f, 102.0f},
        {155.0f, 96.0f, 136.0f, 102.0f},
    };
    for (i = 0; i < 4; i++) {
        if (has[i]) {
            fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk104[i], 0xC0000, 0);
            fn_8015E284(rects[i][0], rects[i][1], rects[i][2], rects[i][3]);
        }
    }
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk11C, 0xC0000, 0);
    fn_8015E284(125.0f, -190.0f, 128.0f, 64.0f);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk118, 0xC0000, 0);
    if (unk3B0) {
        fn_8015E284(-75.0f, 0.0f, 120.0f, 70.0f);
    }
    if (unk3B0 != g_pMissionTracker->fn_80095EAC(unk3AC) - 1) {
        fn_8015E858(-75.0f, -217.0f, 120.0f, 70.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    }
    int k = (int)floorf(unk3B4);
    float f = unk3B4 - k;
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk114, 0xC0000, 0);
    float g = 1.0f - f;
    fn_8015E284(rects[k + 1][0] * f + (*(rects + k))[0] * g, rects[k + 1][1] * f + rects[k][1] * g,
                rects[k + 1][2] * f + g * rects[k][2], rects[k + 1][3] * f + rects[k][3] * g);
    int villagers, maxVillagers, relics, maxRelics;
    g_pMissionTracker->fn_800951B0(unk3AC, unk3B0, &villagers, &maxVillagers, &relics, &maxRelics);
    fn_800E2AD0(g_pMissionTracker->fn_80095F28(unk3AC, unk3B0), villagers, maxVillagers, relics, maxRelics,
                g_pMissionTracker->unk0[unk3AC][unk3B0]);
    fn_8015E3B8();
}

// A screen point moved by another
static inline Struct_80078F5C operator+(const Struct_80078F5C& a, const Struct_80078F5C& b)
{
    return Struct_80078F5C(a.unk0 + b.unk0, a.unk4 + b.unk4);
}

void Class_800E0E98::fn_800E2980(Vec4 color, Struct_80078F5C at, const char* s)
{
    // NON-MATCHING: first draft
    Struct_80078F5C shadow(2.0f, -2.0f);
    fn_801002D4(mStarFont, &Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    Struct_80078F5C off(-mStarFont->fn_801003C8(s) * 0.5f, 0.0f);
    fn_80078F5C(1.0f, mStarFont, at + shadow + off, s);
    fn_801002D4(mStarFont, &color);
    fn_80078F5C(1.0f, mStarFont, at + off, s);
}

void Class_800E0E98::fn_800E2AD0(const char* name, int villagers, int maxVillagers, int relics,
                                 int maxRelics, int done)
{
    // NON-MATCHING: first draft
    Vec4 c = unk1DC[0].unk0;
    if (done && villagers != -1) {
        char rescues[40];
        char relicsText[40];
        sprintf(rescues, "Rescues: %d/%d", villagers, maxVillagers);
        sprintf(relicsText, "Relics: %d/%d", relics, maxRelics);
        Struct_80078F5C at(0.0f, -50.0f);
        fn_800E2980(c, at, name);
        Struct_80078F5C at2(0.0f, -85.0f);
        fn_800E2980(c, at2, rescues);
        Struct_80078F5C at3(0.0f, -120.0f);
        fn_800E2980(c, at3, relicsText);
    } else {
        if (!done) {
            c = Vec4(0.5f, 0.5f, 0.0f, 1.0f);
        }
        Struct_80078F5C at(0.0f, -85.0f);
        fn_800E2980(c, at, name);
    }
    fn_8015E3B8();
}

static inline float fn_800E0E98_inline(int t)
{
    float f = t;
    if (f < lbl_803BEE94) {
        return f / lbl_803BEE94;
    }
    if (f - lbl_803BEE94 < lbl_803BEE90) {
        return 1.0f;
    }
    f -= lbl_803BEE94 + lbl_803BEE90;
    if (f < lbl_803BEE98) {
        return 1.0f - f / lbl_803BEE98;
    }
    return 0.0f;
}

void Class_800E0E98::fn_800E6D8C(int n)
{
    float x = unk280;
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkBC, 0xC0000, 0);
    float y = unk284;
    for (; n > 0; n--) {
        fn_8015E284(x, y, 64.0f, 64.0f);
        x += 35.0f;
    }
    fn_8015E3B8();
}

inline void fn_800E6E4C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 6, fmt, ap);
    va_end(ap);
    buf[5] = 0;
}

void Class_800E0E98::fn_800E2D44()
{
    // NON-MATCHING: first draft
    int now = fn_80192DE8()->unk0;
    fn_800E168C();
    if (lbl_803BFFB8.fn_80183234_inline()) {
        Vec4 c;
        if (!(lbl_803BE958 >= 59.0f)) {
            c.unk8 = 0.25f;
            c.unk0 = 1.0f;
            c.unk4 = 0.25f;
        } else {
            c.unk8 = 0.5f;
            c.unk0 = 0.5f;
            c.unk4 = 1.0f;
        }
        c.unkC = 1.0f;
        fn_801002D4(mStarFont, &c);
        Struct_80078F5C at;
        at.unk0 = 190.0f;
        at.unk4 = -150.0f;
        char buf[6];
        buf[0] = 0;
        fn_800E6E4C(buf, "%f FPS", lbl_803BE958);
        fn_80078F5C(1.0f, mStarFont, at, (const char*)buf);
    }
    float a = fn_800E0E98_inline(now - unk2E0.unk8);
    float b = fn_800E0E98_inline(now - unk2EC.unk8);
    if (a < b) {
        a = b;
    }
    float alpha = a;
    if (!lbl_803BEE9C) {
        alpha = 1.0f;
    }
    float off[2];
    if (!(!lbl_803BEEA0)) {
        off[1] = unk25C * (float)(1.0 - a);
        off[0] = unk258 * (float)(1.0 - a);
    } else {
        off[0] = 0.0f;
        off[1] = 0.0f;
    }
    float at[2];
    at[1] = unk23C + off[1];
    at[0] = unk238 + off[0];
    fn_800E2304(unkB0, at, unk1DC[0].unk0, unk2E0.unk0, unk2EC.unk0, alpha);
    a = fn_800E0E98_inline(now - unk2F8.unk8);
    b = fn_800E0E98_inline(now - unk304.unk8);
    if (a < b) {
        a = b;
    }
    alpha = a;
    if (!lbl_803BEE9C) {
        alpha = 1.0f;
    }
    if (!(!lbl_803BEEA0)) {
        off[1] = unk264 * (1.0 - a);
        off[0] = unk260 * (float)(1.0 - a);
    } else {
        off[0] = 0.0f;
        off[1] = 0.0f;
    }
    at[1] = unk244 + off[1];
    at[0] = unk240 + off[0];
    fn_800E2304(unkB4, at, unk1DC[0].unk0, unk2F8.unk0, unk304.unk0, alpha);
    a = fn_800E0E98_inline(now - unk328.unk8);
    alpha = a;
    if (!lbl_803BEE9C) {
        alpha = 1.0f;
    }
    if (lbl_803BEEA0) {
        off[1] = unk26C * (float)(1.0 - a);
        off[0] = unk268 * (float)(1.0 - a);
    } else {
        off[0] = 0.0f;
        off[1] = 0.0f;
    }
    at[1] = unk24C + off[1];
    at[0] = unk248 + off[0];
    fn_800E2304(unkB8, at, unk1DC[1].unk0, unk328.unk0, 0, alpha);
    void* villager;
    switch (unk364) {
    case 0:
        villager = unkA4;
        break;
    case 1:
        villager = unkA8;
        break;
    case 2:
        villager = unkAC;
        break;
    }
    a = fn_800E0E98_inline(now - unk310.unk8);
    b = fn_800E0E98_inline(now - unk31C.unk8);
    if (a < b) {
        a = b;
    }
    alpha = a;
    if (!lbl_803BEE9C) {
        alpha = 1.0f;
    }
    if (lbl_803BEEA0) {
        off[1] = unk274 * (float)(1.0 - a);
        off[0] = unk270 * (float)(1.0 - a);
    } else {
        off[0] = 0.0f;
        off[1] = 0.0f;
    }
    at[1] = unk254 + off[1];
    at[0] = unk250 + off[0];
    fn_800E2304(villager, at, unk1DC[2].unk0, unk310.unk0, 0, alpha);
    fn_800E6D8C(unk34C);
    Struct_80078F5C pos;
    pos.unk0 = unk218;
    pos.unk4 = unk21C;
    Struct_80078F5C size;
    size.unk0 = unk220;
    size.unk4 = unk224;
    fn_800E3ACC(unk20->unk74, unk20->unk70, lbl_803BEEA4, lbl_803BEEA8, unk64[unk374], unk74[unk374], unkC8,
                pos, size);
    fn_800E3ACC(unk20->unk80, unk20->unk7C, lbl_803BEEAC, lbl_803BEEB0, unk84[unk378], unk94[unk378], unkD0,
                pos, size);
    if (unk20->unk74 / (unk20->unk70 * unk35C) < unk2C4) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkDC, 0xC0000, 0);
        fn_8015E284(unk218, unk21C, unk220, unk224);
    }
    if (unk20->unk7C * unk360 == unk20->unk80) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkD8, 0xC0000, 0);
        fn_8015E284(unk218, unk21C, unk220, unk224);
    }
    if (unk350 != -1) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk24[fn_800E698C(unk350)], 0xC0000, 0);
        fn_8015E284(unk228, unk22C, unk230, unk234);
        if (unk358 > 0) {
            fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk34[unk358 - 1], 0xC0000, 0);
            fn_8015E284(unk228, unk22C, unk230, unk234);
        }
    }
    a = fn_800E0E98_inline(now - unk340.unk8);
    alpha = a;
    if (!lbl_803BEE9C) {
        alpha = 1.0f;
    }
    if (!lbl_803BEEA0) {
        off[1] = 0.0f;
        off[0] = 0.0f;
    } else {
        off[1] = unk29C * (float)(1.0 - a);
        off[0] = unk298 * (float)(1.0 - a);
    }
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, alpha), unkE0[unk340.unk0], 0xC0000, 0);
    fn_8015E284(unk288 + off[0], unk28C + off[1], unk290, unk294);
    fn_800E7750();
    if (unk12C) {
        if (fabs(unk1D0[1].unk0) < 0.001f) {
            fn_800E5E3C(unk1D0[0].unk0, unk130[0].unk0);
        } else if (fabs(unk1D0[0].unk0) < 0.001f) {
            fn_800E5E3C(unk1D0[1].unk0, unk130[1].unk0);
        } else {
            fn_800E5FFC(unk1D0[0].unk0, unk1D0[1].unk0, unk130[0].unk0, unk130[1].unk0);
        }
    }
    fn_8015E3B8();
}

void Class_800E0E98::fn_800E6F00(int type)
{
    void* tex;
    if (type != 1) {
        if (type != 2) {
        tex = unkFC;
    } else {
        tex = unkF8;
    }
    } else {
        tex = unkF4;
    }
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), tex, 0xC0000, 0);
    fn_8015E284(-320.0f, -240.0f, 640.0f, 480.0f);
    fn_8015E3B8();
}

void Class_800E0E98::fn_800E3ACC(float cur, float max, float start, float scale, void* face, void* back,
                                 void* bar, Struct_80078F5C at, Struct_80078F5C size)
{
    // NON-MATCHING: first draft
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), back, 0xC0000, 0);
    fn_8015E284(at.unk0, at.unk4, size.unk0, size.unk4);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), bar, 0xC0000, 0);
    fn_8015E284(size.unk0 * start + at.unk0, at.unk4, (int)(size.unk0 * cur * scale), size.unk4);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), face, 0xC0000, 0);
    fn_8015E284(at.unk0, at.unk4, size.unk0, size.unk4);
}

void Class_800E0E98::fn_800E3C30()
{
    // NON-MATCHING: first draft
    int now = fn_80192DE8()->unk0;
    unk2E0.unk8 = (int)((float)now - lbl_803BEE94);
    unk2EC.unk8 = (int)((float)now - lbl_803BEE94);
    unk2F8.unk8 = (int)((float)now - lbl_803BEE94);
    unk304.unk8 = (int)((float)now - lbl_803BEE94);
    unk310.unk8 = (int)((float)now - lbl_803BEE94);
    unk31C.unk8 = (int)((float)now - lbl_803BEE94);
    unk328.unk8 = (int)((float)now - lbl_803BEE94);
    unk340.unk8 = (int)((float)now - lbl_803BEE94);
}

// Shows a counter again: from now if it had faded out, else from the end of its fade in
static inline void fn_800E3CC0_inline(int& start)
{
    int now = fn_80192DE8()->unk0;
    if (fn_800E0E98_inline(now - start) < 0.01f) {
        start = now;
    } else {
        start = (int)((float)now - lbl_803BEE94);
    }
}

void Class_800E0E98::fn_800E3CC0()
{
    // NON-MATCHING: first draft
    fn_800E3CC0_inline(unk2E0.unk8);
    fn_800E3CC0_inline(unk2EC.unk8);
    fn_800E3CC0_inline(unk2F8.unk8);
    fn_800E3CC0_inline(unk304.unk8);
    fn_800E3CC0_inline(unk310.unk8);
    fn_800E3CC0_inline(unk31C.unk8);
    fn_800E3CC0_inline(unk328.unk8);
    fn_800E3CC0_inline(unk340.unk8);
}

// Fades a counter out: at once if it is not fully shown, else from the end of its stay
static inline void fn_800E4488_inline(int& start)
{
    int now = fn_80192DE8()->unk0;
    if (fn_800E0E98_inline(now - start) > 0.99f) {
        start = (int)((float)now - (lbl_803BEE94 + lbl_803BEE90));
    } else {
        start = (int)((float)now - (lbl_803BEE94 + lbl_803BEE98 + lbl_803BEE90));
    }
}

void Class_800E0E98::fn_800E4488()
{
    // NON-MATCHING: first draft
    fn_800E4488_inline(unk2E0.unk8);
    fn_800E4488_inline(unk2EC.unk8);
    fn_800E4488_inline(unk2F8.unk8);
    fn_800E4488_inline(unk304.unk8);
    fn_800E4488_inline(unk310.unk8);
    fn_800E4488_inline(unk31C.unk8);
    fn_800E4488_inline(unk328.unk8);
    fn_800E4488_inline(unk340.unk8);
}

// The part of the screen outside a safe area
static inline void fn_800E4F10_inline(float k, const Vec4& color)
{
    const Struct_8014BD20 s = fn_8014BD20();
    float h = s.unk4 * 0.5;
    float ih = h * k;
    float w = s.unk0 * 0.5;
    float iw = w * k;
    fn_8015DA50(0.0f, color, 0, 0xC0000, 0);
    fn_8015E284(-w, -h, w + w, h - ih);
    fn_8015E284(-w, ih, w + w, h - ih);
    fn_8015E284(-w, -ih, w - iw, ih + ih);
    fn_8015E284(iw, -ih, w - iw, ih + ih);
}

void fn_800E4F10()
{
    // NON-MATCHING: first draft
    if (lbl_803BFFC0.fn_80183234_inline()) {
        fn_800E4F10_inline(0.8, Vec4(1.0f, 0.0f, 0.0f, 0.5f));
    }
    if (lbl_803BFFBC.fn_80183234_inline()) {
        fn_800E4F10_inline(0.9f, Vec4(1.0f, 1.0f, 1.0f, 0.5f));
    }
    if (lbl_803BFFC4.fn_80183234_inline()) {
        fn_800E4F10_inline(0.85f, Vec4(0.0f, 0.0f, 0.0f, 0.5f));
    }
    fn_8015E3B8();
}

// Whether a button went down this frame
static inline int fn_800E5238_inline(Class_80199134* pad, int i)
{
    if (pad->fn_80199134_inline3(i) && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

void fn_800E5238(const char* name)
{
    // NON-MATCHING: first draft
    float sound = lbl_802D0F00.unk0;
    float music = lbl_802D0F00.unk4;
    fn_80096E84(0.0f, &lbl_802D0F00);
    fn_80096E18(0.0f, &lbl_802D0F00);
    fn_801436D0();
    fn_801465C0(0.0f);
    while (fn_80146FA0()) {
        Class_80192DE8* s = fn_80192DE8();
        s->fn_80191084(s->unk0 + 1, 1.0f);
    }
    Struct_8014FBB8 ctx;
    ctx.unk0 = 0.0f;
    ctx.unk10 = lbl_803BF118;
    ctx.unk4 = 0.0f;
    ctx.unk8 = 1.0f;
    ctx.unkC = 1.0f;
    fn_8014FBB8(&ctx, name);
    float* screen = fn_801692BC();
    float sw = screen[0];
    float sh = screen[1];
    if (sh == 0.0f) {
        return;
    }
    float aspect = sw / sh;
    float w = fn_8014FE60(&ctx);
    float h = fn_8014FEA8(&ctx);
    if (h < 1.0f) {
        return;
    }
    float scale;
    float x;
    float y;
    if (w / h > aspect) {
        if (w < 1.0f) {
            return;
        }
        scale = sw / w;
        x = 0.0f;
        y = (sh - h * scale) * 0.5f;
    } else {
        if (h < 1.0f) {
            return;
        }
        scale = sh / h;
        y = 0.0f;
        x = (sw - w * scale) * 0.5f;
    }
    ctx.unk0 = x;
    ctx.unk4 = y;
    ctx.unk8 = scale;
    ctx.unkC = scale;
    while (fn_8014FFD0()) {
        if (!fn_80084E54()) {
            fn_80081D70();
            continue;
        }
        Class_80192DE8* s = fn_80192DE8();
        s->fn_80191084(s->unk0 + 1, 1.0f);
        fn_8014FFFC(&ctx);
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        if (fn_800E5238_inline(pad, 8) || fn_800E5238_inline(pad, 7) || fn_800E5238_inline(pad, 0)) {
            fn_8014FFA4();
            break;
        }
    }
    fn_80096E84(music, &lbl_802D0F00);
    fn_80096E18(sound, &lbl_802D0F00);
}

void Class_800E0E98::fn_800E553C(const char* msg)
{
    // NON-MATCHING: first draft
    float lineHeight = 48.0f;
    if (mStarFont) {
        fn_801002D4(mStarFont, &unk1DC[0].unk0);
    } else {
        fn_801002D4((Class_800FFE88*)fn_800625E8("font/quagmiremedium32", 0), &Vec4(1.0f, 0.0f, 0.0f, 1.0f));
    }
    int lines = 0;
    const char* p;
    for (p = msg; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    float y = (float)lines * lineHeight * 0.5f;
    if (msg) {
        do {
            const char* e = msg + 1;
            while (*e && *e != '\n') {
                e++;
            }
            char line[0x70];
            strncpy(line, msg, e - msg);
            line[e - msg] = 0;
            float w = mStarFont->fn_801003C8(line);
            Struct_80078F5C at;
            at.unk0 = -w * 0.5f;
            at.unk4 = y;
            fn_80078F5C(1.0f, mStarFont, at, line);
            y -= lineHeight;
            if (!*e) {
                break;
            }
            msg = e + 1;
        } while (msg);
    }
    fn_8015E3B8();
}

void Class_800E0E98::fn_800E56F8()
{
    // NON-MATCHING: first draft
    Struct_8014BD20 s = fn_8014BD20();
    float h = (s.unk4 - s.unk0 * 0.5405405f) * 0.5f + 1.0f;
    if (!unk2D8) {
        unk2D8 = new Class_800E7D00(-s.unk0 * 0.5f, s.unk4 * 0.5f, s.unk0, h, "interface/hud/letterbox_upper.tif", 0);
    }
    if (!unk2DC) {
        unk2DC = new Class_800E7D00(-s.unk0 * 0.5f, -s.unk4 * 0.5f - h, s.unk0, h, "interface/hud/letterbox_lower.tif", 0);
    }
}

void Class_800E0E98::fn_800E57E8()
{
    // NON-MATCHING: first draft
    Struct_8014BD20 s = fn_8014BD20();
    float h = (s.unk4 - s.unk0 * 0.5405405f) * 0.5f + 1.0f;
    unk2D8->fn_800E7E48(s.unk0, h);
    unk2DC->fn_800E7E48(s.unk0, h);
    float speed = -8.533334f;
    if (unk2D4) {
        speed = 8.533334f;
    }
    float top = s.unk4 * 0.5f;
    float lo = top - h;
    float y0 = unk2D8->unkC - speed;
    if (y0 > lo) {
        lo = top;
        if (y0 < top) {
            lo = y0;
        }
    }
    float bottom = -s.unk4 * 0.5f;
    float y1 = unk2DC->unkC + speed;
    float hi = bottom - h;
    if (y1 > hi) {
        hi = bottom;
        if (y1 < bottom) {
            hi = y1;
        }
    }
    float d = (unk2D8->unkC - lo) - 1.0f;
    unk2D8->fn_800E7E30(-s.unk0 * 0.5f, lo + 1.0f);
    unk2DC->fn_800E7E30(-s.unk0 * 0.5f, hi - 1.0f);
    float dx = 0.0f;
    float dy = -d;
    unk218 += dx;
    unk21C += dy;
    unk228 += dx;
    unk22C += dy;
    unk238 += dx;
    unk23C += dy;
    unk240 += dx;
    unk244 += dy;
    unk248 += dx;
    unk24C += dy;
    unk250 += dx;
    unk254 += dy;
    unk280 += dx;
    unk284 += dy;
    unk288 += dx;
    unk28C += dy;
    unk2A0.unk0 += dx;
    unk2A0.unk4 += d;
    unk2A8.unk0 += dx;
    unk2A8.unk4 += d;
    unk2B0.unk0 += dx;
    unk2B0.unk4 += d;
}

void Class_800E0E98::fn_800E7084()
{
    fn_8015E3B8();
    fn_80169674();
    delete unk2DC;
    delete unk2D8;
    unk2DC = 0;
    unk2D8 = 0;
}

void Class_800E0E98::fn_800E5B04()
{
    // NON-MATCHING: first draft
    unk2D0 = 1;
    fn_800E7084();
    unk100 = fn_800625BC("advtally/adventure_tally_bg.tif", 0);
    unk104[0] = fn_800625BC("advtally/village_thumb.tif", 0);
    unk104[1] = fn_800625BC("advtally/grove_thumb.tif", 0);
    unk104[2] = fn_800625BC("advtally/cave_thumb.tif", 0);
    unk104[3] = fn_800625BC("advtally/city_thumb.tif", 0);
    unk114 = fn_800625BC("advtally/slidebar_alpha.tif", 0);
    unk118 = fn_800625BC("advtally/highlight_arrow.tif", 0);
    unk11C = fn_800625BC("advtally/back_blue.tif", 0);
    mStarFont = (Class_800FFE88*)fn_800625E8("font/quagmiremedium32", 0);
    unk3AC = g_pMissionTracker->m_whichRealm;
    unk3B0 = g_pMissionTracker->unk54;
    if (unk3B0 < 0) {
        unk3B0 = 0;
    }
    if (unk3AC < 0) {
        unk3AC = 0;
    }
    unk3B4 = unk3AC;
}

void Class_800E0E98::fn_800E7110()
{
    unk2D0 = 0;
    fn_8015E3B8();
    fn_80169674();
    fn_800E56F8();
    unk100 = 0;
    unk104[0] = 0;
    unk104[1] = 0;
    unk104[2] = 0;
    unk104[3] = 0;
    unk114 = 0;
    unk118 = 0;
    unk11C = 0;
    fn_800E1B30();
    fn_800E3C30();
}

static int lbl_8035A3C0[3];  // the sticks are pushed

void Class_800E0E98::fn_800E5CA8()
{
    // NON-MATCHING: first draft
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    for (int i = 0; i < 3; i++) {
        float x = pad->unk0[i].unk0;
        if (lbl_8035A3C0[i]) {
            if (x >= -0.05f && x <= 0.05f && pad->unk0[i].unk4 >= -0.05f && pad->unk0[i].unk4 <= 0.05f) {
            lbl_8035A3C0[i] = 0;
        }
        } else {
            if (x < -0.05f) {
                lbl_8035A3C0[i] = 1;
                fn_800E7180();
            } else if (x > 0.05f) {
                lbl_8035A3C0[i] = 1;
                fn_800E71A0();
            } else if (pad->unk0[i].unk4 < -0.05f) {
                lbl_8035A3C0[i] = 1;
                fn_800E71DC();
            } else if (pad->unk0[i].unk4 > 0.05f) {
                lbl_8035A3C0[i] = 1;
                fn_800E71C4();
            }
        }
    }
    float cur = unk3B4;
    float target = unk3AC;
    if (fabsf(cur - target) >= 0.08f) {
        if (cur > target) {
            target = cur - 0.08f;
        } else {
            target = cur + 0.08f;
        }
    }
    unk3B4 = target;
}

void Class_800E0E98::fn_800E7180()
{
    int i = unk3AC - 1;
    if (i < 0) {
        i = 0;
    }
    unk3AC = i;
    unk3B0 = 0;
}

void Class_800E0E98::fn_800E71A0()
{
    int i = unk3AC + 1;
    if (i > 3) {
        i = 3;
    }
    unk3AC = i;
    unk3B0 = 0;
}

void Class_800E0E98::fn_800E71C4()
{
    int i = unk3B0 - 1;
    if (i < 0) {
        i = 0;
    }
    unk3B0 = i;
}

void Class_800E0E98::fn_800E71DC()
{
    int n = g_pMissionTracker->fn_80095EAC(unk3AC);
    int i = unk3B0 + 1;
    if (i > n - 1) {
        i = n - 1;
    }
    unk3B0 = i;
}

void Class_800E0E98::fn_800E5E3C(float v, const char* name)
{
    // NON-MATCHING: first draft
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk120, 0xC0000, 0);
    fn_8015E284(unk2A0.unk0, unk2A0.unk4, 128.0f, 32.0f);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk128, 0xC0000, 0);
    fn_8015E284(unk2A0.unk0 + 14.25, unk2A0.unk4, v * 128.0f, 32.0f);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk124, 0xC0000, 0);
    fn_8015E284(unk2A0.unk0, unk2A0.unk4, 128.0f, 32.0f);
    {
        Vec4 c(0.0f, 0.0f, 0.0f, 1.0f);
        fn_801002D4(mStarFont, &c);
    }
    Struct_80078F5C at;
    at.unk0 = unk2A0.unk0 + 1.0f;
    at.unk4 = unk2A0.unk4 + -1.0f;
    fn_80078F5C(0.5f, mStarFont, at, name);
    fn_801002D4(mStarFont, &unk1DC[0].unk0);
    fn_80078F5C(0.5f, mStarFont, unk2A0, name);
    fn_8015E3B8();
}

void Class_800E0E98::fn_800E5FFC(float v0, float v1, const char* name0, const char* name1)
{
    // NON-MATCHING: first draft
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk120, 0xC0000, 0);
    fn_8015E284(unk2A8.unk0, unk2A8.unk4, 128.0f, 32.0f);
    fn_8015E284(unk2B0.unk0, unk2B0.unk4, 128.0f, 32.0f);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk128, 0xC0000, 0);
    fn_8015E284(unk2A8.unk0 + 14.25, unk2A8.unk4, v0 * 128.0f, 32.0f);
    fn_8015E284(unk2B0.unk0 + 14.25, unk2B0.unk4, v1 * 128.0f, 32.0f);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk124, 0xC0000, 0);
    fn_8015E284(unk2A8.unk0, unk2A8.unk4, 128.0f, 32.0f);
    fn_8015E284(unk2B0.unk0, unk2B0.unk4, 128.0f, 32.0f);
    {
        Vec4 c(0.0f, 0.0f, 0.0f, 1.0f);
        fn_801002D4(mStarFont, &c);
    }
    Struct_80078F5C at;
    at.unk0 = unk2A8.unk0 + 1.0f;
    at.unk4 = unk2A8.unk4 + -1.0f;
    fn_80078F5C(0.5f, mStarFont, at, name0);
    at.unk0 = unk2B0.unk0 + 1.0;
    at.unk4 = unk2B0.unk4 + -1.0f;
    fn_80078F5C(0.5f, mStarFont, at, name1);
    fn_801002D4(mStarFont, &unk1DC[0].unk0);
    fn_80078F5C(0.5f, mStarFont, unk2A8, name0);
    fn_80078F5C(0.5f, mStarFont, unk2B0, name1);
    fn_8015E3B8();
}

void Class_800E0E98::fn_800E6FA0()
{
    fn_800E4F10();
    if (unk2CC) {
        fn_800E2088();
    } else if (unk2D0) {
        fn_800E2544();
    } else if (lbl_803BFFB4.fn_80183234_inline() && unk2C8) {
        fn_800E2D44();
    }
}

void Class_800E0E98::fn_801916B8()
{
    fn_800E57E8();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

#line 1609
void Class_800E0E98::fn_800E722C(float v, int bossNum)
{
    // NON-MATCHING: first draft
    ELEM_ASSERT((bossNum<2)&&(bossNum>=0));
    unk1D0[bossNum].unk0 = v;
    if (!(0.0f == unk1D0[0].unk0 && (*(unk1D0 + 1)).unk0 == 0.0f) && !unk12C) {
        unk120 = fn_800625BC("dynamichud/boss_meter/boss_meter_back.tif", 0);
        unk124 = fn_800625BC("dynamichud/boss_meter/boss_meter_face.tif", 0);
        unk128 = fn_800625BC("dynamichud/boss_meter/boss_meter_bar.tif", 0);
        unk12C = 1;
    } else if (fabs(unk1D0[0].unk0) < 0.001f && fabs(unk1D0[1].unk0) < 0.001f && unk12C) {
        unk12C = 0;
    }
}

#line 1640
void Class_800E0E98::fn_800E7360(int bossNum, const char* name)
{
    // NON-MATCHING: first draft
    ELEM_ASSERT((bossNum<2)&&(bossNum>=0));
    char* p = unk130[bossNum].unk0;
    if (name) {
        fn_80191BC0(p, name, 0x50);
    } else {
        p[0] = 0;
    }
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

inline void* fn_800625E8(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'font', a);
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

Class_80183234 lbl_803BFFB4("render/ui ", 1, 0, 2, (void (*)(int))0);
Class_80183234 lbl_803BFFB8("debug/Big FPS ", 0, 0, 2, (void (*)(int))0);
Class_80183234 lbl_803BFFBC("debug/TV Safe (action) ", 0, 0, 2, (void (*)(int))0);
Class_80183234 lbl_803BFFC0("debug/TV Safe (title) ", 0, 0, 2, (void (*)(int))0);
Class_80183234 lbl_803BFFC4("debug/TV Safe (xbox) ", 0, 0, 2, (void (*)(int))0);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEEB4 = 0;
int lbl_803BEEB8 = 0;
int lbl_803BEEBC = 0;

#include "elem/unk_static48.h"
