#ifndef ELEM_MUD_CELLPORTALGRAPH_H
#define ELEM_MUD_CELLPORTALGRAPH_H
// The file name is made up (the original's isn't known).
// The level's cells and the portals between them (elem/mud/cellportalgraph.cpp): what is visible
// is gathered by clipping the view frustum through the portals, cell by cell. CellPortalGraph
// follows the file name; initializeGraph and the parameter names in asserts are real, the rest
// made up.
#include "elem/mud/shadow.h"
#include "elem/mud/cellid.h"
#include "elem/mud/renderlists.h"
#include "elem/mud/cell.h"

// The plane helpers of elem/bent/plane.cpp, which has a vector class of its own (same
// layout as Vec)
class PlaneVec {
public:
    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mZ;
};

PlaneVec intersectLine(const Plane& plane, const PlaneVec& from, const PlaneVec& to);  // where the segment crosses it
void makePlane(Plane& out, const PlaneVec& first, const PlaneVec& second, const PlaneVec& third);
float pointTriangleDistSq(const Vec& point, const Vec& v0, const Vec& v1, const Vec& v2, float* st);
int isBoxFullyInside(const PlaneSet* planes, const Box* box);  // completely inside

// A portal's record in the level data
struct PortalRecord {
    /* 0x00 */ unsigned short mCells;
    /* 0x02 */ unsigned short unk2;
    /* 0x04 */ int mPointCount;  // number of points
    /* 0x08 */ int mPointsOffset;  // offset of the points (self-relative)
    /* 0x0C */ unsigned long mFlags;
    /* 0x10 */ float mColor[4];
    /* 0x20 */ float mFadeStart;  // where it starts to fade
    /* 0x24 */ float mFadeEnd;  // where it is opaque
};

// A color, compared with white
struct PortalColor {
    bool operator==(const PortalColor& other) const
    {
        return unk0 == other.unk0 && unk4 == other.unk4 && unk8 == other.unk8 && unkC == other.unkC;
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// A convex polygon and its plane
struct Polygon {
    float distanceFrom(const Vec& point, float min) const;  // stops below min

    /* 0x00 */ int mCount;
    /* 0x04 */ Vec mPoints[16];
    /* 0xC4 */ Plane mPlane;
};

// A portal, drawn as a fog surface when it is far enough (or an antiportal, flag 0x80)
class Portal : public Renderable {
public:
    // 0x800FB5A8: the implicit destructor
    // 0x800FB5C8
    Portal() : mPortalFlags(0) { mRenderFlags = 0x1004; }
    // 0x800FB628
    unsigned long isLookedThrough() { return mPortalFlags & 1; }
    // 0x800FB634
    unsigned long isAntiportal() { return mPortalFlags >> 7 & 1; }
    // 0x800FB640
    unsigned long isAlwaysDrawn() { return mPortalFlags & 0x10; }
    // 0x800FB64C
    unsigned long fogsFront() { return mPortalFlags & 0x20; }  // fog towards mFront
    // 0x800FB658
    unsigned long fogsBack() { return mPortalFlags & 0x40; }  // fog towards mBack
    // 0x800FB664
    unsigned long isOpen() { return (mPortalFlags ^ 0x200) >> 9 & 1; }
    // 0x800FB674
    float getOpaqueDistance() { return mOpaqueDistance; }
    // 0x800FB67C
    float getFadeDistance() { return mFadeDistance; }
    // 0x800FB684
    const PortalColor* getColor() { return &mColor; }
    // 0x800FB68C
    float getEyeDistance() { return mEyeDistance; }
    // 0x800FB694
    Polygon* getPolygon() { return &mPolygon; }
    // 0x800FB69C
    LevelCell* getBack() { return mBack; }
    // 0x800FB6A4
    LevelCell* getFront() { return mFront; }
    // 0x800FB6AC
    void setLookedThrough(int on)
    {
        if (on) {
            mPortalFlags |= 1;
            return;
        }
        mPortalFlags &= ~1;
    }
    // 0x800FB6D4
    void setEyeDistance(float distance) { mEyeDistance = distance; }
    // 0x800FB6DC
    virtual const AABox* getRenderBounds() { return &mBounds; }
    // 0x800FB6E4
    LevelCell* getCellBehind() { return mBack; }
    // 0x800FB6EC
    LevelCell* getCellInFront() { return mFront; }
    // 0x800FB6F4
    LevelCell* getOtherSide(LevelCell* cell)
    {
        if (cell != mBack) {
            return mBack;
        }
        return mFront;
    }
    virtual void drawBasic(int what, const void* arg);  // draws it

    void setUp(const PortalRecord* record, LevelCell* cells);  // sets it up
    int crossSegment(const Vec& from, const Vec& to, LevelCell** cell, Vec* hit, float* t);  // a segment through it

    // (0x00 Renderable)
    /* 0x098 */ Polygon mPolygon;
    /* 0x16C */ LevelCell* mBack;  // behind its plane
    /* 0x170 */ LevelCell* mFront;
    /* 0x174 */ float mEyeDistance;
    /* 0x178 */ unsigned long mPortalFlags;  // the record's, shifted by 4 (1: being looked through)
    /* 0x17C */ PortalColor mColor;
    /* 0x18C */ float mOpaqueDistance;
    /* 0x190 */ float mFadeDistance;
    /* 0x194 */ AABox mBounds;
    /* 0x1AC */ int unk1AC;
};


class CellPortalGraph {
public:
    CellPortalGraph();
    ~CellPortalGraph();
    void initializeGraph(const RenderLevelDef* level, int n);
    void findCellLights(const RenderLevelDef* level);  // the cells' lights
    void findVisible(LevelCell* cell, const PlaneSet* frustum);  // what is visible in a cell
    void findVisibleSides(LevelCell* cell, Portal* portal, const PlaneSet* frustum);  // the sides the eye sees
    void lookThrough(LevelCell* cell, Portal* portal, const PlaneSet* frustum, int side);
    int frustumThrough(Portal* portal, const PlaneSet* in, PlaneSet* out, int side);  // the frustum through it
    void clipPolygon(const Plane& plane, const Polygon* in, Polygon* out);  // clips a polygon
    void drawFog(Portal* portal);  // draws it as fog
    void drawShadow(Renderable* shadow, float distance);  // with the transparent items
    void gatherVisible(int frame, const Vec* eye, const PlaneSet* frustum,
                     LevelCell* cell, DrawList* opaque, DrawList* transparent);
    CellId addCell();
    void addRenderable(Renderable* object, const CellId* cell);  // object is real (assert)
    void removeRenderable(Renderable* renderable, const CellId* cell);
    LevelCell* getCell(int id);
    CellId getCellId(LevelCell* cell);
    void drawCell(LevelCell* cell, const PlaneSet* frustum);  // through its portals

    /* 0x00 */ Vec mEye;
    /* 0x0C */ DrawList* mOpaque;
    /* 0x10 */ DrawList* mTransparent;
    /* 0x14 */ CircularPool<CellEntry>* mEntryPool;
    /* 0x18 */ int mFrame;
    /* 0x1C */ int mPortalCount;
    /* 0x20 */ int mCellCount;
    /* 0x24 */ Portal* mPortalArray;
    /* 0x28 */ LevelCell* mCellArray;
    /* 0x2C */ std::vector<LevelCell*> mAddedCells;  // ids from mCellCount on
};

#endif
