#ifndef ELEM_MUD_UNK_80133D28_H
#define ELEM_MUD_UNK_80133D28_H
// What the renderer (elem/mud/Renderer.cpp) and the cell graph (elem/mud/cellportalgraph.cpp)
// share: the lists of renderables to draw and the level data
#include <vector>

class Renderable;

// A renderable to draw
struct DrawItem {
    /* 0x00 */ Renderable* mRenderable;
    /* 0x04 */ int mMaterial;
    /* 0x08 */ float mDepth;
    /* 0x0C */ float mDistance;  // to its bounds
};

typedef std::vector<DrawItem> DrawList;

// The level data the renderer is set up from
struct RenderLevelDef {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ float unk8;  // where the sky is seen from (x100)
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ char unk14[0x2];
    /* 0x16 */ unsigned short unk16;  // the sky (a cell)
    /* 0x18 */ int unk18;  // cells
    /* 0x1C */ int unk1C;  // offset of the cells (0x44 each, from unk1C)
    /* 0x20 */ int unk20;  // portals
    /* 0x24 */ int unk24;  // offset of the portals (0x28 each, from unk24)
    /* 0x28 */ int unk28;  // sectors
    /* 0x2C */ int unk2C;  // offset of the sectors
    /* 0x30 */ int unk30;
};

#endif
