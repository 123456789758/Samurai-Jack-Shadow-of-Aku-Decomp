#ifndef ELEM_MUD_UNK_80133D28_H
#define ELEM_MUD_UNK_80133D28_H
// What the renderer (elem/mud/Renderer.cpp) and the cell graph (elem/mud/cellportalgraph.cpp)
// share: the lists of renderables to draw and the level data. All names are placeholders (see
// CLAUDE.md).
#include <vector>

class Class_80133938;

// A renderable to draw
struct Struct_80133D28 {
    Class_80133938* unk0;
    int unk4;    // material
    float unk8;  // depth
    float unkC;  // distance to its bounds
};

typedef std::vector<Struct_80133D28> Vec_80133D28;

// The level data the renderer is set up from
struct Struct_80133F68 {
    char unk0[0x8];
    float unk8;  // ambient color, 0-100
    float unkC;
    float unk10;
    char unk14[0x2];
    unsigned short unk16;  // the sky (a cell)
    int unk18;  // cells
    int unk1C;  // offset of the cells (0x44 each, from unk1C)
    int unk20;  // portals
    int unk24;  // offset of the portals (0x28 each, from unk24)
    int unk28;  // sectors
    int unk2C;  // offset of the sectors
    int unk30;
};

#endif
