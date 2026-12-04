#line 2 "c:/ad/jack/src/jackmain/unk_80062640.cpp"
// The debug menu (teleport, cheats, sound test, settings, mission numbers, the level's node
// graph, ...) and the pad sequences that turn cheats on. All names are placeholders (see
// CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_8010A5D0.h"
#include "elem/mud/nodemenu.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_8008D2AC.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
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
class Class_800F04A4;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void* fn_8000E4A4(const char* name, ResourceSet* a);  // a 'wave' resource
int playSoundOnce(const SoundData* d, unsigned long flags, Class_800F04A4* c, const Vec& p);  // plays it
unsigned long strlcpy(char* dst, const char* src, unsigned long size);  // strlcpy
unsigned long strlcat(char* dst, const char* src, unsigned long size);  // strlcat
const char* fn_8006CA04();  // the game's version
void fn_800705E4(void* p);
extern int lbl_803BFF44;  // the player's pad


// The sword (jackmain/unk_8008A768.cpp)
class Class_8008A768 {
public:
    void fn_8008B690(int element);
};
extern Class_8008A768* lbl_803BEB90;

// Other menu items (elem/mud)
class ChangeLevelMenu : public MenuItem {
public:
    ChangeLevelMenu();
};

class Class_800EE768 : public MenuItem {
public:
    Class_800EE768();

    char unk98[0x30];
};

int lbl_803BE56C = 0;  // god mode
int lbl_803BE570 = 0;  // infinite shurikens
int lbl_803BE574 = 0;  // infinite arrows
int lbl_803BE578 = 0;  // unattended lotus
const char* lbl_803BE57C[] = {"special/scottish", 0};  // the sounds to test
float lbl_803BE584 = 1.0f;  // how long a cheat sequence waits for its next step
int lbl_803BE588 = 0;
int lbl_803BE58C = 0;

// The cheat sequences: the masks of each step (buttons, then stick directions), 0 ending it
int lbl_8024BB60[5][10] = {
    {0x1200000, 1, 4, 8, 2},
    {0x2100000, 4, 1, 2, 8},
    {0x8400000, 2, 1, 4, 8},
    {0x4800000, 1, 4, 2, 8},
    {0x4400000, 4, 1, 8, 2},
};

// Unreferenced binary data after the cheat table (little-endian, the same layout as
// unk_8008A768.cpp's lbl_8026242C), extracted from main.dol at build time. What it is and
// which file really owns it are unknown: no code or data points into it, so the split's
// boundary is a guess.
unsigned char lbl_8024BC28[0x16578] = {
#include "jackmain/lbl_8024BC28.inc"
};

SettingHandle lbl_803BFAF4("enable cheat buttons", 0, 0, 2, 0);
SettingHandle lbl_803BFAF8("enable debug camera", 1, 0, 2, 0);

// Watches the pad for cheat sequences and runs the debug menu
class Class_80064364 {
public:
    Class_80064364();
    ~Class_80064364();
    void fn_80062B34(int a, float dt);  // update
    void fn_80062D00(unsigned int cheat, int a);  // turns a cheat on (a is unused)
    void fn_80062E3C(int a, float dt);  // reads the pad
    void fn_80064424();  // draws the menu
    bool fn_80064460();  // the menu is open
    int fn_80064474();
    void fn_80064494(int a, float dt);

    int unk0;    // the step of the sequence
    int unk4;    // the sequence
    float unk8;  // time since the last step
    int unkC;
    int unk10;   // 0 off, 1 waiting, 2 open, 3 closing
    MenuStack* unk14;  // the open pages
    void* unk18;
};

// A page that knows its cheat watcher
class Class_800634E0 : public MenuPage {
public:
    Class_800634E0(Class_80064364* c, int a);
    virtual ~Class_800634E0() {}

    Class_80064364* unk178;
    int unk17C;
};

Class_800634E0::Class_800634E0(Class_80064364* c, int a) : unk178(c), unk17C(a)
{
}

// The debug menu's root page
class Class_80062640 : public Class_800634E0 {
public:
    Class_80062640(Class_80064364* c, int a);

    DynamicGraphsItem* unk180;  // the dynamic graphs
};

// A submenu that fills itself when it is opened and empties when it is closed
class Class_8006352C : public MenuItem {
public:
    Class_8006352C()
    {
        mCallback = toggleSubmenu;
        mData = 0;
    }
    virtual int setOpen(int open)
    {
        if (open) {
            fn_v08();
        } else {
            fn_80063594();
        }
        return open;
    }
    virtual void fn_v08() = 0;  // fills it
    virtual void fn_80063594() { clearItems(); }
};

static void fn_80064A30(MenuItem* item, int data);
static void fn_800642B0(MenuItem* item, int data);
static void fn_80064360(MenuItem* item, int data);
static void fn_80064C2C(MenuItem* item, int data);
static void fn_80064CCC(MenuItem* item, int data);
static void fn_80064CF4(MenuItem* item, int data);
static void fn_80064D1C(MenuItem* item, int data);
static void fn_80064D78(MenuItem* item, int data);
static void fn_80064E5C(MenuItem* item, int data);
static void fn_80064F40(MenuItem* item, int data);
static void fn_80065028(MenuItem* item, int data);
static void fn_80065054(MenuItem* item, int data);
static void fn_80065154(MenuItem* item, int data);
static void fn_800652F0(MenuItem* item, int data);
static void fn_800653B8(MenuItem* item, int data);
static void fn_800653CC(MenuItem* item, int data);
static void fn_800653F4(MenuItem* item, int data);
static void fn_80065438(MenuItem* item, int data);
static void fn_8006547C(MenuItem* item, int data);
inline void fn_8006523C(char* buf, const char* fmt, ...);

// Teleports the player to one of the level's PlayerLocation nodes
class Class_800635E4 : public Class_8006352C {
public:
    virtual ~Class_800635E4();
    virtual void fn_v08()
    {
        NodeGraph* g = g_sim->levelGraph;
        if (!g) {
            return;
        }
        int n = g->getNodeCount();
        for (int i = 0; i < n; i++) {
            Node* node = (Node*)g->getNode(i)->asPlayerLocation();
            if (node) {
                MenuItem* it = new MenuItem;
                it->setName(node->getName());
                it->mCallback = (MenuCallback)fn_80064A30;
                it->mData = (int)g;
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

Class_800635E4::~Class_800635E4()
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
class Class_80064AD4 : public Class_8006352C {
public:
    virtual ~Class_80064AD4();
    virtual void fn_v08()
    {
        MenuItem* it = new MenuItem;
        it->setName("+100 relics");
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_800653B8;
        addItem(it);
        MenuItem* it2 = new MenuItem;
        it2->setName("+30 rescues");
        it2->mData = 0;
        it2->mCallback = (MenuCallback)fn_800653CC;
        addItem(it2);
        MenuItem* it3 = new MenuItem;
        it3->setName("health");
        it3->mData = 0;
        it3->mCallback = (MenuCallback)fn_800653F4;
        addItem(it3);
        MenuItem* it4 = new MenuItem;
        it4->setName("power");
        it4->mData = 0;
        it4->mCallback = (MenuCallback)fn_80065438;
        addItem(it4);
        MenuItem* it5 = new MenuItem;
        it5->setName("zen");
        it5->mData = 0;
        it5->mCallback = (MenuCallback)fn_8006547C;
        addItem(it5);
    }
};

Class_80064AD4::~Class_80064AD4()
{
}

// Game cheats
class Class_80063730 : public Class_8006352C {
public:
    virtual ~Class_80063730();
    virtual void fn_v08()
    {
        // NON-MATCHING: register allocation (this, the buffer and the item in r31, r28 and r30
        // in the original) and the varargs argument-order tie of the item names
        MenuItem* it = new MenuItem;
        FixedString<0x20> buf("God Mode : ");
        buf += lbl_803BE56C ? "on" : "off";
        it->setName(buf.mText);
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80064C2C;
        addItem(it);
        it = new MenuItem;
        it->setName("Full Health");
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80064CCC;
        addItem(it);
        it = new MenuItem;
        it->setName("Full Honor");
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80064CF4;
        addItem(it);
        it = new MenuItem;
        it->setName("Infinite Shurikens");
        buf = "Infinite Shurikens : ";
        buf += lbl_803BE570 ? "on" : "off";
        it->setName(buf.mText);
        it->mCallback = (MenuCallback)fn_80064D78;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Infinite Arrows");
        buf = "Infinite Arrows : ";
        buf += lbl_803BE574 ? "on" : "off";
        it->setName(buf.mText);
        it->mCallback = (MenuCallback)fn_80064E5C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        buf = "Unattended Lotus : ";
        buf += lbl_803BE578 ? "on" : "off";
        it->setName(buf.mText);
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80064F40;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Default");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Fire");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Crystal");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Ice");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Sword : Electric");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Default");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Bamboo");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Rock");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Leather");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Armor : Urban");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Body : Default");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Body : Shirtless");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Unlock Scroll Combos");
        it->mCallback = (MenuCallback)fn_80064D1C;
        it->mData = 0;
        addItem(it);
        it = new MenuItem;
        it->setName("Free Key");
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80065028;
        addItem(it);
        Class_80064AD4* r = new Class_80064AD4;
        r->setName("Relic Powerups...");
        addItem(r);
        it = new MenuItem;
        it->setName("Complete Game (unlock)");
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80065054;
        addItem(it);
    }
};

Class_80063730::~Class_80063730()
{
}

// Random housekeeping tools (none)
class Class_80063DFC : public Class_8006352C {
public:
    virtual ~Class_80063DFC();
    void fn_80063DF4() {}
    void fn_80063DF8() {}
    Class_80063DFC()
    {
        setName("Random Housekeeping Tools...");
    }
    virtual void fn_v08() {}
};

Class_80063DFC::~Class_80063DFC()
{
}

// Plays a sound by the item's name
class Class_80063EEC : public Class_8006352C {
public:
    virtual ~Class_80063EEC();
    static void fn_80063E94(MenuItem* item, int data)
    {
        void* s = fn_8000E4A4(item->mName.mText, 0);
        if (s) {
            playSoundOnce((const SoundData*)s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    Class_80063EEC()
    {
        setName("Test Sound...");
    }
    virtual void fn_v08()
    {
        for (const char** p = lbl_803BE57C; *p; p++) {
            MenuItem* it = new MenuItem;
            it->setName(*p);
            it->mCallback = (MenuCallback)fn_80063E94;
            it->mData = 0;
            addItem(it);
        }
        sortItems();
    }
};

Class_80063EEC::~Class_80063EEC()
{
}

// Where am I: the level (choosing it restarts it) and the player's position
class Class_80064008 : public Class_8006352C {
public:
    virtual ~Class_80064008();
    virtual void fn_v08()
    {
        MenuItem* it = new MenuItem;
        it->setName(g_sim->name);
        it->mData = 0;
        it->mCallback = (MenuCallback)fn_80065154;
        addItem(it);
        MenuItem* it2 = new MenuItem;
        Vec p = ((Class_800683D4*)g_sim->playerCritter)->getCenter();
        char buf[0x50];
        buf[0] = 0;
        fn_8006523C(buf, "[%.2f %2f %2f]", p.mX, p.mY, p.mZ);
        it2->setName(buf);
        addItem(it2);
    }
};

Class_80064008::~Class_80064008()
{
}

// The missions' numbers
class Class_80064118 : public Class_8006352C {
public:
    virtual ~Class_80064118();
    virtual void fn_v08()
    {
        g_pMissionTracker->fn_80095DE4();
        for (int i = -1; i < 0x4B; i++) {
            MenuItem* it = new MenuItem;
            it->setName(g_pMissionTracker->fn_80095E50(i));
            addItem(it);
        }
    }
};

Class_80064118::~Class_80064118()
{
}

// The settings; choosing one steps its value
class Class_800641C0 : public Class_8006352C {
public:
    virtual ~Class_800641C0();
    virtual void fn_v08()
    {
        int n = getSettingCount();
        for (int i = 0; i < n; i++) {
            Setting* s = getSettingAt(i);
            MenuItem* it = new MenuItem;
            it->mCallback = (MenuCallback)fn_800652F0;
            it->mData = (int)s;
            char buf[256];
            if (s->mLabels) {
                sprintf(buf, "%.60s: %s", s->mName, s->mLabels[s->mValue - s->mMin]);
            } else {
                sprintf(buf, "%.60s: %d", s->mName, s->mValue);
            }
            it->setName(buf);
            addItem(it);
        }
        sortItems();
    }
};

Class_800641C0::~Class_800641C0()
{
}

Class_80062640::Class_80062640(Class_80064364* c, int a) : Class_800634E0(c, a)
{
    unk180 = 0;
    setTitle(fn_8006CA04());
    mCloseData = 0;
    mCloseCallback = (MenuCallback)fn_800642B0;
    addItem(new ChangeLevelMenu);
    Class_800635E4* it = new Class_800635E4;
    it->setName("Teleport player...");
    addItem(it);
    Class_80063730* it2 = new Class_80063730;
    it2->setName("Game Cheats...");
    addItem(it2);
    addItem(new Class_80063DFC);
    addItem(new Class_800EE768);
    addItem(new Class_80063EEC);
    Class_800641C0* it3 = new Class_800641C0;
    it3->setName("Debug options...");
    addItem(it3);
    addItem(new NodeGraphItem(g_sim->levelGraph, FixedString<100>("Level NodeGraph debug...").mText));
    unk180 = new DynamicGraphsItem;
    addItem(unk180);
    MenuItem* it4 = new MenuItem;
    it4->setName("Memory allocation report");
    it4->mData = 0;
    it4->mCallback = (MenuCallback)fn_80064360;
    addItem(it4);
    Class_80064008* it5 = new Class_80064008;
    it5->setName("Where Am I? ...");
    addItem(it5);
    Class_80064118* it6 = new Class_80064118;
    it6->setName("Mission Numbers ...");
    addItem(it6);
}

// Whether the pad matches a step's mask
int fn_80062984(Class_80064364* c, PadState* pad, unsigned long mask)
{
    int i = 0;
    for (unsigned long bit = 1; bit <= 0x800; bit <<= 1, i++) {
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
    const PadAxis* s = pad->mAxes;
    if ((mask & 0x100000) && s[0].mX > -0.1f) {
        return 0;
    }
    if ((mask & 0x200000) && s[0].mX < 0.1f) {
        return 0;
    }
    if ((mask & 0x400000) && s[0].mY < 0.1f) {
        return 0;
    }
    if ((mask & 0x800000) && s[0].mY > -0.1f) {
        return 0;
    }
    if ((mask & 0x1000000) && s[1].mX > -0.1f) {
        return 0;
    }
    if ((mask & 0x2000000) && s[1].mX < 0.1f) {
        return 0;
    }
    if ((mask & 0x4000000) && s[1].mY < 0.1f) {
        return 0;
    }
    if ((mask & 0x8000000) && s[1].mY > -0.1f) {
        return 0;
    }
    if ((mask & 0x10000000) && s[2].mX > -0.1f) {
        return 0;
    }
    if ((mask & 0x20000000) && s[2].mX < 0.1f) {
        return 0;
    }
    if ((mask & 0x40000000) && s[2].mY < 0.1f) {
        return 0;
    }
    if ((mask & 0x80000000) && s[2].mY > -0.1f) {
        return 0;
    }
    return 1;
}

// Whether a button went down this frame
static inline int fn_80062B34_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

void Class_80064364::fn_80062B34(int a, float dt)
{
    switch (unk10) {
    case 0:
        fn_80062E3C(a, dt);
        fn_80064494(a, dt);
        return;
    case 1: {
        if (fn_80062B34_inline(getPad(lbl_803BFF44), 7)) {
            fn_800705E4(unk18);
            unk18 = 0;
            unk10 = 0;
        }
        fn_80064494(a, dt);
        return;
    }
    case 2: {
        MenuPage* top = 0;
        if (unk14->mPages.begin() != unk14->mPages.end()) {
            top = unk14->mPages.back().mPtr;
        }
        if (!top) {
            unk10 = unk18 != 0;
            return;
        }
        unk14->update(dt);
        return;
    }
    case 3:
        unk14->mPages.clear();
        if (unk18) {
            fn_800705E4(unk18);
            unk18 = 0;
        }
        unk10 = 0;
        return;
    }
}

void Class_80064364::fn_80062D00(unsigned int cheat, int a)
{
    switch (cheat) {
    case 0:
        if (g_pMissionTracker) {
            g_pMissionTracker->fn_80095754(3);
        }
        if (g_sim && g_sim->playerCritter) {
            ((Class_800683D4*)g_sim->playerCritter)->fn_8006B668();
        }
        break;
    case 1:
        if (g_pMissionTracker) {
            g_pMissionTracker->fn_800957EC(3);
        }
        if (g_sim && g_sim->playerCritter) {
            ((Class_800683D4*)g_sim->playerCritter)->fn_8006B784();
        }
        break;
    case 2:
        if (g_pMissionTracker) {
            g_pMissionTracker->unk124[1] = 1;
        }
        if (lbl_803BEB90) {
            lbl_803BEB90->fn_8008B690(1);
        }
        break;
    case 3:
        if (g_pMissionTracker) {
            g_pMissionTracker->unk124[2] = 1;
        }
        if (lbl_803BEB90) {
            lbl_803BEB90->fn_8008B690(2);
        }
        break;
    case 4:
        if (g_pMissionTracker) {
            g_pMissionTracker->unk124[4] = 1;
        }
        if (lbl_803BEB90) {
            lbl_803BEB90->fn_8008B690(4);
        }
        break;
    }
}

void Class_80064364::fn_80062E3C(int a, float dt)
{
    PadState* pad = getPad(lbl_803BFF44);
    unk8 += dt;
    if (unk8 > lbl_803BE584) {
        unk0 = 0;
        unk8 = 0.0f;
    }
    if (unk0 == 0) {
        for (int i = 0; i < 5; i++) {
            if (fn_80062984(this, pad, lbl_8024BB60[i][unk0])) {
                unk4 = i;
                unk0++;
                break;
            }
        }
    } else if (lbl_8024BB60[unk4][unk0] == 0) {
        fn_80062D00(unk4, a);
        unk0 = 0;
        unk8 = 0.0f;
    } else if (fn_80062984(this, pad, lbl_8024BB60[unk4][unk0])) {
        unk0++;
        unk8 = 0.0f;
    }
}

// Closing the root page closes the menu
static void fn_800642B0(MenuItem* item, int data)
{
    Class_80062640* root = (Class_80062640*)item->getPage();
    DynamicGraphsItem* g = root->unk180;
    if (g) {
        g->mOpen = g->setOpen(0);
        MenuItem* sel = root->mSelection.get();
        root->unk180->highlight(sel == root->unk180);
    }
    root->unk178->unk10 = root->unk178->unk18 != 0;
}

static void fn_80064360(MenuItem* item, int data)
{
}

Class_80064364::Class_80064364()
{
    unk0 = 0;
    unk4 = 0;
    unkC = 0;
    unk10 = 0;
    unk8 = 0.0f;
    unk14 = new MenuStack;
    unk18 = 0;
}

Class_80064364::~Class_80064364()
{
    delete unk14;
}

void Class_80064364::fn_80064424()
{
    if (fn_80064460()) {
        unk14->draw();
    }
}

bool Class_80064364::fn_80064460()
{
    return unk10 == 2;
}

int Class_80064364::fn_80064474()
{
    switch (unk10) {
    case 1:
    case 2:
        return 1;
    }
    return 0;
}

void Class_80064364::fn_80064494(int a, float dt)
{
}

// Teleports the player to the item's node
static void fn_80064A30(MenuItem* item, int data)
{
    Class_80062640* root = (Class_80062640*)item->getPage();
    if (data == (int)g_sim->levelGraph) {
        g_sim->activateNode(item->mName.mText);
        root->unk178->unk10 = root->unk178->unk18 != 0;
        g_sim->cameraStack->activateUsable();
    }
}

static void fn_80064C2C(MenuItem* item, int data)
{
    // NON-MATCHING: the original has `addi r3, r1, 0x8` where ours has `mr r3, r31` near the call
    // to strlcat.
    lbl_803BE56C ^= 1;
    FixedString<0x20> buf("God Mode : ");
    buf += lbl_803BE56C ? "on" : "off";
    item->setName(buf.mText);
}

static void fn_80064CCC(MenuItem* item, int data)
{
    ((Class_800683D4*)g_sim->playerCritter)->fn_8006B668();
}

static void fn_80064CF4(MenuItem* item, int data)
{
    ((Class_800683D4*)g_sim->playerCritter)->fn_8006B784();
}

// A debug message to the player: an item's name, and the flag it toggles
struct Struct_80064D1C_Msg {
    Struct_80064D1C_Msg(int type, MenuItem* item, int* v) : unk0(type), unk4(0), unk8(item), unkC(v) {}

    int unk0;
    int unk4;
    MenuItem* unk8;
    int* unkC;
};

static void fn_80064D1C(MenuItem* item, int data)
{
    ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_80064D1C_Msg(0x10, item, 0)));
}

static void fn_80064D78(MenuItem* item, int data)
{
    lbl_803BE570 ^= 1;
    ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_80064D1C_Msg(0x10, item, &lbl_803BE570)));
    FixedString<0x20> buf("Infinite Shurikens : ");
    buf += lbl_803BE570 ? "on" : "off";
    item->setName(buf.mText);
}

static void fn_80064E5C(MenuItem* item, int data)
{
    lbl_803BE574 ^= 1;
    ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_80064D1C_Msg(0x10, item, &lbl_803BE574)));
    FixedString<0x20> buf("Infinite Arrows : ");
    buf += lbl_803BE574 ? "on" : "off";
    item->setName(buf.mText);
}

static void fn_80064F40(MenuItem* item, int data)
{
    lbl_803BE56C = lbl_803BE578 = lbl_803BE578 ^ 1;
    ((Class_800683D4*)g_sim->playerCritter)->handleMessage(tempPtr(Struct_80064D1C_Msg(0x10, item, &lbl_803BE578)));
    FixedString<0x20> buf("Unattended Lotus : ");
    buf += lbl_803BE578 ? "on" : "off";
    item->setName(buf.mText);
}

static void fn_80065028(MenuItem* item, int data)
{
    ((Class_800683D4*)g_sim->playerCritter)->fn_8006B868(1);
}

// A level to load and where to start
struct Struct_80065054_Load {
    FixedString<0x104> unk0;
    FixedString<0x104> unk104;  // the level
    FixedString<0x104> unk208;  // its start node
};

// Completes the game and rolls the credits
static void fn_80065054(MenuItem* item, int data)
{
    g_pMissionTracker->fn_80096164(g_pMissionTracker->unk4CF0, 1);
    static Struct_80065054_Load load;
    load.unk0.mText[0] = 0;
    load.unk104 = "roll_credits";
    load.unk208 = "startspot";
    g_sim->requests->mLevelRequest = (int)&load;
    MenuPage* root = item->getRootPage();
    root->mStack->closePage(root);
}

// Restarts the level
static void fn_80065154(MenuItem* item, int data)
{
    static Struct_80065054_Load load;
    load.unk0.mText[0] = 0;
    load.unk104 = g_sim->name;
    load.unk208 = "startspot";
    g_sim->requests->mLevelRequest = (int)&load;
    MenuPage* root = item->getRootPage();
    root->mStack->closePage(root);
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

// Steps a setting
static void fn_800652F0(MenuItem* item, int data)
{
    Setting* s = (Setting*)data;
    s->increment();
    char buf[256];
    if (s->mLabels) {
        sprintf(buf, "%.60s: %s", s->mName, s->mLabels[s->mValue - s->mMin]);
    } else {
        sprintf(buf, "%.60s: %d", s->mName, s->mValue);
    }
    item->setName(buf);
}

// This file's copy of the 'wave' helper (the calls go to jackmain/unk_80006514.cpp's)
void* fn_8006538C(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

static void fn_800653B8(MenuItem* item, int data)
{
    g_pMissionTracker->unk70 += 100;
}

static void fn_800653CC(MenuItem* item, int data)
{
    g_pMissionTracker->fn_800938B8(0x1E);
}

static void fn_800653F4(MenuItem* item, int data)
{
    int n = g_pMissionTracker->unk88;
    n++;
    g_pMissionTracker->fn_80095754(n % 4);
}

static void fn_80065438(MenuItem* item, int data)
{
    int n = g_pMissionTracker->unk8C;
    n++;
    g_pMissionTracker->fn_800957A0(n % 4);
}

static void fn_8006547C(MenuItem* item, int data)
{
    int n = g_pMissionTracker->unk90;
    n++;
    g_pMissionTracker->fn_800957EC(n % 4);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
