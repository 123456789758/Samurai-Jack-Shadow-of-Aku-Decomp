#line 2 "c:/ad/jack/src/elem/bent/gamecube/unk_80197828.cpp"
// Platform startup (DVD or the PC file server under the SN debugger, audio) and the per-frame
// vertical retrace wait. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80190F58.h"

extern "C" int snIsSNTDEV(void);
extern "C" void PCinit(void);
extern "C" void DVDInit(void);
extern "C" void AIInit(unsigned char* stack);
extern "C" void VIWaitForRetrace(void);


void fn_80197828(int* argc, char*** argv)  // main()'s arguments, unused
{
    if (snIsSNTDEV()) {
        PCinit();
    } else {
        DVDInit();
    }
    AIInit(0);
}

void fn_80197864()
{
    VIWaitForRetrace();
    Class_80192DE8* mgr = fn_80192DE8();
    mgr->fn_80191084(mgr->unk0 + 1, 1.0f);
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
