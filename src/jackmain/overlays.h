#ifndef JACKMAIN_OVERLAYS_H
#define JACKMAIN_OVERLAYS_H
// The file name is made up (the original's isn't known).
// The sim's overlays (g_sim->unkE4, jackmain/overlays.cpp): objects of
// jackmain/helptext.cpp started by name, updated by a task until they are done, then deleted
// (with a callback). The names are made up, and the unmatched functions keep their address names.
#include <map>
#include <string>
#include "elem/bent/taskmanager.h"
#include "elem/mud/sim.h"
#include "jackmain/helptext.h"

typedef void (*Func_800D4790)(int aEnded);  // gets whether A (not B) ended it

class GameOverlays : public OverlayManager, public Task {
public:
    GameOverlays();
    // 0x800D6108
    virtual ~GameOverlays() {}
    virtual void startOverlay(const char* name);  // starts one
    virtual void stopOverlay(const char* name);  // stops one
    virtual void draw();
    virtual void update();  // updates them

    void fn_800D4790(const char* name, Func_800D4790 done);  // starts one, with a callback
    void stopAll();
    int isRunning();

    /* 0x1C */ std::map<std::string, HelpText*> unk1C;
    /* 0x2C */ Func_800D4790 mDoneCallback;  // called when one is done
    /* 0x30 */ int mRunning;  // one is running
};

void makeOverlays();  // makes it
GameOverlays* getOverlays();  // the sim's

#endif
