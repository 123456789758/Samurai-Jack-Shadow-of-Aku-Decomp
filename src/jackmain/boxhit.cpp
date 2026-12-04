#line 2 "c:/ad/jack/src/jackmain/boxhit.cpp"
// The file name is made up (the original's isn't known).
// Hits what a moving box touches: a hit message to everything it overlaps, unless something is in
// the way. Nothing calls it. The names are made up; the functions whose purpose is unknown keep
// their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/sweep.h"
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

unsigned long findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);

int lbl_803BE648 = 0;
int lbl_803BE64C = 0;
int lbl_803BE650 = 0;
int lbl_803BE654 = 0xB1BA;

// A box and where it moves (a matrix and its inverse)
struct MovingBox {
    /* 0x00 */ Mat unk0[2];
    /* 0x80 */ AABox unk80;
};

// What hits
struct BoxHitter {
    /* 0x00 */ int unk0;
    /* 0x04 */ Thing* unk4;
};

// Where a box test hits
struct BoxHit {
    /* 0x00 */ Vec unk0;
    /* 0x0C */ Vec unkC;
    /* 0x18 */ float unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ SurfaceInfo unk20;
};

// A hit message
struct BoxHitMessage {
    BoxHitMessage(Thing* from, const Vec& point) : mType(3), mFrom(from), mPoint(point)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ Vec mPoint;
};

// 0x8006C418
void fn_8006C418(const MovingBox* moving, const BoxHitter* hitter)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 83 of 170 instructions differ
    // (ours has 3 fewer), starting before the call to AABox::makeEmpty.
    Thing* self = hitter->unk4;
    int sight;
    if (self) {
        sight = self->asCritter();
    } else {
        sight = 0;
    }
    BoxHit hit;
    AABox box;
    moving->unk80.transformBy(moving->unk0[0], box);
    BoxTreeLeafVector found(0);
    unsigned long count = findThingsInBox((BoxTree*)g_sim->things, box, found);
    if (!count) {
        return;
    }
    for (unsigned long i = 0; count > i; i++) {
        Thing* thing = (Thing*)(SweepHit*)found.begin()[i];
        if (thing == self || !thing->testBox((void*)&moving->unk80, moving->unk0, 0x8000, &hit)) {
            continue;
        }
        if (sight && thing->asCritter()) {
            SweepHit sweepHit;
            if (sweepTree((BoxTree*)g_sim->things, self, self->mPosition, hit.unk0, 0.0f, 0.1f, 0.1f, 0x3010, &sweepHit)) {
                continue;
            }
        }
        BoxHitMessage msg(hitter->unk4, hit.unk0);
        thing->handleMessage(&msg);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
