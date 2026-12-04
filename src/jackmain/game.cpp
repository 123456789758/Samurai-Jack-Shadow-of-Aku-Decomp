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
#include "elem/bent/pad.h"
#include "elem/bent/vecmath.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/scratch.h"
#include "elem/bent/boxtree.h"
#include "elem/bent/rumble.h"
#include "elem/bent/vallocator.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/sharedvar.h"
#include "elem/mud/shared.h"
#include "elem/mud/resourcemanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/nodes.h"
#include "elem/mud/gameshader.h"
#include "elem/mud/renderlists.h"
#include "elem/twig/restype.h"
#include "elem/settings.h"
#include "elem/sound.h"
#include "elem/collisionhit.h"
#include "elem/unk_nodealloc.h"
#include "elem/fixedstring.h"
#include "game/screenpicture.h"
#include "game/camera.h"
#include "jackmain/critter.h"
#include "jackmain/game.h"
#include "jackmain/dynmusic.h"
#include "jackmain/options.h"
#include "jackmain/pausemenu.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegame.h"
#include "jackmain/spawnManager.h"
#include "jackmain/overlays.h"
#include "jackmain/interaction.h"
#include "jackmain/timertask.h"
#include "elem/screen.h"
#include "jackmain/ui.h"
#include "game/aicookie.h"
#include "elem/unk_basicstring.h"

// The scheduler priorities' names. The original has them unreferenced in .rodata right after the
// bone names, before the first function's constants: string literals of an unused inline are
// emitted where it is parsed (a switch would also leave a jump table, which the original doesn't
// have). What really used them is unknown (a compiled-out debug print per priority, like
// beforePriority's colour?); this inline stands in for it.
inline const char* schedulerName(int priority)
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

class Game;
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
extern lua_State* g_luaState;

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

    /* 0x00 */ char unk0[0x74];
    /* 0x74 */ DrawList mSkyOpaque;
    /* 0x84 */ DrawList mSkyTransparent;
    /* 0x94 */ DrawList mOpaque;
    /* 0xA4 */ DrawList mTransparent;
};

// The fader (elem/mud/fader.cpp)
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

#include "elem/thingset.h"

// The sim's object list (elem/thing.cpp)
class ThingTree {
public:
    ThingTree();
    ~ThingTree() {}
    /* 0x00 */ char unk0[0x68];
};
void updateThingTree(ThingTree* l);  // updates it
unsigned long findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);  // what is in the box (elem/thing.cpp)




// The debug menu and cheats (jackmain/debugmenu.cpp)
class MenuStack;
class DebugCamera;
class CheatWatcher {
public:
    CheatWatcher();
    ~CheatWatcher();
    void update(int game, float timeStep);
    void drawMenu();
    /* 0x00 */ int mStep;  // the step of the sequence
    /* 0x04 */ int mSequence;
    /* 0x08 */ float mSinceStep;  // time since the last step
    /* 0x0C */ int unkC;
    /* 0x10 */ int mMenuState;  // 0 off, 1 the debug camera, 2 open, 3 closing
    /* 0x14 */ MenuStack* mPages;  // the open pages
    /* 0x18 */ DebugCamera* mDebugCamera;  // while it is flown
};

// The memory card menu (jackmain/cardmenu.cpp)
class CardMenu {
public:
    CardMenu();
    void openCardPage(int changed);
    int updateCardPage();
    void close();
    void draw();
    /* 0x00 */ char unk0[0x172C];
};
extern int g_cardMenuChoice;  // what was chosen




extern int g_slotChosen;

CritterRespawner* getCritterRespawner();  // the sleeping characters (jackmain/critterspawner.cpp)
void deleteSpawner(CritterRespawner* s);
void deleteSpecies();
void readGunTypes();
void readSpecies();
void listKindNames();
void registerCritterGenerator();
void fn_8009627C();
void endSpecialModes(Critter* player);
CritterController* newPlayerController();  // the player's controller
void* newFollowCamera();
void showTextMessage(const char* msg);  // shows a message
void reloadFrontendTextures();  // reloads the front end's textures
void returnToMainPage();  // back to the front end's main page
int updateFrontEnd();   // moves through the front end
void drawFrontend();  // draws the front end
void loadPermanent(const char* name, int a);  // a permanent file
void createTerrainThing(void* collision);

int diskGetStatus();  // the disc state
void beginRenderFrame();
void setClearColor(const Vec4& color, int a);
void setupScreenProjection();
int endFrame(int a);  // ends the frame
void setViewportRect(int x, int y, int w, int h);  // the viewport
void fn_801691D4(const Vec4& color, int a);
int isGameOver();
float* getScreenSizeFloats();  // the screen size
void setFrustum(float l, float r, float b, float t, float n, float f);  // the projection
void setViewTransform(const Quat& q, const Vec& p);  // the view
// The view frustum's planes (elem/projection.cpp)
struct ClipPlanes {
    /* 0x000 */ Vec4 mPlanes[16];
    /* 0x100 */ int mCount;
};
const ClipPlanes* getViewClipPlanes();

// What an object under the camera says about itself (Thing::getDebugInfo)
struct LookInfo {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ Vec4 mColor;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ unsigned char unk2C;
    /* 0x2D */ unsigned char unk2D;
};
void freeTextureObjects();
void saveScreenshot(const char* name);  // saves a screenshot
void drawQueuedLines();
void drawLabels();
void ageQueuedLines();
void clearLabels();
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a textured rectangle
void flushImmediate();  // draws the batch
float randomFloat(float lo, float hi);
int randomInt(unsigned long n);  // a random number below n
void setListener(const Vec& pos, const Quat& rot, const Vec& vel);  // where sounds are heard from
void advancePool(float timeStep);
void stopMusic(float t);  // fades the music out
extern Vec4 g_blackF;  // black
extern Vec4 g_whiteF;
extern float g_farPlane;
extern int lbl_803BE96C;
extern int g_diskFatalError;
extern int g_cardBusy;
extern int g_playerPad;
extern int g_crittersSetUp;
extern int g_levelFrames;  // frames
inline void formatFilePath(char* buf, const char* fmt, ...);
inline void formatText(char* buf, const char* fmt, ...);

// Where the player starts when there's no start spot
struct DefaultStart {
    DefaultStart() : mCell(-1) {}
    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Quat mRotation;
    /* 0x1C */ short mCell;
};

// A request to go somewhere (the sim requests' mLevelRequest)
struct GotoRequest {
    /* 0x000 */ FixedString<0x104> mMovie;  // a movie or what to do
    /* 0x104 */ FixedString<0x104> mLevel;
    /* 0x208 */ FixedString<0x104> mStartSpot;
};

// A string hash map key's equality
struct CStrEqual {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) == 0; }
};

// What the rest of the game asks the game for
class GameInterface {
public:
    virtual Critter* getPlayer() = 0;
};

class Game : public GameInterface, public Task {
public:
    Game();
    virtual ~Game();
    virtual void update();  // fn_8008015C
    virtual Critter* getPlayer();
    void gotoLevel(const char* level, const char* spot);  // goes to a level
    void loadLevel(const char* level, const char* spot, int asCutScene);  // loads a level
    void unloadLevel(int save);  // unloads the level
    int drawFrame(float timeStep);  // draws a frame
    int runFrame();  // runs a frame
    int playCutScene(const char* level, int toShell);
    int isNameSet(const char* s);  // whether a name is set
    void startLevelMissions(const char* level);

    /* 0x01C */ Critter* mPlayer;
    /* 0x020 */ Thing* mCamera;
    /* 0x024 */ CheatWatcher* mDebugMenu;
    /* 0x028 */ int mPadPulled;  // the controller is pulled out
    /* 0x02C */ float mWaitFrames;  // frames to wait
    /* 0x030 */ char unk30[0x104];
    /* 0x134 */ int mCutScene;
    /* 0x138 */ char mAfterMovie[0x104];  // what to do after it
    /* 0x23C */ char mSpotAfterMovie[0x104];
    /* 0x340 */ int mMissionTally;
    /* 0x344 */ const char* mNextLevel;  // where to go after it
    /* 0x348 */ const char* mTallyLevel;
    /* 0x34C */ int mInFrontEnd;  // the front end
    /* 0x350 */ int unk350;
    /* 0x354 */ int unk354;
    /* 0x358 */ int unk358;
    /* 0x35C */ int mPaused;
    /* 0x360 */ int mInPauseMenu;
    /* 0x364 */ float unk364;
    /* 0x368 */ Node* mDayNightTimer;  // the day and night timer
    /* 0x36C */ int mHealth;
    /* 0x370 */ int mHonor;
    /* 0x374 */ int mFrontEndFrames;  // frames in the front end
};

float g_farthestCritterDistance = 0.0f;
int g_discOpenFrame = 0;  // the frame the disc cover was opened
float g_difficultySpeed = 1.0f;
float g_gameSpeed = 1.0f;
TaskManager* g_mainScheduler = 0;
TaskManager* g_gameScheduler = 0;
TaskManager* g_effectScheduler = 0;
Game* g_game = 0;
int g_resetWasDown = 0;  // the reset button was down
int g_screenshotNumber = 0;
int g_movieModeSkipFrame = 1;
int g_cycleLevelsFrame = 0;
int lbl_803BE760 = 0;
int lbl_803BE764 = 0;
int lbl_803BE768 = 0;
int lbl_803BE76C = 0;

SettingHandle g_renderFadeOut("render/fade out", 1, 0, 2, 0);
SettingHandle g_movieMode("movie mode", 0, 0, 2, 0);
SettingHandle lbl_803BFC90("play music", 1, 0, 2, 0);
SettingHandle g_gameDifficulty("game Difficulty", 0, 0, 3, 0);
SettingHandle g_cycleLevels("cycle levels", 0, 0, 2, 0);
SharedVarHandle g_dayNightTimer("day night timer", 0.0f);
SharedVarHandle g_currentDay("current day", 0.0f);
SharedVarHandle lbl_803BFCA4("letterbox", 0.0f);
SharedVarHandle lbl_803BFCA8("anamorphic", 0.0f);
SharedVarHandle lbl_803BFCAC("NTSC", 0.0f);
DynamicMusic g_dynamicMusic;  // the music
// Not in the original as such: something before the end of the file needed these maps' destructor,
// which instantiates hashtable::~hashtable then and defers clear() (a non-inline template) to the
// end, so the destructor calls clear() and is small enough to be inlined in the static destruction.
// Instantiated only at the end of the file, clear() gets inlined into it, and the implicit
// hash_map destructor goes over the size limit of synthesized functions. Which use it was is
// unknown; an unused inline that destroys them does the same (not a constructor: that changes the
// static initialization).
inline void remakeFloatMap(std::hash_map<const char*, float, std::hash<const char*>, CStrEqual>* a,
                               std::hash_map<const char*, unsigned char, std::hash<const char*>, CStrEqual>* b,
                               std::hash_map<const char*, bool, std::hash<const char*>, CStrEqual>* c)
{
    delete a;
    delete b;
    delete c;
}

std::hash_map<const char*, float, std::hash<const char*>, CStrEqual> persistantFloatValues;  // the default constructor (100 buckets); (100) swaps two registers
std::hash_map<const char*, unsigned char, std::hash<const char*>, CStrEqual> persistantByteValues(100);
std::hash_map<const char*, bool, std::hash<const char*>, CStrEqual> persistantBoolValues(100);
FileNameSet lbl_802D06EC;
SettingHandle g_timeJustFlies("time just flies", 0, 0, 2, 0);
MissionTracker* g_pMissionTracker;  // the missions
int lbl_803BFCB8;
int lbl_803BFCBC;
int g_movieLevel;
int g_saved;
PauseMenu* g_pauseMenu;
CardMenu* g_cardMenu;  // the memory card menu
GameArgs g_gameArgs;  // what main() set up

void showDiscError();
int isDiscOK();
void makeGame();
TaskManager* getGameScheduler();
TaskManager* getMainScheduler();
TaskManager* getEffectScheduler();
void newMissions();
int deleteFinishedGraph(NodeGraph* g);
void* findLevelResource(const char* name, ResourceSet* set);  // a 'levl' resource

// 0x8007B3E8
// The files that are always loaded
FileNameSet& alwaysLoadedFiles()
{
    static FileNameSet files;
    return files;
}

// 0x8007B468
static void beforePriority(int priority)  // before each priority's tasks
{
    // The colour is built and never used (a compiled-out debug draw). Case 9 keeps its compare
    // with no branch: its body was only removed late (by flow, after the jump passes); the dead
    // store stands in for whatever it was.
    switch (priority) {
    case 2: {
        Vec4 color(0.5f, 1.0f, 0.0f, 1.0f);
        break;
    }
    case 6:
        break;
    case 9:
        priority = 0;
        break;
    }
}

// 0x8007B4C0
void checkReset()  // resets the console when the reset button goes up
{
    if (g_diskFatalError || diskGetStatus() == 5) {
        return;
    }
    int down = OSGetResetButtonState() != 0;
    if (g_resetWasDown && !down && !g_cardBusy) {
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        g_resetWasDown = down;
        getTaskManager();
        OSResetSystem(1, 0, 0);
    } else {
        g_resetWasDown = (g_resetWasDown != 0) | (down != 0);
    }
}

// Runs a task again next frame
static inline void scheduleTask(Task* task)
{
    TaskManager* mgr = task->mManager;
    task->mFrame = mgr->mFrame + 1;
    task->linkBefore((task->mFrame & 63) + mgr->mFrameLists);
}

// Whether a button went down this frame
static inline int pressedButton(PadState* pad, int i)
{
    int down = pad->mButtons[i] > 0.0f;
    if (down && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

// A rotation by an angle (in radians) about an axis
static inline Quat axisRotation(const Vec& axis, float angle)
{
    Quat rot;
    float lenSq = axis.mX * axis.mX + axis.mY * axis.mY + axis.mZ * axis.mZ;
    if (absValue(lenSq * angle) < 1.1754944e-38f) {
        rot.set(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float half = angle * 0.5f;
        float sine = sinf(half);
        sine *= fastRsqrt(lenSq);
        rot.set(axis * sine, cosf(half));
    }
    return rot;
}

// Copies a string into a buffer of n bytes, or empties the buffer
static inline void copyString(char* dst, const char* src, unsigned long size)
{
    if (src) {
        strlcpy(dst, src, size);
    } else {
        dst[0] = 0;
    }
}

void readPersistentValues();

// 0x8007B584
Game::Game() : Task(0, 0xB)
{
    mCamera = 0;
    mPadPulled = 0;
    unk30[0] = 0;
    mAfterMovie[0] = 0;
    mSpotAfterMovie[0] = 0;
    mMissionTally = 0;
    mInFrontEnd = 0;
    unk350 = 0;
    unk354 = 1;
    unk358 = 0;
    mPaused = 0;
    mInPauseMenu = 0;
    mDayNightTimer = 0;
    mHealth = 1;
    mHonor = 1;
    mWaitFrames = 1.0f;
    unk364 = 1.0f;
    Sim* sim = new Sim;
    g_sim = sim;
    sim->thingsToDelete = new ThingSet;
    static LimitedVAllocator alloc(0x80000);
    sim->mEffectAllocator = (void**)&alloc;
    g_mainScheduler = new TaskManager(1);
    g_gameScheduler = new TaskManager(1);
    g_effectScheduler = new TaskManager(1);
    sim->scheduler = g_mainScheduler;
    g_mainScheduler->mBeforePriority = beforePriority;
    setManager(sim->scheduler);
    sim->things = new ThingTree;
    sim->mRespawner = 0;
    sim->mCookies = 0;
    mPlayer = 0;
    mCutScene = 0;
    g_movieLevel = 0;
    lbl_803BFCBC = 0;
    sim->renderer = (SimRenderer*)new Renderer;
    makeOverlays();
    sim->cameraStack = new CameraStack;
    mDebugMenu = new CheatWatcher;
    g_hud = new Hud;
    sim->fader = createFader(sim->scheduler);
    fn_8009627C();
    newMissions();
    g_pauseMenu = new PauseMenu;
    g_cardMenu = new CardMenu;
    g_spawnManager = new SpawnManager;
    scheduleTask(this);
    readPersistentValues();
}

// 0x8007B9E4
Game::~Game()
{
    // NON-MATCHING: 40 of 242 instructions differ (ours has 3 more), starting before the call to
    // _M_erase.
    if (g_hud) {
        delete g_hud;
    }
    if (mDebugMenu) {
        delete mDebugMenu;
    }
    if (mCamera) {
        delete mCamera;
    }
    mCamera = 0;
    delete g_sim->thingsToDelete;
    g_sim->thingsToDelete = 0;
    if (g_sim->cameraStack) {
        delete g_sim->cameraStack;
    }
    g_sim->cameraStack = 0;
    Renderer* renderer = (Renderer*)g_sim->renderer;
    if (renderer) {
        renderer->shutdown();
        delete renderer;
    }
    g_sim->renderer = 0;
    if (g_sim->fader) {
        delete g_sim->fader;
    }
    g_sim->fader = 0;
    if (g_mainScheduler) {
        delete g_mainScheduler;
    }
    g_mainScheduler = 0;
    if (g_gameScheduler) {
        delete g_gameScheduler;
    }
    g_gameScheduler = 0;
    if (g_spawnManager) {
        delete g_spawnManager;
    }
    if (g_effectScheduler) {
        delete g_effectScheduler;
    }
    g_effectScheduler = 0;
    setManager(0);
    g_sim->scheduler = 0;
    delete (ThingTree*)g_sim->things;
    g_sim->things = 0;
    if (g_sim) {
        delete g_sim;
    }
}

// 0x8007BDA0
void readPersistentValues()  // reads the shared node values that persist
{
    lua_State* L = g_luaState;
    lua_pushstring(L, "sharednodes");
    lua_gettable(L, -10001);
    lua_pushstring(L, "bytes");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        unsigned char value = (unsigned char)(int)lua_tonumber(L, -1);
        persistantByteValues[name] = value;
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
        float value = lua_tonumber(L, -1);
        persistantFloatValues[name] = value;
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
        bool value = 0.0f < lua_tonumber(L, -1);
        persistantBoolValues[name] = value;
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
    ELEM_ASSERT(802, persistantBoolValues.size()<30);
    ELEM_ASSERT(803, persistantFloatValues.size()<3);
    ELEM_ASSERT(804, persistantByteValues.size()<5);
}

// 0x8007C308
void Game::gotoLevel(const char* level, const char* spot)
{
    FixedString<0x104> name;  // unused
    Sim* sim = g_sim;
    if (isNameSet(level)) {
        loadLevel(level, spot, 0);
    } else if (isNameSet(0)) {
        loadLevel(0, 0, 0);
    } else if (isNameSet("levels/frontend_level")) {
        loadLevel("levels/frontend_level", 0, 0);
    } else if (isNameSet("levels/village/village_1")) {
        loadLevel("levels/village/village_1", 0, 0);
    } else if (isNameSet("levels/test/mavor")) {
        loadLevel("levels/test/mavor", 0, 0);
    } else {
        fatalError("can't find a level to go to.");
    }
    for (int i = 0; i < sim->levelGraph->getNodeCount(); i++) {
        GameSaveControlNode* node = (GameSaveControlNode*)sim->levelGraph->getNode(i)->asGameSaveControl();
        if (node) {
            int same = strcmp(node->mLevelName, sim->mLevelName) == 0;
            node->setAttribute(5, same ? 1.0f : 0.0f);
            if (same) {
                node->setAttribute(6, 1.0f);
            }
        }
    }
}

// 0x8008481C
Critter* Game::getPlayer()
{
    return mPlayer;
}

// 0x80084824
int Game::playCutScene(const char* level, int toShell)
{
    if (isNameSet(level)) {
        if (toShell) {
            copyString(mAfterMovie, "return-to-shell", 0x104);
        } else {
            copyString(mAfterMovie, "", 0x104);
        }
        loadLevel(level, 0, 1);
        return 1;
    }
    return 0;
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
    buf[0x103] = 0;
}

int runCardMenu(int unused);

// 0x80084978
int askCardChanged(int arg)  // the memory card changed: asks what to do
{
    g_cardMenu->openCardPage(1);
    int result = runCardMenu(arg);
    g_cardMenu->close();
    return result;
}

// 0x800849C4
int askNoCard(int arg)  // no memory card: asks what to do
{
    g_cardMenu->openCardPage(0);
    int result = runCardMenu(arg);
    g_cardMenu->close();
    return result;
}

// 0x80084A10
int runCardMenu(int unused)  // runs the memory card menu until something is chosen
{
    while (!g_cardMenuChoice) {
        beginRenderFrame();
        setClearColor(g_blackF, 3);
        setupScreenProjection();
        begin2D(0, Size2D(1.0f, 1.0f));
        g_cardMenu->updateCardPage();
        g_cardMenu->draw();
        flushImmediate();
        endFrame(1);
        TaskManager* manager = getTaskManager();
        manager->advance(manager->mFrame + 1, 1.0f);
    }
    return g_cardMenuChoice;
}

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x100, fmt, args);
    va_end(args);
    buf[0xFF] = 0;
}

// 0x80084B74
int Game::isNameSet(const char* str)
{
    int set = 0;
    if (str && strlen(str)) {
        set = 1;
    }
    return set;
}

const char* getSharedVarName(const SharedVar* v);  // a shared variable's name

// 0x8007C49C
void keepSharedVar(SharedVar* sharedVar)  // keeps a shared variable's value
{
    const char* name = getSharedVarName(sharedVar);
    if (persistantFloatValues.find(name) != persistantFloatValues.end()) {
        persistantFloatValues[name] = sharedVar->mValue;
    } else if (persistantByteValues.find(name) != persistantByteValues.end()) {
        persistantByteValues[name] = (unsigned char)(int)sharedVar->mValue;
    } else if (persistantBoolValues.find(name) != persistantBoolValues.end()) {
        persistantBoolValues[name] = 0.0f < sharedVar->mValue;
    }
}

// 0x8007C9B0
void restoreSharedVar(SharedVar* sharedVar)  // gives a shared variable its kept value
{
    const char* name = getSharedVarName(sharedVar);
    if (persistantFloatValues.find(name) != persistantFloatValues.end()) {
        sharedVar->set(persistantFloatValues[name]);
    } else if (persistantByteValues.find(name) != persistantByteValues.end()) {
        sharedVar->set(persistantByteValues[name]);
    } else if (persistantBoolValues.find(name) != persistantBoolValues.end()) {
        sharedVar->set(persistantBoolValues[name]);
    }
}

// 0x8007CF1C
void showLoadingScreen()  // shows the loading screen until the files are loaded
{
    // NON-MATCHING: the original calls checkReset where ours inlines it; ours calls
    // OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; 70 of 175
    // instructions differ (ours has 39 more), starting before the call to __builtin_new.
    char name[0x108];
    name[0] = 0;
    ScreenPicture* text = new ScreenPicture(-128.0f, -64.0f, 256.0f, 128.0f, "loading/loading_text.tif", 0);
    ScreenPicture* jack = new ScreenPicture(-32.0f, 70.0f, 64.0f, 64.0f, "", 0);
    FileName base("loading/jack_load_00");
    getPad(g_playerPad)->mRumble[0] = 0.0f;
    int frame = 0;
    while (isLoading(0)) {
        checkReset();
        if (!isDiscOK()) {
            showDiscError();
        } else {
            formatFilePath(name, "%s%02d.tif", base.mText, frame);
            jack->setTexture(name);
            if (!(getTaskManager()->mFrame & 3)) {
                frame = frame < 14 ? frame + 1 : 0;
            }
            beginRenderFrame();
            setClearColor(g_blackF, 3);
            setupScreenProjection();
            begin2D(0, Size2D(1.0f, 1.0f));
            drawPictures();
            flushImmediate();
            endFrame(1);
        }
        TaskManager* manager = getTaskManager();
        manager->advance(manager->mFrame + 1, 1.0f);
    }
    jack->hide();
    text->hide();
    if (text) {
        delete text;
    }
    if (jack) {
        delete jack;
    }
}

// 0x8007D13C
int showSavingScreen()  // shows the saving screen until it is saved
{
    // NON-MATCHING: 16 of 132 instructions differ (ours has 3 fewer), starting before the call to
    // getPad.
    FixedString<0x104> name;
    ScreenPicture* text = new ScreenPicture(-128.0f, -64.0f, 256.0f, 128.0f, "loading/saving_text.tif", 0);
    ScreenPicture* jack = new ScreenPicture(-32.0f, 70.0f, 64.0f, 64.0f, "", 0);
    FixedString<0x104> base("loading/jack_load_00");
    int frames = 0;
    int frame = 0;
    int result;
    getPad(g_playerPad)->mRumble[0] = 0.0f;
    while (!g_saved) {
        frames++;
        result = getSaveProgress(&g_saved);
        if (!g_saved) {
            switch (result) {
            case 14:
                formatFilePath(name.mText, "%s%02d.tif", base.mText, frame);
                jack->setTexture(name.mText);
                if (frames % 4 == 0) {
                    frame = frame < 14 ? frame + 1 : 0;
                }
                beginRenderFrame();
                setClearColor(g_blackF, 3);
                setupScreenProjection();
                begin2D(0, Size2D(1.0f, 1.0f));
                drawPictures();
                flushImmediate();
                endFrame(1);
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
                g_saved = 1;
                break;
            }
        }
    }
    jack->hide();
    text->hide();
    return result;
}

// 0x8007D34C
void restorePersistentValues(SaveSlot* slot)  // gives the persistant values their saved values
{
    // NON-MATCHING: 31 of 253 instructions differ (ours has 4 more), starting before the call to
    // _M_skip_to_next.
    if (slot->mBoolCount == persistantBoolValues.size()) {
        int* values = slot->mPersistentValues;
        for (std::hash_map<const char*, bool, std::hash<const char*>, CStrEqual>::iterator it =
                 persistantBoolValues.begin();
             it != persistantBoolValues.end(); ++it) {
            (*it).second = *values++;
        }
    } else if (slot->mBoolCount) {
        ELEM_ASSERT(1064, !"Savegame does not match number of persistant bools");
    }
    if (slot->mFloatCount == persistantFloatValues.size()) {
        float* values = slot->mFloatValues;
        for (std::hash_map<const char*, float, std::hash<const char*>, CStrEqual>::iterator it =
                 persistantFloatValues.begin();
             it != persistantFloatValues.end(); ++it) {
            (*it).second = *values++;
        }
    } else if (slot->mFloatCount) {
        ELEM_ASSERT(1079, !"Savegame does not match number of persistant floats");
    }
    if (slot->mByteCount == persistantByteValues.size()) {
        int i = 0;
        for (std::hash_map<const char*, unsigned char, std::hash<const char*>, CStrEqual>::iterator it =
                 persistantByteValues.begin();
             it != persistantByteValues.end(); ++it) {
            (*it).second = slot->mByteValues[i++];
        }
    } else if (slot->mByteCount) {
        ELEM_ASSERT(1095, !"Savegame does not match number of persistant bytes");
    }
}

// A mission's tally screen: where to go after it
struct TallyDestination {
    /* 0x00 */ const char* mTallyLevel;
    /* 0x04 */ const char* mStartSpot;
    /* 0x08 */ const char* mLevel;
};

// A self-relative pointer (1: none)
template <class T>
struct RelPtr {
    T* get() const { return (T*)((const char*)this + mOffset); }
    T* getOrNull() const { return mOffset == 1 ? 0 : get(); }
    operator T*() const { return getOrNull(); }
    /* 0x00 */ int mOffset;
};

// A level resource
struct LevelResource {
    /* 0x00 */ RelPtr<void> collisionSection;
    /* 0x04 */ int mGraphOffset;  // the level's node graph (self-relative)
};

// The messages that read and set the player's state
struct PlayerStateMessage {
    PlayerStateMessage(int type) : mType(type), unk4(0) {}
    PlayerStateMessage(int type, int v) : mType(type), unk4(0), mValue(v), unkC(0) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mValue;
    /* 0x0C */ int unkC;
};

// A question to the player (0x11: its throwing stars and their most, 0x13: its arrows and their most)
struct PlayerQuestion {
    PlayerQuestion(int type, int* answer1, int* answer2) : mType(type), unk4(0), unk8(0), mAnswer1(answer1), mAnswer2(answer2) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int* mAnswer1;
    /* 0x10 */ int* mAnswer2;
};

// Whether a name starts with a prefix
static inline int startsWith(const char* str, const char* prefix)
{
    return strncmp(str, prefix, strlen(prefix)) == 0;
}

// 0x8007D730
void Game::loadLevel(const char* levelName, const char* spot, int asCutScene)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; an if/else is laid out the
    // other way round; 261 of 1373 instructions differ (ours has 10 fewer), starting before the
    // call to __builtin_new.
    if (!g_hud) {
        g_hud = new Hud;
    }
    if (strcmp(levelName, "after_credits") == 0) {
        levelName = "levels/frontend_level";
    }
    g_crittersSetUp = 0;
    g_levelFrames = 0;
    g_gameArgs.mStartSpot = spot;
    Sim* sim = g_sim;
    g_farthestCritterDistance = 0.0f;
    g_movieLevel = 0;
    if (startsWith(levelName, "levels/movies")) {
        g_movieLevel = 1;
    }
    mDebugMenu->mMenuState = 3;
    char previous[0x50];
    strcpy(previous, sim->name);
    sim->setName(levelName);
    freeTextureObjects();
    FileName res(levelName);
    res += ".res";
    mFrontEndFrames = 0;
    SaveSlot* save = getSaveSlot(g_slotChosen);
    if (strcmp(sim->name, "levels/frontend_level") == 0) {
        mInFrontEnd = 1;
        save->mArmor = -1;
    } else {
        mInFrontEnd = 0;
    }
    FileNameSet files(alwaysLoadedFiles());
    files.insert(res);
    if (strcmp(levelName, "levels/aku_boss_1") == 0) {
        files.insert(FileName("characters/aku_dragon_new.res"));
        files.insert(FileName("characters/aku_piranha_new.res"));
        files.insert(FileName("characters/aku_blob.res"));
        files.insert(FileName("characters/aku_legs_new.res"));
        files.insert(FileName("characters/aku_minion.res"));
        loadSpecies("aku_legs_new");
        loadSpecies("aku_piranha_new");
        loadSpecies("aku_blob");
        loadSpecies("aku_dragon_new");
        loadSpecies("aku_minion");
    }
    if (strstr(sim->name, "hub")) {
        files.insert(FileName("heavenly_light.res"));
    }
    FileName player;
    formatFilePath(player.mText, "characters/%s.res", g_gameArgs.mPlayerSpecies);
    const char* jack;
    if (mInFrontEnd) {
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
    showLoadingScreen();
    if (!mInFrontEnd) {
        if (g_hud) {
            g_hud->loadTextures();
        }
    } else {
        reloadFrontendTextures();
        returnToMainPage();
    }
    const LevelResource* level = (const LevelResource*)findLevelResource(levelName, 0);
    if (!level) {
        char msg[0x100];
        msg[0] = 0;
        formatText(msg, "Can't find level %s", levelName);
        ELEM_ASSERT_MSG(1250, level, msg);
    }
    ((Renderer*)sim->renderer)->initializeRenderer((const RenderLevelDef*)level, (void*)3000);
    sim->mRespawner = (int)getCritterRespawner();
    sim->mCookies = (int)newCookieSet();
    sim->levelGraph = new NodeGraph(sim->scheduler, 4);
    if (restoreLevelState(save, levelName, sim->levelGraph, (const RenderLevelDef*)level)) {
        restorePersistentValues(save);
    } else {
        int graphLoaded;
        {
            CellList cells;
            CellId id;
            id = g_noCell;
            if (id.isValid()) {
                cells.pushBack(id);
            }
            graphLoaded = sim->levelGraph->init((const NodeGraphDef*)((const char*)level + level->mGraphOffset + 4), 0,
                                                cells, 0, (NodeAllocator*)sim->mLevelAllocator);
        }
        ELEM_ASSERT(1279, graphLoaded);
        if (strcmp(previous, "levels/frontend_level") == 0) {
            restorePersistentValues(save);
        }
    }
    for (std::hash_map<const char*, bool, std::hash<const char*>, CStrEqual>::iterator it = persistantBoolValues.begin();
         it != persistantBoolValues.end(); ++it) {
    }
    for (std::hash_map<const char*, float, std::hash<const char*>, CStrEqual>::iterator it = persistantFloatValues.begin();
         it != persistantFloatValues.end(); ++it) {
    }
    for (std::hash_map<const char*, unsigned char, std::hash<const char*>, CStrEqual>::iterator it = persistantByteValues.begin();
         it != persistantByteValues.end(); ++it) {
    }
    Node* timer = sim->levelGraph->findNamedNode("dayNightTimer");
    if (timer) {
        mDayNightTimer = (Node*)timer->asTimer();
    } else {
        mDayNightTimer = 0;
    }
    if (mDayNightTimer) {
        float time = g_dayNightTimer.get();
        float* range = mDayNightTimer->mAttributes;
        mDayNightTimer->setAttribute(6, time * (range[1] - range[0]) + range[0]);
        mDayNightTimer->setAttribute(3, 0.0f);
    }
    TallyDestination tallies[18] = {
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
        if (strcasecmp(levelName, tallies[i].mTallyLevel) == 0) {
            g_hud->showTotals();
            mMissionTally = 1;
            mNextLevel = tallies[i].mStartSpot;
            mTallyLevel = (*(tallies + i)).mLevel;
            break;
        }
    }
    if (i == 18) {
        g_hud->mTotalsShown = 0;
        checkpoint(g_slotChosen, spot, levelName);
        mMissionTally = 0;
    }
    int world;
    if (!startsWith(levelName, "levels/grove")) {
        if (startsWith(levelName, "levels/city")) {
        world = 2;
    } else {
        world = 0;
    }
    } else {
        world = 1;
    }
    g_hud->mWorld = world;
    for (i = 0; i < sim->levelGraph->getNodeCount();) {
        GameStateNode* gameState = (GameStateNode*)sim->levelGraph->getNode(i)->asGameState();
        if (gameState) {
            i++;
            for (int latch = 0; latch < 10; latch++) {
                restoreSharedVar((SharedVar*)gameState->getVariable(latch));
            }
        } else {
            LatchNode* node = (LatchNode*)sim->levelGraph->getNode(i++)->asLatch();
            if (node) {
                restoreSharedVar(node->mVariable);
            }
        }
    }
    ((Renderer*)sim->renderer)->fn_80135FF8();
    ELEM_ASSERT(1409, level->collisionSection || asCutScene);
    createTerrainThing(level->collisionSection);
    mCamera = (Thing*)newFollowCamera();
    if (asCutScene) {
        mCutScene = 1;
        sim->fader->fn_v00(0.0f, g_blackF);
    } else {
        mCutScene = 0;
        Species* species = loadSpecies(mInFrontEnd ? "menu_chicken" : g_gameArgs.mPlayerSpecies);
        if (!species) {
            fatalError("Can't find player species \"%s\"", g_gameArgs.mPlayerSpecies);
        }
        species->mShowFeatures |= 0x1000000;
        CritterDesc desc;
        desc.mSpecies = species;
        if (mInFrontEnd) {
            desc.mController = 0;
            newPlayerController();
        } else {
            desc.mController = newPlayerController();
        }
        mPlayer = desc.make(0);
        if (!mPlayer || !mPlayer->mAnimPlayer) {
            fatalError("Can't create player of species \"%s\"", g_gameArgs.mPlayerSpecies);
        }
        sim->playerThing = mPlayer;
        sim->playerCritter = mPlayer;
        g_hud->loadTextures();
        mCamera->zoneChanged((LevelCell*)mPlayer, 0);
        g_playerInteraction = new PlayerInteraction(sim);
        g_playerInteraction->mPlayer = mPlayer;
        if (!g_sim->activateNode(spot) && !g_sim->activateNode("startspot")) {
            static DefaultStart start;
            start.mPosition.set(0.0f, 0.0f, 0.0f);
            start.mRotation.set(0.0f, 0.0f, 0.0f, 1.0f);
            start.mCell = 0;
            sim->requests->mPlayerStart = &start;
            sim->fader->fn_v00(0.0f, g_blackF);
        }
    }
    if (mPlayer) {
        if (save->mHealth > 0) {
            mPlayer->setHealth(save->mHealth);
        }
        if (save->mHonor > 0) {
            mPlayer->mHonor = save->mHonor;
        }
        PlayerStateMessage starsMsg(0x12, save->mStars);
        mPlayer->handleMessage(&starsMsg);
        PlayerStateMessage arrowsMsg(0x14, save->mArrows);
        mPlayer->handleMessage(&arrowsMsg);
        if (!g_jackArmor && !mInFrontEnd) {
            g_jackArmor = new JackArmor(mPlayer);
        }
        if (g_jackArmor) {
            g_jackArmor->putOn(save->mArmor);
            g_jackArmor->setLevel(save->mArmorLevel);
            g_jackArmor->mHits = save->mArmorHits;
        }
        PlayerStateMessage noControl(0x2C);
        mPlayer->handleMessage(&noControl);
    }
    SimRequests* req = sim->requests;
    req->unk0 = 0;
    req->mWalkTarget = 0;
    if (sim->levelGraph) {
        sim->levelGraph->updateNodegraph();
    }
    for (std::vector<EffectGraph*>::iterator g = sim->fxGraphs.begin(); g != sim->fxGraphs.end(); g++) {
        ((NodeGraph*)*g)->updateNodegraph();
    }
    lbl_803BE96C = 1;
    if (!mMissionTally) {
        startLevelMissions(levelName);
    }
    Hud* hud = g_hud;
    hud->setHealth(mHealth);
    hud->setHonor(mHonor);
    hud->showCounters();
    g_dynamicMusic.startLevelMusic(levelName);
    if (mPlayer && strcmp(levelName, "levels/village/village_1") == 0) {
        mPlayer->resetHonor();
    }
}

// 0x8007ECA4
void Game::unloadLevel(int save)
{
    // NON-MATCHING: 23 of 425 instructions differ (ours has 3 fewer), starting before the call to
    // stopMusic.
    Sim* sim = g_sim;
    if (!sim->levelGraph) {
        return;
    }
    const char* level = sim->name;
    if (mPlayer && strcmp(level, "levels/frontend_level") != 0) {
        endSpecialModes(mPlayer);
    }
    if (getOverlays()->mRunning) {
        getOverlays()->stopAll();
    }
    stopAllSounds();
    stopMusic(0.0f);
    getPad(g_playerPad)->mRumble[0] = 0.0f;
    if (strcmp(level, "levels/frontend_level") != 0) {
        SaveSlot* slot = getSaveSlot(g_slotChosen);
        if (mPlayer) {
            slot->mHealth = mPlayer->mHealth;
            slot->mHonor = (int)mPlayer->mHonor;
        }
        slot->mPercentComplete = g_pMissionTracker->getPercentComplete();
        for (int i = 0; i < sim->levelGraph->getNodeCount(); i++) {
            GameStateNode* gameState = (GameStateNode*)sim->levelGraph->getNode(i)->asGameState();
            if (gameState) {
                for (int latch = 0; latch < 10; latch++) {
                    keepSharedVar((SharedVar*)gameState->getVariable(latch));
                }
            } else {
                LatchNode* node = (LatchNode*)sim->levelGraph->getNode(i)->asLatch();
                if (node) {
                    keepSharedVar(node->mVariable);
                }
            }
        }
        {
            int* values = slot->mPersistentValues;
            for (std::hash_map<const char*, bool, std::hash<const char*>, CStrEqual>::iterator it = persistantBoolValues.begin();
                 it != persistantBoolValues.end(); ++it) {
                *values++ = (*it).second;
            }
        }
        slot->mBoolCount = persistantBoolValues.size();
        {
            float* values = slot->mFloatValues;
            for (std::hash_map<const char*, float, std::hash<const char*>, CStrEqual>::iterator it = persistantFloatValues.begin();
                 it != persistantFloatValues.end(); ++it) {
                *values++ = (*it).second;
            }
        }
        slot->mFloatCount = persistantFloatValues.size();
        {
            int i = 0;
            for (std::hash_map<const char*, unsigned char, std::hash<const char*>, CStrEqual>::iterator it = persistantByteValues.begin();
                 it != persistantByteValues.end(); ++it) {
                slot->mByteValues[i++] = (*it).second;
            }
        }
        slot->mByteCount = persistantByteValues.size();
        if (mPlayer) {
            int stars;
            int maxStars;
            PlayerQuestion starsQuery(0x11, &stars, &maxStars);
            mPlayer->handleMessage(&starsQuery);
            slot->mStars = stars;
            slot->mMaxStars = maxStars;
            int arrows = 0;
            int maxArrows = 0;
            PlayerQuestion arrowsQuery(0x13, &arrows, &maxArrows);
            mPlayer->handleMessage(&arrowsQuery);
            slot->mArrows = arrows;
            slot->mMaxArrows = maxArrows;
        }
        if (g_jackArmor) {
            slot->mArmor = g_jackArmor->mArmorType;
            slot->mArmorLevel = g_jackArmor->mLevel;
            slot->mArmorHits = g_jackArmor->mHits;
        } else {
            slot->mArmor = -1;
        }
        g_pMissionTracker->writeToSave(slot);
        saveLevelState(slot, level, sim->levelGraph);
    }
    if (g_spawnManager) {
        g_spawnManager->forgetAll();
    }
    if (mCamera) {
        delete mCamera;
    }
    mCamera = 0;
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
    mDayNightTimer = 0;
    sim->thingsToDelete->deleteAll();
    mPlayer = 0;
    sim->playerCritter = 0;
    sim->playerThing = 0;
    if (g_playerInteraction) {
        delete g_playerInteraction;
    }
    g_playerInteraction = 0;
    deleteSpawner((CritterRespawner*)sim->mRespawner);
    sim->mRespawner = 0;
    deleteCookieSet((AICookieSet*)sim->mCookies);
    sim->mCookies = 0;
    ((Renderer*)sim->renderer)->shutdown();
    if (g_hud) {
        g_hud->setBossMeter(0, 0.0f);
        g_hud->setBossMeter(1, 0.0f);
        g_hud->mShown = 1;
    }
}

// 0x8007F348
void viewportOfShape(float aspect, const float* size)  // a viewport of that shape in the screen
{
    if (size[0] == size[1] * aspect) {
        setViewportRect(0, 0, (int)size[0], (int)size[1]);
    } else {
        setViewportRect(0, 0, (int)size[0], (int)size[1]);
        fn_801691D4(g_blackF, 3);
        if (size[0] > size[1] * aspect) {
            float width = (int)floor(size[1] * aspect + 0.5);
            setViewportRect((int)((size[0] - width) * 0.5f), 0, (int)width, (int)size[1]);
        } else {
            float height = (int)floor(size[0] / aspect + 0.5);
            setViewportRect(0, (int)((size[1] - height) * 0.5f), (int)size[0], (int)height);
        }
    }
}

// A compiled-out timer bar: the original keeps each phase's colour (built, never used) and its
// name, an unreferenced string in .rodata at that point ("Advance Camera", "Setup Frame", "Render")
static inline void timerLabel(const char* name, const Vec4& colour) {}

// 0x8007F538
int Game::drawFrame(float timeStep)
{
    // NON-MATCHING: the original calls Quat::__aml where ours inlines it; ours calls __ml
    // where the original inlines it; 242 of 787 instructions differ (ours has 10 more), starting
    // before the call to beginRenderFrame.
    Sim* sim = g_sim;
    beginRenderFrame();
    if (isGameOver()) {
        return 0;
    }
    Size2D screen(*(const Size2D*)getScreenSizeFloats());
    Camera* cam = (Camera*)sim->cameraStack->top();
    if (!mPadPulled && mWaitFrames == 0.0f) {
        Vec4 cyan(0.0f, 1.0f, 1.0f, 1.0f);
        timerLabel("Advance Camera", cyan);
        if (cam) {
            cam->updateCamera(timeStep);
        }
        Camera* other = (Camera*)mCamera;
        if (other && other != cam) {
            other->updateCamera(timeStep);
        }
        static SettingHandle animated("enable animated textures", 1, 0, 2, 0);
        if (animated.getValue()) {
            GameShader::advanceTime(timeStep);
        }
    }
    {
        Vec4 green(0.0f, 0.5f, 0.0f, 1.0f);
        timerLabel("Setup Frame", green);
    }
    float fov = cam ? cam->getFov() * 0.017453292f : 1.0471976f;
    float tanHalf = tanf(fov * 0.5f);
    Size2D aspect(1.0f, 1.0f);
    float tanV = tanHalf * (screen.mHeight / screen.mWidth) * (aspect.mWidth / aspect.mHeight);
    setFrustum(-tanHalf, tanHalf, -tanV, tanV, 0.11f, g_farPlane);
    if (cam && cam->mZone) {
        Vec eye = cam->getEye();
        float shakeX, shakeY;
        getShake(&shakeX, &shakeY);
        Quat rot = cam->getRotation();
        if (shakeX != 0.0f || shakeY != 0.0f) {
            rot *= axisRotation(rot.getXAxis(), randomFloat(-shakeX, shakeX));
            rot = rot * axisRotation(rot.getZAxis(), randomFloat(-shakeY, shakeY));
        }
        setViewTransform(Quat(0.70710677f, 0.0f, 0.0f, 0.70710677f) * rot.inverse(), -eye);
        *(ClipPlanes*)&sim->mClipPlanes = *getViewClipPlanes();
        LookInfo best;
        best.mColor = g_whiteF;
        best.unk2C = 1;
        best.unk2D = 0;
        best.unk0 = 0;
        best.unk4 = 0.0f;
        best.unk8 = 0.0f;
        BoxTreeLeafVector found(0);
        AABox box(cam->getEye(), cam->getEye());
        findThingsInBox((BoxTree*)sim->things, box, found);
        for (unsigned long i = 0; i < found.size(); i++) {
            Thing* thing = (Thing*)found[i];
            LookInfo info;
            CollisionHit hit;
            if (thing->testContact((int)cam, (void*)tempPtr(cam->getEye()), 0x20, &hit)) {
                if (thing->getDebugInfo(&info)) {
                    best = info;
                }
            }
        }
        ((Renderer*)sim->renderer)->gatherVisible(cam->mZone);
    } else {
        ((Renderer*)sim->renderer)->gatherVisible(0);
    }
    {
        Vec4 green2(0.0f, 1.0f, 0.0f, 1.0f);
        timerLabel("Render", green2);
    }
    ((Renderer*)sim->renderer)->renderFrame();
    if (!mInFrontEnd) {
        drawQueuedLines();
        drawLabels();
    }
    setupScreenProjection();
    begin2D(0, Size2D(1.0f, 1.0f));
    Size2D size = getScreenSize();
    SharedVarHandle showUi("game_camera_show_ui");
    if (mInPauseMenu) {
        g_pauseMenu->draw();
    } else {
        if (mPaused || (!mCutScene && sim->cameraStack->topIsUsable()) || showUi.get() != 0.0f || mMissionTally ||
            unk350) {
            g_hud->draw();
        }
    }
    if (mInFrontEnd) {
        drawFrontend();
    }
    getOverlays()->draw();
    if (g_renderFadeOut.getValue()) {
        const Vec4* fade = sim->fader->fn_v02();
        if (fade->mW != 0.0f) {
            setImmediateMaterial(*fade, 0, 0.0f, 0, 0);
            addRect(size.mWidth * -0.5f - 3.0f, size.mHeight * -0.5f - 3.0f, size.mWidth + 6.0f, size.mHeight + 6.0f);
            flushImmediate();
        }
    }
    if (!g_movieMode.getValue()) {
        mDebugMenu->drawMenu();
    }
    if (mPadPulled) {
        Size2D size2 = getScreenSize();
        float halfWidth = size2.mWidth * 0.5;
        float halfHeight = size2.mHeight * 0.5;
        setImmediateMaterial(Vec4(0.0f, 0.0f, 0.0f, 0.75f), 0, 0.0f, 0xC0000, 0);
        addRect(-halfWidth, -halfHeight, halfWidth + halfWidth, halfHeight + halfHeight);
        setupScreenProjection();
        begin2D(0, Size2D(1.0f, 1.0f));
        ConfigTable cfg("frontend");
        FixedString<0xFC> key;
        char name[0x100];
        copyString(name, "pulled_controller", 0x100);
        FixedString<0xFC> msg;
        copyString(msg.mText, cfg.getString(name, name), 0x100);
        formatText(key.mText, "gc_%s", name);
        copyString(msg.mText, cfg.getString(key.mText, msg.mText), 0x100);
        g_hud->showMessage(msg.mText);
    }
    if (!isDiscOK()) {
        showDiscError();
    }
    if (g_movieMode.getValue() && (g_movieModeSkipFrame = g_movieModeSkipFrame != 1) != 0) {
        FixedString<0xC> shot;
        formatText(shot.mText, "frame%05d.tga", g_screenshotNumber++);
        saveScreenshot(shot.mText);
    }
    g_levelFrames++;
    return endFrame(1);
}

// 0x8008015C
void Game::update()  // advances the time of day
{
    // NON-MATCHING: the original calls checkReset where ours inlines it; ours calls
    // OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; 43 of 146
    // instructions differ (ours has 40 more), starting before the call to advancePool.
    Sim* sim = g_sim;
    float len;
    if (g_timeJustFlies.getValue()) {
        len = 10.0f;
    } else {
        len = 600.0f;
    }
    float step = (1.0f / 60.0f) / len;
    g_dayNightTimer.set(g_dayNightTimer.get() + step);
    if (1.0f <= g_dayNightTimer.get()) {
        g_dayNightTimer.set(g_dayNightTimer.get() - 1.0f);
        g_currentDay.set(g_currentDay.get() + 1.0f);
    }
    Node* timerNode = mDayNightTimer;
    if (timerNode) {
        float time = g_dayNightTimer.get();
        float* range = mDayNightTimer->mAttributes;
        timerNode->setAttribute(6, time * (range[1] - range[0]) + range[0]);
    }
    advancePool(getManager()->mScaledFrameTime);
    Vec pos(0.0f, 0.0f, 0.0f);
    Thing* thing = (Thing*)g_sim->playerThing;
    if (thing) {
        pos = thing->getCenter();
    }
    updateThingTree((ThingTree*)sim->things);
    checkReset();
    scheduleTask(this);
}

// Two strings the original has unreferenced in .rodata among this function's ("Town_W1_Movie" after
// "levels/water/w1", "auto save on level load" after "last-save-spot"): compiled-out code took
// them. This empty inline stands in for it; what it was is unknown. "Town_W1_Movie" and
// "levels/water/w1" are leftovers from Azurik: Rise of Perathia, Adrenium Games' previous game
// ("w1" is its Water Hub, the first part of the Water Realm).
static inline void note(const char* text) {}

// 0x80080304
int Game::runFrame()
{
    // NON-MATCHING: the original calls _M_erase where ours inlines it; the original's stack frame
    // is 0x10 bytes larger; an if/else is laid out the other way round; 214 of 1238 instructions
    // differ (ours has 29 fewer), starting before the call to isGameOver.
    Sim* sim = g_sim;
    if (isGameOver()) {
        return 9;
    }
    if (0.0f < mWaitFrames) {
        float waitLeft = mWaitFrames - 1.0f;
        if (waitLeft <= 0.0f) {
            waitLeft = 0.0f;
        }
        mWaitFrames = waitLeft;
        return 0;
    }
    //! @bug: passes 1.0 a frame where the cheat watcher counts seconds (g_cheatStepTime is 1.0), so
    //! each cheat step has to come on the frame right after the previous one. With the button bug in
    //! padMatchesStep (jackmain/debugmenu.cpp), no cheat can be entered.
    mDebugMenu->update((int)this, 1.0f);
    SimRequests* req = g_sim->requests;
    PadState* pad = getPad(g_playerPad);
    if (!pad->mConnected) {
        pauseAllSounds();
        mPadPulled = 1;
    }
    if (mPaused || mInPauseMenu) {
        g_dynamicMusic.m_paused = 1;
    } else {
        g_dynamicMusic.m_paused = 0;
    }
    g_dynamicMusic.update();
    if (mMissionTally) {
        if (pressedButton(pad, 1) || pressedButton(pad, 5) || pressedButton(pad, 2) ||
            pressedButton(pad, 0)) {
            static GotoRequest next;
            next.mStartSpot = mNextLevel;
            next.mLevel = mTallyLevel;
            req->mLevelRequest = &next;
        }
    }
    const Vec4* fade = g_sim->fader->fn_v02();
    if (mInFrontEnd && !mPadPulled) {
        mFrontEndFrames++;
        if (updateFrontEnd()) {
            mFrontEndFrames = 0;
        }
    } else if (!mInFrontEnd && !mPadPulled && !mInPauseMenu && g_renderFadeOut.getValue() && fade->mW < 0.1f &&
               pressedButton(pad, 7)) {
        getPad(g_playerPad)->mRumble[0] = 0.0f;
        SharedVarHandle showUi("game_camera_show_ui");
        if (!mPaused && !mMissionTally && !mInPauseMenu && !getOverlays()->mRunning &&
            ((!mCutScene && sim->cameraStack->topIsUsable()) || showUi.get() != 0.0f)) {
            getOverlays()->stopAll();
            mInPauseMenu = 1;
            g_pauseMenu->open();
        }
    } else if (mPaused) {
        if (pressedButton(pad, 1)) {
            resumeAllSounds();
            mPaused = 0;
            g_hud->endTally();
            mInPauseMenu = 1;
            g_pauseMenu->open();
        }
    }
    if (mPaused) {
        g_hud->tallyInput();
        if (mPadPulled) {
            for (int i = 0; i < 4; i++) {
                if (pressedButton(getPad(i), 7)) {
                    g_playerPad = i;
                    mPadPulled = 0;
                }
            }
        }
        return 0;
    }
    if (mInPauseMenu && !mPadPulled) {
        g_pauseMenu->handlePad();
        switch (g_pauseChoice) {
        case 0:
            mInPauseMenu = 0;
            g_pauseMenu->close();
            return 0;
        case 1:
            mInPauseMenu = 0;
            g_pauseMenu->close();
            mPaused = 1;
            g_hud->startTally();
            pauseAllSounds();
            return 0;
        case 2: {
            mInPauseMenu = 0;
            g_pauseMenu->close();
            g_hud->mShown = 0;
            static GotoRequest quit;
            quit.mMovie = "";
            quit.mLevel = "levels/frontend_level";
            req->mLevelRequest = &quit;
            for (int i = 5; i != 0; i--) {
                beginRenderFrame();
                setClearColor(g_blackF, 3);
                endFrame(1);
            }
            return 0;
        }
        }
        return 0;
    }
    if (pressedButton(pad, 8)) {
        g_hud->showCounters();
    }
    if (mCutScene) {
        if (pressedButton(pad, 0)) {
        static GotoRequest end;
        end.mLevel = "end-of-cut-scene";
        req->mLevelRequest = &end;
    }
    } else {
        if (mPadPulled) {
            for (int i = 0; i < 4; i++) {
                if (pressedButton(getPad(i), 7)) {
                    g_playerPad = i;
                    mPadPulled = 0;
                }
            }
            if (mPadPulled) {
                return 0;
            }
            resumeAllSounds();
        }
    }
    if (req->mReload) {
        req->mReload = 0;
        unloadLevel(1);
        gotoLevel(0, 0);
    }
    GotoRequest* to = (GotoRequest*)req->mLevelRequest;
    if (to) {
        const char* what = to->mLevel.mText;
        const char* where = to->mStartSpot.mText;
        const char* level = 0;
        if (strcmp(what, "levels/movies/game_outro") == 0) {
            g_pMissionTracker->setMovieSeen(g_pMissionTracker->mMission, 1);
        }
        if (strcmp(what, "roll_credits") == 0) {
            g_pMissionTracker->setMovieSeen(g_pMissionTracker->mMission, 1);
            unloadLevel(0);
            freeTextureObjects();
            {
                FileNameSet none;
                setPermanentFiles(none, 0);
                showLoadingScreen();
                packDefaultPool();
                if (g_hud) {
                    delete g_hud;
                }
                g_hud = 0;
                req->mLevelRequest = 0;
            }
            return 8;
        }
        const char* movie = 0;
        const char* name = to->mMovie.mText;
        if (strncmp(name, "movies", 6) == 0) {
            name = 0;
            movie = to->mMovie.mText;
        }
        if (isNameSet(name)) {
            level = name;
            if (!mCutScene) {
                copyString(mAfterMovie, what ? what : "", 0x104);
                copyString(mSpotAfterMovie, where ? where : "", 0x104);
            }
        } else if (mCutScene && what && strcmp(what, "end-of-cut-scene") == 0) {
            what = mAfterMovie;
            if (!isNameSet(what)) {
                if (strcmp(what, "return-to-shell") == 0) {
                    return 5;
                }
                // Azurik's start (its Water Hub): this game has no such level
                if (strcmp(what, "start-playing") == 0 && isNameSet("levels/water/w1")) {
                    level = "levels/water/w1";
                    note("Town_W1_Movie");
                } else {
                    level = sim->name;
                }
            } else {
                level = what;
            }
        } else {
            if (what) {
                if (strcmp(what, "last-save-spot") == 0) {
                    note("auto save on level load");
                    unloadLevel(0);
                    gotoLevel(0, 0);
                    goto done;
                }
                if (strcmp(what, "return-to-shell") == 0) {
                    return 2;
                }
            }
            if (isNameSet(what)) {
                level = what;
            }
        }
    done:
        if (level) {
            unloadLevel(0);
            if (movie) {
                freeTextureObjects();
                {
                    FileNameSet none;
                    setPermanentFiles(none, 0);
                    showLoadingScreen();
                    packDefaultPool();
                    if (g_hud) {
                        delete g_hud;
                    }
                    playMovieScreen(movie);
                    FileNameSet files(alwaysLoadedFiles());
                    setPermanentFiles(files, 0);
                    showLoadingScreen();
                    g_hud = new Hud;
                }
            }
            return 10;
        }
    }
    ageQueuedLines();
    clearLabels();
    TaskManager* effects = getEffectScheduler();
    g_sim->scheduler = effects;
    effects->advance(effects->mFrame + 1, 1.0f);
    static float slow = g_difficultySpeed;
    static float slow2 = g_gameSpeed;
    slow = (g_difficultySpeed - slow) * 0.1f + slow;
    slow2 = (g_gameSpeed - slow2) * 0.1f + slow2;
    if (fabs(g_difficultySpeed - slow) < 0.001f) {
        slow = g_difficultySpeed;
    }
    if (fabs(g_gameSpeed - slow2) < 0.001f) {
        slow2 = g_gameSpeed;
    }
    if (0.0f < slow) {
        TaskManager* main = getMainScheduler();
        g_sim->scheduler = main;
        main->advance(main->mFrame + 1, slow);
    }
    if (0.0f < slow2) {
        TaskManager* main = getGameScheduler();
        g_sim->scheduler = main;
        main->advance(main->mFrame + 1, slow2);
    }
    g_sim->scheduler = getMainScheduler();
    Camera* cam = (Camera*)sim->cameraStack->top();
    Quat rot;
    Vec pos;
    if (cam) {
        cam->getListener(pos, rot);
    } else {
        pos.mX = 0.0f;
        pos.mY = 0.0f;
        pos.mZ = 0.0f;
        rot.set(0.0f, 0.0f, 0.0f, 1.0f);
    }
    setListener(pos, rot, Vec(0.0f, 0.0f, 0.0f));
    bool rumble = 0.0f < g_options.mRumble;
    enableRumble(rumble, 1);
    if (rumble) {
        float rumble1, rumble2;
        getRumble(&rumble1, &rumble2);
    } else {
        pad->mRumble[0] = 0.0f;
    }
    setListenerPos(pos);
    sim->fxGraphs.erase(std::remove_if(sim->fxGraphs.begin(), sim->fxGraphs.end(), (int (*)(EffectGraph*))deleteFinishedGraph),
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
    if (!g_cycleLevels.getValue()) {
        return 0;
    }
    g_cycleLevelsFrame = (g_cycleLevelsFrame + 1) % 120;
    if (g_cycleLevelsFrame) {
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
    static GotoRequest cycle;
    cycle.mStartSpot = "";
    cycle.mLevel = *(levels + i);
    req->mLevelRequest = &cycle;
    return 0;
}

// 0x8008165C
void makeGame()  // makes the game
{
    FixedString<0x104> name;  // unused: only its constructor's store is left
    FileNameSet& files = alwaysLoadedFiles();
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
    showLoadingScreen();
    readGunTypes();
    readSpecies();
    listKindNames();
    registerCritterGenerator();
    g_game = new Game;
}

// 0x80081C6C
void showDiscErrors()  // the disc error messages
{
    // NON-MATCHING: largely different code; the original calls checkReset where ours inlines it;
    // ours calls OSGetResetButtonState, OSResetSystem, VIFlush where the original inlines it; an
    // if/else is laid out the other way round; 62 of 102 instructions differ (ours has 37 more),
    // starting before the call to OSReport.
    OSReport("in pdcemNL\n");
    getPad(g_playerPad)->mRumble[0] = 0.0f;
    int status = diskGetStatus();
    if (status != 5) {
        checkReset();
    }
    switch (status) {
    case 0:
        return;
    case 3:
        showTextMessage("This is not the Samurai Jack: The Shadow \nof Aku Game Disc. Please insert \nthe Samurai Jack: The "
                    "Shadow of Aku Game Disc.");
        return;
    case 2:
        showTextMessage("Please insert Samurai Jack: The Shadow \nof Aku Game Disc.");
        return;
    case 1:
        showTextMessage("The Disc Cover is open. Please close the \nDisc Cover if you want to continue playing \nSamurai "
                    "Jack: The Shadow of Aku.");
        g_discOpenFrame = getTaskManager()->mFrame;
        return;
    case 5:
        showTextMessage("An error has occurred.\nTurn the power off and refer to the\nNintendo GameCube Instruction "
                    "Booklet\nfor more information.");
        return;
    case 4:
        showTextMessage("The Game Disc could not be read.  Please\nread the Nintendo GameCube\nInstruction "
                    "Booklet\nfor more information.");
        return;
    }
    showTextMessage("An unexplained error happened.");
}

// 0x80081D70
void showDiscError()  // the disc error messages
{
    OSReport("in pdcem\n");
    getPad(g_playerPad)->mRumble[0] = 0.0f;
    ConfigTable cfg("disccovermsg");
    FixedString<0x180> text;  // not used (a compiled-out message?)
    switch (diskGetStatus()) {
    case 5:
        showTextMessage("An error has occurred.\nTurn the power off and refer to the\nNintendo GameCube "
                    "Instruction\nBooklet for more information.");
        break;
    case 2:
        showTextMessage("Please insert Samurai Jack: The Shadow \nof Aku Game Disc.");
        break;
    case 1:
        showTextMessage("The Disc Cover is open. Please close the \nDisc Cover if you want to continue playing \nSamurai "
                    "Jack: The Shadow of Aku.");
        g_discOpenFrame = getTaskManager()->mFrame;
        break;
    case 3:
        showTextMessage("This is not the Samurai Jack: The Shadow \nof Aku Game Disc. Please insert \nthe Samurai Jack: The "
                    "Shadow of Aku Game Disc.");
        break;
    case 4:
        showTextMessage("The Game Disc could not be read.  Please\nread the Nintendo GameCube\nInstruction Booklet "
                    "for\nmore information.");
        break;
    }
}

// Three font names that the original has unreferenced in .rodata after the disc messages (a
// compiled-out debug print's fonts?); like schedulerName, an unused inline stands in for
// whatever used them.
inline const char* fontName(int i)
{
    if (i == 0) {
        return "fontred";
    }
    if (i == 1) {
        return "fontgreen";
    }
    return "fontblue";
}

// 0x80084BB8
void Game::startLevelMissions(const char* level)
{
    g_pMissionTracker->enterLevel(level);
    mHealth = g_pMissionTracker->m_villagersHere;
    mHonor = g_pMissionTracker->m_relicsHere;
}

// 0x80084BFC
void newMissions()  // a new set of missions
{
    if (g_pMissionTracker) {
        delete g_pMissionTracker;
    }
    g_pMissionTracker = new MissionTracker;
}

// 0x80084C3C
void setViewportFloat(float left, float top, float width, float height)
{
    setViewportRect((int)left, (int)top, (int)width, (int)height);
}

// 0x80084C94
int deleteFinishedGraph(NodeGraph* graph)  // deletes a finished effect graph
{
    if ((graph->mFlags & 1) != 0) {
        if (graph) {
            delete graph;
        }
        return 1;
    }
    return 0;
}

// 0x80084CF0
void startLevel(const char* level, const char* spot)
{
    if (!g_game) {
        makeGame();
    }
    g_game->gotoLevel(level, spot);
}

// 0x80084D3C
int playMovieLevel(const char* level, int toShell)
{
    if (!g_game) {
        makeGame();
    }
    return g_game->playCutScene(level, toShell);
}

// 0x80084DF4
void waitForFiles()  // waits for the files to load
{
    while (isLoading(0)) {
        if (!isDiscOK()) {
            showDiscError();
        }
        TaskManager* manager = getTaskManager();
        manager->advance(manager->mFrame + 1, 1.0f);
    }
}

// 0x80084E54
int isDiscOK()  // whether the disc is fine
{
    switch (diskGetStatus()) {
    case 1:
        g_discOpenFrame = getTaskManager()->mFrame;
        return 0;
    case 0:
        return 1;
    case 5:
        return 0;
    }
    return 0;
}

// 0x80084EB4
void backToFrontend()  // back to the front end
{
    if (!g_game) {
        makeGame();
    } else {
        g_game->unloadLevel(1);
        g_game->gotoLevel("levels/frontend_level", "startspot");
    }
}

// 0x80084F04
int drawGame(float timeStep)
{
    return g_game->drawFrame(timeStep);
}

// 0x80084F28
int getGameResult()
{
    return g_game->runFrame();
}

// 0x80084F4C
void deleteGame()  // deletes the game
{
    if (g_game) {
        g_game->unloadLevel(1);
        if (g_game) {
            delete g_game;
        }
        g_game = 0;
    }
    deleteSpecies();
}

// 0x80084FB4
TaskManager* getGameScheduler()
{
    return g_gameScheduler;
}

// 0x80084FBC
TaskManager* getMainScheduler()
{
    return g_mainScheduler;
}

// 0x80084FC4
TaskManager* getEffectScheduler()
{
    return g_effectScheduler;
}

// 0x80084FCC
void setGameSpeed(float scale)
{
    g_gameSpeed = scale;
}

// 0x80084FD4
float getGameSpeed()
{
    return g_gameSpeed;
}

// 0x80084FDC
void setDifficultySpeed(float scale)
{
    g_difficultySpeed = scale;
}

// 0x80084FE4
float getDifficultySpeed()
{
    return g_difficultySpeed;
}

// 0x80084FEC
void requestLevel(const char* level, const char* spot)
{
    g_game->gotoLevel(level, spot);
}

// 0x80085150
void* findLevelResource(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('l', 'e', 'v', 'l'), files);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
