#ifndef JACKMAIN_UI_H
#define JACKMAIN_UI_H
// The file name is made up (the original's isn't known).
// The HUD (jackmain/ui.cpp): the health and honor meters, the counters of stars, arrows, relics and
// villagers (they fade in when they change), keys, the armor and sword icons, the letterbox, the
// boss meters, the rescue/relic totals screen and the adventure tally. A task of the game's
// scheduler; the game keeps one in g_hud. The names are made up; the functions whose purpose is
// unknown keep their address names.
#include "elem/fixedstring.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/vecmath.h"
#include "elem/settings.h"
#include "jackmain/missiontracker.h"
#include "jackmain/screenpoint.h"

class Font;
class HudMeters;
class ScreenPicture;

// A boss's name (the Hud's constructor sets the first character)
typedef FixedString<0x50> BossName;

// A boss meter's value
struct MeterValue {
    MeterValue() {}
    /* 0x00 */ float mValue;
};

// A counter: its value, the one before, and the frame it changed (when it starts fading in)
struct HudCounter {
    void set(int value)
    {
        mValue = value;
        mPrevious = value;
        mFadeStart = 0;
    }

    /* 0x00 */ int mValue;
    /* 0x04 */ int mPrevious;
    /* 0x08 */ int mFadeStart;
};

// A counter's text color
struct CounterColor {
    /* 0x00 */ Vec4 mColor;
    /* 0x10 */ float mIntensity;
};

class Hud : public Task {
public:
    // 0x800E6838
    float getIconVelocity() { return mIconVelocity; }
    // 0x800E6840
    int getIconSize() { return mIconSize; }
    // 0x800E6848
    void show() { mShown = 1; }
    // 0x800E6854
    void hide() { mShown = 0; }  // hides it
    // 0x800E6860
    int isShown() { return mShown; }
    // 0x800E6868
    void hideTotals() { mTotalsShown = 0; }  // hides the totals
    // 0x800E6874
    void setLetterbox(int on) { mLetterboxOn = on; }
    // 0x800E687C
    void fn_800E687C() { unk36C = 2; }
    // 0x800E6888
    void fn_800E6888() { unk36C = 1; }
    // 0x800E6894
    void fn_800E6894() { unk36C = 3; }
    // 0x800E68A0
    void fn_800E68A0() { unk36C = 0; }
    // 0x800E68AC
    void addRelics(int count) { g_pMissionTracker->m_relicsFoundHere += count; }  // n more relics
    // 0x800E68C0
    int getRelicsFound() { return g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundInLevel; }
    // 0x800E68D4
    void addVillagers(int count) { g_pMissionTracker->addRescued(count); }  // n more villagers
    // 0x800E68F8
    int getVillagersRescued() { return g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedInLevel; }
    // 0x800E690C
    void setHealth(int value) { mHealth.set(value); }
    // 0x800E6924
    void setHonor(int value) { mHonor.set(value); }
    // 0x800E693C
    void setWorld(int world) { mWorld = world; }
    // 0x800E6944
    void fn_800E6944(int value) { unk368 = value; }
    // 0x800E694C
    void fn_800E694C(int i, int value) { unk37C[i] = value; }
    // 0x800E695C
    void setHealthLevel(int value) { mHealthLevel = value; }
    // 0x800E6964
    void fn_800E6964(int i, int value) { unk38C[i] = value; }
    // 0x800E6974
    void setHonorLevel(int value) { mHonorLevel = value; }
    // 0x800E697C
    void fn_800E697C(int i, int value) { unk39C[i] = value; }

    Hud();
    virtual ~Hud();
    virtual void update();
    void layOut();  // lays it out
    void readValues();  // reads the values shown
    void loadTextures();  // loads the textures
    void drawTotals();  // draws the rescue and relic totals
    void drawIconCount(void* tex, const ScreenPoint& at, const Vec4& color, int n, int max, float alpha);
    void drawTally();  // draws the adventure tally
    void drawCenteredText(Vec4 color, ScreenPoint at, const char* s);  // centred, with a shadow
    void drawRealmLine(const char* name, int villagers, int maxVillagers, int relics, int maxRelics,
                     int done);
    void drawHud();  // draws the HUD
    void drawMeter(float cur, float max, float start, float scale, void* face, void* back, void* bar,
                     ScreenPoint at, ScreenPoint size);  // a meter
    void showCounters();
    void showCountersAgain();  // shows them again
    void fadeOutCounters();  // fades them out
    void showMessage(const char* msg);  // a message
    void makeLetterbox();  // makes the letterbox
    void moveLetterbox();  // moves the letterbox
    void startTally();  // starts the adventure tally
    void tallyInput();  // the tally's input
    void showBossMeter(float v, const char* name);  // a boss meter
    void showTwoBossMeters(float v0, float v1, const char* name0, const char* name1);  // two
    void addSpinningIcon(int a, const char* name);  // a spinning icon
    void fn_800E6C10(int a);
    void fn_800E6C14();
    void showTotals();
    void drawKeys(int n);  // draws n keys
    void showScreen(int type);  // a full-screen picture
    void draw();
    void deleteLetterbox();  // deletes the letterbox
    void endTally();  // ends the adventure tally
    void previousTallyRealm();  // the tally's previous realm
    void nextTallyRealm();  // next realm
    void previousTallyMission();  // previous mission
    void nextTallyMission();  // next mission
    void setBossMeter(int bossNum, float v);  // a boss meter's value
    void setBossName(int bossNum, const char* name);  // its name

    /* 0x018 */ float mIconVelocity;
    /* 0x01C */ int mIconSize;
    /* 0x020 */ HudMeters* mMeters;
    /* 0x024 */ void* mArmorBars[4];
    /* 0x034 */ void* mArmorGlows[12];
    /* 0x064 */ void* mHealthFaces[4];
    /* 0x074 */ void* mHealthBacks[4];
    /* 0x084 */ void* mHonorFaces[4];
    /* 0x094 */ void* mHonorBacks[4];
    /* 0x0A4 */ void* mVillagerIcon;
    /* 0x0A8 */ void* mGnomeIcon;
    /* 0x0AC */ void* mKidIcon;
    /* 0x0B0 */ void* mStarIcon;
    /* 0x0B4 */ void* mArrowIcon;
    /* 0x0B8 */ void* mRelicIcon;
    /* 0x0BC */ void* mKeyIcon;
    /* 0x0C0 */ void* unkC0;
    /* 0x0C4 */ void* unkC4;
    /* 0x0C8 */ void* mHealthBar;
    /* 0x0CC */ void* mHealthBarBack;  // its back
    /* 0x0D0 */ void* mHonorBar;
    /* 0x0D4 */ void* mHonorBarBack;  // its back
    /* 0x0D8 */ void* mHonorGlow;
    /* 0x0DC */ void* mHealthGlow;
    /* 0x0E0 */ void* mSwords[5];
    /* 0x0F4 */ void* mScreens;  // full-screen pictures
    /* 0x0F8 */ void* unkF8;
    /* 0x0FC */ void* unkFC;
    /* 0x100 */ void* mTallyBackground;
    /* 0x104 */ void* mRealmPictures[4];  // realms
    /* 0x114 */ void* mSlideBar;
    /* 0x118 */ void* mTallyArrow;  // arrow
    /* 0x11C */ void* mTallyBack;  // back
    /* 0x120 */ void* mBossMeterBack;
    /* 0x124 */ void* mBossMeterFace;  // face
    /* 0x128 */ void* mBossMeterBar;  // bar
    /* 0x12C */ int mBossMeterCount;  // boss meters shown
    /* 0x130 */ BossName mBossNames[2];
    /* 0x1D0 */ MeterValue mBossMeters[2];
    /* 0x1D8 */ Font* mStarFont;  // the font (named by an assert)
    /* 0x1DC */ CounterColor mCounterColors[3];
    /* 0x218 */ ScreenPoint mMetersAt;  // health and honor meters
    /* 0x220 */ ScreenPoint mMetersSize;
    /* 0x228 */ ScreenPoint mArmorAt;  // armor
    /* 0x230 */ ScreenPoint mArmorSize;
    /* 0x238 */ ScreenPoint mStarsAt;  // stars
    /* 0x240 */ ScreenPoint mArrowsAt;  // arrows
    /* 0x248 */ ScreenPoint mRelicsAt;  // relics
    /* 0x250 */ ScreenPoint mVillagersAt;  // villagers
    /* 0x258 */ ScreenPoint mSlideFrom;  // where they slide in from
    /* 0x260 */ ScreenPoint mArrowsSlide;
    /* 0x268 */ ScreenPoint mRelicsSlide;
    /* 0x270 */ ScreenPoint mVillagersSlide;
    /* 0x278 */ ScreenPoint mCounterTextAt;  // their text
    /* 0x280 */ ScreenPoint mKeysAt;  // keys
    /* 0x288 */ ScreenPoint mSwordAt;  // sword
    /* 0x290 */ ScreenPoint mSwordSize;
    /* 0x298 */ ScreenPoint mSwordSlide;
    /* 0x2A0 */ ScreenPoint mBossMeterAt;  // boss meter
    /* 0x2A8 */ ScreenPoint mTwoBossMetersAt;  // two boss meters
    /* 0x2B0 */ ScreenPoint mSecondBossMeterAt;
    /* 0x2B8 */ float mScale;
    /* 0x2BC */ float unk2BC;
    /* 0x2C0 */ float unk2C0;
    /* 0x2C4 */ float mHealthDangerLevel;
    /* 0x2C8 */ int mShown;
    /* 0x2CC */ int mTotalsShown;
    /* 0x2D0 */ int mTallyShown;
    /* 0x2D4 */ int mLetterboxOn;  // letterbox
    /* 0x2D8 */ ScreenPicture* mLetterboxUpper;
    /* 0x2DC */ ScreenPicture* mLetterboxLower;
    /* 0x2E0 */ HudCounter mStars;
    /* 0x2EC */ HudCounter mMaxStars;  // most stars
    /* 0x2F8 */ HudCounter mArrows;
    /* 0x304 */ HudCounter mMaxArrows;  // most arrows
    /* 0x310 */ HudCounter mVillagers;
    /* 0x31C */ HudCounter mHealth;
    /* 0x328 */ HudCounter mRelics;
    /* 0x334 */ HudCounter mHonor;
    /* 0x340 */ HudCounter mSword;
    /* 0x34C */ int mKeys;
    /* 0x350 */ int mArmorType;
    /* 0x354 */ int mArmorLevel;
    /* 0x358 */ int mArmorHits;  // hits the armor can take
    /* 0x35C */ float mHealthBoost;
    /* 0x360 */ float mHonorBoost;
    /* 0x364 */ int mWorld;  // 0 village, 1 grove, 2 city
    /* 0x368 */ int unk368;
    /* 0x36C */ int unk36C;
    /* 0x370 */ int unk370;
    /* 0x374 */ int mHealthLevel;
    /* 0x378 */ int mHonorLevel;
    /* 0x37C */ int unk37C[4];
    /* 0x38C */ int unk38C[4];
    /* 0x39C */ int unk39C[4];
    /* 0x3AC */ int mTallyRealm;
    /* 0x3B0 */ int mTallyMission;  // mission
    /* 0x3B4 */ float mRealmShown;
    /* 0x3B8 */ float mRescueX;
    /* 0x3BC */ float mRescueY;
    /* 0x3C0 */ float mRelicX;
    /* 0x3C4 */ float mRelicY;
};

extern Hud* g_hud;
extern SettingHandle g_renderUI;
extern SettingHandle g_bigFPS;  // debug/Big FPS
extern SettingHandle g_tvSafeAction;  // debug/TV Safe (action)
extern SettingHandle g_tvSafeTitle;  // debug/TV Safe (title)
extern SettingHandle g_tvSafeXbox;  // debug/TV Safe (xbox)

int armorBarFor(int armorType);  // its bar
void drawSafeAreas();  // draws the TV safe areas
void playMovieScreen(const char* name);  // plays a movie

#endif
