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
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/unk_80065CA8.h"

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

// The mission tracker (jackmain/missiontracker.cpp)
struct Struct_803BFCB4 {
    char unk0[0x70];
    int unk70;  // relics
    char unk74[0x14];
    int unk88;  // health level
    int unk8C;  // power level
    int unk90;  // zen level
    char unk94[0x94];
    int unk128;  // cheats
    int unk12C;
    char unk130[0x4];
    int unk134;
    char unk138[0x4BB8];
    int unk4CF0;  // the current mission
};
extern Struct_803BFCB4* g_pMissionTracker;
void fn_800938B8(Struct_803BFCB4* t, int n);  // rescues
void fn_80095754(Struct_803BFCB4* t, int n);
void fn_800957A0(Struct_803BFCB4* t, int n);
void fn_800957EC(Struct_803BFCB4* t, int n);
void fn_80095DE4(Struct_803BFCB4* t);
const char* fn_80095E50(Struct_803BFCB4* t, int i);  // a mission's name
void fn_80096164(Struct_803BFCB4* t, int mission, int a);  // completes it
extern void* lbl_803BEB90;
void fn_8008B690(void* p, int a);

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

Class_80183234 lbl_803BFAF4("enable cheat buttons", 0, 0, 2, 0);
Class_80183234 lbl_803BFAF8("enable debug camera", 1, 0, 2, 0);

// Watches the pad for cheat sequences and runs the debug menu
class Class_80064364 {
public:
    Class_80064364();
    ~Class_80064364();
    void fn_80062B34(float dt, int a);  // update
    void fn_80062D00(int cheat);        // turns a cheat on
    void fn_80062E3C(float dt, int a);  // reads the pad
    void fn_80064424();  // draws the menu
    bool fn_80064460();  // the menu is open
    int fn_80064474();
    void fn_80064494(float dt, int a);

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
    Class_800634E0(Class_80064364* c, int a) : unk178(c), unk17C(a) {}

    Class_80064364* unk178;
    int unk17C;
};

// The debug menu's root page
class Class_80062640 : public Class_800634E0 {
public:
    Class_80062640(Class_80064364* c, int a);

    Class_801148FC* unk180;  // the dynamic graphs
};

// A submenu that fills itself when it is opened and empties when it is closed
class Class_8006352C : public Class_8010DED8 {
public:
    virtual int fn_v07(int open)
    {
        if (!open) {
            fn_80063594();
        } else {
            fn_v08();
        }
        return open;
    }
    virtual void fn_v08() = 0;  // fills it
    virtual void fn_80063594() { fn_8010A5D0(); }
};

static inline void fn_80062640_inline(char* buf, const char* s, unsigned long n)
{
    if (s) {
        fn_80191B14(buf, s, n);
    }
}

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
        if (unk10.size() == 0) {
            Class_8010DED8* it = new Class_8010DED8;
            it->fn_8010AA38("No PlayerLocation nodes in level");
            fn_8010A660(it);
        } else {
            fn_8010E068();
        }
    }
};

Class_800635E4::~Class_800635E4()
{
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
        it = new Class_8010DED8;
        it->fn_8010AA38("+30 rescues");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_800653CC;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("health");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_800653F4;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("power");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80065438;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("zen");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_8006547C;
        fn_8010A660(it);
    }
};

Class_80064AD4::~Class_80064AD4()
{
}

// Adds an item that sends its name to the player (a sword, an armor, ...)
static inline void fn_80063730_inline(Class_8010DED8* menu, const char* name)
{
    Class_8010DED8* it = new Class_8010DED8;
    it->fn_8010AA38(name);
    it->unk8C = (Func_8010DED8)fn_80064D1C;
    it->unk90 = 0;
    menu->fn_8010A660(it);
}

// Game cheats
class Class_80063730 : public Class_8006352C {
public:
    virtual ~Class_80063730();
    virtual void fn_v08()
    {
        char buf[32];
        Class_8010DED8* it = new Class_8010DED8;
        fn_80191BC0(buf, "God Mode : ", 0x20);
        fn_80062640_inline(buf, lbl_803BE56C ? "on" : "off", 0x20);
        it->fn_8010AA38(buf);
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
        fn_80191BC0(buf, "Infinite Shurikens : ", 0x20);
        fn_80062640_inline(buf, lbl_803BE570 ? "on" : "off", 0x20);
        it->fn_8010AA38(buf);
        it->unk8C = (Func_8010DED8)fn_80064D78;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        it->fn_8010AA38("Infinite Arrows");
        fn_80191BC0(buf, "Infinite Arrows : ", 0x20);
        fn_80062640_inline(buf, lbl_803BE574 ? "on" : "off", 0x20);
        it->fn_8010AA38(buf);
        it->unk8C = (Func_8010DED8)fn_80064E5C;
        it->unk90 = 0;
        fn_8010A660(it);
        it = new Class_8010DED8;
        fn_80191BC0(buf, "Unattended Lotus : ", 0x20);
        fn_80062640_inline(buf, lbl_803BE578 ? "on" : "off", 0x20);
        it->fn_8010AA38(buf);
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80064F40;
        fn_8010A660(it);
        fn_80063730_inline(this, "Sword : Default");
        fn_80063730_inline(this, "Sword : Fire");
        fn_80063730_inline(this, "Sword : Crystal");
        fn_80063730_inline(this, "Sword : Ice");
        fn_80063730_inline(this, "Sword : Electric");
        fn_80063730_inline(this, "Armor : Default");
        fn_80063730_inline(this, "Armor : Bamboo");
        fn_80063730_inline(this, "Armor : Rock");
        fn_80063730_inline(this, "Armor : Leather");
        fn_80063730_inline(this, "Armor : Urban");
        fn_80063730_inline(this, "Body : Default");
        fn_80063730_inline(this, "Body : Shirtless");
        fn_80063730_inline(this, "Unlock Scroll Combos");
        it = new Class_8010DED8;
        it->fn_8010AA38("Free Key");
        it->unk90 = 0;
        it->unk8C = (Func_8010DED8)fn_80065028;
        fn_8010A660(it);
        Class_80064AD4* r = new Class_80064AD4;
        r->unk8C = fn_8010E3FC;
        r->unk90 = 0;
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
        unk8C = fn_8010E3FC;
        unk90 = 0;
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
        void* s = fn_8000E4A4(item->unk20, 0);
        if (s) {
            fn_801451FC((const Struct_801500D4_Data*)s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    Class_80063EEC()
    {
        unk8C = fn_8010E3FC;
        unk90 = 0;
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
        it = new Class_8010DED8;
        Vec p = ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A2F0();
        char buf[84];
        buf[0] = 0;
        fn_8006523C(buf, "[%.2f %2f %2f]", p.unk0, p.unk4, p.unk8);
        it->fn_8010AA38(buf);
        fn_8010A660(it);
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
        fn_80095DE4(g_pMissionTracker);
        int i = -1;
        do {
            Class_8010DED8* it = new Class_8010DED8;
            int n = i + 1;
            it->fn_8010AA38(fn_80095E50(g_pMissionTracker, i));
            fn_8010A660(it);
            i = n;
        } while (i < 0x4B);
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
            if (!s->unk14) {
                sprintf(buf, "%.60s: %d", s->unk0, s->unk4);
            } else {
                sprintf(buf, "%.60s: %s", s->unk0, s->unk14[s->unk4 - s->unk8]);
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
    // NON-MATCHING: first draft
    unk180 = 0;
    fn_8010E548(fn_8006CA04());
    unk164 = 0;
    unk160 = (Func_8010DED8)fn_800642B0;
    fn_8010A660(new Class_80107980);
    Class_8010DED8* it = new Class_800635E4;
    it->unk8C = fn_8010E3FC;
    it->unk90 = 0;
    it->fn_8010AA38("Teleport player...");
    fn_8010A660(it);
    it = new Class_80063730;
    it->unk8C = fn_8010E3FC;
    it->unk90 = 0;
    it->fn_8010AA38("Game Cheats...");
    fn_8010A660(it);
    fn_8010A660(new Class_80063DFC);
    fn_8010A660(new Class_800EE768);
    fn_8010A660(new Class_80063EEC);
    it = new Class_800641C0;
    it->unk8C = fn_8010E3FC;
    it->unk90 = 0;
    it->fn_8010AA38("Debug options...");
    fn_8010A660(it);
    char name[100];
    Class_8011127C* g = lbl_803C020C->levelGraph;
    fn_80191BC0(name, "Level NodeGraph debug...", 100);
    fn_8010A660(new Class_801147F4(g, name));
    unk180 = new Class_801148FC;
    fn_8010A660(unk180);
    it = new Class_8010DED8;
    it->fn_8010AA38("Memory allocation report");
    it->unk90 = 0;
    it->unk8C = (Func_8010DED8)fn_80064360;
    fn_8010A660(it);
    it = new Class_80064008;
    it->unk8C = fn_8010E3FC;
    it->unk90 = 0;
    it->fn_8010AA38("Where Am I? ...");
    fn_8010A660(it);
    it = new Class_80064118;
    it->unk8C = fn_8010E3FC;
    it->unk90 = 0;
    it->fn_8010AA38("Mission Numbers ...");
    fn_8010A660(it);
}

// Whether the pad matches a step's mask
int fn_80062984(Class_80064364* c, Class_80199134* pad, unsigned long mask)
{
    // NON-MATCHING: first draft
    const float* b = pad->unk18;
    for (unsigned long bit = 1; bit <= 0x800; bit <<= 1) {
        float v = *b++;
        if (v <= 0.0f) {
            if (mask & bit) {
                return 0;
            }
        } else if (!(mask & bit)) {
            return 0;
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

void Class_80064364::fn_80062B34(float dt, int a)
{
    // NON-MATCHING: first draft
    switch (unk10) {
    case 0:
        fn_80062E3C(dt, a);
        break;
    case 1: {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        int pressed;
        if (pad->unk18[7] > 0.0f && !pad->unk64[7]) {
            pad->unk64[7] = 1;
            pressed = 1;
        } else {
            pressed = 0;
        }
        if (pressed) {
            fn_800705E4(unk18);
            unk10 = 0;
            unk18 = 0;
        }
        break;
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
    default:
        return;
    }
    fn_80064494(dt, a);
}

void Class_80064364::fn_80062D00(int cheat)
{
    // NON-MATCHING: first draft
    switch (cheat) {
    case 0:
        if (g_pMissionTracker) {
            fn_80095754(g_pMissionTracker, 3);
        }
        if (lbl_803C020C && lbl_803C020C->playerCritter) {
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B668();
        }
        break;
    case 1:
        if (g_pMissionTracker) {
            fn_800957EC(g_pMissionTracker, 3);
        }
        if (lbl_803C020C && lbl_803C020C->playerCritter) {
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B784();
        }
        break;
    case 2:
        if (g_pMissionTracker) {
            g_pMissionTracker->unk128 = 1;
        }
        if (lbl_803BEB90) {
            fn_8008B690(lbl_803BEB90, 1);
        }
        break;
    case 3:
        if (g_pMissionTracker) {
            g_pMissionTracker->unk12C = 1;
        }
        if (lbl_803BEB90) {
            fn_8008B690(lbl_803BEB90, 2);
        }
        break;
    case 4:
        if (g_pMissionTracker) {
            g_pMissionTracker->unk134 = 1;
        }
        if (lbl_803BEB90) {
            fn_8008B690(lbl_803BEB90, 4);
        }
        break;
    }
}

void Class_80064364::fn_80062E3C(float dt, int a)
{
    // NON-MATCHING: first draft
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    bool late = lbl_803BE584 < unk8 + dt;
    unk8 = unk8 + dt;
    if (late) {
        unk0 = 0;
        unk8 = 0.0f;
    }
    if (unk0 == 0) {
        for (int i = 0; i < 5; i++) {
            if (fn_80062984(this, pad, lbl_8024BB60[i][unk0])) {
                unk4 = i;
                unk0++;
                return;
            }
        }
    } else if (lbl_8024BB60[unk4][unk0] == 0) {
        fn_80062D00(unk4);
        unk0 = 0;
        unk8 = 0.0f;
    } else if (fn_80062984(this, pad, lbl_8024BB60[unk4][unk0])) {
        unk8 = 0.0f;
        unk0++;
    }
}

// Closing the root page closes the menu
static void fn_800642B0(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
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
    if (unk10 < 3 && 0 < unk10) {
        return 1;
    }
    return 0;
}

void Class_80064364::fn_80064494(float dt, int a)
{
}

// Teleports the player to the item's node
static void fn_80064A30(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    Class_80062640* root = (Class_80062640*)item->fn_8010E484();
    if (data == (int)lbl_803C020C->levelGraph) {
        lbl_803C020C->fn_80143240(item->unk20);
        root->unk178->unk10 = root->unk178->unk18 != 0;
        lbl_803C020C->cameraStack->fn_800F63D8();
    }
}

static void fn_80064C2C(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    lbl_803BE56C ^= 1;
    char buf[32];
    fn_80191BC0(buf, "God Mode : ", 0x20);
    fn_80062640_inline(buf, lbl_803BE56C ? "on" : "off", 0x20);
    item->fn_8010AA38(buf);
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
    int unk0;
    int unk4;
    Class_8010DED8* unk8;
    int* unkC;
};

static void fn_80064D1C(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    Struct_80064D1C_Msg m;
    m.unk0 = 0x10;
    m.unkC = 0;
    m.unk4 = 0;
    m.unk8 = item;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
}

static void fn_80064D78(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    lbl_803BE570 ^= 1;
    Struct_80064D1C_Msg m;
    m.unk0 = 0x10;
    m.unk4 = 0;
    m.unkC = &lbl_803BE570;
    m.unk8 = item;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
    char buf[32];
    fn_80191BC0(buf, "Infinite Shurikens : ", 0x20);
    fn_80062640_inline(buf, lbl_803BE570 ? "on" : "off", 0x20);
    item->fn_8010AA38(buf);
}

static void fn_80064E5C(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    lbl_803BE574 ^= 1;
    Struct_80064D1C_Msg m;
    m.unk0 = 0x10;
    m.unk4 = 0;
    m.unkC = &lbl_803BE574;
    m.unk8 = item;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
    char buf[32];
    fn_80191BC0(buf, "Infinite Arrows : ", 0x20);
    fn_80062640_inline(buf, lbl_803BE574 ? "on" : "off", 0x20);
    item->fn_8010AA38(buf);
}

static void fn_80064F40(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    lbl_803BE578 = lbl_803BE56C = lbl_803BE578 ^ 1;
    Struct_80064D1C_Msg m;
    m.unk0 = 0x10;
    m.unk4 = 0;
    m.unkC = &lbl_803BE578;
    m.unk8 = item;
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
    char buf[32];
    fn_80191BC0(buf, "Unattended Lotus : ", 0x20);
    fn_80062640_inline(buf, lbl_803BE578 ? "on" : "off", 0x20);
    item->fn_8010AA38(buf);
}

static void fn_80065028(Class_8010DED8* item, int data)
{
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B868(1);
}

// A level to load and where to start
struct Struct_80065054_Load {
    Struct_80065054_Load()
    {
        unk208[0] = 0;
        unk0[0] = 0;
        unk104[0] = 0;
    }

    char unk0[0x104];
    char unk104[0x104];  // the level
    char unk208[0x104];  // its start node
};

// Completes the game and rolls the credits
static void fn_80065054(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    fn_80096164(g_pMissionTracker, g_pMissionTracker->unk4CF0, 1);
    static Struct_80065054_Load load;
    load.unk0[0] = 0;
    fn_80191BC0(load.unk104, "roll_credits", 0x104);
    fn_80191BC0(load.unk208, "startspot", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&load;
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->unk170->fn_8010C294(root);
}

// Restarts the level
static void fn_80065154(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    static Struct_80065054_Load load;
    load.unk0[0] = 0;
    if (!lbl_803C020C->unkC) {
        load.unk104[0] = 0;
    } else {
        fn_80191BC0(load.unk104, lbl_803C020C->unkC, 0x104);
    }
    fn_80191BC0(load.unk208, "startspot", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&load;
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->unk170->fn_8010C294(root);
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    // NON-MATCHING: first draft
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

// Steps a setting
static void fn_800652F0(Class_8010DED8* item, int data)
{
    // NON-MATCHING: first draft
    Struct_80184180_Setting* s = (Struct_80184180_Setting*)data;
    s->fn_80184240();
    char buf[256];
    if (!s->unk14) {
        sprintf(buf, "%.60s: %d", s->unk0, s->unk4);
    } else {
        sprintf(buf, "%.60s: %s", s->unk0, s->unk14[s->unk4 - s->unk8]);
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
    fn_800938B8(g_pMissionTracker, 0x1E);
}

static void fn_800653F4(Class_8010DED8* item, int data)
{
    fn_80095754(g_pMissionTracker, (g_pMissionTracker->unk88 + 1) % 4);
}

static void fn_80065438(Class_8010DED8* item, int data)
{
    fn_800957A0(g_pMissionTracker, (g_pMissionTracker->unk8C + 1) % 4);
}

static void fn_8006547C(Class_8010DED8* item, int data)
{
    fn_800957EC(g_pMissionTracker, (g_pMissionTracker->unk90 + 1) % 4);
}

#include "elem/unk_static48.h"
