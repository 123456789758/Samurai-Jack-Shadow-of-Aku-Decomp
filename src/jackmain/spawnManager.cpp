#line 2 "c:/ad/jack/src/jackmain/spawnManager.cpp"
// The spawn manager (jackmain/spawnManager.h): characters are queued (the critter generators of
// jackmain/pignodes.cpp) and made nearest first, as long as fewer than maxSurroundingCritter are
// around or a queued one is nearer than the farthest one it made (which then goes). The names are
// made up; the functions whose purpose is unknown keep their address names.
// NON-MATCHING: 11 of 32 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <vector>
#include <algorithm>
#include "elem/bent/debug.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/spawnManager.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

TaskManager* getMainScheduler();  // the game's scheduler (jackmain/game.cpp)
extern int g_maxSurrounding;  // maxSurroundingCritter (jackmain/playercontroller.cpp)

SpawnManager* g_spawnManager = 0;

static inline float distanceOf(const Vec& left, const Vec& right)  // distance
{
    float deltaX = left.mX - right.mX;
    float deltaY = left.mY - right.mY;
    float deltaZ = left.mZ - right.mZ;
    return fastSqrt(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
}

// 0x800CD51C
bool nearerToPlayer(Critter* critter, Critter* critter2)  // a is nearer to the player
{
    const Vec& pos = ((Thing*)g_sim->playerCritter)->mPosition;
    return distanceOf(critter->mPosition, pos) < distanceOf(critter2->mPosition, pos);
}

// 0x800CD5D4
SpawnManager::SpawnManager() : Task(getMainScheduler(), 5)
{
    mQueue.clear();
    mMade.clear();
    mMadeCount = 0;
    mFarthest = 0;
    mNearestQueued = 0;
    start();
}

// 0x800CD71C
SpawnManager::~SpawnManager()
{
    mMade.clear();
    mQueue.clear();
    if (isScheduled()) {
        if (isScheduled()) {
            unlink();
        }
    }
}

// 0x800CD92C
void SpawnManager::forgetAll()
{
    mQueue.clear();
    mMade.clear();
    mMadeCount = 0;
    mFarthest = 0;
    mNearestQueued = 0;
}

// 0x800CD9F8
void SpawnManager::queue(const CritterDesc* desc)
{
    mQueue.push_back(*desc);
}

// 0x800CDE4C
void SpawnManager::critterGone(Critter* deadCritter)
{
    ELEM_ASSERT_MSG(104, deadCritter, "this is a NULL critter");
    for (std::vector<CritterRef>::iterator it = mMade.begin(); it != mMade.end(); ++it) {
        if (deadCritter == it->get()) {
            mMade.erase(it);
            mMadeCount--;
            return;
        }
    }
}

// 0x800D1160
bool descNearerToPlayer(const CritterDesc& desc, const CritterDesc& desc2)  // a is nearer to the player
{
    const Vec& pos = ((Thing*)g_sim->playerCritter)->mPosition;
    return distanceOf(desc.mPosition, pos) < distanceOf(desc2.mPosition, pos);
}

// 0x800D1218
void SpawnManager::sortQueue()
{
    std::sort(mQueue.begin(), mQueue.end(), descNearerToPlayer);
}

// 0x800D1248
void SpawnManager::sortMade()
{
    std::sort(mMade.begin(), mMade.end(), nearerToPlayer);
}

// 0x800CE00C
Critter* SpawnManager::fn_800CE00C()
{
    // NON-MATCHING: 84 of 342 instructions differ (ours has 20 more), starting before the call to
    // CritterDesc::make.
    int found = 0;
    if (mQueue.empty()) {
        return 0;
    }
    Critter* crit = mQueue.begin()->make(&found);
    ELEM_ASSERT(133, crit);
    if (!crit) {
        return 0;
    }
    crit->mLeashDistance = 100.0f;
    mMadeCount++;
    mQueue.erase(mQueue.begin());
    if (mMadeCount > g_maxSurrounding) {
        Critter* c = mMade[mMade.size() - 1];
        ELEM_ASSERT(155, c);
        c->remove();
    }
    mMade.push_back(CritterRef(crit));
    sortMade();
    sortQueue();
    return crit;
}

// 0x800CE514
void SpawnManager::update()
{
    sortQueue();
    sortMade();
    Vec pos = ((Thing*)g_sim->playerCritter)->mPosition;
    float farthest = 100.0f;
    float queued = 100.0f;
    if (!mQueue.empty()) {
        mNearestQueued = mQueue.begin();
    } else {
        mNearestQueued = 0;
    }
    if (!mMade.empty()) {
        mFarthest = mMade[mMade.size() - 1];
    } else {
        mFarthest = 0;
    }
    if (mNearestQueued) {
        queued = distanceOf(mNearestQueued->mPosition, pos) + 0.5f;
    }
    if (mFarthest) {
        farthest = distanceOf(mFarthest->mPosition, pos);
    }
    while (farthest > queued || mMadeCount < g_maxSurrounding) {
        if (!fn_800CE00C()) {
            break;
        }
        if (!mQueue.empty()) {
            mNearestQueued = mQueue.begin();
        } else {
            mNearestQueued = 0;
        }
        if (!mMade.empty()) {
            mFarthest = mMade[mMade.size() - 1];
        } else {
            mFarthest = 0;
        }
        if (mNearestQueued) {
            queued = distanceOf(mNearestQueued->mPosition, pos) + 1.0f;
        } else {
            queued = 100.0f;
        }
        if (mFarthest) {
            farthest = distanceOf(mFarthest->mPosition, pos);
        } else {
            farthest = 100.0f;
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEDE4 = 0;
int lbl_803BEDE8 = 0;
int lbl_803BEDEC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
