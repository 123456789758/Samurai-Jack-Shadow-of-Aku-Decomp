#line 2 "c:/ad/jack/src/jackmain/savegamemenu.cpp"
// The save menu: the "save?" questions and the memory card problems (no card, no space, format,
// broken or corrupt card, ...), one page each, with the same picture items as the card menu
// (jackmain/cardmenu.cpp). The names are made up; the functions whose purpose is unknown keep their
// address names.
// NON-MATCHING: 4 of 36 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/pad.h"
#include "elem/bent/vecmath.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/screenpoint.h"
#include "jackmain/gamemenu.h"
#include "jackmain/savegame.h"
#include "jackmain/savegamemenu.h"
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
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void* findTexture(const char* name, ResourceSet* set);  // a texture
void* findFont(const char* name, ResourceSet* set);  // a font
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a textured rectangle
void flushImmediate();  // draws the batch
void freeTextureObjects();
void beginRenderFrame();
void setClearColor(const Vec4& color, int a);
void endFrame(int a);  // ends the frame
extern Vec4 g_blackF;  // the background color
void requestLevel(const char* level, const char* spot);  // goes there (jackmain/game.cpp)
void drawFrontendMessage(const char* msg);  // shows a message (jackmain/gameflow.cpp)
extern int g_playerPad;
extern void* g_selectionTexture;   // jackmain/cardmenu.cpp
extern int g_cardMenuChoice;     // what was chosen (jackmain/cardmenu.cpp)
extern int g_slotChosen;
extern int g_slotWasChosen;     // jackmain/savegame.cpp
extern int g_saveStartFrame;     // the frame of the last save

// A picture that plays a numbered sequence of textures (jackmain/gamemenu.cpp)
class SequencePicture : public GameMenuItem {
public:
    SequencePicture(const char* name, int frames, int rate);
    virtual void drawItem();
    virtual void onFrame();

    /* 0x10 */ int mPictureCount;
    /* 0x14 */ int mFramesShown;
    /* 0x18 */ int mFramesPerPicture;
    /* 0x1C */ char mName[0x50];
    /* 0x6C */ char mCurrentFile[0x50];
    /* 0xBC */ void* mTexture;
};

// A request to go somewhere (the sim requests' mLevelRequest, as in jackmain/game.cpp)
struct GotoRequest {
    /* 0x000 */ char mMovie[0x104];  // a movie or what to do
    /* 0x104 */ char mLevel[0x104];
    /* 0x208 */ char mStartSpot[0x104];
};

int g_saveMenuFrame = 0;  // frames
int g_saveMenuPulsePeriod = 0x1E;  // the selection's pulse period, in frames
static void* g_font = 0;
float g_saveMenuPulse;  // the selection's pulse
int g_saveMenuFirstPage;  // the first page

SaveMenu g_saveMenu;
GameMenuPage lbl_80358C90[20];

inline void formatText(char* buf, const char* fmt, ...);

// An item: a dark and a bright texture by name
class SaveMenuItem : public GameMenuItem {
public:
    SaveMenuItem(const char* name, const ScreenPoint& size, void (*fn)(SaveMenu*), SaveMenu* arg);
    virtual void drawItem();
    // 0x800C9500
    virtual void onLeft() {}
    // 0x800C9504
    virtual void onRight() {}
    virtual void reloadTextures();
    virtual void onChoose();

    /* 0x010 */ void (*mCallback)(SaveMenu*);  // called when it is chosen
    /* 0x014 */ void* mDark;
    /* 0x018 */ void* mBright;
    /* 0x01C */ char mDarkName[0x100];
    /* 0x11C */ char mBrightName[0x100];
    /* 0x21C */ SaveMenu* mArg;  // the callback's argument
    /* 0x220 */ float mSize;
    /* 0x224 */ float mHeight;
};

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x100, fmt, args);
    va_end(args);
    buf[0xFF] = 0;
}

// 0x800C95BC
inline SaveMenuItem::SaveMenuItem(const char* name, const ScreenPoint& size, void (*fn)(SaveMenu*),
                                      SaveMenu* arg)
{
    // NON-MATCHING: register allocation differs near the call to formatText.
    mDarkName[0] = 0;
    mBrightName[0] = 0;
    mCallback = fn;
    mArg = arg;
    mSize = size.mX;
    mHeight = size.mY;
    formatText(mDarkName, "loading/cardmenu/%s_dark.tif", name);
    formatText(mBrightName, "loading/cardmenu/%s_bright.tif", name);
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
}

// 0x800C9684
inline void SaveMenuItem::reloadTextures()
{
    mDark = findTexture(mDarkName, 0);
    mBright = findTexture(mBrightName, 0);
}

// 0x800C96CC
inline void SaveMenuItem::onChoose()
{
    if (mCallback) {
        mCallback(mArg);
    }
}

// 0x800C7038
void SaveMenuItem::drawItem()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (mSelected) {
        const ScreenPoint& at = mPosition;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize, mHeight);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, g_saveMenuPulse), mBright, 0.0f, 0xC0000, 0);
        addRect(at.mX, at.mY, mSize, mHeight);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mDark, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, mSize, mHeight);
    }
}

// 0x800C7154
void SaveMenu::save(int check)
{
    if (checkReadCards() == 9) {
        m_page = 13;
        return;
    }
    int result = checkCardsForSaving(0);
    GotoRequest* req = (GotoRequest*)g_sim->requests->mLevelRequest;
    const char* spot;
    const char* level;
    if (req) {
        spot = req->mStartSpot;
        level = req->mLevel;
    } else {
        spot = 0;
        level = "levels/village/village_1";
    }
    switch (result) {
    case 0: {
        int done;
        if (saveGame(g_slotChosen, spot, level, check, &done) == 12) {
            m_page = 18;
            return;
        }
        g_saveStartFrame = getTaskManager()->mFrame;
        m_page = 3;
        return;
    }
    case 1:
    case 2: {
        int done;
        saveGame(g_slotChosen, spot, level, 0, &done);
        g_saveStartFrame = getTaskManager()->mFrame;
        m_page = 3;
        return;
    }
    case 3:
        m_page = 6;
        return;
    case 4:
        m_page = 7;
        return;
    case 5:
        m_page = 8;
        return;
    case 9:
        m_page = 9;
        return;
    case 6:
        m_page = 10;
        return;
    case 7:
        m_page = 11;
        return;
    case 10:
        m_page = 12;
        return;
    case 11:
        m_page = 13;
        return;
    case 15:
        m_page = 14;
        return;
    }
    ELEM_ASSERT(296, !"Weird status back from checkCardsForSaving");
}

// 0x800C9700
void SaveMenu::setPage(int page)
{
    m_page = page;
}

// 0x800C9708
void saveMenuNo(SaveMenu* menu)  // "no"
{
    menu->m_page = 2;
}

// 0x800C9714
void saveAnyway(SaveMenu* menu)  // the card was changed: save anyway
{
    menu->save(0);
}

// 0x800C9738
void saveMenuYes(SaveMenu* menu)  // "yes"
{
    menu->save(1);
}

// 0x800C975C
void saveMenuBack(SaveMenu* menu)  // back
{
    if (menu->m_fromMenu) {
        menu->m_page = 1;
    } else {
        menu->m_page = 0;
    }
}

// 0x800C9774
void saveMenuDone(SaveMenu* menu)
{
    menu->m_page = 2;
}

// 0x800C9780
void saveMenuFormat(SaveMenu* menu)  // formats the card
{
    formatCardSlot(0);
    int done;
    if (!getLoadProgress(&done)) {
        menu->m_page = 15;
    }
    if (done) {
        g_slotChosen = 0;
        g_slotWasChosen = 1;
        menu->save(1);
    } else {
        menu->m_page = 16;
    }
}

// 0x800C97FC
void deleteBadSave(SaveMenu* menu)  // "ok": deletes the bad save
{
    deleteGameSave();
    if (menu->m_fromMenu) {
        menu->m_page = 1;
    } else {
        menu->m_page = 0;
    }
}

// 0x800C983C
int updateSaveMenuSaving(GameMenuPage* page)  // while saving
{
    SaveMenu& menu = g_saveMenu;
    int done;
    int result2 = getSaveProgress(&done);
    fn_800C6ED8(result2);
    int result = 0;
    int next = menu.m_page;
    switch (result2) {
    case 2:
        result = 1;
        break;
    case 4:
    case 15:
        next = 14;
        break;
    case 10:
        next = 12;
        break;
    case 3:
        next = 6;
        break;
    case 14:
        break;
    default:
        fn_800C6ED8(result2);
        next = 14;
        result = 0;
        break;
    }
    menu.m_page = next;
    return result;
}

// 0x800C98F8
int updateSaveMenuFormatting(GameMenuPage* page)  // while formatting
{
    SaveMenu& menu = g_saveMenu;
    int done;
    if (!getLoadProgress(&done)) {
        menu.m_page = 15;
        return 0;
    }
    if (done) {
        g_slotChosen = 0;
        g_slotWasChosen = 1;
        for (int i = 0; i < 4; i++) {
            clearSlot(i);
        }
        menu.save(1);
    }
    return 0;
}

// 0x800C9988
int noSaveMenuUpdate(GameMenuPage* page)
{
    return 0;
}

// 0x800C9990
SaveMenu::SaveMenu() : m_bAlreadyInitted(0), m_controllerPulled(0)
{
    
}

// 0x800C99CC
void SaveMenu::reloadMenuTextures()
{
    g_selectionTexture = findTexture("loading/cardmenu/select_violet.tif", 0);
    g_font = findFont("font/quagmiremedium32", 0);
    ELEM_ASSERT(489, g_font);
    for (int i = 0; i < m_pages; i++) {
        getPage(i)->reloadItemTextures();
    }
}

// 0x800C9A90
void SaveMenu::close()
{
    flushImmediate();
    freeTextureObjects();
    GotoRequest* req = (GotoRequest*)g_sim->requests->mLevelRequest;
    if (req) {
        g_sim->requests->mLevelRequest = 0;
        requestLevel(req->mLevel, req->mStartSpot);
    }
}

// 0x800C7334
void SaveMenu::open(int fromMenu)
{
    // NON-MATCHING: 763 of 1638 instructions differ (ours has 6 fewer), starting before the call to
    // findTexture.
    m_page = 0;
    m_fromMenu = fromMenu;
    if (fromMenu) {
        m_page = 1;
    }
    if (m_bAlreadyInitted) {
        reloadMenuTextures();
    }
    GotoRequest* req = (GotoRequest*)g_sim->requests->mLevelRequest;
    const char* cur;
    const char* level;
    if (req) {
        level = req->mLevel;
        cur = g_sim->name;
    } else {
        cur = "boss_battle_hub";
        level = "frontend_menu";
    }
    bool hub = false;
    int length = strlen(level);
    if (length > 3) {
        hub = !strcmp(level + length - 3, "hub");
    }
    length = strlen(cur);
    if (length > 3 && !strcmp(cur + length - 3, "hub")) {
        hub = !hub;
    }
    if (!strcmp(cur, "levels/frontend_level")) {
        hub = false;
    }
    if (!hub) {
        m_page = 2;
        return;
    }
    if (m_bAlreadyInitted) {
        return;
    }
    m_bAlreadyInitted = 1;
    g_cardMenuChoice = 0;
    g_saveMenuFirstPage = addPage();
    g_selectionTexture = findTexture("loading/cardmenu/select_violet.tif", 0);
    g_font = findFont("font/quagmiremedium32", 0);
    GameMenuPage* page = getPage(1);
    page->setTitle("chronicle_save_query");
    page->addItem(new SaveMenuItem("yes", ScreenPoint(192.0f, 96.0f), saveMenuYes, this));
    page->addItem(new SaveMenuItem("no", ScreenPoint(192.0f, 96.0f), saveMenuNo, this));
    page->setTitleAt(ScreenPoint(0.0f, 90.0f));
    page->spaceItems(-100.0f, -80.0f, -60.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(0);
    page->setTitle("save_query");
    page->addItem(new SaveMenuItem("yes", ScreenPoint(192.0f, 96.0f), saveMenuYes, this));
    page->addItem(new SaveMenuItem("no", ScreenPoint(192.0f, 96.0f), saveMenuNo, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(3);
    page->setTitle("saving_wait");
    {
        SequencePicture* anim = new SequencePicture("loading/jack_load_00", 15, 5);
        anim->mPosition = ScreenPoint(-20.0f, -140.0f);
        page->addItem(anim);
        page->setTitleAt(ScreenPoint(0.0f, 50.0f));
    }
    page->mBackPage = 2;
    page->unk0 = updateSaveMenuSaving;
    page = getPage(4);
    page->setTitle("new_game_query_probably_bad");
    page->addItem(new SaveMenuItem("yes", ScreenPoint(192.0f, 96.0f), saveMenuYes, this));
    page->addItem(new SaveMenuItem("no", ScreenPoint(192.0f, 96.0f), saveMenuNo, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(5);
    page->setTitle("xbox_dashboard");
    page->addItem(new SaveMenuItem("no_save", ScreenPoint(192.0f, 96.0f), saveMenuNo, this));
    page->setTitleAt(ScreenPoint(0.0f, 60.0f));
    page->spaceItems(-100.0f, -140.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mShowBack = 0;
    page->mBackPage = 0x11;
    page = getPage(0x12);
    page->setTitle("card_changed");
    page->addItem(new SaveMenuItem("yes", ScreenPoint(192.0f, 96.0f), saveAnyway, this));
    page->addItem(new SaveMenuItem("no", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->setTitleAt(ScreenPoint(0.0f, 50.0f));
    page->spaceItems(-90.0f, -140.0f, -50.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    getPage(0x11)->unk0 = noSaveMenuUpdate;
    page = getPage(6);
    page->setTitle("no_space");
    page->addItem(new SaveMenuItem("yes", ScreenPoint(192.0f, 96.0f), saveMenuDone, this));
    page->addItem(new SaveMenuItem("no", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->setTitleAt(ScreenPoint(0.0f, 50.0f));
    page->spaceItems(-90.0f, -140.0f, -50.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(7);
    page->setTitle("no_cards");
    page->addItem(new SaveMenuItem("yes", ScreenPoint(192.0f, 96.0f), saveMenuDone, this));
    page->addItem(new SaveMenuItem("no", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(8);
    page->setTitle("format_card");
    page->addItem(new SaveMenuItem("retry", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->addItem(new SaveMenuItem("format", ScreenPoint(192.0f, 96.0f), saveMenuFormat, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(9);
    page->setTitle("bad_savegame");
    page->addItem(new SaveMenuItem("ok", ScreenPoint(192.0f, 96.0f), deleteBadSave, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(10);
    page->setTitle("strange_device");
    page->addItem(new SaveMenuItem("retry", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->addItem(new SaveMenuItem("no_save", ScreenPoint(192.0f, 96.0f), saveMenuNo, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(11);
    page->setTitle("wrong_language");
    page->addItem(new SaveMenuItem("retry", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->addItem(new SaveMenuItem("format", ScreenPoint(192.0f, 96.0f), saveMenuFormat, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(12);
    page->setTitle("broken_card");
    page->addItem(new SaveMenuItem("no_save", ScreenPoint(192.0f, 96.0f), saveMenuNo, this));
    page->addItem(new SaveMenuItem("retry", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(13);
    page->setTitle("corrupt_file");
    page->addItem(new SaveMenuItem("ok", ScreenPoint(192.0f, 96.0f), deleteBadSave, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(14);
    page->setTitle("failed_making_savefile");
    page->addItem(new SaveMenuItem("ok", ScreenPoint(192.0f, 96.0f), deleteBadSave, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(15);
    page->setTitle("failed_formatting_card");
    page->addItem(new SaveMenuItem("ok", ScreenPoint(192.0f, 96.0f), saveMenuBack, this));
    page->setTitleAt(ScreenPoint(0.0f, 130.0f));
    page->spaceItems(-120.0f, 0.0f, -120.0f);
    page->reset();
    page->select(-1);
    page->mBackPage = -1;
    page = getPage(16);
    page->setTitle("formatting_wait");
    {
        SequencePicture* anim = new SequencePicture("loading/jack_load_00", 15, 5);
        anim->mPosition = ScreenPoint(-20.0f, -140.0f);
        page->addItem(anim);
        page->setTitleAt(ScreenPoint(0.0f, 50.0f));
    }
    page->mBackPage = 2;
    page->unk0 = updateSaveMenuFormatting;
    m_pages = 19;
}

// 0x800C8CCC
void SaveMenu::draw()
{
    ELEM_ASSERT(933, m_bAlreadyInitted);
    if (m_controllerPulled) {
        drawFrontendMessage("pulled_controller");
        return;
    }
    beginRenderFrame();
    setClearColor(g_blackF, 3);
    g_saveMenuPulse = (float)g_saveMenuFrame / ((float)g_saveMenuPulsePeriod * 0.5f);
    if (1.0f < g_saveMenuPulse) {
        g_saveMenuPulse = 2.0f - g_saveMenuPulse;
    }
    g_saveMenuFrame = (g_saveMenuFrame + 1) % g_saveMenuPulsePeriod;
    if (m_page != 2) {
        getPage(m_page)->drawPage();
    }
    flushImmediate();
    endFrame(1);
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

// 0x800C8E20
int SaveMenu::isFinished()
{
    // NON-MATCHING: 37 of 175 instructions differ, starting before the call to getPad.
    static int pushed[3];
    if (m_page == 2) {
        return 1;
    }
    float deadZone = 0.05f;
    PadState* pad = getPad(g_playerPad);
    if (!pad->mConnected) {
        m_controllerPulled = 1;
    }
    if (m_controllerPulled) {
        for (int i = 0; i < 4; i++) {
            if (pressedButton(getPad(i), 7)) {
                g_playerPad = i;
                m_controllerPulled = 0;
            }
        }
    }
    GameMenuPage* page = getPage(m_page);
    if (pressedButton(pad, 0)) {
        pauseChoose(page);
    } else if (pressedButton(pad, 1)) {
        pauseBack(page);
    } else {
        for (int i = 0; i < 3; i++) {
            if (pushed[i]) {
                if (pad->mAxes[i].mX >= -deadZone && pad->mAxes[i].mX <= deadZone && pad->mAxes[i].mY >= -deadZone && pad->mAxes[i].mY <= deadZone) {
                pushed[i] = 0;
            }
            } else {
                if (pad->mAxes[i].mX < -deadZone) {
                    pushed[i] = 1;
                    pauseLeft(page);
                } else if (pad->mAxes[i].mX > deadZone) {
                    pushed[i] = 1;
                    pauseRight(page);
                } else if (pad->mAxes[i].mY < -deadZone) {
                    pushed[i] = 1;
                    pauseDown(page);
                } else if (pad->mAxes[i].mY > deadZone) {
                    pushed[i] = 1;
                    pauseUp(page);
                }
            }
        }
    }
    if (page->updateItems()) {
        m_page = page->mBackPage;
    }
    return 0;
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

inline void* findFont(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), set);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED50 = 0;
int lbl_803BED54 = 0;
int lbl_803BED58 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
