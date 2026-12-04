#line 2 "c:/ad/jack/src/jackmain/callboard.cpp"
// The file name is made up (the original's isn't known).
// The board where enemies post rescue calls. The names are made up, and the unmatched functions
// keep their address names.
// NON-MATCHING: 2 of 17 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <vector>
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/aicontroller.h"
#include "jackmain/callboard.h"
#include "elem/unk_basicstring.h"

// 0x80090844
bool CallBoard::isEmpty()
{
    return unk18.begin() == unk18.end();
}

// 0x8009085C
void CallBoard::rewind()
{
    mReadPosition = unk18.end();
}

void CallBoard::fn_8008F984(CritterAI* ai)
{
    // NON-MATCHING: 16 of 264 instructions differ (ours has 1 more), starting before the call to
    // getXAxis.
    Vec c = ai->mCritter->mPosition;
    Critter* p = (Critter*)g_sim->playerCritter;
    Vec pp = p->mPosition;
    Vec f = -((Critter*)g_sim->playerCritter)->getRotation().getXAxis();
    fn_vecops_inline2(f, fn_vecops_inline3(c, pp) / 3.0f);
    RescueCall call;
    call.unk0 = 0;
    call.mCaller = ai;
    call.mPoint = pp + f;
    unk18.push_back(call);
    rewind();
}

void CallBoard::fn_8008FDA0(CritterAI* ai)
{
    // NON-MATCHING: 23 of 257 instructions differ (ours has 1 more), starting before the call to
    // getXAxis.
    Vec c = ai->mCritter->mPosition;
    Critter* p = (Critter*)g_sim->playerCritter;
    Vec pp = p->mPosition;
    Vec f = ((Critter*)g_sim->playerCritter)->getRotation().getXAxis();
    fn_vecops_inline2(f, fn_vecops_inline3(c, pp) / 3.0f);
    RescueCall call;
    call.unk0 = 0;
    call.mCaller = ai;
    call.mPoint = pp + f;
    unk18.push_back(call);
    rewind();
}

// 0x800901A0
void CallBoard::post(CritterAI* ai, const RescueCall& call)
{
    unk18.push_back(call);
    rewind();
}

// 0x80090428
void CallBoard::update()
{
    unk18.clear();
    if (isScheduled()) {
        unlink();
    }
    mFrame = mManager->mFrame + 30;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x80090868
CallBoard::CallBoard()
{
    rewind();
}

// 0x800908C4
CallBoard::CallBoard(TaskManager* mgr)
{
    setManager(mgr);
    rewind();
}

// 0x80090930
RescueCall* CallBoard::nextCall()
{
    if (mReadPosition == unk18.end() && unk18.begin() != mReadPosition) {
        mReadPosition = unk18.begin();
    } else if (mReadPosition != unk18.end() && unk18.begin() != unk18.end()) {
        mReadPosition++;
    } else {
        mReadPosition = unk18.end();
        return 0;
    }
    return mReadPosition;
}

// 0x800909A0
void CallBoard::removeCurrent()
{
    if (mReadPosition != unk18.end()) {
        unk18.erase(mReadPosition);
    }
    rewind();
}

// 0x80090A30
RescueCall* CallBoard::getCurrent()
{
    if (mReadPosition == unk18.end()) {
        return 0;
    }
    return mReadPosition;
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE8FC = 0;
int lbl_803BE900 = 0;
int lbl_803BE904 = 0;
int lbl_803BE908 = 0xB1BA;  // unreferenced

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
