#line 2 "c:/ad/jack/src/jackmain/game.cpp"
// The game: it makes the simulation and its schedulers, loads and unloads levels (with the
// resource files they need and the values that persist between them), runs and draws a frame,
// and handles the requests to go to another level, a movie or the front end. The persistant*
// names come from asserts; all other names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <vector>
#include <set>
#include <hash_map>
#include <algorithm>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/vallocator.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/mud/shared.h"
#include "elem/mud/resourcemanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_80116DBC.h"
#include "elem/mud/gameshader.h"
#include "elem/mud/unk_80133D28.h"
#include "elem/twig/restype.h"
#include "elem/unk_80183234.h"
#include "elem/unk_801435C8.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_8008D2AC.h"
#include "game/unk_800E7480.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/game.h"
#include "jackmain/dynmusic.h"
#include "jackmain/options.h"
#include "jackmain/pausemenu.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegame.h"
#include "jackmain/spawnManager.h"
#include "jackmain/unk_800D46E4.h"
#include "jackmain/unk_800034C0.h"
#include "jackmain/unk_800DFF98.h"
#include "elem/unk_8014B978.h"
#include "jackmain/ui.h"
#include "game/unk_800EB5EC.h"
#include "elem/unk_basicstring.h"

// The scheduler priorities' names. The original has them unreferenced in .rodata right after the
// bone names, before the first function's constants: string literals of an unused inline are
// emitted where it is parsed (a switch would also leave a jump table, which the original doesn't
// have). What really used them is unknown (a compiled-out debug print per priority, like
// fn_8007B468's colour?); this inline stands in for it.
inline const char* fn_8007B468_name(int priority)
{
    if (priority == 0) {
        return "SCHED_FREE";
    }
    if (priority == 1) {
        return "SCHED_INPUT";
    }
    if (priority == 2) {
        return "SCHED_LUA";
    }
    if (priority == 3) {
        return "SCHED_MAIN_NODEGRAPH";
    }
    if (priority == 4) {
        return "SCHED_BEFORE_CRITTER";
    }
    if (priority == 5) {
        return "SCHED_CRITTER";
    }
    if (priority == 6) {
        return "SCHED_CRITTER_AI (physics)";
    }
    if (priority == 7) {
        return "SCHED_CRITTER_FXMARKERS (syncSkeleton)";
    }
    if (priority == 8) {
        return "SCHED_FX";
    }
    if (priority == 9) {
        return "SCHED_PARTICLES";
    }
    return "SCHED_PURGE";
}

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

class Class_8007B584;
struct lua_State;
extern "C" {
void lua_pushstring(lua_State* L, const char* s);
void lua_gettable(lua_State* L, int index);
void lua_rawget(lua_State* L, int index);
void lua_pushnil(lua_State* L);
int lua_next(lua_State* L, int index);
const char* lua_tostring(lua_State* L, int index);
float lua_tonumber(lua_State* L, int index);  // lua_Number is float (src/lua/luauser.h)
void lua_settop(lua_State* L, int index);
int OSGetResetButtonState();
void VISetBlack(int black);
void VIFlush();
void VIWaitForRetrace();
void OSResetSystem(int reset, unsigned long resetCode, int forceMenu);
void OSReport(const char* fmt, ...);
}
extern lua_State* lbl_803C00A4;  // the Lua state

class Class_80133C4C;
class Class_8017DEF8;
struct Struct_80133F68;
struct Struct_8010EB24;
class Class_80111804;
struct Struct_8011127C_Def;
class Class_80039DD0;

// The renderer (elem/mud/Renderer.cpp)
class Class_80133C4C {
public:
    Class_80133C4C();
    void initializeRenderer(const Struct_80133F68* level, void* a);  // sets it up
    void fn_80134530();  // draws the frame
    void fn_80134678(void* a);  // gathers what is visible
    void fn_80135F48();  // shuts it down
    void fn_80135FF8();
    // User-declared: the game's destructor inlines it, and an implicit one is compiled with the
    // ordinary size limit (cp/decl.c finish_function), which its four vectors exceed. Renderer.cpp
    // emits no copy of it, which Renderer.h's #pragma interface doesn't explain yet.
    ~Class_80133C4C() {}

    char unk0[0x74];
    Vec_80133D28 unk74;
    Vec_80133D28 unk84;
    Vec_80133D28 unk94;
    Vec_80133D28 unkA4;
};

// The fader (elem/mud/unk_800FE754.cpp)
class Class_800FE7E4 {
public:
    virtual void fn_v00(float t, const Vec4& color);  // fades to a color
    virtual void fn_v01();
    virtual const Vec4* fn_v02();  // the color now
    virtual void fn_v03();
    virtual void fn_v04();
    virtual ~Class_800FE7E4();
};
Class_800FE7E4* fn_800FE754(Class_80192DE8* mgr);

// The objects that are deleted at the end of the frame (elem/unk_8014AA04.cpp)
class Class_8014AA04 {
public:
    void fn_8014AA04(Class_80149CAC* o);  // removes one
    void fn_8014B7DC(Class_80149CAC* o);  // adds one
    void fn_8014B83C();                   // deletes them all

    std::set<Class_80149CAC*> unk0;
};

// The sim's object list (elem/unk_8014A46C.cpp)
class Class_8014A46C {
public:
    Class_8014A46C();
    ~Class_8014A46C() {}
    char unk0[0x68];
};
void fn_8014A99C(Class_8014A46C* l);  // updates it
unsigned long fn_8014928C(Class_8017D3F8* tree, const Class_80039DD0& box, Class_8017D3F8_Vec& out);  // what is in the box (elem/unk_8014928C.cpp)




// The debug menu and cheats (jackmain/unk_80062640.cpp)
class Class_80064364 {
public:
    Class_80064364();
    ~Class_80064364();
    void fn_80062B34(int game, float dt);  // update
    void fn_80064424();  // draws the menu
    char unk0[0x1C];
};

// The memory card menu (jackmain/cardmenu.cpp)
class Class_8006232C {
public:
    Class_8006232C();
    void fn_800617D4(int changed);
    int fn_80061BE8();
    void fn_80062428();
    void fn_80062468();
    char unk0[0x172C];
};
extern int lbl_803BFAC0;  // what was chosen




extern int lbl_803BE6E4;  // the slot chosen

Class_80066F58_Spawner* fn_800CD3C0();  // the sleeping characters (jackmain/unk_800CC354.cpp)
void fn_800CD3FC(Class_80066F58_Spawner* s);
void fn_800D3F48();
void fn_800E9D84();
void fn_800D13C8();
void fn_8009DD9C();
void fn_800A0234();
void fn_8009627C();
void fn_800BF078(Class_800683D4* player);
Class_8006BB78* fn_800BEA0C();  // the player's controller
void* fn_800A495C();
void fn_800CB450(const char* msg);  // shows a message
void fn_80072294();  // reloads the front end's textures
void fn_80078C04();  // back to the front end's main page
int fn_80078834();   // moves through the front end
void fn_8007AF7C();  // draws the front end
void fn_8013F118(const char* name, int a);  // a permanent file
void fn_8010A528(void* collision);
void fn_80143204_inline();

int fn_801976B0();  // the disc state
void fn_80169414();
void fn_801691D8(const Vec4& color, int a);
void fn_8014B978();
int fn_8016569C(int a);  // ends the frame
void fn_80169340(int x, int y, int w, int h);  // the viewport
void fn_801691D4(const Vec4& color, int a);
int fn_801692B4();
float* fn_801692BC();  // the screen size
void fn_801697F4(float l, float r, float b, float t, float n, float f);  // the projection
void fn_80169DC8(const Quat& q, const Vec& p);  // the view
// The view frustum's planes (elem/unk_801697F4.cpp)
struct Struct_803886CC {
    Vec4 unk0[16];
    int unk100;
};
const Struct_803886CC* fn_8016ACEC();

// A contact and the hit that holds it (as in elem/unk_8014928C.cpp)
struct Struct_80149A1C {
    Struct_80149A1C(unsigned long flags) : unk0(flags), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

    unsigned long unk0;  // flags
    Vec unk4;  // push
    int unk10;
};

struct Struct_80149A1C_Hit {
    Struct_80149A1C_Hit() : unk20(0x8000) {}

    char unk0[0x20];
    Struct_80149A1C unk20;
};

// What an object under the camera says about itself (Class_80149CAC::fn_8014A3D4)
struct Struct_8014A3D4 {
    int unk0;
    float unk4;
    float unk8;
    Vec4 unkC;  // colour
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
    unsigned char unk2C;
    unsigned char unk2D;
};
void fn_80169674();
void fn_80169670(const char* name);  // saves a screenshot
void fn_8015D568();
void fn_800FD5E0();
void fn_8015D060();
void fn_800FD8BC();
void fn_8015DA50(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a textured rectangle
void fn_8015E3B8();  // draws the batch
void fn_80190DFC(float* x, float* y);
void fn_80190D44(int a, int b);
void fn_80190D7C(float* a, float* b);
float fn_8019412C(float lo, float hi);
int fn_801941C0(unsigned long n);  // a random number below n
void fn_80152498(const Vec& pos, const Quat& rot, const Vec& vel);  // where sounds are heard from
void fn_8018FD38(const Vec& pos);
void fn_80131D28(float dt);
void fn_801465C0(float t);  // fades the music out
extern Vec4 lbl_80389164;  // black
extern Vec4 lbl_80389154;
extern float lbl_803BE95C;  // the far plane
extern int lbl_803BE96C;
extern int lbl_803BF3B4;
extern int lbl_803BED14;
extern int lbl_803BFF44;  // the player's pad
extern int lbl_803BFA40;
extern int lbl_803BFA44;  // frames
inline void fn_8004E8B8(char* buf, const char* fmt, ...);
inline void fn_8006211C(char* buf, const char* fmt, ...);

// Where the player starts when there's no start spot
struct Struct_802CF954 {
    Struct_802CF954() : unk1C(-1) {}
    Vec unk0;
    Quat unkC;
    short unk1C;
};

// A request to go somewhere (the sim's unkDC->unk10)
struct Struct_802CF974 {
    Class_8008D2AC<0x104> unk0;  // a movie or what to do
    Class_8008D2AC<0x104> unk104;  // the level
    Class_8008D2AC<0x104> unk208;  // the start spot
};

// A string hash map key's equality
struct Struct_802D0698_Eq {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) == 0; }
};

// What the rest of the game asks the game for
class Class_8007B584_Base {
public:
    virtual Class_800683D4* fn_8008481C() = 0;  // the player
};

class Class_8007B584 : public Class_8007B584_Base, public Class_80191558 {
public:
    Class_8007B584();
    virtual ~Class_8007B584();
    virtual void fn_801916B8();  // fn_8008015C
    virtual Class_800683D4* fn_8008481C();
    void fn_8007C308(const char* level, const char* spot);  // goes to a level
    void fn_8007D730(const char* level, const char* spot, int asCutScene);  // loads a level
    void fn_8007ECA4(int save);  // unloads the level
    int fn_8007F538(float dt);  // draws a frame
    int fn_80080304();  // runs a frame
    int fn_80084824(const char* level, int toShell);  // plays a cut scene
    int fn_80084B74(const char* s);  // whether a name is set
    void fn_80084BB8(const char* level);

    Class_800683D4* unk1C;  // the player
    Class_80149CAC* unk20;
    Class_80064364* unk24;  // the debug menu
    int unk28;  // the controller is pulled out
    float unk2C;  // frames to wait
    char unk30[0x104];
    int unk134;  // a cut scene
    char unk138[0x104];  // what to do after it
    char unk23C[0x104];
    int unk340;  // a mission tally
    const char* unk344;  // where to go after it
    const char* unk348;
    int unk34C;  // the front end
    int unk350;
    int unk354;
    int unk358;
    int unk35C;  // paused
    int unk360;  // in the pause menu
    float unk364;
    Class_80110DEC* unk368;  // the day and night timer
    int unk36C;  // health
    int unk370;  // honor
    int unk374;  // frames in the front end
};

float lbl_803BE730 = 0.0f;
int lbl_803BE734 = 0;  // the frame the disc cover was opened
float lbl_803BE738 = 1.0f;
float lbl_803BE73C = 1.0f;
Class_80192DE8* lbl_803BE740 = 0;  // the main scheduler
Class_80192DE8* lbl_803BE744 = 0;
Class_80192DE8* lbl_803BE748 = 0;
Class_8007B584* lbl_803BE74C = 0;  // the game
int lbl_803BE750 = 0;  // the reset button was down
int lbl_803BE754 = 0;  // the screenshot number
int lbl_803BE758 = 1;
int lbl_803BE75C = 0;
int lbl_803BE760 = 0;
int lbl_803BE764 = 0;
int lbl_803BE768 = 0;
int lbl_803BE76C = 0;

Class_80183234 lbl_803BFC88("render/fade out", 1, 0, 2, 0);
Class_80183234 lbl_803BFC8C("movie mode", 0, 0, 2, 0);
Class_80183234 lbl_803BFC90("play music", 1, 0, 2, 0);
Class_80183234 lbl_803BFC94("game Difficulty", 0, 0, 3, 0);
Class_80183234 lbl_803BFC98("cycle levels", 0, 0, 2, 0);
Class_801053E8 lbl_803BFC9C("day night timer", 0.0f);
Class_801053E8 lbl_803BFCA0("current day", 0.0f);
Class_801053E8 lbl_803BFCA4("letterbox", 0.0f);
Class_801053E8 lbl_803BFCA8("anamorphic", 0.0f);
Class_801053E8 lbl_803BFCAC("NTSC", 0.0f);
Class_8006EAC4 lbl_802D05A4;  // the music
// Not in the original as such: something before the end of the file needed these maps' destructor,
// which instantiates hashtable::~hashtable then and defers clear() (a non-inline template) to the
// end, so the destructor calls clear() and is small enough to be inlined in the static destruction.
// Instantiated only at the end of the file, clear() gets inlined into it, and the implicit
// hash_map destructor goes over the size limit of synthesized functions. Which use it was is
// unknown; an unused inline that destroys them does the same (not a constructor: that changes the
// static initialization).
inline void fn_80083F48_inline(std::hash_map<const char*, float, std::hash<const char*>, Struct_802D0698_Eq>* a,
                               std::hash_map<const char*, unsigned char, std::hash<const char*>, Struct_802D0698_Eq>* b,
                               std::hash_map<const char*, bool, std::hash<const char*>, Struct_802D0698_Eq>* c)
{
    delete a;
    delete b;
    delete c;
}

std::hash_map<const char*, float, std::hash<const char*>, Struct_802D0698_Eq> persistantFloatValues;  // the default constructor (100 buckets); (100) swaps two registers
std::hash_map<const char*, unsigned char, std::hash<const char*>, Struct_802D0698_Eq> persistantByteValues(100);
std::hash_map<const char*, bool, std::hash<const char*>, Struct_802D0698_Eq> persistantBoolValues(100);
Set_8035C6C0 lbl_802D06EC;
Class_80183234 lbl_803BFCB0("time just flies", 0, 0, 2, 0);
Class_80093A94* g_pMissionTracker;  // the missions
int lbl_803BFCB8;
int lbl_803BFCBC;
int lbl_803BFCC0;  // a movie level
int lbl_803BFCC4;  // saved
Class_800996E4* lbl_803BFCC8;  // the pause menu
Class_8006232C* lbl_803BFCCC;  // the memory card menu
Struct_802D06FC lbl_802D06FC;  // what main() set up

void fn_80081D70();
int fn_80084E54();
void fn_8008165C();
Class_80192DE8* fn_80084FB4();
Class_80192DE8* fn_80084FBC();
Class_80192DE8* fn_80084FC4();
void fn_80084BFC();
int fn_80084C94(Class_8011127C* g);
void* fn_80085150(const char* name, Class_8013EA5C* a);  // a 'levl' resource

// The files that are always loaded
Set_8035C6C0& fn_8007B3E8()
{
    static Set_8035C6C0 files;
    return files;
}

static void fn_8007B468(int priority)  // before each priority's tasks
{
    // The colour is built and never used (a compiled-out debug draw). Case 9 keeps its compare
    // with no branch: its body was only removed late (by flow, after the jump passes); the dead
    // store stands in for whatever it was.
    switch (priority) {
    case 2: {
        Vec4 c(0.5f, 1.0f, 0.0f, 1.0f);
        break;
    }
    case 6:
        break;
    case 9:
        priority = 0;
        break;
    }
}

void fn_8007B4C0()  // resets the console when the reset button goes up
{
    if (lbl_803BF3B4 || fn_801976B0() == 5) {
        return;
    }
    int down = OSGetResetButtonState() != 0;
    if (lbl_803BE750 && !down && !lbl_803BED14) {
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        lbl_803BE750 = down;
        fn_80192DE8();
        OSResetSystem(1, 0, 0);
    } else {
        lbl_803BE750 = (lbl_803BE750 != 0) | (down != 0);
    }
}

// Runs a task again next frame
static inline void fn_8007B584_inline(Class_80191558* t)
{
    Class_80192DE8* mgr = t->unk8;
    t->unkC = mgr->unk0 + 1;
    t->fn_80191558_inline4((t->unkC & 63) + mgr->unk31C);
}

// Whether a button went down this frame
static inline int fn_80078834_inline(Class_80199134* pad, int i)
{
    int down = pad->unk18[i] > 0.0f;
    if (down && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

// A rotation by an angle (in radians) about an axis
static inline Quat fn_8007F538_inline(const Vec& axis, float a)
{
    Quat r;
    float l = axis.unk0 * axis.unk0 + axis.unk4 * axis.unk4 + axis.unk8 * axis.unk8;
    if (fn_80194800_inline5(l * a) < 1.1754944e-38f) {
        r.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float h = a * 0.5f;
        float s = sinf(h);
        s *= fn_80194800_inline(l);
        r.fn_8018DD74_inline4(axis * s, cosf(h));
    }
    return r;
}

// Copies a string into a buffer of n bytes, or empties the buffer
static inline void fn_8007F538_inline2(char* dst, const char* src, unsigned long n)
{
    if (src) {
        fn_80191BC0(dst, src, n);
    } else {
        dst[0] = 0;
    }
}

void fn_8007BDA0();

Class_8007B584::Class_8007B584() : Class_80191558(0, 0xB)
{
    unk20 = 0;
    unk28 = 0;
    unk30[0] = 0;
    unk138[0] = 0;
    unk23C[0] = 0;
    unk340 = 0;
    unk34C = 0;
    unk350 = 0;
    unk354 = 1;
    unk358 = 0;
    unk35C = 0;
    unk360 = 0;
    unk368 = 0;
    unk36C = 1;
    unk370 = 1;
    unk2C = 1.0f;
    unk364 = 1.0f;
    Class_80142760* sim = new Class_80142760;
    lbl_803C020C = sim;
    sim->thingsToDelete = new Class_8014AA04;
    static Class_80194534 alloc(0x80000);
    sim->unkBC = (void**)&alloc;
    lbl_803BE740 = new Class_80192DE8(1);
    lbl_803BE744 = new Class_80192DE8(1);
    lbl_803BE748 = new Class_80192DE8(1);
    sim->scheduler = lbl_803BE740;
    lbl_803BE740->unk10 = fn_8007B468;
    fn_80191644(sim->scheduler);
    sim->things = new Class_8014A46C;
    sim->unkFC = 0;
    sim->unk100 = 0;
    unk1C = 0;
    unk134 = 0;
    lbl_803BFCC0 = 0;
    lbl_803BFCBC = 0;
    sim->renderer = (Struct_80142760_Renderer*)new Class_80133C4C;
    fn_800D61F4();
    sim->cameraStack = new Class_800F67EC;
    unk24 = new Class_80064364;
    lbl_803BEE8C = new Class_800E0E98;
    sim->fader = fn_800FE754(sim->scheduler);
    fn_8009627C();
    fn_80084BFC();
    lbl_803BFCC8 = new Class_800996E4;
    lbl_803BFCCC = new Class_8006232C;
    lbl_803BEDE0 = new Class_800CD5D4;
    fn_8007B584_inline(this);
    fn_8007BDA0();
}

Class_8007B584::~Class_8007B584()
{
    // NON-MATCHING: 40 of 242 instructions differ (ours has 3 more), starting before the call to
    // _M_erase.
    if (lbl_803BEE8C) {
        delete lbl_803BEE8C;
    }
    if (unk24) {
        delete unk24;
    }
    if (unk20) {
        delete unk20;
    }
    unk20 = 0;
    delete (Class_8014AA04*)lbl_803C020C->thingsToDelete;
    lbl_803C020C->thingsToDelete = 0;
    if (lbl_803C020C->cameraStack) {
        delete lbl_803C020C->cameraStack;
    }
    lbl_803C020C->cameraStack = 0;
    Class_80133C4C* r = (Class_80133C4C*)lbl_803C020C->renderer;
    if (r) {
        r->fn_80135F48();
        delete r;
    }
    lbl_803C020C->renderer = 0;
    if (lbl_803C020C->fader) {
        delete lbl_803C020C->fader;
    }
    lbl_803C020C->fader = 0;
    if (lbl_803BE740) {
        delete lbl_803BE740;
    }
    lbl_803BE740 = 0;
    if (lbl_803BE744) {
        delete lbl_803BE744;
    }
    lbl_803BE744 = 0;
    if (lbl_803BEDE0) {
        delete lbl_803BEDE0;
    }
    if (lbl_803BE748) {
        delete lbl_803BE748;
    }
    lbl_803BE748 = 0;
    fn_80191644(0);
    lbl_803C020C->scheduler = 0;
    delete (Class_8014A46C*)lbl_803C020C->things;
    lbl_803C020C->things = 0;
    if (lbl_803C020C) {
        delete lbl_803C020C;
    }
}

void fn_8007BDA0()  // reads the shared node values that persist
{
    lua_State* L = lbl_803C00A4;
    lua_pushstring(L, "sharednodes");
    lua_gettable(L, -10001);
    lua_pushstring(L, "bytes");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        unsigned char v = (unsigned char)(int)lua_tonumber(L, -1);
        persistantByteValues[name] = v;
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
    lua_pushstring(L, "sharednodes");
    lua_gettable(L, -10001);
    lua_pushstring(L, "floats");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        float v = lua_tonumber(L, -1);
        persistantFloatValues[name] = v;
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
    lua_pushstring(L, "sharednodes");
    lua_gettable(L, -10001);
    lua_pushstring(L, "bools");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        bool v = 0.0f < lua_tonumber(L, -1);
        persistantBoolValues[name] = v;
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
#line 802
    ELEM_ASSERT(persistantBoolValues.size()<30);
    ELEM_ASSERT(persistantFloatValues.size()<3);
    ELEM_ASSERT(persistantByteValues.size()<5);
}

void Class_8007B584::fn_8007C308(const char* level, const char* spot)
{
    Class_8008D2AC<0x104> name;  // unused
    Class_80142760* sim = lbl_803C020C;
    if (fn_80084B74(level)) {
        fn_8007D730(level, spot, 0);
    } else if (fn_80084B74(0)) {
        fn_8007D730(0, 0, 0);
    } else if (fn_80084B74("levels/frontend_level")) {
        fn_8007D730("levels/frontend_level", 0, 0);
    } else if (fn_80084B74("levels/village/village_1")) {
        fn_8007D730("levels/village/village_1", 0, 0);
    } else if (fn_80084B74("levels/test/mavor")) {
        fn_8007D730("levels/test/mavor", 0, 0);
    } else {
        fn_801969F4("can't find a level to go to.");
    }
    for (int i = 0; i < sim->levelGraph->fn_80111360(); i++) {
        Class_80110DEC* n = (Class_80110DEC*)sim->levelGraph->fn_80111374(i)->fn_80110A2C();
        if (n) {
            int same = strcmp((const char*)n + 0x26, sim->unk5C) == 0;
            n->fn_80111008(5, same ? 1.0f : 0.0f);
            if (same) {
                n->fn_80111008(6, 1.0f);
            }
        }
    }
}

Class_800683D4* Class_8007B584::fn_8008481C()
{
    return unk1C;
}

int Class_8007B584::fn_80084824(const char* level, int toShell)
{
    if (fn_80084B74(level)) {
        if (toShell) {
            fn_8007F538_inline2(unk138, "return-to-shell", 0x104);
        } else {
            fn_8007F538_inline2(unk138, "", 0x104);
        }
        fn_8007D730(level, 0, 1);
        return 1;
    }
    return 0;
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

int fn_80084A10(int unused);

int fn_80084978(int a)  // the memory card changed: asks what to do
{
    lbl_803BFCCC->fn_800617D4(1);
    int r = fn_80084A10(a);
    lbl_803BFCCC->fn_80062428();
    return r;
}

int fn_800849C4(int a)  // no memory card: asks what to do
{
    lbl_803BFCCC->fn_800617D4(0);
    int r = fn_80084A10(a);
    lbl_803BFCCC->fn_80062428();
    return r;
}

int fn_80084A10(int unused)  // runs the memory card menu until something is chosen
{
    while (!lbl_803BFAC0) {
        fn_80169414();
        fn_801691D8(lbl_80389164, 3);
        fn_8014B978();
        fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
        lbl_803BFCCC->fn_80061BE8();
        lbl_803BFCCC->fn_80062468();
        fn_8015E3B8();
        fn_8016569C(1);
        Class_80192DE8* m = fn_80192DE8();
        m->fn_80191084(m->unk0 + 1, 1.0f);
    }
    return lbl_803BFAC0;
}

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

int Class_8007B584::fn_80084B74(const char* s)
{
    int set = 0;
    if (s && strlen(s)) {
        set = 1;
    }
    return set;
}

const char* fn_80142638(const Class_80140FD8* v);  // a shared variable's name

void fn_8007C49C(Class_80140FD8* v)  // keeps a shared variable's value
{
    const char* name = fn_80142638(v);
    if (persistantFloatValues.find(name) != persistantFloatValues.end()) {
        persistantFloatValues[name] = v->unk0;
    } else if (persistantByteValues.find(name) != persistantByteValues.end()) {
        persistantByteValues[name] = (unsigned char)(int)v->unk0;
    } else if (persistantBoolValues.find(name) != persistantBoolValues.end()) {
        persistantBoolValues[name] = 0.0f < v->unk0;
    }
}

void fn_8007C9B0(Class_80140FD8* v)  // gives a shared variable its kept value
{
    const char* name = fn_80142638(v);
    if (persistantFloatValues.find(name) != persistantFloatValues.end()) {
        v->fn_80140FD8_inline(persistantFloatValues[name]);
    } else if (persistantByteValues.find(name) != persistantByteValues.end()) {
        v->fn_80140FD8_inline(persistantByteValues[name]);
    } else if (persistantBoolValues.find(name) != persistantBoolValues.end()) {
        v->fn_80140FD8_inline(persistantBoolValues[name]);
    }
}

void fn_8007CF1C()  // shows the loading screen until the files are loaded
{
    // NON-MATCHING: the original calls fn_8007B4C0 where ours inlines it; ours calls
    // OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; 70 of 175
    // instructions differ (ours has 39 more), starting before the call to __builtin_new.
    char name[0x108];
    name[0] = 0;
    Class_800E7D00* text = new Class_800E7D00(-128.0f, -64.0f, 256.0f, 128.0f, "loading/loading_text.tif", 0);
    Class_800E7D00* jack = new Class_800E7D00(-32.0f, 70.0f, 64.0f, 64.0f, "", 0);
    Class_8013E05C_Name base("loading/jack_load_00");
    fn_801967A8(lbl_803BFF44)->unk60[0] = 0.0f;
    int frame = 0;
    while (fn_8013D0B8(0)) {
        fn_8007B4C0();
        if (!fn_80084E54()) {
            fn_80081D70();
        } else {
            fn_8004E8B8(name, "%s%02d.tif", base.unk0, frame);
            jack->fn_800E7DF8(name);
            if (!(fn_80192DE8()->unk0 & 3)) {
                frame = frame < 14 ? frame + 1 : 0;
            }
            fn_80169414();
            fn_801691D8(lbl_80389164, 3);
            fn_8014B978();
            fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
            fn_800E7750();
            fn_8015E3B8();
            fn_8016569C(1);
        }
        Class_80192DE8* m = fn_80192DE8();
        m->fn_80191084(m->unk0 + 1, 1.0f);
    }
    jack->fn_800E76D4();
    text->fn_800E76D4();
    if (text) {
        delete text;
    }
    if (jack) {
        delete jack;
    }
}

int fn_8007D13C()  // shows the saving screen until it is saved
{
    // NON-MATCHING: 16 of 132 instructions differ (ours has 3 fewer), starting before the call to
    // fn_801967A8.
    Class_8008D2AC<0x104> name;
    Class_800E7D00* text = new Class_800E7D00(-128.0f, -64.0f, 256.0f, 128.0f, "loading/saving_text.tif", 0);
    Class_800E7D00* jack = new Class_800E7D00(-32.0f, 70.0f, 64.0f, 64.0f, "", 0);
    Class_8008D2AC<0x104> base("loading/jack_load_00");
    int n = 0;
    int frame = 0;
    int r;
    fn_801967A8(lbl_803BFF44)->unk60[0] = 0.0f;
    while (!lbl_803BFCC4) {
        n++;
        r = fn_800C6C20(&lbl_803BFCC4);
        if (!lbl_803BFCC4) {
            switch (r) {
            case 14:
                fn_8004E8B8(name.unk0, "%s%02d.tif", base.unk0, frame);
                jack->fn_800E7DF8(name.unk0);
                if (n % 4 == 0) {
                    frame = frame < 14 ? frame + 1 : 0;
                }
                fn_80169414();
                fn_801691D8(lbl_80389164, 3);
                fn_8014B978();
                fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
                fn_800E7750();
                fn_8015E3B8();
                fn_8016569C(1);
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 10:
            case 11:
            case 12:
            case 13:
            case 15:
                lbl_803BFCC4 = 1;
                break;
            }
        }
    }
    jack->fn_800E76D4();
    text->fn_800E76D4();
    return r;
}

void fn_8007D34C(Struct_800C6E18* s)  // gives the persistant values their saved values
{
    // NON-MATCHING: 31 of 253 instructions differ (ours has 4 more), starting before the call to
    // _M_skip_to_next.
    if (s->unk104B4 == persistantBoolValues.size()) {
        int* p = s->unk104B8;
        for (std::hash_map<const char*, bool, std::hash<const char*>, Struct_802D0698_Eq>::iterator it =
                 persistantBoolValues.begin();
             it != persistantBoolValues.end(); ++it) {
            (*it).second = *p++;
        }
    } else if (s->unk104B4) {
#line 1064
        ELEM_ASSERT(!"Savegame does not match number of persistant bools");
    }
    if (s->unk104B5 == persistantFloatValues.size()) {
        float* p = s->unk10530;
        for (std::hash_map<const char*, float, std::hash<const char*>, Struct_802D0698_Eq>::iterator it =
                 persistantFloatValues.begin();
             it != persistantFloatValues.end(); ++it) {
            (*it).second = *p++;
        }
    } else if (s->unk104B5) {
#line 1079
        ELEM_ASSERT(!"Savegame does not match number of persistant floats");
    }
    if (s->unk104B6 == persistantByteValues.size()) {
        int i = 0;
        for (std::hash_map<const char*, unsigned char, std::hash<const char*>, Struct_802D0698_Eq>::iterator it =
                 persistantByteValues.begin();
             it != persistantByteValues.end(); ++it) {
            (*it).second = s->unk1053C[i++];
        }
    } else if (s->unk104B6) {
#line 1095
        ELEM_ASSERT(!"Savegame does not match number of persistant bytes");
    }
}

// A mission's tally screen: where to go after it
struct Struct_8022C024 {
    const char* unk0;  // the tally level
    const char* unk4;  // the start spot
    const char* unk8;  // the level
};

// A self-relative pointer (1: none)
template <class T>
struct Struct_8007D730_Ptr {
    T* fn_8007D730_rel() const { return (T*)((const char*)this + unk0); }
    T* fn_8007D730_inline() const { return unk0 == 1 ? 0 : fn_8007D730_rel(); }
    operator T*() const { return fn_8007D730_inline(); }
    int unk0;
};

// A level resource
struct Struct_8007D730_Level {
    Struct_8007D730_Ptr<void> collisionSection;
    int unk4;  // the node graph (self-relative, from unk8)
};

// The messages that read and set the player's state
struct Struct_8007D730_Msg {
    Struct_8007D730_Msg(int type) : unk0(type), unk4(0) {}
    Struct_8007D730_Msg(int type, int v) : unk0(type), unk4(0), unk8(v), unkC(0) {}

    int unk0;
    int unk4;
    int unk8;
    int unkC;
};

// A question to the player (0x11: health and its maximum, 0x13: honor and its maximum)
struct Struct_8007ECA4_Msg {
    Struct_8007ECA4_Msg(int type, int* a, int* b) : unk0(type), unk4(0), unk8(0), unkC(a), unk10(b) {}

    int unk0;
    int unk4;
    int unk8;
    int* unkC;
    int* unk10;
};

// Whether a name starts with a prefix
static inline int fn_8007D730_inline(const char* s, const char* prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

void Class_8007B584::fn_8007D730(const char* levelName, const char* spot, int asCutScene)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; an if/else is laid out the
    // other way round; 261 of 1373 instructions differ (ours has 10 fewer), starting before the
    // call to __builtin_new.
    if (!lbl_803BEE8C) {
        lbl_803BEE8C = new Class_800E0E98;
    }
    if (strcmp(levelName, "after_credits") == 0) {
        levelName = "levels/frontend_level";
    }
    lbl_803BFA40 = 0;
    lbl_803BFA44 = 0;
    lbl_802D06FC.unk10 = spot;
    Class_80142760* sim = lbl_803C020C;
    lbl_803BE730 = 0.0f;
    lbl_803BFCC0 = 0;
    if (fn_8007D730_inline(levelName, "levels/movies")) {
        lbl_803BFCC0 = 1;
    }
    *(int*)((char*)unk24 + 0x10) = 3;
    char previous[0x50];
    strcpy(previous, sim->unkC);
    sim->fn_80143204(levelName);
    fn_80169674();
    Class_8013E05C_Name res(levelName);
    res += ".res";
    unk374 = 0;
    Struct_800C6E18* save = fn_800C6E18(lbl_803BE6E4);
    if (strcmp(sim->unkC, "levels/frontend_level") == 0) {
        unk34C = 1;
        save->unk3C = -1;
    } else {
        unk34C = 0;
    }
    Set_8035C6C0 files(fn_8007B3E8());
    files.insert(res);
    if (strcmp(levelName, "levels/aku_boss_1") == 0) {
        files.insert(Class_8013E05C_Name("characters/aku_dragon_new.res"));
        files.insert(Class_8013E05C_Name("characters/aku_piranha_new.res"));
        files.insert(Class_8013E05C_Name("characters/aku_blob.res"));
        files.insert(Class_8013E05C_Name("characters/aku_legs_new.res"));
        files.insert(Class_8013E05C_Name("characters/aku_minion.res"));
        fn_8006C2DC("aku_legs_new");
        fn_8006C2DC("aku_piranha_new");
        fn_8006C2DC("aku_blob");
        fn_8006C2DC("aku_dragon_new");
        fn_8006C2DC("aku_minion");
    }
    if (strstr(sim->unkC, "hub")) {
        files.insert(Class_8013E05C_Name("heavenly_light.res"));
    }
    Class_8013E05C_Name player;
    fn_8004E8B8(player.unk0, "characters/%s.res", lbl_802D06FC.unk4);
    const char* jack;
    if (unk34C) {
        files.insert(Class_8013E05C_Name("front/frontend.res"));
        files.erase(player);
        files.erase(Class_8013E05C_Name("characters/jack3_shirtless.res"));
        files.insert(Class_8013E05C_Name("characters/frontend_jack.res"));
        jack = "characters/menu_chicken.res";
    } else {
        files.insert(player);
        jack = "characters/jack3_shirtless.res";
    }
    files.insert(Class_8013E05C_Name(jack));
    fn_8013CCDC(files, 0);
    fn_8007CF1C();
    if (!unk34C) {
        if (lbl_803BEE8C) {
            lbl_803BEE8C->fn_800E1B30();
        }
    } else {
        fn_80072294();
        fn_80078C04();
    }
    const Struct_8007D730_Level* level = (const Struct_8007D730_Level*)fn_80085150(levelName, 0);
    if (!level) {
        char msg[0x100];
        msg[0] = 0;
        fn_8006211C(msg, "Can't find level %s", levelName);
#line 1250
        ELEM_ASSERT_MSG(level, msg);
    }
    ((Class_80133C4C*)sim->renderer)->initializeRenderer((const Struct_80133F68*)level, (void*)3000);
    sim->unkFC = (int)fn_800CD3C0();
    sim->unk100 = (int)fn_800EC88C();
    sim->levelGraph = new Class_8011127C(sim->scheduler, 4);
    if (fn_800C3BB0(save, levelName, sim->levelGraph, (const Struct_80133F68*)level)) {
        fn_8007D34C(save);
    } else {
        int graphLoaded;
        {
            Class_80107BB0_Vec4 cells;
            Struct_800FB90C id;
            id = lbl_803C0364;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            graphLoaded = sim->levelGraph->init((const Struct_8011127C_Def*)((const char*)level + level->unk4 + 4), 0,
                                                cells, 0, (Class_80111804*)sim->unkB8);
        }
#line 1279
        ELEM_ASSERT(graphLoaded);
        if (strcmp(previous, "levels/frontend_level") == 0) {
            fn_8007D34C(save);
        }
    }
    for (std::hash_map<const char*, bool, std::hash<const char*>, Struct_802D0698_Eq>::iterator it = persistantBoolValues.begin();
         it != persistantBoolValues.end(); ++it) {
    }
    for (std::hash_map<const char*, float, std::hash<const char*>, Struct_802D0698_Eq>::iterator it = persistantFloatValues.begin();
         it != persistantFloatValues.end(); ++it) {
    }
    for (std::hash_map<const char*, unsigned char, std::hash<const char*>, Struct_802D0698_Eq>::iterator it = persistantByteValues.begin();
         it != persistantByteValues.end(); ++it) {
    }
    Class_80110DEC* timer = sim->levelGraph->fn_80111634("dayNightTimer");
    if (timer) {
        unk368 = (Class_80110DEC*)timer->fn_80110A1C();
    } else {
        unk368 = 0;
    }
    if (unk368) {
        float t = lbl_803BFC9C.fn_80105530();
        float* range = unk368->unk8;
        unk368->fn_80111008(6, t * (range[1] - range[0]) + range[0]);
        unk368->fn_80111008(3, 0.0f);
    }
    Struct_8022C024 tallies[18] = {
        {"levels/village/mission_tally/mission_v1_tally", "startspot", "levels/village/village_hub"},
        {"levels/village/mission_tally/mission_v2_tally", "return1Loc", "levels/village/village_hub"},
        {"levels/village/mission_tally/mission_v3_tally", "return2Loc", "levels/village/village_hub"},
        {"levels/village/mission_tally/mission_v4_tally", "return3Loc", "levels/village/village_hub"},
        {"levels/village/mission_tally/mission_vboss_tally", "return4Loc", "levels/village/village_hub"},
        {"levels/grove/mission_tally/mission_g1_tally", "return1Loc", "levels/grove/grove_hub"},
        {"levels/grove/mission_tally/mission_g2_tally", "return2Loc", "levels/grove/grove_hub"},
        {"levels/grove/mission_tally/mission_g3_tally", "return3Loc", "levels/grove/grove_hub"},
        {"levels/grove/mission_tally/mission_gboss_tally", "startspot", "levels/movies/grove_outro"},
        {"levels/cave/mission_tally/mission_ca1_tally", "return1Loc", "levels/cave/cave_hub"},
        {"levels/cave/mission_tally/mission_ca2_tally", "return2Loc", "levels/cave/cave_hub"},
        {"levels/cave/mission_tally/mission_ca3_tally", "return3Loc", "levels/cave/cave_hub"},
        {"levels/cave/mission_tally/mission_caboss_tally", "startspot", "levels/city/city_1"},
        {"levels/city/mission_tally/mission_cty1_tally", "return1Loc", "levels/city/city_hub"},
        {"levels/city/mission_tally/mission_cty2_tally", "return2Loc", "levels/city/city_hub"},
        {"levels/city/mission_tally/mission_cty3_tally", "return3Loc", "levels/city/city_hub"},
        {"levels/city/mission_tally/mission_cty4_tally", "return4Loc", "levels/city/city_hub"},
        {"levels/city/mission_tally/mission_ctyboss_tally", "startspot", "levels/movies/madjack_outro"},
    };
    unsigned int i;
    for (i = 0; i < 18; i++) {
        if (strcasecmp(levelName, tallies[i].unk0) == 0) {
            lbl_803BEE8C->fn_800E6C18();
            unk340 = 1;
            unk344 = tallies[i].unk4;
            unk348 = (*(tallies + i)).unk8;
            break;
        }
    }
    if (i == 18) {
        lbl_803BEE8C->unk2CC = 0;
        fn_800C3A54(lbl_803BE6E4, spot, levelName);
        unk340 = 0;
    }
    int world;
    if (!fn_8007D730_inline(levelName, "levels/grove")) {
        if (fn_8007D730_inline(levelName, "levels/city")) {
        world = 2;
    } else {
        world = 0;
    }
    } else {
        world = 1;
    }
    lbl_803BEE8C->unk364 = world;
    for (i = 0; i < sim->levelGraph->fn_80111360();) {
        Class_8011DDA0* gs = (Class_8011DDA0*)sim->levelGraph->fn_80111374(i)->fn_80110A0C();
        if (gs) {
            i++;
            for (int j = 0; j < 10; j++) {
                fn_8007C9B0((Class_80140FD8*)gs->fn_8011E03C(j));
            }
        } else {
            Class_80110DEC* n = (Class_80110DEC*)sim->levelGraph->fn_80111374(i++)->fn_80110A14();
            if (n) {
                fn_8007C9B0(*(Class_80140FD8**)((char*)n + 0x20));
            }
        }
    }
    ((Class_80133C4C*)sim->renderer)->fn_80135FF8();
#line 1409
    ELEM_ASSERT(level->collisionSection || asCutScene);
    fn_8010A528(level->collisionSection);
    unk20 = (Class_80149CAC*)fn_800A495C();
    if (asCutScene) {
        unk134 = 1;
        sim->fader->fn_v00(0.0f, lbl_80389164);
    } else {
        unk134 = 0;
        Struct_800683D4_Params* species = fn_8006C2DC(unk34C ? "menu_chicken" : lbl_802D06FC.unk4);
        if (!species) {
            fn_801969F4("Can't find player species \"%s\"", lbl_802D06FC.unk4);
        }
        species->unk124 |= 0x1000000;
        Struct_8006C170 desc;
        desc.unk8 = species;
        if (unk34C) {
            desc.unk30 = 0;
            fn_800BEA0C();
        } else {
            desc.unk30 = fn_800BEA0C();
        }
        unk1C = desc.fn_8006C204(0);
        if (!unk1C || !unk1C->unk138) {
            fn_801969F4("Can't create player of species \"%s\"", lbl_802D06FC.unk4);
        }
        sim->playerThing = unk1C;
        sim->playerCritter = unk1C;
        lbl_803BEE8C->fn_800E1B30();
        unk20->fn_8014A2CC((Struct_80132914_Zone*)unk1C, 0);
        lbl_803BFCD0 = new Class_800034C0(sim);
        lbl_803BFCD0->unk24 = unk1C;
        if (!lbl_803C020C->fn_80143240(spot) && !lbl_803C020C->fn_80143240("startspot")) {
            static Struct_802CF954 start;
            start.unk0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
            start.unkC.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
            start.unk1C = 0;
            sim->unkDC->unk8 = (int)&start;
            sim->fader->fn_v00(0.0f, lbl_80389164);
        }
    }
    if (unk1C) {
        if (save->unk24 > 0) {
            unk1C->fn_8006B464(save->unk24);
        }
        if (save->unk28 > 0) {
            unk1C->unk230 = save->unk28;
        }
        Struct_8007D730_Msg m(0x12, save->unk2C);
        unk1C->fn_8014A464(&m);
        Struct_8007D730_Msg m2(0x14, save->unk34);
        unk1C->fn_8014A464(&m2);
        if (!lbl_803BEB98 && !unk34C) {
            lbl_803BEB98 = new Class_80088784(unk1C);
        }
        if (lbl_803BEB98) {
            lbl_803BEB98->fn_80088784(save->unk3C);
            lbl_803BEB98->fn_800889CC(save->unk40);
            lbl_803BEB98->unkC = save->unk44;
        }
        Struct_8007D730_Msg m3(0x2C);
        unk1C->fn_8014A464(&m3);
    }
    Struct_801431E0* req = sim->unkDC;
    req->unk0 = 0;
    req->unk14 = 0;
    if (sim->levelGraph) {
        sim->levelGraph->updateNodegraph();
    }
    for (std::vector<Class_80156C58*>::iterator g = sim->fxGraphs.begin(); g != sim->fxGraphs.end(); g++) {
        ((Class_8011127C*)*g)->updateNodegraph();
    }
    lbl_803BE96C = 1;
    if (!unk340) {
        fn_80084BB8(levelName);
    }
    Class_800E0E98* hud = lbl_803BEE8C;
    hud->fn_800E690C(unk36C);
    hud->fn_800E6924(unk370);
    hud->fn_800E3C30();
    lbl_802D05A4.fn_8006CB38(levelName);
    if (unk1C && strcmp(levelName, "levels/village/village_1") == 0) {
        unk1C->fn_8006B784();
    }
}

void Class_8007B584::fn_8007ECA4(int save)
{
    // NON-MATCHING: 23 of 425 instructions differ (ours has 3 fewer), starting before the call to
    // fn_801465C0.
    Class_80142760* sim = lbl_803C020C;
    if (!sim->levelGraph) {
        return;
    }
    const char* level = sim->unkC;
    if (unk1C && strcmp(level, "levels/frontend_level") != 0) {
        fn_800BF078(unk1C);
    }
    if (fn_800D622C()->unk30) {
        fn_800D622C()->fn_800D4CC8();
    }
    fn_801436D0();
    fn_801465C0(0.0f);
    fn_801967A8(lbl_803BFF44)->unk60[0] = 0.0f;
    if (strcmp(level, "levels/frontend_level") != 0) {
        Struct_800C6E18* s = fn_800C6E18(lbl_803BE6E4);
        if (unk1C) {
            s->unk24 = unk1C->unk22C;
            s->unk28 = (int)unk1C->unk230;
        }
        s->unk1066E = g_pMissionTracker->fn_80095E78();
        for (int i = 0; i < sim->levelGraph->fn_80111360(); i++) {
            Class_8011DDA0* gs = (Class_8011DDA0*)sim->levelGraph->fn_80111374(i)->fn_80110A0C();
            if (gs) {
                for (int j = 0; j < 10; j++) {
                    fn_8007C49C((Class_80140FD8*)gs->fn_8011E03C(j));
                }
            } else {
                Class_80110DEC* n = (Class_80110DEC*)sim->levelGraph->fn_80111374(i)->fn_80110A14();
                if (n) {
                    fn_8007C49C(*(Class_80140FD8**)((char*)n + 0x20));
                }
            }
        }
        {
            int* p = s->unk104B8;
            for (std::hash_map<const char*, bool, std::hash<const char*>, Struct_802D0698_Eq>::iterator it = persistantBoolValues.begin();
                 it != persistantBoolValues.end(); ++it) {
                *p++ = (*it).second;
            }
        }
        s->unk104B4 = persistantBoolValues.size();
        {
            float* p = s->unk10530;
            for (std::hash_map<const char*, float, std::hash<const char*>, Struct_802D0698_Eq>::iterator it = persistantFloatValues.begin();
                 it != persistantFloatValues.end(); ++it) {
                *p++ = (*it).second;
            }
        }
        s->unk104B5 = persistantFloatValues.size();
        {
            int i = 0;
            for (std::hash_map<const char*, unsigned char, std::hash<const char*>, Struct_802D0698_Eq>::iterator it = persistantByteValues.begin();
                 it != persistantByteValues.end(); ++it) {
                s->unk1053C[i++] = (*it).second;
            }
        }
        s->unk104B6 = persistantByteValues.size();
        if (unk1C) {
            int a;
            int b;
            Struct_8007ECA4_Msg m(0x11, &a, &b);
            unk1C->fn_8014A464(&m);
            s->unk2C = a;
            s->unk30 = b;
            int c = 0;
            int e = 0;
            Struct_8007ECA4_Msg m2(0x13, &c, &e);
            unk1C->fn_8014A464(&m2);
            s->unk34 = c;
            s->unk38 = e;
        }
        if (lbl_803BEB98) {
            s->unk3C = lbl_803BEB98->unk4;
            s->unk40 = lbl_803BEB98->unk8;
            s->unk44 = lbl_803BEB98->unkC;
        } else {
            s->unk3C = -1;
        }
        g_pMissionTracker->fn_80094F98(s);
        fn_800C3D94(s, level, sim->levelGraph);
    }
    if (lbl_803BEDE0) {
        lbl_803BEDE0->fn_800CD92C();
    }
    if (unk20) {
        delete unk20;
    }
    unk20 = 0;
    for (std::vector<Class_80156C58*>::iterator g = sim->fxGraphs.begin(); g != sim->fxGraphs.end(); g++) {
        if (*g) {
            delete (Class_8011127C*)*g;
        }
    }
    sim->fxGraphs.erase(sim->fxGraphs.begin(), sim->fxGraphs.end());
    if (sim->levelGraph) {
        delete sim->levelGraph;
    }
    sim->levelGraph = 0;
    unk368 = 0;
    ((Class_8014AA04*)sim->thingsToDelete)->fn_8014B83C();
    unk1C = 0;
    sim->playerCritter = 0;
    sim->playerThing = 0;
    if (lbl_803BFCD0) {
        delete lbl_803BFCD0;
    }
    lbl_803BFCD0 = 0;
    fn_800CD3FC((Class_80066F58_Spawner*)sim->unkFC);
    sim->unkFC = 0;
    fn_800EB5EC((Set_800EC88C*)sim->unk100);
    sim->unk100 = 0;
    ((Class_80133C4C*)sim->renderer)->fn_80135F48();
    if (lbl_803BEE8C) {
        lbl_803BEE8C->fn_800E722C(0, 0.0f);
        lbl_803BEE8C->fn_800E722C(1, 0.0f);
        lbl_803BEE8C->unk2C8 = 1;
    }
}

void fn_8007F348(float aspect, const float* size)  // a viewport of that shape in the screen
{
    if (size[0] == size[1] * aspect) {
        fn_80169340(0, 0, (int)size[0], (int)size[1]);
    } else {
        fn_80169340(0, 0, (int)size[0], (int)size[1]);
        fn_801691D4(lbl_80389164, 3);
        if (size[0] > size[1] * aspect) {
            float w = (int)floor(size[1] * aspect + 0.5);
            fn_80169340((int)((size[0] - w) * 0.5f), 0, (int)w, (int)size[1]);
        } else {
            float h = (int)floor(size[0] / aspect + 0.5);
            fn_80169340(0, (int)((size[1] - h) * 0.5f), (int)size[0], (int)h);
        }
    }
}

// A compiled-out timer bar: the original keeps each phase's colour (built, never used) and its
// name, an unreferenced string in .rodata at that point ("Advance Camera", "Setup Frame", "Render")
static inline void fn_8007F538_timer(const char* name, const Vec4& colour) {}

int Class_8007B584::fn_8007F538(float dt)
{
    // NON-MATCHING: the original calls Class_8018D71C::__aml where ours inlines it; ours calls __ml
    // where the original inlines it; 242 of 787 instructions differ (ours has 10 more), starting
    // before the call to fn_80169414.
    Class_80142760* sim = lbl_803C020C;
    fn_80169414();
    if (fn_801692B4()) {
        return 0;
    }
    Struct_8014BD20 screen(*(const Struct_8014BD20*)fn_801692BC());
    Class_800F5AE0* cam = (Class_800F5AE0*)sim->cameraStack->fn_800F681C();
    if (!unk28 && unk2C == 0.0f) {
        Vec4 c1(0.0f, 1.0f, 1.0f, 1.0f);
        fn_8007F538_timer("Advance Camera", c1);
        if (cam) {
            cam->fn_8006F964(dt);
        }
        Class_800F5AE0* other = (Class_800F5AE0*)unk20;
        if (other && other != cam) {
            other->fn_8006F964(dt);
        }
        static Class_80183234 animated("enable animated textures", 1, 0, 2, 0);
        if (animated.fn_80183234_inline()) {
            Class_801049C8::fn_801049AC(dt);
        }
    }
    {
        Vec4 c2(0.0f, 0.5f, 0.0f, 1.0f);
        fn_8007F538_timer("Setup Frame", c2);
    }
    float fov = cam ? cam->fn_800F5BF0() * 0.017453292f : 1.0471976f;
    float t = tanf(fov * 0.5f);
    Struct_8014BD20 a(1.0f, 1.0f);
    float tv = t * (screen.unk4 / screen.unk0) * (a.unk0 / a.unk4);
    fn_801697F4(-t, t, -tv, tv, 0.11f, lbl_803BE95C);
    if (cam && cam->unk78) {
        Vec eye = cam->fn_800F59E4();
        float sx, sy;
        fn_80190DFC(&sx, &sy);
        Quat q = cam->fn_8014A354();
        if (sx != 0.0f || sy != 0.0f) {
            q *= fn_8007F538_inline(q.fn_8018EECC(), fn_8019412C(-sx, sx));
            q = q * fn_8007F538_inline(q.fn_8018EF6C(), fn_8019412C(-sy, sy));
        }
        fn_80169DC8(Quat(0.70710677f, 0.0f, 0.0f, 0.70710677f) * q.fn_8018D71C_inline2(), -eye);
        *(Struct_803886CC*)&sim->unk114 = *fn_8016ACEC();
        Struct_8014A3D4 best;
        best.unkC = lbl_80389154;
        best.unk2C = 1;
        best.unk2D = 0;
        best.unk0 = 0;
        best.unk4 = 0.0f;
        best.unk8 = 0.0f;
        Class_8017D3F8_Vec found(0);
        Class_80039DD0 box(cam->fn_800F59E4(), cam->fn_800F59E4());
        fn_8014928C((Class_8017D3F8*)sim->things, box, found);
        for (unsigned long i = 0; i < found.fn_80191A44_inline(); i++) {
            Class_80149CAC* o = (Class_80149CAC*)found[i];
            Struct_8014A3D4 info;
            Struct_80149A1C_Hit h;
            if (o->fn_8014A8B4((int)cam, (void*)&cam->fn_800F59E4(), 0x20, &h)) {
                if (o->fn_8014A3D4(&info)) {
                    best = info;
                }
            }
        }
        ((Class_80133C4C*)sim->renderer)->fn_80134678(cam->unk78);
    } else {
        ((Class_80133C4C*)sim->renderer)->fn_80134678(0);
    }
    {
        Vec4 c3(0.0f, 1.0f, 0.0f, 1.0f);
        fn_8007F538_timer("Render", c3);
    }
    ((Class_80133C4C*)sim->renderer)->fn_80134530();
    if (!unk34C) {
        fn_8015D568();
        fn_800FD5E0();
    }
    fn_8014B978();
    fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
    Struct_8014BD20 sz = fn_8014BD20();
    Class_801053E8 showUi("game_camera_show_ui");
    if (unk360) {
        lbl_803BFCC8->fn_80099770();
    } else {
        if (unk35C || (!unk134 && sim->cameraStack->fn_800F6838()) || showUi.fn_80105530() != 0.0f || unk340 ||
            unk350) {
            lbl_803BEE8C->fn_800E6FA0();
        }
    }
    if (unk34C) {
        fn_8007AF7C();
    }
    fn_800D622C()->fn_800D6288();
    if (lbl_803BFC88.fn_80183234_inline()) {
        const Vec4* c = sim->fader->fn_v02();
        if (c->unkC != 0.0f) {
            fn_8015DA50(*c, 0, 0.0f, 0, 0);
            fn_8015E284(sz.unk0 * -0.5f - 3.0f, sz.unk4 * -0.5f - 3.0f, sz.unk0 + 6.0f, sz.unk4 + 6.0f);
            fn_8015E3B8();
        }
    }
    if (!lbl_803BFC8C.fn_80183234_inline()) {
        unk24->fn_80064424();
    }
    if (unk28) {
        Struct_8014BD20 z = fn_8014BD20();
        float x = z.unk0 * 0.5;
        float y = z.unk4 * 0.5;
        fn_8015DA50(Vec4(0.0f, 0.0f, 0.0f, 0.75f), 0, 0.0f, 0xC0000, 0);
        fn_8015E284(-x, -y, x + x, y + y);
        fn_8014B978();
        fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
        Class_800FBE84 cfg("frontend");
        Class_8008D2AC<0xFC> key;
        char name[0x100];
        fn_8007F538_inline2(name, "pulled_controller", 0x100);
        Class_8008D2AC<0xFC> msg;
        fn_8007F538_inline2(msg.unk0, cfg.fn_800FC2A4(name, name), 0x100);
        fn_8006211C(key.unk0, "gc_%s", name);
        fn_8007F538_inline2(msg.unk0, cfg.fn_800FC2A4(key.unk0, msg.unk0), 0x100);
        lbl_803BEE8C->fn_800E553C(msg.unk0);
    }
    if (!fn_80084E54()) {
        fn_80081D70();
    }
    if (lbl_803BFC8C.fn_80183234_inline() && (lbl_803BE758 = lbl_803BE758 != 1) != 0) {
        Class_8008D2AC<0xC> shot;
        fn_8006211C(shot.unk0, "frame%05d.tga", lbl_803BE754++);
        fn_80169670(shot.unk0);
    }
    lbl_803BFA44++;
    return fn_8016569C(1);
}

void Class_8007B584::fn_801916B8()  // advances the time of day
{
    // NON-MATCHING: the original calls fn_8007B4C0 where ours inlines it; ours calls
    // OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; 43 of 146
    // instructions differ (ours has 40 more), starting before the call to fn_80131D28.
    Class_80142760* sim = lbl_803C020C;
    float len;
    if (lbl_803BFCB0.fn_80183234_inline()) {
        len = 10.0f;
    } else {
        len = 600.0f;
    }
    float step = (1.0f / 60.0f) / len;
    lbl_803BFC9C.fn_80105550(lbl_803BFC9C.fn_80105530() + step);
    if (1.0f <= lbl_803BFC9C.fn_80105530()) {
        lbl_803BFC9C.fn_80105550(lbl_803BFC9C.fn_80105530() - 1.0f);
        lbl_803BFCA0.fn_80105550(lbl_803BFCA0.fn_80105530() + 1.0f);
    }
    Class_80110DEC* g = unk368;
    if (g) {
        float t = lbl_803BFC9C.fn_80105530();
        float* range = unk368->unk8;
        g->fn_80111008(6, t * (range[1] - range[0]) + range[0]);
    }
    fn_80131D28(fn_80191558_inline5()->unk18);
    Vec pos(0.0f, 0.0f, 0.0f);
    Class_80149CAC* p = (Class_80149CAC*)lbl_803C020C->playerThing;
    if (p) {
        pos = p->fn_8014A2F0();
    }
    fn_8014A99C((Class_8014A46C*)sim->things);
    fn_8007B4C0();
    fn_8007B584_inline(this);
}

// Two strings the original has unreferenced in .rodata among this function's ("Town_W1_Movie" after
// "levels/water/w1", "auto save on level load" after "last-save-spot"): compiled-out code took
// them. This empty inline stands in for it; what it was is unknown.
static inline void fn_80080304_note(const char* s) {}

int Class_8007B584::fn_80080304()
{
    // NON-MATCHING: the original calls _M_erase where ours inlines it; the original's stack frame
    // is 0x10 bytes larger; an if/else is laid out the other way round; 214 of 1238 instructions
    // differ (ours has 29 fewer), starting before the call to fn_801692B4.
    Class_80142760* sim = lbl_803C020C;
    if (fn_801692B4()) {
        return 9;
    }
    if (0.0f < unk2C) {
        float w = unk2C - 1.0f;
        if (w <= 0.0f) {
            w = 0.0f;
        }
        unk2C = w;
        return 0;
    }
    unk24->fn_80062B34((int)this, 1.0f);
    Struct_801431E0* req = lbl_803C020C->unkDC;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    if (!pad->unk88) {
        fn_80143778();
        unk28 = 1;
    }
    if (unk35C || unk360) {
        lbl_802D05A4.unk10 = 1;
    } else {
        lbl_802D05A4.unk10 = 0;
    }
    lbl_802D05A4.fn_8006D9DC();
    if (unk340) {
        if (fn_80078834_inline(pad, 1) || fn_80078834_inline(pad, 5) || fn_80078834_inline(pad, 2) ||
            fn_80078834_inline(pad, 0)) {
            static Struct_802CF974 next;
            next.unk208 = unk344;
            next.unk104 = unk348;
            req->unk10 = (int)&next;
        }
    }
    const Vec4* fade = lbl_803C020C->fader->fn_v02();
    if (unk34C && !unk28) {
        unk374++;
        if (fn_80078834()) {
            unk374 = 0;
        }
    } else if (!unk34C && !unk28 && !unk360 && lbl_803BFC88.fn_80183234_inline() && fade->unkC < 0.1f &&
               fn_80078834_inline(pad, 7)) {
        fn_801967A8(lbl_803BFF44)->unk60[0] = 0.0f;
        Class_801053E8 showUi("game_camera_show_ui");
        if (!unk35C && !unk340 && !unk360 && !fn_800D622C()->unk30 &&
            ((!unk134 && sim->cameraStack->fn_800F6838()) || showUi.fn_80105530() != 0.0f)) {
            fn_800D622C()->fn_800D4CC8();
            unk360 = 1;
            lbl_803BFCC8->fn_8009786C();
        }
    } else if (unk35C) {
        if (fn_80078834_inline(pad, 1)) {
            fn_801437F8();
            unk35C = 0;
            lbl_803BEE8C->fn_800E7110();
            unk360 = 1;
            lbl_803BFCC8->fn_8009786C();
        }
    }
    if (unk35C) {
        lbl_803BEE8C->fn_800E5CA8();
        if (unk28) {
            for (int i = 0; i < 4; i++) {
                if (fn_80078834_inline(fn_801967A8(i), 7)) {
                    lbl_803BFF44 = i;
                    unk28 = 0;
                }
            }
        }
        return 0;
    }
    if (unk360 && !unk28) {
        lbl_803BFCC8->fn_800985BC();
        switch (lbl_803BFDC8) {
        case 0:
            unk360 = 0;
            lbl_803BFCC8->fn_8009971C();
            return 0;
        case 1:
            unk360 = 0;
            lbl_803BFCC8->fn_8009971C();
            unk35C = 1;
            lbl_803BEE8C->fn_800E5B04();
            fn_80143778();
            return 0;
        case 2: {
            unk360 = 0;
            lbl_803BFCC8->fn_8009971C();
            lbl_803BEE8C->unk2C8 = 0;
            static Struct_802CF974 quit;
            quit.unk0 = "";
            quit.unk104 = "levels/frontend_level";
            req->unk10 = (int)&quit;
            for (int i = 5; i != 0; i--) {
                fn_80169414();
                fn_801691D8(lbl_80389164, 3);
                fn_8016569C(1);
            }
            return 0;
        }
        }
        return 0;
    }
    if (fn_80078834_inline(pad, 8)) {
        lbl_803BEE8C->fn_800E3C30();
    }
    if (unk134) {
        if (fn_80078834_inline(pad, 0)) {
        static Struct_802CF974 end;
        end.unk104 = "end-of-cut-scene";
        req->unk10 = (int)&end;
    }
    } else {
        if (unk28) {
            for (int i = 0; i < 4; i++) {
                if (fn_80078834_inline(fn_801967A8(i), 7)) {
                    lbl_803BFF44 = i;
                    unk28 = 0;
                }
            }
            if (unk28) {
                return 0;
            }
            fn_801437F8();
        }
    }
    if (req->unk4) {
        req->unk4 = 0;
        fn_8007ECA4(1);
        fn_8007C308(0, 0);
    }
    Struct_802CF974* to = (Struct_802CF974*)req->unk10;
    if (to) {
        const char* what = to->unk104.unk0;
        const char* where = to->unk208.unk0;
        const char* level = 0;
        if (strcmp(what, "levels/movies/game_outro") == 0) {
            g_pMissionTracker->fn_80096164(g_pMissionTracker->unk4CF0, 1);
        }
        if (strcmp(what, "roll_credits") == 0) {
            g_pMissionTracker->fn_80096164(g_pMissionTracker->unk4CF0, 1);
            fn_8007ECA4(0);
            fn_80169674();
            {
                Set_8035C6C0 none;
                fn_8013CCDC(none, 0);
                fn_8007CF1C();
                fn_8013C060();
                if (lbl_803BEE8C) {
                    delete lbl_803BEE8C;
                }
                lbl_803BEE8C = 0;
                req->unk10 = 0;
            }
            return 8;
        }
        const char* movie = 0;
        const char* name = to->unk0.unk0;
        if (strncmp(name, "movies", 6) == 0) {
            name = 0;
            movie = to->unk0.unk0;
        }
        if (fn_80084B74(name)) {
            level = name;
            if (!unk134) {
                fn_8007F538_inline2(unk138, what ? what : "", 0x104);
                fn_8007F538_inline2(unk23C, where ? where : "", 0x104);
            }
        } else if (unk134 && what && strcmp(what, "end-of-cut-scene") == 0) {
            what = unk138;
            if (!fn_80084B74(what)) {
                if (strcmp(what, "return-to-shell") == 0) {
                    return 5;
                }
                if (strcmp(what, "start-playing") == 0 && fn_80084B74("levels/water/w1")) {
                    level = "levels/water/w1";
                    fn_80080304_note("Town_W1_Movie");
                } else {
                    level = sim->unkC;
                }
            } else {
                level = what;
            }
        } else {
            if (what) {
                if (strcmp(what, "last-save-spot") == 0) {
                    fn_80080304_note("auto save on level load");
                    fn_8007ECA4(0);
                    fn_8007C308(0, 0);
                    goto done;
                }
                if (strcmp(what, "return-to-shell") == 0) {
                    return 2;
                }
            }
            if (fn_80084B74(what)) {
                level = what;
            }
        }
    done:
        if (level) {
            fn_8007ECA4(0);
            if (movie) {
                fn_80169674();
                {
                    Set_8035C6C0 none;
                    fn_8013CCDC(none, 0);
                    fn_8007CF1C();
                    fn_8013C060();
                    if (lbl_803BEE8C) {
                        delete lbl_803BEE8C;
                    }
                    fn_800E5238(movie);
                    Set_8035C6C0 files(fn_8007B3E8());
                    fn_8013CCDC(files, 0);
                    fn_8007CF1C();
                    lbl_803BEE8C = new Class_800E0E98;
                }
            }
            return 10;
        }
    }
    fn_8015D060();
    fn_800FD8BC();
    Class_80192DE8* m = fn_80084FC4();
    lbl_803C020C->scheduler = m;
    m->fn_80191084(m->unk0 + 1, 1.0f);
    static float slow = lbl_803BE738;
    static float slow2 = lbl_803BE73C;
    slow = (lbl_803BE738 - slow) * 0.1f + slow;
    slow2 = (lbl_803BE73C - slow2) * 0.1f + slow2;
    if (fabs(lbl_803BE738 - slow) < 0.001f) {
        slow = lbl_803BE738;
    }
    if (fabs(lbl_803BE73C - slow2) < 0.001f) {
        slow2 = lbl_803BE73C;
    }
    if (0.0f < slow) {
        Class_80192DE8* s = fn_80084FBC();
        lbl_803C020C->scheduler = s;
        s->fn_80191084(s->unk0 + 1, slow);
    }
    if (0.0f < slow2) {
        Class_80192DE8* s = fn_80084FB4();
        lbl_803C020C->scheduler = s;
        s->fn_80191084(s->unk0 + 1, slow2);
    }
    lbl_803C020C->scheduler = fn_80084FBC();
    Class_800F5AE0* cam = (Class_800F5AE0*)sim->cameraStack->fn_800F681C();
    Quat rot;
    Vec pos;
    if (cam) {
        cam->fn_800F5BF8(pos, rot);
    } else {
        pos.unk0 = 0.0f;
        pos.unk4 = 0.0f;
        pos.unk8 = 0.0f;
        rot.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
    }
    fn_80152498(pos, rot, Vec(0.0f, 0.0f, 0.0f));
    bool rumble = 0.0f < lbl_802D0F00.unk8;
    fn_80190D44(rumble, 1);
    if (rumble) {
        float a, b;
        fn_80190D7C(&a, &b);
    } else {
        pad->unk60[0] = 0.0f;
    }
    fn_8018FD38(pos);
    sim->fxGraphs.erase(std::remove_if(sim->fxGraphs.begin(), sim->fxGraphs.end(), (int (*)(Class_80156C58*))fn_80084C94),
                        sim->fxGraphs.end());
    if (sim->unkE8.begin() != sim->unkE8.end()) {
        std::vector<void*> dead(sim->unkE8);
        sim->unkE8.erase(sim->unkE8.begin(), sim->unkE8.end());
        for (std::vector<void*>::iterator it = dead.begin(); it != dead.end(); it++) {
            if (*it) {
                delete (Class_80149CAC*)*it;
            }
        }
    }
    if (!lbl_803BFC98.fn_80183234_inline()) {
        return 0;
    }
    lbl_803BE75C = (lbl_803BE75C + 1) % 120;
    if (lbl_803BE75C) {
        return 0;
    }
    const char* levels[65] = {
        "levels/village/village_1",
        "levels/village/village_2a",
        "levels/village/village_3a",
        "levels/village/village_3b",
        "levels/village/village_4a",
        "levels/village/village_boss",
        "levels/village/mission_tally/mission_v1_tally",
        "levels/village/mission_tally/mission_v2_tally",
        "levels/village/mission_tally/mission_v3_tally",
        "levels/village/mission_tally/mission_v4_tally",
        "levels/village/mission_tally/mission_vboss_tally",
        "levels/cave/cave_1a",
        "levels/cave/cave_1b",
        "levels/cave/cave_2a",
        "levels/cave/cave_2b",
        "levels/cave/cave_2x",
        "levels/cave/cave_3",
        "levels/cave/cave_boss",
        "levels/cave/mission_tally/mission_ca1_tally",
        "levels/cave/mission_tally/mission_ca2_tally",
        "levels/cave/mission_tally/mission_ca3_tally",
        "levels/cave/mission_tally/mission_caboss_tally",
        "levels/city/city_1",
        "levels/city/city_2a",
        "levels/city/city_2b",
        "levels/city/city_3a",
        "levels/city/city_3b",
        "levels/city/city_4a",
        "levels/city/city_4b",
        "levels/city/city_4c",
        "levels/city/city_boss",
        "levels/city/mission_tally/mission_cty1_tally",
        "levels/city/mission_tally/mission_cty2_tally",
        "levels/city/mission_tally/mission_cty3_tally",
        "levels/city/mission_tally/mission_cty4_tally",
        "levels/city/mission_tally/mission_ctyboss_tally",
        "levels/grove/grove_1a",
        "levels/grove/grove_1b",
        "levels/grove/grove_2a",
        "levels/grove/grove_2b",
        "levels/grove/grove_3a",
        "levels/grove/grove_3b",
        "levels/grove/grove_3c",
        "levels/grove/grove_boss",
        "levels/grove/mission_tally/mission_g1_tally",
        "levels/grove/mission_tally/mission_g2_tally",
        "levels/grove/mission_tally/mission_g3_tally",
        "levels/grove/mission_tally/mission_gboss_tally",
        "levels/movies/aku_1",
        "levels/movies/archeologist_intro",
        "levels/movies/cave_intro",
        "levels/movies/cave_outro",
        "levels/movies/city_intro",
        "levels/movies/extor",
        "levels/movies/game_outro",
        "levels/movies/grove_intro",
        "levels/movies/grove_outro",
        "levels/movies/madjack_intro",
        "levels/movies/madjack_outro",
        "levels/movies/meet_king",
        "levels/movies/minecart",
        "levels/movies/scotsman_defeat",
        "levels/movies/scotsman_intro",
        "levels/movies/tree_spirit",
        "levels/movies/village_outro",
    };
    int i = fn_801941C0(65);
    static Struct_802CF974 cycle;
    cycle.unk208 = "";
    cycle.unk104 = *(levels + i);
    req->unk10 = (int)&cycle;
    return 0;
}

void fn_8008165C()  // makes the game
{
    Class_8008D2AC<0x104> name;  // unused: only its constructor's store is left
    Set_8035C6C0& files = fn_8007B3E8();
    files.clear();
    fn_8013F118("front/loading.res", 1);
    fn_8013F118("interface.res", 1);
    files.insert(Class_8013E05C_Name("fx.res"));
    files.insert(Class_8013E05C_Name("fx_textures.res"));
    files.insert(Class_8013E05C_Name("front/advtally.res"));
    files.insert(Class_8013E05C_Name("front/pausemenu.res"));
    files.insert(Class_8013E05C_Name("boss_meter.res"));
    files.insert(Class_8013E05C_Name("commonhud.res"));
    files.insert(Class_8013E05C_Name("armor/village_armor.res"));
    files.insert(Class_8013E05C_Name("armor/grove_armor.res"));
    files.insert(Class_8013E05C_Name("armor/cave_armor.res"));
    files.insert(Class_8013E05C_Name("armor/city_armor.res"));
    files.insert(Class_8013E05C_Name("health/health_1.res"));
    files.insert(Class_8013E05C_Name("health/health_2.res"));
    files.insert(Class_8013E05C_Name("health/health_3.res"));
    files.insert(Class_8013E05C_Name("health/health_4.res"));
    files.insert(Class_8013E05C_Name("zen/zen_1.res"));
    files.insert(Class_8013E05C_Name("zen/zen_2.res"));
    files.insert(Class_8013E05C_Name("zen/zen_3.res"));
    files.insert(Class_8013E05C_Name("zen/zen_4.res"));
    files.insert(Class_8013E05C_Name("system.res"));
    files.insert(Class_8013E05C_Name("powerups.res"));
    fn_8013CCDC(files, 0);
    fn_8007CF1C();
    fn_800E9D84();
    fn_800D13C8();
    fn_8009DD9C();
    fn_800A0234();
    lbl_803BE74C = new Class_8007B584;
}

void fn_80081C6C()  // the disc error messages
{
    // NON-MATCHING: largely different code; the original calls fn_8007B4C0 where ours inlines it;
    // ours calls OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; an
    // if/else is laid out the other way round; 62 of 102 instructions differ (ours has 37 more),
    // starting before the call to OSReport.
    OSReport("in pdcemNL\n");
    fn_801967A8(lbl_803BFF44)->unk60[0] = 0.0f;
    int s = fn_801976B0();
    if (s != 5) {
        fn_8007B4C0();
    }
    switch (s) {
    case 0:
        return;
    case 3:
        fn_800CB450("This is not the Samurai Jack: The Shadow \nof Aku Game Disc. Please insert \nthe Samurai Jack: The "
                    "Shadow of Aku Game Disc.");
        return;
    case 2:
        fn_800CB450("Please insert Samurai Jack: The Shadow \nof Aku Game Disc.");
        return;
    case 1:
        fn_800CB450("The Disc Cover is open. Please close the \nDisc Cover if you want to continue playing \nSamurai "
                    "Jack: The Shadow of Aku.");
        lbl_803BE734 = fn_80192DE8()->unk0;
        return;
    case 5:
        fn_800CB450("An error has occurred.\nTurn the power off and refer to the\nNintendo GameCube Instruction "
                    "Booklet\nfor more information.");
        return;
    case 4:
        fn_800CB450("The Game Disc could not be read.  Please\nread the Nintendo GameCube\nInstruction "
                    "Booklet\nfor more information.");
        return;
    }
    fn_800CB450("An unexplained error happened.");
}

void fn_80081D70()  // the disc error messages
{
    OSReport("in pdcem\n");
    fn_801967A8(lbl_803BFF44)->unk60[0] = 0.0f;
    Class_800FBE84 cfg("disccovermsg");
    Class_8008D2AC<0x180> text;  // not used (a compiled-out message?)
    switch (fn_801976B0()) {
    case 5:
        fn_800CB450("An error has occurred.\nTurn the power off and refer to the\nNintendo GameCube "
                    "Instruction\nBooklet for more information.");
        break;
    case 2:
        fn_800CB450("Please insert Samurai Jack: The Shadow \nof Aku Game Disc.");
        break;
    case 1:
        fn_800CB450("The Disc Cover is open. Please close the \nDisc Cover if you want to continue playing \nSamurai "
                    "Jack: The Shadow of Aku.");
        lbl_803BE734 = fn_80192DE8()->unk0;
        break;
    case 3:
        fn_800CB450("This is not the Samurai Jack: The Shadow \nof Aku Game Disc. Please insert \nthe Samurai Jack: The "
                    "Shadow of Aku Game Disc.");
        break;
    case 4:
        fn_800CB450("The Game Disc could not be read.  Please\nread the Nintendo GameCube\nInstruction Booklet "
                    "for\nmore information.");
        break;
    }
}

// Three font names that the original has unreferenced in .rodata after the disc messages (a
// compiled-out debug print's fonts?); like fn_8007B468_name, an unused inline stands in for
// whatever used them.
inline const char* fn_80081D70_font(int i)
{
    if (i == 0) {
        return "fontred";
    }
    if (i == 1) {
        return "fontgreen";
    }
    return "fontblue";
}

void Class_8007B584::fn_80084BB8(const char* level)
{
    g_pMissionTracker->fn_80094B7C(level);
    unk36C = g_pMissionTracker->unk68;
    unk370 = g_pMissionTracker->unk7C;
}

void fn_80084BFC()  // a new set of missions
{
    if (g_pMissionTracker) {
        delete g_pMissionTracker;
    }
    g_pMissionTracker = new Class_80093A94;
}

void fn_80084C3C(float x, float y, float w, float h)
{
    fn_80169340((int)x, (int)y, (int)w, (int)h);
}

int fn_80084C94(Class_8011127C* g)  // deletes a finished effect graph
{
    if ((g->unk24 & 1) != 0) {
        if (g) {
            delete g;
        }
        return 1;
    }
    return 0;
}

void fn_80084CF0(const char* level, const char* spot)
{
    if (!lbl_803BE74C) {
        fn_8008165C();
    }
    lbl_803BE74C->fn_8007C308(level, spot);
}

int fn_80084D3C(const char* level, int toShell)
{
    if (!lbl_803BE74C) {
        fn_8008165C();
    }
    return lbl_803BE74C->fn_80084824(level, toShell);
}

void fn_80084DF4()  // waits for the files to load
{
    while (fn_8013D0B8(0)) {
        if (!fn_80084E54()) {
            fn_80081D70();
        }
        Class_80192DE8* m = fn_80192DE8();
        m->fn_80191084(m->unk0 + 1, 1.0f);
    }
}

int fn_80084E54()  // whether the disc is fine
{
    switch (fn_801976B0()) {
    case 1:
        lbl_803BE734 = fn_80192DE8()->unk0;
        return 0;
    case 0:
        return 1;
    case 5:
        return 0;
    }
    return 0;
}

void fn_80084EB4()  // back to the front end
{
    if (!lbl_803BE74C) {
        fn_8008165C();
    } else {
        lbl_803BE74C->fn_8007ECA4(1);
        lbl_803BE74C->fn_8007C308("levels/frontend_level", "startspot");
    }
}

int fn_80084F04(float dt)
{
    return lbl_803BE74C->fn_8007F538(dt);
}

int fn_80084F28()
{
    return lbl_803BE74C->fn_80080304();
}

void fn_80084F4C()  // deletes the game
{
    if (lbl_803BE74C) {
        lbl_803BE74C->fn_8007ECA4(1);
        if (lbl_803BE74C) {
            delete lbl_803BE74C;
        }
        lbl_803BE74C = 0;
    }
    fn_800D3F48();
}

Class_80192DE8* fn_80084FB4()
{
    return lbl_803BE744;
}

Class_80192DE8* fn_80084FBC()
{
    return lbl_803BE740;
}

Class_80192DE8* fn_80084FC4()
{
    return lbl_803BE748;
}

void fn_80084FCC(float s)
{
    lbl_803BE73C = s;
}

float fn_80084FD4()
{
    return lbl_803BE73C;
}

void fn_80084FDC(float s)
{
    lbl_803BE738 = s;
}

float fn_80084FE4()
{
    return lbl_803BE738;
}

void fn_80084FEC(const char* level, const char* spot)
{
    lbl_803BE74C->fn_8007C308(level, spot);
}

void* fn_80085150(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'levl', a);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
