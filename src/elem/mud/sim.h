#ifndef ELEM_MUD_SIM_H
#define ELEM_MUD_SIM_H
// The file name is made up (the original's isn't known).
// The simulation: the level and the objects in it (elem/mud/sim.cpp). The member names that are
// known come from its destructor's asserts (real (assert): scheduler, cameraStack, things,
// playerThing, playerCritter, renderer, fader, levelGraph, thingsToDelete, fxGraphs).
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
// Not the node graph header: six files that include this one have no "NULL" from it in .rodata
// (elem/mud/nodegraph.h); the others include it themselves, in front of this header.
class Node;
class NodeGraph;

class CameraStack;
class Fader;  // the fader
class ThingSet;
class EffectGraph;  // an effect graph

// The overlays by name (jackmain/overlays.h implements it; its vtable and these inline copies
// are emitted there)
class OverlayManager {
public:
    // 0x800D60BC
    virtual ~OverlayManager() {}
    // 0x800D60F0
    virtual void startOverlay(const char* name) {}
    // 0x800D60F4
    virtual void stopOverlay(const char* name) {}
    // 0x800D60F8
    virtual int fn_800D60F8() { return 0; }
    // 0x800D6100
    virtual int fn_800D6100() { return 0; }
};

// What the level is asked to do next (read by elem/mud/levelmenu.cpp). The pointers are ints: their
// users still declare their own types for what they point at.
struct SimRequests {
    SimRequests();

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mPlayerStart;  // where to put the player (PlayerStart, elem/mud/nodes.cpp)
    /* 0x0C */ int unkC;
    /* 0x10 */ int mLevelRequest;  // the level to change to (LevelRequest, elem/mud/levelrequest.h)
    /* 0x14 */ int unk14;
};

struct Struct_80142760 {
    Struct_80142760() {}
    ~Struct_80142760() {}

    /* 0x00 */ char unk0[0x10];
};

// Sixteen of them and a count (its constructor clears the count after the array: the store goes
// through the array's address)
struct Struct_80142760_List {
    Struct_80142760_List() : unk100(0) {}

    /* 0x000 */ Struct_80142760 unk0[16];
    /* 0x100 */ int unk100;
};

// The renderer's parts that other files use
struct SimRenderer {
    /* 0x00 */ char unk0[0x60];
    /* 0x60 */ void* cellGraph;  // a CellPortalGraph
};

class Sim : public StageListener {
public:
    // (0x08 vtable, from StageListener)
    Sim();
    virtual int canPrepare(StagedObject* obj);
    virtual int canBeReady(StagedObject* obj);
    virtual ~Sim();

    void addEffectGraph(EffectGraph* graph);
    void setName(const char* newName);
    int activateNode(const char* name);  // in the level graph
    Node* findNode(const char* name);  // in the level graph or an effect graph
    Node* findTransformNode(const char* name);

    /* 0x00C */ char name[0x50];
    /* 0x05C */ char unk5C[0x54];
    /* 0x0B0 */ TaskManager* scheduler;
    /* 0x0B4 */ CameraStack* cameraStack;
    /* 0x0B8 */ void** unkB8;  // an allocator
    /* 0x0BC */ void** unkBC;  // an allocator
    /* 0x0C0 */ void* things;
    /* 0x0C4 */ void* playerThing;
    /* 0x0C8 */ void* playerCritter;
    /* 0x0CC */ CircularNode unkCC;
    /* 0x0D4 */ Fader* fader;
    /* 0x0D8 */ SimRenderer* renderer;
    /* 0x0DC */ SimRequests* requests;
    /* 0x0E0 */ NodeGraph* levelGraph;
    /* 0x0E4 */ OverlayManager* overlays;
    /* 0x0E8 */ std::vector<void*> objectsToDelete;  // sim objects, deleted at the end of the frame
    /* 0x0F8 */ ThingSet* thingsToDelete;
    /* 0x0FC */ int unkFC;
    /* 0x100 */ int unk100;
    /* 0x104 */ std::vector<EffectGraph*> fxGraphs;
    /* 0x114 */ Struct_80142760_List unk114;
};

extern Sim* g_sim;

#endif
