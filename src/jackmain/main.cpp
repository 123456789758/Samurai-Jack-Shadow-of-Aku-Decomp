#line 2 "c:/ad/jack/src/jackmain/main.cpp"
// The file name is made up (the original's isn't known).
// The game's main(): the command line, startup, and the frame loop (one or two 60 Hz steps per
// drawn frame). The names are made up, and the unmatched functions keep their address names.
// NON-MATCHING: 2 of 7 functions still differ (each has a note), and the unit's .sbss has 0x1C
// unreferenced bytes (803BFD7C-803BFD88, 803BFD90-803BFDA0).
#include "elem/macros.h"
#include <new>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/scratch.h"
#include "elem/settings.h"
#include "elem/sound.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/aishared.h"
#include "jackmain/game.h"
#include "jackmain/options.h"
#include "elem/unk_atof.h"
#include "elem/unk_basicstring.h"

extern "C" void OSResetSystem(int reset, unsigned long resetCode, int forceMenu);
extern "C" int strcasecmp(const char* a, const char* b);

// The video mode (elem/videomode.cpp) and what the renderer is started with
struct VideoMode;
struct DisplayState;
struct Struct_80091784_Video {
    /* 0x00 */ char mMode[0x34];  // a VideoMode
    /* 0x34 */ int unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
};
int fn_8015D6A8(VideoMode* v, int mode);
int setVideoProgressive(VideoMode* video, int progressive);
int setVideoLetterboxed(VideoMode* video, int letterboxed);
int setVideoWidth(VideoMode* video, int width);
int setVideoHeight(VideoMode* video, int height);
void fn_80164F74(float gamma, const DisplayState* mode);  // starts the renderer

void checkReset();  // resets the console when the reset button goes up (jackmain/game.cpp)
void fn_80081C6C();  // the disc error messages (jackmain/game.cpp)
void platformInit(int* argc, char*** argv);  // platform startup
struct ResourceSpec;
ResourceSpec* getResourceSpecAt(int i);  // a resource type's version
void startSlotLevel(int a, int slot);  // starts a level
void createDefaultPool(int size, int count);
void initPads();
void setupCollisionGroups();
void setWaitCallback(void (*f)());
void initSound();  // starts the sound
void initStreaming();  // and the music
void fn_8006C36C();
int fn_801692B4();  // the game is over
int fn_800C9D00(float dt, long long now);  // runs a step
namespace streaming {
int queueLength();  // whether the music is still playing
}
int fn_801463C0(const char* name);
void playMusic(float t);
void fn_800CB620(float dt, long long now);  // draws a frame
void finishFrame();

extern int g_menuChooseButton;  // the menus' choose button
extern int g_menuBackButton;  // and back
extern int g_maxUndrawnFrames;  // the frames a particle system runs ahead
extern int g_refreshRate;  // elem/immediate.cpp
extern SettingHandle g_movieMode;  // "movie mode" (jackmain/game.cpp)
extern SettingHandle g_noParticles;  // "no particles (on load)"
extern SettingHandle g_noCrittersOnLoad;
extern SettingHandle g_slowMotion;
extern SettingHandle g_renderBudgetCheck;

float g_fps = 0.0f;  // frames per second
float g_farPlane = 10000.0f;
int g_commandLineFlag = 0;  // set from the command line
int lbl_803BE964 = 0;
int lbl_803BE968 = 600;
int lbl_803BE96C = 1;
float g_leftoverTime = 0.0f;  // the time left over from the last frame

// How many steps to run this frame
int fn_8009166C()
{
    // NON-MATCHING: ours turns a branch into fsel; 11 of 70 instructions differ (ours has 3 fewer),
    // starting before the call to Stopwatch::elapsed.
    if (g_movieMode.getValue()) {
        return 1;
    }
    static Stopwatch last;
    float dt = last.elapsed() + g_leftoverTime;
    last.reset();
    int f = (int)floor(dt * 60.0f);
    int n = f > 1 ? (f < 2 ? f : 2) : 1;
    g_leftoverTime = dt - (float)n * (1.0f / 60.0f);
    g_leftoverTime = -(1.0f / 60.0f) < g_leftoverTime
                       ? (g_leftoverTime < 1.0f / 60.0f ? g_leftoverTime : 1.0f / 60.0f)
                       : -(1.0f / 60.0f);
    return n;
}

static void fn_80092424(const char* msg);

// Two strings the original has unreferenced in .rodata among main's: "english" right after "jack3"
// (a default language?) and "Update" before the frame loop's strings (a compiled-out timer?). This
// empty inline stands in for whatever took them.
static inline void fn_8009166C_note(const char* s) {}

int main(int argc, char** argv)
{
    // NON-MATCHING: the original calls OSGetTime where ours inlines it; the original's stack frame
    // is 0x8 bytes smaller; 202 of 596 instructions differ (ours has 2 fewer), starting before the
    // call to __main.
    int nosound = 0;
    int i = 1;
    setFatalErrorHandler(fn_80092424);
    int level = 0;
    g_menuBackButton = 1;
    g_menuChooseButton = 0;
    int versions = 0;
    checkReset();
    platformInit(&argc, &argv);
    checkReset();
    g_gameArgs.mRoot = "d:\\";
    g_gameArgs.mPlayerSpecies = "jack3";
    fn_8009166C_note("english");
    g_gameArgs.mLevel = 0;
    g_gameArgs.mLocation = 0;
    initScratchHeap(new char[0x10000], 0x10000);
    Struct_80091784_Video v;
    v.unk3C = 1;
    g_refreshRate = 60;
    v.unk34 = 0;
    v.unk38 = 0;
    v.unk40 = 0;
    VideoMode* mode = (VideoMode*)v.mMode;
    fn_8015D6A8(mode, 0);
    for (; argc > i; i++) {
        const char* a = argv[i];
        if (!strcasecmp(a, "-nosound")) {
            nosound = 1;
        } else if (!strcasecmp(a, "-nomusic")) {
        } else if (!strcasecmp(a, "-jacktoon")) {
            g_gameArgs.mPlayerSpecies = "jack3toon";
        } else if (!strcasecmp(a, "-jack3")) {
            g_gameArgs.mPlayerSpecies = "jack3";
        } else if (!strcasecmp(a, "-jack2")) {
            g_gameArgs.mPlayerSpecies = "jack2";
        } else if (!strcasecmp(a, "-jack1")) {
            g_gameArgs.mPlayerSpecies = "jack";
        } else if (!strcasecmp(a, "-noparticles")) {
            g_noParticles.mSetting->setValue(1);
        } else if (!strcasecmp(a, "-clock1")) {
            g_slowMotion.mSetting->setValue(1);
        } else if (!strcasecmp(a, "-clock2")) {
            g_slowMotion.mSetting->setValue(2);
        } else if (!strcasecmp(a, "-particlerunup")) {
            if (++i < argc) {
                g_maxUndrawnFrames = atoi(argv[i]);
            }
        } else if (!strcasecmp(a, "-farclip")) {
            if (++i < argc) {
                g_farPlane = atof(argv[i]);
                g_commandLineFlag = 1;
            }
        } else if (!strcasecmp(a, "-winxy")) {
            if (i + 1 < argc) {
                setVideoWidth(mode, atoi(argv[i + 1]));
            }
            i += 2;
            if (i < argc) {
                setVideoHeight(mode, atoi(argv[i]));
            }
        } else if (!strcasecmp(a, "-ntsc")) {
            fn_8015D6A8(mode, 1);
        } else if (!strcasecmp(a, "-ntscj")) {
            fn_8015D6A8(mode, 2);
        } else if (!strcasecmp(a, "-pal")) {
            fn_8015D6A8(mode, 3);
        } else if (!strcasecmp(a, "-pal60")) {
            fn_8015D6A8(mode, 4);
        } else if (!strcasecmp(a, "-mpal")) {
            fn_8015D6A8(mode, 5);
        } else if (!strcasecmp(a, "-eurgb60")) {
            fn_8015D6A8(mode, 6);
        } else if (!strcasecmp(a, "-480i")) {
            fn_8015D6A8(mode, 7);
        } else if (!strcasecmp(a, "-480p")) {
            fn_8015D6A8(mode, 8);
        } else if (!strcasecmp(a, "-720p")) {
            fn_8015D6A8(mode, 9);
        } else if (!strcasecmp(a, "-1080i")) {
            fn_8015D6A8(mode, 10);
        } else if (!strcasecmp(a, "-anamorphic")) {
            setVideoProgressive(mode, 1);
        } else if (!strcasecmp(a, "-nonanamorphic")) {
            setVideoProgressive(mode, 0);
        } else if (!strcasecmp(a, "-letterbox")) {
            setVideoLetterboxed(mode, 1);
        } else if (!strcasecmp(a, "-nonletterbox")) {
            setVideoLetterboxed(mode, 0);
        } else if (!strcasecmp(a, "-full")) {
            if (setVideoProgressive(mode, 0)) {
                setVideoLetterboxed(mode, 0);
            }
        } else if (!strcasecmp(a, "-player")) {
            if (++i < argc) {
                g_gameArgs.mPlayerSpecies = argv[i];
            }
        } else if (!strcasecmp(a, "-loc")) {
            if (++i < argc) {
                g_gameArgs.mLocation = argv[i];
            }
        } else if (!strcasecmp(a, "-movie")) {
        } else if (!strcasecmp(a, "-language")) {
            i++;
        } else if (!strcasecmp(a, "-clean")) {
        } else if (!strcasecmp(a, "-nocritters")) {
            g_noCrittersOnLoad.mSetting->setValue(1);
        } else if (!strcasecmp(a, "-nobudget")) {
            g_renderBudgetCheck.mSetting->setValue(0);
        } else if (!strcasecmp(a, "-dumpversions")) {
            versions = 1;
        } else {
            if (*a == '-') {
                exit(1);
            }
            if (!level) {
                level = 1;
                g_gameArgs.mLevel = a;
            }
        }
    }
    if (versions) {
        for (int k = 0; getResourceSpecAt(k); k++) {
        }
        exit(0);
    }
    if (level) {
        startSlotLevel(0, 0);
    }
    OSGetTime();
    createDefaultPool(0xD80000, 60);
    v.unk34 = 1;
    v.unk38 = 1;
    setVideoLetterboxed(mode, 0);
    setVideoProgressive(mode, 0);
    fn_80164F74(1.0f, (const DisplayState*)&v);
    checkReset();
    initPads();
    checkReset();
    setupCollisionGroups();
    setWaitCallback(fn_80081C6C);
    checkReset();
    if (!nosound) {
        initSound();
        initStreaming();
    }
    checkReset();
    fn_8006C36C();
    checkReset();
    while (!fn_801692B4()) {
        TaskManager* m = getTaskManager();
        m->advance(m->mFrame + 1, 1.0f);
        int n = fn_8009166C();
        int steps = n;
        if (g_slowMotion.getValue()) {
            steps = 1;
        }
        long long now = OSGetTime();
        int quit = 0;
        float t = 0.0f;
        fn_8009166C_note("Update");
        for (int k = 0; k < steps; k++) {
            if (fn_800C9D00(1.0f / 60.0f, now)) {
                quit = 1;
                break;
            }
            t += 1.0 / 60.0f;
        }
        checkReset();
        if (quit) {
            break;
        }
        if (!streaming::queueLength()) {
            char name[256];
            strlcpy(name, "music/music", 0x100);
            fn_801463C0(name);
        } else {
            playMusic(0.0f);
        }
        if (!nosound) {
            if (g_options.mSoundVolume == 0.0f) {
            nosound = 1;
            stopAllSounds();
        }
        } else {
            if (g_options.mSoundVolume != 0.0f) {
                nosound = 0;
            }
        }
        fn_800CB620(t, OSGetTime());
        g_fps = 60.0f / (float)n;
    }
    finishFrame();
    return 0;
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
SettingHandle g_slowMotion("slow motion", 0, 0, 3, 0);
SettingHandle g_renderBudgetCheck("render budget check", 0, 0, 2, 0);

// 0x80092424
static void fn_80092424(const char* msg)
{
    OSResetSystem(1, 0, 0);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE974 = 0;
int lbl_803BE978 = 0;
int lbl_803BE97C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
