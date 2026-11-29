#line 2 "c:/ad/jack/src/jackmain/unk_80062640.cpp"
// The debug menu (teleport, cheats, sound test, settings, mission numbers, the level's node
// graph, ...) and the pad sequences that turn cheats on. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_8010A5D0.h"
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

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_8013EA5C;
struct Struct_801500D4_Data;
class Class_800F04A4;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource
int fn_801451FC(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c, const Vec& p);  // plays it
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
unsigned long fn_80191B14(char* dst, const char* src, unsigned long size);  // strlcat
const char* fn_8006CA04();  // the game's version
void fn_800705E4(void* p);
extern int lbl_803BFF44;  // the player's pad

// The settings (elem/bent/unk_801831B8.cpp)
struct Struct_80184180_Setting {
    void fn_80184240();  // next value

    const char* unk0;  // name
    int unk4;  // value
    int unk8;  // min
    int unkC;
    void (*unk10)(int value);
    const char** unk14;  // value labels
};
int fn_80184310();  // number of settings
Struct_80184180_Setting* fn_801843AC(int i);

// The sword (jackmain/unk_8008A768.cpp)
class Class_8008A768 {
public:
    void fn_8008B690(int element);
};
extern Class_8008A768* lbl_803BEB90;

// Other menu items (elem/mud)
class Class_80107980 : public Class_8010DED8 {
public:
    Class_80107980();
};

class Class_801147F4 : public Class_8010DED8 {
public:
    Class_801147F4(Class_8011127C* g, const char* name);

    char unk98[0x6C];
};

class Class_801148FC : public Class_8010DED8 {
public:
    Class_801148FC();
};

class Class_800EE768 : public Class_8010DED8 {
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

Class_80183234 lbl_803BFAF4("enable cheat buttons", 0, 0, 2, 0);
Class_80183234 lbl_803BFAF8("enable debug camera", 1, 0, 2, 0);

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
    Class_8010C294* unk14;  // the open pages
    void* unk18;
};

// A page that knows its cheat watcher
class Class_800634E0 : public Class_8010AC9C {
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

    Class_801148FC* unk180;  // the dynamic graphs
};

// A submenu that fills itself when it is opened and empties when it is closed
class Class_8006352C : public Class_8010DED8 {
public:
    Class_8006352C()
    {
        unk8C = fn_8010E3FC;
        unk90 = 0;
    }
    virtual int fn_v07(int open)
    {
        if (open) {
            fn_v08();
        } else {
            fn_80063594();
        }
        return open;
    }
    virtual void fn_v08() = 0;  // fills it
    virtual void fn_80063594() { fn_8010A5D0(); }
};

static void fn_80064A30(Class_8010DED8* item, int data);
static void fn_800642B0(Class_8010DED8* item, int data);
static void fn_80064360(Class_8010DED8* item, int data);
static void fn_80064C2C(Class_8010DED8* item, int data);
static void fn_80064CCC(Class_8010DED8* item, int data);
static void fn_80064CF4(Class_8010DED8* item, int data);
static void fn_80064D1C(Class_8010DED8* item, int data);
static void fn_80064D78(Class_8010DED8* item, int data);
static void fn_80064E5C(Class_8010DED8* item, int data);
static void fn_80064F40(Class_8010DED8* item, int data);
static void fn_80065028(Class_8010DED8* item, int data);
static void fn_80065054(Class_8010DED8* item, int data);
static void fn_80065154(Class_8010DED8* item, int data);
static void fn_800652F0(Class_8010DED8* item, int data);
static void fn_800653B8(Class_8010DED8* item, int data);
static void fn_800653CC(Class_8010DED8* item, int data);
static void fn_800653F4(Class_8010DED8* item, int data);
static void fn_80065438(Class_8010DED8* item, int data);
static void fn_8006547C(Class_8010DED8* item, int data);
inline void fn_8006523C(char* buf, const char* fmt, ...);

// Teleports the player to one of the level's PlayerLocation nodes
class Class_800635E4 : public Class_8006352C {
public:
    virtual ~Class_800635E4();
    virtual void fn_v08()
    {
        Class_8011127C* g = lbl_803C020C->levelGraph;
        if (!g) {
            return;
        }
        int n = g->fn_80111360();
        for (int i = 0; i < n; i++) {
            Class_80110DEC* node = (Class_80110DEC*)g->fn_80111374(i)->fn_80110A24();
            if (node) {
                Class_8010DED8* it = new Class_8010DED8;
                it->fn_8010AA38(node->fn_80110E50());
                it->unk8C = (Func_8010DED8)fn_80064A30;
                it->unk90 = (int)g;
                fn_8010A660(it);
            }
        }
        if (unk10.size() != 0) {
            fn_8010E068();
        } else {
            Class_8010DED8* it = new Class_8010DED8;
            it->fn_8010AA38("No PlayerLocation nodes in level");
            fn_8010A660(it);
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
inline void fn_800635E4_restore(Class_8010DED8* it, Class_8010DED8* none)
{
    it->fn_8010AA38("Restore Game...");
    none->fn_8010AA38("No Saved Games available");
}

// Relic powerups
class Class_80064AD4 : public Class_8006352C {
public:
    virtual ~Class_80064AD4();
    virtual void fn_v08()
    {
        Class_8010DED8* it = new Class_8010DED8;
        it->fn_8010AA38("+100 relics");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_800653B8;
        fn_8010A660(it);
        Class_8010DED8* it2 = new Class_8010DED8;
        it2->fn_8010AA38("+30 rescues");
        it2->unk90 = 0;
        it2->unk8C = (Func_8010DED8)fn_800653CC;
        fn_8010A660(it2);
        Class_8010DED8* it3 = new Class_8010DED8;
        it3->fn_8010AA38("health");
        it3->unk90 = 0;
        it3->unk8C = (Func_8010DED8)fn_800653F4;
        fn_8010A660(it3);
        Class_8010DED8* it4 = new Class_8010DED8;
        it4->fn_8010AA38("power");
        it4->unk90 = 0;
        it4->unk8C = (Func_8010DED8)fn_80065438;
        fn_8010A660(it4);
        Class_8010DED8* it5 = new Class_8010DED8;
        it5->fn_8010AA38("zen");
        it5->unk90 = 0;
        it5->unk8C = (Func_8010DED8)fn_8006547C;
        fn_8010A660(it5);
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
        Class_8010DED8* it = new Class_8010DED8;
        Class_8008D2AC<0x20> buf("God Mode : ");
        buf += lbl_803BE56C ? "on" : "off";
        it->fn_8010AA38(buf.unk0);
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80064C2C;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Full Health");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80064CCC;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Full Honor");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80064CF4;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Infinite Shurikens");
        buf = "Infinite Shurikens : ";
        buf += lbl_803BE570 ? "on" : "off";
        it->fn_8010AA38(buf.unk0);
        it->unk8C = (Func_8010DED8)fn_80064D78;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Infinite Arrows");
        buf = "Infinite Arrows : ";
        buf += lbl_803BE574 ? "on" : "off";
        it->fn_8010AA38(buf.unk0);
        it->unk8C = (Func_8010DED8)fn_80064E5C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        buf = "Unattended Lotus : ";
        buf += lbl_803BE578 ? "on" : "off";
        it->fn_8010AA38(buf.unk0);
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80064F40;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Sword : Default");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Sword : Fire");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Sword : Crystal");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Sword : Ice");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Sword : Electric");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Armor : Default");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Armor : Bamboo");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Armor : Rock");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Armor : Leather");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Armor : Urban");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Body : Default");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Body : Shirtless");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Unlock Scroll Combos");
        it->unk8C = (Func_8010DED8)fn_80064D1C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Free Key");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80065028;
        fn_8010A660(it);
        Class_80064AD4* r = new Class_80064AD4;
        r->fn_8010AA38("Relic Powerups...");
        fn_8010A660(r);
        it = new Class_8010DED8;
        it->fn_8010AA38("Complete Game (unlock)");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80065054;
        fn_8010A660(it);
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
        fn_8010AA38("Random Housekeeping Tools...");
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
    static void fn_80063E94(Class_8010DED8* item, int data)
    {
        void* s = fn_8000E4A4(item->unk20.unk0, 0);
        if (s) {
            fn_801451FC((const Struct_801500D4_Data*)s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    Class_80063EEC()
    {
        fn_8010AA38("Test Sound...");
    }
    virtual void fn_v08()
    {
        for (const char** p = lbl_803BE57C; *p; p++) {
            Class_8010DED8* it = new Class_8010DED8;
            it->fn_8010AA38(*p);
            it->unk8C = (Func_8010DED8)fn_80063E94;
            it->unk90 = 0;
            fn_8010A660(it);
        }
        fn_8010E068();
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
        Class_8010DED8* it = new Class_8010DED8;
        it->fn_8010AA38(lbl_803C020C->unkC);
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80065154;
        fn_8010A660(it);
        Class_8010DED8* it2 = new Class_8010DED8;
        Vec p = ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A2F0();
        char buf[0x50];
        buf[0] = 0;
        fn_8006523C(buf, "[%.2f %2f %2f]", p.unk0, p.unk4, p.unk8);
        it2->fn_8010AA38(buf);
        fn_8010A660(it2);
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
            Class_8010DED8* it = new Class_8010DED8;
            it->fn_8010AA38(g_pMissionTracker->fn_80095E50(i));
            fn_8010A660(it);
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
        int n = fn_80184310();
        for (int i = 0; i < n; i++) {
            Struct_80184180_Setting* s = fn_801843AC(i);
            Class_8010DED8* it = new Class_8010DED8;
            it->unk8C = (Func_8010DED8)fn_800652F0;
            it->unk90 = (int)s;
            char buf[256];
            if (s->unk14) {
                sprintf(buf, "%.60s: %s", s->unk0, s->unk14[s->unk4 - s->unk8]);
            } else {
                sprintf(buf, "%.60s: %d", s->unk0, s->unk4);
            }
            it->fn_8010AA38(buf);
            fn_8010A660(it);
        }
        fn_8010E068();
    }
};

Class_800641C0::~Class_800641C0()
{
}

Class_80062640::Class_80062640(Class_80064364* c, int a) : Class_800634E0(c, a)
{
    unk180 = 0;
    fn_8010E548(fn_8006CA04());
    unk164 = 0;
    unk160 = (Func_8010DED8)fn_800642B0;
    fn_8010A660(new Class_80107980);
    Class_800635E4* it = new Class_800635E4;
    it->fn_8010AA38("Teleport player...");
    fn_8010A660(it);
    Class_80063730* it2 = new Class_80063730;
    it2->fn_8010AA38("Game Cheats...");
    fn_8010A660(it2);
    fn_8010A660(new Class_80063DFC);
    fn_8010A660(new Class_800EE768);
    fn_8010A660(new Class_80063EEC);
    Class_800641C0* it3 = new Class_800641C0;
    it3->fn_8010AA38("Debug options...");
    fn_8010A660(it3);
    fn_8010A660(new Class_801147F4(lbl_803C020C->levelGraph, Class_8008D2AC<100>("Level NodeGraph debug...").unk0));
    unk180 = new Class_801148FC;
    fn_8010A660(unk180);
    Class_8010DED8* it4 = new Class_8010DED8;
    it4->fn_8010AA38("Memory allocation report");
    it4->unk90 = 0;
    it4->unk8C = (Func_8010DED8)fn_80064360;
    fn_8010A660(it4);
    Class_80064008* it5 = new Class_80064008;
    it5->fn_8010AA38("Where Am I? ...");
    fn_8010A660(it5);
    Class_80064118* it6 = new Class_80064118;
    it6->fn_8010AA38("Mission Numbers ...");
    fn_8010A660(it6);
}

// Whether the pad matches a step's mask
int fn_80062984(Class_80064364* c, Class_80199134* pad, unsigned long mask)
{
    int i = 0;
    for (unsigned long bit = 1; bit <= 0x800; bit <<= 1, i++) {
        if (pad->fn_80199134_inline3(i)) {
            if (!(mask & bit)) {
                return 0;
            }
        } else {
            if (mask & bit) {
                return 0;
            }
        }
    }
    const Class_801991F8* s = pad->unk0;
    if ((mask & 0x100000) && s[0].unk0 > -0.1f) {
        return 0;
    }
    if ((mask & 0x200000) && s[0].unk0 < 0.1f) {
        return 0;
    }
    if ((mask & 0x400000) && s[0].unk4 < 0.1f) {
        return 0;
    }
    if ((mask & 0x800000) && s[0].unk4 > -0.1f) {
        return 0;
    }
    if ((mask & 0x1000000) && s[1].unk0 > -0.1f) {
        return 0;
    }
    if ((mask & 0x2000000) && s[1].unk0 < 0.1f) {
        return 0;
    }
    if ((mask & 0x4000000) && s[1].unk4 < 0.1f) {
        return 0;
    }
    if ((mask & 0x8000000) && s[1].unk4 > -0.1f) {
        return 0;
    }
    if ((mask & 0x10000000) && s[2].unk0 > -0.1f) {
        return 0;
    }
    if ((mask & 0x20000000) && s[2].unk0 < 0.1f) {
        return 0;
    }
    if ((mask & 0x40000000) && s[2].unk4 < 0.1f) {
        return 0;
    }
    if ((mask & 0x80000000) && s[2].unk4 > -0.1f) {
        return 0;
    }
    return 1;
}

// Whether a button went down this frame
static inline int fn_80062B34_inline(Class_80199134* pad, int i)
{
    if (pad->fn_80199134_inline3(i) && !pad->unk64[i]) {
        pad->unk64[i] = 1;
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
        if (fn_80062B34_inline(fn_801967A8(lbl_803BFF44), 7)) {
            fn_800705E4(unk18);
            unk18 = 0;
            unk10 = 0;
        }
        fn_80064494(a, dt);
        return;
    }
    case 2: {
        Class_8010AC9C* top = 0;
        if (unk14->unk0.begin() != unk14->unk0.end()) {
            top = unk14->unk0.back().unk0;
        }
        if (!top) {
            unk10 = unk18 != 0;
            return;
        }
        unk14->fn_8010C430(dt);
        return;
    }
    case 3:
        unk14->unk0.clear();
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
        if (lbl_803C020C && lbl_803C020C->playerCritter) {
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B668();
        }
        break;
    case 1:
        if (g_pMissionTracker) {
            g_pMissionTracker->fn_800957EC(3);
        }
        if (lbl_803C020C && lbl_803C020C->playerCritter) {
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B784();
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
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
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
static void fn_800642B0(Class_8010DED8* item, int data)
{
    Class_80062640* root = (Class_80062640*)item->fn_8010E484();
    Class_801148FC* g = root->unk180;
    if (g) {
        g->unk94 = g->fn_v07(0);
        Class_8010DED8* sel = root->unk13C.fn_801960B8_inline2();
        root->unk180->fn_8010E328(sel == root->unk180);
    }
    root->unk178->unk10 = root->unk178->unk18 != 0;
}

static void fn_80064360(Class_8010DED8* item, int data)
{
}

Class_80064364::Class_80064364()
{
    unk0 = 0;
    unk4 = 0;
    unkC = 0;
    unk10 = 0;
    unk8 = 0.0f;
    unk14 = new Class_8010C294;
    unk18 = 0;
}

Class_80064364::~Class_80064364()
{
    delete unk14;
}

void Class_80064364::fn_80064424()
{
    if (fn_80064460()) {
        unk14->fn_8010C4DC();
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
static void fn_80064A30(Class_8010DED8* item, int data)
{
    Class_80062640* root = (Class_80062640*)item->fn_8010E484();
    if (data == (int)lbl_803C020C->levelGraph) {
        lbl_803C020C->fn_80143240(item->unk20.unk0);
        root->unk178->unk10 = root->unk178->unk18 != 0;
        lbl_803C020C->cameraStack->fn_800F63D8();
    }
}

static void fn_80064C2C(Class_8010DED8* item, int data)
{
    // NON-MATCHING: the original has `addi r3, r1, 0x8` where ours has `mr r3, r31` near the call
    // to fn_80191B14.
    lbl_803BE56C ^= 1;
    Class_8008D2AC<0x20> buf("God Mode : ");
    buf += lbl_803BE56C ? "on" : "off";
    item->fn_8010AA38(buf.unk0);
}

static void fn_80064CCC(Class_8010DED8* item, int data)
{
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B668();
}

static void fn_80064CF4(Class_8010DED8* item, int data)
{
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B784();
}

// A debug message to the player: an item's name, and the flag it toggles
struct Struct_80064D1C_Msg {
    Struct_80064D1C_Msg(int type, Class_8010DED8* item, int* v) : unk0(type), unk4(0), unk8(item), unkC(v) {}

    int unk0;
    int unk4;
    Class_8010DED8* unk8;
    int* unkC;
};

static void fn_80064D1C(Class_8010DED8* item, int data)
{
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&Struct_80064D1C_Msg(0x10, item, 0));
}

static void fn_80064D78(Class_8010DED8* item, int data)
{
    lbl_803BE570 ^= 1;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&Struct_80064D1C_Msg(0x10, item, &lbl_803BE570));
    Class_8008D2AC<0x20> buf("Infinite Shurikens : ");
    buf += lbl_803BE570 ? "on" : "off";
    item->fn_8010AA38(buf.unk0);
}

static void fn_80064E5C(Class_8010DED8* item, int data)
{
    lbl_803BE574 ^= 1;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&Struct_80064D1C_Msg(0x10, item, &lbl_803BE574));
    Class_8008D2AC<0x20> buf("Infinite Arrows : ");
    buf += lbl_803BE574 ? "on" : "off";
    item->fn_8010AA38(buf.unk0);
}

static void fn_80064F40(Class_8010DED8* item, int data)
{
    lbl_803BE56C = lbl_803BE578 = lbl_803BE578 ^ 1;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&Struct_80064D1C_Msg(0x10, item, &lbl_803BE578));
    Class_8008D2AC<0x20> buf("Unattended Lotus : ");
    buf += lbl_803BE578 ? "on" : "off";
    item->fn_8010AA38(buf.unk0);
}

static void fn_80065028(Class_8010DED8* item, int data)
{
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B868(1);
}

// A level to load and where to start
struct Struct_80065054_Load {
    Class_8008D2AC<0x104> unk0;
    Class_8008D2AC<0x104> unk104;  // the level
    Class_8008D2AC<0x104> unk208;  // its start node
};

// Completes the game and rolls the credits
static void fn_80065054(Class_8010DED8* item, int data)
{
    g_pMissionTracker->fn_80096164(g_pMissionTracker->unk4CF0, 1);
    static Struct_80065054_Load load;
    load.unk0.unk0[0] = 0;
    load.unk104 = "roll_credits";
    load.unk208 = "startspot";
    lbl_803C020C->unkDC->unk10 = (int)&load;
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->unk170->fn_8010C294(root);
}

// Restarts the level
static void fn_80065154(Class_8010DED8* item, int data)
{
    static Struct_80065054_Load load;
    load.unk0.unk0[0] = 0;
    load.unk104 = lbl_803C020C->unkC;
    load.unk208 = "startspot";
    lbl_803C020C->unkDC->unk10 = (int)&load;
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->unk170->fn_8010C294(root);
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
static void fn_800652F0(Class_8010DED8* item, int data)
{
    Struct_80184180_Setting* s = (Struct_80184180_Setting*)data;
    s->fn_80184240();
    char buf[256];
    if (s->unk14) {
        sprintf(buf, "%.60s: %s", s->unk0, s->unk14[s->unk4 - s->unk8]);
    } else {
        sprintf(buf, "%.60s: %d", s->unk0, s->unk4);
    }
    item->fn_8010AA38(buf);
}

// This file's copy of the 'wave' helper (the calls go to jackmain/unk_80006514.cpp's)
void* fn_8006538C(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

static void fn_800653B8(Class_8010DED8* item, int data)
{
    g_pMissionTracker->unk70 += 100;
}

static void fn_800653CC(Class_8010DED8* item, int data)
{
    g_pMissionTracker->fn_800938B8(0x1E);
}

static void fn_800653F4(Class_8010DED8* item, int data)
{
    int n = g_pMissionTracker->unk88;
    n++;
    g_pMissionTracker->fn_80095754(n % 4);
}

static void fn_80065438(Class_8010DED8* item, int data)
{
    int n = g_pMissionTracker->unk8C;
    n++;
    g_pMissionTracker->fn_800957A0(n % 4);
}

static void fn_8006547C(Class_8010DED8* item, int data)
{
    int n = g_pMissionTracker->unk90;
    n++;
    g_pMissionTracker->fn_800957EC(n % 4);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
