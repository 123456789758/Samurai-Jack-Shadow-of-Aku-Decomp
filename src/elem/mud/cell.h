#ifndef ELEM_MUD_CELL_H
#define ELEM_MUD_CELL_H
// The file name is made up (the original's isn't known).
// A cell of the cell and portal graph (elem/mud/cellportalgraph.cpp): what is in it (in a
// bounding box tree), its portals and antiportals, and the shadows and lights in it. The
// renderables and things call it a zone (elem/mud/renderable.cpp gathers lights and shadows
// from it). Not a #pragma interface header: the cell graph emits the destructor where it needs
// it, and the constructor is always inlined. The names in asserts are real, the rest made up.
#include <vector>
#include "elem/bent/circular.h"
#include "elem/bent/boxtree.h"
#include "elem/fixedstring.h"

class Renderable;
class Shadow;
class Portal;
class CellPortalGraph;
class Light;

// A plane (elem/bent/plane.cpp): points p with dot(normal, p) + distance == 0 lie on it
struct Plane {
    Plane() {}
    Plane(const Vec& normal, float distance) : mNormal(normal), mDistance(distance) {}
    ~Plane() {}
    Plane& operator=(const Plane& other)
    {
        mNormal.mX = other.mNormal.mX;
        mNormal.mY = other.mNormal.mY;
        mNormal.mZ = other.mNormal.mZ;
        mDistance = other.mDistance;
        return *this;
    }

    /* 0x00 */ Vec mNormal;
    /* 0x0C */ float mDistance;
};

// A frustum: up to 16 planes (the bounding box tree's queries take it, elem/bent/frustum.cpp)
struct PlaneSet {
    PlaneSet() : mCount(0) {}
    void addPlane(const Plane& plane) { mPlanes[mCount++] = plane; }
    void clear() { mCount = 0; }

    /* 0x000 */ Plane mPlanes[16];
    /* 0x100 */ int mCount;
};

// Something in a cell: a leaf of the cell's tree, on the cell's list
struct CellEntry : public BoxTreeLeaf, public CircularLink<CellEntry> {
    // (0x00 BoxTreeLeaf; 0x58 CircularLink)
    /* 0x60 */ Renderable* mRenderable;
    /* 0x64 */ int unk64;
};

// A cell's record in the level data
struct CellRecord {
    /* 0x00 */ int mNameOffset;  // offset of the name (self-relative), or 0
    /* 0x04 */ unsigned long mFlags;
    /* 0x08 */ float unk8;
    /* 0x0C */ char unkC[0xC];
    /* 0x18 */ float mClearColor[4];  // the sky cell's: the screen is cleared to it when the cell is empty
    /* 0x28 */ char unk28[0x14];
    /* 0x3C */ int mLightCount;  // lights
    /* 0x40 */ int mLightIdsOffset;  // offset of their ids (self-relative)
};

struct LevelCell {
    LevelCell();  // inline, in elem/mud/cellportalgraph.cpp
    ~LevelCell();  // elem/mud/cellportalgraph.cpp
    void addRenderable(Renderable* addItem);  // the parameter names are real (asserts)
    void removeRenderable(Renderable* r);
    void removeShadow(Shadow* shadow);  // and takes it off what it falls on
    void prepareFrame(int frame);  // gets it ready for a frame
    void findShadowReceivers(Shadow* shadow);  // finds what a single shadow falls on
    void initialize(CellPortalGraph* graph, const CellRecord* record);
    int isHidden(const AABox& box);  // behind an antiportal this frame
    LevelCell* traceCell(const Vec& from, const Vec& to);  // the cell the segment ends in

    /* 0x00 */ CircularNode mItems;  // CellEntry's list nodes
    /* 0x08 */ int mItemCount;
    /* 0x0C */ CircularNode* mNextItem;  // the next one to look at
    /* 0x10 */ CellPortalGraph* mGraph;
    /* 0x14 */ std::vector<Portal*> mPortals;
    /* 0x24 */ std::vector<Portal*> mAntiportals;
    /* 0x34 */ std::vector<PlaneSet> mHidden;  // what the antiportals hide this frame
    /* 0x44 */ std::vector<Shadow*> mShadows;  // of what is in it
    /* 0x54 */ int unk54;
    /* 0x58 */ BoxTree mTree;  // what is in it
    /* 0xB8 */ std::vector<Light*> mLights;
    /* 0xC8 */ int mDrawing;  // being drawn (a portal can lead back to it)
    /* 0xCC */ int mRecordFlag;  // flag 1 of its record
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ int mReadyFrame;
    /* 0xD8 */ FixedString<0x50> mName;
};

#endif
