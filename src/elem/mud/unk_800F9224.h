#ifndef ELEM_MUD_UNK_800F9224_H
#define ELEM_MUD_UNK_800F9224_H
// A cell of the cell and portal graph (elem/mud/cellportalgraph.cpp): what is in it (in a
// bounding box tree), its portals and antiportals, and the shadows and lights in it. The
// renderables call it a zone (elem/mud/unk_80132524.cpp gathers lights and shadows from it). Not
// a #pragma interface header: the cell graph emits the destructor where it needs it, and the
// constructor is always inlined. All names are placeholders (see CLAUDE.md).
#include <vector>
#include "elem/bent/circular.h"
#include "elem/bent/unk_8017CF2C.h"

class Class_80133938;
class Class_80139D7C;
class Class_800FB5C8;
class Class_800FB764;
struct Struct_80132764_Light;

// A plane (elem/bent/unk_8018D264.cpp): points p with dot(normal, p) + unkC == 0 lie on it
struct Struct_8018D264 {
    Struct_8018D264() {}
    ~Struct_8018D264() {}

    Vec unk0;  // normal
    float unkC;
};

// A frustum: up to 16 planes (the bounding box tree's queries take it, elem/bent/unk_801821CC.cpp)
struct Struct_8018227C_Planes {
    Struct_8018227C_Planes() : unk100(0) {}
    void fn_800F8230_inline(const Struct_8018D264& p) { unk0[unk100++] = p; }  // adds a plane

    Struct_8018D264 unk0[16];
    int unk100;  // number of planes
};

// Something in a cell: a leaf of the cell's tree, on the cell's list
struct Struct_800F70E0_Entry : public Class_8017DEF8, public Class_80182020_Node<Struct_800F70E0_Entry> {
    Class_80133938* unk60;  // the renderable
    int unk64;
};

// A cell's record in the level data
struct Struct_800FB70C {
    int unk0;  // offset of the name (from unk0), or 0
    unsigned long unk4;  // flags
    int unk8;
    char unkC[0x30];
    int unk3C;  // lights
    int unk40;  // offset of their ids (from unk40)
};

struct Struct_80132914_Zone {
    Struct_80132914_Zone();  // inline, in elem/mud/cellportalgraph.cpp
    ~Struct_80132914_Zone() {}  // NON-MATCHING: first draft (out of line in the original, at 800FB40C)
    void fn_800F9224(Class_80133938* addItem);  // the names are from asserts
    void fn_800F945C(Class_80133938* r);
    void fn_800F9558(Class_80139D7C* s);  // takes the shadow out
    void fn_800F99D4(int frame);  // gets it ready for a frame
    void fn_800FA500(Class_80139D7C* s);  // finds what a single shadow falls on
    void fn_800FB70C(Class_800FB764* graph, const Struct_800FB70C* rec);
    int fn_800FB9C0(const Class_80039DD0& box);  // hidden by an antiportal
    Struct_80132914_Zone* fn_800FBC50(const Vec& from, const Vec& to);  // the cell to reaches

    Class_80182020 unk0;  // what is in it (Struct_800F70E0_Entry's list nodes)
    int unk8;  // how many
    Class_80182020* unkC;  // the next one to look at
    Class_800FB764* unk10;  // the graph
    std::vector<Class_800FB5C8*> unk14;  // portals
    std::vector<Class_800FB5C8*> unk24;  // antiportals
    std::vector<Struct_8018227C_Planes> unk34;  // what the antiportals hide this frame
    std::vector<Class_80139D7C*> unk44;  // shadows
    int unk54;
    Class_8017D3F8 unk58;  // what is in it
    std::vector<Struct_80132764_Light*> unkB8;  // lights
    int unkC8;  // being drawn
    int unkCC;  // flag 1 of its record
    int unkD0;
    int unkD4;  // the frame it is ready for
    char unkD8[0x50];  // name
};

#endif
