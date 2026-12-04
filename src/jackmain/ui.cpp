#line 2 "c:/ad/jack/src/jackmain/ui.cpp"
// The HUD (jackmain/ui.h). The names are made up, and the unmatched functions keep their address
// names.
// NON-MATCHING: 16 of 76 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "elem/bent/taskmanager.h"
#include "elem/bent/vecmath.h"
#include "elem/bent/pad.h"
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/resourcemanager.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/font.h"
#include "elem/sound.h"
#include "elem/thing.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "elem/screen.h"
#include "elem/unk_nodealloc.h"
#include "game/screenpicture.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/options.h"
#include "jackmain/hudmeters.h"
#include "jackmain/ui.h"
#include "elem/unk_basicstring.h"

class ResourceSet;
TaskManager* getMainScheduler();  // the game's scheduler (jackmain/game.cpp)
void fn_80072400();  // (jackmain/frontend.cpp)
int isDiscOK();  // whether the disc is fine (jackmain/game.cpp)
void showDiscError();  // the disc error messages (jackmain/game.cpp)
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
extern float g_fps;  // frames per second
extern void* g_defaultPool;  // elem/mud/ResourceFile.cpp
extern int g_playerPad;

// A movie's placement (elem/mud/gamecube/movieplayer.cpp)
struct MovieParams {
    /* 0x00 */ ScreenPoint mPos;
    /* 0x08 */ ScreenPoint mScale;
    /* 0x10 */ void* mMemory;
};
int fn_8014FBB8(const MovieParams* ctx, const char* name);  // opens a movie
float getMovieWidth(const MovieParams* ctx);  // its width
float getMovieHeight(const MovieParams* ctx);  // its height
void closeMovie(const MovieParams* ctx);  // stops it
bool isMoviePlaying(const MovieParams* ctx);  // whether it is playing
void updateMovie(const MovieParams* ctx);  // shows its next frame

inline void* findTexture(const char* name, ResourceSet* a);  // a texture (defined at the end)
inline void* findFont(const char* name, ResourceSet* a);  // a font

// Messages that ask the player for values
struct HudQuestion {
    HudQuestion(int type) : unk0(type), unk4(0) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

struct Struct_800E0E98_Msg1 : public HudQuestion {
    Struct_800E0E98_Msg1(int type, int* a) : HudQuestion(type), unk8(a) {}

    /* 0x08 */ int* unk8;
};

struct Struct_800E0E98_Msg2 : public HudQuestion {
    Struct_800E0E98_Msg2(int type, int* a, int* b) : HudQuestion(type), unk8(0), unkC(a), unk10(b) {}

    /* 0x08 */ int unk8;
    /* 0x0C */ int* unkC;
    /* 0x10 */ int* unk10;
};

// Draws a string with a font, returning where it ends
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T s) return r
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

// 0x800E698C
int armorBarFor(int armorType)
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

Hud* g_hud = 0;
float g_counterShowTime = 300.0f;  // how long a counter stays
float g_counterFadeInTime = 5.0f;  // how long it fades in
float g_counterFadeOutTime = 30.0f;  // how long it fades out
int g_countersFade = 1;
int g_countersSlide = 1;
float g_healthBarStart = 0.25714f;
float g_healthBarPerPoint = 0.00292f;  // its length per point
float g_honorBarStart = 0.32143f;  // the honor bar's
float g_honorBarPerPoint = 0.0002493f;

Hud::Hud() : Task(getMainScheduler(), 3), mMeters(0), mBossMeterCount(0)
{
    // NON-MATCHING: 76 of 234 instructions differ (ours has 22 fewer), starting before the call to
    // getMainScheduler.
    mShown = 1;
    mTotalsShown = 0;
    mTallyShown = 0;
    mLetterboxOn = 0;
    mLetterbox = 0;
    unk2DC = 0;
    unk370 = 1;
    ConfigTable t("uiSettings");
    mIconVelocity = t.getFloat("iconVelocity", 6.0f);
    mIconSize = t.getInt("iconSize", 64);
    mHealthDangerLevel = t.getFloat("healthDangerLevel", 0.0f);
    t.setGlobalTable("uiSettings.hud");
    mMeters = new HudMeters(t);
    t.descend("bar");
    Vec4 c(1.0f, 1.0f, 0.0f, 1.0f);
    unk1DC[2].unk10 = 1.0f;
    unk1DC[0].mColor = c;
    unk1DC[0].unk10 = 1.0f;
    unk1DC[1].mColor = c;
    unk1DC[1].unk10 = 1.0f;
    unk1DC[2].mColor = c;
    fn_800E1240();
    mWorld = 0;
    unk368 = 0;
    mHealthLevel = 0;
    mHonorLevel = 0;
    mStars.fn_800E690C_inline(0);
    mMaxStars.fn_800E690C_inline(50);
    mArrows.fn_800E690C_inline(0);
    mMaxArrows.fn_800E690C_inline(50);
    mVillagers.fn_800E690C_inline(0);
    mHealth.fn_800E690C_inline(30);
    int relics = g_pMissionTracker ? g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent : 0;
    mRelics.fn_800E690C_inline(relics);
    mSword.fn_800E690C_inline(0);
    makeLetterbox();
    mBossMeters[1].unk0 = 0.0f;
    mBossMeters[0].unk0 = 0.0f;
    strlcpy(mBossNames[0].mText, "", 0x50);
    strlcpy(mBossNames[1].mText, "", 0x50);
    fn_80072400();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

void Hud::fn_800E1240()
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 188 of 275
    // instructions differ (ours has 3 fewer), starting before the call to __14Class_800FBE84PCc.
    float x = -330.0f;
    mMetersAt = ScreenPoint(x, 110.0f);
    unk220 = ScreenPoint(512.0f, 128.0f);
    mArmorAt = ScreenPoint(x + 117.0f, 157.0f);
    unk230 = ScreenPoint(256.0f, 64.0f);
    float cx = 216.0f;
    float cy = 150.0f;
    float dy = 90.0f;
    float dx = 120.0f;
    mStarsAt = ScreenPoint(cx, cy - dy);
    mArrowsAt = ScreenPoint(cx, cy - 2.0f * dy);
    mRelicsAt = ScreenPoint(cx, cy);
    mVillagersAt = ScreenPoint(cx - dx, cy);
    mSlideFrom = ScreenPoint(dx, 0.0f);
    unk260 = ScreenPoint(120.0f, 0.0f);
    unk268 = ScreenPoint(0.0f, 80.0f);
    unk270 = ScreenPoint(0.0f, 80.0f);
    mCounterTextAt = ScreenPoint(35.0f, 8.0f);
    mKeysAt = ScreenPoint(-290.0f, 50.0f);
    mSwordAt = ScreenPoint(-290.0f, -10.0f);
    unk290 = ScreenPoint(64.0f, 64.0f);
    unk298 = ScreenPoint(-120.0f, 0.0f);
    mBossMeterAt = ScreenPoint(0.0f, -200.0f);
    mTwoBossMetersAt = ScreenPoint(-100.0f, -200.0f);
    unk2B0 = ScreenPoint(100.0f, -200.0f);
    mScale = 0.55f;
    unk2BC = 1.0f;
    unk2C0 = 1.0f;
    unk220.unk0 *= mScale;
    unk220.unk4 *= mScale;
    unk230.unk0 *= mScale;
    unk230.unk4 *= mScale;
    ConfigTable t("uiSettings");
    mRescueX = t.getFloat("rescueX", 75.0f);
    mRescueY = t.getFloat("rescueY", 78.0f);
    mRelicX = t.getFloat("relicX", 75.0f);
    mRelicY = t.getFloat("relicY", 24.0f);
    mLetterboxOn = 0;
    Size2D s = getScreenSize();
    float h = (s.mHeight - s.mWidth * 0.5405405f) * 0.5f + 1.0f;
    if (mLetterbox) {
        mLetterbox->mX = -s.mWidth * 0.5f;
        mLetterbox->mY = s.mHeight * 0.5f;
    }
    if (unk2DC) {
        unk2DC->mX = -s.mWidth * 0.5f;
        unk2DC->mY = -s.mHeight * 0.5f - h;
    }
}

// Sets a counter, noting when it changed
static inline void fn_800E168C_inline(HudCounter& c, int v, int now)
{
    c.unk4 = c.unk0;
    c.unk0 = v;
    if (v != c.unk4) {
        c.unk8 = (int)((float)now - g_counterFadeInTime);
    }
}

void Hud::fn_800E168C()
{
    // NON-MATCHING: register allocation differs.
    int now = getTaskManager()->mFrame;
    if (g_sim && g_sim->playerCritter) {
        mMeters->mHealth = ((Critter*)g_sim->playerCritter)->mHealth;
        mMeters->mHonor = ((Critter*)g_sim->playerCritter)->mHonor;
        int stars, maxStars;
        Struct_800E0E98_Msg2 m1(0x11, &stars, &maxStars);
        ((Critter*)g_sim->playerCritter)->handleMessage(&m1);
        fn_800E168C_inline(mStars, stars, now);
        fn_800E168C_inline(mMaxStars, maxStars, now);
        int arrows, maxArrows;
        Struct_800E0E98_Msg2 m2(0x13, &arrows, &maxArrows);
        ((Critter*)g_sim->playerCritter)->handleMessage(&m2);
        fn_800E168C_inline(mArrows, arrows, now);
        fn_800E168C_inline(mMaxArrows, maxArrows, now);
        Struct_800E0E98_Msg1 m3(0x15, &mKeys);
        ((Critter*)g_sim->playerCritter)->handleMessage(&m3);
        fn_800E168C_inline(mVillagers, g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedInRealm, now);
        fn_800E168C_inline(mRelics, g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent, now);
        JackArmor* armor = g_jackArmor;
        if (armor) {
            mArmorType = armor->mArmorType;
            if (mArmorType == -1) {
                mArmorLevel = 0;
                mArmorHits = 0;
            } else {
                mArmorLevel = armor->mLevel;
                mArmorHits = armor->getHitsLeft();
            }
        } else {
            mArmorLevel = 0;
        }
        mHealthLevel = g_pMissionTracker->m_healthLevel;
        mHonorLevel = g_pMissionTracker->m_zenLevel;
        mHonorBoost = g_pMissionTracker->m_zenBoost[g_pMissionTracker->m_zenLevel];
        mHealthBoost = g_pMissionTracker->m_healthBoost[g_pMissionTracker->m_healthLevel];
        int sword;
        Struct_800E0E98_Msg1 m4(0x22, &sword);
        ((Critter*)g_sim->playerCritter)->handleMessage(&m4);
        fn_800E168C_inline(mSword, sword, now);
    }
}

void Hud::fn_800E1B30()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 43 of 342 instructions differ
    // (ours has 3 fewer), starting before the call to Hud::makeLetterbox.
    makeLetterbox();
    fn_800E1240();
    mVillagerIcon = findTexture("interface/hud_2/villager_icon.tif", 0);
    mGnomeIcon = findTexture("interface/hud_2/gnome_icon.tif", 0);
    mKidIcon = findTexture("interface/hud_2/kid_icon.tif", 0);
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
        mArmorBars[i] = findTexture(bars[i], 0);
    }
    for (i = 0; i < 12; i++) {
        mArmorGlows[i] = findTexture(glows[i], 0);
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
        mHealthFaces[i] = findTexture(healthFaces[i], 0);
        mHealthBacks[i] = findTexture(healthBacks[i], 0);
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
        mHonorFaces[i] = findTexture(honorFaces[i], 0);
        mHonorBacks[i] = findTexture(honorBacks[i], 0);
    }
    mStarIcon = findTexture("interface/hud_2/star_icon.tif", 0);
    mArrowIcon = findTexture("interface/hud_2/arrow_icon.tif", 0);
    mRelicIcon = findTexture("interface/hud_2/relic_icon.tif", 0);
    mKeyIcon = findTexture("interface/hud_2/key_icon.tif", 0);
    mHealthBar = findTexture("dynamichud/common/hud_health_bar_long.tif", 0);
    mHealthBarBack = findTexture("dynamichud/common/hud_health_bar_back_long.tif", 0);
    mHonorBar = findTexture("dynamichud/common/hud_honor_bar_long.tif", 0);
    mHonorBarBack = findTexture("dynamichud/common/hud_honor_bar_back_long.tif", 0);
    mHonorGlow = findTexture("dynamichud/common/hud_honor_icon_glow.tif", 0);
    mHealthGlow = findTexture("dynamichud/common/hud_jack_icon_glow_yellow.tif", 0);
    mSwords[0] = findTexture("interface/hud_2/hud_sword_default.tif", 0);
    mSwords[1] = findTexture("interface/hud_2/hud_sword_fire.tif", 0);
    mSwords[2] = findTexture("interface/hud_2/hud_sword_crystal.tif", 0);
    mSwords[3] = findTexture("interface/hud_2/hud_sword_ice.tif", 0);
    mSwords[4] = findTexture("interface/hud_2/hud_sword_lightning.tif", 0);
    mStarFont = (Font*)findFont("font/quagmiremedium32", 0);
    ELEM_ASSERT(462, mStarFont);
    mMeters->mHealthMin = 0.0f;
    if (g_sim) {
        Critter* p = (Critter*)g_sim->playerCritter;
        if (p && p->mSpecies) {
            mMeters->mHealthMax = p->mSpecies->mHitPoints;
        }
    }
    mMeters->mHonorMin = 0.0f;
    if (g_sim) {
        Critter* p = (Critter*)g_sim->playerCritter;
        if (p && p->mSpecies) {
            mMeters->mHonorMax = p->mSpecies->mMaxHonor;
        }
    }
    int relics = g_pMissionTracker ? g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent : 0;
    HudCounter& r = mRelics;
    r.unk0 = relics;
    r.unk4 = relics;
    r.unk8 = 0;
    int villagers = g_pMissionTracker ? g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedInRealm : 0;
    mVillagers.unk4 = villagers;
    mVillagers.unk0 = villagers;
    HudCounter& ref = mStars;
    ref.unk4 = 0;
    __typeof__(mArrows)& q = mArrows;
    q.unk0 = 0;
    q.unk4 = 0;
    q.unk8 = 0;
    mVillagers.unk8 = 0;
    ref.unk8 = 0;
    ref.unk0 = 0;
    fn_800E168C();
}

// 0x800E6A4C
// The deferred members defined before the draws
Hud::~Hud()
{
    if (mMeters) {
        delete mMeters;
        mMeters = 0;
    }
    delete mLetterbox;
    delete unk2DC;
    unk2DC = 0;
    mLetterbox = 0;
}

// 0x800E6B1C
void Hud::addSpinningIcon(int arg, const char* name)
{
    ScreenIcon* screenIcon = new ScreenIcon(0.0f, 0.0f, mIconSize, mIconSize, name, 0x12);
    screenIcon->mPicture.setCentre(mIconSize / 2, mIconSize / 2);
    fn_800E6C10(arg);
}

// 0x800E6C10
void Hud::fn_800E6C10(int arg)
{
}

// 0x800E6C14
void Hud::fn_800E6C14()
{
}

// 0x800E6C18
void Hud::showTotals()
{
    mTotalsShown = 1;
}

// 0x800E6C24
inline void formatText20(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x14, fmt, ap);
    va_end(ap);
    buf[0x13] = 0;
}

void Hud::fn_800E2088()
{
    // NON-MATCHING: 85 of 159 instructions differ (ours has 6 fewer), starting before the call to
    // selectFont.
    selectFont(mStarFont, &unk1DC[0].mColor);
    ScreenPoint at;
    at.unk0 = mRescueX;
    at.unk4 = mRescueY;
    FixedString<20> buf;
    int max = g_pMissionTracker->m_villagersHere;
    int n = g_pMissionTracker->m_rescuedInLevel + g_pMissionTracker->m_rescuedHere;
    if (max) {
        int pct = (int)floorf((float)n / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            n = max;
        }
        formatText20(buf.mText, "%2d / %2d (%d%%)", n, max, pct);
        fn_800E2980(unk1DC[0].mColor, at, buf.mText);
        flushImmediate();
    }
    ScreenPoint at2;
    at2.unk0 = mRelicX;
    at2.unk4 = mRelicY;
    FixedString<20> buf2;
    max = g_pMissionTracker->m_relicsHere;
    n = g_pMissionTracker->m_relicsFoundInLevel + g_pMissionTracker->m_relicsFoundHere;
    if (max) {
        int pct = (int)floorf((float)n / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            n = max;
        }
        formatText20(buf2.mText, "%2d / %2d (%d%%)", n, max, pct);
        fn_800E2980(unk1DC[0].mColor, at2, buf2.mText);
        flushImmediate();
    }
}

// 0x800E6CD8
inline void formatText12(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0xC, fmt, ap);
    va_end(ap);
    buf[0xB] = 0;
}

void Hud::fn_800E2304(void* tex, const ScreenPoint& at, const Vec4& color, int n, int max, float alpha)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 149 instructions differ
    // (ours has 5 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, alpha), tex, 0.0f, 0xC0000, 0);
    addRect(at.unk0, at.unk4, 64.0f, 64.0f);
    char buf[0xC];
    buf[0] = 0;
    if (max) {
        formatText12(buf, "%d / %d", n, max);
    } else {
        formatText12(buf, "%d", n);
    }
    {
        Vec4 c(0.0f, 0.0f, 0.0f, alpha);
        selectFont(mStarFont, &c);
    }
    Font* font = mStarFont;
    ScreenPoint p = at + mCounterTextAt;
    float w = font->getTextWidth(buf);
    drawText(1.0f, font, p + ScreenPoint(2.0f - w, -2.0f), (const char*)buf);
    flushImmediate();
    {
        Vec4 c(color.mX, color.mY, color.mZ, alpha);
        selectFont(mStarFont, &c);
    }
    font = mStarFont;
    p = at + mCounterTextAt;
    w = font->getTextWidth(buf);
    drawText(1.0f, font, p + ScreenPoint(-w, 0.0f), (const char*)buf);
    flushImmediate();
}

void Hud::fn_800E2544()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 138 of 272 instructions
    // differ (ours has 1 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTallyBackground, 0.0f, 0xC0000, 0);
    addRect(-320.0f, -240.0f, 640.0f, 480.0f);
    int has[4];
    memset(has, 0, sizeof(has));
    int i;
    for (i = 0; i < 4; i++) {
        for (unsigned int j = 0; j < 5; j++) {
            if ((*(g_pMissionTracker->m_missionsDone + i))[j]) {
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
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mRealmPictures[i], 0.0f, 0xC0000, 0);
            addRect(rects[i][0], rects[i][1], rects[i][2], rects[i][3]);
        }
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTallyBack, 0.0f, 0xC0000, 0);
    addRect(125.0f, -190.0f, 128.0f, 64.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTallyArrow, 0.0f, 0xC0000, 0);
    if (mTallyMission) {
        addRect(-75.0f, 0.0f, 120.0f, 70.0f);
    }
    if (mTallyMission != g_pMissionTracker->getMissionCount(mTallyRealm) - 1) {
        addRect(-75.0f, -217.0f, 120.0f, 70.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    }
    int k = (int)floorf(mRealmShown);
    float f = mRealmShown - k;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mSlideBar, 0.0f, 0xC0000, 0);
    float g = 1.0f - f;
    addRect((*(rects + k + 1))[0] * f + (*(rects + k))[0] * g, (*(rects + k + 1))[1] * f + rects[k][1] * g,
                rects[k + 1][2] * f + g * rects[k][2], rects[k + 1][3] * f + (*(rects + k))[3] * g);
    int villagers, maxVillagers, relics, maxRelics;
    g_pMissionTracker->fn_800951B0(mTallyRealm, mTallyMission, &villagers, &maxVillagers, &relics, &maxRelics);
    fn_800E2AD0(g_pMissionTracker->getNextMissionName(mTallyRealm, mTallyMission), villagers, maxVillagers, relics, maxRelics,
                g_pMissionTracker->m_missionsDone[mTallyRealm][mTallyMission]);
    flushImmediate();
}

void Hud::fn_800E2980(Vec4 color, ScreenPoint at, const char* s)
{
    // NON-MATCHING: 13 of 84 instructions differ, starting before the call to drawText.
    ScreenPoint shadow(2.0f, -2.0f);
    selectFont(mStarFont, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    ScreenPoint off(-mStarFont->getTextWidth(s) * 0.5f, 0.0f);
    drawText(1.0f, mStarFont, at + shadow + off, s);
    selectFont(mStarFont, &color);
    drawText(1.0f, mStarFont, at + off, s);
}

// 0x800E2AD0
void Hud::fn_800E2AD0(const char* name, int villagers, int maxVillagers, int relics,
                                 int maxRelics, int done)
{
    Vec4 color = unk1DC[0].mColor;
    if (done && villagers != -1) {
        char rescues[40];
        char relicsText[40];
        sprintf(rescues, "Rescues: %d/%d", villagers, maxVillagers);
        sprintf(relicsText, "Relics: %d/%d", relics, maxRelics);
        ScreenPoint at(0.0f, -50.0f);
        fn_800E2980(color, at, name);
        ScreenPoint at2(0.0f, -85.0f);
        fn_800E2980(color, at2, rescues);
        ScreenPoint at3(0.0f, -120.0f);
        fn_800E2980(color, at3, relicsText);
    } else {
        if (!done) {
            color = Vec4(0.5f, 0.5f, 0.0f, 1.0f);
        }
        ScreenPoint at(0.0f, -85.0f);
        fn_800E2980(color, at, name);
    }
    flushImmediate();
}

static inline float fn_800E0E98_inline(int t)
{
    float f = t;
    if (f < g_counterFadeInTime) {
        return f / g_counterFadeInTime;
    }
    if (f - g_counterFadeInTime < g_counterShowTime) {
        return 1.0f;
    }
    float g = f - (g_counterFadeInTime + g_counterShowTime);
    if (g < g_counterFadeOutTime) {
        return 1.0f - g / g_counterFadeOutTime;
    }
    return 0.0f;
}

// 0x800E6D8C
void Hud::drawKeys(int count)
{
    float step = 35.0f;
    float x = mKeysAt.unk0;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mKeyIcon, 0.0f, 0xC0000, 0);
    float y = mKeysAt.unk4;
    for (int i = 0; i < count; i++) {
        addRect(x, y, 64.0f, 64.0f);
        x += step;
    }
    flushImmediate();
}

// 0x800E6E4C
inline void formatText6(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 6, fmt, ap);
    va_end(ap);
    buf[5] = 0;
}

// How far a HUD element has slid in (none when they don't slide)
static inline ScreenPoint fn_800E2D44_inline(const ScreenPoint& d, float a)
{
    if (g_countersSlide) {
        return ScreenPoint(d.unk0 * (float)(1.0 - a), d.unk4 * (float)(1.0 - a));
    }
    return ScreenPoint(0.0f, 0.0f);
}

void Hud::fn_800E2D44()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 266 of 872 instructions differ (ours has 6 more), starting before the call to
    // getTaskManager.
    int now = getTaskManager()->mFrame;
    fn_800E168C();
    if (g_bigFPS.getValue()) {
        Vec4 c;
        if (g_fps < 59.0f) {
            c.set(1.0f, 0.25f, 0.25f, 1.0f);
        } else {
            c.set(0.5f, 1.0f, 0.5f, 1.0f);
        }
        selectFont(mStarFont, &c);
        ScreenPoint at(190.0f, -150.0f);
        char buf[6];
        buf[0] = 0;
        formatText6(buf, "%f FPS", g_fps);
        drawText(1.0f, mStarFont, at, (const char*)buf);
    }
    float a = fn_800E0E98_inline(now - mStars.unk8);
    float b = fn_800E0E98_inline(now - mMaxStars.unk8);
    if (a < b) {
        a = b;
    }
    float alpha;
    if (g_countersFade) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    ScreenPoint off = fn_800E2D44_inline(mSlideFrom, a);
    {
        ScreenPoint at(off.unk0 + mStarsAt.unk0, mStarsAt.unk4 + off.unk4);
        fn_800E2304(mStarIcon, at, unk1DC[0].mColor, mStars.unk0, mMaxStars.unk0, alpha);
    }
    a = fn_800E0E98_inline(now - mArrows.unk8);
    b = fn_800E0E98_inline(now - mMaxArrows.unk8);
    if (a < b) {
        a = b;
    }
    if (g_countersFade) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk260, a);
    {
        ScreenPoint at(off.unk0 + mArrowsAt.unk0, mArrowsAt.unk4 + off.unk4);
        fn_800E2304(mArrowIcon, at, unk1DC[0].mColor, mArrows.unk0, mMaxArrows.unk0, alpha);
    }
    a = fn_800E0E98_inline(now - mRelics.unk8);
    if (g_countersFade) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk268, a);
    {
        ScreenPoint at(off.unk0 + mRelicsAt.unk0, mRelicsAt.unk4 + off.unk4);
        fn_800E2304(mRelicIcon, at, unk1DC[1].mColor, mRelics.unk0, 0, alpha);
    }
    void* villager;
    switch (mWorld) {
    case 0:
        villager = mVillagerIcon;
        break;
    case 1:
        villager = mGnomeIcon;
        break;
    case 2:
        villager = mKidIcon;
        break;
    }
    a = fn_800E0E98_inline(now - mVillagers.unk8);
    b = fn_800E0E98_inline(now - mHealth.unk8);
    if (a < b) {
        a = b;
    }
    if (g_countersFade) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk270, a);
    {
        ScreenPoint at(off.unk0 + mVillagersAt.unk0, mVillagersAt.unk4 + off.unk4);
        fn_800E2304(villager, at, unk1DC[2].mColor, mVillagers.unk0, 0, alpha);
    }
    drawKeys(mKeys);
    ScreenPoint pos;
    pos.unk0 = mMetersAt.unk0;
    pos.unk4 = mMetersAt.unk4;
    ScreenPoint size;
    size.unk0 = unk220.unk0;
    size.unk4 = unk220.unk4;
    fn_800E3ACC(mMeters->mHealth, mMeters->mHealthMax, g_healthBarStart, g_healthBarPerPoint, mHealthFaces[mHealthLevel], mHealthBacks[mHealthLevel], mHealthBar,
                pos, size);
    fn_800E3ACC(mMeters->mHonor, mMeters->mHonorMax, g_honorBarStart, g_honorBarPerPoint, mHonorFaces[mHonorLevel], mHonorBacks[mHonorLevel], mHonorBar,
                pos, size);
    if (mMeters->mHealth / (mMeters->mHealthMax * mHealthBoost) < mHealthDangerLevel) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mHealthGlow, 0.0f, 0xC0000, 0);
        addRect(mMetersAt.unk0, mMetersAt.unk4, unk220.unk0, unk220.unk4);
    }
    if (mMeters->mHonorMax * mHonorBoost == mMeters->mHonor) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mHonorGlow, 0.0f, 0xC0000, 0);
        addRect(mMetersAt.unk0, mMetersAt.unk4, unk220.unk0, unk220.unk4);
    }
    if (mArmorType != -1) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mArmorBars[armorBarFor(mArmorType)], 0.0f, 0xC0000, 0);
        addRect(mArmorAt.unk0, mArmorAt.unk4, unk230.unk0, unk230.unk4);
        if (mArmorHits > 0) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mArmorGlows[mArmorHits - 1], 0.0f, 0xC0000, 0);
            addRect(mArmorAt.unk0, mArmorAt.unk4, unk230.unk0, unk230.unk4);
        }
    }
    a = fn_800E0E98_inline(now - mSword.unk8);
    if (g_countersFade) {
        alpha = a;
    } else {
        alpha = 1.0f;
    }
    off = fn_800E2D44_inline(unk298, a);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, alpha), mSwords[mSword.unk0], 0.0f, 0xC0000, 0);
    addRect(mSwordAt.unk0 + off.unk0, mSwordAt.unk4 + off.unk4, unk290.unk0, unk290.unk4);
    fn_800E7750();
    if (mBossMeterCount) {
        if (fabs(mBossMeters[1].unk0) < 0.001f) {
            fn_800E5E3C(mBossMeters[0].unk0, mBossNames[0].mText);
        } else if (fabs(mBossMeters[0].unk0) < 0.001f) {
            fn_800E5E3C(mBossMeters[1].unk0, mBossNames[1].mText);
        } else {
            fn_800E5FFC(mBossMeters[0].unk0, mBossMeters[1].unk0, mBossNames[0].mText, mBossNames[1].mText);
        }
    }
    flushImmediate();
}

// 0x800E6F00
void Hud::showScreen(int type)
{
    void* tex;
    switch (type) {
    case 1:
        tex = mScreens;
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

void Hud::fn_800E3ACC(float cur, float max, float start, float scale, void* face, void* back,
                                 void* bar, ScreenPoint at, ScreenPoint size)
{
    // NON-MATCHING: 8 of 89 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), back, 0.0f, 0xC0000, 0);
    addRect(at.unk0, at.unk4, size.unk0, size.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), bar, 0.0f, 0xC0000, 0);
    addRect(size.unk0 * start + at.unk0, at.unk4, (int)(size.unk0 * cur * scale), size.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), face, 0.0f, 0xC0000, 0);
    addRect(at.unk0, at.unk4, size.unk0, size.unk4);
}

// 0x800E3C30
void Hud::showCounters()
{
    int now = getTaskManager()->mFrame;
    mStars.unk8 = (int)((float)now - g_counterFadeInTime);
    mMaxStars.unk8 = (int)((float)now - g_counterFadeInTime);
    mArrows.unk8 = (int)((float)now - g_counterFadeInTime);
    mMaxArrows.unk8 = (int)((float)now - g_counterFadeInTime);
    mVillagers.unk8 = (int)((float)now - g_counterFadeInTime);
    mHealth.unk8 = (int)((float)now - g_counterFadeInTime);
    mRelics.unk8 = (int)((float)now - g_counterFadeInTime);
    mSword.unk8 = (int)((float)now - g_counterFadeInTime);
}

// Shows a counter again: from now if it had faded out, else from the end of its fade in
static inline void fn_800E3CC0_inline(HudCounter& c)
{
    int now = getTaskManager()->mFrame;
    if (fn_800E0E98_inline(now - c.unk8) < 0.01f) {
        c.unk8 = now;
    } else {
        c.unk8 = (int)((float)now - g_counterFadeInTime);
    }
}

// 0x800E3CC0
void Hud::showCountersAgain()
{
    fn_800E3CC0_inline(mStars);
    fn_800E3CC0_inline(mMaxStars);
    fn_800E3CC0_inline(mArrows);
    fn_800E3CC0_inline(mMaxArrows);
    fn_800E3CC0_inline(mVillagers);
    fn_800E3CC0_inline(mHealth);
    fn_800E3CC0_inline(mRelics);
    fn_800E3CC0_inline(mSword);
}

// Fades a counter out: at once if it is not fully shown, else from the end of its stay
static inline void fn_800E4488_inline(HudCounter& c)
{
    int now = getTaskManager()->mFrame;
    if (fn_800E0E98_inline(now - c.unk8) > 0.99f) {
        c.unk8 = (int)((float)now - (g_counterFadeInTime + g_counterShowTime));
    } else {
        c.unk8 = (int)((float)now - (g_counterFadeInTime + g_counterFadeOutTime + g_counterShowTime));
    }
}

// 0x800E4488
void Hud::fadeOutCounters()
{
    fn_800E4488_inline(mStars);
    fn_800E4488_inline(mMaxStars);
    fn_800E4488_inline(mArrows);
    fn_800E4488_inline(mMaxArrows);
    fn_800E4488_inline(mVillagers);
    fn_800E4488_inline(mHealth);
    fn_800E4488_inline(mRelics);
    fn_800E4488_inline(mSword);
}

// Darkens the part of the screen outside a safe area (each test drew its own frame)
void fn_800E4F10()
{
    // NON-MATCHING: 53 of 202 instructions differ, starting before the call to setImmediateMaterial.
    if (g_tvSafeTitle.getValue()) {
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
    if (g_tvSafeAction.getValue()) {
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
    if (g_tvSafeXbox.getValue()) {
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
    // (ours has 2 more), starting before the call to setMusicVolume.
    float sound = g_options.mSoundVolume;
    float music = g_options.mMusicVolume;
    setMusicVolume(0.0f, &g_options);
    setSoundVolume(0.0f, &g_options);
    stopAllSounds();
    stopMusic(0.0f);
    while (streaming::queueLength()) {
        TaskManager* s = getTaskManager();
        s->advance(s->mFrame + 1, 1.0f);
    }
    MovieParams ctx;
    ctx.mPos.unk0 = 0.0f;
    ctx.mMemory = g_defaultPool;
    ctx.mPos.unk4 = 0.0f;
    ctx.mScale.unk0 = 1.0f;
    ctx.mScale.unk4 = 1.0f;
    fn_8014FBB8(&ctx, name);
    ScreenPoint screen = *(const ScreenPoint*)getScreenSizeFloats();
    if (screen.unk4 == 0.0f) {
        return;
    }
    float aspect = screen.unk0 / screen.unk4;
    ScreenPoint size(getMovieWidth(&ctx), getMovieHeight(&ctx));
    if (size.unk4 < 1.0f) {
        return;
    }
    ScreenPoint pos;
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
    ctx.mScale = ScreenPoint(scale, scale);
    ctx.mPos = pos;
    while (isMoviePlaying(&ctx)) {
        if (!isDiscOK()) {
            showDiscError();
            continue;
        }
        TaskManager* s = getTaskManager();
        s->advance(s->mFrame + 1, 1.0f);
        updateMovie(&ctx);
        PadState* pad = getPad(g_playerPad);
        if (fn_800E5238_inline(pad, 8) || fn_800E5238_inline(pad, 7) || fn_800E5238_inline(pad, 0)) {
            closeMovie(&ctx);
            break;
        }
    }
    setMusicVolume(music, &g_options);
    setSoundVolume(sound, &g_options);
}

void Hud::fn_800E553C(const char* msg)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 43 of 111 instructions differ
    // (ours has 1 fewer), starting before the call to selectFont.
    float lineHeight = 48.0f;
    if (mStarFont) {
        selectFont(mStarFont, &unk1DC[0].mColor);
    } else {
        selectFont((Font*)findFont("font/quagmiremedium32", 0), tempPtr(Vec4(1.0f, 0.0f, 0.0f, 1.0f)));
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
            ScreenPoint at;
            at.unk0 = -w * 0.5f;
            at.unk4 = y;
            drawText(1.0f, mStarFont, at, line);
            y -= lineHeight;
            if (!*e) {
                break;
            }
            msg = e + 1;
        } while (msg);
    }
    flushImmediate();
}

// 0x800E56F8
void Hud::makeLetterbox()
{
    Size2D size = getScreenSize();
    float height = (size.mHeight - size.mWidth * 0.5405405f) * 0.5f + 1.0f;
    if (!mLetterbox) {
        mLetterbox = new ScreenPicture(-size.mWidth * 0.5f, size.mHeight * 0.5f, size.mWidth, height, "interface/hud/letterbox_upper.tif", 0);
    }
    if (!unk2DC) {
        unk2DC = new ScreenPicture(-size.mWidth * 0.5f, -size.mHeight * 0.5f - height, size.mWidth, height, "interface/hud/letterbox_lower.tif", 0);
    }
}

// 0x800E57E8
void Hud::moveLetterbox()
{
    Size2D size = getScreenSize();
    float height = (size.mHeight - size.mWidth * 0.5405405f) * 0.5f + 1.0f;
    mLetterbox->resize(size.mWidth, height);
    unk2DC->resize(size.mWidth, height);
    float speed;
    if (mLetterboxOn) {
        speed = 8.533334f;
    } else {
        speed = -8.533334f;
    }
    float top = size.mHeight * 0.5f;
    float y0 = mLetterbox->mY - speed;
    float lo;
    if (y0 > top - height) {
        if (y0 < top) {
            lo = y0;
        } else {
            lo = top;
        }
    } else {
        lo = top - height;
    }
    float y1 = unk2DC->mY + speed;
    float bottom = -size.mHeight * 0.5f;
    float hi;
    if (y1 > bottom - height) {
        if (y1 < bottom) {
            hi = y1;
        } else {
            hi = bottom;
        }
    } else {
        hi = bottom - height;
    }
    float dist = (mLetterbox->mY - lo) - 1.0f;
    mLetterbox->moveTo(-size.mWidth * 0.5f, lo + 1.0f);
    unk2DC->moveTo(-size.mWidth * 0.5f, hi - 1.0f);
    mMetersAt += ScreenPoint(0.0f, -dist);
    mArmorAt += ScreenPoint(0.0f, -dist);
    mStarsAt += ScreenPoint(0.0f, -dist);
    mArrowsAt += ScreenPoint(0.0f, -dist);
    mRelicsAt += ScreenPoint(0.0f, -dist);
    mVillagersAt += ScreenPoint(0.0f, -dist);
    mKeysAt += ScreenPoint(0.0f, -dist);
    mSwordAt += ScreenPoint(0.0f, -dist);
    mBossMeterAt += ScreenPoint(0.0f, dist);
    mTwoBossMetersAt += ScreenPoint(0.0f, dist);
    unk2B0 += ScreenPoint(0.0f, dist);
}

// 0x800E7084
void Hud::deleteLetterbox()
{
    flushImmediate();
    fn_80169674();
    delete unk2DC;
    delete mLetterbox;
    unk2DC = 0;
    mLetterbox = 0;
}

// 0x800E5B04
void Hud::startTally()
{
    mTallyShown = 1;
    deleteLetterbox();
    mTallyBackground = findTexture("advtally/adventure_tally_bg.tif", 0);
    mRealmPictures[0] = findTexture("advtally/village_thumb.tif", 0);
    mRealmPictures[1] = findTexture("advtally/grove_thumb.tif", 0);
    mRealmPictures[2] = findTexture("advtally/cave_thumb.tif", 0);
    mRealmPictures[3] = findTexture("advtally/city_thumb.tif", 0);
    mSlideBar = findTexture("advtally/slidebar_alpha.tif", 0);
    mTallyArrow = findTexture("advtally/highlight_arrow.tif", 0);
    mTallyBack = findTexture("advtally/back_blue.tif", 0);
    mStarFont = (Font*)findFont("font/quagmiremedium32", 0);
    mTallyRealm = g_pMissionTracker->m_whichRealm;
    mTallyMission = g_pMissionTracker->m_mission;
    if (mTallyMission < 0) {
        mTallyMission = 0;
    }
    if (mTallyRealm < 0) {
        mTallyRealm = 0;
    }
    mRealmShown = mTallyRealm;
}

// 0x800E7110
void Hud::endTally()
{
    mTallyShown = 0;
    flushImmediate();
    fn_80169674();
    makeLetterbox();
    mTallyBackground = 0;
    mRealmPictures[0] = 0;
    mRealmPictures[1] = 0;
    mRealmPictures[2] = 0;
    mRealmPictures[3] = 0;
    mSlideBar = 0;
    mTallyArrow = 0;
    mTallyBack = 0;
    fn_800E1B30();
    showCounters();
}

static int s_sticksPushed[3];  // the sticks are pushed

void Hud::fn_800E5CA8()
{
    // NON-MATCHING: 24 of 101 instructions differ, starting before the call to getPad.
    PadState* pad = getPad(g_playerPad);
    float dead = 0.05f;
    for (int i = 0; i < 3; i++) {
        if (s_sticksPushed[i]) {
            if (pad->mAxes[i].mX >= -dead && pad->mAxes[i].mX <= dead && pad->mAxes[i].mY >= -dead &&
                pad->mAxes[i].mY <= dead) {
                s_sticksPushed[i] = 0;
            }
        } else {
            if (pad->mAxes[i].mX < -dead) {
                s_sticksPushed[i] = 1;
                previousTallyRealm();
            } else if (pad->mAxes[i].mX > dead) {
                s_sticksPushed[i] = 1;
                nextTallyRealm();
            } else if (pad->mAxes[i].mY < -dead) {
                s_sticksPushed[i] = 1;
                nextTallyMission();
            } else if (pad->mAxes[i].mY > dead) {
                s_sticksPushed[i] = 1;
                previousTallyMission();
            }
        }
    }
    float cur = mRealmShown;
    float target = mTallyRealm;
    if (!(fabsf(cur - target) < 0.08f)) {
        if (cur > target) {
            target = cur - 0.08f;
        } else {
            target = cur + 0.08f;
        }
    }
    mRealmShown = target;
}

// 0x800E7180
void Hud::previousTallyRealm()
{
    int i = mTallyRealm - 1;
    if (i < 0) {
        i = 0;
    }
    mTallyRealm = i;
    mTallyMission = 0;
}

// 0x800E71A0
void Hud::nextTallyRealm()
{
    int i = mTallyRealm + 1;
    if (i > 3) {
        i = 3;
    }
    mTallyRealm = i;
    mTallyMission = 0;
}

// 0x800E71C4
void Hud::previousTallyMission()
{
    int i = mTallyMission - 1;
    if (i < 0) {
        i = 0;
    }
    mTallyMission = i;
}

// 0x800E71DC
void Hud::nextTallyMission()
{
    int count = g_pMissionTracker->getMissionCount(mTallyRealm);
    int i = mTallyMission + 1;
    if (i > count - 1) {
        i = count - 1;
    }
    mTallyMission = i;
}

void Hud::fn_800E5E3C(float v, const char* name)
{
    // NON-MATCHING: 10 of 112 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBack, 0.0f, 0xC0000, 0);
    addRect(mBossMeterAt.unk0, mBossMeterAt.unk4, 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBar, 0.0f, 0xC0000, 0);
    addRect(mBossMeterAt.unk0 + 14.25, mBossMeterAt.unk4, v * 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterFace, 0.0f, 0xC0000, 0);
    addRect(mBossMeterAt.unk0, mBossMeterAt.unk4, 128.0f, 32.0f);
    {
        Vec4 c(0.0f, 0.0f, 0.0f, 1.0f);
        selectFont(mStarFont, &c);
    }
    ScreenPoint off(1.0f, -1.0f);
    drawText(0.5f, mStarFont, mBossMeterAt + off, name);
    selectFont(mStarFont, &unk1DC[0].mColor);
    drawText(0.5f, mStarFont, mBossMeterAt, name);
    flushImmediate();
}

void Hud::fn_800E5FFC(float v0, float v1, const char* name0, const char* name1)
{
    // NON-MATCHING: 17 of 157 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBack, 0.0f, 0xC0000, 0);
    addRect(mTwoBossMetersAt.unk0, mTwoBossMetersAt.unk4, 128.0f, 32.0f);
    addRect(unk2B0.unk0, unk2B0.unk4, 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBar, 0.0f, 0xC0000, 0);
    addRect(mTwoBossMetersAt.unk0 + 14.25, mTwoBossMetersAt.unk4, v0 * 128.0f, 32.0f);
    addRect(unk2B0.unk0 + 14.25, unk2B0.unk4, v1 * 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterFace, 0.0f, 0xC0000, 0);
    addRect(mTwoBossMetersAt.unk0, mTwoBossMetersAt.unk4, 128.0f, 32.0f);
    addRect(unk2B0.unk0, unk2B0.unk4, 128.0f, 32.0f);
    {
        Vec4 c(0.0f, 0.0f, 0.0f, 1.0f);
        selectFont(mStarFont, &c);
    }
    ScreenPoint off(1.0f, -1.0f);
    drawText(0.5f, mStarFont, mTwoBossMetersAt + off, name0);
    drawText(0.5f, mStarFont, unk2B0 + off, name1);
    selectFont(mStarFont, &unk1DC[0].mColor);
    drawText(0.5f, mStarFont, mTwoBossMetersAt, name0);
    drawText(0.5f, mStarFont, unk2B0, name1);
    flushImmediate();
}

// 0x800E6FA0
void Hud::draw()
{
    fn_800E4F10();
    if (mTotalsShown) {
        fn_800E2088();
    } else if (mTallyShown) {
        fn_800E2544();
    } else if (g_renderUI.getValue() && mShown) {
        fn_800E2D44();
    }
}

// 0x800E7020
void Hud::update()
{
    moveLetterbox();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x800E722C
void Hud::setBossMeter(int bossNum, float value)
{
    ELEM_ASSERT(1611, (bossNum<2)&&(bossNum>=0));
    mBossMeters[bossNum].unk0 = value;
    if (!(0.0f == mBossMeters[0].unk0 && (*(mBossMeters + 1)).unk0 == 0.0f) && !mBossMeterCount) {
        mBossMeterBack = findTexture("dynamichud/boss_meter/boss_meter_back.tif", 0);
        mBossMeterFace = findTexture("dynamichud/boss_meter/boss_meter_face.tif", 0);
        mBossMeterBar = findTexture("dynamichud/boss_meter/boss_meter_bar.tif", 0);
        mBossMeterCount = 1;
    } else if (fabsf(mBossMeters[0].unk0) < 0.001f && fabsf(mBossMeters[1].unk0) < 0.001f && mBossMeterCount) {
        mBossMeterCount = 0;
    }
}

// 0x800E7360
void Hud::setBossName(int bossNum, const char* name)
{
    ELEM_ASSERT(1642, (bossNum<2)&&(bossNum>=0));
    mBossNames[bossNum] = name;
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

inline void* findFont(const char* name, ResourceSet* a)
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

SettingHandle g_renderUI("render/ui ", 1, 0, 2, (void (*)(int))0);
SettingHandle g_bigFPS("debug/Big FPS ", 0, 0, 2, (void (*)(int))0);
SettingHandle g_tvSafeAction("debug/TV Safe (action) ", 0, 0, 2, (void (*)(int))0);
SettingHandle g_tvSafeTitle("debug/TV Safe (title) ", 0, 0, 2, (void (*)(int))0);
SettingHandle g_tvSafeXbox("debug/TV Safe (xbox) ", 0, 0, 2, (void (*)(int))0);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEEB4 = 0;
int lbl_803BEEB8 = 0;
int lbl_803BEEBC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
