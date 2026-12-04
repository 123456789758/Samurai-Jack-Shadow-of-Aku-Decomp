#line 2 "c:/ad/jack/src/jackmain/main.cpp"
// The file name is made up (the original's isn't known).
// The game's main(): the command line, startup, and the frame loop (one or two 60 Hz steps per
// drawn frame). The names are made up; the functions whose purpose is unknown keep their address
// names.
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
struct VideoSetup {
    /* 0x00 */ char mMode[0x34];  // a VideoMode
    /* 0x34 */ int unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
};
int setVideoMode(VideoMode* v, int mode);
int setVideoProgressive(VideoMode* video, int progressive);
int setVideoLetterboxed(VideoMode* video, int letterboxed);
int setVideoWidth(VideoMode* video, int width);
int setVideoHeight(VideoMode* video, int height);
void setDisplayMode(float gamma, const DisplayState* mode);  // starts the renderer

void checkReset();  // resets the console when the reset button goes up (jackmain/game.cpp)
void showDiscErrors();  // the disc error messages (jackmain/game.cpp)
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
int isGameOver();  // the game is over
int runIntroStep(float timeStep, long long now);  // runs a step
namespace streaming {
int queueLength();  // whether the music is still playing
}
int startStream(const char* name);
void playMusic(float t);
void drawStep(float timeStep, long long now);  // draws a frame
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

// 0x8009166C
// How many steps to run this frame
int stepsThisFrame()
{
    // NON-MATCHING: ours turns a branch into fsel; 11 of 70 instructions differ (ours has 3 fewer),
    // starting before the call to Stopwatch::elapsed.
    if (g_movieMode.getValue()) {
        return 1;
    }
    static Stopwatch last;
    float elapsed = last.elapsed() + g_leftoverTime;
    last.reset();
    int frames = (int)floor(elapsed * 60.0f);
    int steps = frames > 1 ? (frames < 2 ? frames : 2) : 1;
    g_leftoverTime = elapsed - (float)steps * (1.0f / 60.0f);
    g_leftoverTime = -(1.0f / 60.0f) < g_leftoverTime
                       ? (g_leftoverTime < 1.0f / 60.0f ? g_leftoverTime : 1.0f / 60.0f)
                       : -(1.0f / 60.0f);
    return steps;
}

static void resetOnError(const char* msg);

// Two strings the original has unreferenced in .rodata among main's: "english" right after "jack3"
// (a default language?) and "Update" before the frame loop's strings (a compiled-out timer?). This
// empty inline stands in for whatever took them.
static inline void mainNote(const char* text) {}

// 0x80091784
int main(int argc, char** argv)
{
    // NON-MATCHING: the original calls OSGetTime where ours inlines it; the original's stack frame
    // is 0x8 bytes smaller; 202 of 596 instructions differ (ours has 2 fewer), starting before the
    // call to __main.
    int nosound = 0;
    int i = 1;
    setFatalErrorHandler(resetOnError);
    int level = 0;
    g_menuBackButton = 1;
    g_menuChooseButton = 0;
    int versions = 0;
    checkReset();
    platformInit(&argc, &argv);
    checkReset();
    g_gameArgs.mRoot = "d:\\";
    g_gameArgs.mPlayerSpecies = "jack3";
    mainNote("english");
    g_gameArgs.mLevel = 0;
    g_gameArgs.mLocation = 0;
    initScratchHeap(new char[0x10000], 0x10000);
    VideoSetup video;
    video.unk3C = 1;
    g_refreshRate = 60;
    video.unk34 = 0;
    video.unk38 = 0;
    video.unk40 = 0;
    VideoMode* mode = (VideoMode*)video.mMode;
    setVideoMode(mode, 0);
    for (; argc > i; i++) {
        const char* arg = argv[i];
        if (!strcasecmp(arg, "-nosound")) {
            nosound = 1;
        } else if (!strcasecmp(arg, "-nomusic")) {
        } else if (!strcasecmp(arg, "-jacktoon")) {
            g_gameArgs.mPlayerSpecies = "jack3toon";
        } else if (!strcasecmp(arg, "-jack3")) {
            g_gameArgs.mPlayerSpecies = "jack3";
        } else if (!strcasecmp(arg, "-jack2")) {
            g_gameArgs.mPlayerSpecies = "jack2";
        } else if (!strcasecmp(arg, "-jack1")) {
            g_gameArgs.mPlayerSpecies = "jack";
        } else if (!strcasecmp(arg, "-noparticles")) {
            g_noParticles.mSetting->setValue(1);
        } else if (!strcasecmp(arg, "-clock1")) {
            g_slowMotion.mSetting->setValue(1);
        } else if (!strcasecmp(arg, "-clock2")) {
            g_slowMotion.mSetting->setValue(2);
        } else if (!strcasecmp(arg, "-particlerunup")) {
            if (++i < argc) {
                g_maxUndrawnFrames = atoi(argv[i]);
            }
        } else if (!strcasecmp(arg, "-farclip")) {
            if (++i < argc) {
                g_farPlane = atof(argv[i]);
                g_commandLineFlag = 1;
            }
        } else if (!strcasecmp(arg, "-winxy")) {
            if (i + 1 < argc) {
                setVideoWidth(mode, atoi(argv[i + 1]));
            }
            i += 2;
            if (i < argc) {
                setVideoHeight(mode, atoi(argv[i]));
            }
        } else if (!strcasecmp(arg, "-ntsc")) {
            setVideoMode(mode, 1);
        } else if (!strcasecmp(arg, "-ntscj")) {
            setVideoMode(mode, 2);
        } else if (!strcasecmp(arg, "-pal")) {
            setVideoMode(mode, 3);
        } else if (!strcasecmp(arg, "-pal60")) {
            setVideoMode(mode, 4);
        } else if (!strcasecmp(arg, "-mpal")) {
            setVideoMode(mode, 5);
        } else if (!strcasecmp(arg, "-eurgb60")) {
            setVideoMode(mode, 6);
        } else if (!strcasecmp(arg, "-480i")) {
            setVideoMode(mode, 7);
        } else if (!strcasecmp(arg, "-480p")) {
            setVideoMode(mode, 8);
        } else if (!strcasecmp(arg, "-720p")) {
            setVideoMode(mode, 9);
        } else if (!strcasecmp(arg, "-1080i")) {
            setVideoMode(mode, 10);
        } else if (!strcasecmp(arg, "-anamorphic")) {
            setVideoProgressive(mode, 1);
        } else if (!strcasecmp(arg, "-nonanamorphic")) {
            setVideoProgressive(mode, 0);
        } else if (!strcasecmp(arg, "-letterbox")) {
            setVideoLetterboxed(mode, 1);
        } else if (!strcasecmp(arg, "-nonletterbox")) {
            setVideoLetterboxed(mode, 0);
        } else if (!strcasecmp(arg, "-full")) {
            if (setVideoProgressive(mode, 0)) {
                setVideoLetterboxed(mode, 0);
            }
        } else if (!strcasecmp(arg, "-player")) {
            if (++i < argc) {
                g_gameArgs.mPlayerSpecies = argv[i];
            }
        } else if (!strcasecmp(arg, "-loc")) {
            if (++i < argc) {
                g_gameArgs.mLocation = argv[i];
            }
        } else if (!strcasecmp(arg, "-movie")) {
        } else if (!strcasecmp(arg, "-language")) {
            i++;
        } else if (!strcasecmp(arg, "-clean")) {
        } else if (!strcasecmp(arg, "-nocritters")) {
            g_noCrittersOnLoad.mSetting->setValue(1);
        } else if (!strcasecmp(arg, "-nobudget")) {
            g_renderBudgetCheck.mSetting->setValue(0);
        } else if (!strcasecmp(arg, "-dumpversions")) {
            versions = 1;
        } else {
            if (*arg == '-') {
                exit(1);
            }
            if (!level) {
                level = 1;
                g_gameArgs.mLevel = arg;
            }
        }
    }
    if (versions) {
        for (int spec = 0; getResourceSpecAt(spec); spec++) {
        }
        exit(0);
    }
    if (level) {
        startSlotLevel(0, 0);
    }
    OSGetTime();
    createDefaultPool(0xD80000, 60);
    video.unk34 = 1;
    video.unk38 = 1;
    setVideoLetterboxed(mode, 0);
    setVideoProgressive(mode, 0);
    setDisplayMode(1.0f, (const DisplayState*)&video);
    checkReset();
    initPads();
    checkReset();
    setupCollisionGroups();
    setWaitCallback(showDiscErrors);
    checkReset();
    if (!nosound) {
        initSound();
        initStreaming();
    }
    checkReset();
    fn_8006C36C();
    checkReset();
    while (!isGameOver()) {
        TaskManager* manager = getTaskManager();
        manager->advance(manager->mFrame + 1, 1.0f);
        int stepCount = stepsThisFrame();
        int steps = stepCount;
        if (g_slowMotion.getValue()) {
            steps = 1;
        }
        long long now = OSGetTime();
        int quit = 0;
        float time = 0.0f;
        mainNote("Update");
        for (int spec = 0; spec < steps; spec++) {
            if (runIntroStep(1.0f / 60.0f, now)) {
                quit = 1;
                break;
            }
            time += 1.0 / 60.0f;
        }
        checkReset();
        if (quit) {
            break;
        }
        if (!streaming::queueLength()) {
            char name[256];
            strlcpy(name, "music/music", 0x100);
            startStream(name);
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
        drawStep(time, OSGetTime());
        g_fps = 60.0f / (float)stepCount;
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
static void resetOnError(const char* msg)
{
    OSResetSystem(1, 0, 0);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE974 = 0;
int lbl_803BE978 = 0;
int lbl_803BE97C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
