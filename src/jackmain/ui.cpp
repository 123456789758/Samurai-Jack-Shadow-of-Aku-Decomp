#line 2 "c:/ad/jack/src/jackmain/ui.cpp"
// The HUD (jackmain/ui.h). The names are made up; the functions whose purpose is unknown keep their
// address names.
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
void buildPages();  // (jackmain/frontend.cpp)
int isDiscOK();  // whether the disc is fine (jackmain/game.cpp)
void showDiscError();  // the disc error messages (jackmain/game.cpp)
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a textured rectangle
void addRect(float left, float top, float width, float height, float uMin, float uMax, float vMin, float vMax);
void flushImmediate();  // draws the batch
void freeTextureObjects();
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
int openMovie(const MovieParams* ctx, const char* name);  // opens a movie
float getMovieWidth(const MovieParams* ctx);  // its width
float getMovieHeight(const MovieParams* ctx);  // its height
void closeMovie(const MovieParams* ctx);  // stops it
bool isMoviePlaying(const MovieParams* ctx);  // whether it is playing
void updateMovie(const MovieParams* ctx);  // shows its next frame

inline void* findTexture(const char* name, ResourceSet* set);  // a texture (defined at the end)
inline void* findFont(const char* name, ResourceSet* set);  // a font

// Messages that ask the player for values
struct HudQuestion {
    HudQuestion(int type) : mType(type), unk4(0) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
};

// One value (0x15 keys, 0x22 the sword)
struct HudQuestion1 : public HudQuestion {
    HudQuestion1(int type, int* out) : HudQuestion(type), mAnswer(out) {}

    /* 0x08 */ int* mAnswer;
};

// A value and its most (0x11 stars, 0x13 arrows)
struct HudQuestion2 : public HudQuestion {
    HudQuestion2(int type, int* out1, int* out2) : HudQuestion(type), unk8(0), mAnswer1(out1), mAnswer2(out2) {}

    /* 0x08 */ int unk8;
    /* 0x0C */ int* mAnswer1;
    /* 0x10 */ int* mAnswer2;
};

// Draws a string with a font, returning where it ends
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T text) NAMED_RETURN(r)
{
    NAMED_RETURN_DECL(ScreenPoint, r)
    Vec pos(at.mX, at.mY, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T cur = text; *cur; cur++) {
        const Glyph& glyph = font->getGlyph(*cur);
        drawGlyph(glyph, pos, up, right);
        pos.mX = scale * glyph.mAdvance + pos.mX;
    }
    r.mX = pos.mX;
    r.mY = pos.mY;
    NAMED_RETURN_END(r)
}

// How visible a counter is, t frames after it changed: it fades in, stays, then fades out
static inline float counterAlpha(int t);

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

// 0x800E0E98
Hud::Hud() : Task(getMainScheduler(), 3), mMeters(0), mBossMeterCount(0)
{
    // NON-MATCHING: 76 of 234 instructions differ (ours has 22 fewer), starting before the call to
    // getMainScheduler.
    mShown = 1;
    mTotalsShown = 0;
    mTallyShown = 0;
    mLetterboxOn = 0;
    mLetterboxUpper = 0;
    mLetterboxLower = 0;
    unk370 = 1;
    ConfigTable table("uiSettings");
    mIconVelocity = table.getFloat("iconVelocity", 6.0f);
    mIconSize = table.getInt("iconSize", 64);
    mHealthDangerLevel = table.getFloat("healthDangerLevel", 0.0f);
    table.setGlobalTable("uiSettings.hud");
    mMeters = new HudMeters(table);
    table.descend("bar");
    Vec4 color(1.0f, 1.0f, 0.0f, 1.0f);
    mCounterColors[2].mIntensity = 1.0f;
    mCounterColors[0].mColor = color;
    mCounterColors[0].mIntensity = 1.0f;
    mCounterColors[1].mColor = color;
    mCounterColors[1].mIntensity = 1.0f;
    mCounterColors[2].mColor = color;
    layOut();
    mWorld = 0;
    unk368 = 0;
    mHealthLevel = 0;
    mHonorLevel = 0;
    mStars.set(0);
    mMaxStars.set(50);
    mArrows.set(0);
    mMaxArrows.set(50);
    mVillagers.set(0);
    mHealth.set(30);
    int relics = g_pMissionTracker ? g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent : 0;
    mRelics.set(relics);
    mSword.set(0);
    makeLetterbox();
    mBossMeters[1].mValue = 0.0f;
    mBossMeters[0].mValue = 0.0f;
    strlcpy(mBossNames[0].mText, "", 0x50);
    strlcpy(mBossNames[1].mText, "", 0x50);
    buildPages();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x800E1240
void Hud::layOut()
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 188 of 275
    // instructions differ (ours has 3 fewer), starting before the call to __14Class_800FBE84PCc.
    float left = -330.0f;
    mMetersAt = ScreenPoint(left, 110.0f);
    mMetersSize = ScreenPoint(512.0f, 128.0f);
    mArmorAt = ScreenPoint(left + 117.0f, 157.0f);
    mArmorSize = ScreenPoint(256.0f, 64.0f);
    float centerX = 216.0f;
    float centerY = 150.0f;
    float stepY = 90.0f;
    float stepX = 120.0f;
    mStarsAt = ScreenPoint(centerX, centerY - stepY);
    mArrowsAt = ScreenPoint(centerX, centerY - 2.0f * stepY);
    mRelicsAt = ScreenPoint(centerX, centerY);
    mVillagersAt = ScreenPoint(centerX - stepX, centerY);
    mSlideFrom = ScreenPoint(stepX, 0.0f);
    mArrowsSlide = ScreenPoint(120.0f, 0.0f);
    mRelicsSlide = ScreenPoint(0.0f, 80.0f);
    mVillagersSlide = ScreenPoint(0.0f, 80.0f);
    mCounterTextAt = ScreenPoint(35.0f, 8.0f);
    mKeysAt = ScreenPoint(-290.0f, 50.0f);
    mSwordAt = ScreenPoint(-290.0f, -10.0f);
    mSwordSize = ScreenPoint(64.0f, 64.0f);
    mSwordSlide = ScreenPoint(-120.0f, 0.0f);
    mBossMeterAt = ScreenPoint(0.0f, -200.0f);
    mTwoBossMetersAt = ScreenPoint(-100.0f, -200.0f);
    mSecondBossMeterAt = ScreenPoint(100.0f, -200.0f);
    mScale = 0.55f;
    unk2BC = 1.0f;
    unk2C0 = 1.0f;
    mMetersSize.mX *= mScale;
    mMetersSize.mY *= mScale;
    mArmorSize.mX *= mScale;
    mArmorSize.mY *= mScale;
    ConfigTable table("uiSettings");
    mRescueX = table.getFloat("rescueX", 75.0f);
    mRescueY = table.getFloat("rescueY", 78.0f);
    mRelicX = table.getFloat("relicX", 75.0f);
    mRelicY = table.getFloat("relicY", 24.0f);
    mLetterboxOn = 0;
    Size2D size = getScreenSize();
    float barHeight = (size.mHeight - size.mWidth * 0.5405405f) * 0.5f + 1.0f;
    if (mLetterboxUpper) {
        mLetterboxUpper->mX = -size.mWidth * 0.5f;
        mLetterboxUpper->mY = size.mHeight * 0.5f;
    }
    if (mLetterboxLower) {
        mLetterboxLower->mX = -size.mWidth * 0.5f;
        mLetterboxLower->mY = -size.mHeight * 0.5f - barHeight;
    }
}

// Sets a counter, noting when it changed
static inline void updateCounter(HudCounter& counter, int value, int now)
{
    counter.mPrevious = counter.mValue;
    counter.mValue = value;
    if (value != counter.mPrevious) {
        counter.mFadeStart = (int)((float)now - g_counterFadeInTime);
    }
}

// 0x800E168C
void Hud::readValues()
{
    // NON-MATCHING: register allocation differs.
    int now = getTaskManager()->mFrame;
    if (g_sim && g_sim->playerCritter) {
        mMeters->mHealth = ((Critter*)g_sim->playerCritter)->mHealth;
        mMeters->mHonor = ((Critter*)g_sim->playerCritter)->mHonor;
        int stars, maxStars;
        HudQuestion2 starsQuery(0x11, &stars, &maxStars);
        ((Critter*)g_sim->playerCritter)->handleMessage(&starsQuery);
        updateCounter(mStars, stars, now);
        updateCounter(mMaxStars, maxStars, now);
        int arrows, maxArrows;
        HudQuestion2 arrowsQuery(0x13, &arrows, &maxArrows);
        ((Critter*)g_sim->playerCritter)->handleMessage(&arrowsQuery);
        updateCounter(mArrows, arrows, now);
        updateCounter(mMaxArrows, maxArrows, now);
        HudQuestion1 keysQuery(0x15, &mKeys);
        ((Critter*)g_sim->playerCritter)->handleMessage(&keysQuery);
        updateCounter(mVillagers, g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedInRealm, now);
        updateCounter(mRelics, g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent, now);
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
        HudQuestion1 swordQuery(0x22, &sword);
        ((Critter*)g_sim->playerCritter)->handleMessage(&swordQuery);
        updateCounter(mSword, sword, now);
    }
}

// 0x800E1B30
void Hud::loadTextures()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 43 of 342 instructions differ
    // (ours has 3 fewer), starting before the call to Hud::makeLetterbox.
    makeLetterbox();
    layOut();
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
        Critter* player = (Critter*)g_sim->playerCritter;
        if (player && player->mSpecies) {
            mMeters->mHealthMax = player->mSpecies->mHitPoints;
        }
    }
    mMeters->mHonorMin = 0.0f;
    if (g_sim) {
        Critter* player = (Critter*)g_sim->playerCritter;
        if (player && player->mSpecies) {
            mMeters->mHonorMax = player->mSpecies->mMaxHonor;
        }
    }
    int relics = g_pMissionTracker ? g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent : 0;
    HudCounter& relicCounter = mRelics;
    relicCounter.mValue = relics;
    relicCounter.mPrevious = relics;
    relicCounter.mFadeStart = 0;
    int villagers = g_pMissionTracker ? g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedInRealm : 0;
    mVillagers.mPrevious = villagers;
    mVillagers.mValue = villagers;
    HudCounter& ref = mStars;
    ref.mPrevious = 0;
    __typeof__(mArrows)& q = mArrows;
    q.mValue = 0;
    q.mPrevious = 0;
    q.mFadeStart = 0;
    mVillagers.mFadeStart = 0;
    ref.mFadeStart = 0;
    ref.mValue = 0;
    readValues();
}

// 0x800E6A4C
// The deferred members defined before the draws
Hud::~Hud()
{
    if (mMeters) {
        delete mMeters;
        mMeters = 0;
    }
    delete mLetterboxUpper;
    delete mLetterboxLower;
    mLetterboxLower = 0;
    mLetterboxUpper = 0;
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
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x14, fmt, args);
    va_end(args);
    buf[0x13] = 0;
}

// 0x800E2088
void Hud::drawTotals()
{
    // NON-MATCHING: 85 of 159 instructions differ (ours has 6 fewer), starting before the call to
    // selectFont.
    selectFont(mStarFont, &mCounterColors[0].mColor);
    ScreenPoint at;
    at.mX = mRescueX;
    at.mY = mRescueY;
    FixedString<20> buf;
    int max = g_pMissionTracker->m_villagersHere;
    int rescued = g_pMissionTracker->m_rescuedInLevel + g_pMissionTracker->m_rescuedHere;
    if (max) {
        int pct = (int)floorf((float)rescued / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            rescued = max;
        }
        formatText20(buf.mText, "%2d / %2d (%d%%)", rescued, max, pct);
        drawCenteredText(mCounterColors[0].mColor, at, buf.mText);
        flushImmediate();
    }
    ScreenPoint at2;
    at2.mX = mRelicX;
    at2.mY = mRelicY;
    FixedString<20> buf2;
    max = g_pMissionTracker->m_relicsHere;
    rescued = g_pMissionTracker->m_relicsFoundInLevel + g_pMissionTracker->m_relicsFoundHere;
    if (max) {
        int pct = (int)floorf((float)rescued / (float)max * 100.0f + 0.5f);
        if (pct > 100) {
            pct = 100;
            rescued = max;
        }
        formatText20(buf2.mText, "%2d / %2d (%d%%)", rescued, max, pct);
        drawCenteredText(mCounterColors[0].mColor, at2, buf2.mText);
        flushImmediate();
    }
}

// 0x800E6CD8
inline void formatText12(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0xC, fmt, args);
    va_end(args);
    buf[0xB] = 0;
}

// 0x800E2304
void Hud::drawIconCount(void* tex, const ScreenPoint& at, const Vec4& color, int count, int max, float alpha)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 149 instructions differ
    // (ours has 5 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, alpha), tex, 0.0f, 0xC0000, 0);
    addRect(at.mX, at.mY, 64.0f, 64.0f);
    char buf[0xC];
    buf[0] = 0;
    if (max) {
        formatText12(buf, "%d / %d", count, max);
    } else {
        formatText12(buf, "%d", count);
    }
    {
        Vec4 shadow(0.0f, 0.0f, 0.0f, alpha);
        selectFont(mStarFont, &shadow);
    }
    Font* font = mStarFont;
    ScreenPoint textAt = at + mCounterTextAt;
    float width = font->getTextWidth(buf);
    drawText(1.0f, font, textAt + ScreenPoint(2.0f - width, -2.0f), (const char*)buf);
    flushImmediate();
    {
        Vec4 shadow(color.mX, color.mY, color.mZ, alpha);
        selectFont(mStarFont, &shadow);
    }
    font = mStarFont;
    textAt = at + mCounterTextAt;
    width = font->getTextWidth(buf);
    drawText(1.0f, font, textAt + ScreenPoint(-width, 0.0f), (const char*)buf);
    flushImmediate();
}

// 0x800E2544
void Hud::drawTally()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 138 of 272 instructions
    // differ (ours has 1 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTallyBackground, 0.0f, 0xC0000, 0);
    addRect(-320.0f, -240.0f, 640.0f, 480.0f);
    int has[4];
    memset(has, 0, sizeof(has));
    int i;
    for (i = 0; i < 4; i++) {
        for (unsigned int realm = 0; realm < 5; realm++) {
            if ((*(g_pMissionTracker->m_missionsDone + i))[realm]) {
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
    int realmIndex = (int)floorf(mRealmShown);
    float frac = mRealmShown - realmIndex;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mSlideBar, 0.0f, 0xC0000, 0);
    float rest = 1.0f - frac;
    addRect((*(rects + realmIndex + 1))[0] * frac + (*(rects + realmIndex))[0] * rest, (*(rects + realmIndex + 1))[1] * frac + rects[realmIndex][1] * rest,
                rects[realmIndex + 1][2] * frac + rest * rects[realmIndex][2], rects[realmIndex + 1][3] * frac + (*(rects + realmIndex))[3] * rest);
    int villagers, maxVillagers, relics, maxRelics;
    g_pMissionTracker->getLevelTotals(mTallyRealm, mTallyMission, &villagers, &maxVillagers, &relics, &maxRelics);
    drawRealmLine(g_pMissionTracker->getNextMissionName(mTallyRealm, mTallyMission), villagers, maxVillagers, relics, maxRelics,
                g_pMissionTracker->m_missionsDone[mTallyRealm][mTallyMission]);
    flushImmediate();
}

// 0x800E2980
void Hud::drawCenteredText(Vec4 color, ScreenPoint at, const char* text)
{
    // NON-MATCHING: 13 of 84 instructions differ, starting before the call to drawText.
    ScreenPoint shadow(2.0f, -2.0f);
    selectFont(mStarFont, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    ScreenPoint off(-mStarFont->getTextWidth(text) * 0.5f, 0.0f);
    drawText(1.0f, mStarFont, at + shadow + off, text);
    selectFont(mStarFont, &color);
    drawText(1.0f, mStarFont, at + off, text);
}

// 0x800E2AD0
void Hud::drawRealmLine(const char* name, int villagers, int maxVillagers, int relics,
                                 int maxRelics, int done)
{
    Vec4 color = mCounterColors[0].mColor;
    if (done && villagers != -1) {
        char rescues[40];
        char relicsText[40];
        sprintf(rescues, "Rescues: %d/%d", villagers, maxVillagers);
        sprintf(relicsText, "Relics: %d/%d", relics, maxRelics);
        ScreenPoint at(0.0f, -50.0f);
        drawCenteredText(color, at, name);
        ScreenPoint at2(0.0f, -85.0f);
        drawCenteredText(color, at2, rescues);
        ScreenPoint at3(0.0f, -120.0f);
        drawCenteredText(color, at3, relicsText);
    } else {
        if (!done) {
            color = Vec4(0.5f, 0.5f, 0.0f, 1.0f);
        }
        ScreenPoint at(0.0f, -85.0f);
        drawCenteredText(color, at, name);
    }
    flushImmediate();
}

static inline float counterAlpha(int frames)
{
    float time = frames;
    if (time < g_counterFadeInTime) {
        return time / g_counterFadeInTime;
    }
    if (time - g_counterFadeInTime < g_counterShowTime) {
        return 1.0f;
    }
    float sinceShown = time - (g_counterFadeInTime + g_counterShowTime);
    if (sinceShown < g_counterFadeOutTime) {
        return 1.0f - sinceShown / g_counterFadeOutTime;
    }
    return 0.0f;
}

// 0x800E6D8C
void Hud::drawKeys(int count)
{
    float step = 35.0f;
    float left = mKeysAt.mX;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mKeyIcon, 0.0f, 0xC0000, 0);
    float top = mKeysAt.mY;
    for (int i = 0; i < count; i++) {
        addRect(left, top, 64.0f, 64.0f);
        left += step;
    }
    flushImmediate();
}

// 0x800E6E4C
inline void formatText6(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 6, fmt, args);
    va_end(args);
    buf[5] = 0;
}

// How far a HUD element has slid in (none when they don't slide)
static inline ScreenPoint slideOffset(const ScreenPoint& offset, float shown)
{
    if (g_countersSlide) {
        return ScreenPoint(offset.mX * (float)(1.0 - shown), offset.mY * (float)(1.0 - shown));
    }
    return ScreenPoint(0.0f, 0.0f);
}

// 0x800E2D44
void Hud::drawHud()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 266 of 872 instructions differ (ours has 6 more), starting before the call to
    // getTaskManager.
    int now = getTaskManager()->mFrame;
    readValues();
    if (g_bigFPS.getValue()) {
        Vec4 color;
        if (g_fps < 59.0f) {
            color.set(1.0f, 0.25f, 0.25f, 1.0f);
        } else {
            color.set(0.5f, 1.0f, 0.5f, 1.0f);
        }
        selectFont(mStarFont, &color);
        ScreenPoint at(190.0f, -150.0f);
        char buf[6];
        buf[0] = 0;
        formatText6(buf, "%f FPS", g_fps);
        drawText(1.0f, mStarFont, at, (const char*)buf);
    }
    float starsAlpha = counterAlpha(now - mStars.mFadeStart);
    float maxStarsAlpha = counterAlpha(now - mMaxStars.mFadeStart);
    if (starsAlpha < maxStarsAlpha) {
        starsAlpha = maxStarsAlpha;
    }
    float alpha;
    if (g_countersFade) {
        alpha = starsAlpha;
    } else {
        alpha = 1.0f;
    }
    ScreenPoint off = slideOffset(mSlideFrom, starsAlpha);
    {
        ScreenPoint at(off.mX + mStarsAt.mX, mStarsAt.mY + off.mY);
        drawIconCount(mStarIcon, at, mCounterColors[0].mColor, mStars.mValue, mMaxStars.mValue, alpha);
    }
    starsAlpha = counterAlpha(now - mArrows.mFadeStart);
    maxStarsAlpha = counterAlpha(now - mMaxArrows.mFadeStart);
    if (starsAlpha < maxStarsAlpha) {
        starsAlpha = maxStarsAlpha;
    }
    if (g_countersFade) {
        alpha = starsAlpha;
    } else {
        alpha = 1.0f;
    }
    off = slideOffset(mArrowsSlide, starsAlpha);
    {
        ScreenPoint at(off.mX + mArrowsAt.mX, mArrowsAt.mY + off.mY);
        drawIconCount(mArrowIcon, at, mCounterColors[0].mColor, mArrows.mValue, mMaxArrows.mValue, alpha);
    }
    starsAlpha = counterAlpha(now - mRelics.mFadeStart);
    if (g_countersFade) {
        alpha = starsAlpha;
    } else {
        alpha = 1.0f;
    }
    off = slideOffset(mRelicsSlide, starsAlpha);
    {
        ScreenPoint at(off.mX + mRelicsAt.mX, mRelicsAt.mY + off.mY);
        drawIconCount(mRelicIcon, at, mCounterColors[1].mColor, mRelics.mValue, 0, alpha);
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
    starsAlpha = counterAlpha(now - mVillagers.mFadeStart);
    maxStarsAlpha = counterAlpha(now - mHealth.mFadeStart);
    if (starsAlpha < maxStarsAlpha) {
        starsAlpha = maxStarsAlpha;
    }
    if (g_countersFade) {
        alpha = starsAlpha;
    } else {
        alpha = 1.0f;
    }
    off = slideOffset(mVillagersSlide, starsAlpha);
    {
        ScreenPoint at(off.mX + mVillagersAt.mX, mVillagersAt.mY + off.mY);
        drawIconCount(villager, at, mCounterColors[2].mColor, mVillagers.mValue, 0, alpha);
    }
    drawKeys(mKeys);
    ScreenPoint pos;
    pos.mX = mMetersAt.mX;
    pos.mY = mMetersAt.mY;
    ScreenPoint size;
    size.mX = mMetersSize.mX;
    size.mY = mMetersSize.mY;
    drawMeter(mMeters->mHealth, mMeters->mHealthMax, g_healthBarStart, g_healthBarPerPoint, mHealthFaces[mHealthLevel], mHealthBacks[mHealthLevel], mHealthBar,
                pos, size);
    drawMeter(mMeters->mHonor, mMeters->mHonorMax, g_honorBarStart, g_honorBarPerPoint, mHonorFaces[mHonorLevel], mHonorBacks[mHonorLevel], mHonorBar,
                pos, size);
    if (mMeters->mHealth / (mMeters->mHealthMax * mHealthBoost) < mHealthDangerLevel) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mHealthGlow, 0.0f, 0xC0000, 0);
        addRect(mMetersAt.mX, mMetersAt.mY, mMetersSize.mX, mMetersSize.mY);
    }
    if (mMeters->mHonorMax * mHonorBoost == mMeters->mHonor) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mHonorGlow, 0.0f, 0xC0000, 0);
        addRect(mMetersAt.mX, mMetersAt.mY, mMetersSize.mX, mMetersSize.mY);
    }
    if (mArmorType != -1) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mArmorBars[armorBarFor(mArmorType)], 0.0f, 0xC0000, 0);
        addRect(mArmorAt.mX, mArmorAt.mY, mArmorSize.mX, mArmorSize.mY);
        if (mArmorHits > 0) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mArmorGlows[mArmorHits - 1], 0.0f, 0xC0000, 0);
            addRect(mArmorAt.mX, mArmorAt.mY, mArmorSize.mX, mArmorSize.mY);
        }
    }
    starsAlpha = counterAlpha(now - mSword.mFadeStart);
    if (g_countersFade) {
        alpha = starsAlpha;
    } else {
        alpha = 1.0f;
    }
    off = slideOffset(mSwordSlide, starsAlpha);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, alpha), mSwords[mSword.mValue], 0.0f, 0xC0000, 0);
    addRect(mSwordAt.mX + off.mX, mSwordAt.mY + off.mY, mSwordSize.mX, mSwordSize.mY);
    drawPictures();
    if (mBossMeterCount) {
        if (fabs(mBossMeters[1].mValue) < 0.001f) {
            showBossMeter(mBossMeters[0].mValue, mBossNames[0].mText);
        } else if (fabs(mBossMeters[0].mValue) < 0.001f) {
            showBossMeter(mBossMeters[1].mValue, mBossNames[1].mText);
        } else {
            showTwoBossMeters(mBossMeters[0].mValue, mBossMeters[1].mValue, mBossNames[0].mText, mBossNames[1].mText);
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

// 0x800E3ACC
void Hud::drawMeter(float cur, float max, float start, float scale, void* face, void* back,
                                 void* bar, ScreenPoint at, ScreenPoint size)
{
    // NON-MATCHING: 8 of 89 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), back, 0.0f, 0xC0000, 0);
    addRect(at.mX, at.mY, size.mX, size.mY);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), bar, 0.0f, 0xC0000, 0);
    addRect(size.mX * start + at.mX, at.mY, (int)(size.mX * cur * scale), size.mY);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), face, 0.0f, 0xC0000, 0);
    addRect(at.mX, at.mY, size.mX, size.mY);
}

// 0x800E3C30
void Hud::showCounters()
{
    int now = getTaskManager()->mFrame;
    mStars.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mMaxStars.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mArrows.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mMaxArrows.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mVillagers.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mHealth.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mRelics.mFadeStart = (int)((float)now - g_counterFadeInTime);
    mSword.mFadeStart = (int)((float)now - g_counterFadeInTime);
}

// Shows a counter again: from now if it had faded out, else from the end of its fade in
static inline void showCounterAgain(HudCounter& counter)
{
    int now = getTaskManager()->mFrame;
    if (counterAlpha(now - counter.mFadeStart) < 0.01f) {
        counter.mFadeStart = now;
    } else {
        counter.mFadeStart = (int)((float)now - g_counterFadeInTime);
    }
}

// 0x800E3CC0
void Hud::showCountersAgain()
{
    showCounterAgain(mStars);
    showCounterAgain(mMaxStars);
    showCounterAgain(mArrows);
    showCounterAgain(mMaxArrows);
    showCounterAgain(mVillagers);
    showCounterAgain(mHealth);
    showCounterAgain(mRelics);
    showCounterAgain(mSword);
}

// Fades a counter out: at once if it is not fully shown, else from the end of its stay
static inline void fadeOutCounter(HudCounter& counter)
{
    int now = getTaskManager()->mFrame;
    if (counterAlpha(now - counter.mFadeStart) > 0.99f) {
        counter.mFadeStart = (int)((float)now - (g_counterFadeInTime + g_counterShowTime));
    } else {
        counter.mFadeStart = (int)((float)now - (g_counterFadeInTime + g_counterFadeOutTime + g_counterShowTime));
    }
}

// 0x800E4488
void Hud::fadeOutCounters()
{
    fadeOutCounter(mStars);
    fadeOutCounter(mMaxStars);
    fadeOutCounter(mArrows);
    fadeOutCounter(mMaxArrows);
    fadeOutCounter(mVillagers);
    fadeOutCounter(mHealth);
    fadeOutCounter(mRelics);
    fadeOutCounter(mSword);
}

// 0x800E4F10
// Darkens the part of the screen outside a safe area (each test drew its own frame)
void drawSafeAreas()
{
    // NON-MATCHING: 53 of 202 instructions differ, starting before the call to setImmediateMaterial.
    if (g_tvSafeTitle.getValue()) {
        const Size2D size = getScreenSize();
        float halfHeight = size.mHeight * 0.5;
        float innerHalfHeight = halfHeight * 0.8f;
        float halfWidth = size.mWidth * 0.5;
        float innerHalfWidth = halfWidth * 0.8f;
        setImmediateMaterial(Vec4(1.0f, 0.0f, 0.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-halfWidth, -halfHeight, halfWidth + halfWidth, halfHeight - innerHalfHeight);
        addRect(-halfWidth, innerHalfHeight, halfWidth + halfWidth, halfHeight - innerHalfHeight);
        addRect(-halfWidth, -innerHalfHeight, halfWidth - innerHalfWidth, innerHalfHeight + innerHalfHeight);
        addRect(innerHalfWidth, -innerHalfHeight, halfWidth - innerHalfWidth, innerHalfHeight + innerHalfHeight);
    }
    if (g_tvSafeAction.getValue()) {
        const Size2D size = getScreenSize();
        float halfHeight = size.mHeight * 0.5;
        float innerHalfHeight = halfHeight * 0.9f;
        float halfWidth = size.mWidth * 0.5;
        float innerHalfWidth = halfWidth * 0.9f;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-halfWidth, -halfHeight, halfWidth + halfWidth, halfHeight - innerHalfHeight);
        addRect(-halfWidth, innerHalfHeight, halfWidth + halfWidth, halfHeight - innerHalfHeight);
        addRect(-halfWidth, -innerHalfHeight, halfWidth - innerHalfWidth, innerHalfHeight + innerHalfHeight);
        addRect(innerHalfWidth, -innerHalfHeight, halfWidth - innerHalfWidth, innerHalfHeight + innerHalfHeight);
    }
    if (g_tvSafeXbox.getValue()) {
        const Size2D size = getScreenSize();
        float halfHeight = size.mHeight * 0.5;
        float innerHalfHeight = halfHeight * 0.85f;
        float halfWidth = size.mWidth * 0.5;
        float innerHalfWidth = halfWidth * 0.85f;
        setImmediateMaterial(Vec4(0.0f, 0.0f, 0.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-halfWidth, -halfHeight, halfWidth + halfWidth, halfHeight - innerHalfHeight);
        addRect(-halfWidth, innerHalfHeight, halfWidth + halfWidth, halfHeight - innerHalfHeight);
        addRect(-halfWidth, -innerHalfHeight, halfWidth - innerHalfWidth, innerHalfHeight + innerHalfHeight);
        addRect(innerHalfWidth, -innerHalfHeight, halfWidth - innerHalfWidth, innerHalfHeight + innerHalfHeight);
    }
    flushImmediate();
}

// Whether a button went down this frame
static inline int pressedButton(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

// 0x800E5238
void playMovieScreen(const char* name)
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
        TaskManager* manager = getTaskManager();
        manager->advance(manager->mFrame + 1, 1.0f);
    }
    MovieParams ctx;
    ctx.mPos.mX = 0.0f;
    ctx.mMemory = g_defaultPool;
    ctx.mPos.mY = 0.0f;
    ctx.mScale.mX = 1.0f;
    ctx.mScale.mY = 1.0f;
    openMovie(&ctx, name);
    ScreenPoint screen = *(const ScreenPoint*)getScreenSizeFloats();
    if (screen.mY == 0.0f) {
        return;
    }
    float aspect = screen.mX / screen.mY;
    ScreenPoint size(getMovieWidth(&ctx), getMovieHeight(&ctx));
    if (size.mY < 1.0f) {
        return;
    }
    ScreenPoint pos;
    float scale;
    if (size.mX / size.mY > aspect) {
        if (size.mX < 1.0f) {
            return;
        }
        scale = screen.mX / size.mX;
        pos.mX = 0.0f;
        pos.mY = (screen.mY - size.mY * scale) * 0.5f;
    } else {
        if (size.mY < 1.0f) {
            return;
        }
        scale = screen.mY / size.mY;
        pos.mY = 0.0f;
        pos.mX = (screen.mX - size.mX * scale) * 0.5f;
    }
    ctx.mScale = ScreenPoint(scale, scale);
    ctx.mPos = pos;
    while (isMoviePlaying(&ctx)) {
        if (!isDiscOK()) {
            showDiscError();
            continue;
        }
        TaskManager* manager = getTaskManager();
        manager->advance(manager->mFrame + 1, 1.0f);
        updateMovie(&ctx);
        PadState* pad = getPad(g_playerPad);
        if (pressedButton(pad, 8) || pressedButton(pad, 7) || pressedButton(pad, 0)) {
            closeMovie(&ctx);
            break;
        }
    }
    setMusicVolume(music, &g_options);
    setSoundVolume(sound, &g_options);
}

// 0x800E553C
void Hud::showMessage(const char* msg)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 43 of 111 instructions differ
    // (ours has 1 fewer), starting before the call to selectFont.
    float lineHeight = 48.0f;
    if (mStarFont) {
        selectFont(mStarFont, &mCounterColors[0].mColor);
    } else {
        selectFont((Font*)findFont("font/quagmiremedium32", 0), tempPtr(Vec4(1.0f, 0.0f, 0.0f, 1.0f)));
    }
    int lines = 0;
    const char* cursor;
    for (cursor = msg; *cursor; cursor++) {
        if (*cursor == '\n') {
            lines++;
        }
    }
    float top = (float)lines * lineHeight * 0.5f;
    if (msg) {
        do {
            const char* str = msg + 1;
            while (*str && *str != '\n') {
                str++;
            }
            char line[0x70];
            strncpy(line, msg, str - msg);
            line[str - msg] = 0;
            float width = mStarFont->getTextWidth(line);
            ScreenPoint at;
            at.mX = -width * 0.5f;
            at.mY = top;
            drawText(1.0f, mStarFont, at, line);
            top -= lineHeight;
            if (!*str) {
                break;
            }
            msg = str + 1;
        } while (msg);
    }
    flushImmediate();
}

// 0x800E56F8
void Hud::makeLetterbox()
{
    Size2D size = getScreenSize();
    float height = (size.mHeight - size.mWidth * 0.5405405f) * 0.5f + 1.0f;
    if (!mLetterboxUpper) {
        mLetterboxUpper = new ScreenPicture(-size.mWidth * 0.5f, size.mHeight * 0.5f, size.mWidth, height, "interface/hud/letterbox_upper.tif", 0);
    }
    if (!mLetterboxLower) {
        mLetterboxLower = new ScreenPicture(-size.mWidth * 0.5f, -size.mHeight * 0.5f - height, size.mWidth, height, "interface/hud/letterbox_lower.tif", 0);
    }
}

// 0x800E57E8
void Hud::moveLetterbox()
{
    Size2D size = getScreenSize();
    float height = (size.mHeight - size.mWidth * 0.5405405f) * 0.5f + 1.0f;
    mLetterboxUpper->resize(size.mWidth, height);
    mLetterboxLower->resize(size.mWidth, height);
    float speed;
    if (mLetterboxOn) {
        speed = 8.533334f;
    } else {
        speed = -8.533334f;
    }
    float top = size.mHeight * 0.5f;
    float topY = mLetterboxUpper->mY - speed;
    float topLimit;
    if (topY > top - height) {
        if (topY < top) {
            topLimit = topY;
        } else {
            topLimit = top;
        }
    } else {
        topLimit = top - height;
    }
    float bottomY = mLetterboxLower->mY + speed;
    float bottom = -size.mHeight * 0.5f;
    float bottomLimit;
    if (bottomY > bottom - height) {
        if (bottomY < bottom) {
            bottomLimit = bottomY;
        } else {
            bottomLimit = bottom;
        }
    } else {
        bottomLimit = bottom - height;
    }
    float dist = (mLetterboxUpper->mY - topLimit) - 1.0f;
    mLetterboxUpper->moveTo(-size.mWidth * 0.5f, topLimit + 1.0f);
    mLetterboxLower->moveTo(-size.mWidth * 0.5f, bottomLimit - 1.0f);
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
    mSecondBossMeterAt += ScreenPoint(0.0f, dist);
}

// 0x800E7084
void Hud::deleteLetterbox()
{
    flushImmediate();
    freeTextureObjects();
    delete mLetterboxLower;
    delete mLetterboxUpper;
    mLetterboxLower = 0;
    mLetterboxUpper = 0;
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
    freeTextureObjects();
    makeLetterbox();
    mTallyBackground = 0;
    mRealmPictures[0] = 0;
    mRealmPictures[1] = 0;
    mRealmPictures[2] = 0;
    mRealmPictures[3] = 0;
    mSlideBar = 0;
    mTallyArrow = 0;
    mTallyBack = 0;
    loadTextures();
    showCounters();
}

static int s_sticksPushed[3];  // the sticks are pushed

// 0x800E5CA8
void Hud::tallyInput()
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

// 0x800E5E3C
void Hud::showBossMeter(float value, const char* name)
{
    // NON-MATCHING: 10 of 112 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBack, 0.0f, 0xC0000, 0);
    addRect(mBossMeterAt.mX, mBossMeterAt.mY, 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBar, 0.0f, 0xC0000, 0);
    addRect(mBossMeterAt.mX + 14.25, mBossMeterAt.mY, value * 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterFace, 0.0f, 0xC0000, 0);
    addRect(mBossMeterAt.mX, mBossMeterAt.mY, 128.0f, 32.0f);
    {
        Vec4 color(0.0f, 0.0f, 0.0f, 1.0f);
        selectFont(mStarFont, &color);
    }
    ScreenPoint off(1.0f, -1.0f);
    drawText(0.5f, mStarFont, mBossMeterAt + off, name);
    selectFont(mStarFont, &mCounterColors[0].mColor);
    drawText(0.5f, mStarFont, mBossMeterAt, name);
    flushImmediate();
}

// 0x800E5FFC
void Hud::showTwoBossMeters(float value0, float value1, const char* name0, const char* name1)
{
    // NON-MATCHING: 17 of 157 instructions differ, starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBack, 0.0f, 0xC0000, 0);
    addRect(mTwoBossMetersAt.mX, mTwoBossMetersAt.mY, 128.0f, 32.0f);
    addRect(mSecondBossMeterAt.mX, mSecondBossMeterAt.mY, 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterBar, 0.0f, 0xC0000, 0);
    addRect(mTwoBossMetersAt.mX + 14.25, mTwoBossMetersAt.mY, value0 * 128.0f, 32.0f);
    addRect(mSecondBossMeterAt.mX + 14.25, mSecondBossMeterAt.mY, value1 * 128.0f, 32.0f);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mBossMeterFace, 0.0f, 0xC0000, 0);
    addRect(mTwoBossMetersAt.mX, mTwoBossMetersAt.mY, 128.0f, 32.0f);
    addRect(mSecondBossMeterAt.mX, mSecondBossMeterAt.mY, 128.0f, 32.0f);
    {
        Vec4 color(0.0f, 0.0f, 0.0f, 1.0f);
        selectFont(mStarFont, &color);
    }
    ScreenPoint off(1.0f, -1.0f);
    drawText(0.5f, mStarFont, mTwoBossMetersAt + off, name0);
    drawText(0.5f, mStarFont, mSecondBossMeterAt + off, name1);
    selectFont(mStarFont, &mCounterColors[0].mColor);
    drawText(0.5f, mStarFont, mTwoBossMetersAt, name0);
    drawText(0.5f, mStarFont, mSecondBossMeterAt, name1);
    flushImmediate();
}

// 0x800E6FA0
void Hud::draw()
{
    drawSafeAreas();
    if (mTotalsShown) {
        drawTotals();
    } else if (mTallyShown) {
        drawTally();
    } else if (g_renderUI.getValue() && mShown) {
        drawHud();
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
    mBossMeters[bossNum].mValue = value;
    if (!(0.0f == mBossMeters[0].mValue && (*(mBossMeters + 1)).mValue == 0.0f) && !mBossMeterCount) {
        mBossMeterBack = findTexture("dynamichud/boss_meter/boss_meter_back.tif", 0);
        mBossMeterFace = findTexture("dynamichud/boss_meter/boss_meter_face.tif", 0);
        mBossMeterBar = findTexture("dynamichud/boss_meter/boss_meter_bar.tif", 0);
        mBossMeterCount = 1;
    } else if (fabsf(mBossMeters[0].mValue) < 0.001f && fabsf(mBossMeters[1].mValue) < 0.001f && mBossMeterCount) {
        mBossMeterCount = 0;
    }
}

// 0x800E7360
void Hud::setBossName(int bossNum, const char* name)
{
    ELEM_ASSERT(1642, (bossNum<2)&&(bossNum>=0));
    mBossNames[bossNum] = name;
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

inline void* findFont(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), set);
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
