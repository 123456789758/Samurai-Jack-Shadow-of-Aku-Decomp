#line 2 "c:/ad/jack/src/jackmain/visibility.cpp"
// The file name is made up (the original's isn't known).
// A timer task that keeps whether the player can see a character (a sweep between them, within 25
// units), and whether it is in view. The tasks spread themselves over the frames: each waits as
// many frames as there are of them. The names are made up, and the unmatched functions keep their
// address names.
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

void queueLine(const Vec& a, const Vec& b, const Vec4& color, int c);  // a debug line
const PlaneSet* getClipPlanes();  // the view's planes
extern Vec4 g_redF;

unsigned long g_visibilityTaskCount = 0;  // the number of tasks
int lbl_803BE5B8 = 0;
int lbl_803BE5BC = 0;
int lbl_803BE5C0 = 0;
int lbl_803BE5C4 = 0xB1BA;

// Links a task into the bucket of the frame in delay frames (Task::schedule)
static inline void fn_800654EC_inline(Task* t, unsigned long delay)
{
    TaskManager* mgr = t->mManager;
    int frame = mgr->mFrame + delay;
    t->mFrame = frame;
    if (delay == 0) {
        if (mgr->mRunningPriority < 0) {
            t->linkBefore(mgr->mFrameLists + (frame & 63));
        } else {
            t->linkBefore(mgr->mPriorityLists + t->mPriority);
        }
    } else if (delay < 64) {
        t->linkBefore(mgr->mFrameLists + (frame & 63));
    } else {
        t->linkBefore(&mgr->mLaterList);
    }
}

class VisibilityCheck : public Task {
public:
    VisibilityCheck(Critter* c);
    virtual ~VisibilityCheck();
    virtual void update();
    int fn_80065604();   // whether something is between it and the player
    bool isInView();
    int fn_80065C74();   // the player can see it

    /* 0x18 */ int unk18;
    /* 0x1C */ WeakRef<Critter> mCritter;  // the character
};

// 0x800654EC
VisibilityCheck::VisibilityCheck(Critter* critter)
    : Task(critter->Task::mManager, 6), unk18(0), mCritter(critter)
{
    fn_800654EC_inline(this, ++g_visibilityTaskCount);
}

int VisibilityCheck::fn_80065604()
{
    // NON-MATCHING: the original jumps to the body on `ble` and sets 0 in the fall-through
    // (`li r3, 0`), where this hoists the 0 and tests `cror` + `bns`; an early `return 0` on
    // `> 625.0f` gives that branch but changes the register allocation
    Vec p = ((Critter*)g_sim->playerCritter)->mPosition;
    Vec o = mCritter->mPosition;
    SweepHit hit;
    Vec d = p - o;
    int r = 0;
    if (fn_vecops_inline(d, d) <= 625.0f) {
        queueLine(p, o, g_redF, 1);
        r = fn_80149624((BoxTree*)g_sim->things, mCritter.get(), p, o, 0.0f, 0.0f, 0.0f, 0x40, &hit);
    }
    return r;
}

// 0x80065778
void VisibilityCheck::update()
{
    if (mCritter.get() != g_sim->playerCritter && !mCritter->mSpecies->mFriendly) {
        unk18 = fn_80065604() ^ 1;
        fn_800654EC_inline(this, g_visibilityTaskCount);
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
int VisibilityCheck::fn_80065C74()
{
    return unk18;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
