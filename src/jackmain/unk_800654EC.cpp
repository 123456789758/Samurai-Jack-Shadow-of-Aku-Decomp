#line 2 "c:/ad/jack/src/jackmain/unk_800654EC.cpp"
// A timer task that keeps whether the player can see a character (a sweep between them, within
// 25 units), and whether it is in view. The tasks spread themselves over the frames: each waits
// as many frames as there are of them. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/unk_80149624.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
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

unsigned long lbl_803BE5B4 = 0;  // the number of tasks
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

class Class_800654EC : public Task {
public:
    Class_800654EC(Class_800683D4* c);
    virtual ~Class_800654EC();
    virtual void update();
    int fn_80065604();   // whether something is between it and the player
    bool fn_80065C20();  // in view
    int fn_80065C74();   // the player can see it

    int unk18;
    WeakRef<Class_800683D4> unk1C;  // the character
};

Class_800654EC::Class_800654EC(Class_800683D4* c)
    : Task(c->Task::mManager, 6), unk18(0), unk1C(c)
{
    fn_800654EC_inline(this, ++lbl_803BE5B4);
}

int Class_800654EC::fn_80065604()
{
    // NON-MATCHING: the original jumps to the body on `ble` and sets 0 in the fall-through
    // (`li r3, 0`), where this hoists the 0 and tests `cror` + `bns`; an early `return 0` on
    // `> 625.0f` gives that branch but changes the register allocation
    Vec p = ((Class_800683D4*)g_sim->playerCritter)->mPosition;
    Vec o = unk1C->mPosition;
    SweepHit hit;
    Vec d = p - o;
    int r = 0;
    if (fn_vecops_inline(d, d) <= 625.0f) {
        queueLine(p, o, g_redF, 1);
        r = fn_80149624((BoxTree*)g_sim->things, unk1C.get(), p, o, 0.0f, 0.0f, 0.0f, 0x40, &hit);
    }
    return r;
}

void Class_800654EC::update()
{
    if (unk1C.get() != g_sim->playerCritter && !unk1C->unk134->unk1B4) {
        unk18 = fn_80065604() ^ 1;
        fn_800654EC_inline(this, lbl_803BE5B4);
    }
}

Class_800654EC::~Class_800654EC()
{
    lbl_803BE5B4--;
    if (isScheduled()) {
        if (isScheduled()) {  // the original tests it twice
            unlink();
        }
    }
}

bool Class_800654EC::fn_80065C20()
{
    return isBoxVisible(getClipPlanes(), (const Box*)unk1C.get()) != 0;
}

int Class_800654EC::fn_80065C74()
{
    return unk18;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
