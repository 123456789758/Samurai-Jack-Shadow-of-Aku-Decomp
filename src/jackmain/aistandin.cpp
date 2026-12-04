#line 2 "c:/ad/jack/src/jackmain/aistandin.cpp"
// The file name is made up (the original's isn't known).
// A stand-in AI controller (StandInAI) that takes over a character from its controller and passes
// it the movement messages; an empty script gives the character back to it. The names are made up,
// and the unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/aicontroller.h"
#include "elem/unk_basicstring.h"

int lbl_803BE4AC = 0;
int lbl_803BE4B0 = 0;
int lbl_803BE4B4 = 0;

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

class StandInAI : public CritterAI {
public:
    // 0x80059EA0: the implicit destructor
    // 0x80059ED8
    StandInAI(MovementController* old) { mController = old; }
    virtual void fn_8006A7FC(const int* msg);

    /* 0xB0 */ MovementController* mController;  // the controller it stands in for
};

// 0x80059A88
void StandInAI::fn_8006A7FC(const int* msg)
{
    switch (*msg) {
    case 0xD ... 0x15:
    case 0x20 ... 0x23:
    case 0x2A:
    case 0x2C:
        mController->fn_8006A7FC(msg);
        break;
    case 0x27: {
        const char* script = (const char*)msg[2];
        if (!script || !*script) {
            mCritter->setController(mController, 0);
            mController->start();
            delete this;
        } else {
            CritterAI::fn_8006A7FC(msg);
        }
        break;
    }
    default:
        CritterAI::fn_8006A7FC(msg);
        break;
    }
}

// 0x80059F28
CritterAI* newStandInAI(MovementController* old)
{
    return new StandInAI(old);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
