#line 2 "c:/ad/jack/src/jackmain/unk_8006C418.cpp"
// Hits what a moving box touches: a hit message to everything it overlaps, unless something is in
// the way. Nothing calls it. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_80149624.h"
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

unsigned long findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);

int lbl_803BE648 = 0;
int lbl_803BE64C = 0;
int lbl_803BE650 = 0;
int lbl_803BE654 = 0xB1BA;

// A box and where it moves (a matrix and its inverse)
struct Struct_8006C418_Box {
    Mat unk0[2];
    AABox unk80;
};

// What hits
struct Struct_8006C418_Src {
    int unk0;
    Thing* unk4;
};

// Where a box test hits
struct Struct_8006C418_Hit {
    Vec unk0;
    Vec unkC;
    float unk18;
    int unk1C;
    HitSurface unk20;
};

// A hit message
struct Struct_8006C418_Msg {
    Struct_8006C418_Msg(Thing* from, const Vec& p) : unk0(3), unk4(from), unk8(p)
    {
        
    }

    int unk0;
    Thing* unk4;
    Vec unk8;
};

void fn_8006C418(const Struct_8006C418_Box* b, const Struct_8006C418_Src* s)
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
    Struct_8006C418_Hit hit;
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
        Struct_8006C418_Msg msg(s->unk4, hit.unk0);
        o->handleMessage(&msg);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
