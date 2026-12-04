#line 2 "c:/ad/jack/src/jackmain/ui.cpp"
// The HUD (jackmain/ui.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 16 of 76 functions still differ (each has a note).
#include "elem/macros.h"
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
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/unk_801435C8.h"
#include "elem/unk_80149CAC.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"
#include "elem/unk_nodealloc.h"
#include "game/unk_800E7480.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/options.h"
#include "jackmain/unk_80087C70.h"
#include "jackmain/ui.h"
#include "elem/unk_basicstring.h"

class ResourceSet;
TaskManager* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)
void fn_80072400();  // (jackmain/frontend.cpp)
int fn_80084E54();  // whether the disc is fine (jackmain/game.cpp)
void fn_80081D70();  // the disc error messages (jackmain/game.cpp)
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void addRect(float x, float y, float w, float h, float u0, float u1, float v0, float v1);
void flushImmediate();  // draws the batch
void fn_80169674();
void stopMusic(float t);  // fades the music out
namespace streaming {
int queueLength();  // whether the music is still playing
}
float* getScreenSizeFloats();  // the screen size
extern float lbl_803BE958;  // frames per second
extern void* g_defaultPool;  // the default pool (elem/mud/ResourceFile.cpp)
extern int lbl_803BFF44;  // the player's pad

// A movie's placement (elem/mud/gamecube/unk_8014FA34.cpp)
struct MovieParams {
    Struct_80078F5C unk0;  // position
    Struct_80078F5C unk8;  // scale
    void* unk10;           // its memory
};
int fn_8014FBB8(const MovieParams* ctx, const char* name);  // opens a movie
float getMovieWidth(const MovieParams* ctx);  // its width
float getMovieHeight(const MovieParams* ctx);  // its height
void closeMovie(const MovieParams* ctx);  // stops it
bool isMoviePlaying(const MovieParams* ctx);  // whether it is playing
void updateMovie(const MovieParams* ctx);  // shows its next frame

inline void* fn_800625BC(const char* name, ResourceSet* a);  // a texture (defined at the end)
inline void* fn_800625E8(const char* name, ResourceSet* a);  // a font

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
Struct_80078F5C fn_80078F5C(float scale, Font* font, const Struct_80078F5C& at, T s) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Glyph& g = font->getGlyph(*q);
        drawGlyph(g, p, up, right);
        p.mX = scale * g.mAdvance + p.mX;
    }
    r.unk0 = p.mX;
    r.unk4 = p.mY;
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
        ELEM_ASSERT(119, !"Fell through armor type");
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

Class_800E0E98::Class_800E0E98() : Task(fn_80084FBC(), 3), unk20(0), unk12C(0)
{
    // NON-MATCHING: 76 of 234 instructions differ (ours has 22 fewer), starting before the call to
    // fn_80084FBC.
    unk2C8 = 1;
    unk2CC = 0;
    unk2D0 = 0;
    unk2D4 = 0;
    unk2D8 = 0;
    unk2DC = 0;
    unk370 = 1;
    ConfigTable t("uiSettings");
    unk18 = t.getFloat("iconVelocity", 6.0f);
    unk1C = t.getInt("iconSize", 64);
    unk2C4 = t.getFloat("healthDangerLevel", 0.0f);
    t.setGlobalTable("uiSettings.hud");
    unk20 = new Class_80088214(t);
    t.descend("bar");
    Vec4 c(1.0f, 1.0f, 0.0f, 1.0f);
    unk1DC[2].unk10 = 1.0f;
    unk1DC[0].unk0 = c;
    unk1DC[0].unk10 = 1.0f;
    unk1DC[1].unk0 = c;
    unk1DC[1].unk10 = 1.0f;
    unk1DC[2].unk0 = c;
    fn_800E1240();
    unk364 = 0;
    unk368 = 0;
    unk374 = 0;
    unk378 = 0;
    unk2E0.fn_800E690C_inline(0);
    unk2EC.fn_800E690C_inline(50);
    unk2F8.fn_800E690C_inline(0);
    unk304.fn_800E690C_inline(50);
    unk310.fn_800E690C_inline(0);
    unk31C.fn_800E690C_inline(30);
    int relics = g_pMissionTracker ? g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84 : 0;
    unk328.fn_800E690C_inline(relics);
    unk340.fn_800E690C_inline(0);
    fn_800E56F8();
    unk1D0[1].unk0 = 0.0f;
    unk1D0[0].unk0 = 0.0f;
    strlcpy(unk130[0].mText, "", 0x50);
    strlcpy(unk130[1].mText, "", 0x50);
    fn_80072400();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

void Class_800E0E98::fn_800E1240()
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 188 of 275
    // instructions differ (ours has 3 fewer), starting before the call to __14Class_800FBE84PCc.
    float x = -330.0f;
    unk218 = Struct_80078F5C(x, 110.0f);
    unk220 = Struct_80078F5C(512.0f, 128.0f);
    unk228 = Struct_80078F5C(x + 117.0f, 157.0f);
    unk230 = Struct_80078F5C(256.0f, 64.0f);
    float cx = 216.0f;
    float cy = 150.0f;
    float dy = 90.0f;
    float dx = 120.0f;
    unk238 = Struct_80078F5C(cx, cy - dy);
    unk240 = Struct_80078F5C(cx, cy - 2.0f * dy);
    unk248 = Struct_80078F5C(cx, cy);
    unk250 = Struct_80078F5C(cx - dx, cy);
    unk258 = Struct_80078F5C(dx, 0.0f);
    unk260 = Struct_80078F5C(120.0f, 0.0f);
    unk268 = Struct_80078F5C(0.0f, 80.0f);
    unk270 = Struct_80078F5C(0.0f, 80.0f);
    unk278 = Struct_80078F5C(35.0f, 8.0f);
    unk280 = Struct_80078F5C(-290.0f, 50.0f);
    unk288 = Struct_80078F5C(-290.0f, -10.0f);
    unk290 = Struct_80078F5C(64.0f, 64.0f);
    unk298 = Struct_80078F5C(-120.0f, 0.0f);
    unk2A0 = Struct_80078F5C(0.0f, -200.0f);
    unk2A8 = Struct_80078F5C(-100.0f, -200.0f);
    unk2B0 = Struct_80078F5C(100.0f, -200.0f);
    unk2B8 = 0.55f;
    unk2BC = 1.0f;
    unk2C0 = 1.0f;
    unk220.unk0 *= unk2B8;
    unk220.unk4 *= unk2B8;
    unk230.unk0 *= unk2B8;
    unk230.unk4 *= unk2B8;
    ConfigTable t("uiSettings");
    unk3B8 = t.getFloat("rescueX", 75.0f);
    unk3BC = t.getFloat("rescueY", 78.0f);
    unk3C0 = t.getFloat("relicX", 75.0f);
    unk3C4 = t.getFloat("relicY", 24.0f);
    unk2D4 = 0;
    Size2D s = getScreenSize();
    float h = (s.mHeight - s.mWidth * 0.5405405f) * 0.5f + 1.0f;
    if (unk2D8) {
        unk2D8->unk8 = -s.mWidth * 0.5f;
        unk2D8->unkC = s.mHeight * 0.5f;
    }
    if (unk2DC) {
        unk2DC->unk8 = -s.mWidth * 0.5f;
        unk2DC->unkC = -s.mHeight * 0.5f - h;
    }
}

// Sets a counter, noting when it changed
static inline void fn_800E168C_inline(Struct_800E0E98_Count& c, int v, int now)
{
    c.unk4 = c.unk0;
    c.unk0 = v;
    if (v != c.unk4) {
        c.unk8 = (int)((float)now - lbl_803BEE94);
    }
}

void Class_800E0E98::fn_800E168C()
{
    // NON-MATCHING: register allocation differs.
    int now = getTaskManager()->mFrame;
    if (g_sim && g_sim->playerCritter) {
        unk20->unk74 = ((Class_800683D4*)g_sim->playerCritter)->unk22C;
        unk20->unk80 = ((Class_800683D4*)g_sim->playerCritter)->unk230;
        int stars, maxStars;
        Struct_800E0E98_Msg2 m1(0x11, &stars, &maxStars);
        ((Class_800683D4*)g_sim->playerCritter)->handleMessage(&m1);
        fn_800E168C_inline(unk2E0, stars, now);
        fn_800E168C_inline(unk2EC, maxStars, now);
        int arrows, maxArrows;
        Struct_800E0E98_Msg2 m2(0x13, &arrows, &maxArrows);
        ((Class_800683D4*)g_sim->playerCritter)->handleMessage(&m2);
        fn_800E168C_inline(unk2F8, arrows, now);
        fn_800E168C_inline(unk304, maxArrows, now);
        Struct_800E0E98_Msg1 m3(0x15, &unk34C);
        ((Class_800683D4*)g_sim->playerCritter)->handleMessage(&m3);
        fn_800E168C_inline(unk310, g_pMissionTracker->unk58 + g_pMissionTracker->unk64, now);
        fn_800E168C_inline(unk328, g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84, now);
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
        Struct_800E0E98_Msg1 m4(0x22, &sword);
        ((Class_800683D4*)g_sim->playerCritter)->handleMessage(&m4);
        fn_800E168C_inline(unk340, sword, now);
    }
}

void Class_800E0E98::fn_800E1B30()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 43 of 342 instructions differ
    // (ours has 3 fewer), starting before the call to Class_800E0E98::fn_800E56F8.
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
    mStarFont = (Font*)fn_800625E8("font/quagmiremedium32", 0);
    ELEM_ASSERT(462, mStarFont);
    unk20->unk6C = 0.0f;
    if (g_sim) {
        Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
        if (p && p->unk134) {
            unk20->unk70 = p->unk134->unk198;
        }
    }
    unk20->unk78 = 0.0f;
    if (g_sim) {
        Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
        if (p && p->unk134) {
            unk20->unk7C = p->unk134->unk1BC;
        }
    }
    int relics = g_pMissionTracker ? g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84 : 0;
    Struct_800E0E98_Count& r = unk328;
    r.unk0 = relics;
    r.unk4 = relics;
    r.unk8 = 0;
    int villagers = g_pMissionTracker ? g_pMissionTracker->unk58 + g_pMissionTracker->unk64 : 0;
    unk310.unk4 = villagers;
    unk310.unk0 = villagers;
    Struct_800E0E98_Count& ref = unk2E0;
    ref.unk4 = 0;
    __typeof__(unk2F8)& q = unk2F8;
    q.unk0 = 0;
    q.unk4 = 0;
    q.unk8 = 0;
    unk310.unk8 = 0;
    ref.unk8 = 0;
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
    Struct_800E7D00_Icon* p = new Struct_800E7D00_Icon(0.0f, 0.0f, unk1C, unk1C, name, 0x12);
    p->unk0.fn_800E7E3C(unk1C / 2, unk1C / 2);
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
    // NON-MATCHING: 85 of 159 instructions differ (ours has 6 fewer), starting before the call to
    // selectFont.
    selectFont(mStarFont, &unk1DC[0].unk0);
    Struct_80078F5C at;
    at.unk0 = unk3B8;
    at.unk4 = unk3BC;
    FixedString<20> buf;
    int max = g_pMissionTracker->unk68;
    int n = g_pMissionTracker->unk5C + g_pMissionTracker->unk58;
    if (max) {
        int pct = (int)floorf((float)n / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            n = max;
        }
        fn_800E6C24(buf.mText, "%2d / %2d (%d%%)", n, max, pct);
        fn_800E2980(unk1DC[0].unk0, at, buf.mText);
        flushImmediate();
    }
    Struct_80078F5C at2;
    at2.unk0 = unk3C0;
    at2.unk4 = unk3C4;
    FixedString<20> buf2;
    max = g_pMissionTracker->unk7C;
    n = g_pMissionTracker->unk74 + g_pMissionTracker->unk70;
    if (max) {
        int pct = (int)floorf((float)n / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            n = max;
        }
        fn_800E6C24(buf2.mText, "%2d / %2d (%d%%)", n, max, pct);
        fn_800E2980(unk1DC[0].unk0, at2, buf2.mText);
        flushImmediate();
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

void Class_800E0E98::fn_800E2304(void* tex, const Struct_80078F5C& at, const Vec4& color, int n, int max, float alpha)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 149 instructions differ
    // (ours has 5 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, alpha), tex, 0.0f, 0xC0000, 0);
    addRect(at.unk0, at.unk4, 64.0f, 64.0f);
    char buf[0xC];
    buf[0] = 0;
    if (max) {
        fn_800E6CD8(buf, "%d / %d", n, max);
    } else {
        fn_800E6CD8(buf, "%d", n);
    }
    {
        Vec4 c(0.0f, 0.0f, 0.0f, alpha);
        selectFont(mStarFont, &c);
    }
    Font* font = mStarFont;
    Struct_80078F5C p = at + unk278;
    float w = font->getTextWidth(buf);
    fn_80078F5C(1.0f, font, p + Struct_80078F5C(2.0f - w, -2.0f), (const char*)buf);
    flushImmediate();
    {
        Vec4 c(color.mX, color.mY, color.mZ, alpha);
        selectFont(mStarFont, &c);
    }
    font = mStarFont;
    p = at + unk278;
    w = font->getTextWidth(buf);
    fn_80078F5C(1.0f, font, p + Struct_80078F5C(-w, 0.0f), (const char*)buf);
    flushImmediate();
}

void Class_800E0E98::fn_800E2544()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 138 of 272 instructions
    // differ (ours has 1 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk100, 0.0f, 0xC0000, 0);
    addRect(-320.0f, -240.0f, 640.0f, 480.0f);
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
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk104[i], 0.0f, 0xC0000, 0);
            addRect(rects[i][0], rects[i][1], rects[i][2], rects[i][3]);
        }
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk11C, 0.0f, 0xC0000, 0);
    addRect(125.0f, -190.0f, 128.0f, 64.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk118, 0.0f, 0xC0000, 0);
    if (unk3B0) {
        addRect(-75.0f, 0.0f, 120.0f, 70.0f);
    }
    if (unk3B0 != g_pMissionTracker->fn_80095EAC(unk3AC) - 1) {
        addRect(-75.0f, -217.0f, 120.0f, 70.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    }
    int k = (int)floorf(unk3B4);
    float f = unk3B4 - k;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk114, 0.0f, 0xC0000, 0);
    float g = 1.0f - f;
    addRect((*(rects + k + 1))[0] * f + (*(rects + k))[0] * g, (*(rects + k + 1))[1] * f + rects[k][1] * g,
                rects[k + 1][2] * f + g * rects[k][2], rects[k + 1][3] * f + (*(rects + k))[3] * g);
    int villagers, maxVillagers, relics, maxRelics;
    g_pMissionTracker->fn_800951B0(unk3AC, unk3B0, &villagers, &maxVillagers, &relics, &maxRelics);
    fn_800E2AD0(g_pMissionTracker->fn_80095F28(unk3AC, unk3B0), villagers, maxVillagers, relics, maxRelics,
                g_pMissionTracker->unk0[unk3AC][unk3B0]);
    flushImmediate();
}

void Class_800E0E98::fn_800E2980(Vec4 color, Struct_80078F5C at, const char* s)
{
    // NON-MATCHING: 13 of 84 instructions differ, starting before the call to fn_80078F5C.
    Struct_80078F5C shadow(2.0f, -2.0f);
    selectFont(mStarFont, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    Struct_80078F5C off(-mStarFont->getTextWidth(s) * 0.5f, 0.0f);
    fn_80078F5C(1.0f, mStarFont, at + shadow + off, s);
    selectFont(mStarFont, &color);
    fn_80078F5C(1.0f, mStarFont, at + off, s);
}

void Class_800E0E98::fn_800E2AD0(const char* name, int villagers, int maxVillagers, int relics,
                                 int maxRelics, int done)
{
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
    flushImmediate();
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
    float g = f - (lbl_803BEE94 + lbl_803BEE90);
    if (g < lbl_803BEE98) {
        return 1.0f - g / lbl_803BEE98;
    }
    return 0.0f;
}

void Class_800E0E98::fn_800E6D8C(int n)
{
    float step = 35.0f;
    float x = unk280.unk0;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkBC, 0.0f, 0xC0000, 0);
    float y = unk280.unk4;
    for (int i = 0; i < n; i++) {
        addRect(x, y, 64.0f, 64.0f);
        x += step;
    }
    flushImmediate();
}

inline void fn_800E6E4C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 6, fmt, ap);
    va_end(ap);
    buf[5] = 0;
}

// How far a HUD element has slid in (none when they don't slide)
static inline Struct_80078F5C fn_800E2D44_inline(const Struct_80078F5C& d, float a)
{
    if (lbl_803BEEA0) {
        return Struct_80078F5C(d.unk0 * (float)(1.0 - a), d.unk4 * (float)(1.0 - a));
    }
    return Struct_80078F5C(0.0f, 0.0f);
}

void Class_800E0E98::fn_800E2D44()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 266 of 872 instructions differ (ours has 6 more), starting before the call to
    // getTaskManager.
    int now = getTaskManager()->mFrame;
    fn_800E168C();
    if (lbl_803BFFB8.getValue()) {
        Vec4 c;
        if (lbl_803BE958 < 59.0f) {
            c.set(1.0f, 0.25f, 0.25f, 1.0f);
        } else {
            c.set(0.5f, 1.0f, 0.5f, 1.0f);
        }
        selectFont(mStarFont, &c);
        Struct_80078F5C at(190.0f, -150.0f);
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
    float alpha;
    if (lbl_803BEE9C) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    Struct_80078F5C off = fn_800E2D44_inline(unk258, a);
    {
        Struct_80078F5C at(off.unk0 + unk238.unk0, unk238.unk4 + off.unk4);
        fn_800E2304(unkB0, at, unk1DC[0].unk0, unk2E0.unk0, unk2EC.unk0, alpha);
    }
    a = fn_800E0E98_inline(now - unk2F8.unk8);
    b = fn_800E0E98_inline(now - unk304.unk8);
    if (a < b) {
        a = b;
    }
    if (lbl_803BEE9C) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk260, a);
    {
        Struct_80078F5C at(off.unk0 + unk240.unk0, unk240.unk4 + off.unk4);
        fn_800E2304(unkB4, at, unk1DC[0].unk0, unk2F8.unk0, unk304.unk0, alpha);
    }
    a = fn_800E0E98_inline(now - unk328.unk8);
    if (lbl_803BEE9C) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk268, a);
    {
        Struct_80078F5C at(off.unk0 + unk248.unk0, unk248.unk4 + off.unk4);
        fn_800E2304(unkB8, at, unk1DC[1].unk0, unk328.unk0, 0, alpha);
    }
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
    if (lbl_803BEE9C) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk270, a);
    {
        Struct_80078F5C at(off.unk0 + unk250.unk0, unk250.unk4 + off.unk4);
        fn_800E2304(villager, at, unk1DC[2].unk0, unk310.unk0, 0, alpha);
    }
    fn_800E6D8C(unk34C);
    Struct_80078F5C pos;
    pos.unk0 = unk218.unk0;
    pos.unk4 = unk218.unk4;
    Struct_80078F5C size;
    size.unk0 = unk220.unk0;
    size.unk4 = unk220.unk4;
    fn_800E3ACC(unk20->unk74, unk20->unk70, lbl_803BEEA4, lbl_803BEEA8, unk64[unk374], unk74[unk374], unkC8,
                pos, size);
    fn_800E3ACC(unk20->unk80, unk20->unk7C, lbl_803BEEAC, lbl_803BEEB0, unk84[unk378], unk94[unk378], unkD0,
                pos, size);
    if (unk20->unk74 / (unk20->unk70 * unk35C) < unk2C4) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkDC, 0.0f, 0xC0000, 0);
        addRect(unk218.unk0, unk218.unk4, unk220.unk0, unk220.unk4);
    }
    if (unk20->unk7C * unk360 == unk20->unk80) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkD8, 0.0f, 0xC0000, 0);
        addRect(unk218.unk0, unk218.unk4, unk220.unk0, unk220.unk4);
    }
    if (unk350 != -1) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk24[fn_800E698C(unk350)], 0.0f, 0xC0000, 0);
        addRect(unk228.unk0, unk228.unk4, unk230.unk0, unk230.unk4);
        if (unk358 > 0) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk34[unk358 - 1], 0.0f, 0xC0000, 0);
            addRect(unk228.unk0, unk228.unk4, unk230.unk0, unk230.unk4);
        }
    }
    a = fn_800E0E98_inline(now - unk340.unk8);
    if (lbl_803BEE9C) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk298, a);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, alpha), unkE0[unk340.unk0], 0.0f, 0xC0000, 0);
    addRect(unk288.unk0 + off.unk0, unk288.unk4 + off.unk4, unk290.unk0, unk290.unk4);
    fn_800E7750();
    if (unk12C) {
        if (fabs(unk1D0[1].unk0) < 0.001f) {
            fn_800E5E3C(unk1D0[0].unk0, unk130[0].mText);
        } else if (fabs(unk1D0[0].unk0) < 0.001f) {
            fn_800E5E3C(unk1D0[1].unk0, unk130[1].mText);
        } else {
            fn_800E5FFC(unk1D0[0].unk0, unk1D0[1].unk0, unk130[0].mText, unk130[1].mText);
        }
    }
    flushImmediate();
}

void Class_800E0E98::fn_800E6F00(int type)
{
    void* tex;
    switch (type) {
    case 1:
        tex = unkF4;
        break;
    case 2:
        tex = unkF8;
        break;
    default:
        tex = unkFC;
        break;
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), tex, 0.0f, 0xC0000, 0);
    addRect(-320.0f, -240.0f, 640.0f, 480.0f);
    flushImmediate();
}

void Class_800E0E98::fn_800E3ACC(float cur, float max, float start, float scale, void* face, void* back,
                                 void* bar, Struct_80078F5C at, Struct_80078F5C size)
{
    // NON-MATCHING: 8 of 89 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), back, 0.0f, 0xC0000, 0);
    addRect(at.unk0, at.unk4, size.unk0, size.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), bar, 0.0f, 0xC0000, 0);
    addRect(size.unk0 * start + at.unk0, at.unk4, (int)(size.unk0 * cur * scale), size.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), face, 0.0f, 0xC0000, 0);
    addRect(at.unk0, at.unk4, size.unk0, size.unk4);
}

void Class_800E0E98::fn_800E3C30()
{
    int now = getTaskManager()->mFrame;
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
static inline void fn_800E3CC0_inline(Struct_800E0E98_Count& c)
{
    int now = getTaskManager()->mFrame;
    if (fn_800E0E98_inline(now - c.unk8) < 0.01f) {
        c.unk8 = now;
    } else {
        c.unk8 = (int)((float)now - lbl_803BEE94);
    }
}

void Class_800E0E98::fn_800E3CC0()
{
    fn_800E3CC0_inline(unk2E0);
    fn_800E3CC0_inline(unk2EC);
    fn_800E3CC0_inline(unk2F8);
    fn_800E3CC0_inline(unk304);
    fn_800E3CC0_inline(unk310);
    fn_800E3CC0_inline(unk31C);
    fn_800E3CC0_inline(unk328);
    fn_800E3CC0_inline(unk340);
}

// Fades a counter out: at once if it is not fully shown, else from the end of its stay
static inline void fn_800E4488_inline(Struct_800E0E98_Count& c)
{
    int now = getTaskManager()->mFrame;
    if (fn_800E0E98_inline(now - c.unk8) > 0.99f) {
        c.unk8 = (int)((float)now - (lbl_803BEE94 + lbl_803BEE90));
    } else {
        c.unk8 = (int)((float)now - (lbl_803BEE94 + lbl_803BEE98 + lbl_803BEE90));
    }
}

void Class_800E0E98::fn_800E4488()
{
    fn_800E4488_inline(unk2E0);
    fn_800E4488_inline(unk2EC);
    fn_800E4488_inline(unk2F8);
    fn_800E4488_inline(unk304);
    fn_800E4488_inline(unk310);
    fn_800E4488_inline(unk31C);
    fn_800E4488_inline(unk328);
    fn_800E4488_inline(unk340);
}

// Darkens the part of the screen outside a safe area (each test drew its own frame)
void fn_800E4F10()
{
    // NON-MATCHING: 53 of 202 instructions differ, starting before the call to setImmediateMaterial.
    if (lbl_803BFFC0.getValue()) {
        const Size2D s = getScreenSize();
        float h = s.mHeight * 0.5;
        float ih = h * 0.8f;
        float w = s.mWidth * 0.5;
        float iw = w * 0.8f;
        setImmediateMaterial(Vec4(1.0f, 0.0f, 0.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-w, -h, w + w, h - ih);
        addRect(-w, ih, w + w, h - ih);
        addRect(-w, -ih, w - iw, ih + ih);
        addRect(iw, -ih, w - iw, ih + ih);
    }
    if (lbl_803BFFBC.getValue()) {
        const Size2D s = getScreenSize();
        float h = s.mHeight * 0.5;
        float ih = h * 0.9f;
        float w = s.mWidth * 0.5;
        float iw = w * 0.9f;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-w, -h, w + w, h - ih);
        addRect(-w, ih, w + w, h - ih);
        addRect(-w, -ih, w - iw, ih + ih);
        addRect(iw, -ih, w - iw, ih + ih);
    }
    if (lbl_803BFFC4.getValue()) {
        const Size2D s = getScreenSize();
        float h = s.mHeight * 0.5;
        float ih = h * 0.85f;
        float w = s.mWidth * 0.5;
        float iw = w * 0.85f;
        setImmediateMaterial(Vec4(0.0f, 0.0f, 0.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-w, -h, w + w, h - ih);
        addRect(-w, ih, w + w, h - ih);
        addRect(-w, -ih, w - iw, ih + ih);
        addRect(iw, -ih, w - iw, ih + ih);
    }
    flushImmediate();
}

// Whether a button went down this frame
static inline int fn_800E5238_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

void fn_800E5238(const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 57 of 195 instructions differ
    // (ours has 2 more), starting before the call to fn_80096E84.
    float sound = lbl_802D0F00.unk0;
    float music = lbl_802D0F00.unk4;
    fn_80096E84(0.0f, &lbl_802D0F00);
    fn_80096E18(0.0f, &lbl_802D0F00);
    stopAllSounds();
    stopMusic(0.0f);
    while (streaming::queueLength()) {
        TaskManager* s = getTaskManager();
        s->advance(s->mFrame + 1, 1.0f);
    }
    MovieParams ctx;
    ctx.unk0.unk0 = 0.0f;
    ctx.unk10 = g_defaultPool;
    ctx.unk0.unk4 = 0.0f;
    ctx.unk8.unk0 = 1.0f;
    ctx.unk8.unk4 = 1.0f;
    fn_8014FBB8(&ctx, name);
    Struct_80078F5C screen = *(const Struct_80078F5C*)getScreenSizeFloats();
    if (screen.unk4 == 0.0f) {
        return;
    }
    float aspect = screen.unk0 / screen.unk4;
    Struct_80078F5C size(getMovieWidth(&ctx), getMovieHeight(&ctx));
    if (size.unk4 < 1.0f) {
        return;
    }
    Struct_80078F5C pos;
    float scale;
    if (size.unk0 / size.unk4 > aspect) {
        if (size.unk0 < 1.0f) {
            return;
        }
        scale = screen.unk0 / size.unk0;
        pos.unk0 = 0.0f;
        pos.unk4 = (screen.unk4 - size.unk4 * scale) * 0.5f;
    } else {
        if (size.unk4 < 1.0f) {
            return;
        }
        scale = screen.unk4 / size.unk4;
        pos.unk4 = 0.0f;
        pos.unk0 = (screen.unk0 - size.unk0 * scale) * 0.5f;
    }
    ctx.unk8 = Struct_80078F5C(scale, scale);
    ctx.unk0 = pos;
    while (isMoviePlaying(&ctx)) {
        if (!fn_80084E54()) {
            fn_80081D70();
            continue;
        }
        TaskManager* s = getTaskManager();
        s->advance(s->mFrame + 1, 1.0f);
        updateMovie(&ctx);
        PadState* pad = getPad(lbl_803BFF44);
        if (fn_800E5238_inline(pad, 8) || fn_800E5238_inline(pad, 7) || fn_800E5238_inline(pad, 0)) {
            closeMovie(&ctx);
            break;
        }
    }
    fn_80096E84(music, &lbl_802D0F00);
    fn_80096E18(sound, &lbl_802D0F00);
}

void Class_800E0E98::fn_800E553C(const char* msg)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 43 of 111 instructions differ
    // (ours has 1 fewer), starting before the call to selectFont.
    float lineHeight = 48.0f;
    if (mStarFont) {
        selectFont(mStarFont, &unk1DC[0].unk0);
    } else {
        selectFont((Font*)fn_800625E8("font/quagmiremedium32", 0), tempPtr(Vec4(1.0f, 0.0f, 0.0f, 1.0f)));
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
            float w = mStarFont->getTextWidth(line);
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
    flushImmediate();
}

void Class_800E0E98::fn_800E56F8()
{
    Size2D s = getScreenSize();
    float h = (s.mHeight - s.mWidth * 0.5405405f) * 0.5f + 1.0f;
    if (!unk2D8) {
        unk2D8 = new Class_800E7D00(-s.mWidth * 0.5f, s.mHeight * 0.5f, s.mWidth, h, "interface/hud/letterbox_upper.tif", 0);
    }
    if (!unk2DC) {
        unk2DC = new Class_800E7D00(-s.mWidth * 0.5f, -s.mHeight * 0.5f - h, s.mWidth, h, "interface/hud/letterbox_lower.tif", 0);
    }
}

void Class_800E0E98::fn_800E57E8()
{
    Size2D s = getScreenSize();
    float h = (s.mHeight - s.mWidth * 0.5405405f) * 0.5f + 1.0f;
    unk2D8->fn_800E7E48(s.mWidth, h);
    unk2DC->fn_800E7E48(s.mWidth, h);
    float speed;
    if (unk2D4) {
        speed = 8.533334f;
    } else {
        speed = -8.533334f;
    }
    float top = s.mHeight * 0.5f;
    float y0 = unk2D8->unkC - speed;
    float lo;
    if (y0 > top - h) {
        if (y0 < top) {
            lo = y0;
        } else {
            lo = top;
        }
    } else {
        lo = top - h;
    }
    float y1 = unk2DC->unkC + speed;
    float bottom = -s.mHeight * 0.5f;
    float hi;
    if (y1 > bottom - h) {
        if (y1 < bottom) {
            hi = y1;
        } else {
            hi = bottom;
        }
    } else {
        hi = bottom - h;
    }
    float d = (unk2D8->unkC - lo) - 1.0f;
    unk2D8->fn_800E7E30(-s.mWidth * 0.5f, lo + 1.0f);
    unk2DC->fn_800E7E30(-s.mWidth * 0.5f, hi - 1.0f);
    unk218 += Struct_80078F5C(0.0f, -d);
    unk228 += Struct_80078F5C(0.0f, -d);
    unk238 += Struct_80078F5C(0.0f, -d);
    unk240 += Struct_80078F5C(0.0f, -d);
    unk248 += Struct_80078F5C(0.0f, -d);
    unk250 += Struct_80078F5C(0.0f, -d);
    unk280 += Struct_80078F5C(0.0f, -d);
    unk288 += Struct_80078F5C(0.0f, -d);
    unk2A0 += Struct_80078F5C(0.0f, d);
    unk2A8 += Struct_80078F5C(0.0f, d);
    unk2B0 += Struct_80078F5C(0.0f, d);
}

void Class_800E0E98::fn_800E7084()
{
    flushImmediate();
    fn_80169674();
    delete unk2DC;
    delete unk2D8;
    unk2DC = 0;
    unk2D8 = 0;
}

void Class_800E0E98::fn_800E5B04()
{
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
    mStarFont = (Font*)fn_800625E8("font/quagmiremedium32", 0);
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
    flushImmediate();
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
    // NON-MATCHING: 24 of 101 instructions differ, starting before the call to getPad.
    PadState* pad = getPad(lbl_803BFF44);
    float dead = 0.05f;
    for (int i = 0; i < 3; i++) {
        if (lbl_8035A3C0[i]) {
            if (pad->mAxes[i].mX >= -dead && pad->mAxes[i].mX <= dead && pad->mAxes[i].mY >= -dead &&
                pad->mAxes[i].mY <= dead) {
                lbl_8035A3C0[i] = 0;
            }
        } else {
            if (pad->mAxes[i].mX < -dead) {
                lbl_8035A3C0[i] = 1;
                fn_800E7180();
            } else if (pad->mAxes[i].mX > dead) {
                lbl_8035A3C0[i] = 1;
                fn_800E71A0();
            } else if (pad->mAxes[i].mY < -dead) {
                lbl_8035A3C0[i] = 1;
                fn_800E71DC();
            } else if (pad->mAxes[i].mY > dead) {
                lbl_8035A3C0[i] = 1;
                fn_800E71C4();
            }
        }
    }
    float cur = unk3B4;
    float target = unk3AC;
    if (!(fabsf(cur - target) < 0.08f)) {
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
    // NON-MATCHING: 10 of 112 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk120, 0.0f, 0xC0000, 0);
    addRect(unk2A0.unk0, unk2A0.unk4, 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk128, 0.0f, 0xC0000, 0);
    addRect(unk2A0.unk0 + 14.25, unk2A0.unk4, v * 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk124, 0.0f, 0xC0000, 0);
    addRect(unk2A0.unk0, unk2A0.unk4, 128.0f, 32.0f);
    {
        Vec4 c(0.0f, 0.0f, 0.0f, 1.0f);
        selectFont(mStarFont, &c);
    }
    Struct_80078F5C off(1.0f, -1.0f);
    fn_80078F5C(0.5f, mStarFont, unk2A0 + off, name);
    selectFont(mStarFont, &unk1DC[0].unk0);
    fn_80078F5C(0.5f, mStarFont, unk2A0, name);
    flushImmediate();
}

void Class_800E0E98::fn_800E5FFC(float v0, float v1, const char* name0, const char* name1)
{
    // NON-MATCHING: 17 of 157 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk120, 0.0f, 0xC0000, 0);
    addRect(unk2A8.unk0, unk2A8.unk4, 128.0f, 32.0f);
    addRect(unk2B0.unk0, unk2B0.unk4, 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk128, 0.0f, 0xC0000, 0);
    addRect(unk2A8.unk0 + 14.25, unk2A8.unk4, v0 * 128.0f, 32.0f);
    addRect(unk2B0.unk0 + 14.25, unk2B0.unk4, v1 * 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk124, 0.0f, 0xC0000, 0);
    addRect(unk2A8.unk0, unk2A8.unk4, 128.0f, 32.0f);
    addRect(unk2B0.unk0, unk2B0.unk4, 128.0f, 32.0f);
    {
        Vec4 c(0.0f, 0.0f, 0.0f, 1.0f);
        selectFont(mStarFont, &c);
    }
    Struct_80078F5C off(1.0f, -1.0f);
    fn_80078F5C(0.5f, mStarFont, unk2A8 + off, name0);
    fn_80078F5C(0.5f, mStarFont, unk2B0 + off, name1);
    selectFont(mStarFont, &unk1DC[0].unk0);
    fn_80078F5C(0.5f, mStarFont, unk2A8, name0);
    fn_80078F5C(0.5f, mStarFont, unk2B0, name1);
    flushImmediate();
}

void Class_800E0E98::fn_800E6FA0()
{
    fn_800E4F10();
    if (unk2CC) {
        fn_800E2088();
    } else if (unk2D0) {
        fn_800E2544();
    } else if (lbl_803BFFB4.getValue() && unk2C8) {
        fn_800E2D44();
    }
}

void Class_800E0E98::update()
{
    fn_800E57E8();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

void Class_800E0E98::fn_800E722C(int bossNum, float v)
{
    ELEM_ASSERT(1611, (bossNum<2)&&(bossNum>=0));
    unk1D0[bossNum].unk0 = v;
    if (!(0.0f == unk1D0[0].unk0 && (*(unk1D0 + 1)).unk0 == 0.0f) && !unk12C) {
        unk120 = fn_800625BC("dynamichud/boss_meter/boss_meter_back.tif", 0);
        unk124 = fn_800625BC("dynamichud/boss_meter/boss_meter_face.tif", 0);
        unk128 = fn_800625BC("dynamichud/boss_meter/boss_meter_bar.tif", 0);
        unk12C = 1;
    } else if (fabsf(unk1D0[0].unk0) < 0.001f && fabsf(unk1D0[1].unk0) < 0.001f && unk12C) {
        unk12C = 0;
    }
}

void Class_800E0E98::fn_800E7360(int bossNum, const char* name)
{
    ELEM_ASSERT(1642, (bossNum<2)&&(bossNum>=0));
    unk130[bossNum] = name;
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

inline void* fn_800625E8(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

SettingHandle lbl_803BFFB4("render/ui ", 1, 0, 2, (void (*)(int))0);
SettingHandle lbl_803BFFB8("debug/Big FPS ", 0, 0, 2, (void (*)(int))0);
SettingHandle lbl_803BFFBC("debug/TV Safe (action) ", 0, 0, 2, (void (*)(int))0);
SettingHandle lbl_803BFFC0("debug/TV Safe (title) ", 0, 0, 2, (void (*)(int))0);
SettingHandle lbl_803BFFC4("debug/TV Safe (xbox) ", 0, 0, 2, (void (*)(int))0);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEEB4 = 0;
int lbl_803BEEB8 = 0;
int lbl_803BEEBC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
