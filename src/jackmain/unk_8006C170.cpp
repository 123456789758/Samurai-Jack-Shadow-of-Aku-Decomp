#line 2 "c:/ad/jack/src/jackmain/unk_8006C170.cpp"
// What it takes to make a character: its species, where it goes, its controller, what made it.
// All names are placeholders (see CLAUDE.md).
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
#include "elem/unk_basicstring.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8003F26C.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

Struct_800683D4_Params* fn_800D23EC(const char* name);  // finds a species (jackmain/species.cpp)
void fn_800D2678(Struct_800683D4_Params* p);             // loads it

int lbl_803BE61C = 0;
int lbl_803BE620 = 0;
int lbl_803BE624 = 0;

Struct_8006C170::Struct_8006C170()
    : unk0(0), unk8(0), unkC(0), unk10(0), unk14(0.0f, 0.0f, 0.0f), unk20(0.0f, 0.0f, 0.0f, 1.0f),
      unk30(0), unk34(0), unk38(0), unk3C(0), unk40(0), unk44(0), unk48(0)
{
}

Struct_8006C170::~Struct_8006C170()
{
}

Class_800683D4* Struct_8006C170::fn_8006C204(int* ok)
{
    if (!unk8) {
        if (ok) {
            *ok = 0;
        }
        return 0;
    }
    if (((Class_80066F58_Spawner*)g_sim->unkFC)->fn_v02(this)) {
        ((Class_80066F58_Spawner*)g_sim->unkFC)->fn_v00(this);
        if (ok) {
            *ok = 1;
        }
        return 0;
    }
    Class_800683D4* c = new Class_800683D4(this);
    if (ok) {
        *ok = c != 0;
    }
    return c;
}

Struct_800683D4_Params* fn_8006C2DC(const char* name)
{
    Struct_800683D4_Params* p = fn_800D23EC(name);
    if (p) {
        fn_800D2678(p);
    }
    return p;
}

Class_8006BB78* fn_8006C318()
{
    return new Class_80044144;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
