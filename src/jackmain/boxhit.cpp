#line 2 "c:/ad/jack/src/jackmain/boxhit.cpp"
// The file name is made up (the original's isn't known).
// Hits what a moving box touches: a hit message to everything it overlaps, unless something is in
// the way. Nothing calls it. The names are made up, and the unmatched functions keep their address
// names.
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
    BoxHitMessage(Thing* from, const Vec& p) : unk0(3), unk4(from), unk8(p)
    {
        
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Thing* unk4;
    /* 0x08 */ Vec unk8;
};

void fn_8006C418(const MovingBox* b, const BoxHitter* s)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 83 of 170 instructions differ
    // (ours has 3 fewer), starting before the call to AABox::makeEmpty.
    Thing* self = s->unk4;
    int sight;
    if (self) {
        sight = self->asCritter();
    } else {
        sight = 0;
    }
    BoxHit hit;
    AABox box;
    b->unk80.fn_8017EBC0(b->unk0[0], box);
    BoxTreeLeafVector found(0);
    unsigned long n = findThingsInBox((BoxTree*)g_sim->things, box, found);
    if (!n) {
        return;
    }
    for (unsigned long i = 0; n > i; i++) {
        Thing* o = (Thing*)(SweepHit*)found.begin()[i];
        if (o == self || !o->testBox((void*)&b->unk80, b->unk0, 0x8000, &hit)) {
            continue;
        }
        if (sight && o->asCritter()) {
            SweepHit h;
            if (fn_80149624((BoxTree*)g_sim->things, self, self->mPosition, hit.unk0, 0.0f, 0.1f, 0.1f, 0x3010, &h)) {
                continue;
            }
        }
        BoxHitMessage msg(s->unk4, hit.unk0);
        o->handleMessage(&msg);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
