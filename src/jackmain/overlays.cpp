#line 2 "c:/ad/jack/src/jackmain/overlays.cpp"
// The file name is made up (the original's isn't known).
// The sim's overlays (jackmain/overlays.h). The names are made up.
// NON-MATCHING: 1 of 30 functions still differ (each has a note). Also, the original has a small
// function at 800D6238 that frees a string's buffer and returns 1, not reproduced.
#include "elem/macros.h"
#include <new>
#include <map>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "jackmain/overlays.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

TaskManager* getEffectScheduler();  // the second scheduler (jackmain/game.cpp)

typedef std::map<std::string, HelpText*> OverlayMap;

// 0x800D46E4
GameOverlays::GameOverlays() : Task(getEffectScheduler(), 3)
{
    mRunning = 0;
}

// 0x800D4790
void GameOverlays::startByName(const char* name, OverlayDoneCallback done)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 48 of 196 instructions differ (ours has 1 more), starting before the call to
    // __builtin_new.
    HelpText* overlay = new HelpText;
    if (mRunning) {
        return;
    }
    mDoneCallback = done;
    if (done) {
        overlay->mHasCallback = 1;
    }
    if (overlay->load(name)) {
        if (mOverlays.find(name) == mOverlays.end()) {
            mOverlays.insert(std::make_pair(std::string(name), overlay));
            scheduleNextFrameIfIdle(this);
        }
        mRunning = 1;
    } else {
        mRunning = 0;
        delete overlay;
    }
}

// 0x800D4A9C
void GameOverlays::stopOverlay(const char* name)
{
    OverlayMap::iterator it = mOverlays.find(name);
    if (it != mOverlays.end()) {
        if ((*it).second) {
            delete (*it).second;
            (*it).second = 0;
        }
        mOverlays.erase(it);
        mRunning = 0;
    }
}

// 0x800D4CC8
void GameOverlays::stopAll()
{
    OverlayMap::iterator it;
    for (it = mOverlays.begin(); it != mOverlays.end(); ++it) {
        if ((*it).second) {
            delete (*it).second;
            (*it).second = 0;
        }
    }
    mOverlays.clear();
    mRunning = 0;
}

// 0x800D4DA8
void GameOverlays::update()
{
    OverlayMap::iterator it;
    for (it = mOverlays.begin(); it != mOverlays.end(); ++it) {
        HelpText* helpText = (*it).second;
        if (helpText) {
            if (!helpText->mDone) {
                helpText->updateText();
            } else {
                int arg = helpText->mEndedWithA;
                if (mDoneCallback) {
                    mDoneCallback(arg);
                }
                delete helpText;
                (*it).second = 0;
                mRunning = 0;
            }
        }
    }
    int done;
    do {
        done = 1;
        for (it = mOverlays.begin(); it != mOverlays.end(); ++it) {
            if (!(*it).second) {
                mOverlays.erase(it);
                done = 0;
                break;
            }
        }
    } while (!done);
    if (mOverlays.size()) {
        scheduleNextFrame(this);
    }
}

// 0x800D61C8
void GameOverlays::startOverlay(const char* name)
{
    startByName(name, 0);
}

// 0x800D61EC
int GameOverlays::isRunning()
{
    return mRunning;
}

// 0x800D61F4
void makeOverlays()
{
    g_sim->overlays = new GameOverlays;
}

// 0x800D622C
GameOverlays* getOverlays()
{
    return static_cast<GameOverlays*>(g_sim->overlays);
}

// Unreferenced: destroys a string
int destroyString(std::string* str)
{
    str->~basic_string();
    return 1;
}

// 0x800D6288
void GameOverlays::draw()
{
    OverlayMap::iterator it;
    for (it = mOverlays.begin(); it != mOverlays.end(); ++it) {
        if ((*it).second) {
            (*it).second->drawHelp();
        }
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE20 = 0;
int lbl_803BEE24 = 0;
int lbl_803BEE28 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
