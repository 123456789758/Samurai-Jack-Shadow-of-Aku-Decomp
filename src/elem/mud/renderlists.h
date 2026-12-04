#ifndef ELEM_MUD_RENDERLISTS_H
#define ELEM_MUD_RENDERLISTS_H
// The file name is made up (the original's isn't known).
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
    /* 0x00 */ int mCollisionOffset;  // the collision section (self-relative)
    /* 0x04 */ int mGraphOffset;  // the level's node graph (NodeGraphDef, self-relative)
    /* 0x08 */ float mSkyViewpoint;  // where the sky is seen from (x100)
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ char unk14[0x2];
    /* 0x16 */ unsigned short mSky;  // a cell
    /* 0x18 */ int mCellCount;  // cells
    /* 0x1C */ int mCellsOffset;  // offset of the cells (CellRecord, elem/mud/cell.h; self-relative)
    /* 0x20 */ int mPortalCount;  // portals
    /* 0x24 */ int mPortalsOffset;  // offset of the portals (0x28 each, self-relative)
    /* 0x28 */ int mSectorCount;  // sectors
    /* 0x2C */ int mSectorsOffset;  // offset of the sectors (SectorDef, elem/mud/sector.h; self-relative)
    /* 0x30 */ int unk30;
};

#endif
