#line 2 "c:/ad/jack/src/elem/mud/sim.cpp"
// The simulation: the level, its things and effect graphs, and the update bracket. All names
// that aren't in the asserts are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/debug.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "elem/bent/vallocator.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

// Two plain allocators (just a vptr each), set up by the static initializer
static Class_80194548 lbl_803C0204;
static Class_80194548 lbl_803C0208;

static float lbl_803BF154 = 0.0f;
static float lbl_803BF158 = 0.0f;
static int g_inUpdate = 0;  // lbl_803BF15C

Class_80107BB0_Vec4 fn_800FB90C(void* cells);
void fn_800FB8C4(void* cells, unsigned short cell);

// What a node's fn_80110A24 returns
class Class_80143240 : public Class_80110DEC {
public:
    virtual void fn_v23();
};

void Class_80142760::fn_80142F80(Class_80156C58* g)
{
    fxGraphs.push_back(g);
}

void fn_801430D8(float dt, float t)
{
#line 49
    ELEM_ASSERT(!g_inUpdate);
    lbl_803BF158 = dt;
    lbl_803BF154 = t;
    g_inUpdate = 1;
}

void fn_8014316C()
{
#line 58
    ELEM_ASSERT(g_inUpdate);
    g_inUpdate = 0;
}

Struct_801431E0::Struct_801431E0() : unk14(0), unk0(0), unk4(0), unk8(0), unkC(0), unk10(0)
{
    
}

Class_80142760::Class_80142760()
    : unkB8((void**)&lbl_803C0204), unkBC((void**)&lbl_803C0208), scheduler(0), cameraStack(0), things(0), playerThing(0),
      playerCritter(0), fader(0), renderer(0), unkDC(new Struct_801431E0), levelGraph(0), unkE4(0),
      thingsToDelete(0), unkFC(0), unk100(0)
{
    unkC[0] = 0;
    unk5C[0] = 0;
    fn_8018C670(this);
}

Class_80142760::~Class_80142760()
{
#line 121
    ELEM_ASSERT(!scheduler);
    ELEM_ASSERT(!cameraStack);
    ELEM_ASSERT(!things);
    ELEM_ASSERT(!playerThing);
    ELEM_ASSERT(!playerCritter);
    ELEM_ASSERT(!renderer);
    ELEM_ASSERT(!fader);
    ELEM_ASSERT(!levelGraph);
    ELEM_ASSERT(!thingsToDelete);
    ELEM_ASSERT(fxGraphs.empty());
    delete unkDC;
    if (unkE4) {
        delete unkE4;
    }
}

void Class_80142760::fn_80143204(const char* name)
{
    strncpy(unkC, name, sizeof(unkC));
    unkC[sizeof(unkC) - 1] = 0;
}

int Class_80142760::fn_80143240(const char* name)
{
    if (name && *name) {
        Class_80110DEC* n = (Class_80110DEC*)levelGraph->fn_801114BC(name);
        if (n) {
            Class_80143240* x = (Class_80143240*)n->fn_80110A24();
            if (x) {
                x->fn_v23();
                return 1;
            }
        }
    }
    return 0;
}

Class_80110DEC* Class_80142760::fn_801432C4(const char* name)
{
    Class_80110DEC* n = 0;
    if (name && !(n = (levelGraph)->fn_80111634(name))) {
        for (Class_80156C58** g = fxGraphs.begin(); g != fxGraphs.end(); g++) {
            n = (*g)->fn_80111634(name);
            if (n) {
                return n;
            }
        }
        n = 0;
    }
    return n;
}

Class_80110DEC* Class_80142760::fn_8014334C(const char* name)
{
    Class_80110DEC* n = 0;
    if (name && !(n = (Class_80110DEC*)(levelGraph)->fn_801116B4(name))) {
        for (Class_80156C58** g = fxGraphs.begin(); g != fxGraphs.end(); g++) {
            n = (Class_80110DEC*)(*g)->fn_801116B4(name);
            if (n) {
                return n;
            }
        }
        n = 0;
    }
    return n;
}

Struct_800FB90C fn_801433D4(Class_80142760* sim, Struct_80132914_Zone* zone)
{
    return ((Class_800FB764*)sim->renderer->unk60)->fn_800FB90C(zone);
}

void fn_80143410(Class_80142760* sim, const Struct_800FB90C* cell)
{
    fn_800FB8C4(sim->renderer->unk60, cell->unk0);
}

void fn_8014343C(Class_80142760* sim, unsigned short cell)
{
    fn_800FB8C4(sim->renderer->unk60, cell);
}

// Effect graphs in an object that's about to go away are stopped first
int Class_80142760::fn_8018C65C(Class_8018C5B0* obj)
{
    int ok = 1;
    for (Class_80156C58** g = fxGraphs.begin(); g != fxGraphs.end(); g++) {
        unsigned long a = *(unsigned long*)((char*)*g + 0x30);
        if (a >= (unsigned long)obj->unk8 && a < (unsigned long)obj->unk8 + obj->unkC) {
            (*g)->fn_80157B88(0);
            ok = 0;
        }
    }
    return ok;
}

int Class_80142760::fn_8018C664(Class_8018C5B0* obj)
{
    int ok = 1;
    for (Class_80156C58** g = fxGraphs.begin(); g != fxGraphs.end(); g++) {
        unsigned long a = *(unsigned long*)((char*)*g + 0x30);
        if (a >= (unsigned long)obj->unk8 && a < (unsigned long)obj->unk8 + obj->unkC) {
            (*g)->fn_80157B88(1);
            ok = 0;
        }
    }
    return ok;
}

#include "elem/unk_static88.h"
