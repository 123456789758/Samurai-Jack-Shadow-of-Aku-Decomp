#line 2 "c:/ad/jack/src/elem/mud/cellportalgraph.cpp"
// The level's cells and the portals between them: each frame the view frustum is clipped through
// the portals from the eye's cell, and what each cell's frustum sees goes into the renderer's
// lists. Antiportals hide what is behind them, far portals are drawn as fog
// (elem/mud/cellportalgraph.h).
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include <algorithm>
void* operator new[](size_t size, const char* file, int line);  // elem/bent: the debug heap
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/debug.h"
#include "elem/bent/scope.h"
#include "elem/tev.h"
#include "elem/light.h"
#include "elem/settings.h"
#include "elem/thing.h"
#include "elem/sweep.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

extern "C" long long OSGetTime();
void setModelMatrix(void* m, int a);
const PlaneSet* getViewFrustum();  // the view frustum

// A vertex for drawPrimitives
struct PrimVertex {
    PrimVertex() {}

    /* 0x00 */ Vec mPos;
    /* 0x0C */ float unkC[3];
    /* 0x18 */ unsigned long mColor;
    /* 0x1C */ float unk1C[4];
};

void drawPrimitives(int nIndices, const unsigned short* indices, int nVertices, const PrimVertex* vertices, int kind,
                    int type, int direct);  // draws triangles

// What a single shadow is cast on: a sim object with a renderable at 0x90 (its class has five
// virtuals of its own after the sim object's)
struct CasterFlags {
    CasterFlags(const CasterFlags& other) : unk0(other.unk0) {}

    /* 0x00 */ unsigned long unk0;
};

class ShadowCaster : public Thing, public Renderable {
public:
    virtual void fn_v22();
    virtual void fn_v23();
    virtual void fn_v24();
    virtual void fn_v25();
    virtual CasterFlags fn_v26() const;
};

// The segment of a raycast: the Sweep of elem/collisionhit.h, here with a constructor and its
// ends as PlaneVecs
struct RaySegment {
    RaySegment(const Vec& from, const Vec& to, float radius)
        : mMover(0), unk4(1.0f), mRadius(radius), mHeight(radius), mHeightRatio(1.0f), mRadiusRatio(1.0f), mMask(0x8000),
          mFrom((const PlaneVec&)from), mTo((const PlaneVec&)to), mScaledFrom(from), mScaledTo(to)
    {
    }

    /* 0x00 */ int mMover;
    /* 0x04 */ float unk4;
    /* 0x08 */ float mRadius;
    /* 0x0C */ float mHeight;
    /* 0x10 */ float mHeightRatio;
    /* 0x14 */ float mRadiusRatio;
    /* 0x18 */ int mMask;
    /* 0x1C */ PlaneVec mFrom;
    /* 0x28 */ PlaneVec mTo;
    /* 0x34 */ Vec mScaledFrom;
    /* 0x40 */ Vec mScaledTo;
};

struct SimView {
    /* 0x00 */ char unk0[0xC0];
    /* 0xC0 */ void* unkC0;  // the things
};

extern SimView* g_sim;
unsigned long findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);  // what is in the box (elem/thing.cpp)

extern SettingHandle g_renderShadows;  // render/shadows/render shadows
extern SettingHandle g_shadowDirectionX;  // render/shadows/direction X
extern SettingHandle g_shadowDirectionY;
extern SettingHandle g_shadowDirectionZ;
extern SettingHandle g_singleMaxDistance;  // render/shadows/single max distance
extern const PortalColor g_whiteF;  // white (elem/bent/color.cpp)

// The settings' names are real
SettingHandle g_renderCritters("render/critters", 1, 0, 2, 0);
SettingHandle g_renderWorldGeometry("render/world geometry", 1, 0, 2, 0);
SettingHandle g_renderParticles("render/particles", 1, 0, 2, 0);
SettingHandle g_useAntiportals("render/use antiportals", 1, 0, 2, 0);
SettingHandle g_renderPortals("render/portals", 0, 0, 2, 0);
SettingHandle g_singleShadow("render/shadows/single shadow", 0, 0, 2, 0);
int g_renderFrame;  // the frame being drawn
int lbl_803C003C;
int lbl_803C0040;
float g_portalEpsilon = 0.1f;  // how close to a portal's plane the eye looks through both sides
int lbl_803BEF7C = 0;
int lbl_803BEF80 = 0;
int lbl_803BEF84 = 0;
int lbl_803BEF88 = 0;
int lbl_803BEF8C = 0;
int lbl_803BEF90 = 0;

static inline Vec subtract(const Vec& left, const Vec& right)
{
    return Vec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

static inline float distanceSq(const Vec& left, const Vec& right)  // squared distance
{
    return subtract(left, right).lengthSquared();
}

static inline float planeDistance(const Plane& plane, const Vec& point)
{
    Vec normal = plane.mNormal;
    return (normal.mZ * point.mZ) + (normal.mX * point.mX + normal.mY * point.mY) + plane.mDistance;
}

static inline void planeThrough(Plane& out, const Vec& point0, const Vec& point1, const Vec& point2)
{
    makePlane(out, (const PlaneVec&)point0, (const PlaneVec&)point1, (const PlaneVec&)point2);
}

static inline CellEntry* entryOfNode(CircularNode* node)  // the entry of a list node
{
    return static_cast<CircularLink<CellEntry>*>(node)->owner();
}

static inline void leaveReceivers(Shadow* shadow)  // takes the shadow off what it falls on
{
    for (std::vector<Renderable*>::iterator it = shadow->mReceivers.begin(); it != shadow->mReceivers.end(); ++it) {
        (*it)->leaveShadow(shadow);
    }
    shadow->mReceivers.clear();
}

inline LevelCell::LevelCell() : mItemCount(0), mNextItem(0)
{
    mReadyFrame = -1;
    mDrawing = 0;
    mRecordFlag = 0;
    mName = 0;
}

// 0x800F68DC
void Portal::setUp(const PortalRecord* rec, LevelCell* cells)
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; an if/else
    // is laid out the other way round; 74 of 390 instructions differ (ours has 8 fewer), starting
    // before the call to memcpy.
    mPolygon.mCount = rec->mPointCount;
    memcpy(mPolygon.mPoints, (const char*)&rec->mPointsOffset + rec->mPointsOffset, rec->mPointCount * sizeof(Vec));
    planeThrough(mPolygon.mPlane, mPolygon.mPoints[0], mPolygon.mPoints[1], mPolygon.mPoints[2]);
    mPortalFlags = rec->mFlags << 4;
    if (mPortalFlags & 0x80) {
        mFront = 0;
        mBack = 0;
        if (rec->mCells != 0xFFFF) {
            cells[rec->mCells].mAntiportals.push_back(this);
        }
        if (rec->unk2 != 0xFFFF) {
            cells[rec->unk2].mAntiportals.push_back(this);
        }
    } else {
        mBack = &cells[rec->mCells];
        mFront = &cells[rec->unk2];
        cells[rec->mCells].mPortals.push_back(this);
        cells[rec->unk2].mPortals.push_back(this);
    }
    mColor = *(const PortalColor*)rec->mColor;
    mFadeDistance = rec->mFadeStart;
    mOpaqueDistance = rec->mFadeEnd;
    mLightCount = 0;
}

// 0x800F6EF4
CellPortalGraph::~CellPortalGraph()
{
    delete mEntryPool;
    delete[] mCellArray;
    delete[] mPortalArray;
    for (unsigned int i = 0; i < mAddedCells.size(); i++) {
        delete mAddedCells[i];
    }
}

// 0x800FB40C
LevelCell::~LevelCell()
{
}

// 0x800FB70C
void LevelCell::initialize(CellPortalGraph* graph, const CellRecord* record)
{
    mGraph = graph;
    mRecordFlag = record->mFlags & 1;
    unkD0 = record->unk8;
    mName = (const char*)record + record->mNameOffset;
}

// 0x800F70E0
void CellPortalGraph::initializeGraph(const RenderLevelDef* level, int count)
{
    // NON-MATCHING: 33 of 210 instructions differ (ours has 2 fewer), starting before the call to
    // Portal::setUp.
    ELEM_SCOPE(151);
    mEntryPool = new CircularPool<CellEntry>(count);
    mPortalCount = level->mPortalCount;
    mCellCount = level->mCellCount;
    if (mPortalCount) {
        mPortalArray = new Portal[mPortalCount];
    }
    if (mCellCount) {
        mCellArray = new LevelCell[mCellCount];
    }
    for (int i = 0; i < mPortalCount; i++) {
        mPortalArray[i].setUp((const PortalRecord*)((const char*)&level->mPortalsOffset + level->mPortalsOffset) + i, mCellArray);
    }
    for (int i = 0; i < mCellCount; i++) {
        mCellArray[i].initialize(this, (const CellRecord*)((const char*)&level->mCellsOffset + level->mCellsOffset) + i);
    }
}

// 0x800F7428
void CellPortalGraph::findCellLights(const RenderLevelDef* level)
{
    // NON-MATCHING: 47 of 121 instructions differ (ours has 1 fewer), starting before the call to
    // findLight.
    for (int i = 0; i < mCellCount; i++) {
        const CellRecord* rec = (const CellRecord*)((const char*)&level->mCellsOffset + level->mCellsOffset) + i;
        for (int light = 0; light < rec->mLightCount; light++) {
            const unsigned short* ids = (const unsigned short*)((const char*)&rec->mLightIdsOffset + rec->mLightIdsOffset);
            mCellArray[i].mLights.push_back(findLight(ids[light]));
        }
    }
}

// 0x800FB764
CellPortalGraph::CellPortalGraph()
    : mEye(0.0f, 0.0f, 0.0f), mOpaque(0), mTransparent(0), mEntryPool(0), mFrame(0), mPortalCount(0), mCellCount(0), mPortalArray(0), mCellArray(0)
{
}

// 0x800FB7C0
void CellPortalGraph::addRenderable(Renderable* object, const CellId* cell)
{
    CellId id = *cell;
    if (id.isValid()) {
        ELEM_ASSERT(206, object);
        getCell(id.mIndex)->addRenderable(object);
    }
}

// 0x800FB868
void CellPortalGraph::removeRenderable(Renderable* renderable, const CellId* cell)
{
    if (cell->isValid()) {
        getCell(cell->mIndex)->removeRenderable(renderable);
    }
}

// 0x800FB8C4
// 0xFFFF is none; the ids after the level's cells are the added ones
LevelCell* CellPortalGraph::getCell(int id)
{
    if (id == 0xFFFF) {
        return 0;
    }
    if (id < mCellCount) {
        return &mCellArray[id];
    }
    id -= mCellCount;
    return mAddedCells[id];
}

// Not emitted; its find comes before the cell graph's own, after the first vector's allocator
// (which of the pointer types it was isn't known)
static inline bool fallsOn(Shadow* shadow, Renderable* renderable)
{
    return std::find(shadow->mReceivers.begin(), shadow->mReceivers.end(), renderable) != shadow->mReceivers.end();
}

// 0x800FB90C
CellId CellPortalGraph::getCellId(LevelCell* cell)
{
    CellId id;
    if (cell) {
        if (mCellArray <= cell && cell < mCellArray + mCellCount) {
            id.mIndex = cell - mCellArray;
            return id;
        }
        std::vector<LevelCell*>::iterator it = std::find(mAddedCells.begin(), mAddedCells.end(), cell);
        if (it != mAddedCells.end()) {
            id.set((it - mAddedCells.begin()) + mCellCount);
            return id;
        }
    }
    id.mIndex = 0xFFFF;
    return id;
}

// 0x800FB9C0
int LevelCell::isHidden(const AABox& box)
{
    for (unsigned int i = 0; i < mHidden.size(); i++) {
        if (isBoxFullyInside(&mHidden[i], (const Box*)&box)) {
            return 1;
        }
    }
    return 0;
}

// 0x800F760C
void CellPortalGraph::findVisible(LevelCell* cell, const PlaneSet* frustum)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes smaller; an if/else is laid out the other
    // way round; 224 of 583 instructions differ (ours has 4 fewer), starting before the call to
    // getViewFrustum.
    PlaneSet view(*getViewFrustum());
    OSGetTime();
    cell->mNextItem = cell->mItems.next;
    Renderable* renderable = entryOfNode(cell->mNextItem)->mRenderable;
    while (renderable) {
        if (renderable->mId != mFrame) {
            renderable->storeBounds();
            Vec closest = renderable->mCachedBounds.closestPoint(mEye);
            float dist = fastSqrt(distanceSq(closest, mEye));
            if (dist == 0.0f) {
                Vec center((renderable->mCachedBounds.mMin.mX + renderable->mCachedBounds.mMax.mX) * 0.5f, (renderable->mCachedBounds.mMin.mY + renderable->mCachedBounds.mMax.mY) * 0.5f,
                      (renderable->mCachedBounds.mMin.mZ + renderable->mCachedBounds.mMax.mZ) * 0.5f);
                dist = fastSqrt(distanceSq(center, mEye));
            }
            float range = renderable->getMaxDistance();
            float fade;
            if (dist > range) {
                fade = renderable->getDistanceFade() - 0.033333335f;
                if (fade < 0.0f) {
                    fade = 0.0f;
                }
                if (fade == 0.0f) {
                    renderable->mId = mFrame;
                    goto next;
                }
            } else {
                if (dist < range * 0.5f) {
                    fade = 1.0f;
                } else {
                    fade = renderable->getDistanceFade() + 0.033333335f;
                    if (fade > 1.0f) {
                        fade = 1.0f;
                    }
                }
            }
            renderable->setDistanceFade(fade);
            {
                int type = renderable->getRenderType();
                if ((type == 0 && !g_renderWorldGeometry.getValue()) ||
                    (type == 1 && !g_renderCritters.getValue()) ||
                    (type == 2 && !g_renderParticles.getValue())) {
                    goto next;
                }
            }
            if (!isBoxVisible(frustum, (const Box*)renderable->getCachedBounds())) {
                goto next;
            }
            if (g_useAntiportals.getValue() && cell->isHidden(*renderable->getCachedBounds())) {
                goto next;
            }
            renderable->findLights(&cell);
            renderable->mId = mFrame;
            renderable->setNeedsClipping(view.mCount == 0 || isBoxFullyInside(&view, (const Box*)renderable->getCachedBounds()) != 1);
            {
                DrawItem item;
                item.mRenderable = renderable;
                item.mMaterial = renderable->getMaterial();
                item.mDepth = dist;
                item.mDistance = renderable->mCachedBounds.distance(mEye);
                item.mDepth += renderable->getDepthBias();
                if (renderable->getRenderFlags() & 2) {
                    renderable->selectDetail(&item);
                }
                item.mMaterial = renderable->getMaterial();
                unsigned long flags = renderable->getRenderFlags();
                if (flags & 1) {
                    mOpaque->push_back(item);
                }
                if (flags & 4) {
                    mTransparent->push_back(item);
                }
            }
        }
    next:
        cell->mNextItem = cell->mNextItem->next;
        renderable = cell->mNextItem != &cell->mItems ? entryOfNode(cell->mNextItem)->mRenderable : 0;
    }
}

// 0x800FBA6C
void CellPortalGraph::drawCell(LevelCell* cell, const PlaneSet* frustum)
{
    if (!cell->mDrawing) {
        cell->prepareFrame(mFrame);
        cell->mDrawing = 1;
        for (int i = 0; i < cell->mPortals.end() - cell->mPortals.begin(); i++) {
            findVisibleSides(cell, cell->mPortals[i], frustum);
        }
        findVisible(cell, frustum);
        cell->mDrawing = 0;
    }
}

// 0x800F7F28
void CellPortalGraph::findVisibleSides(LevelCell* cell, Portal* portal, const PlaneSet* frustum)
{
    // NON-MATCHING: 28 of 78 instructions differ, starting before the call to
    // CellPortalGraph::lookThrough.
    if (!portal->isLookedThrough() && portal->isOpen()) {
        portal->setLookedThrough(1);
        float dist = planeDistance(portal->mPolygon.mPlane, mEye);
        if (fabsf(dist) < g_portalEpsilon) {
            lookThrough(cell, portal, frustum, 1);
            lookThrough(cell, portal, frustum, 0);
        } else if (portal->mBack == cell) {
            if (dist >= 0.0f) {
                lookThrough(cell, portal, frustum, 1);
            }
        } else if (dist <= 0.0f) {
            lookThrough(cell, portal, frustum, 0);
        }
        portal->setLookedThrough(0);
    }
}

// 0x800F8060
// Draws the cell on that side through the clipped frustum, then the portal as fog when it has
// fog towards that side (or portals are drawn)
void CellPortalGraph::lookThrough(LevelCell* cell, Portal* portal, const PlaneSet* frustum, int side)
{
    PlaneSet clipped;
    if (frustumThrough(portal, frustum, &clipped, side)) {
        portal->mEyeDistance = fastSqrt(pointTriangleDistSq(mEye, portal->mPolygon.mPoints[0], portal->mPolygon.mPoints[1], portal->mPolygon.mPoints[2], 0));
        unsigned long fog;
        if (side) {
            fog = portal->fogsFront();
        } else {
            fog = portal->fogsBack();
        }
        if (!fog || portal->mEyeDistance < portal->mOpaqueDistance) {
            drawCell(side ? portal->mFront : portal->mBack, &clipped);
            if (!fog && !g_renderPortals.getValue()) {
                goto done;
            }
        }
        drawFog(portal);
    }
done:;
}

// 0x800FBB30
// Over its triangles fanned from the first point
float Polygon::distanceFrom(const Vec& point, float min) const
{
    float nearest = fastSqrt(pointTriangleDistSq(point, mPoints[0], mPoints[1], mPoints[2], 0));
    if (nearest < min) {
        return nearest;
    }
    for (int i = 2; i < mCount - 1; i++) {
        float dist = fastSqrt(pointTriangleDistSq(point, mPoints[0], mPoints[i], mPoints[i + 1], 0));
        if (dist < min) {
            return dist;
        }
        if (dist < nearest) {
            nearest = dist;
        }
    }
    return nearest;
}

// 0x800F8230
int CellPortalGraph::frustumThrough(Portal* portal, const PlaneSet* in, PlaneSet* out, int side)
{
    // NON-MATCHING: 54 of 232 instructions differ (ours has 1 fewer), starting before the call to
    // pointTriangleDistSq.
    Polygon poly = portal->mPolygon;
    if (fabsf(planeDistance(portal->mPolygon.mPlane, mEye)) < 1.0f && poly.distanceFrom(mEye, 1.0f) < 1.0f) {
        *out = *in;
        return 1;
    }
    for (int i = 0; i < in->mCount; i++) {
        clipPolygon(in->mPlanes[i], &poly, &poly);
        if (poly.mCount < 3) {
            return 0;
        }
    }
    out->mCount = 0;
    out->addPlane(in->mPlanes[0]);
    out->addPlane(in->mPlanes[1]);
    for (int i = 0; i < poly.mCount; i++) {
        int next = i + 1;
        if (next >= poly.mCount) {
            next = 0;
        }
        int sideA;
        int sideB;
        if (side) {
            sideA = next;
            sideB = i;
        } else {
            sideA = i;
            sideB = next;
        }
        Plane plane;
        planeThrough(plane, mEye, poly.mPoints[sideA], poly.mPoints[sideB]);
        out->addPlane(plane);
    }
    return 1;
}

// 0x800F85D0
void CellPortalGraph::clipPolygon(const Plane& plane, const Polygon* in, Polygon* out)
{
    // NON-MATCHING: 57 of 141 instructions differ, starting before the call to intersectLine.
    Polygon result;
    result.mCount = 0;
    int prev = in->mCount - 1;
    float prevDist = planeDistance(plane, in->mPoints[prev]);
    for (int i = 0; i < in->mCount; prev = i, i++) {
        float dist = planeDistance(plane, in->mPoints[i]);
        if (prevDist > -0.001f) {
            result.mPoints[result.mCount++] = in->mPoints[prev];
        }
        if ((prevDist < -0.001f && dist > 0.001f) || (prevDist > 0.001f && dist < -0.001f)) {
            PlaneVec cut = intersectLine(plane, (const PlaneVec&)in->mPoints[prev],
                                               (const PlaneVec&)in->mPoints[i]);
            result.mPoints[result.mCount++] = *(Vec*)&cut;
        }
        prevDist = dist;
    }
    *out = result;
}

// 0x800F8804
void CellPortalGraph::drawFog(Portal* portal)
{
    // NON-MATCHING: the corner loads come out in another order (register allocation)
    if (portal->mId != mFrame) {
        portal->mId = mFrame;
        DrawItem item;
        item.mRenderable = portal;
        item.mMaterial = 0;
        const Vec& low = portal->mCachedBounds.getMin();
        const Vec& high = portal->mCachedBounds.getMax();
        Vec center((low.mX + high.mX) * 0.5f, (low.mY + high.mY) * 0.5f, (low.mZ + high.mZ) * 0.5f);
        item.mDepth = fastSqrt(distanceSq(center, mEye));
        mTransparent->push_back(item);
    }
}

// 0x800F8AD4
void CellPortalGraph::drawShadow(Renderable* shadow, float distance)
{
    DrawItem item;
    item.mMaterial = shadow->getMaterial();
    item.mDepth = distance;
    item.mDistance = distance;
    item.mRenderable = shadow;
    mTransparent->push_back(item);
}

static inline float clampValue(float value, float low, float high)  // clamp
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x800F8D1C
void Portal::drawBasic(int what, const void* arg)
{
    // NON-MATCHING: 52 of 169 instructions differ (ours has 1 fewer), starting before the call to
    // setModelMatrix.
    if (mColor == g_whiteF) {
        return;
    }
    float alpha = 0.3f;
    if (!(mPortalFlags & 0x10)) {
        float fade = mEyeDistance - mFadeDistance;
        if (fade <= 0.0f) {
            return;
        }
        alpha = clampValue(fade / (mOpaqueDistance - mFadeDistance), 0.0f, 1.0f);
    }
    setModelMatrix(&g_identity, 0);
    RenderMaterial tev;
    unsigned short idx[16];
    PrimVertex verts[16];
    for (int i = 15; i >= 0; i--) {
        (idx[i]) = i;
    }
    const PortalColor* col = getColor();
    Vec4 color(col->unk0, col->unk4, col->unk8, alpha);
    for (int i = 0; i < mPolygon.mCount; i++) {
        verts[i].mPos = mPolygon.mPoints[i];
        verts[i].mColor = 0xFFFFFFFF;
    }
    tev.setUpPlain();
    tev.setMaterialColor(color);
    tev.mBlendMode = 4;
    tev.setAlphaCompare(0, 0.0f);
    tev.mFlagBits.mLit = 0;
    tev.mFlagBits.mCullNone = 0;
    tev.mFlagBits.mCullFront = 0;
    tev.mFlagBits.mCullBack = 0;
    tev.mFlagBits.b19 = 0;
    tev.mFlagBits.mCullNone = 1;
    tev.mFlagBits.mDepthAlways = 0;
    tev.mFlagBits.mDepthLessEqual = 0;
    tev.mFlagBits.mDepthGreaterEqual = 0;
    tev.mFlagBits.mDepthEqual = 0;
    tev.mFlagBits.mDepthLessEqual = 1;
    tev.mFlagBits.b8 = 1;
    if (alpha < 1.0f) {
        tev.mFlagBits.mDepthUpdate = 0;
    } else {
        tev.mFlagBits.mDepthUpdate = 1;
    }
    int i = 0;
    tev.mStageCount = i;
    (*(tev.mColorOps + i)).mInputA = 3;
    tev.mColorOps[i].mKind = 0x17;
    tev.mColorOps[i].mInputB = 4;
    tev.mAlphaOps[i].mInputA = 3;
    tev.mAlphaOps[i].mKind = 0x17;
    tev.mAlphaOps[i].mInputB = 4;
    tev.mStages[i].mFrame = 0.0f;
    tev.apply(0);
    drawPrimitives(mPolygon.mCount, idx, mPolygon.mCount, verts, 0, 6, 1);
}

static inline Vec addVectors(const Vec& left, const Vec& right)  // sum
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline Vec crossProduct(const Vec& left, const Vec& right)
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ, left.mX * right.mY - right.mX * left.mY);
}

static inline float dotProduct(const Vec& left, const Vec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

// 0x800F8FC0
int Portal::crossSegment(const Vec& from, const Vec& to, LevelCell** cell, Vec* hit, float* frac)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 62 of 153 instructions
    // differ.
    float tmin = -1.0f;
    if (!frac) {
        frac = &tmin;
    }
    float fromDist = planeDistance(mPolygon.mPlane, from);
    float toDist = planeDistance(mPolygon.mPlane, to);
    if (!(fromDist < 0.0f) != (toDist < 0.0f)) {
        return 0;
    }
    float split = fromDist / (fromDist - toDist);
    if (split <= *frac) {
        return 0;
    }
    Vec point = addVectors(from, subtract(to, from) * split);
    const Vec& normal = mPolygon.mPlane.mNormal;
    int count = mPolygon.mCount;
    const Vec* pts = mPolygon.mPoints;
    int i;
    int prev = count - 1;
    for (i = 0; i < count; i++) {
        const Vec& vertex = pts[i];
        Vec edgeNormal = crossProduct(subtract(vertex, pts[prev]), normal);
        if (dotProduct(subtract(point, vertex), edgeNormal) > 0.0f) {
            break;
        }
        prev = i;
    }
    if (i == count) {
        if (cell) {
            *cell = fromDist < 0.0f ? mBack : mFront;
        }
        if (hit) {
            *hit = point;
        }
        *frac = split;
        return 1;
    }
    return 0;
}

// 0x800FBC50
// Follows the segment through the portals it crosses
LevelCell* LevelCell::traceCell(const Vec& from, const Vec& to)
{
    LevelCell* cell = this;
    float along = -1.0f;
    int i;
    int count;
    do {
        count = cell->mPortals.end() - cell->mPortals.begin();
        for (i = 0; i < count; i++) {
            Portal* portal = cell->mPortals[i];
            LevelCell* next = 0;
            float at = along;
            if (portal->crossSegment(from, to, &next, 0, &at) && next != cell) {
                cell = next;
                along = at;
                break;
            }
        }
    } while (i != count);
    return cell;
}

// The first free entry, or 0
static inline CellEntry* takeFreeEntry(CircularPool<CellEntry>* pool)
{
    if (pool->empty()) {
        return 0;
    }
    return static_cast<CellEntry*>(static_cast<CircularLink<CellEntry>*>(pool->next));
}

// 0x800F9224
// Into its tree, with its shadow
void LevelCell::addRenderable(Renderable* addItem)
{
    ELEM_ASSERT(946, addItem);
    CircularPool<CellEntry>* pool = mGraph->mEntryPool;
    CellEntry* entry = takeFreeEntry(pool);
    if (entry) {
        entry->mRenderable = addItem;
        moveToFront(&mItems, entry);
        if (addItem->getShadow()) {
            mShadows.push_back((Shadow*)addItem->getShadow());
        }
        entry->setBounds(*addItem->getRenderBounds());
        mTree.insertLeaf(entry);
        mItemCount++;
    }
}

// 0x800F945C
void LevelCell::removeRenderable(Renderable* r)  // r: real (assert)
{
    ELEM_ASSERT(974, r);
    for (CircularIterator it(mItems.next); it != CircularIterator(&mItems); ++it) {
        if (entryOfNode(it.mNode)->mRenderable == r) {
            if (r->getShadow()) {
                removeShadow((Shadow*)r->getShadow());
            }
            mTree.removeLeaf(entryOfNode(it.mNode));
            moveToFront(mGraph->mEntryPool, entryOfNode(it.mNode));
            mItemCount--;
            return;
        }
    }
}

// 0x800F9558
void LevelCell::removeShadow(Shadow* shadow)
{
    std::vector<Shadow*>::iterator it = std::find(mShadows.begin(), mShadows.end(), shadow);
    if (it != mShadows.end()) {
        mShadows.erase(it);
    }
    leaveReceivers(shadow);
}

// 0x800F9608
// What is visible from the eye in its cell, into the two lists
void CellPortalGraph::gatherVisible(int frame, const Vec* eye, const PlaneSet* frustum, LevelCell* cell,
                                    DrawList* opaque, DrawList* transparent)
{
    mFrame = frame;
    g_renderFrame = frame;
    mEye = *eye;
    opaque->clear();
    transparent->clear();
    mOpaque = opaque;
    mTransparent = transparent;
    PlaneSet view(*frustum);
    if (cell) {
        drawCell(cell, &view);
    }
}

// 0x800F97A4
CellId CellPortalGraph::addCell()
{
    LevelCell* cell = new LevelCell;
    cell->mGraph = this;
    mAddedCells.push_back(cell);
    CellId id;
    id.set(mCellCount + (mAddedCells.end() - mAddedCells.begin()) - 1);
    return id;
}

// Finds what s falls on in box
static inline void castOnBox(LevelCell* cell, Shadow* shadow, const AABox& box)
{
    ScratchVector<CellEntry*> entries(0);
    BoxTreeLeafVector& leaves = (BoxTreeLeafVector&)entries;
    entries.clear();
    for (unsigned long i = 0; i < entries.size(); i++) {
        leaves.begin()[i] = (*(entries.begin() + i));
    }
    cell->mTree.findInBox(box, leaves);
    for (unsigned long i = 0; i < leaves.size(); i++) {
        entries.begin()[i] = static_cast<CellEntry*>(leaves.begin()[i]);
    }
    leaveReceivers(shadow);
    for (unsigned long i = 0; i < entries.size(); i++) {
        Renderable* renderable = entries.begin()[i]->mRenderable;
        if (renderable->receivesShadows() && (!shadow->mCaster || (renderable != shadow->mCaster && !shadow->mCaster->castsNoShadowOn(renderable))) != 0) {
            renderable->enterShadow(shadow);
            shadow->mReceivers.push_back(renderable);
        }
    }
}

// 0x800F99D4
void LevelCell::prepareFrame(int frame)
{
    // NON-MATCHING: ours calls makePlane where the original inlines it; 123 of 718 instructions
    // differ (ours has 3 more), starting before the call to makePlane.
    if (mReadyFrame == frame) {
        return;
    }
    mReadyFrame = frame;
    mHidden.clear();
    for (unsigned int i = 0; i < mAntiportals.size(); i++) {
        PlaneSet planes;
        Portal* portal = mAntiportals[i];
        const Polygon& poly = portal->mPolygon;
        float eyeDist = planeDistance(poly.mPlane, mGraph->mEye);
        if (fabsf(eyeDist) < 0.1f) {
            continue;
        }
        bool flip = true;
        if (eyeDist < 0.0f) {
            flip = false;
        }
        planes.clear();
        if (flip) {
            planes.addPlane(Plane(-poly.mPlane.mNormal, -poly.mPlane.mDistance));
        } else {
            planes.addPlane(poly.mPlane);
        }
        for (int edge = 0; edge < poly.mCount; edge++) {
            int next = edge + 1;
            if (next >= poly.mCount) {
                next = 0;
            }
            Plane plane;
            if (!flip) {
                makePlane(plane, (const PlaneVec&)mGraph->mEye, (const PlaneVec&)poly.mPoints[edge], (const PlaneVec&)poly.mPoints[next]);
            } else {
                makePlane(plane, (const PlaneVec&)mGraph->mEye, (const PlaneVec&)poly.mPoints[next], (const PlaneVec&)poly.mPoints[edge]);
            }
            planes.addPlane(plane);
        }
        mHidden.push_back(planes);
    }
    for (CircularIterator it(mItems.next); it != CircularIterator(&mItems); ++it) {
        if (entryOfNode(it.mNode)->mRenderable->takeMoved()) {
            entryOfNode(it.mNode)->setBounds(*entryOfNode(it.mNode)->mRenderable->getRenderBounds());
            LevelCell* cell = this;
            entryOfNode(it.mNode)->mRenderable->findShadows(&cell);
        }
    }
    for (unsigned int i = 0; i < mShadows.size(); i++) {
        Shadow* shadow = mShadows[i];
        float dist;
        int vis = shadow->isCloseEnough(mGraph->mEye, dist);
        if (!g_renderShadows.getValue()) {
            vis = 0;
        }
        if (vis && shadow->prepare(frame)) {
            if (g_singleShadow.getValue()) {
                findShadowReceivers(shadow);
            } else if (shadow->renderQuad()) {
                leaveReceivers(shadow);
                mGraph->drawShadow(shadow, dist);
            } else {
                int changed = shadow->mDirty;
                shadow->mDirty = 0;
                if (changed) {
                    castOnBox(this, shadow, shadow->mBounds);
                }
            }
        } else {
            leaveReceivers(shadow);
        }
    }
}

static inline unsigned long hasFlag20(const ShadowCaster* caster)  // flag 0x20
{
    return caster->fn_v26().unk0 & 0x20;
}

static inline Vec addVecs(const Vec& left, const Vec& right)
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline Vec lerp(const Vec& from, const Vec& to, float frac)  // from a to b
{
    return addVecs(from, subtract(to, from) * frac);
}

// 0x800FA500
void LevelCell::findShadowReceivers(Shadow* shadow)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; 222 of 580 instructions differ (ours has 3 fewer),
    // starting before the call to Renderable::leaveShadow.
    int changed = shadow->mDirty;
    shadow->mDirty = 0;
    if (!changed) {
        return;
    }
    leaveReceivers(shadow);
    ShadowCaster* caster = static_cast<ShadowCaster*>(shadow->mCaster);
    Vec from = caster->getCenter();
    Vec dir((float)g_shadowDirectionX.getValue(), (float)g_shadowDirectionY.getValue(),
            (float)g_shadowDirectionZ.getValue());
    float distSq = dir.lengthSquared();
    if (distSq != 0.0f) {
        dir *= fastRsqrt(distSq);
    }
    float range = (float)g_singleMaxDistance.getValue();
    Vec to = subtract(from, dir * range);
    float radius = caster->getRadius();
    SweepHit hit;
    AABox box;
    box.addPoint(from);
    box.addPoint(to);
    box.grow(Vec(radius, radius, radius));
    BoxTreeLeafVector objs(0);
    findThingsInBox((BoxTree*)g_sim->unkC0, box, objs);
    RaySegment seg(from, to, radius);
    float best = 1.0f;
    bool found = false;
    hit.mThing = 0;
    for (unsigned long i = 0; i < objs.size(); i++) {
        ShadowCaster* thing = (ShadowCaster*)objs[i];
        if (thing != caster && !thing->asCritter() && (!thing->isPlatform() || !hasFlag20(thing)) &&
            thing->testSweep(&seg, &hit) && hit.mTime <= best) {
            found = true;
            best = hit.mTime;
            hit.mThing = (Thing*)thing;
        }
    }
    if (found) {
        Vec point = subtract(lerp(from, to, best), Vec(0.0f, 0.0f, radius));
        AABox bounds;
        bounds.addPoint(point);
        bounds.grow(Vec(radius, radius, radius));
        castOnBox(this, shadow, bounds);
    }
}

#include "elem/unk_static88.h"
