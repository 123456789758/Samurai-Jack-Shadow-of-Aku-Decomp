#line 2 "c:/ad/jack/src/jackmain/unk_800654EC.cpp"
// A timer task that keeps whether the player can see a character (a sweep between them, within
// 25 units), and whether it is in view. The tasks spread themselves over the frames: each waits
// as many frames as there are of them. All names are placeholders (see CLAUDE.md).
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

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

void fn_8015BC74(const Vec& a, const Vec& b, const Vec4& color, int c);  // a debug line
const Struct_8018227C_Planes* fn_8016ACE0();  // the view's planes
extern Vec4 lbl_80389174;

unsigned long lbl_803BE5B4 = 0;  // the number of tasks
int lbl_803BE5B8 = 0;
int lbl_803BE5BC = 0;
int lbl_803BE5C0 = 0;
int lbl_803BE5C4 = 0xB1BA;

// Links a task into the bucket of the frame in delay frames (Class_80191558::fn_80191498)
static inline void fn_800654EC_inline(Class_80191558* t, unsigned long delay)
{
    Class_80192DE8* mgr = t->unk8;
    int frame = mgr->unk0 + delay;
    t->unkC = frame;
    if (delay == 0) {
        if (mgr->unk8 < 0) {
            t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
        } else {
            t->fn_80191558_inline4(mgr->unk1C + t->unk10_b);
        }
    } else if (delay < 64) {
        t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
    } else {
        t->fn_80191558_inline4(&mgr->unk91C);
    }
}

class Class_800654EC : public Class_80191558 {
public:
    Class_800654EC(Class_800683D4* c);
    virtual ~Class_800654EC();
    virtual void fn_801916B8();
    int fn_80065604();   // whether something is between it and the player
    bool fn_80065C20();  // in view
    int fn_80065C74();   // the player can see it

    int unk18;
    Class_801960B8_Ref<Class_800683D4> unk1C;  // the character
};

Class_800654EC::Class_800654EC(Class_800683D4* c)
    : Class_80191558(c->Class_80191558::unk8, 6), unk18(0), unk1C(c)
{
    fn_800654EC_inline(this, ++lbl_803BE5B4);
}

int Class_800654EC::fn_80065604()
{
    // NON-MATCHING: the original jumps to the body on `ble` and sets 0 in the fall-through
    // (`li r3, 0`), where this hoists the 0 and tests `cror` + `bns`; an early `return 0` on
    // `> 625.0f` gives that branch but changes the register allocation
    Vec p = ((Class_800683D4*)lbl_803C020C->playerCritter)->unk7C;
    Vec o = unk1C->unk7C;
    Struct_80149624_Hit hit;
    Vec d = p - o;
    int r = 0;
    if (fn_vecops_inline(d, d) <= 625.0f) {
        fn_8015BC74(p, o, lbl_80389174, 1);
        r = fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk1C.fn_801960B8_inline2(), p, o, 0.0f, 0.0f, 0.0f, 0x40, &hit);
    }
    return r;
}

void Class_800654EC::fn_801916B8()
{
    if (unk1C.fn_801960B8_inline2() != lbl_803C020C->playerCritter && !unk1C->unk134->unk1B4) {
        unk18 = fn_80065604() ^ 1;
        fn_800654EC_inline(this, lbl_803BE5B4);
    }
}

Class_800654EC::~Class_800654EC()
{
    lbl_803BE5B4--;
    if (fn_80191558_inline()) {
        if (fn_80191558_inline()) {  // the original tests it twice
            fn_801913F8();
        }
    }
}

bool Class_800654EC::fn_80065C20()
{
    return fn_8018227C(fn_8016ACE0(), (const Struct_8018227C_Box*)unk1C.fn_801960B8_inline2()) != 0;
}

int Class_800654EC::fn_80065C74()
{
    return unk18;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
