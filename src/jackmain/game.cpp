#line 2 "c:/ad/jack/src/jackmain/game.cpp"
// The game: it makes the simulation and its schedulers, loads and unloads levels (with the
// resource files they need and the values that persist between them), runs and draws a frame,
// and handles the requests to go to another level, a movie or the front end. The persistant*
// names come from asserts; all other names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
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
#include "elem/bent/unk_8018F7D0.h"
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
extern lua_State* g_luaState;  // the Lua state

class Renderer;
class BoxTreeLeaf;
struct RenderLevelDef;
struct ReadCursor;
class NodeAllocator;
struct NodeGraphDef;
class AABox;

// The renderer (elem/mud/Renderer.cpp)
class Renderer {
public:
    Renderer();
    void initializeRenderer(const RenderLevelDef* level, void* a);  // sets it up
    void renderFrame();  // draws the frame
    void gatherVisible(void* a);  // gathers what is visible
    void shutdown();  // shuts it down
    void fn_80135FF8();
    // User-declared: the game's destructor inlines it, and an implicit one is compiled with the
    // ordinary size limit (cp/decl.c finish_function), which its four vectors exceed. Renderer.cpp
    // emits no copy of it, which Renderer.h's #pragma interface doesn't explain yet.
    ~Renderer() {}

    char unk0[0x74];
    DrawList mSkyOpaque;
    DrawList mSkyTransparent;
    DrawList mOpaque;
    DrawList mTransparent;
};

// The fader (elem/mud/unk_800FE754.cpp)
class Fader {
public:
    virtual void fn_v00(float t, const Vec4& color);  // fades to a color
    virtual void fn_v01();
    virtual const Vec4* fn_v02();  // the color now
    virtual void fn_v03();
    virtual void fn_v04();
    virtual ~Fader();
};
Fader* createFader(TaskManager* mgr);

#include "elem/unk_8014AA04.h"

// The sim's object list (elem/unk_8014A46C.cpp)
class ThingTree {
public:
    ThingTree();
    ~ThingTree() {}
    char unk0[0x68];
};
void updateThingTree(ThingTree* l);  // updates it
unsigned long findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);  // what is in the box (elem/unk_8014928C.cpp)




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
void loadPermanent(const char* name, int a);  // a permanent file
void createTerrainThing(void* collision);
void fn_80143204_inline();

int diskGetStatus();  // the disc state
void fn_80169414();
void setClearColor(const Vec4& color, int a);
void setupScreenProjection();
int fn_8016569C(int a);  // ends the frame
void setViewportRect(int x, int y, int w, int h);  // the viewport
void fn_801691D4(const Vec4& color, int a);
int fn_801692B4();
float* getScreenSizeFloats();  // the screen size
void fn_801697F4(float l, float r, float b, float t, float n, float f);  // the projection
void setViewTransform(const Quat& q, const Vec& p);  // the view
// The view frustum's planes (elem/unk_801697F4.cpp)
struct ClipPlanes {
    Vec4 mPlanes[16];
    int mCount;
};
const ClipPlanes* getViewClipPlanes();

// A contact and the hit that holds it (as in elem/unk_8014928C.cpp)
struct ContactSurface {
    ContactSurface(unsigned long flags) : mFlags(flags), mPush(0.0f, 0.0f, 0.0f), mName(0) {}

    unsigned long mFlags;  // flags
    Vec mPush;  // push
    int mName;
};

struct ContactHit {
    ContactHit() : mSurface(0x8000) {}

    char unk0[0x20];
    ContactSurface mSurface;
};

// What an object under the camera says about itself (Thing::fn_8014A3D4)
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
void saveScreenshot(const char* name);  // saves a screenshot
void fn_8015D568();
void drawLabels();
void fn_8015D060();
void clearLabels();
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch
float randomFloat(float lo, float hi);
int randomInt(unsigned long n);  // a random number below n
void setListener(const Vec& pos, const Quat& rot, const Vec& vel);  // where sounds are heard from
void advancePool(float dt);
void stopMusic(float t);  // fades the music out
extern Vec4 g_blackF;  // black
extern Vec4 g_whiteF;
extern float lbl_803BE95C;  // the far plane
extern int lbl_803BE96C;
extern int g_diskFatalError;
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
    FixedString<0x104> unk0;  // a movie or what to do
    FixedString<0x104> unk104;  // the level
    FixedString<0x104> unk208;  // the start spot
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

class Class_8007B584 : public Class_8007B584_Base, public Task {
public:
    Class_8007B584();
    virtual ~Class_8007B584();
    virtual void update();  // fn_8008015C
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
    Thing* unk20;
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
    Node* unk368;  // the day and night timer
    int unk36C;  // health
    int unk370;  // honor
    int unk374;  // frames in the front end
};

float lbl_803BE730 = 0.0f;
int lbl_803BE734 = 0;  // the frame the disc cover was opened
float lbl_803BE738 = 1.0f;
float lbl_803BE73C = 1.0f;
TaskManager* lbl_803BE740 = 0;  // the main scheduler
TaskManager* lbl_803BE744 = 0;
TaskManager* lbl_803BE748 = 0;
Class_8007B584* lbl_803BE74C = 0;  // the game
int lbl_803BE750 = 0;  // the reset button was down
int lbl_803BE754 = 0;  // the screenshot number
int lbl_803BE758 = 1;
int lbl_803BE75C = 0;
int lbl_803BE760 = 0;
int lbl_803BE764 = 0;
int lbl_803BE768 = 0;
int lbl_803BE76C = 0;

SettingHandle lbl_803BFC88("render/fade out", 1, 0, 2, 0);
SettingHandle lbl_803BFC8C("movie mode", 0, 0, 2, 0);
SettingHandle lbl_803BFC90("play music", 1, 0, 2, 0);
SettingHandle lbl_803BFC94("game Difficulty", 0, 0, 3, 0);
SettingHandle lbl_803BFC98("cycle levels", 0, 0, 2, 0);
SharedVarHandle lbl_803BFC9C("day night timer", 0.0f);
SharedVarHandle lbl_803BFCA0("current day", 0.0f);
SharedVarHandle lbl_803BFCA4("letterbox", 0.0f);
SharedVarHandle lbl_803BFCA8("anamorphic", 0.0f);
SharedVarHandle lbl_803BFCAC("NTSC", 0.0f);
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
FileNameSet lbl_802D06EC;
SettingHandle lbl_803BFCB0("time just flies", 0, 0, 2, 0);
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
TaskManager* fn_80084FB4();
TaskManager* fn_80084FBC();
TaskManager* fn_80084FC4();
void fn_80084BFC();
int fn_80084C94(NodeGraph* g);
void* fn_80085150(const char* name, ResourceSet* a);  // a 'levl' resource

// The files that are always loaded
FileNameSet& fn_8007B3E8()
{
    static FileNameSet files;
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
    if (g_diskFatalError || diskGetStatus() == 5) {
        return;
    }
    int down = OSGetResetButtonState() != 0;
    if (lbl_803BE750 && !down && !lbl_803BED14) {
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        lbl_803BE750 = down;
        getTaskManager();
        OSResetSystem(1, 0, 0);
    } else {
        lbl_803BE750 = (lbl_803BE750 != 0) | (down != 0);
    }
}

// Runs a task again next frame
static inline void fn_8007B584_inline(Task* t)
{
    TaskManager* mgr = t->mManager;
    t->mFrame = mgr->mFrame + 1;
    t->linkBefore((t->mFrame & 63) + mgr->mFrameLists);
}

// Whether a button went down this frame
static inline int fn_80078834_inline(PadState* pad, int i)
{
    int down = pad->mButtons[i] > 0.0f;
    if (down && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

// A rotation by an angle (in radians) about an axis
static inline Quat fn_8007F538_inline(const Vec& axis, float a)
{
    Quat r;
    float l = axis.mX * axis.mX + axis.mY * axis.mY + axis.mZ * axis.mZ;
    if (absValue(l * a) < 1.1754944e-38f) {
        r.set(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float h = a * 0.5f;
        float s = sinf(h);
        s *= fastRsqrt(l);
        r.set(axis * s, cosf(h));
    }
    return r;
}

// Copies a string into a buffer of n bytes, or empties the buffer
static inline void fn_8007F538_inline2(char* dst, const char* src, unsigned long n)
{
    if (src) {
        strlcpy(dst, src, n);
    } else {
        dst[0] = 0;
    }
}

void fn_8007BDA0();

Class_8007B584::Class_8007B584() : Task(0, 0xB)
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
    Sim* sim = new Sim;
    g_sim = sim;
    sim->thingsToDelete = new ThingSet;
    static LimitedVAllocator alloc(0x80000);
    sim->unkBC = (void**)&alloc;
    lbl_803BE740 = new TaskManager(1);
    lbl_803BE744 = new TaskManager(1);
    lbl_803BE748 = new TaskManager(1);
    sim->scheduler = lbl_803BE740;
    lbl_803BE740->mBeforePriority = fn_8007B468;
    setManager(sim->scheduler);
    sim->things = new ThingTree;
    sim->unkFC = 0;
    sim->unk100 = 0;
    unk1C = 0;
    unk134 = 0;
    lbl_803BFCC0 = 0;
    lbl_803BFCBC = 0;
    sim->renderer = (SimRenderer*)new Renderer;
    fn_800D61F4();
    sim->cameraStack = new CameraStack;
    unk24 = new Class_80064364;
    lbl_803BEE8C = new Class_800E0E98;
    sim->fader = createFader(sim->scheduler);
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
    delete g_sim->thingsToDelete;
    g_sim->thingsToDelete = 0;
    if (g_sim->cameraStack) {
        delete g_sim->cameraStack;
    }
    g_sim->cameraStack = 0;
    Renderer* r = (Renderer*)g_sim->renderer;
    if (r) {
        r->shutdown();
        delete r;
    }
    g_sim->renderer = 0;
    if (g_sim->fader) {
        delete g_sim->fader;
    }
    g_sim->fader = 0;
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
    setManager(0);
    g_sim->scheduler = 0;
    delete (ThingTree*)g_sim->things;
    g_sim->things = 0;
    if (g_sim) {
        delete g_sim;
    }
}

void fn_8007BDA0()  // reads the shared node values that persist
{
    lua_State* L = g_luaState;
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
    ELEM_ASSERT(802, persistantBoolValues.size()<30);
    ELEM_ASSERT(803, persistantFloatValues.size()<3);
    ELEM_ASSERT(804, persistantByteValues.size()<5);
}

void Class_8007B584::fn_8007C308(const char* level, const char* spot)
{
    FixedString<0x104> name;  // unused
    Sim* sim = g_sim;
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
        fatalError("can't find a level to go to.");
    }
    for (int i = 0; i < sim->levelGraph->getNodeCount(); i++) {
        Node* n = (Node*)sim->levelGraph->getNode(i)->asGameSaveControl();
        if (n) {
            int same = strcmp((const char*)n + 0x26, sim->unk5C) == 0;
            n->setAttribute(5, same ? 1.0f : 0.0f);
            if (same) {
                n->setAttribute(6, 1.0f);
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
        setClearColor(g_blackF, 3);
        setupScreenProjection();
        fn_8014BA38(0, Size2D(1.0f, 1.0f));
        lbl_803BFCCC->fn_80061BE8();
        lbl_803BFCCC->fn_80062468();
        flushImmediate();
        fn_8016569C(1);
        TaskManager* m = getTaskManager();
        m->advance(m->mFrame + 1, 1.0f);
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

const char* getSharedVarName(const SharedVar* v);  // a shared variable's name

void fn_8007C49C(SharedVar* v)  // keeps a shared variable's value
{
    const char* name = getSharedVarName(v);
    if (persistantFloatValues.find(name) != persistantFloatValues.end()) {
        persistantFloatValues[name] = v->mValue;
    } else if (persistantByteValues.find(name) != persistantByteValues.end()) {
        persistantByteValues[name] = (unsigned char)(int)v->mValue;
    } else if (persistantBoolValues.find(name) != persistantBoolValues.end()) {
        persistantBoolValues[name] = 0.0f < v->mValue;
    }
}

void fn_8007C9B0(SharedVar* v)  // gives a shared variable its kept value
{
    const char* name = getSharedVarName(v);
    if (persistantFloatValues.find(name) != persistantFloatValues.end()) {
        v->set(persistantFloatValues[name]);
    } else if (persistantByteValues.find(name) != persistantByteValues.end()) {
        v->set(persistantByteValues[name]);
    } else if (persistantBoolValues.find(name) != persistantBoolValues.end()) {
        v->set(persistantBoolValues[name]);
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
    FileName base("loading/jack_load_00");
    getPad(lbl_803BFF44)->mRumble[0] = 0.0f;
    int frame = 0;
    while (isLoading(0)) {
        fn_8007B4C0();
        if (!fn_80084E54()) {
            fn_80081D70();
        } else {
            fn_8004E8B8(name, "%s%02d.tif", base.mText, frame);
            jack->fn_800E7DF8(name);
            if (!(getTaskManager()->mFrame & 3)) {
                frame = frame < 14 ? frame + 1 : 0;
            }
            fn_80169414();
            setClearColor(g_blackF, 3);
            setupScreenProjection();
            fn_8014BA38(0, Size2D(1.0f, 1.0f));
            fn_800E7750();
            flushImmediate();
            fn_8016569C(1);
        }
        TaskManager* m = getTaskManager();
        m->advance(m->mFrame + 1, 1.0f);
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
    // getPad.
    FixedString<0x104> name;
    Class_800E7D00* text = new Class_800E7D00(-128.0f, -64.0f, 256.0f, 128.0f, "loading/saving_text.tif", 0);
    Class_800E7D00* jack = new Class_800E7D00(-32.0f, 70.0f, 64.0f, 64.0f, "", 0);
    FixedString<0x104> base("loading/jack_load_00");
    int n = 0;
    int frame = 0;
    int r;
    getPad(lbl_803BFF44)->mRumble[0] = 0.0f;
    while (!lbl_803BFCC4) {
        n++;
        r = fn_800C6C20(&lbl_803BFCC4);
        if (!lbl_803BFCC4) {
            switch (r) {
            case 14:
                fn_8004E8B8(name.mText, "%s%02d.tif", base.mText, frame);
                jack->fn_800E7DF8(name.mText);
                if (n % 4 == 0) {
                    frame = frame < 14 ? frame + 1 : 0;
                }
                fn_80169414();
                setClearColor(g_blackF, 3);
                setupScreenProjection();
                fn_8014BA38(0, Size2D(1.0f, 1.0f));
                fn_800E7750();
                flushImmediate();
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
        ELEM_ASSERT(1064, !"Savegame does not match number of persistant bools");
    }
    if (s->unk104B5 == persistantFloatValues.size()) {
        float* p = s->unk10530;
        for (std::hash_map<const char*, float, std::hash<const char*>, Struct_802D0698_Eq>::iterator it =
                 persistantFloatValues.begin();
             it != persistantFloatValues.end(); ++it) {
            (*it).second = *p++;
        }
    } else if (s->unk104B5) {
        ELEM_ASSERT(1079, !"Savegame does not match number of persistant floats");
    }
    if (s->unk104B6 == persistantByteValues.size()) {
        int i = 0;
        for (std::hash_map<const char*, unsigned char, std::hash<const char*>, Struct_802D0698_Eq>::iterator it =
                 persistantByteValues.begin();
             it != persistantByteValues.end(); ++it) {
            (*it).second = s->unk1053C[i++];
        }
    } else if (s->unk104B6) {
        ELEM_ASSERT(1095, !"Savegame does not match number of persistant bytes");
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
    Sim* sim = g_sim;
    lbl_803BE730 = 0.0f;
    lbl_803BFCC0 = 0;
    if (fn_8007D730_inline(levelName, "levels/movies")) {
        lbl_803BFCC0 = 1;
    }
    *(int*)((char*)unk24 + 0x10) = 3;
    char previous[0x50];
    strcpy(previous, sim->name);
    sim->setName(levelName);
    fn_80169674();
    FileName res(levelName);
    res += ".res";
    unk374 = 0;
    Struct_800C6E18* save = fn_800C6E18(lbl_803BE6E4);
    if (strcmp(sim->name, "levels/frontend_level") == 0) {
        unk34C = 1;
        save->unk3C = -1;
    } else {
        unk34C = 0;
    }
    FileNameSet files(fn_8007B3E8());
    files.insert(res);
    if (strcmp(levelName, "levels/aku_boss_1") == 0) {
        files.insert(FileName("characters/aku_dragon_new.res"));
        files.insert(FileName("characters/aku_piranha_new.res"));
        files.insert(FileName("characters/aku_blob.res"));
        files.insert(FileName("characters/aku_legs_new.res"));
        files.insert(FileName("characters/aku_minion.res"));
        fn_8006C2DC("aku_legs_new");
        fn_8006C2DC("aku_piranha_new");
        fn_8006C2DC("aku_blob");
        fn_8006C2DC("aku_dragon_new");
        fn_8006C2DC("aku_minion");
    }
    if (strstr(sim->name, "hub")) {
        files.insert(FileName("heavenly_light.res"));
    }
    FileName player;
    fn_8004E8B8(player.mText, "characters/%s.res", lbl_802D06FC.unk4);
    const char* jack;
    if (unk34C) {
        files.insert(FileName("front/frontend.res"));
        files.erase(player);
        files.erase(FileName("characters/jack3_shirtless.res"));
        files.insert(FileName("characters/frontend_jack.res"));
        jack = "characters/menu_chicken.res";
    } else {
        files.insert(player);
        jack = "characters/jack3_shirtless.res";
    }
    files.insert(FileName(jack));
    setPermanentFiles(files, 0);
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
        ELEM_ASSERT_MSG(1250, level, msg);
    }
    ((Renderer*)sim->renderer)->initializeRenderer((const RenderLevelDef*)level, (void*)3000);
    sim->unkFC = (int)fn_800CD3C0();
    sim->unk100 = (int)fn_800EC88C();
    sim->levelGraph = new NodeGraph(sim->scheduler, 4);
    if (fn_800C3BB0(save, levelName, sim->levelGraph, (const RenderLevelDef*)level)) {
        fn_8007D34C(save);
    } else {
        int graphLoaded;
        {
            CellList cells;
            CellId id;
            id = g_noCell;
            if (id.isValid()) {
                cells.pushBack(id);
            }
            graphLoaded = sim->levelGraph->init((const NodeGraphDef*)((const char*)level + level->unk4 + 4), 0,
                                                cells, 0, (NodeAllocator*)sim->unkB8);
        }
        ELEM_ASSERT(1279, graphLoaded);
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
    Node* timer = sim->levelGraph->findNamedNode("dayNightTimer");
    if (timer) {
        unk368 = (Node*)timer->asTimer();
    } else {
        unk368 = 0;
    }
    if (unk368) {
        float t = lbl_803BFC9C.get();
        float* range = unk368->mAttributes;
        unk368->setAttribute(6, t * (range[1] - range[0]) + range[0]);
        unk368->setAttribute(3, 0.0f);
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
    for (i = 0; i < sim->levelGraph->getNodeCount();) {
        GameStateNode* gs = (GameStateNode*)sim->levelGraph->getNode(i)->asGameState();
        if (gs) {
            i++;
            for (int j = 0; j < 10; j++) {
                fn_8007C9B0((SharedVar*)gs->getVariable(j));
            }
        } else {
            Node* n = (Node*)sim->levelGraph->getNode(i++)->asLatch();
            if (n) {
                fn_8007C9B0(*(SharedVar**)((char*)n + 0x20));
            }
        }
    }
    ((Renderer*)sim->renderer)->fn_80135FF8();
    ELEM_ASSERT(1409, level->collisionSection || asCutScene);
    createTerrainThing(level->collisionSection);
    unk20 = (Thing*)fn_800A495C();
    if (asCutScene) {
        unk134 = 1;
        sim->fader->fn_v00(0.0f, g_blackF);
    } else {
        unk134 = 0;
        Struct_800683D4_Params* species = fn_8006C2DC(unk34C ? "menu_chicken" : lbl_802D06FC.unk4);
        if (!species) {
            fatalError("Can't find player species \"%s\"", lbl_802D06FC.unk4);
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
            fatalError("Can't create player of species \"%s\"", lbl_802D06FC.unk4);
        }
        sim->playerThing = unk1C;
        sim->playerCritter = unk1C;
        lbl_803BEE8C->fn_800E1B30();
        unk20->zoneChanged((LevelCell*)unk1C, 0);
        lbl_803BFCD0 = new Class_800034C0(sim);
        lbl_803BFCD0->unk24 = unk1C;
        if (!g_sim->activateNode(spot) && !g_sim->activateNode("startspot")) {
            static Struct_802CF954 start;
            start.unk0.set(0.0f, 0.0f, 0.0f);
            start.unkC.set(0.0f, 0.0f, 0.0f, 1.0f);
            start.unk1C = 0;
            sim->requests->mPlayerStart = (int)&start;
            sim->fader->fn_v00(0.0f, g_blackF);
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
        unk1C->handleMessage(&m);
        Struct_8007D730_Msg m2(0x14, save->unk34);
        unk1C->handleMessage(&m2);
        if (!lbl_803BEB98 && !unk34C) {
            lbl_803BEB98 = new Class_80088784(unk1C);
        }
        if (lbl_803BEB98) {
            lbl_803BEB98->fn_80088784(save->unk3C);
            lbl_803BEB98->fn_800889CC(save->unk40);
            lbl_803BEB98->unkC = save->unk44;
        }
        Struct_8007D730_Msg m3(0x2C);
        unk1C->handleMessage(&m3);
    }
    SimRequests* req = sim->requests;
    req->unk0 = 0;
    req->unk14 = 0;
    if (sim->levelGraph) {
        sim->levelGraph->updateNodegraph();
    }
    for (std::vector<EffectGraph*>::iterator g = sim->fxGraphs.begin(); g != sim->fxGraphs.end(); g++) {
        ((NodeGraph*)*g)->updateNodegraph();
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
    // stopMusic.
    Sim* sim = g_sim;
    if (!sim->levelGraph) {
        return;
    }
    const char* level = sim->name;
    if (unk1C && strcmp(level, "levels/frontend_level") != 0) {
        fn_800BF078(unk1C);
    }
    if (fn_800D622C()->unk30) {
        fn_800D622C()->fn_800D4CC8();
    }
    stopAllSounds();
    stopMusic(0.0f);
    getPad(lbl_803BFF44)->mRumble[0] = 0.0f;
    if (strcmp(level, "levels/frontend_level") != 0) {
        Struct_800C6E18* s = fn_800C6E18(lbl_803BE6E4);
        if (unk1C) {
            s->unk24 = unk1C->unk22C;
            s->unk28 = (int)unk1C->unk230;
        }
        s->unk1066E = g_pMissionTracker->fn_80095E78();
        for (int i = 0; i < sim->levelGraph->getNodeCount(); i++) {
            GameStateNode* gs = (GameStateNode*)sim->levelGraph->getNode(i)->asGameState();
            if (gs) {
                for (int j = 0; j < 10; j++) {
                    fn_8007C49C((SharedVar*)gs->getVariable(j));
                }
            } else {
                Node* n = (Node*)sim->levelGraph->getNode(i)->asLatch();
                if (n) {
                    fn_8007C49C(*(SharedVar**)((char*)n + 0x20));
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
            unk1C->handleMessage(&m);
            s->unk2C = a;
            s->unk30 = b;
            int c = 0;
            int e = 0;
            Struct_8007ECA4_Msg m2(0x13, &c, &e);
            unk1C->handleMessage(&m2);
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
    for (std::vector<EffectGraph*>::iterator g = sim->fxGraphs.begin(); g != sim->fxGraphs.end(); g++) {
        if (*g) {
            delete (NodeGraph*)*g;
        }
    }
    sim->fxGraphs.erase(sim->fxGraphs.begin(), sim->fxGraphs.end());
    if (sim->levelGraph) {
        delete sim->levelGraph;
    }
    sim->levelGraph = 0;
    unk368 = 0;
    sim->thingsToDelete->deleteAll();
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
    ((Renderer*)sim->renderer)->shutdown();
    if (lbl_803BEE8C) {
        lbl_803BEE8C->fn_800E722C(0, 0.0f);
        lbl_803BEE8C->fn_800E722C(1, 0.0f);
        lbl_803BEE8C->unk2C8 = 1;
    }
}

void fn_8007F348(float aspect, const float* size)  // a viewport of that shape in the screen
{
    if (size[0] == size[1] * aspect) {
        setViewportRect(0, 0, (int)size[0], (int)size[1]);
    } else {
        setViewportRect(0, 0, (int)size[0], (int)size[1]);
        fn_801691D4(g_blackF, 3);
        if (size[0] > size[1] * aspect) {
            float w = (int)floor(size[1] * aspect + 0.5);
            setViewportRect((int)((size[0] - w) * 0.5f), 0, (int)w, (int)size[1]);
        } else {
            float h = (int)floor(size[0] / aspect + 0.5);
            setViewportRect(0, (int)((size[1] - h) * 0.5f), (int)size[0], (int)h);
        }
    }
}

// A compiled-out timer bar: the original keeps each phase's colour (built, never used) and its
// name, an unreferenced string in .rodata at that point ("Advance Camera", "Setup Frame", "Render")
static inline void fn_8007F538_timer(const char* name, const Vec4& colour) {}

int Class_8007B584::fn_8007F538(float dt)
{
    // NON-MATCHING: the original calls Quat::__aml where ours inlines it; ours calls __ml
    // where the original inlines it; 242 of 787 instructions differ (ours has 10 more), starting
    // before the call to fn_80169414.
    Sim* sim = g_sim;
    fn_80169414();
    if (fn_801692B4()) {
        return 0;
    }
    Size2D screen(*(const Size2D*)getScreenSizeFloats());
    Class_800F5AE0* cam = (Class_800F5AE0*)sim->cameraStack->top();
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
        static SettingHandle animated("enable animated textures", 1, 0, 2, 0);
        if (animated.getValue()) {
            GameShader::advanceTime(dt);
        }
    }
    {
        Vec4 c2(0.0f, 0.5f, 0.0f, 1.0f);
        fn_8007F538_timer("Setup Frame", c2);
    }
    float fov = cam ? cam->fn_800F5BF0() * 0.017453292f : 1.0471976f;
    float t = tanf(fov * 0.5f);
    Size2D a(1.0f, 1.0f);
    float tv = t * (screen.mHeight / screen.mWidth) * (a.mWidth / a.mHeight);
    fn_801697F4(-t, t, -tv, tv, 0.11f, lbl_803BE95C);
    if (cam && cam->mZone) {
        Vec eye = cam->fn_800F59E4();
        float sx, sy;
        getShake(&sx, &sy);
        Quat q = cam->getRotation();
        if (sx != 0.0f || sy != 0.0f) {
            q *= fn_8007F538_inline(q.getXAxis(), randomFloat(-sx, sx));
            q = q * fn_8007F538_inline(q.getZAxis(), randomFloat(-sy, sy));
        }
        setViewTransform(Quat(0.70710677f, 0.0f, 0.0f, 0.70710677f) * q.inverse(), -eye);
        *(ClipPlanes*)&sim->unk114 = *getViewClipPlanes();
        Struct_8014A3D4 best;
        best.unkC = g_whiteF;
        best.unk2C = 1;
        best.unk2D = 0;
        best.unk0 = 0;
        best.unk4 = 0.0f;
        best.unk8 = 0.0f;
        BoxTreeLeafVector found(0);
        AABox box(cam->fn_800F59E4(), cam->fn_800F59E4());
        findThingsInBox((BoxTree*)sim->things, box, found);
        for (unsigned long i = 0; i < found.size(); i++) {
            Thing* o = (Thing*)found[i];
            Struct_8014A3D4 info;
            ContactHit h;
            if (o->testContact((int)cam, (void*)tempPtr(cam->fn_800F59E4()), 0x20, &h)) {
                if (o->fn_8014A3D4(&info)) {
                    best = info;
                }
            }
        }
        ((Renderer*)sim->renderer)->gatherVisible(cam->mZone);
    } else {
        ((Renderer*)sim->renderer)->gatherVisible(0);
    }
    {
        Vec4 c3(0.0f, 1.0f, 0.0f, 1.0f);
        fn_8007F538_timer("Render", c3);
    }
    ((Renderer*)sim->renderer)->renderFrame();
    if (!unk34C) {
        fn_8015D568();
        drawLabels();
    }
    setupScreenProjection();
    fn_8014BA38(0, Size2D(1.0f, 1.0f));
    Size2D sz = getScreenSize();
    SharedVarHandle showUi("game_camera_show_ui");
    if (unk360) {
        lbl_803BFCC8->fn_80099770();
    } else {
        if (unk35C || (!unk134 && sim->cameraStack->topIsUsable()) || showUi.get() != 0.0f || unk340 ||
            unk350) {
            lbl_803BEE8C->fn_800E6FA0();
        }
    }
    if (unk34C) {
        fn_8007AF7C();
    }
    fn_800D622C()->fn_800D6288();
    if (lbl_803BFC88.getValue()) {
        const Vec4* c = sim->fader->fn_v02();
        if (c->mW != 0.0f) {
            setImmediateMaterial(*c, 0, 0.0f, 0, 0);
            addRect(sz.mWidth * -0.5f - 3.0f, sz.mHeight * -0.5f - 3.0f, sz.mWidth + 6.0f, sz.mHeight + 6.0f);
            flushImmediate();
        }
    }
    if (!lbl_803BFC8C.getValue()) {
        unk24->fn_80064424();
    }
    if (unk28) {
        Size2D z = getScreenSize();
        float x = z.mWidth * 0.5;
        float y = z.mHeight * 0.5;
        setImmediateMaterial(Vec4(0.0f, 0.0f, 0.0f, 0.75f), 0, 0.0f, 0xC0000, 0);
        addRect(-x, -y, x + x, y + y);
        setupScreenProjection();
        fn_8014BA38(0, Size2D(1.0f, 1.0f));
        ConfigTable cfg("frontend");
        FixedString<0xFC> key;
        char name[0x100];
        fn_8007F538_inline2(name, "pulled_controller", 0x100);
        FixedString<0xFC> msg;
        fn_8007F538_inline2(msg.mText, cfg.getString(name, name), 0x100);
        fn_8006211C(key.mText, "gc_%s", name);
        fn_8007F538_inline2(msg.mText, cfg.getString(key.mText, msg.mText), 0x100);
        lbl_803BEE8C->fn_800E553C(msg.mText);
    }
    if (!fn_80084E54()) {
        fn_80081D70();
    }
    if (lbl_803BFC8C.getValue() && (lbl_803BE758 = lbl_803BE758 != 1) != 0) {
        FixedString<0xC> shot;
        fn_8006211C(shot.mText, "frame%05d.tga", lbl_803BE754++);
        saveScreenshot(shot.mText);
    }
    lbl_803BFA44++;
    return fn_8016569C(1);
}

void Class_8007B584::update()  // advances the time of day
{
    // NON-MATCHING: the original calls fn_8007B4C0 where ours inlines it; ours calls
    // OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; 43 of 146
    // instructions differ (ours has 40 more), starting before the call to advancePool.
    Sim* sim = g_sim;
    float len;
    if (lbl_803BFCB0.getValue()) {
        len = 10.0f;
    } else {
        len = 600.0f;
    }
    float step = (1.0f / 60.0f) / len;
    lbl_803BFC9C.set(lbl_803BFC9C.get() + step);
    if (1.0f <= lbl_803BFC9C.get()) {
        lbl_803BFC9C.set(lbl_803BFC9C.get() - 1.0f);
        lbl_803BFCA0.set(lbl_803BFCA0.get() + 1.0f);
    }
    Node* g = unk368;
    if (g) {
        float t = lbl_803BFC9C.get();
        float* range = unk368->mAttributes;
        g->setAttribute(6, t * (range[1] - range[0]) + range[0]);
    }
    advancePool(getManager()->mScaledFrameTime);
    Vec pos(0.0f, 0.0f, 0.0f);
    Thing* p = (Thing*)g_sim->playerThing;
    if (p) {
        pos = p->getCenter();
    }
    updateThingTree((ThingTree*)sim->things);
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
    Sim* sim = g_sim;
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
    SimRequests* req = g_sim->requests;
    PadState* pad = getPad(lbl_803BFF44);
    if (!pad->mConnected) {
        pauseAllSounds();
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
            req->mLevelRequest = (int)&next;
        }
    }
    const Vec4* fade = g_sim->fader->fn_v02();
    if (unk34C && !unk28) {
        unk374++;
        if (fn_80078834()) {
            unk374 = 0;
        }
    } else if (!unk34C && !unk28 && !unk360 && lbl_803BFC88.getValue() && fade->mW < 0.1f &&
               fn_80078834_inline(pad, 7)) {
        getPad(lbl_803BFF44)->mRumble[0] = 0.0f;
        SharedVarHandle showUi("game_camera_show_ui");
        if (!unk35C && !unk340 && !unk360 && !fn_800D622C()->unk30 &&
            ((!unk134 && sim->cameraStack->topIsUsable()) || showUi.get() != 0.0f)) {
            fn_800D622C()->fn_800D4CC8();
            unk360 = 1;
            lbl_803BFCC8->fn_8009786C();
        }
    } else if (unk35C) {
        if (fn_80078834_inline(pad, 1)) {
            resumeAllSounds();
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
                if (fn_80078834_inline(getPad(i), 7)) {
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
            pauseAllSounds();
            return 0;
        case 2: {
            unk360 = 0;
            lbl_803BFCC8->fn_8009971C();
            lbl_803BEE8C->unk2C8 = 0;
            static Struct_802CF974 quit;
            quit.unk0 = "";
            quit.unk104 = "levels/frontend_level";
            req->mLevelRequest = (int)&quit;
            for (int i = 5; i != 0; i--) {
                fn_80169414();
                setClearColor(g_blackF, 3);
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
        req->mLevelRequest = (int)&end;
    }
    } else {
        if (unk28) {
            for (int i = 0; i < 4; i++) {
                if (fn_80078834_inline(getPad(i), 7)) {
                    lbl_803BFF44 = i;
                    unk28 = 0;
                }
            }
            if (unk28) {
                return 0;
            }
            resumeAllSounds();
        }
    }
    if (req->unk4) {
        req->unk4 = 0;
        fn_8007ECA4(1);
        fn_8007C308(0, 0);
    }
    Struct_802CF974* to = (Struct_802CF974*)req->mLevelRequest;
    if (to) {
        const char* what = to->unk104.mText;
        const char* where = to->unk208.mText;
        const char* level = 0;
        if (strcmp(what, "levels/movies/game_outro") == 0) {
            g_pMissionTracker->fn_80096164(g_pMissionTracker->unk4CF0, 1);
        }
        if (strcmp(what, "roll_credits") == 0) {
            g_pMissionTracker->fn_80096164(g_pMissionTracker->unk4CF0, 1);
            fn_8007ECA4(0);
            fn_80169674();
            {
                FileNameSet none;
                setPermanentFiles(none, 0);
                fn_8007CF1C();
                packDefaultPool();
                if (lbl_803BEE8C) {
                    delete lbl_803BEE8C;
                }
                lbl_803BEE8C = 0;
                req->mLevelRequest = 0;
            }
            return 8;
        }
        const char* movie = 0;
        const char* name = to->unk0.mText;
        if (strncmp(name, "movies", 6) == 0) {
            name = 0;
            movie = to->unk0.mText;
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
                    level = sim->name;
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
                    FileNameSet none;
                    setPermanentFiles(none, 0);
                    fn_8007CF1C();
                    packDefaultPool();
                    if (lbl_803BEE8C) {
                        delete lbl_803BEE8C;
                    }
                    fn_800E5238(movie);
                    FileNameSet files(fn_8007B3E8());
                    setPermanentFiles(files, 0);
                    fn_8007CF1C();
                    lbl_803BEE8C = new Class_800E0E98;
                }
            }
            return 10;
        }
    }
    fn_8015D060();
    clearLabels();
    TaskManager* m = fn_80084FC4();
    g_sim->scheduler = m;
    m->advance(m->mFrame + 1, 1.0f);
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
        TaskManager* s = fn_80084FBC();
        g_sim->scheduler = s;
        s->advance(s->mFrame + 1, slow);
    }
    if (0.0f < slow2) {
        TaskManager* s = fn_80084FB4();
        g_sim->scheduler = s;
        s->advance(s->mFrame + 1, slow2);
    }
    g_sim->scheduler = fn_80084FBC();
    Class_800F5AE0* cam = (Class_800F5AE0*)sim->cameraStack->top();
    Quat rot;
    Vec pos;
    if (cam) {
        cam->fn_800F5BF8(pos, rot);
    } else {
        pos.mX = 0.0f;
        pos.mY = 0.0f;
        pos.mZ = 0.0f;
        rot.set(0.0f, 0.0f, 0.0f, 1.0f);
    }
    setListener(pos, rot, Vec(0.0f, 0.0f, 0.0f));
    bool rumble = 0.0f < lbl_802D0F00.unk8;
    enableRumble(rumble, 1);
    if (rumble) {
        float a, b;
        getRumble(&a, &b);
    } else {
        pad->mRumble[0] = 0.0f;
    }
    fn_8018FD38(pos);
    sim->fxGraphs.erase(std::remove_if(sim->fxGraphs.begin(), sim->fxGraphs.end(), (int (*)(EffectGraph*))fn_80084C94),
                        sim->fxGraphs.end());
    if (sim->objectsToDelete.begin() != sim->objectsToDelete.end()) {
        std::vector<void*> dead(sim->objectsToDelete);
        sim->objectsToDelete.erase(sim->objectsToDelete.begin(), sim->objectsToDelete.end());
        for (std::vector<void*>::iterator it = dead.begin(); it != dead.end(); it++) {
            if (*it) {
                delete (Thing*)*it;
            }
        }
    }
    if (!lbl_803BFC98.getValue()) {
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
    int i = randomInt(65);
    static Struct_802CF974 cycle;
    cycle.unk208 = "";
    cycle.unk104 = *(levels + i);
    req->mLevelRequest = (int)&cycle;
    return 0;
}

void fn_8008165C()  // makes the game
{
    FixedString<0x104> name;  // unused: only its constructor's store is left
    FileNameSet& files = fn_8007B3E8();
    files.clear();
    loadPermanent("front/loading.res", 1);
    loadPermanent("interface.res", 1);
    files.insert(FileName("fx.res"));
    files.insert(FileName("fx_textures.res"));
    files.insert(FileName("front/advtally.res"));
    files.insert(FileName("front/pausemenu.res"));
    files.insert(FileName("boss_meter.res"));
    files.insert(FileName("commonhud.res"));
    files.insert(FileName("armor/village_armor.res"));
    files.insert(FileName("armor/grove_armor.res"));
    files.insert(FileName("armor/cave_armor.res"));
    files.insert(FileName("armor/city_armor.res"));
    files.insert(FileName("health/health_1.res"));
    files.insert(FileName("health/health_2.res"));
    files.insert(FileName("health/health_3.res"));
    files.insert(FileName("health/health_4.res"));
    files.insert(FileName("zen/zen_1.res"));
    files.insert(FileName("zen/zen_2.res"));
    files.insert(FileName("zen/zen_3.res"));
    files.insert(FileName("zen/zen_4.res"));
    files.insert(FileName("system.res"));
    files.insert(FileName("powerups.res"));
    setPermanentFiles(files, 0);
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
    getPad(lbl_803BFF44)->mRumble[0] = 0.0f;
    int s = diskGetStatus();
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
        lbl_803BE734 = getTaskManager()->mFrame;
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
    getPad(lbl_803BFF44)->mRumble[0] = 0.0f;
    ConfigTable cfg("disccovermsg");
    FixedString<0x180> text;  // not used (a compiled-out message?)
    switch (diskGetStatus()) {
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
        lbl_803BE734 = getTaskManager()->mFrame;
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
    setViewportRect((int)x, (int)y, (int)w, (int)h);
}

int fn_80084C94(NodeGraph* g)  // deletes a finished effect graph
{
    if ((g->mFlags & 1) != 0) {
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
    while (isLoading(0)) {
        if (!fn_80084E54()) {
            fn_80081D70();
        }
        TaskManager* m = getTaskManager();
        m->advance(m->mFrame + 1, 1.0f);
    }
}

int fn_80084E54()  // whether the disc is fine
{
    switch (diskGetStatus()) {
    case 1:
        lbl_803BE734 = getTaskManager()->mFrame;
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

TaskManager* fn_80084FB4()
{
    return lbl_803BE744;
}

TaskManager* fn_80084FBC()
{
    return lbl_803BE740;
}

TaskManager* fn_80084FC4()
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

void* fn_80085150(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('l', 'e', 'v', 'l'), a);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
