#ifndef ELEM_MUD_RENDERER_H
#define ELEM_MUD_RENDERER_H
#include "elem/macros.h"
#pragma interface
// The file name is made up (the original's isn't known).
// The renderer (elem/mud/Renderer.cpp): it gathers the visible renderables into lists, sorts them
// by material or depth and draws them, with the sky and the fog. Renderer follows the real file
// name and initializeRenderer (__FUNCTION__); the settings' names are real, the rest made up.
#include <vector>
#include <algorithm>
#include "elem/mud/renderable.h"
#include "elem/mud/sector.h"
#include "elem/settings.h"
#include "elem/mud/renderlists.h"
#include "elem/mud/cellid.h"

class Renderer;

struct FogSettings {
    /* 0x00 */ int unk0;
    /* 0x04 */ float mStart;
    /* 0x08 */ float mEnd;
    /* 0x0C */ Vec4 mColor;
};

struct FartherFirst {
    // 0x8013601C
    bool operator()(const DrawItem& left, const DrawItem& right) const { return left.mDepth > right.mDepth; }
};

struct ByMaterial {
    // 0x80136034
    bool operator()(const DrawItem& left, const DrawItem& right) const {
        return left.mMaterial > right.mMaterial;
    }
};

class Renderer {
public:
    Renderer();
    void drawList(unsigned long mask, DrawList& items);  // draws the items with a flag in mask
    void initializeRenderer(const RenderLevelDef* level, void* arg);  // real (__FUNCTION__)
    void sortItems(DrawItem* begin, DrawItem* end);  // sorts around floors
    void renderFrame();
    void gatherVisible(void* arg);  // into mOpaque and mTransparent
    void drawSkyContents(struct LevelCell* sky, const Vec* eye);
    void drawSky();  // draws the sky
    void shutdown();
    void fn_80135FF8();
    void sortByDepth(DrawList& items);
    void sortByMaterial(DrawList& items);
    void setFog(const FogSettings& fog);

    /* 0x00 */ unsigned long mFrame;
    /* 0x04 */ int mSectorCount;
    /* 0x08 */ int unk8;
    /* 0x0C */ int mSkyClears;  // the sky doesn't draw a cube: clear the screen to mClearColor
    /* 0x10 */ Sector* mSectors;
    /* 0x14 */ Vec mEye;
    /* 0x20 */ Vec4 mClearColor;
    /* 0x30 */ char unk30[0x4];
    /* 0x34 */ float mFogStart;
    /* 0x38 */ float mFogEnd;  // no fog unless it is positive
    /* 0x3C */ Vec4 mFogColor;
    /* 0x4C */ char unk4C[0x14];
    /* 0x60 */ void* mCellGraph;  // a CellPortalGraph (sim.h's SimRenderer reaches it)
    /* 0x64 */ Vec mSkyEye;  // where the sky is seen from (the level's, in hundredths)
    /* 0x70 */ CellId mSkyCell;
    /* 0x74 */ DrawList mSkyOpaque;
    /* 0x84 */ DrawList mSkyTransparent;
    /* 0x94 */ DrawList mOpaque;
    /* 0xA4 */ DrawList mTransparent;
};

void deleteGraph(void* scene, int flags);  // deletes it
void findCellLights(void* scene);
void* findResource(void* fileSet, unsigned long type, const char* name);

// 0x80135F48
inline void Renderer::shutdown()
{
    mSkyCell.set(0xFFFF);
    if (mSectors) {
        delete[] mSectors;
        mSectors = 0;
    }
    mSectorCount = 0;
    if (mCellGraph) {
        deleteGraph(mCellGraph, 3);
    }
    mCellGraph = 0;
}

// 0x80135FF8
inline void Renderer::fn_80135FF8()
{
    findCellLights(mCellGraph);
}

extern SettingHandle g_oldStyleSorting;  // "renderer/old style sorting"

// 0x8013604C
// The farthest first: around floors, or by depth alone with the old style sorting
inline void Renderer::sortByDepth(DrawList& items)
{
    if (!g_oldStyleSorting.getValue()) {
        sortItems(items.begin(), items.end());
    } else {
        std::sort(items.begin(), items.end(), FartherFirst());
    }
}

// 0x801360A4
inline void Renderer::sortByMaterial(DrawList& items)
{
    std::sort(items.begin(), items.end(), ByMaterial());
}

// 0x801360DC
// Starts no later than it ends
inline void Renderer::setFog(const FogSettings& fog)
{
    mFogStart = fog.mStart > fog.mEnd ? fog.mEnd : fog.mStart;
    mFogEnd = fog.mEnd;
    mFogColor = fog.mColor;
}

// 0x8013612C (unreferenced)
inline void* findSurface(void* fileSet, const char* name)
{
    return findResource(fileSet, FOURCC('s', 'u', 'r', 'f'), name);
}

#endif
