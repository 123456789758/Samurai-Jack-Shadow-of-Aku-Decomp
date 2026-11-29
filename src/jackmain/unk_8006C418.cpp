#line 2 "c:/ad/jack/src/jackmain/unk_8006C418.cpp"
// Hits what a moving box touches: a hit message to everything it overlaps, unless something is in
// the way. Nothing calls it. All names are placeholders (see CLAUDE.md).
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

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

unsigned long fn_8014928C(Class_8017D3F8* tree, const Class_80039DD0& box, Class_8017D3F8_Vec& out);

int lbl_803BE648 = 0;
int lbl_803BE64C = 0;
int lbl_803BE650 = 0;
int lbl_803BE654 = 0xB1BA;

// A box and where it moves (a matrix and its inverse)
struct Struct_8006C418_Box {
    Mat unk0[2];
    Class_80039DD0 unk80;
};

// What hits
struct Struct_8006C418_Src {
    int unk0;
    Class_80149CAC* unk4;
};

// Where a box test hits
struct Struct_8006C418_Hit {
    Vec unk0;
    Vec unkC;
    float unk18;
    int unk1C;
    Struct_80149624_Mat unk20;
};

// A hit message
struct Struct_8006C418_Msg {
    Struct_8006C418_Msg(Class_80149CAC* from, const Vec& p) : unk0(3), unk4(from), unk8(p)
    {
        
    }

    int unk0;
    Class_80149CAC* unk4;
    Vec unk8;
};

void fn_8006C418(const Struct_8006C418_Box* b, const Struct_8006C418_Src* s)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 83 of 170 instructions differ
    // (ours has 3 fewer), starting before the call to Class_80039DD0::fn_80039DD0.
    Class_80149CAC* self = s->unk4;
    int sight;
    if (self) {
        sight = self->fn_8014A2D8();
    } else {
        sight = 0;
    }
    Struct_8006C418_Hit hit;
    Class_80039DD0 box;
    b->unk80.fn_8017EBC0(b->unk0[0], box);
    Class_8017D3F8_Vec found(0);
    unsigned long n = fn_8014928C((Class_8017D3F8*)lbl_803C020C->things, box, found);
    if (!n) {
        return;
    }
    for (unsigned long i = 0; n > i; i++) {
        Class_80149CAC* o = (Class_80149CAC*)(Struct_80149624_Hit*)found.fn_80191A44_inline2()[i];
        if (o == self || !o->fn_8014A8AC((void*)&b->unk80, b->unk0, 0x8000, &hit)) {
            continue;
        }
        if (sight && o->fn_8014A2D8()) {
            Struct_80149624_Hit h;
            if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, self, self->unk7C, hit.unk0, 0.0f, 0.1f, 0.1f, 0x3010, &h)) {
                continue;
            }
        }
        Struct_8006C418_Msg msg(s->unk4, hit.unk0);
        o->fn_8014A464(&msg);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
