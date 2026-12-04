#line 2 "c:/ad/jack/src/elem/mud/sim.cpp"
// The simulation (elem/mud/sim.h): the level, its things and effect graphs, and the update bracket.
#include "elem/macros.h"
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

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

// Two plain allocators (just a vptr each), set up by the static initializer
static VAllocator s_allocator0;
static VAllocator s_allocator1;

static float s_updateTime = 0.0f;
static float s_updateDelta = 0.0f;
static int g_inUpdate = 0;  // real (assert)

CellList getCellId(void* cells);
void getCell(void* cells, unsigned short cell);

// What a node's asPlayerLocation returns (activateNode)
class Class_80143240 : public Node {
public:
    virtual void fn_v23();
};

// 0x80142F80
void Sim::addEffectGraph(EffectGraph* graph)
{
    fxGraphs.push_back(graph);
}

// 0x801430D8
// The update bracket: things that may only happen outside an update check g_inUpdate
void beginUpdate(float dt, float time)
{
    ELEM_ASSERT(49, !g_inUpdate);
    s_updateDelta = dt;
    s_updateTime = time;
    g_inUpdate = 1;
}

// 0x8014316C
void endUpdate()
{
    ELEM_ASSERT(58, g_inUpdate);
    g_inUpdate = 0;
}

// 0x801431E0
SimRequests::SimRequests() : unk14(0), unk0(0), unk4(0), mPlayerStart(0), unkC(0), mLevelRequest(0)
{
    
}

// 0x80142760
Sim::Sim()
    : unkB8((void**)&s_allocator0), unkBC((void**)&s_allocator1), scheduler(0), cameraStack(0), things(0), playerThing(0),
      playerCritter(0), fader(0), renderer(0), requests(new SimRequests), levelGraph(0), overlays(0),
      thingsToDelete(0), unkFC(0), unk100(0)
{
    name[0] = 0;
    unk5C[0] = 0;
    addGlobalStageListener(this);
}

// 0x80142864
Sim::~Sim()
{
    ELEM_ASSERT(121, !scheduler);
    ELEM_ASSERT(122, !cameraStack);
    ELEM_ASSERT(123, !things);
    ELEM_ASSERT(124, !playerThing);
    ELEM_ASSERT(125, !playerCritter);
    ELEM_ASSERT(126, !renderer);
    ELEM_ASSERT(127, !fader);
    ELEM_ASSERT(128, !levelGraph);
    ELEM_ASSERT(129, !thingsToDelete);
    ELEM_ASSERT(130, fxGraphs.empty());
    delete requests;
    if (overlays) {
        delete overlays;
    }
}

// 0x80143204
void Sim::setName(const char* newName)
{
    strncpy(name, newName, sizeof(name));
    name[sizeof(name) - 1] = 0;
}

// 0x80143240
int Sim::activateNode(const char* name)
{
    if (name && *name) {
        Node* node = (Node*)levelGraph->findFollower(name);
        if (node) {
            Class_80143240* target = (Class_80143240*)node->asPlayerLocation();
            if (target) {
                target->fn_v23();
                return 1;
            }
        }
    }
    return 0;
}

// 0x801432C4
Node* Sim::findNode(const char* name)
{
    Node* node = 0;
    if (name && !(node = (levelGraph)->findNamedNode(name))) {
        for (EffectGraph** graph = fxGraphs.begin(); graph != fxGraphs.end(); graph++) {
            node = (*graph)->findNamedNode(name);
            if (node) {
                return node;
            }
        }
        node = 0;
    }
    return node;
}

// 0x8014334C
Node* Sim::findTransformNode(const char* name)
{
    Node* node = 0;
    if (name && !(node = (Node*)(levelGraph)->findTransformNode(name))) {
        for (EffectGraph** graph = fxGraphs.begin(); graph != fxGraphs.end(); graph++) {
            node = (Node*)(*graph)->findTransformNode(name);
            if (node) {
                return node;
            }
        }
        node = 0;
    }
    return node;
}

// 0x801433D4
CellId getZoneCell(Sim* sim, LevelCell* zone)
{
    return ((CellPortalGraph*)sim->renderer->cellGraph)->getCellId(zone);
}

// 0x80143410
void fn_80143410(Sim* sim, const CellId* cell)
{
    getCell(sim->renderer->cellGraph, cell->mIndex);
}

// 0x8014343C
void fn_8014343C(Sim* sim, unsigned short cell)
{
    getCell(sim->renderer->cellGraph, cell);
}

// 0x80143464
// Effect graphs whose data is in an object about to go away are stopped first, and restarted when
// it is back
int Sim::canPrepare(StagedObject* object)
{
    int ok = 1;
    for (EffectGraph** graph = fxGraphs.begin(); graph != fxGraphs.end(); graph++) {
        unsigned long address = *(unsigned long*)((char*)*graph + 0x30);
        if (address >= (unsigned long)object->mData && address < (unsigned long)object->mData + object->mSize) {
            (*graph)->stop(0);
            ok = 0;
        }
    }
    return ok;
}

// 0x801434EC
int Sim::canBeReady(StagedObject* object)
{
    int ok = 1;
    for (EffectGraph** graph = fxGraphs.begin(); graph != fxGraphs.end(); graph++) {
        unsigned long address = *(unsigned long*)((char*)*graph + 0x30);
        if (address >= (unsigned long)object->mData && address < (unsigned long)object->mData + object->mSize) {
            (*graph)->stop(1);
            ok = 0;
        }
    }
    return ok;
}

#include "elem/unk_static88.h"
