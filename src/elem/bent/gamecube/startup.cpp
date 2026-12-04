#line 2 "c:/ad/jack/src/elem/bent/gamecube/startup.cpp"
// The file name is made up (the original's isn't known).
// Platform startup (DVD or the PC file server under the SN debugger, audio) and the per-frame
// vertical retrace wait.
#include <new>
#include "elem/bent/taskmanager.h"

extern "C" int snIsSNTDEV(void);
extern "C" void PCinit(void);
extern "C" void DVDInit(void);
extern "C" void AIInit(unsigned char* stack);
extern "C" void VIWaitForRetrace(void);

// 0x80197828
void platformInit(int* argc, char*** argv)  // main()'s arguments, unused
{
    if (snIsSNTDEV()) {
        PCinit();
    } else {
        DVDInit();
    }
    AIInit(0);
}

// 0x80197864
// Waits for the vertical retrace and runs the tasks of one frame
void waitForFrame()
{
    VIWaitForRetrace();
    TaskManager* manager = getTaskManager();
    manager->advance(manager->mFrame + 1, 1.0f);
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
