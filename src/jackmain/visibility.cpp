#line 2 "c:/ad/jack/src/jackmain/visibility.cpp"
// The file name is made up (the original's isn't known).
// A timer task that keeps whether the player can see a character (a sweep between them, within 25
// units), and whether it is in view. The tasks spread themselves over the frames: each waits as
// many frames as there are of them. The names are made up.
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/sweep.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

void queueLine(const Vec& from, const Vec& to, const Vec4& color, int frames);  // a debug line
const PlaneSet* getClipPlanes();  // the view's planes
extern Vec4 g_redF;

unsigned long g_visibilityTaskCount = 0;  // the number of tasks
// Unreferenced
int lbl_803BE5B8 = 0;
int lbl_803BE5BC = 0;
int lbl_803BE5C0 = 0;
int lbl_803BE5C4 = 0xB1BA;

// Links a task into the bucket of the frame in delay frames (Task::schedule)
static inline void scheduleTask(Task* task, unsigned long delay)
{
    TaskManager* mgr = task->mManager;
    int frame = mgr->mFrame + delay;
    task->mFrame = frame;
    if (delay == 0) {
        if (mgr->mRunningPriority < 0) {
            task->linkBefore(mgr->mFrameLists + (frame & 63));
        } else {
            task->linkBefore(mgr->mPriorityLists + task->mPriority);
        }
    } else if (delay < 64) {
        task->linkBefore(mgr->mFrameLists + (frame & 63));
    } else {
        task->linkBefore(&mgr->mLaterList);
    }
}

class VisibilityCheck : public Task {
public:
    VisibilityCheck(Critter* critter);
    virtual ~VisibilityCheck();
    virtual void update();
    int isBlocked();  // something is between it and the player (or the player is over 25 away)
    bool isInView();
    int canPlayerSee();

    // (0x00 Task)
    /* 0x18 */ int mVisible;  // the player can see it
    /* 0x1C */ WeakRef<Critter> mCritter;  // the character
};

// 0x800654EC
VisibilityCheck::VisibilityCheck(Critter* critter)
    : Task(critter->Task::mManager, 6), mVisible(0), mCritter(critter)
{
    scheduleTask(this, ++g_visibilityTaskCount);
}

// 0x80065604
int VisibilityCheck::isBlocked()
{
    // NON-MATCHING: the original jumps to the body on `ble` and sets 0 in the fall-through
    // (`li r3, 0`), where this hoists the 0 and tests `cror` + `bns`; an early `return 0` on
    // `> 625.0f` gives that branch but changes the register allocation
    Vec player = ((Critter*)g_sim->playerCritter)->mPosition;
    Vec pos = mCritter->mPosition;
    SweepHit hit;
    Vec delta = player - pos;
    int blocked = 0;
    if (dotProduct(delta, delta) <= 625.0f) {
        queueLine(player, pos, g_redF, 1);
        blocked = sweepTree((BoxTree*)g_sim->things, mCritter.get(), player, pos, 0.0f, 0.0f, 0.0f, 0x40, &hit);
    }
    return blocked;
}

// 0x80065778
void VisibilityCheck::update()
{
    if (mCritter.get() != g_sim->playerCritter && !mCritter->mSpecies->mFriendly) {
        mVisible = isBlocked() ^ 1;
        scheduleTask(this, g_visibilityTaskCount);
    }
}

// 0x80065B60
VisibilityCheck::~VisibilityCheck()
{
    g_visibilityTaskCount--;
    if (isScheduled()) {
        if (isScheduled()) {  // the original tests it twice
            unlink();
        }
    }
}

// 0x80065C20
bool VisibilityCheck::isInView()
{
    return isBoxVisible(getClipPlanes(), (const Box*)mCritter.get()) != 0;
}

// 0x80065C74
int VisibilityCheck::canPlayerSee()
{
    return mVisible;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
