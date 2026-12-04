#line 2 "c:/ad/jack/src/jackmain/cardmenu.cpp"
// The memory card menu: the "no card" / "card changed" page, its items (a dark and a bright texture
// by name, the selected one pulsing) and its update. The names are made up, and the unmatched
// functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/bent/pad.h"
#include "elem/bent/vecmath.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/gamemenu.h"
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
void* findTexture(const char* name, ResourceSet* a);  // a texture
void* findFont(const char* name, ResourceSet* a);  // a font
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch
void fn_80169674();
extern int g_playerPad;
extern void* g_selectionTexture;

int g_cardMenuFrame = 0;    // frames
int g_cardMenuPulsePeriod = 0x1E;  // the selection's pulse period, in frames
int g_cardMenuPagesToReload = 0;    // pages to reload
void* g_font = 0;
int lbl_803BE540 = 0;
int lbl_803BE544 = 0;
int lbl_803BE548 = 0;
int g_cardMenuChoice;    // what was chosen: 1 retry/yes, 2 no
float g_cardMenuPulse;  // the selection's pulse
int g_cardMenuPage;    // the page shown
int g_cardPage;
int g_cardStickPushed[3];  // a stick was pushed

inline void formatText(char* buf, const char* fmt, ...);

// An item: a dark and a bright texture by name
class CardMenuItem : public GameMenuItem {
public:
    CardMenuItem(const char* name, ScreenPoint size, void (*fn)(int), int arg);
    virtual void fn_800616B8();
    // 0x80062114
    virtual void onLeft() {}
    // 0x80062118
    virtual void onRight() {}
    virtual void reloadTextures();
    virtual void onChoose();

    /* 0x010 */ void (*unk10)(int);  // called when it is chosen
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ char unk1C[0x100];
    /* 0x11C */ char unk11C[0x100];
    /* 0x21C */ int mArg;   // the callback's argument
    /* 0x220 */ float mSize;
    /* 0x224 */ float unk224;
};

// 0x8006211C
inline void formatText(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline CardMenuItem::CardMenuItem(const char* name, ScreenPoint size, void (*fn)(int), int arg)
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    unk1C[0] = 0;
    unk11C[0] = 0;
    unk10 = fn;
    mArg = arg;
    mSize = size.unk0;
    unk224 = size.unk4;
    formatText(unk1C, "loading/cardmenu/%s_dark.tif", name);
    formatText(unk11C, "loading/cardmenu/%s_bright.tif", name);
    mDark = findTexture(unk1C, 0);
    mBright = findTexture(unk11C, 0);
}

// 0x80062298
inline void CardMenuItem::reloadTextures()
{
    mDark = findTexture(unk1C, 0);
    mBright = findTexture(unk11C, 0);
}

// 0x800622E0
inline void CardMenuItem::onChoose()
{
    if (unk10) {
        unk10(mArg);
    }
}

// 0x80062314
void cardMenuNo(int arg)  // "no"
{
    g_cardMenuChoice = 2;
}

// 0x80062320
void cardMenuYes(int arg)  // "retry" / "yes"
{
    g_cardMenuChoice = 1;
}

void CardMenuItem::fn_800616B8()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, mSize, unk224);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_cardMenuPulse), mBright, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, mSize, unk224);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(mPosition.unk0, mPosition.unk4, mSize, unk224);
    }
}

// The memory card menu
class CardMenu : public GameMenu {
public:
    CardMenu();
    void fn_800617D4(int changed);  // opens the card page
    int fn_80061BE8();   // moves through it with the pad
    void reloadMenuTextures();  // reloads its textures
    void close();  // closes it
    void draw();
    void showCardPage();

    /* 0x1724 */ int m_bAlreadyInitted;
    /* 0x1728 */ GameMenuPage* mCardPage;
};

void CardMenu::fn_800617D4(int changed)
{
    // NON-MATCHING: 15 of 261 instructions differ, starting before the call to
    // GameMenu::getPage.
    if (m_bAlreadyInitted) {
        return;
    }
    m_bAlreadyInitted = 1;
    g_cardMenuChoice = 0;
    g_cardPage = addPage();
    g_selectionTexture = findTexture("loading/cardmenu/select_violet.tif", 0);
    g_font = findFont("font/quagmiremedium32", 0);
    mCardPage = getPage(g_cardPage);
    if (changed) {
        mCardPage->setTitle("card_changed");
        mCardPage->addItem(new CardMenuItem("yes", ScreenPoint(192.0f, 96.0f), cardMenuYes, 0));
        mCardPage->addItem(new CardMenuItem("no", ScreenPoint(192.0f, 96.0f), cardMenuNo, 0));
    } else {
        mCardPage->setTitle("no_card");
        mCardPage->addItem(new CardMenuItem("no_save", ScreenPoint(192.0f, 96.0f), cardMenuNo, 0));
        mCardPage->addItem(new CardMenuItem("retry", ScreenPoint(192.0f, 96.0f), cardMenuYes, 0));
    }
    mCardPage->setTitleAt(ScreenPoint(0.0f, 130.0f));
    mCardPage->spaceItems(-120.0f, 0.0f, -120.0f);
    mCardPage->reset();
    mCardPage->select(-1);
    mCardPage->mBackPage = -1;
    g_cardMenuPage = g_cardPage;
}

// Whether a button went down this frame
static inline int fn_80061BE8_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

int CardMenu::fn_80061BE8()
{
    // NON-MATCHING: 44 of 131 instructions differ, starting before the call to getPad.
    int moved = 0;
    float t = 0.05f;
    PadState* pad = getPad(g_playerPad);
    GameMenuPage* page = getPage(g_cardMenuPage);
    if (fn_80061BE8_inline(pad, 0)) {
        moved = 1;
        pauseChoose(page);
    } else if (fn_80061BE8_inline(pad, 1)) {
        moved = 1;
        pauseBack(page);
    } else {
        for (int i = 0; i < 3; i++) {
            if (g_cardStickPushed[i]) {
                if (pad->mAxes[i].mX >= -t && pad->mAxes[i].mX <= t && pad->mAxes[i].mY >= -t && pad->mAxes[i].mY <= t) {
                g_cardStickPushed[i] = 0;
            }
            } else {
                if (pad->mAxes[i].mX < -t) {
                    g_cardStickPushed[i] = 1;
                    pauseLeft(page);
                } else if (pad->mAxes[i].mX > t) {
                    g_cardStickPushed[i] = 1;
                    pauseRight(page);
                } else if (pad->mAxes[i].mY < -t) {
                    g_cardStickPushed[i] = 1;
                    pauseDown(page);
                } else if (pad->mAxes[i].mY > t) {
                    g_cardStickPushed[i] = 1;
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

// 0x8006232C
CardMenu::CardMenu()
{
    m_bAlreadyInitted = 0;
}

// 0x80062364
void CardMenu::reloadMenuTextures()
{
    g_selectionTexture = findTexture("loading/cardmenu/select_violet.tif", 0);
    g_font = findFont("font/quagmiremedium32", 0);
    ELEM_ASSERT(150, g_font);
    for (int i = 0; i < g_cardMenuPagesToReload; i++) {
        getPage(i)->reloadItemTextures();
    }
}

// 0x80062428
void CardMenu::close()
{
    m_bAlreadyInitted = 0;
    flushImmediate();
    fn_80169674();
    fn_80092FBC();
}

// 0x80062468
void CardMenu::draw()
{
    ELEM_ASSERT(213, m_bAlreadyInitted);
    g_cardMenuPulse = (float)g_cardMenuFrame / ((float)g_cardMenuPulsePeriod * 0.5f);
    if (1.0f < g_cardMenuPulse) {
        g_cardMenuPulse = 2.0f - g_cardMenuPulse;
    }
    g_cardMenuFrame = (g_cardMenuFrame + 1) % g_cardMenuPulsePeriod;
    getPage(g_cardMenuPage)->fn_80092894();
}

// 0x80062578
void CardMenu::showCardPage()
{
    g_cardMenuPage = g_cardPage;
    mCardPage->reset();
    mCardPage->select(-1);
}

// 0x800625BC (the first copy)
void* findTexture(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), files);
}

// 0x800625E8 (the first copy)
void* findFont(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), files);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
