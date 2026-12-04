#line 2 "c:/ad/jack/src/jackmain/unk_8008F984.cpp"
// The board where enemies post rescue calls. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 2 of 17 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <vector>
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8003F26C.h"
#include "jackmain/unk_8008F984.h"
#include "elem/unk_basicstring.h"

bool Class_80090868::fn_80090844()
{
    return unk18.begin() == unk18.end();
}

void Class_80090868::fn_8009085C()
{
    unk28 = unk18.end();
}

void Class_80090868::fn_8008F984(Class_80044144* ai)
{
    // NON-MATCHING: 16 of 264 instructions differ (ours has 1 more), starting before the call to
    // getXAxis.
    Vec c = ai->unk28->mPosition;
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
    Vec pp = p->mPosition;
    Vec f = -((Class_800683D4*)g_sim->playerCritter)->getRotation().getXAxis();
    fn_vecops_inline2(f, fn_vecops_inline3(c, pp) / 3.0f);
    Struct_80090868_Call call;
    call.unk0 = 0;
    call.unk4 = ai;
    call.unk8 = pp + f;
    unk18.push_back(call);
    fn_8009085C();
}

void Class_80090868::fn_8008FDA0(Class_80044144* ai)
{
    // NON-MATCHING: 23 of 257 instructions differ (ours has 1 more), starting before the call to
    // getXAxis.
    Vec c = ai->unk28->mPosition;
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
    Vec pp = p->mPosition;
    Vec f = ((Class_800683D4*)g_sim->playerCritter)->getRotation().getXAxis();
    fn_vecops_inline2(f, fn_vecops_inline3(c, pp) / 3.0f);
    Struct_80090868_Call call;
    call.unk0 = 0;
    call.unk4 = ai;
    call.unk8 = pp + f;
    unk18.push_back(call);
    fn_8009085C();
}

void Class_80090868::fn_800901A0(Class_80044144* ai, const Struct_80090868_Call& call)
{
    unk18.push_back(call);
    fn_8009085C();
}

void Class_80090868::update()
{
    unk18.clear();
    if (isScheduled()) {
        unlink();
    }
    mFrame = mManager->mFrame + 30;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

Class_80090868::Class_80090868()
{
    fn_8009085C();
}

Class_80090868::Class_80090868(TaskManager* mgr)
{
    setManager(mgr);
    fn_8009085C();
}

Struct_80090868_Call* Class_80090868::fn_80090930()
{
    if (unk28 == unk18.end() && unk18.begin() != unk28) {
        unk28 = unk18.begin();
    } else if (unk28 != unk18.end() && unk18.begin() != unk18.end()) {
        unk28++;
    } else {
        unk28 = unk18.end();
        return 0;
    }
    return unk28;
}

void Class_80090868::fn_800909A0()
{
    if (unk28 != unk18.end()) {
        unk18.erase(unk28);
    }
    fn_8009085C();
}

Struct_80090868_Call* Class_80090868::fn_80090A30()
{
    if (unk28 == unk18.end()) {
        return 0;
    }
    return unk28;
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
