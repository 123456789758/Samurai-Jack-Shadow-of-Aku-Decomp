#line 2 "c:/ad/jack/src/jackmain/callboard.cpp"
// The file name is made up (the original's isn't known).
// The board where enemies post rescue calls. The names are made up; the functions whose purpose is
// unknown keep their address names.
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
    return mCalls.begin() == mCalls.end();
}

// 0x8009085C
void CallBoard::rewind()
{
    mReadPosition = mCalls.end();
}

// 0x8008F984
void CallBoard::fn_8008F984(CritterAI* ai)
{
    // NON-MATCHING: 16 of 264 instructions differ (ours has 1 more), starting before the call to
    // getXAxis.
    Vec pos = ai->mCritter->mPosition;
    Critter* player = (Critter*)g_sim->playerCritter;
    Vec playerPos = player->mPosition;
    Vec back = -((Critter*)g_sim->playerCritter)->getRotation().getXAxis();
    scaleToLength(back, distanceBetween(pos, playerPos) / 3.0f);
    RescueCall call;
    call.mId = 0;
    call.mCaller = ai;
    call.mPoint = playerPos + back;
    mCalls.push_back(call);
    rewind();
}

// 0x8008FDA0
void CallBoard::fn_8008FDA0(CritterAI* ai)
{
    // NON-MATCHING: 23 of 257 instructions differ (ours has 1 more), starting before the call to
    // getXAxis.
    Vec pos = ai->mCritter->mPosition;
    Critter* player = (Critter*)g_sim->playerCritter;
    Vec playerPos = player->mPosition;
    Vec front = ((Critter*)g_sim->playerCritter)->getRotation().getXAxis();
    scaleToLength(front, distanceBetween(pos, playerPos) / 3.0f);
    RescueCall call;
    call.mId = 0;
    call.mCaller = ai;
    call.mPoint = playerPos + front;
    mCalls.push_back(call);
    rewind();
}

// 0x800901A0
void CallBoard::post(CritterAI* ai, const RescueCall& call)
{
    mCalls.push_back(call);
    rewind();
}

// 0x80090428
void CallBoard::update()
{
    mCalls.clear();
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
    if (mReadPosition == mCalls.end() && mCalls.begin() != mReadPosition) {
        mReadPosition = mCalls.begin();
    } else if (mReadPosition != mCalls.end() && mCalls.begin() != mCalls.end()) {
        mReadPosition++;
    } else {
        mReadPosition = mCalls.end();
        return 0;
    }
    return mReadPosition;
}

// 0x800909A0
void CallBoard::removeCurrent()
{
    if (mReadPosition != mCalls.end()) {
        mCalls.erase(mReadPosition);
    }
    rewind();
}

// 0x80090A30
RescueCall* CallBoard::getCurrent()
{
    if (mReadPosition == mCalls.end()) {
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
