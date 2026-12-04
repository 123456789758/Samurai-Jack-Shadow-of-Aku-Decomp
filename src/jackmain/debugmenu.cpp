#line 2 "c:/ad/jack/src/jackmain/debugmenu.cpp"
// The file name is made up (the original's isn't known).
// The debug menu (teleport, cheats, sound test, settings, mission numbers, the level's node graph,
// ...) and the pad sequences that turn cheats on. The menu looks more or less identical to the one
// in Azurik: Rise of Perathia, Adrenium Games' previous game. The release can't open it (see
// CheatWatcher::checkMenuButton). The names are made up; the functions whose purpose is unknown keep
// their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/menus.h"
#include "elem/mud/nodemenu.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/bent/pad.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/fixedstring.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/missiontracker.h"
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
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
struct SoundData;
class SoundBus;
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
int playSoundOnce(const SoundData* d, unsigned long flags, SoundBus* c, const Vec& p);  // plays it
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
unsigned long strlcat(char* dst, const char* src, unsigned long size);
const char* getVersion();  // the game's version
// The free-flying debug camera (jackmain/debugcamera.cpp)
class DebugCamera {
public:
    DebugCamera();  // goes on top of the camera stack
    void setFov(float fov);
    void leaveStack();  // leaves the camera stack
};
#ifdef DEBUG
#include "game/camera.h"  // the cameras (for the made-up DEBUG code below)
#endif
extern int g_playerPad;


// The sword (jackmain/sword.cpp)
class Sword {
public:
    void pickElement(int element);
};
extern Sword* g_sword;

// Other menu items (elem/mud)
class ChangeLevelMenu : public MenuItem {
public:
    ChangeLevelMenu();
};

class CharacterPreviewItem : public MenuItem {
public:
    CharacterPreviewItem();

    /* 0x98 */ char unk98[0x30];
};

int g_godMode = 0;
int g_infiniteShurikens = 0;
int g_infiniteArrows = 0;
int g_unattendedLotus = 0;
const char* g_testSounds[] = {"special/scottish", 0};  // the sounds to test
#ifdef DEBUG
// Not from the original: the cheat watcher gets 1.0 a frame (Game::runFrame), so 1.0 here was one
// frame; 60 frames are the second it was meant to be
float g_cheatStepTime = 60.0f;
#else
float g_cheatStepTime = 1.0f;  // how long a cheat sequence waits for its next step
#endif
int lbl_803BE588 = 0;
int lbl_803BE58C = 0;

// A cheat step's mask: the buttons that are down (by PadButton) and the axes pushed past 0.1 in a
// direction (by PadAxisIndex)
#define CHEAT_BUTTON(b) (1 << (b))
// A direction the stick (or the d-pad) must be held in during the step
#define CHEAT_LEFT(axis) (0x100000UL << (axis) * 4)
#define CHEAT_RIGHT(axis) (0x200000UL << (axis) * 4)
#define CHEAT_UP(axis) (0x400000UL << (axis) * 4)
#define CHEAT_DOWN(axis) (0x800000UL << (axis) * 4)

// The cheat sequences: both sticks pushed, then four buttons; 0 ends a sequence
int g_cheatSequences[5][10] = {
    // full health
    {CHEAT_LEFT(PAD_C_STICK) | CHEAT_RIGHT(PAD_CONTROL_STICK),
     CHEAT_BUTTON(PAD_A), CHEAT_BUTTON(PAD_X), CHEAT_BUTTON(PAD_Y), CHEAT_BUTTON(PAD_B)},
    // full zen
    {CHEAT_RIGHT(PAD_C_STICK) | CHEAT_LEFT(PAD_CONTROL_STICK),
     CHEAT_BUTTON(PAD_X), CHEAT_BUTTON(PAD_A), CHEAT_BUTTON(PAD_B), CHEAT_BUTTON(PAD_Y)},
    // the fire sword
    {CHEAT_DOWN(PAD_C_STICK) | CHEAT_UP(PAD_CONTROL_STICK),
     CHEAT_BUTTON(PAD_B), CHEAT_BUTTON(PAD_A), CHEAT_BUTTON(PAD_X), CHEAT_BUTTON(PAD_Y)},
    // the crystal sword
    {CHEAT_UP(PAD_C_STICK) | CHEAT_DOWN(PAD_CONTROL_STICK),
     CHEAT_BUTTON(PAD_A), CHEAT_BUTTON(PAD_X), CHEAT_BUTTON(PAD_B), CHEAT_BUTTON(PAD_Y)},
    // the electric sword
    {CHEAT_UP(PAD_C_STICK) | CHEAT_UP(PAD_CONTROL_STICK),
     CHEAT_BUTTON(PAD_X), CHEAT_BUTTON(PAD_A), CHEAT_BUTTON(PAD_Y), CHEAT_BUTTON(PAD_B)},
};

// Unreferenced binary data after the cheat table (little-endian, the same layout as
// sword.cpp's lbl_8026242C), extracted from main.dol at build time. What it is and
// which file really owns it are unknown: no code or data points into it, so the split's
// boundary is a guess.
unsigned char lbl_8024BC28[0x16578] = {
#include "jackmain/lbl_8024BC28.inc"
};

SettingHandle lbl_803BFAF4("enable cheat buttons", 0, 0, 2, 0);
SettingHandle lbl_803BFAF8("enable debug camera", 1, 0, 2, 0);

// Watches the pad for cheat sequences and runs the debug menu
class CheatWatcher {
public:
    CheatWatcher();
    ~CheatWatcher();
    void update(int arg, float timeStep);
    void activateCheat(unsigned int cheat, int a);  // turns a cheat on (a is unused)
    void readPad(int arg, float timeStep);
    void drawMenu();
    bool isMenuOpen();
    int isActive();
    void checkMenuButton(int arg, float timeStep);

    /* 0x00 */ int mStep;    // the step of the sequence
    /* 0x04 */ int mSequence;
    /* 0x08 */ float mSinceStep;  // time since the last step
    /* 0x0C */ int unkC;
    /* 0x10 */ int mMenuState;   // 0 off, 1 the debug camera, 2 open, 3 closing
    /* 0x14 */ MenuStack* mPages;  // the open pages
    /* 0x18 */ DebugCamera* mDebugCamera;  // while it is flown (START leaves it)
};

// A page that knows its cheat watcher
class CheatPage : public MenuPage {
public:
    CheatPage(CheatWatcher* c, int a);
    // 0x800644C0
    virtual ~CheatPage() {}

    /* 0x178 */ CheatWatcher* unk178;
    /* 0x17C */ int unk17C;
};

// 0x800634E0
CheatPage::CheatPage(CheatWatcher* cheatWatcher, int arg) : unk178(cheatWatcher), unk17C(arg)
{
}

// The debug menu's root page
class DebugRootPage : public CheatPage {
public:
    // 0x80063310: the implicit destructor
    DebugRootPage(CheatWatcher* c, int a);

    /* 0x180 */ DynamicGraphsItem* mDynamicGraphs;
};

// A submenu that fills itself when it is opened and empties when it is closed
class DebugSubmenu : public MenuItem {
public:
    // 0x80064944: the implicit destructor
    DebugSubmenu()
    {
        mCallback = toggleSubmenu;
        mData = 0;
    }
    // 0x8006352C
    virtual int setOpen(int open)
    {
        if (open) {
            fn_v08();
        } else {
            onLeave();
        }
        return open;
    }
    virtual void fn_v08() = 0;  // fills it
    // 0x80063594
    virtual void onLeave() { clearItems(); }
};

static void teleportToNode(MenuItem* item, int data);
static void closeRootPage(MenuItem* item, int data);
static void debugMemoryReport(MenuItem* item, int data);
static void debugToggleGodMode(MenuItem* item, int data);
static void debugFullHealth(MenuItem* item, int data);
static void debugFullHonor(MenuItem* item, int data);
static void debugToggle(MenuItem* item, int data);
static void toggleInfiniteShurikens(MenuItem* item, int data);
static void toggleInfiniteArrows(MenuItem* item, int data);
static void toggleUnattendedLotus(MenuItem* item, int data);
static void debugAddKey(MenuItem* item, int data);
static void completeGame(MenuItem* item, int data);
static void restartLevel(MenuItem* item, int data);
static void stepSetting(MenuItem* item, int data);
static void debugAddRelics(MenuItem* item, int data);
static void debugAddVillagers(MenuItem* item, int data);
static void debugNextHealthLevel(MenuItem* item, int data);
static void debugNextPowerLevel(MenuItem* item, int data);
static void debugNextZenLevel(MenuItem* item, int data);
inline void formatText80(char* buf, const char* fmt, ...);

// Teleports the player to one of the level's PlayerLocation nodes
class TeleportMenu : public DebugSubmenu {
public:
    virtual ~TeleportMenu();
    // 0x800635E4
    virtual void fn_v08()
    {
        NodeGraph* graph = g_sim->levelGraph;
        if (!graph) {
            return;
        }
        int count = graph->getNodeCount();
        for (int i = 0; i < count; i++) {
            Node* node = (Node*)graph->getNode(i)->asPlayerLocation();
            if (node) {
                MenuItem* it = new MenuItem;
                it->setName(node->getName());
                it->mCallback = (MenuCallback)teleportToNode;
                it->mData = (int)graph;
                addItem(it);
            }
        }
        if (mItems.size() != 0) {
            sortItems();
        } else {
            MenuItem* it = new MenuItem;
            it->setName("No PlayerLocation nodes in level");
            addItem(it);
        }
    }
};

// 0x800635B4
TeleportMenu::~TeleportMenu()
{
}

// A "Restore Game..." submenu that the release build never creates: the original has its two
// strings (unreferenced) in .rodata right after the teleport menu's. The fill function of a debug
// submenu is an inline (see notes), so an unused one leaves exactly its strings; this stands in for
// it (its class and the rest of its code are unknown).
inline void fn_800635E4_restore(MenuItem* it, MenuItem* none)
{
    it->setName("Restore Game...");
    none->setName("No Saved Games available");
}

// Relic powerups
class RelicMenu : public DebugSubmenu {
public:
    virtual ~RelicMenu();
    // 0x80064AD4
    virtual void fn_v08()
    {
        MenuItem* it = new MenuItem;
        it->setName("+100 relics");
        it->mData = 0;
        it->mCallback = (MenuCallback)debugAddRelics;
        addItem(it);
        MenuItem* it2 = new MenuItem;
        it2->setName("+30 rescues");
        it2->mData = 0;
        it2->mCallback = (MenuCallback)debugAddVillagers;
        addItem(it2);
        MenuItem* it3 = new MenuItem;
        it3->setName("health");
        it3->mData = 0;
        it3->mCallback = (MenuCallback)debugNextHealthLevel;
        addItem(it3);
        MenuItem* it4 = new MenuItem;
        it4->setName("power");
        it4->mData = 0;
        it4->mCallback = (MenuCallback)debugNextPowerLevel;
        addItem(it4);
        MenuItem* it5 = new MenuItem;
        it5->setName("zen");
        it5->mData = 0;
        it5->mCallback = (MenuCallback)debugNextZenLevel;
        addItem(it5);
    }
};

// 0x80064AA4
RelicMenu::~RelicMenu()
{
}

// Game cheats
class CheatMenu : public DebugSubmenu {
public:
    virtual ~CheatMenu();
    // 0x80063730
    virtual void fn_v08()
    {
        // NON-MATCHING: register allocation (this, the buffer and the item in r31, r28 and r30
        // in the original) and the varargs argument-order tie of the item names
        MenuItem* it = new MenuItem;
        FixedString<0x20> buf("God Mode : ");
        buf += g_godMode ? "on" : "off";
        it->setName(buf.mText);
        it->mData = 0;
        it->mCallback = (MenuCallback)debugToggleGodMode;
        addItem(it);
        it = new MenuItem;
        it->setName("Full Health");
        it->mData = 0;
        it->mCallback = (MenuCallback)debugFullHealth;
        addItem(it);
        it = new MenuItem;
        it->setName("Full Honor");
        it->mData = 0;
        it->mCallback = (MenuCallback)debugFullHonor;
        addItem(it);
        it = new MenuItem;
        it->setName("Infinite Shurikens");
        buf = "Infinite Shurikens : ";
        buf += g_infiniteShurikens ? "on" : "off";
        it->setName(buf.mText);
        it->mCallback = (MenuCallback)toggleInfiniteShurikens;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Infinite Arrows");
        buf = "Infinite Arrows : ";
        buf += g_infiniteArrows ? "on" : "off";
        it->setName(buf.mText);
        it->mCallback = (MenuCallback)toggleInfiniteArrows;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        buf = "Unattended Lotus : ";
        buf += g_unattendedLotus ? "on" : "off";
        it->setName(buf.mText);
        it->mData = 0;
        it->mCallback = (MenuCallback)toggleUnattendedLotus;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Default");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Fire");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Crystal");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Ice");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Electric");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Default");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Bamboo");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Rock");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Leather");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Urban");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Body : Default");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Body : Shirtless");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Unlock Scroll Combos");
        it->mCallback = (MenuCallback)debugToggle;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Free Key");
        it->mData = 0;
        it->mCallback = (MenuCallback)debugAddKey;
        addItem(it);
        RelicMenu* relics = new RelicMenu;
        relics->setName("Relic Powerups...");
        addItem(relics);
        it = new MenuItem;
        it->setName("Complete Game (unlock)");
        it->mData = 0;
        it->mCallback = (MenuCallback)completeGame;
        addItem(it);
    }
};

// 0x80063700
CheatMenu::~CheatMenu()
{
}

// Random housekeeping tools (none)
class ToolsMenu : public DebugSubmenu {
public:
    virtual ~ToolsMenu();
    // 0x80063DF4
    void fn_80063DF4() {}
    // 0x80063DF8
    void fn_80063DF8() {}
    // 0x80063DFC
    ToolsMenu()
    {
        setName("Random Housekeeping Tools...");
    }
    // 0x80063E60
    virtual void fn_v08() {}
};

// 0x80063DC4
ToolsMenu::~ToolsMenu()
{
}

// Plays a sound by the item's name
class SoundTestMenu : public DebugSubmenu {
public:
    virtual ~SoundTestMenu();
    // 0x80063E94
    static void playSoundItem(MenuItem* item, int data)
    {
        void* src = findSoundResource(item->mName.mText, 0);
        if (src) {
            playSoundOnce((const SoundData*)src, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    // 0x80063EEC
    SoundTestMenu()
    {
        setName("Test Sound...");
    }
    // 0x80063F50
    virtual void fn_v08()
    {
        for (const char** str = g_testSounds; *str; str++) {
            MenuItem* it = new MenuItem;
            it->setName(*str);
            it->mCallback = (MenuCallback)playSoundItem;
            it->mData = 0;
            addItem(it);
        }
        sortItems();
    }
};

// 0x80063E64
SoundTestMenu::~SoundTestMenu()
{
}

// Where am I: the level (choosing it restarts it) and the player's position
class WhereAmIMenu : public DebugSubmenu {
public:
    virtual ~WhereAmIMenu();
    // 0x80064008
    virtual void fn_v08()
    {
        MenuItem* it = new MenuItem;
        it->setName(g_sim->name);
        it->mData = 0;
        it->mCallback = (MenuCallback)restartLevel;
        addItem(it);
        MenuItem* it2 = new MenuItem;
        Vec pos = ((Critter*)g_sim->playerCritter)->getCenter();
        char buf[0x50];
        buf[0] = 0;
        formatText80(buf, "[%.2f %2f %2f]", pos.mX, pos.mY, pos.mZ);
        it2->setName(buf);
        addItem(it2);
    }
};

// 0x80063FD8
WhereAmIMenu::~WhereAmIMenu()
{
}

// The missions' numbers
class MissionsMenu : public DebugSubmenu {
public:
    virtual ~MissionsMenu();
    // 0x80064118
    virtual void fn_v08()
    {
        g_pMissionTracker->formatDebugLines();
        for (int i = -1; i < 0x4B; i++) {
            MenuItem* it = new MenuItem;
            it->setName(g_pMissionTracker->getDebugLine(i));
            addItem(it);
        }
    }
};

// 0x800640E8
MissionsMenu::~MissionsMenu()
{
}

// The settings; choosing one steps its value
class SettingsMenu : public DebugSubmenu {
public:
    virtual ~SettingsMenu();
    // 0x800641C0
    virtual void fn_v08()
    {
        int count = getSettingCount();
        for (int i = 0; i < count; i++) {
            Setting* setting = getSettingAt(i);
            MenuItem* it = new MenuItem;
            it->mCallback = (MenuCallback)stepSetting;
            it->mData = (int)setting;
            char buf[256];
            if (setting->mLabels) {
                sprintf(buf, "%.60s: %s", setting->mName, setting->mLabels[setting->mValue - setting->mMin]);
            } else {
                sprintf(buf, "%.60s: %d", setting->mName, setting->mValue);
            }
            it->setName(buf);
            addItem(it);
        }
        sortItems();
    }
};

// 0x80064190
SettingsMenu::~SettingsMenu()
{
}

// 0x80062640
DebugRootPage::DebugRootPage(CheatWatcher* cheatWatcher, int arg) : CheatPage(cheatWatcher, arg)
{
    mDynamicGraphs = 0;
    setTitle(getVersion());
    mCloseData = 0;
    mCloseCallback = (MenuCallback)closeRootPage;
    addItem(new ChangeLevelMenu);
    TeleportMenu* it = new TeleportMenu;
    it->setName("Teleport player...");
    addItem(it);
    CheatMenu* it2 = new CheatMenu;
    it2->setName("Game Cheats...");
    addItem(it2);
    addItem(new ToolsMenu);
    addItem(new CharacterPreviewItem);
    addItem(new SoundTestMenu);
    SettingsMenu* it3 = new SettingsMenu;
    it3->setName("Debug options...");
    addItem(it3);
    addItem(new NodeGraphItem(g_sim->levelGraph, FixedString<100>("Level NodeGraph debug...").mText));
    mDynamicGraphs = new DynamicGraphsItem;
    addItem(mDynamicGraphs);
    MenuItem* it4 = new MenuItem;
    it4->setName("Memory allocation report");
    it4->mData = 0;
    it4->mCallback = (MenuCallback)debugMemoryReport;
    addItem(it4);
    WhereAmIMenu* it5 = new WhereAmIMenu;
    it5->setName("Where Am I? ...");
    addItem(it5);
    MissionsMenu* it6 = new MissionsMenu;
    it6->setName("Mission Numbers ...");
    addItem(it6);
}

// 0x80062984
// Whether the pad matches a step's mask
int padMatchesStep(CheatWatcher* cheatWatcher, PadState* pad, unsigned long mask)
{
    int i = 0;
    //! @bug: the loop tests 12 buttons, but a pad has 9: isDown(9) to isDown(11) read past
    //! mButtons into mPrevButtons, so no step matches on a frame right after A, B or X was down.
    //! Every cheat has a step after one of those buttons, and it must come on the next frame (see
    //! Game::runFrame in jackmain/game.cpp), so none of them can be entered.
#ifdef DEBUG
    // Not from the original: the pad's 9 buttons
    const unsigned long lastBit = CHEAT_BUTTON(PAD_BUTTON_COUNT - 1);
#else
    const unsigned long lastBit = 0x800;
#endif
    for (unsigned long bit = 1; bit <= lastBit; bit <<= 1, i++) {
        if (pad->isDown(i)) {
            if (!(mask & bit)) {
                return 0;
            }
        } else {
            if (mask & bit) {
                return 0;
            }
        }
    }
    const PadAxis* padAxis = pad->mAxes;
    if ((mask & CHEAT_LEFT(PAD_CONTROL_STICK)) && padAxis[PAD_CONTROL_STICK].mX > -0.1f) {
        return 0;
    }
    if ((mask & CHEAT_RIGHT(PAD_CONTROL_STICK)) && padAxis[PAD_CONTROL_STICK].mX < 0.1f) {
        return 0;
    }
    if ((mask & CHEAT_UP(PAD_CONTROL_STICK)) && padAxis[PAD_CONTROL_STICK].mY < 0.1f) {
        return 0;
    }
    if ((mask & CHEAT_DOWN(PAD_CONTROL_STICK)) && padAxis[PAD_CONTROL_STICK].mY > -0.1f) {
        return 0;
    }
    if ((mask & CHEAT_LEFT(PAD_C_STICK)) && padAxis[PAD_C_STICK].mX > -0.1f) {
        return 0;
    }
    if ((mask & CHEAT_RIGHT(PAD_C_STICK)) && padAxis[PAD_C_STICK].mX < 0.1f) {
        return 0;
    }
    if ((mask & CHEAT_UP(PAD_C_STICK)) && padAxis[PAD_C_STICK].mY < 0.1f) {
        return 0;
    }
    if ((mask & CHEAT_DOWN(PAD_C_STICK)) && padAxis[PAD_C_STICK].mY > -0.1f) {
        return 0;
    }
    if ((mask & CHEAT_LEFT(PAD_DPAD)) && padAxis[PAD_DPAD].mX > -0.1f) {
        return 0;
    }
    if ((mask & CHEAT_RIGHT(PAD_DPAD)) && padAxis[PAD_DPAD].mX < 0.1f) {
        return 0;
    }
    if ((mask & CHEAT_UP(PAD_DPAD)) && padAxis[PAD_DPAD].mY < 0.1f) {
        return 0;
    }
    if ((mask & CHEAT_DOWN(PAD_DPAD)) && padAxis[PAD_DPAD].mY > -0.1f) {
        return 0;
    }
    return 1;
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

// 0x80062B34
void CheatWatcher::update(int arg, float timeStep)
{
    switch (mMenuState) {
    case 0:
        readPad(arg, timeStep);
        checkMenuButton(arg, timeStep);
        return;
    case 1: {
        if (pressedButton(getPad(g_playerPad), 7)) {
            mDebugCamera->leaveStack();
            mDebugCamera = 0;
            mMenuState = 0;
        }
        checkMenuButton(arg, timeStep);
        return;
    }
    case 2: {
        MenuPage* top = 0;
        if (mPages->mPages.begin() != mPages->mPages.end()) {
            top = mPages->mPages.back().mPtr;
        }
        if (!top) {
            mMenuState = mDebugCamera != 0;
            return;
        }
        mPages->update(timeStep);
        return;
    }
    case 3:
        mPages->mPages.clear();
        if (mDebugCamera) {
            mDebugCamera->leaveStack();
            mDebugCamera = 0;
        }
        mMenuState = 0;
        return;
    }
}

// 0x80062D00
void CheatWatcher::activateCheat(unsigned int cheat, int arg)
{
    switch (cheat) {
    case 0:
        if (g_pMissionTracker) {
            g_pMissionTracker->setHealthLevel(3);
        }
        if (g_sim && g_sim->playerCritter) {
            ((Critter*)g_sim->playerCritter)->resetHealth();
        }
        break;
    case 1:
        if (g_pMissionTracker) {
            g_pMissionTracker->setZenLevel(3);
        }
        if (g_sim && g_sim->playerCritter) {
            ((Critter*)g_sim->playerCritter)->resetHonor();
        }
        break;
    case 2:
        if (g_pMissionTracker) {
            g_pMissionTracker->m_swordLevels[1] = 1;
        }
        if (g_sword) {
            g_sword->pickElement(1);
        }
        break;
    case 3:
        if (g_pMissionTracker) {
            g_pMissionTracker->m_swordLevels[2] = 1;
        }
        if (g_sword) {
            g_sword->pickElement(2);
        }
        break;
    case 4:
        if (g_pMissionTracker) {
            g_pMissionTracker->m_swordLevels[4] = 1;
        }
        if (g_sword) {
            g_sword->pickElement(4);
        }
        break;
    }
}

// 0x80062E3C
void CheatWatcher::readPad(int arg, float timeStep)
{
    PadState* pad = getPad(g_playerPad);
    mSinceStep += timeStep;
    if (mSinceStep > g_cheatStepTime) {
        mStep = 0;
        mSinceStep = 0.0f;
    }
    if (mStep == 0) {
        for (int i = 0; i < 5; i++) {
            if (padMatchesStep(this, pad, g_cheatSequences[i][mStep])) {
                mSequence = i;
                mStep++;
                break;
            }
        }
    } else if (g_cheatSequences[mSequence][mStep] == 0) {
        activateCheat(mSequence, arg);
        mStep = 0;
        mSinceStep = 0.0f;
    } else if (padMatchesStep(this, pad, g_cheatSequences[mSequence][mStep])) {
        mStep++;
        mSinceStep = 0.0f;
    }
}

// 0x800642B0
// Closing the root page closes the menu
static void closeRootPage(MenuItem* item, int data)
{
    DebugRootPage* root = (DebugRootPage*)item->getPage();
    DynamicGraphsItem* dynamicGraphsItem = root->mDynamicGraphs;
    if (dynamicGraphsItem) {
        dynamicGraphsItem->mOpen = dynamicGraphsItem->setOpen(0);
        MenuItem* sel = root->mSelection.get();
        root->mDynamicGraphs->highlight(sel == root->mDynamicGraphs);
    }
    root->unk178->mMenuState = root->unk178->mDebugCamera != 0;
}

// 0x80064360
// Empty in this build: the report's code was compiled out
static void debugMemoryReport(MenuItem* item, int data)
{
}

// 0x80064364
CheatWatcher::CheatWatcher()
{
    mStep = 0;
    mSequence = 0;
    unkC = 0;
    mMenuState = 0;
    mSinceStep = 0.0f;
    mPages = new MenuStack;
    mDebugCamera = 0;
}

// 0x800643D4
CheatWatcher::~CheatWatcher()
{
    delete mPages;
}

// 0x80064424
void CheatWatcher::drawMenu()
{
    if (isMenuOpen()) {
        mPages->draw();
    }
}

// 0x80064460
bool CheatWatcher::isMenuOpen()
{
    return mMenuState == 2;
}

// 0x80064474
int CheatWatcher::isActive()
{
    switch (mMenuState) {
    case 1:
    case 2:
        return 1;
    }
    return 0;
}

#ifdef DEBUG
// Not from the original (see CheatWatcher::checkMenuButton): sends the player a message with no
// fields, 0xE (busy: it ignores the pad) or 0xD (no longer)
static void sendPlayerMessage(int type)
{
    if (g_sim->playerCritter) {
        ((Critter*)g_sim->playerCritter)->handleMessage(&type);
    }
}

static CheatWatcher* s_debugWatcher = 0;  // not from the original: the game's cheat watcher

// Not from the original: whether the debug menu is open (the debug camera then keeps still,
// jackmain/debugcamera.cpp)
bool isDebugMenuOpen()
{
    return s_debugWatcher && s_debugWatcher->isMenuOpen();
}
#endif


// 0x80064494
// Empty in the release, and nothing else opens the menu (sets mMenuState to 1 or 2) or builds a
// DebugRootPage: probably where the debug build checked for the button that opens it.
void CheatWatcher::checkMenuButton(int arg, float timeStep)
{
#ifdef DEBUG
    // Not from the original: made up for this project, to reach the debug menu and the debug
    // camera (the release has nothing here, nothing creates the camera, and how the debug build
    // did it is unknown). On port 1, A, B, L and R open the menu, and X, Y, L and R fly the camera
    // (START leaves it). While either is up, the player is "busy" (its messages 0xE and 0xD), so
    // Jack doesn't react to the pad; unkC (unused in the release) remembers that. This file isn't
    // linked from source yet, so for now `configure.py --debug-menu` patches the same code
    // (tools/debug_menu.s, tools/debug_camera.s) into a copy of the DOL instead.
    s_debugWatcher = this;
    if (unkC && mMenuState == 0) {
        sendPlayerMessage(0xD);  // back from the menu or the camera: the pad is the player's again
        unkC = 0;
    }
    PadState* pad = getPad(0);
    if (pad->isDown(PAD_X) && pad->isDown(PAD_Y) && pad->isDown(PAD_L) && pad->isDown(PAD_R) &&
        !(pad->mLocked[PAD_X] && pad->mLocked[PAD_Y] && pad->mLocked[PAD_L] && pad->mLocked[PAD_R])) {
        pad->mLocked[PAD_X] = 1;
        pad->mLocked[PAD_Y] = 1;
        pad->mLocked[PAD_L] = 1;
        pad->mLocked[PAD_R] = 1;
        if (mMenuState == 0) {
            // It starts where the camera in use is: it would be at (0, 0, 0), in no cell, and see
            // nothing (both are Cameras; the local DebugCamera here only declares what is used)
            Camera* current = (Camera*)g_sim->cameraStack->top();
            // The camera is a sim object of 0xC4 bytes, sized to a multiple of 8
            mDebugCamera = new (operator new(0xC8)) DebugCamera;
            if (current) {
                ((Camera*)mDebugCamera)->place(current->mEye, current->mRotation, current->mZone);
                mDebugCamera->setFov(current->mFov);
            }
            mMenuState = 1;
            if (!unkC) {
                sendPlayerMessage(0xE);
                unkC = 1;
            }
        }
        return;
    }
    if (!pad->isDown(PAD_A) || !pad->isDown(PAD_B) || !pad->isDown(PAD_L) || !pad->isDown(PAD_R)) {
        return;
    }
    if (pad->mLocked[PAD_A] && pad->mLocked[PAD_B] && pad->mLocked[PAD_L] && pad->mLocked[PAD_R]) {
        return;  // still held from the last time
    }
    // Locked until released: B is also the menu's "back"
    pad->mLocked[PAD_A] = 1;
    pad->mLocked[PAD_B] = 1;
    pad->mLocked[PAD_L] = 1;
    pad->mLocked[PAD_R] = 1;
    if (mPages->mPages.empty()) {
        mPages->openPage(CountedRef<MenuPage>(new DebugRootPage(this, arg)));
    }
    mMenuState = 2;
    if (!unkC) {
        sendPlayerMessage(0xE);
        unkC = 1;
    }
#endif
}

// 0x80064A30
// Teleports the player to the item's node
static void teleportToNode(MenuItem* item, int data)
{
    DebugRootPage* root = (DebugRootPage*)item->getPage();
    if (data == (int)g_sim->levelGraph) {
        g_sim->activateNode(item->mName.mText);
        root->unk178->mMenuState = root->unk178->mDebugCamera != 0;
        g_sim->cameraStack->activateUsable();
    }
}

// 0x80064C2C
// Toggles god mode and shows the new state in the item's name
static void debugToggleGodMode(MenuItem* item, int data)
{
    // NON-MATCHING: the original has `addi r3, r1, 0x8` where ours has `mr r3, r31` near the call
    // to strlcat.
    g_godMode ^= 1;
    FixedString<0x20> buf("God Mode : ");
    buf += g_godMode ? "on" : "off";
    item->setName(buf.mText);
}

// 0x80064CCC
static void debugFullHealth(MenuItem* item, int data)
{
    ((Critter*)g_sim->playerCritter)->resetHealth();
}

// 0x80064CF4
static void debugFullHonor(MenuItem* item, int data)
{
    ((Critter*)g_sim->playerCritter)->resetHonor();
}

// A debug message to the player: an item's name, and the flag it toggles
struct DebugToggleMessage {
    DebugToggleMessage(int type, MenuItem* item, int* flag) : mType(type), mArg(0), mItem(item), mFlag(flag) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int mArg;
    /* 0x08 */ MenuItem* mItem;
    /* 0x0C */ int* mFlag;  // the cheat flag it toggles
};

// 0x80064D1C
static void debugToggle(MenuItem* item, int data)
{
    ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(DebugToggleMessage(0x10, item, 0)));
}

// 0x80064D78
static void toggleInfiniteShurikens(MenuItem* item, int data)
{
    g_infiniteShurikens ^= 1;
    ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(DebugToggleMessage(0x10, item, &g_infiniteShurikens)));
    FixedString<0x20> buf("Infinite Shurikens : ");
    buf += g_infiniteShurikens ? "on" : "off";
    item->setName(buf.mText);
}

// 0x80064E5C
static void toggleInfiniteArrows(MenuItem* item, int data)
{
    g_infiniteArrows ^= 1;
    ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(DebugToggleMessage(0x10, item, &g_infiniteArrows)));
    FixedString<0x20> buf("Infinite Arrows : ");
    buf += g_infiniteArrows ? "on" : "off";
    item->setName(buf.mText);
}

// 0x80064F40
static void toggleUnattendedLotus(MenuItem* item, int data)
{
    g_godMode = g_unattendedLotus = g_unattendedLotus ^ 1;
    ((Critter*)g_sim->playerCritter)->handleMessage(tempPtr(DebugToggleMessage(0x10, item, &g_unattendedLotus)));
    FixedString<0x20> buf("Unattended Lotus : ");
    buf += g_unattendedLotus ? "on" : "off";
    item->setName(buf.mText);
}

// 0x80065028
static void debugAddKey(MenuItem* item, int data)
{
    ((Critter*)g_sim->playerCritter)->addKeys(1);
}

// A level to load and where to start
struct LevelLoad {
    /* 0x000 */ FixedString<0x104> unk0;
    /* 0x104 */ FixedString<0x104> mLevel;
    /* 0x208 */ FixedString<0x104> mStartNode;
};

// 0x80065054
// Completes the game and rolls the credits
static void completeGame(MenuItem* item, int data)
{
    g_pMissionTracker->setMovieSeen(g_pMissionTracker->mMission, 1);
    static LevelLoad load;
    load.unk0.mText[0] = 0;
    load.mLevel = "roll_credits";
    load.mStartNode = "startspot";
    g_sim->requests->mLevelRequest = &load;
    MenuPage* root = item->getRootPage();
    root->mStack->closePage(root);
}

// 0x80065154
// Restarts the level
static void restartLevel(MenuItem* item, int data)
{
    static LevelLoad load;
    load.unk0.mText[0] = 0;
    load.mLevel = g_sim->name;
    load.mStartNode = "startspot";
    g_sim->requests->mLevelRequest = &load;
    MenuPage* root = item->getRootPage();
    root->mStack->closePage(root);
}

// 0x8006523C
inline void formatText80(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x50, fmt, args);
    va_end(args);
    buf[0x4F] = 0;
}

// 0x800652F0
// Steps a setting
static void stepSetting(MenuItem* item, int data)
{
    Setting* setting = (Setting*)data;
    setting->increment();
    char buf[256];
    if (setting->mLabels) {
        sprintf(buf, "%.60s: %s", setting->mName, setting->mLabels[setting->mValue - setting->mMin]);
    } else {
        sprintf(buf, "%.60s: %d", setting->mName, setting->mValue);
    }
    item->setName(buf);
}

// 0x8006538C
// This file's copy of the 'wave' helper, unused (the calls go to jackmain/aimonsters.cpp's)
void* findSoundResourceUnused(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), files);
}

// 0x800653B8
static void debugAddRelics(MenuItem* item, int data)
{
    g_pMissionTracker->m_relicsFoundHere += 100;
}

// 0x800653CC
static void debugAddVillagers(MenuItem* item, int data)
{
    g_pMissionTracker->addRescued(0x1E);
}

// 0x800653F4
static void debugNextHealthLevel(MenuItem* item, int data)
{
    int count = g_pMissionTracker->m_healthLevel;
    count++;
    g_pMissionTracker->setHealthLevel(count % 4);
}

// 0x80065438
static void debugNextPowerLevel(MenuItem* item, int data)
{
    int count = g_pMissionTracker->m_powerLevel;
    count++;
    g_pMissionTracker->setPowerLevel(count % 4);
}

// 0x8006547C
static void debugNextZenLevel(MenuItem* item, int data)
{
    int count = g_pMissionTracker->m_zenLevel;
    count++;
    g_pMissionTracker->setZenLevel(count % 4);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
