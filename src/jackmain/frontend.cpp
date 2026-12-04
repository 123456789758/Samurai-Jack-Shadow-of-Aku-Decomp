#line 2 "c:/ad/jack/src/jackmain/frontend.cpp"
// The front end: the title menu's pages (new game, load and save slots, options, the memory card
// messages, the unlockable movies), their items and the code that moves through them. The names are
// made up; the functions whose purpose is unknown keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/bent/pad.h"
#include "elem/bent/vecmath.h"
#include "elem/mud/configtable.h"
#include "elem/fixedstring.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/font.h"
#include "elem/twig/restype.h"
#include "elem/settings.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/gamemenu.h"
#include "jackmain/options.h"
#include "jackmain/savegame.h"
#include "jackmain/missiontracker.h"
#include "elem/screen.h"
#include "elem/mud/levelrequest.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

#include "elem/mud/gamecube/memcard.h"

class ResourceSet;
class SoundBus;
struct SoundData;
inline void* findTexture(const char* name, ResourceSet* set);  // a texture (jackmain/cardmenu.cpp)
inline void* findFont(const char* name, ResourceSet* set);  // a font
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
int playSoundOnce(const SoundData* d, unsigned long flags, SoundBus* c, const Vec& p);  // plays it
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a textured rectangle
void flushImmediate();  // draws the batch
unsigned long strlcpy(char* dst, const char* src, unsigned long size);

void newMissions();
void playMovieScreen(const char* name);  // plays a movie


extern int g_playerPad;
extern SettingHandle g_tvSafeTitle;  // shows the title safe area
extern SettingHandle g_tvSafeAction;  // shows the action safe area

int g_selectButtonX = 80;    // where the select button goes alone
int g_selectButtonY = -190;
int g_selectButtonBackX = 35;    // where the select button goes with a back button
int g_selectButtonBackY = -190;
int g_backButtonX = 125;   // where the back button goes
int g_backButtonY = -190;
int g_frontendFrame = 0;     // frames
int g_frontendPulsePeriod = 30;    // the selection's pulse period, in frames
int g_frontendPageCount = 0;     // pages
int g_slotChosen = 0;
Font* g_font = 0;  // jackmain/gamemenu.cpp uses it too
float g_switchArrowPlaces[2] = {30.0f, 110.0f};  // the arrow's place for off/on
float lbl_803BE6F4 = 69.0f;
float lbl_803BE6F8 = 63.0f;
int g_frontendSetUp = 0;  // set up
int lbl_803BE700 = 0;
int lbl_803BE704 = 0;
int lbl_803BE708 = 0;
int lbl_803BE70C = 0;
float g_levelArrowPlaces[4] = {5.0f, 46.0f, 103.0f, 156.0f};  // the arrow's place for off/low/medium/high
int lbl_802621B0[0x50] = {0};

SettingHandle g_drawFrontendTitles("draw frontend titles", 1, 0, 2, 0);
int g_saveStartFrame;    // the frame the save started
float g_frontendPulse;  // the selection's pulse
int g_frontendPage;    // the page shown
int g_mainPage;    // main
int g_savingPage;    // saving
int g_saveSlotsPage;    // save slots
int g_loadSlotsPage;    // load slots
int g_optionsPage;    // options
int g_noSpacePage;    // no space
int g_newGamePage;    // new game?
int g_noCardsPage;    // no cards
int g_formatSavePage;    // format the card (saving)
int g_formatLoadPage;    // format the card (loading)
int g_badSavePage;    // bad save game
int g_strangeDevicePage;    // strange device
int g_difficultyNewPage;    // difficulty (new game)
int g_difficultyNoSavePage;    // difficulty (no save)
int g_overwritePage;    // overwrite?
int g_emptySlotPage;    // empty slot
int g_wrongLanguageSavePage;    // wrong language (saving)
int g_wrongLanguageLoadPage;    // wrong language (loading)
int g_brokenCardPage;    // broken card
int g_corruptFilePage;    // corrupt file
int g_loadFailedPage;    // failed loading
int g_saveFailedPage;    // failed saving
int g_willDeleteSavePage;    // will delete? (saving)
int g_willDeleteLoadPage;    // will delete? (loading)
int g_createFailedPage;    // failed making the save file
int g_formatFailedLoadPage;    // failed formatting (loading)
int g_formatFailedSavePage;    // failed formatting (saving)
int g_formattingLoadPage;    // formatting (loading)
int g_formattingSavePage;    // formatting (saving)
int g_autosavePage;    // autosave
int g_unlockablesPage;    // unlockables
int g_dashboardPage;    // xbox dashboard
int g_noPage;    // none
void* g_selectionTexture;
void* g_backButtonTexture;  // the back button's
void* g_levelsTexture;  // off/low/medium/high
void* g_switchTexture;  // off/on
void* g_arrowTexture;  // the arrow
void* g_brightArrowTexture;  // the bright arrow
int lbl_803BFC30;

int g_slotPercents[4];  // the slots' percent complete
int g_slotsInUse[4];
int g_moviesUnlocked[3];

inline void formatText(char* buf, const char* fmt, ...);
inline void formatText80(char* buf, const char* fmt, ...);
inline void formatText40(char* buf, const char* fmt, ...);

// The item base's constructor is an ordinary function (jackmain/pausemenu.cpp) that this file
// defines inline for itself: its items inline it, and it has a copy here that nothing calls.
inline GameMenuItem::GameMenuItem()
{
    mSelected = 0;
}

#include "jackmain/screenpoint.h"

// 0x80078F5C (const char*), 0x80079068 (char*): the first copies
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

// An item: a texture and a bright one by name, and what choosing it does
class FrontendButton : public GameMenuItem {
public:
    // 0x80079584
    FrontendButton(const char* name, ScreenPoint size, void (*fn)())
        : mOnChoose(fn), mSize(size)
    {
        formatText(mDarkName.mText, "frontend/%s.tif", name);
        formatText(mBrightName.mText, "frontend/%s_bright.tif", name);
        mDark = findTexture(mDarkName.mText, 0);
        mBright = findTexture(mBrightName.mText, 0);
    }
    virtual void drawItem();
    // 0x800793B4
    virtual void onLeft() {}
    // 0x800793B8
    virtual void onRight() {}
    // 0x80079688
    virtual void onChoose()
    {
        if (mOnChoose) {
            mOnChoose();
        }
    }
    // 0x80079640
    virtual void reloadTextures()
    {
        mDark = findTexture(mDarkName.mText, 0);
        mBright = findTexture(mBrightName.mText, 0);
    }
    // 0x800793BC
    virtual int showsSelectButton() { return 1; }

    /* 0x010 */ void (*mOnChoose)();  // called when it is chosen
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ FixedString<0x100> mDarkName;
    /* 0x11C */ FixedString<0x100> mBrightName;
    /* 0x21C */ ScreenPoint mSize;
};

// 0x8007067C
void FrontendButton::drawItem()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_frontendPulse), mBright, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, mSize.mX, mSize.mY);
    }
}

// An item with a line of text next to it (a save slot's progress)
class FrontendSlotButton : public FrontendButton {
public:
    // 0x800796B8
    FrontendSlotButton(const char* name, const ScreenPoint& size, void (*fn)(), void (*update)(FrontendSlotButton*, int), int arg)
        : FrontendButton(name, size, fn)
    {
        mUpdate = update;
        mArg = arg;
        mText.mText[0] = 0;
    }
    virtual void drawItem();
    // 0x800793C4
    virtual void onFrame() { mUpdate(this, mArg); }

    /* 0x224 */ void (*mUpdate)(FrontendSlotButton* item, int arg);  // fills in the text
    /* 0x228 */ int mArg;
    /* 0x22C */ FixedString<0x28> mText;
};

// 0x80070798
void FrontendSlotButton::drawItem()
{
    // NON-MATCHING: 8 of 141 instructions differ, starting before the call to selectFont.
    ELEM_ASSERT(268, g_font);
    selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    ScreenPoint off(2.0f, 32.0f);
    ScreenPoint at = mPosition + off;
    at.mX += mSize.mX;
    drawText(1.0f, g_font, at, (const char*)mText.mText);
    float pulse = g_frontendPulse;
    if (!mSelected) {
        pulse = 1.0f;
    }
    ELEM_ASSERT(287, g_font);
    selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, pulse)));
    off = ScreenPoint(0.0f, 34.0f);
    at = mPosition + off;
    at.mX += mSize.mX;
    drawText(1.0f, g_font, at, (const char*)mText.mText);
    FrontendButton::drawItem();
}

// An item that is grey until it is unlocked (an unlockable movie)
class FrontendUnlockable : public FrontendButton {
public:
    FrontendUnlockable(const char* name, const ScreenPoint& size, void (*fn)(), void (*update)(FrontendUnlockable*, int), int arg);
    virtual void drawItem();
    // 0x800793FC
    virtual void onFrame() { mUpdate(this, mArg); }
    // 0x800797A0
    virtual void reloadTextures()
    {
        mDark = findTexture(mDarkName.mText, 0);
        mBright = findTexture(mBrightName.mText, 0);
        mGrey = findTexture(mGreyName, 0);
        mBrightGrey = findTexture(mBrightGreyName, 0);
    }
    // 0x800793F4
    void setUnlocked(int unlocked) { mUnlocked = unlocked; }

    /* 0x224 */ void (*mUpdate)(FrontendUnlockable* item, int arg);  // checks whether it is unlocked
    /* 0x228 */ int mArg;
    /* 0x22C */ int mUnlocked;
    /* 0x230 */ void* mGrey;
    /* 0x234 */ void* mBrightGrey;
    /* 0x238 */ char mGreyName[0x100];
    /* 0x338 */ char mBrightGreyName[0x100];
};

// 0x800709CC
FrontendUnlockable::FrontendUnlockable(const char* name, const ScreenPoint& size, void (*fn)(),
                               void (*update)(FrontendUnlockable*, int), int arg)
    : FrontendButton(name, size, fn)
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    mGreyName[0] = 0;
    mUpdate = update;
    mArg = arg;
    mBrightGreyName[0] = 0;
    formatText(mGreyName, "frontend/%s_grey.tif", name);
    formatText(mBrightGreyName, "frontend/%s_bright_grey.tif", name);
    mGrey = findTexture(mGreyName, 0);
    mBrightGrey = findTexture(mBrightGreyName, 0);
}

// 0x80070B10
void FrontendUnlockable::drawItem()
{
    // NON-MATCHING: 10 of 76 instructions differ, starting before the call to
    // FrontendButton::drawItem.
    if (mUnlocked) {
        FrontendButton::drawItem();
        return;
    }
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mGrey, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_frontendPulse), mBrightGrey, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mGrey, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, mSize.mX, mSize.mY);
    }
}

// A setting with four values (off, low, medium, high), changed with left and right
class FrontendLevelSetting : public GameMenuItem {
public:
    // 0x80079808
    FrontendLevelSetting(const char* name, const ScreenPoint& size, int value, void (*fn)(int))
    {
        mSize.mX = size.mX;
        mSize.mY = size.mY;
        mValue = value;
        mDefault = value;
        mDarkName[0] = 0;
        mBrightName[0] = 0;
        formatText(mDarkName, "frontend/%s.tif", name);
        formatText(mBrightName, "frontend/%s_bright.tif", name);
        mDark = findTexture(mDarkName, 0);
        mBright = findTexture(mBrightName, 0);
        mOnChange = fn;
    }
    virtual void drawItem();
    // 0x80079918
    virtual void onLeft()
    {
        if (--mValue < 0) {
            mValue = 0;
        }
        if (mOnChange) {
            mOnChange(mValue);
        }
    }
    // 0x80079968
    virtual void onRight()
    {
        if (++mValue > 3) {
            mValue = 3;
        }
        if (mOnChange) {
            mOnChange(mValue);
        }
    }
    // 0x8007942C
    virtual void onChoose() {}
    // 0x800799B8
    virtual void resetDefault()
    {
        mValue = mDefault;
        if (mOnChange) {
            mOnChange(mDefault);
        }
    }
    // 0x800798D0
    virtual void reloadTextures()
    {
        mDark = findTexture(mDarkName, 0);
        mBright = findTexture(mBrightName, 0);
    }

    /* 0x010 */ void (*mOnChange)(int value);  // called when it changes
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ ScreenPoint mSize;
    /* 0x024 */ int mValue;
    /* 0x028 */ int mDefault;
    /* 0x02C */ char mDarkName[0x100];
    /* 0x12C */ char mBrightName[0x100];
};

// 0x80070C40
void FrontendLevelSetting::drawItem()
{
    const ScreenPoint& pos = mPosition;
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 62 of 151 instructions differ
    // (ours has 3 fewer), starting before the call to setImmediateMaterial.
    if (mSelected) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(pos.mX, pos.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_frontendPulse), mBright, 0.0f, 0xC0000, 0);
        addRect(pos.mX, pos.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(pos.mX, pos.mY, mSize.mX, mSize.mY);
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_levelsTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX, pos.mY - lbl_803BE6F4, mSize.mX, mSize.mY);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_arrowTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX + g_levelArrowPlaces[mValue], pos.mY - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    if (mSelected) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_frontendPulse), g_brightArrowTexture, 0.0f, 0xC0000, 0);
        addRect(pos.mX + g_levelArrowPlaces[mValue], pos.mY - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    }
}

// A setting that is off or on
class FrontendSwitch : public GameMenuItem {
public:
    // 0x800799F4
    FrontendSwitch(const char* name, const ScreenPoint& size, int value, void (*fn)(int))
    {
        mSize.mX = size.mX;
        mSize.mY = size.mY;
        mValue = value;
        mDefault = value;
        mDarkName[0] = 0;
        mBrightName[0] = 0;
        formatText(mDarkName, "frontend/%s.tif", name);
        formatText(mBrightName, "frontend/%s_bright.tif", name);
        mDark = findTexture(mDarkName, 0);
        mBright = findTexture(mBrightName, 0);
        mOnChange = fn;
    }
    virtual void drawItem();
    // 0x80079B04
    virtual void onLeft()
    {
        if (--mValue < 0) {
            mValue = 0;
        }
        if (mOnChange) {
            mOnChange(mValue);
        }
    }
    // 0x80079B54
    virtual void onRight()
    {
        if (++mValue > 1) {
            mValue = 1;
        }
        if (mOnChange) {
            mOnChange(mValue);
        }
    }
    // 0x80079430
    virtual void onChoose() {}
    // 0x80079BA4
    virtual void resetDefault()
    {
        mValue = mDefault;
        if (mOnChange) {
            mOnChange(mDefault);
        }
    }
    // 0x80079ABC
    virtual void reloadTextures()
    {
        mDark = findTexture(mDarkName, 0);
        mBright = findTexture(mBrightName, 0);
    }

    /* 0x010 */ void (*mOnChange)(int value);  // called when it changes
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ ScreenPoint mSize;
    /* 0x024 */ int mValue;
    /* 0x028 */ int mDefault;
    /* 0x02C */ char mDarkName[0x100];
    /* 0x12C */ char mBrightName[0x100];
};

// 0x80070E9C
void FrontendSwitch::drawItem()
{
    const ScreenPoint& pos = mPosition;
    // NON-MATCHING: 58 of 150 instructions differ (ours has 3 fewer), starting before the call to
    // setImmediateMaterial.
    if (mSelected) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(pos.mX, pos.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_frontendPulse), mBright, 0.0f, 0xC0000, 0);
        addRect(pos.mX, pos.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(pos.mX, pos.mY, mSize.mX, mSize.mY);
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_switchTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX, pos.mY - lbl_803BE6F4, mSize.mX, mSize.mY);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_arrowTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX + g_switchArrowPlaces[mValue], pos.mY - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    if (mSelected) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_frontendPulse), g_brightArrowTexture, 0.0f, 0xC0000, 0);
        addRect(pos.mX + g_switchArrowPlaces[mValue], pos.mY - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    }
}

// An animation: numbered textures shown one after the other (the "please wait" Jack)
class FrontendAnimation : public GameMenuItem {
public:
    FrontendAnimation(const char* name, int frames, int rate);
    // 0x80079C60
    virtual void drawItem()
    {
        if (mTexture) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTexture, 0.0f, 0xC0000, 0);
            addRect(mPosition.mX, mPosition.mY, 64.0f, 64.0f);
        }
    }
    virtual void onFrame();

    /* 0x10 */ int mTextureCount;  // textures
    /* 0x14 */ int mFramesShown;
    /* 0x18 */ int mFramesPerTexture;
    /* 0x1C */ FixedString<0x50> mName;
    /* 0x6C */ FixedString<0x50> mFrameName;
    /* 0xBC */ void* mTexture;  // the texture shown
};

// 0x80079BE0
FrontendAnimation::FrontendAnimation(const char* name, int frames, int rate) : mTextureCount(frames), mFramesShown(0), mFramesPerTexture(rate), mName(name), mTexture(0)
{
    onFrame();
}

inline void formatText80(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x50, fmt, args);
    va_end(args);
    (*(buf + 0x4F)) = 0;
}

// 0x80079D94
inline void FrontendAnimation::onFrame()
{
    formatText80(mFrameName.mText, "%s%02d.tif", mName.mText, mFramesShown / mFramesPerTexture);
    mTexture = findTexture(mFrameName.mText, 0);
    if (++mFramesShown / mFramesPerTexture == mTextureCount) {
        mFramesShown = 0;
    }
}

// A page of the menu: a title, the items and things that are only drawn
class FrontendPage {
public:
    // 0x80079174: the implicit destructor
    FrontendPage();
    void addItem(GameMenuItem* item);
    void addDecoration(GameMenuItem* thing);  // adds something to draw
    void drawTitle();  // draws the title
    void drawPage();  // draws it
    void spreadItems(float x, float y0, float y1);  // spreads the items between y0 and y1
    void selectPrevious();  // selects the previous item
    void selectNext();  // selects the next item
    int updatePage();
    void select(int i);  // selects an item
    void spaceItems(float x, float y, float dy);  // places the items dy apart
    void reset();  // resets the items
    void reloadItemTextures();
    void setTitleFormatted(const char* key, int arg);  // sets the title from a format
    void setTitle(const char* key);
    void setTitleAt(const ScreenPoint& pos);  // where the title goes
    void choose();  // chooses the selected item
    void goBack();
    void pressLeft();  // left
    void pressRight();  // right

    /* 0x000 */ int mBackPage;  // the page to go back to (-1: none)
    /* 0x004 */ int (*mRunner)(FrontendPage* page);  // runs it instead of the pad (a "please wait" page)
    /* 0x008 */ FixedString<0x100> mTitle;
    /* 0x108 */ std::vector<GameMenuItem*> mItems;
    /* 0x118 */ std::vector<GameMenuItem*> mDecorations;  // things that are only drawn
    /* 0x128 */ int mSelected;
    /* 0x12C */ ScreenPoint mTitleAt;  // where the title goes
};

FrontendPage g_frontendPages[41];

// Whether a button went down this frame
static inline int pressedButton(PadState* pad, int i)
{
    if ((*(pad->mButtons + i)) > 0.0f && pad->mLocked[i] == 0) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

// 0x80079434
void playMenuSound(const char* name)  // plays a sound
{
    void* src = findSoundResource(name, 0);
    if (src) {
        playSoundOnce((const SoundData*)src, 0, 0, Vec(0.0f, 0.0f, 0.0f));
    }
}

// 0x80079488
FrontendPage* getFrontendPage(int i)
{
    return &g_frontendPages[i];
}

// 0x8007949C
int addFrontendPage()  // adds a page
{
    return g_frontendPageCount++;
}

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x100, fmt, args);
    va_end(args);
    (*(buf + 0xFF)) = 0;
}

// 0x800710F4
FrontendPage::FrontendPage() : mRunner(0)
{
    mSelected = 0;
}

// 0x8007113C
void FrontendPage::addItem(GameMenuItem* item)
{
    mItems.push_back(item);
}

// 0x80071294
void FrontendPage::addDecoration(GameMenuItem* thing)
{
    mDecorations.push_back(thing);
}

// 0x800713EC
void FrontendPage::drawTitle()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 81 of 181 instructions differ
    // (ours has 3 more), starting before the call to assertFailed.
    if (!g_drawFrontendTitles.getValue()) {
        return;
    }
    int lines = 0;
    for (const char* chr = mTitle.mText; *chr; chr++) {
        if (*chr == '\n') {
            lines++;
        }
    }
    float top = (float)lines * 48.0f * 0.5f;
    const char* str = mTitle.mText;
    while (str) {
        const char* next = str + 1;
        while (*next && *next != '\n') {
            next++;
        }
        int numChars = next - str;
        ELEM_ASSERT(768, numChars>0);
        char* line = new char[numChars + 1];
        strncpy(line, str, numChars);
        line[numChars] = 0;
        float width = g_font->getTextWidth(line);
        ScreenPoint off(-width * 0.5f, top);
        ScreenPoint shadow(2.0f, -2.0f);
        selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
        drawText(1.0f, g_font, off + mTitleAt + shadow, line);
        selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
        drawText(1.0f, g_font, off + mTitleAt, line);
        delete[] line;
        top -= 48.0;
        str = *next ? next + 1 : 0;
    }
    flushImmediate();
}

// 0x800716B4
void FrontendPage::drawPage()
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `stw r29, 0x8(r1)` near the
    // call to setImmediateMaterial.
    std::vector<GameMenuItem*>::iterator it;
    for (it = mItems.begin(); it != mItems.end(); it++) {
        (*it)->drawItem();
    }
    for (it = mDecorations.begin(); it != mDecorations.end(); it++) {
        (*it)->drawItem();
    }
    if (strlen(mTitle.mText)) {
        drawTitle();
    }
    if (!mRunner) {
        if (mBackPage >= 0 && mBackPage != g_noPage) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_backButtonTexture, 0.0f, 0xC0000, 0);
            addRect(g_backButtonX, g_backButtonY, 128.0f, 64.0f);
            if (mItems[mSelected]->showsSelectButton()) {
                setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_selectionTexture, 0.0f, 0xC0000, 0);
                addRect(g_selectButtonBackX, g_selectButtonBackY, 128.0f, 64.0f);
            }
        } else {
            if (mItems[mSelected]->showsSelectButton()) {
                setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_selectionTexture, 0.0f, 0xC0000, 0);
                addRect(g_selectButtonX, g_selectButtonY, 128.0f, 64.0f);
            }
        }
    }
    flushImmediate();
}

// Places an item (the position is passed by value)
static inline void placeItem(GameMenuItem* it, ScreenPoint p) { it->mPosition = p; }

// 0x800719AC
void FrontendPage::spreadItems(float left, float top, float bottom)
{
    int count = mItems.size();
    if (count == 1) {
        ScreenPoint point;
        point.mX = left;
        point.mY = (top + bottom) * 0.5f;
        mItems[0]->mPosition = point;
        return;
    }
    float step = (bottom - top) / (float)(mItems.size() - 1);
    for (int i = 0; i < mItems.size(); i++) {
        placeItem(mItems[i], ScreenPoint(left, step * (float)i + top));
    }
}

// 0x80079E1C
int FrontendPage::updatePage()
{
    std::vector<GameMenuItem*>::iterator it;
    for (it = mItems.begin(); it != mItems.end(); it++) {
        (*it)->onFrame();
    }
    for (it = mDecorations.begin(); it != mDecorations.end(); it++) {
        (*it)->onFrame();
    }
    int done = 0;
    if (mRunner) {
        done = mRunner(this);
    }
    return done;
}

// 0x80079EE8
void FrontendPage::select(int i)
{
    if (i >= 0) {
        mSelected = i;
    }
    for (int other = 0; other < mItems.size(); other++) {
        mItems[other]->mSelected = other == mSelected;
    }
}

// 0x80079F58
void FrontendPage::spaceItems(float left, float top, float step)
{
    for (int i = 0; i < mItems.size(); i++) {
        placeItem(mItems[i], ScreenPoint(left, step * (float)i + top));
    }
}

// 0x80079FF4
void FrontendPage::reset()
{
    std::vector<GameMenuItem*>::iterator it;
    for (it = mItems.begin(); it != mItems.end(); it++) {
        (*it)->resetDefault();
    }
    mSelected = 0;
    select(-1);
}

// 0x8007A0C8
void FrontendPage::reloadItemTextures()
{
    std::vector<GameMenuItem*>::iterator it;
    for (it = mItems.begin(); it != mItems.end(); it++) {
        (*it)->reloadTextures();
    }
}

// 0x8007A130
void FrontendPage::setTitleFormatted(const char* key, int arg)
{
    ConfigTable cfg("frontend");
    char buf[0x50];
    buf[0] = 0;
    const char* str = cfg.getString(key, key);
    mTitle = str;
    formatText80(buf, "gc_%s", key);
    formatText(mTitle.mText, cfg.getString(buf, mTitle.mText), arg);
}

// 0x8007A1F8
void FrontendPage::setTitle(const char* key)
{
    ConfigTable cfg("frontend");
    char buf[0x50];
    buf[0] = 0;
    const char* str = cfg.getString(key, key);
    mTitle = str;
    formatText80(buf, "gc_%s", key);
    str = cfg.getString(buf, mTitle.mText);
    mTitle = str;
}

// 0x8007A2C4
void FrontendPage::setTitleAt(const ScreenPoint& pos)
{
    mTitleAt = pos;
}

// 0x80071AB0
void fillFreeBlocks()  // fills in the free blocks needed
{
    // NON-MATCHING: 16 of 59 instructions differ, starting before the call to getFreeBlocks.
    int free;
    getFreeBlocks(mc::SLOT_A, &free);
    waitForOperation();
    g_frontendPages[g_dashboardPage].setTitleFormatted("xbox_dashboard", 0x17 - free);
}

void makeSaveFile();

// 0x80071B9C
void newGameCheckCards(int retry)  // new game: checks the cards for saving
{
    int result = checkCardsForSaving(1);
    fn_800C6ED8(result);
    switch (result) {
    case 0:
    case 2:
        for (int i = 0; i < 4; i++) {
            SaveSlot* slot = getSaveSlot(i);
            g_slotsInUse[i] = slot->mInUse;
            g_slotPercents[i] = slot->mPercentComplete;
        }
        g_frontendPage = g_saveSlotsPage;
        return;
    case 1:
        if (retry) {
            makeSaveFile();
            return;
        }
        g_frontendPage = g_newGamePage;
        return;
    case 3:
        g_frontendPage = g_noSpacePage;
        return;
    case 4:
        g_frontendPage = g_noCardsPage;
        return;
    case 5:
        g_frontendPage = g_formatSavePage;
        return;
    case 9:
        g_frontendPage = g_badSavePage;
        return;
    case 6:
        g_frontendPage = g_strangeDevicePage;
        return;
    case 7:
        g_frontendPage = g_wrongLanguageSavePage;
        return;
    case 10:
        g_frontendPage = g_brokenCardPage;
        return;
    case 0xB:
        g_frontendPage = g_corruptFilePage;
        return;
    case 0xF:
        g_frontendPage = g_saveFailedPage;
        return;
    }
    ELEM_ASSERT(1085, !"Weird status back from checkCardsForSaving");
}

// 0x80071D74
void checkUnlockedMovies()  // chronicles: which movies are unlocked
{
    int result = checkCardsForLoading();
    fn_800C6ED8(result);
    switch (result) {
    case 0:
    case 2:
        for (int i = 0; i < 3; i++) {
            g_moviesUnlocked[i] = 0;
            for (int movie = 0; movie < 4; movie++) {
                g_moviesUnlocked[i] = (g_moviesUnlocked[i] != 0) | (getSaveSlot(movie)->mMoviesSeen[i] != 0);
            }
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
        for (int i = 0; i < 3; i++) {
            g_moviesUnlocked[i] = 0;
        }
        break;
    case 0xF:
        g_frontendPage = g_loadFailedPage;  // overwritten below
        break;
    default:
        ELEM_ASSERT(1144, !"Weird status back from checkCardsForLoading");
        break;
    }
    g_frontendPage = g_unlockablesPage;
}

// 0x80071EF0
void loadGameCheckCards()  // load game: checks the cards for loading
{
    int result = checkCardsForLoading();
    fn_800C6ED8(result);
    switch (result) {
    case 0:
    case 2:
        for (int i = 0; i < 4; i++) {
            SaveSlot* slot = getSaveSlot(i);
            g_slotsInUse[i] = slot->mInUse;
            g_slotPercents[i] = slot->mPercentComplete;
        }
        g_frontendPage = g_loadSlotsPage;
        return;
    case 1:
        g_frontendPage = g_newGamePage;
        return;
    case 3:
        g_frontendPage = g_noSpacePage;
        return;
    case 4:
        g_frontendPage = g_noCardsPage;
        return;
    case 5:
        g_frontendPage = g_formatLoadPage;
        return;
    case 9:
        g_frontendPage = g_badSavePage;
        return;
    case 6:
        g_frontendPage = g_strangeDevicePage;
        return;
    case 7:
        g_frontendPage = g_wrongLanguageSavePage;
        return;
    case 10:
        g_frontendPage = g_brokenCardPage;
        return;
    case 0xB:
        g_frontendPage = g_corruptFilePage;
        return;
    case 0xF:
        g_frontendPage = g_loadFailedPage;
        return;
    }
    ELEM_ASSERT(1228, !"Weird status back from checkCardsForLoading");
}

// 0x8007A2D8
void chooseNewGame()  // new game
{
    newGameCheckCards(0);
}

// 0x8007A2FC
void chooseOptions()  // options
{
    g_frontendPage = g_optionsPage;
}

// 0x8007A308
void frontendMusicVolume(int value)  // the music volume
{
    ConfigTable cfg("settings");
    float value2[4];
    value2[0] = 0.0f;
    value2[1] = cfg.getFloat("musicLow", 0.3f);
    value2[2] = cfg.getFloat("musicMed", 0.6f);
    value2[3] = cfg.getFloat("musicHi", 1.0f);
    setMusicVolume(value2[value], &g_options);
}

// 0x800720B0
void resetOptions()  // "default": resets the options
{
    getFrontendPage(g_optionsPage)->reset();
}

// 0x80072194
void frontendSoundVolume(int value)  // the sound volume
{
    ConfigTable cfg("settings");
    float value2[4];
    value2[0] = 0.0f;
    value2[1] = cfg.getFloat("soundLow", 0.3f);
    value2[2] = cfg.getFloat("soundMed", 0.6f);
    value2[3] = cfg.getFloat("soundHi", 1.0f);
    setSoundVolume(value2[value], &g_options);
    if (value) {
        playMenuSound("frontend/soundtest");
    }
}

// 0x8007A3C4
void frontendRumble(int value)  // rumble
{
    ConfigTable cfg("settings");
    float value2[2];
    value2[0] = 0.0f;
    value2[1] = cfg.getFloat("rumbleHi", 1.0f);
    g_options.mRumble = value2[value];
}

// 0x8007A444
void loadSlot1()
{
    g_slotChosen = 0;
    if (g_slotsInUse[0]) {
        loadSlot(0);
    } else {
        g_frontendPage = g_emptySlotPage;
    }
}

// 0x8007A48C
void loadSlot2()
{
    g_slotChosen = 1;
    if (g_slotsInUse[1]) {
        loadSlot(1);
    } else {
        g_frontendPage = g_emptySlotPage;
    }
}

// 0x8007A4D4
void loadSlot3()
{
    g_slotChosen = 2;
    if (g_slotsInUse[2]) {
        loadSlot(2);
    } else {
        g_frontendPage = g_emptySlotPage;
    }
}

// 0x8007A51C
void loadSlot4()
{
    g_slotChosen = 3;
    if (g_slotsInUse[3]) {
        loadSlot(3);
    } else {
        g_frontendPage = g_emptySlotPage;
    }
}

// 0x8007A564
void loadSlotProgress(FrontendSlotButton* item, int slot)
{
    ConfigTable cfg("frontend");
    if (!g_slotsInUse[slot]) {
        const char* str = cfg.getString("progress_unused", "Unused");
        item->mText = str;
    } else {
        formatText40(item->mText.mText, cfg.getString("progress_complete", "%d%% Complete"), g_slotPercents[slot]);
    }
}

// 0x8007A634
void saveSlotProgress(FrontendSlotButton* item, int slot)
{
    ConfigTable cfg("frontend");
    if (!g_slotsInUse[slot]) {
        const char* str = cfg.getString("progress_unused", "Unused");
        item->mText = str;
    } else {
        formatText40(item->mText.mText, cfg.getString("progress_complete", "%d%% Complete"), g_slotPercents[slot]);
    }
}

// 0x8007A704
void movieUnlocked(FrontendUnlockable* item, int i)  // whether a movie is unlocked
{
    ConfigTable cfg("frontend");
    item->mUnlocked = g_moviesUnlocked[i];
}

// 0x8007A760
void playMovie1()
{
    if (g_moviesUnlocked[0]) {
        playMovieScreen("movies/unlock_1");
    }
}

// 0x8007A798
void playMovie2()
{
    if (g_moviesUnlocked[1]) {
        playMovieScreen("movies/unlock_2");
    }
}

// 0x8007A7D0
void playMovie3()
{
    if (g_moviesUnlocked[2]) {
        playMovieScreen("movies/unlock_3");
    }
}

// 0x8007A808
void saveSlot1()  // saves in slot 1
{
    // Indexed by the global just stored: the original's `lwzx` uses the register holding the 0.
    g_slotChosen = 0;
    if (g_slotsInUse[g_slotChosen]) {
        g_frontendPage = g_overwritePage;
        return;
    }
    g_frontendPage = g_difficultyNewPage;
}

// 0x8007A83C
void saveSlot2()
{
    g_slotChosen = 1;
    if (g_slotsInUse[g_slotChosen]) {
        g_frontendPage = g_overwritePage;
        return;
    }
    g_frontendPage = g_difficultyNewPage;
}

// 0x8007A86C
void saveSlot3()
{
    g_slotChosen = 2;
    if (g_slotsInUse[g_slotChosen]) {
        g_frontendPage = g_overwritePage;
        return;
    }
    g_frontendPage = g_difficultyNewPage;
}

// 0x8007A89C
void saveSlot4()
{
    g_slotChosen = 3;
    if (g_slotsInUse[g_slotChosen]) {
        g_frontendPage = g_overwritePage;
        return;
    }
    g_frontendPage = g_difficultyNewPage;
}

// 0x8007A8CC
void playWithoutSaving()
{
    g_frontendPage = g_difficultyNoSavePage;
}

// 0x8007A8D8
void toWillDeleteSave()
{
    g_frontendPage = g_willDeleteSavePage;
}

// 0x8007A8E4
void toWillDeleteLoad()
{
    g_frontendPage = g_willDeleteLoadPage;
}

// 0x8007A8F0
void backToMainPage()
{
    g_frontendPage = g_mainPage;
}

// 0x8007A8FC
void makeSaveFile()  // makes the save file
{
    resetSave();
    int done;
    if (!writeSaveSlot(0, &done)) {
        g_frontendPage = g_createFailedPage;
    } else if (done) {
        g_frontendPage = g_saveSlotsPage;
    } else {
        g_saveStartFrame = getTaskManager()->mFrame;
        g_frontendPage = g_savingPage;
    }
}

// 0x8007A968
void toDifficultyPage()
{
    g_frontendPage = g_difficultyNewPage;
}

// 0x8007A974
void toDifficultyPage2()
{
    g_frontendPage = g_difficultyNewPage;
}

// 0x8007A980
void formatCardSaving()
{
    formatCardSlot(0);
    int done;
    if (!getLoadProgress(&done)) {
        g_frontendPage = g_formatFailedSavePage;
    } else if (!done) {
        g_frontendPage = g_formattingSavePage;
    } else {
        g_frontendPage = g_savingPage;
        newGameCheckCards(1);
    }
}

// 0x8007A9E8
void formatCardLoading()
{
    formatCardSlot(0);
    int done;
    if (!getLoadProgress(&done)) {
        g_frontendPage = g_formatFailedLoadPage;
    } else if (!done) {
        g_frontendPage = g_formattingLoadPage;
    } else {
        g_frontendPage = g_loadSlotsPage;
    }
}

// 0x8007AA40
void deleteSaveAndBack()
{
    deleteGameSave();
    g_frontendPage = g_mainPage;
}

// 0x8007AA68
void easySaving()
{
    newMissions();
    g_pMissionTracker->newGame(0, g_slotChosen);
    startSlotLevel(1, g_slotChosen);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = &start;
}

// 0x8007AB08
void normalSaving()
{
    newMissions();
    g_pMissionTracker->newGame(1, g_slotChosen);
    startSlotLevel(1, g_slotChosen);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = &start;
}

// 0x8007ABA8
void hardSaving()
{
    newMissions();
    g_pMissionTracker->newGame(2, g_slotChosen);
    startSlotLevel(1, g_slotChosen);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = &start;
}

// 0x8007AC48
void easyNoSave()
{
    newMissions();
    g_pMissionTracker->newGame(0, g_slotChosen);
    startSlotLevel(0, g_slotChosen);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = &start;
}

// 0x8007ACE8
void normalNoSave()
{
    newMissions();
    g_pMissionTracker->newGame(1, g_slotChosen);
    startSlotLevel(0, g_slotChosen);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = &start;
}

// 0x8007AD88
void hardNoSave()
{
    newMissions();
    g_pMissionTracker->newGame(2, g_slotChosen);
    startSlotLevel(0, g_slotChosen);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = &start;
}

// 0x8007AE28
int updateSaving(FrontendPage* page)  // saving
{
    int status;
    int result = getSaveProgress(&status);
    fn_800C6ED8(result);
    int done = 0;
    int next = g_frontendPage;
    switch (result) {
    case 2:
        done = 1;
        break;
    case 4:
    case 0xF:
        next = g_saveFailedPage;
        break;
    case 10:
        next = g_brokenCardPage;
        break;
    case 3:
        next = g_noSpacePage;
        break;
    case 0xE:
        break;
    default:
        fn_800C6ED8(result);
        next = g_saveFailedPage;
        done = 0;
        break;
    }
    g_frontendPage = next;
    return done;
}

// 0x8007AEDC
int updateFormatLoading(FrontendPage* page)  // formatting (loading)
{
    int done;
    if (!getLoadProgress(&done)) {
        g_frontendPage = g_formatFailedLoadPage;
        return 0;
    }
    return done;
}

// 0x8007AF1C
int updateFormatSaving(FrontendPage* page)  // formatting (saving)
{
    int done;
    if (!getLoadProgress(&done)) {
        g_frontendPage = g_formatFailedSavePage;
        return 0;
    }
    if (done) {
        newGameCheckCards(1);
    }
    return 0;
}

// 0x8007AF70
void noAction()
{
}

// 0x8007AF74
int noUpdate(FrontendPage* page)
{
    return 0;
}

// 0x80072294
void reloadFrontendTextures()  // reloads the textures
{
    g_selectionTexture = findTexture("frontend/select_violet.tif", 0);
    g_backButtonTexture = findTexture("frontend/back_blue.tif", 0);
    g_levelsTexture = findTexture("frontend/offlomedhi.tif", 0);
    g_switchTexture = findTexture("frontend/offon.tif", 0);
    g_brightArrowTexture = findTexture("frontend/arrow_bright.tif", 0);
    g_arrowTexture = findTexture("frontend/arrow.tif", 0);
    g_font = (Font*)findFont("font/quagmiremedium32", 0);
    ELEM_ASSERT(1750, g_font);
    for (int i = 0; i < g_frontendPageCount; i++) {
        g_frontendPages[i].reloadItemTextures();
    }
}

// 0x80072400
void buildPages()  // builds the pages
{
    // NON-MATCHING: the original calls
    // __14Class_800709CCPCcRC15Struct_80078F5CPFv_vPFP14Class_800709CCi_vi where ours inlines it;
    // ours calls formatText, findTexture where the original inlines it; the original copies a
    // struct field by field where ours copies words; 1796 of 6338 instructions differ (ours has 185
    // more), starting before the call to __14Class_800FBE84PCc.
    if (g_frontendSetUp) {
        return;
    }
    g_frontendSetUp = 1;
    ConfigTable uiTable("uiSettings");
    g_selectButtonX = (int)uiTable.getFloat("backAlonePosX", g_selectButtonX);
    g_selectButtonY = (int)uiTable.getFloat("backAlonePosY", g_selectButtonY);
    g_backButtonX = (int)uiTable.getFloat("backRightPosX", g_backButtonX);
    g_backButtonY = (int)uiTable.getFloat("backRightPosY", g_backButtonY);
    g_selectButtonBackX = (int)uiTable.getFloat("selectLeftPosX", g_selectButtonBackX);
    g_selectButtonBackY = (int)uiTable.getFloat("selectLeftPosY", g_selectButtonBackY);
    g_mainPage = addFrontendPage();
    g_saveSlotsPage = addFrontendPage();
    g_loadSlotsPage = addFrontendPage();
    g_optionsPage = addFrontendPage();
    g_noSpacePage = addFrontendPage();
    g_newGamePage = addFrontendPage();
    g_noCardsPage = addFrontendPage();
    g_formatSavePage = addFrontendPage();
    g_formatLoadPage = addFrontendPage();
    g_badSavePage = addFrontendPage();
    g_strangeDevicePage = addFrontendPage();
    g_difficultyNewPage = addFrontendPage();
    g_difficultyNoSavePage = addFrontendPage();
    g_overwritePage = addFrontendPage();
    g_emptySlotPage = addFrontendPage();
    g_wrongLanguageSavePage = addFrontendPage();
    g_wrongLanguageLoadPage = addFrontendPage();
    g_brokenCardPage = addFrontendPage();
    g_corruptFilePage = addFrontendPage();
    g_saveFailedPage = addFrontendPage();
    g_loadFailedPage = addFrontendPage();
    g_willDeleteSavePage = addFrontendPage();
    g_willDeleteLoadPage = addFrontendPage();
    g_createFailedPage = addFrontendPage();
    g_formatFailedSavePage = addFrontendPage();
    g_formatFailedLoadPage = addFrontendPage();
    g_formattingSavePage = addFrontendPage();
    g_formattingLoadPage = addFrontendPage();
    g_savingPage = addFrontendPage();
    g_autosavePage = addFrontendPage();
    g_unlockablesPage = addFrontendPage();
    g_dashboardPage = addFrontendPage();
    g_noPage = addFrontendPage();
    g_selectionTexture = findTexture("frontend/select_violet.tif", 0);
    g_backButtonTexture = findTexture("frontend/back_blue.tif", 0);
    g_levelsTexture = findTexture("frontend/new/offlomedhi.tif", 0);
    g_switchTexture = findTexture("frontend/new/offlomedhi.tif", 0);
    g_brightArrowTexture = findTexture("frontend/arrow_bright.tif", 0);
    g_arrowTexture = findTexture("frontend/arrow.tif", 0);

    FrontendPage* page;
    page = &g_frontendPages[g_mainPage];
    page->addItem(new FrontendButton("newgame", ScreenPoint(192.0f, 96.0f), chooseNewGame));
    page->addItem(new FrontendButton("loadgame", ScreenPoint(192.0f, 96.0f), loadGameCheckCards));
    page->addItem(new FrontendButton("chronicles", ScreenPoint(192.0f, 96.0f), checkUnlockedMovies));
    page->addItem(new FrontendButton("options", ScreenPoint(192.0f, 96.0f), chooseOptions));
    page->spaceItems(-230.0f, 90.0f, -96.0f);
    page->select(-1);
    page->mBackPage = -1;

    page = &g_frontendPages[g_optionsPage];
    ConfigTable settings("settings");
    unsigned int music = 2;
    music = (int)settings.getFloat("defaultMusic", music);
    unsigned int sound = 3;
    sound = (int)settings.getFloat("defaultSound", sound);
    int rumble = 1;
    rumble = (int)settings.getFloat("defaultRumble", rumble);
    page->addItem(new FrontendLevelSetting("music", ScreenPoint(192.0f, 96.0f), music, frontendMusicVolume));
    page->addItem(new FrontendLevelSetting("sound", ScreenPoint(192.0f, 96.0f), sound, frontendSoundVolume));
    page->addItem(new FrontendSwitch("rumble", ScreenPoint(192.0f, 96.0f), rumble, frontendRumble));
    page->addItem(new FrontendButton("default", ScreenPoint(192.0f, 96.0f), resetOptions));
    page->spreadItems(-250.0f, 120.0f, -200.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_loadSlotsPage];
    page->setTitle("game_title");
    page->setTitleAt(ScreenPoint(0.0f, 133.0f));
    page->addItem(new FrontendSlotButton("slot_1", ScreenPoint(168.0f, 84.0f), loadSlot1, loadSlotProgress, 0));
    page->addItem(new FrontendSlotButton("slot_2", ScreenPoint(168.0f, 84.0f), loadSlot2, loadSlotProgress, 1));
    page->addItem(new FrontendSlotButton("slot_3", ScreenPoint(168.0f, 84.0f), loadSlot3, loadSlotProgress, 2));
    page->addItem(new FrontendSlotButton("slot_4", ScreenPoint(168.0f, 84.0f), loadSlot4, loadSlotProgress, 3));
    page->spreadItems(-255.0f, 21.0f, -150.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_saveSlotsPage];
    page->setTitle("game_title");
    page->setTitleAt(ScreenPoint(0.0f, 133.0f));
    page->addItem(new FrontendSlotButton("slot_1", ScreenPoint(168.0f, 84.0f), saveSlot1, saveSlotProgress, 0));
    page->addItem(new FrontendSlotButton("slot_2", ScreenPoint(168.0f, 84.0f), saveSlot2, saveSlotProgress, 1));
    page->addItem(new FrontendSlotButton("slot_3", ScreenPoint(168.0f, 84.0f), saveSlot3, saveSlotProgress, 2));
    page->addItem(new FrontendSlotButton("slot_4", ScreenPoint(168.0f, 84.0f), saveSlot4, saveSlotProgress, 3));
    page->spreadItems(-255.0f, 21.0f, -150.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_noSpacePage];
    page->setTitle("no_space");
    page->setTitleAt(ScreenPoint(0.0f, 55.0f));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -140.0f, -200.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_newGamePage];
    page->setTitle("new_game_query");
    page->setTitleAt(ScreenPoint(0.0f, 110.0f));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), makeSaveFile));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -60.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_noCardsPage];
    page->setTitle("no_cards");
    page->setTitleAt(ScreenPoint(0.0f, 120.0f));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_formatSavePage];
    page->setTitle("format_card");
    page->setTitleAt(ScreenPoint(0.0f, 110.0f));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("format", ScreenPoint(192.0f, 96.0f), formatCardSaving));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -40.0f, -180.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_formatLoadPage];
    page->setTitle("format_card");
    page->setTitleAt(ScreenPoint(0.0f, 110.0f));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("format", ScreenPoint(192.0f, 96.0f), formatCardLoading));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -40.0f, -180.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_badSavePage];
    page->setTitle("bad_savegame");
    page->setTitleAt(ScreenPoint(0.0f, 105.0f));
    page->addItem(new FrontendButton("ok", ScreenPoint(192.0f, 96.0f), deleteSaveAndBack));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_difficultyNewPage];
    page->setTitle("select_difficulty");
    page->setTitleAt(ScreenPoint(-134.0f, 150.0f));
    page->addItem(new FrontendButton("easy", ScreenPoint(192.0f, 96.0f), easySaving));
    page->addItem(new FrontendButton("normal", ScreenPoint(192.0f, 96.0f), normalSaving));
    page->addItem(new FrontendButton("hard", ScreenPoint(192.0f, 96.0f), hardSaving));
    page->spreadItems(-230.0f, 40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_difficultyNoSavePage];
    page->setTitle("select_difficulty");
    page->setTitleAt(ScreenPoint(-134.0f, 150.0f));
    page->addItem(new FrontendButton("easy", ScreenPoint(192.0f, 96.0f), easyNoSave));
    page->addItem(new FrontendButton("normal", ScreenPoint(192.0f, 96.0f), normalNoSave));
    page->addItem(new FrontendButton("hard", ScreenPoint(192.0f, 96.0f), hardNoSave));
    page->spreadItems(-230.0f, 40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_overwritePage];
    page->setTitle("overwrite_query");
    page->setTitleAt(ScreenPoint(0.0f, 120.0f));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), toDifficultyPage2));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_saveSlotsPage;

    page = &g_frontendPages[g_emptySlotPage];
    page->setTitle("cant_load_empty_slot");
    page->setTitleAt(ScreenPoint(0.0f, 120.0f));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), toDifficultyPage));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_loadSlotsPage;

    page = &g_frontendPages[g_strangeDevicePage];
    page->setTitle("strange_device");
    page->setTitleAt(ScreenPoint(0.0f, 105.0f));
    page->addItem(new FrontendButton("ok", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_wrongLanguageLoadPage];
    page->setTitle("wrong_language");
    page->setTitleAt(ScreenPoint(0.0f, 105.0f));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("format", ScreenPoint(192.0f, 96.0f), toWillDeleteLoad));
    page->spreadItems(-230.0f, -50.0f, -180.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_wrongLanguageSavePage];
    page->setTitle("wrong_language");
    page->setTitleAt(ScreenPoint(0.0f, 105.0f));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("format", ScreenPoint(192.0f, 96.0f), toWillDeleteSave));
    page->spreadItems(-230.0f, -50.0f, -180.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_brokenCardPage];
    page->setTitle("broken_card");
    page->setTitleAt(ScreenPoint(0.0f, 105.0f));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -70.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_saveFailedPage];
    page->setTitle("failed_making_savefile");
    page->setTitleAt(ScreenPoint(0.0f, 120.0f));
    page->addItem(new FrontendButton("ok", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_loadFailedPage];
    page->setTitle("failed_loading_savefile");
    page->setTitleAt(ScreenPoint(0.0f, 120.0f));
    page->addItem(new FrontendButton("ok", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_corruptFilePage];
    page->setTitle("corrupt_file");
    page->setTitleAt(ScreenPoint(0.0f, 120.0f));
    page->addItem(new FrontendButton("ok", ScreenPoint(192.0f, 96.0f), deleteSaveAndBack));
    page->spreadItems(-230.0f, -40.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_loadSlotsPage;

    page = &g_frontendPages[g_willDeleteSavePage];
    page->setTitle("will_delete_query");
    page->setTitleAt(ScreenPoint(0.0f, 90.0f));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), formatCardLoading));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -75.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_loadSlotsPage;

    page = &g_frontendPages[g_willDeleteLoadPage];
    page->setTitle("will_delete_query");
    page->setTitleAt(ScreenPoint(0.0f, 90.0f));
    page->addItem(new FrontendButton("yes", ScreenPoint(192.0f, 96.0f), formatCardSaving));
    page->addItem(new FrontendButton("no", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->spreadItems(-230.0f, -75.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_loadSlotsPage;

    page = &g_frontendPages[g_createFailedPage];
    page->setTitle("failed_making_savefile");
    page->setTitleAt(ScreenPoint(0.0f, 90.0f));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -75.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_savingPage];
    page->setTitle("saving_wait");
    page->setTitleAt(ScreenPoint(0.0f, 30.0f));
    page->mBackPage = g_saveSlotsPage;
    page->mRunner = updateSaving;
    {
        FrontendAnimation* made = new FrontendAnimation("frontend/progress/jack_load_00", 15, 5);
        made->mPosition = ScreenPoint(-20.0f, -145.0f);
        page->addItem(made);
    }

    page = &g_frontendPages[g_formattingLoadPage];
    page->setTitle("formatting_wait");
    page->setTitleAt(ScreenPoint(0.0f, 30.0f));
    page->mBackPage = g_mainPage;
    page->mRunner = updateFormatLoading;
    {
        FrontendAnimation* made = new FrontendAnimation("frontend/progress/jack_load_00", 15, 5);
        made->mPosition = ScreenPoint(-20.0f, -140.0f);
        page->addItem(made);
    }

    page = &g_frontendPages[g_formattingSavePage];
    page->setTitle("formatting_wait");
    page->setTitleAt(ScreenPoint(0.0f, 30.0f));
    page->mBackPage = g_mainPage;
    page->mRunner = updateFormatSaving;
    {
        FrontendAnimation* made = new FrontendAnimation("frontend/progress/jack_load_00", 15, 5);
        made->mPosition = ScreenPoint(-20.0f, -140.0f);
        page->addItem(made);
    }

    page = &g_frontendPages[g_formatFailedLoadPage];
    page->setTitle("failed_formatting_card");
    page->setTitleAt(ScreenPoint(0.0f, 90.0f));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -75.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_formatFailedSavePage];
    page->setTitle("failed_formatting_card");
    page->setTitleAt(ScreenPoint(0.0f, 90.0f));
    page->addItem(new FrontendButton("retry", ScreenPoint(192.0f, 96.0f), backToMainPage));
    page->addItem(new FrontendButton("no_save", ScreenPoint(192.0f, 96.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -75.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_autosavePage];
    page->setTitle("autosave_instructions");
    page->setTitleAt(ScreenPoint(0.0f, 70.0f));
    page->addItem(new FrontendButton("ok", ScreenPoint(192.0f, 96.0f), toDifficultyPage));
    page->spreadItems(-230.0f, -115.0f, -160.0f);
    page->select(-1);
    {
        FrontendAnimation* made = new FrontendAnimation("frontend/progress/jack_save_00", 15, 5);
        made->mPosition = ScreenPoint(90.0f, -120.0f);
        page->addDecoration(made);
    }
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_unlockablesPage];
    page->setTitle("unlockable_chronicles");
    page->setTitleAt(ScreenPoint(0.0f, 160.0f));
    page->addItem(new FrontendUnlockable("unlockable_1", ScreenPoint(160.0f, 80.0f), playMovie1, movieUnlocked, 0));
    page->addItem(new FrontendUnlockable("unlockable_2", ScreenPoint(160.0f, 80.0f), playMovie2, movieUnlocked, 1));
    page->addItem(new FrontendUnlockable("unlockable_3", ScreenPoint(160.0f, 80.0f), playMovie3, movieUnlocked, 2));
    page->spreadItems(-230.0f, 50.0f, -160.0f);
    page->select(-1);
    page->mBackPage = g_mainPage;

    page = &g_frontendPages[g_dashboardPage];
    page->setTitle("xbox_dashboard");
    page->setTitleAt(ScreenPoint(0.0f, 70.0f));
    page->addItem(new FrontendButton("no_save", ScreenPoint(160.0f, 80.0f), playWithoutSaving));
    page->spreadItems(-230.0f, -115.0f, -160.0f);
    page->select(-1);
    g_frontendPage = g_mainPage;
    page->mBackPage = g_noPage;
    (g_frontendPages[g_noPage]).mRunner = noUpdate;
}

// 0x80078424
void drawFrontEndSafeAreas()  // draws the safe areas
{
    // NON-MATCHING: 30 of 142 instructions differ, starting before the call to setImmediateMaterial.
    if (g_tvSafeTitle.getValue()) {
        Size2D size = getScreenSize();
        float halfHeight = size.mHeight * 0.5;
        float high = halfHeight * 0.8f;
        float halfWidth = size.mWidth * 0.5;
        float innerHalfWidth = halfWidth * 0.8f;
        setImmediateMaterial(Vec4(1.0f, 0.0f, 0.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-halfWidth, -halfHeight, halfWidth + halfWidth, halfHeight - high);
        addRect(-halfWidth, high, halfWidth + halfWidth, halfHeight - high);
        addRect(-halfWidth, -high, halfWidth - innerHalfWidth, high + high);
        addRect(innerHalfWidth, -high, halfWidth - innerHalfWidth, high + high);
    }
    if (g_tvSafeAction.getValue()) {
        Size2D size = getScreenSize();
        float halfHeight = size.mHeight * 0.5;
        float high = halfHeight * 0.9f;
        float halfWidth = size.mWidth * 0.5;
        float innerHalfWidth = halfWidth * 0.9f;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-halfWidth, -halfHeight, halfWidth + halfWidth, halfHeight - high);
        addRect(-halfWidth, high, halfWidth + halfWidth, halfHeight - high);
        addRect(-halfWidth, -high, halfWidth - innerHalfWidth, high + high);
        addRect(innerHalfWidth, -high, halfWidth - innerHalfWidth, high + high);
    }
}

// 0x8007AF7C
void drawFrontend()  // draws the menu
{
    drawFrontEndSafeAreas();
    g_frontendPulse = (float)g_frontendFrame / ((float)g_frontendPulsePeriod * 0.5f);
    if (1.0f < g_frontendPulse) {
        g_frontendPulse = 2.0f - g_frontendPulse;
    }
    g_frontendFrame = (g_frontendFrame + 1) % g_frontendPulsePeriod;
    g_frontendPages[g_frontendPage].drawPage();
}

// 0x8007865C
void FrontendPage::selectPrevious()
{
    if (--mSelected < 0) {
        mSelected = 0;
    } else {
        playMenuSound("frontend/change");
    }
    select(-1);
}

// 0x80078740
void FrontendPage::selectNext()
{
    unsigned int count = mItems.size();
    if (++mSelected >= count) {
        mSelected = count - 1;
    } else {
        playMenuSound("frontend/change");
    }
    select(-1);
}

// 0x8007B044
void FrontendPage::choose()
{
    if (mSelected < mItems.size()) {
        mItems[mSelected]->onChoose();
        playMenuSound("frontend/select");
    }
}

// 0x8007B0D8
void FrontendPage::goBack()
{
    if (mSelected >= mItems.size()) {
        return;
    }
    if (mBackPage < 0) {
        return;
    }
    g_frontendPage = mBackPage;
}

// 0x8007B108
void FrontendPage::pressLeft()
{
    if (mSelected < mItems.size()) {
        mItems[mSelected]->onLeft();
    }
}

// 0x8007B160
void FrontendPage::pressRight()
{
    if (mSelected < mItems.size()) {
        mItems[mSelected]->onRight();
    }
}

// 0x80078834
int updateFrontEnd()  // moves through the menu with the pad
{
    // NON-MATCHING: the original calls FrontendPage::selectPrevious where ours inlines it; ours
    // calls findSoundResource, playSoundOnce where the original inlines it; the original's stack frame is
    // 0x8 bytes smaller; an if/else is laid out the other way round; 132 of 284 instructions differ
    // (ours has 40 more), starting before the call to getPad.
    float repeatTime = 0.05f;
    int moved = 0;
    PadState* pad = getPad(g_playerPad);
    FrontendPage* page = &g_frontendPages[g_frontendPage];
    std::vector<GameMenuItem*>::iterator it;
    for (it = page->mItems.begin(); it != page->mItems.end(); it++) {
        (*it)->onFrame();
    }
    for (it = page->mDecorations.begin(); it != page->mDecorations.end(); it++) {
        (*it)->onFrame();
    }
    if (page->mRunner ? page->mRunner(page) : 0) {
        g_frontendPage = page->mBackPage;
    }
    if (page->mRunner) {
        return moved;
    }
    if (pressedButton(pad, 0)) {
        page->choose();
    } else if (pressedButton(pad, 1)) {
        page->goBack();
    } else {
        static int pushed[3];
        for (int i = 0; i < 3; i++) {
            PadAxis& stick = pad->mAxes[i];
            if (pushed[i]) {
                if (stick.mX >= -repeatTime && stick.mX <= repeatTime && stick.mY >= (-repeatTime) && stick.mY <= repeatTime) {
                pushed[i] = 0;
            }
            } else {
                if (stick.mX < -repeatTime) {
                    pushed[i] = 1;
                    page->pressLeft();
                } else if (stick.mX > repeatTime) {
                    pushed[i] = 1;
                    page->pressRight();
                } else if (stick.mY < -repeatTime) {
                    pushed[i] = 1;
                    page->selectNext();
                } else if (stick.mY > repeatTime) {
                    pushed[i] = 1;
                    page->selectPrevious();
                } else {
                    continue;
                }
                moved = 1;
            }
        }
        return moved;
    }
    return 1;
}

// 0x80078C04
void returnToMainPage()  // back to the main page
{
    // NON-MATCHING: 29 of 86 instructions differ (ours has 5 more).
    int i = g_mainPage;
    g_frontendPage = i;
    g_frontendPages[i].reset();
    g_frontendPages[i].select(-1);
}

// 0x8007B264
inline void formatText40(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x28, fmt, args);
    va_end(args);
    buf[0x27] = 0;
}

#include "elem/unk_static48.h"

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

inline void* findFont(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), set);
}

#include "elem/unk_static88.h"
