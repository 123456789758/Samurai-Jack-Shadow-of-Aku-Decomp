#ifndef ELEM_MUD_SIM_H
#define ELEM_MUD_SIM_H
// The simulation: the level and the objects in it (elem/mud/sim.cpp). The member names that are
// known come from its destructor's asserts. All other names are placeholders (see CLAUDE.md).
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
// Not the node graph header: six files that include this one have no "NULL" from it in .rodata
// (elem/mud/nodegraph.h); the others include it themselves, in front of this header.
class Class_80110DEC;
class Class_8011127C;

class Class_800F67EC;   // camera stack
class Class_800FE7E4;   // fader
class Class_80156C58;   // effect graph

// The overlays by name (jackmain/unk_800D46E4.h implements it; its vtable and these inline copies
// are emitted there)
class Class_80142760_E4 {
public:
    virtual ~Class_80142760_E4() {}
    virtual void fn_800D60F0(const char* name) {}  // starts one
    virtual void fn_800D60F4(const char* name) {}  // stops one
    virtual int fn_800D60F8() { return 0; }
    virtual int fn_800D6100() { return 0; }
};

struct Struct_801431E0 {
    Struct_801431E0();

    int unk0;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
};

struct Struct_80142760 {
    Struct_80142760() {}
    ~Struct_80142760() {}

    char unk0[0x10];
};

// Sixteen of them and a count (its constructor clears the count after the array: the store goes
// through the array's address)
struct Struct_80142760_List {
    Struct_80142760_List() : unk100(0) {}

    Struct_80142760 unk0[16];
    int unk100;
};

// The renderer's parts that other files use
struct Struct_80142760_Renderer {
    char unk0[0x60];
    void* unk60;  // the cell graph
};

class Class_80142760 : public Class_8018C4F8 {
public:
    Class_80142760();
    virtual int fn_8018C65C(Class_8018C5B0* obj);
    virtual int fn_8018C664(Class_8018C5B0* obj);
    virtual ~Class_80142760();

    void fn_80142F80(Class_80156C58* g);  // adds an effect graph
    void fn_80143204(const char* name);
    int fn_80143240(const char* name);
    Class_80110DEC* fn_801432C4(const char* name);
    Class_80110DEC* fn_8014334C(const char* name);

    char unkC[0x50];  // name
    char unk5C[0x54];
    Class_80192DE8* scheduler;
    Class_800F67EC* cameraStack;
    void** unkB8;
    void** unkBC;
    void* things;
    void* playerThing;
    void* playerCritter;
    Class_80182020 unkCC;
    Class_800FE7E4* fader;
    Struct_80142760_Renderer* renderer;
    Struct_801431E0* unkDC;
    Class_8011127C* levelGraph;
    Class_80142760_E4* unkE4;
    std::vector<void*> unkE8;
    void* thingsToDelete;
    int unkFC;
    int unk100;
    std::vector<Class_80156C58*> fxGraphs;
    Struct_80142760_List unk114;
};

extern Class_80142760* lbl_803C020C;

#endif
