#line 2 "c:/ad/jack/src/jackmain/pausemenu.cpp"
// The pause menu: resume, stats, options (music, sound, rumble, defaults) and quit with a "quit?"
// page. The names are made up; the functions whose purpose is unknown keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/bent/pad.h"
#include "elem/bent/vecmath.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/font.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/gamemenu.h"
#include "jackmain/options.h"
#include "jackmain/pausemenu.h"
#include "jackmain/ui.h"
#include "elem/unk_basicstring.h"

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

class ResourceSet;
class Hud;
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a textured rectangle
void playMenuSound(const char* name);  // plays a sound (jackmain/frontend.cpp)
void pauseAllSounds();  // pauses the sounds
void resumeAllSounds();  // resumes them

inline void formatText(char* buf, const char* fmt, ...);
inline void* findTexture(const char* name, ResourceSet* set);  // a texture
inline void* findFont(const char* name, ResourceSet* set);  // a font

extern int g_playerPad;
extern void* g_selectionTexture;  // jackmain/frontend.cpp
extern void* g_backButtonTexture;  // the back button's
extern int g_selectButtonX;  // where the select button goes alone (jackmain/frontend.cpp)
extern int g_selectButtonY;
extern int g_selectButtonBackX;  // where it goes with a back button
extern int g_selectButtonBackY;
extern int g_backButtonX;  // where the back button goes
extern int g_backButtonY;

int g_pausePulse = 0;  // the selection's pulse
int g_pausePulsePeriod = 30;  // its period in frames
int g_pausePageCount = 0;
static Font* g_font = 0;
float g_pauseSwitchArrowPlaces[2] = {30.0f, 110.0f};  // where the switch's arrow goes
float g_settingBarOffset = 69.0f;  // how far the setting's bar is above the item
float g_settingArrowOffset = 63.0f;  // and its arrow below that

float g_sliderArrowPlaces[4] = {5.0f, 46.0f, 103.0f, 156.0f};  // where the slider's arrow goes
int lbl_8026D858[16] = {0};

int g_pauseChoice;  // what was chosen
float g_pauseSelectionBrightness;  // the selection's brightness
int g_pausePage;  // the page shown
int g_pauseMainPage;  // the main page
int g_pauseOptionsPage;  // the options
int g_pauseQuitPage;  // "quit?"
void* g_sliderTexture;  // the slider's bar
void* g_pauseSwitchTexture;  // the switch's
void* g_pauseArrowTexture;  // the arrow
void* g_pauseBrightArrowTexture;  // the bright arrow
int lbl_803BFDF0;
int lbl_803BFDF4;
int lbl_803BFDF8;
int lbl_803BFDFC;

#include "jackmain/screenpoint.h"

// Draws a string with a font, returning where it ends (first copy in jackmain/frontend.cpp)
// NON-MATCHING: this copy is emitted at the end of the file; the original's comes with the
// __node_alloc pair, before the static initializer (and is 0x14 bytes smaller)
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T text) NAMED_RETURN(result)
{
    NAMED_RETURN_DECL(ScreenPoint, result)
    Vec pos(at.mX, at.mY, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T cur = text; *cur; cur++) {
        const Glyph& glyph = font->getGlyph(*cur);
        drawGlyph(glyph, pos, up, right);
        pos.mX = scale * glyph.mAdvance + pos.mX;
    }
    result.mX = pos.mX;
    result.mY = pos.mY;
    NAMED_RETURN_END(result)
}

// A button: a texture and a bright one by name, and what choosing it does
class PauseButton : public GameMenuItem {
public:
    PauseButton(const char* name, ScreenPoint size, void (*fn)(void*), void* arg);
    virtual void drawItem();
    // 0x80098D34
    virtual void onLeft() {}
    // 0x80098D38
    virtual void onRight() {}
    virtual void onChoose();
    virtual void reloadTextures();
    // 0x80098D3C
    virtual int showsSelectButton() { return 1; }

    /* 0x010 */ void (*mCallback)(void* arg);  // called when it is chosen
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ char mDarkName[0x100];
    /* 0x11C */ char mBrightName[0x100];
    /* 0x21C */ void* mArg;
    /* 0x220 */ ScreenPoint mSize;
};

// A button with a line of text next to it
class PauseTextButton : public PauseButton {
public:
    PauseTextButton(const char* name, const ScreenPoint& size, void (*fn)(void*),
                   void (*update)(PauseTextButton*, void*), void* arg);
    virtual void drawItem();
    // 0x80098D44
    virtual void onFrame() { mUpdate(this, mUpdateArg); }

    /* 0x228 */ void (*mUpdate)(PauseTextButton* item, void* arg);  // fills in the text
    /* 0x22C */ void* mUpdateArg;
    /* 0x230 */ char mText[0x28];
};

// A setting with four levels (off, low, medium, high)
class PauseLevelSetting : public GameMenuItem {
public:
    PauseLevelSetting(const char* name, const ScreenPoint& size, int def, int value, void (*fn)(int));
    virtual void drawItem();
    virtual void onLeft();
    virtual void onRight();
    // 0x80098D74
    virtual void onChoose() {}
    virtual void resetDefault();
    virtual void reloadTextures();

    /* 0x010 */ void (*mCallback)(int value);  // called when it changes
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ ScreenPoint mSize;
    /* 0x024 */ int mValue;
    /* 0x028 */ int mDefault;
    /* 0x02C */ char mDarkName[0x100];
    /* 0x12C */ char mBrightName[0x100];
};

// A setting that is off or on
class PauseSwitch : public GameMenuItem {
public:
    PauseSwitch(const char* name, const ScreenPoint& size, int def, int value, void (*fn)(int));
    virtual void drawItem();
    virtual void onLeft();
    virtual void onRight();
    // 0x80098D78
    virtual void onChoose() {}
    virtual void resetDefault();
    virtual void reloadTextures();

    /* 0x010 */ void (*mCallback)(int value);  // called when it changes
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ ScreenPoint mSize;
    /* 0x024 */ int mValue;
    /* 0x028 */ int mDefault;
    /* 0x02C */ char mDarkName[0x100];
    /* 0x12C */ char mBrightName[0x100];
};

// 0x80098D7C
GameMenuItem::GameMenuItem() : mSelected(0)
{
    
}

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x100, fmt, args);
    va_end(args);
    (*(buf + 0xFF)) = 0;
}

// 0x80098E4C
PauseButton::PauseButton(const char* name, ScreenPoint size, void (*fn)(void*), void* arg)
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    mCallback = fn;
    mDarkName[0] = 0;
    mBrightName[0] = 0;
    mArg = arg;
    mSize.mX = size.mX;
    mSize.mY = size.mY;
    formatText(mDarkName, "pausemenu/%sdark.tif", name);
    formatText(mBrightName, "pausemenu/%sbright.tif", name);
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
}

// 0x80098F0C
void PauseButton::reloadTextures()
{
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
}

// 0x80098F54
void PauseButton::onChoose()
{
    if (mCallback) {
        mCallback(mArg);
    }
}

// 0x80098F88
PauseTextButton::PauseTextButton(const char* name, const ScreenPoint& size, void (*fn)(void*),
                               void (*update)(PauseTextButton*, void*), void* arg)
    : PauseButton(name, size, fn, arg)
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    mUpdate = update;
    mUpdateArg = arg;
    mText[0] = 0;
}

// 0x80099074
PauseLevelSetting::PauseLevelSetting(const char* name, const ScreenPoint& size, int def, int value, void (*fn)(int))
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    mSize.mX = size.mX;
    mSize.mY = size.mY;
    mValue = value;
    mDefault = def;
    mDarkName[0] = 0;
    mBrightName[0] = 0;
    formatText(mDarkName, "pausemenu/%sdark.tif", name);
    formatText(mBrightName, "pausemenu/%sbright.tif", name);
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
    mCallback = fn;
}

// 0x8009913C
void PauseLevelSetting::reloadTextures()
{
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
}

// 0x80099184
void PauseLevelSetting::onLeft()
{
    if (--mValue < 0) {
        mValue = 0;
    }
    if (mCallback) {
        mCallback(mValue);
    }
}

// 0x800991D4
void PauseLevelSetting::onRight()
{
    if (++mValue > 3) {
        mValue = 3;
    }
    if (mCallback) {
        mCallback(mValue);
    }
}

// 0x80099224
void PauseLevelSetting::resetDefault()
{
    mValue = mDefault;
    if (mCallback) {
        mCallback(mDefault);
    }
}

// 0x80099260
PauseSwitch::PauseSwitch(const char* name, const ScreenPoint& size, int def, int value, void (*fn)(int))
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    mSize.mX = size.mX;
    mSize.mY = size.mY;
    mValue = value;
    mDefault = def;
    mDarkName[0] = 0;
    mBrightName[0] = 0;
    formatText(mDarkName, "pausemenu/%sdark.tif", name);
    formatText(mBrightName, "pausemenu/%sbright.tif", name);
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
    mCallback = fn;
}

// 0x80099328
void PauseSwitch::reloadTextures()
{
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
}

// 0x80099370
void PauseSwitch::onLeft()
{
    if (--mValue < 0) {
        mValue = 0;
    }
    if (mCallback) {
        mCallback(mValue);
    }
}

// 0x800993C0
void PauseSwitch::onRight()
{
    if (++mValue > 1) {
        mValue = 1;
    }
    if (mCallback) {
        mCallback(mValue);
    }
}

// 0x80099410
void PauseSwitch::resetDefault()
{
    mValue = mDefault;
    if (mCallback) {
        mCallback(mDefault);
    }
}

// 0x80096F40
void PauseButton::drawItem()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_pauseSelectionBrightness), mBright, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, mSize.mX, mSize.mY);
    }
}

// 0x8009705C
void PauseTextButton::drawItem()
{
    // NON-MATCHING: 14 of 141 instructions differ, starting before the call to assertFailed.
    ELEM_ASSERT(181, g_font);
    selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    ScreenPoint off(2.0f, 32.0f);
    ScreenPoint at = mPosition + off;
    at.mX += mSize.mX;
    drawText(1.0f, g_font, at, (const char*)mText);
    float brightness = g_pauseSelectionBrightness;
    if (!mSelected) {
        brightness = 1.0f;
    }
    ELEM_ASSERT(200, g_font);
    selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, brightness)));
    off = ScreenPoint(0.0f, 34.0f);
    at = mPosition + off;
    at.mX += mSize.mX;
    drawText(1.0f, g_font, at, (const char*)mText);
    PauseButton::drawItem();
}

// 0x80097290
void PauseLevelSetting::drawItem()
{
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_pauseSelectionBrightness), mBright, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, mSize.mX, mSize.mY);
    }
    const ScreenPoint& pos = mPosition;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_sliderTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX, pos.mY - g_settingBarOffset, mSize.mX, mSize.mY);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_pauseArrowTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX + g_sliderArrowPlaces[mValue], pos.mY - g_settingBarOffset + g_settingArrowOffset, 24.0f, 24.0f);
    if (mSelected) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_pauseSelectionBrightness), g_pauseBrightArrowTexture, 0.0f, 0xC0000, 0);
        addRect(pos.mX + g_sliderArrowPlaces[mValue], pos.mY - g_settingBarOffset + g_settingArrowOffset, 24.0f, 24.0f);
    }
}

// 0x800974EC
void PauseSwitch::drawItem()
{
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_pauseSelectionBrightness), mBright, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize.mX, mSize.mY);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, mSize.mX, mSize.mY);
    }
    const ScreenPoint& pos = mPosition;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_pauseSwitchTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX, pos.mY - g_settingBarOffset, mSize.mX, mSize.mY);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_pauseArrowTexture, 0.0f, 0xC0000, 0);
    addRect(pos.mX + g_pauseSwitchArrowPlaces[mValue], pos.mY - g_settingBarOffset + g_settingArrowOffset, 24.0f, 24.0f);
    if (mSelected) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_pauseSelectionBrightness), g_pauseBrightArrowTexture, 0.0f, 0xC0000, 0);
        addRect(pos.mX + g_pauseSwitchArrowPlaces[mValue], pos.mY - g_settingBarOffset + g_settingArrowOffset, 24.0f, 24.0f);
    }
}

// 0x80097744
void PauseMenu::reloadMenuTextures()
{
    g_selectionTexture = findTexture("pausemenu/select_violet.tif", 0);
    g_backButtonTexture = findTexture("pausemenu/back_blue.tif", 0);
    g_sliderTexture = findTexture("pausemenu/offlomedhi.tif", 0);
    g_pauseSwitchTexture = findTexture("pausemenu/offon.tif", 0);
    g_pauseBrightArrowTexture = findTexture("pausemenu/arrowbright.tif", 0);
    g_pauseArrowTexture = findTexture("pausemenu/arrowdark.tif", 0);
    g_font = (Font*)findFont("font/quagmiremedium32", 0);
    ELEM_ASSERT(627, g_font);
    for (int i = 0; i < g_pausePageCount; i++) {
        getPage(i)->reloadItemTextures();
    }
}

// 0x8009944C
void pauseResume(void* arg)  // resume
{
    g_pauseChoice = 0;
}

// 0x80099458
void pauseStats(void* arg)  // stats
{
    g_pauseChoice = 1;
}

// 0x80099464
void pauseOptions(void* arg)  // options
{
    g_pausePage = g_pauseOptionsPage;
}

// 0x80099470
void pauseQuit(void* arg)  // quit
{
    g_pausePage = g_pauseQuitPage;
    ((PauseMenu*)arg)->mQuitPage->select(1);
}

// 0x800994A0
void pauseYes(void* arg)  // yes
{
    g_pauseChoice = 2;
}

// 0x800994AC
void pauseNo(void* arg)  // no
{
    g_pausePage = g_pauseMainPage;
}

// 0x800994B8
void pauseDefaults(void* arg)  // the default settings
{
    ((PauseMenu*)arg)->resetPages();
}

// 0x800994D8
void pauseMusicVolume(int level)  // the music volume
{
    ConfigTable table("settings");
    float value[4];
    value[0] = 0.0f;
    value[1] = table.getFloat("musicLow", 0.3f);
    value[2] = table.getFloat("musicMed", 0.6f);
    value[3] = table.getFloat("musicHi", 1.0f);
    setMusicVolume(value[level], &g_options);
}

// 0x80099594
void pauseSoundVolume(int level)  // the sound volume
{
    ConfigTable table("settings");
    float value[4];
    value[0] = 0.0f;
    value[1] = table.getFloat("soundLow", 0.3f);
    value[2] = table.getFloat("soundMed", 0.6f);
    value[3] = table.getFloat("soundHi", 1.0f);
    setSoundVolume(value[level], &g_options);
    if (level) {
        playMenuSound("pausemenu/soundtest");
    }
}

// 0x80099664
void pauseRumble(int on)  // rumble
{
    ConfigTable table("settings");
    float value[2];
    value[0] = 0.0f;
    value[1] = table.getFloat("rumbleHi", 1.0f);
    g_options.mRumble = value[on];
}

// 0x8009786C
void PauseMenu::open()
{
    // NON-MATCHING: 77 of 852 instructions differ, starting before the call to
    // ConfigTable::getFloat.
    if (m_bAlreadyInitted) {
        return;
    }
    m_bAlreadyInitted = 1;
    ConfigTable uiTable("uiSettings");
    g_selectButtonX = uiTable.getInt("backAlonePosX", g_selectButtonX);
    g_selectButtonY = uiTable.getInt("backAlonePosY", g_selectButtonY);
    g_backButtonX = uiTable.getInt("backRightPosX", g_backButtonX);
    g_backButtonY = uiTable.getInt("backRightPosY", g_backButtonY);
    g_selectButtonBackX = uiTable.getInt("selectLeftPosX", g_selectButtonBackX);
    g_selectButtonBackY = uiTable.getInt("selectLeftPosY", g_selectButtonBackY);
    pauseAllSounds();
    g_pauseChoice = 3;
    g_pauseMainPage = addPage();
    g_pauseOptionsPage = addPage();
    g_pauseQuitPage = addPage();
    g_selectionTexture = findTexture("pausemenu/select_violet.tif", 0);
    g_backButtonTexture = findTexture("pausemenu/back_blue.tif", 0);
    g_sliderTexture = findTexture("pausemenu/offlomedhi.tif", 0);
    g_pauseSwitchTexture = findTexture("pausemenu/offon.tif", 0);
    g_pauseBrightArrowTexture = findTexture("pausemenu/arrowbright.tif", 0);
    g_pauseArrowTexture = findTexture("pausemenu/arrowdark.tif", 0);

    mMainPage = getPage(g_pauseMainPage);
    mMainPage->addItem(new PauseButton("resume", ScreenPoint(192.0f, 96.0f), pauseResume, 0));
    mMainPage->addItem(new PauseButton("stats", ScreenPoint(192.0f, 96.0f), pauseStats, 0));
    mMainPage->addItem(new PauseButton("options", ScreenPoint(192.0f, 96.0f), pauseOptions, 0));
    mMainPage->addItem(new PauseButton("quit", ScreenPoint(192.0f, 96.0f), pauseQuit, this));
    mMainPage->spaceItems(-230.0f, 60.0f, -64.0f);
    mMainPage->reset();
    mMainPage->select(-1);
    mMainPage->mBackPage = g_pauseMainPage;

    mOptionsPage = getPage(g_pauseOptionsPage);
    ConfigTable settings("settings");
    int music = settings.getInt("defaultMusic", 2);
    int sound = settings.getInt("defaultSound", 3);
    int rumble = settings.getInt("defaultRumble", 1);
    float musicLevels[4];
    float soundLevels[4];
    musicLevels[0] = 0.0f;
    musicLevels[1] = settings.getFloat("musicLow", 0.3f);
    musicLevels[2] = settings.getFloat("musicMed", 0.6f);
    musicLevels[3] = settings.getFloat("musicHi", 1.0f);
    soundLevels[0] = 0.0f;
    soundLevels[1] = settings.getFloat("soundLow", 0.3f);
    soundLevels[2] = settings.getFloat("soundMed", 0.6f);
    soundLevels[3] = settings.getFloat("soundHi", 1.0f);
    settings.getFloat("rumbleHi", 1.0f);
    int i;
    int best = 0;
    float diff = fabsf(g_options.mMusicVolume - musicLevels[0]);
    for (i = 1; i < 4; i++) {
        if (fabsf(g_options.mMusicVolume - musicLevels[i]) < diff) {
            best = i;
            diff = fabsf(g_options.mMusicVolume - musicLevels[i]);
        }
    }
    mOptionsPage->addItem(new PauseLevelSetting("options/music", ScreenPoint(192.0f, 96.0f), music, best, pauseMusicVolume));
    best = 0;
    diff = fabsf(g_options.mSoundVolume - soundLevels[0]);
    for (i = 1; i < 4; i++) {
        if (fabsf(g_options.mSoundVolume - (*(soundLevels + i))) < diff) {
            best = i;
            diff = fabsf(g_options.mSoundVolume - (*(soundLevels + i)));
        }
    }
    mOptionsPage->addItem(new PauseLevelSetting("options/sound", ScreenPoint(192.0f, 96.0f), sound, best, pauseSoundVolume));
    {
        int on = g_options.mRumble > 0.5;
        mOptionsPage->addItem(new PauseSwitch("options/rumble", ScreenPoint(192.0f, 96.0f), rumble, on, pauseRumble));
    }
    mOptionsPage->addItem(new PauseButton("options/default", ScreenPoint(192.0f, 96.0f), pauseDefaults, this));
    mOptionsPage->spreadItems(-270.0f, 120.0f, -200.0f);
    mOptionsPage->select(-1);
    mOptionsPage->mBackPage = g_pauseMainPage;

    mQuitPage = getPage(g_pauseQuitPage);
    mQuitPage->setTitle("verify_quit");
    mQuitPage->setTitleAt(ScreenPoint(0.0f, 130.0f));
    mQuitPage->addItem(new PauseButton("yes", ScreenPoint(192.0f, 96.0f), pauseYes, 0));
    mQuitPage->addItem(new PauseButton("no", ScreenPoint(192.0f, 96.0f), pauseNo, 0));
    mQuitPage->spreadItems(-230.0f, 30.0f, -64.0f);
    mQuitPage->reset();
    mQuitPage->select(1);
    g_pausePage = g_pauseMainPage;
    mQuitPage->mBackPage = g_pauseMainPage;
}

// 0x800996E4
PauseMenu::PauseMenu()
{
    m_bAlreadyInitted = 0;
}

// 0x8009971C
void PauseMenu::close()
{
    m_bAlreadyInitted = 0;
    g_hud->makeLetterbox();
    g_hud->loadTextures();
    g_hud->showCounters();
    resumeAllSounds();
    freePages();
}

// 0x80099770
void PauseMenu::draw()
{
    ELEM_ASSERT(777, m_bAlreadyInitted);
    g_pauseSelectionBrightness = (float)g_pausePulse / ((float)g_pausePulsePeriod * 0.5f);
    if (g_pauseSelectionBrightness > 1.0f) {
        g_pauseSelectionBrightness = 2.0f - g_pauseSelectionBrightness;
    }
    g_pausePulse = (g_pausePulse + 1) % g_pausePulsePeriod;
    getPage(g_pausePage)->drawPage();
}

// 0x80099880
void pauseChoose(GameMenuPage* page)  // chooses
{
    page->mItems[page->mSelection]->onChoose();
    playMenuSound("pausemenu/select");
}

// 0x800998D0
void pauseBack(GameMenuPage* page)  // backs out
{
    if (g_pausePage == g_pauseMainPage) {
        g_pauseChoice = 0;
    }
    if (page->mBackPage >= 0) {
        g_pausePage = page->mBackPage;
    }
}

// 0x800998FC
void pauseLeft(GameMenuPage* page)  // left
{
    page->mItems[page->mSelection]->onLeft();
}

// 0x80099940
void pauseRight(GameMenuPage* page)  // right
{
    page->mItems[page->mSelection]->onRight();
}

// 0x80099984
void pauseUp(GameMenuPage* page)  // up
{
    if (--page->mSelection < 0) {
        page->mSelection = 0;
    } else {
        playMenuSound("pausemenu/change");
    }
    page->select(-1);
}

// 0x800999E4
void pauseDown(GameMenuPage* page)  // down
{
    if ((unsigned int)++page->mSelection >= page->mItems.size()) {
        page->mSelection = page->mItems.size() - 1;
    } else {
        playMenuSound("pausemenu/change");
    }
    page->select(-1);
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

// 0x800985BC
int PauseMenu::handlePad()
{
    // NON-MATCHING: ours calls GameMenuPage::select, playMenuSound where the original inlines
    // it; the original's stack frame is 0x8 bytes larger; 61 of 211 instructions differ, starting
    // before the call to getPad.
    int moved = 0;
    float deadZone = 0.05f;
    PadState* pad = getPad(g_playerPad);
    GameMenuPage* page = getPage(g_pausePage);
    if (pressedButton(pad, 0)) {
        moved = 1;
        pauseChoose(page);
    } else if (pressedButton(pad, 1)) {
        pauseBack(page);
        moved = 1;
    } else if (pressedButton(pad, 7)) {
        moved = 1;
        g_pauseChoice = 0;
    } else {
        static int pushed[3];
        for (int i = 0; i < 3; i++) {
            PadAxis& stick = pad->mAxes[i];
            if (pushed[i]) {
                if (stick.mX >= -deadZone && stick.mX <= deadZone && stick.mY >= (-deadZone) && stick.mY <= deadZone) {
                    pushed[i] = 0;
                }
            } else {
                if (stick.mX < -deadZone) {
                    pushed[i] = 1;
                    pauseLeft(page);
                } else if (stick.mX > deadZone) {
                    pushed[i] = 1;
                    pauseRight(page);
                } else if (stick.mY < -deadZone) {
                    pushed[i] = 1;
                    pauseDown(page);
                } else if (stick.mY > deadZone) {
                    pushed[i] = 1;
                    pauseUp(page);
                } else {
                    continue;
                }
                moved = 1;
            }
        }
    }
    return moved;
}

// 0x80099A54
void PauseMenu::backToMain()
{
    g_pausePage = g_pauseMainPage;
    mMainPage->reset();
    mMainPage->select(-1);
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

inline void* findFont(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), set);
}

// NON-MATCHING: the original ends with four more copies of the item base's defaults
// (onLeft/ED8/EDC/EE4) before the _GLOBAL_ stub

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA08 = 0;
int lbl_803BEA0C = 0;
int lbl_803BEA10 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
