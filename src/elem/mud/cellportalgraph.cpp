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
void* operator new[](unsigned int size, const char* file, int line);  // elem/bent: the debug heap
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
const PlaneSet* fn_8016ACF8();  // the view frustum

// A vertex for fn_80166620
struct Struct_80166620_Vert {
    Struct_80166620_Vert() {}

    /* 0x00 */ Vec mPos;
    /* 0x0C */ float unkC[3];
    /* 0x18 */ unsigned long mColor;
    /* 0x1C */ float unk1C[4];
};

void fn_80166620(int n, const unsigned short* idx, int nv, const Struct_80166620_Vert* v, int a, int prim,
                 int b);  // draws triangles

// What a single shadow is cast on: a sim object with a renderable at 0x90 (its class has five
// virtuals of its own after the sim object's)
struct Struct_800FA500_Flags {
    Struct_800FA500_Flags(const Struct_800FA500_Flags& o) : unk0(o.unk0) {}

    /* 0x00 */ unsigned long unk0;
};

class Class_800FA500 : public Thing, public Renderable {
public:
    virtual void fn_v22();
    virtual void fn_v23();
    virtual void fn_v24();
    virtual void fn_v25();
    virtual Struct_800FA500_Flags fn_v26() const;
};

// The segment of a raycast: the Sweep of elem/collisionhit.h, here with a constructor and its
// ends as PlaneVecs
struct Struct_800FA500_Seg {
    Struct_800FA500_Seg(const Vec& from, const Vec& to, float r)
        : mMover(0), unk4(1.0f), mRadius(r), mHeight(r), mHeightRatio(1.0f), mRadiusRatio(1.0f), mMask(0x8000),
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

struct Struct_800FA500_Sim {
    /* 0x00 */ char unk0[0xC0];
    /* 0xC0 */ void* unkC0;  // the things
};

extern Struct_800FA500_Sim* g_sim;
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

static inline Vec subtract(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline float distanceSq(const Vec& a, const Vec& b)  // squared distance
{
    return subtract(a, b).lengthSquared();
}

static inline float planeDistance(const Plane& pl, const Vec& p)
{
    Vec n = pl.mNormal;
    return (n.mZ * p.mZ) + (n.mX * p.mX + n.mY * p.mY) + pl.mDistance;
}

static inline void planeThrough(Plane& out, const Vec& a, const Vec& b, const Vec& c)
{
    makePlane(out, (const PlaneVec&)a, (const PlaneVec&)b, (const PlaneVec&)c);
}

static inline CellEntry* entryOfNode(CircularNode* n)  // the entry of a list node
{
    return static_cast<CircularLink<CellEntry>*>(n)->owner();
}

static inline void leaveReceivers(Shadow* s)  // takes the shadow off what it falls on
{
    for (std::vector<Renderable*>::iterator it = s->mReceivers.begin(); it != s->mReceivers.end(); ++it) {
        (*it)->leaveShadow(s);
    }
    s->mReceivers.clear();
}

inline LevelCell::LevelCell() : mItemCount(0), mNextItem(0)
{
    mReadyFrame = -1;
    mDrawing = 0;
    mRecordFlag = 0;
    mName = 0;
}

void Portal::fn_800F68DC(const PortalRecord* rec, LevelCell* cells)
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

void CellPortalGraph::initializeGraph(const RenderLevelDef* level, int n)
{
    // NON-MATCHING: 33 of 210 instructions differ (ours has 2 fewer), starting before the call to
    // Portal::fn_800F68DC.
    ELEM_SCOPE(151);
    mEntryPool = new CircularPool<CellEntry>(n);
    mPortalCount = level->mPortalCount;
    mCellCount = level->mCellCount;
    if (mPortalCount) {
        mPortalArray = new Portal[mPortalCount];
    }
    if (mCellCount) {
        mCellArray = new LevelCell[mCellCount];
    }
    for (int i = 0; i < mPortalCount; i++) {
        mPortalArray[i].fn_800F68DC((const PortalRecord*)((const char*)&level->mPortalsOffset + level->mPortalsOffset) + i, mCellArray);
    }
    for (int i = 0; i < mCellCount; i++) {
        mCellArray[i].initialize(this, (const CellRecord*)((const char*)&level->mCellsOffset + level->mCellsOffset) + i);
    }
}

void CellPortalGraph::fn_800F7428(const RenderLevelDef* level)
{
    // NON-MATCHING: 47 of 121 instructions differ (ours has 1 fewer), starting before the call to
    // findLight.
    for (int i = 0; i < mCellCount; i++) {
        const CellRecord* rec = (const CellRecord*)((const char*)&level->mCellsOffset + level->mCellsOffset) + i;
        for (int j = 0; j < rec->mLightCount; j++) {
            const unsigned short* ids = (const unsigned short*)((const char*)&rec->mLightIdsOffset + rec->mLightIdsOffset);
            mCellArray[i].mLights.push_back(findLight(ids[j]));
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
static inline bool fallsOn(Shadow* s, Renderable* r)
{
    return std::find(s->mReceivers.begin(), s->mReceivers.end(), r) != s->mReceivers.end();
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

void CellPortalGraph::fn_800F760C(LevelCell* cell, const PlaneSet* frustum)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes smaller; an if/else is laid out the other
    // way round; 224 of 583 instructions differ (ours has 4 fewer), starting before the call to
    // fn_8016ACF8.
    PlaneSet view(*fn_8016ACF8());
    OSGetTime();
    cell->mNextItem = cell->mItems.next;
    Renderable* r = entryOfNode(cell->mNextItem)->mRenderable;
    while (r) {
        if (r->mId != mFrame) {
            r->storeBounds();
            Vec c = r->mCachedBounds.closestPoint(mEye);
            float d = fastSqrt(distanceSq(c, mEye));
            if (d == 0.0f) {
                Vec m((r->mCachedBounds.mMin.mX + r->mCachedBounds.mMax.mX) * 0.5f, (r->mCachedBounds.mMin.mY + r->mCachedBounds.mMax.mY) * 0.5f,
                      (r->mCachedBounds.mMin.mZ + r->mCachedBounds.mMax.mZ) * 0.5f);
                d = fastSqrt(distanceSq(m, mEye));
            }
            float range = r->getMaxDistance();
            float a;
            if (d > range) {
                a = r->fn_801337C8() - 0.033333335f;
                if (a < 0.0f) {
                    a = 0.0f;
                }
                if (a == 0.0f) {
                    r->mId = mFrame;
                    goto next;
                }
            } else {
                if (d < range * 0.5f) {
                    a = 1.0f;
                } else {
                    a = r->fn_801337C8() + 0.033333335f;
                    if (a > 1.0f) {
                        a = 1.0f;
                    }
                }
            }
            r->fn_801337A8(a);
            {
                int type = r->fn_801338CC();
                if ((type == 0 && !g_renderWorldGeometry.getValue()) ||
                    (type == 1 && !g_renderCritters.getValue()) ||
                    (type == 2 && !g_renderParticles.getValue())) {
                    goto next;
                }
            }
            if (!isBoxVisible(frustum, (const Box*)r->getCachedBounds())) {
                goto next;
            }
            if (g_useAntiportals.getValue() && cell->isHidden(*r->getCachedBounds())) {
                goto next;
            }
            r->fn_80132DD8(&cell);
            r->mId = mFrame;
            r->fn_80133760(view.mCount == 0 || isBoxFullyInside(&view, (const Box*)r->getCachedBounds()) != 1);
            {
                DrawItem e;
                e.mRenderable = r;
                e.mMaterial = r->fn_801338E0();
                e.mDepth = d;
                e.mDistance = r->mCachedBounds.distance(mEye);
                e.mDepth += r->fn_801338D4();
                if (r->fn_80133870() & 2) {
                    r->selectDetail((const float*)&e);
                }
                e.mMaterial = r->fn_801338E0();
                unsigned long f = r->fn_80133870();
                if (f & 1) {
                    mOpaque->push_back(e);
                }
                if (f & 4) {
                    mTransparent->push_back(e);
                }
            }
        }
    next:
        cell->mNextItem = cell->mNextItem->next;
        r = cell->mNextItem != &cell->mItems ? entryOfNode(cell->mNextItem)->mRenderable : 0;
    }
}

// 0x800FBA6C
void CellPortalGraph::drawCell(LevelCell* cell, const PlaneSet* frustum)
{
    if (!cell->mDrawing) {
        cell->fn_800F99D4(mFrame);
        cell->mDrawing = 1;
        for (int i = 0; i < cell->mPortals.end() - cell->mPortals.begin(); i++) {
            fn_800F7F28(cell, cell->mPortals[i], frustum);
        }
        fn_800F760C(cell, frustum);
        cell->mDrawing = 0;
    }
}

void CellPortalGraph::fn_800F7F28(LevelCell* cell, Portal* p, const PlaneSet* frustum)
{
    // NON-MATCHING: 28 of 78 instructions differ, starting before the call to
    // CellPortalGraph::lookThrough.
    if (!p->isLookedThrough() && p->isOpen()) {
        p->setLookedThrough(1);
        float d = planeDistance(p->mPolygon.mPlane, mEye);
        if (fabsf(d) < g_portalEpsilon) {
            lookThrough(cell, p, frustum, 1);
            lookThrough(cell, p, frustum, 0);
        } else if (p->mBack == cell) {
            if (d >= 0.0f) {
                lookThrough(cell, p, frustum, 1);
            }
        } else if (d <= 0.0f) {
            lookThrough(cell, p, frustum, 0);
        }
        p->setLookedThrough(0);
    }
}

// 0x800F8060
// Draws the cell on that side through the clipped frustum, then the portal as fog when it has
// fog towards that side (or portals are drawn)
void CellPortalGraph::lookThrough(LevelCell* cell, Portal* portal, const PlaneSet* frustum, int side)
{
    PlaneSet clipped;
    if (fn_800F8230(portal, frustum, &clipped, side)) {
        portal->mEyeDistance = fastSqrt(pointTriangleDistSq(mEye, portal->mPolygon.mPoints[0], portal->mPolygon.mPoints[1], portal->mPolygon.mPoints[2], 0));
        unsigned long fog;
        if (side) {
            fog = portal->fn_800FB64C();
        } else {
            fog = portal->fn_800FB658();
        }
        if (!fog || portal->mEyeDistance < portal->mOpaqueDistance) {
            drawCell(side ? portal->mFront : portal->mBack, &clipped);
            if (!fog && !g_renderPortals.getValue()) {
                goto done;
            }
        }
        fn_800F8804(portal);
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

int CellPortalGraph::fn_800F8230(Portal* p, const PlaneSet* in, PlaneSet* out, int side)
{
    // NON-MATCHING: 54 of 232 instructions differ (ours has 1 fewer), starting before the call to
    // pointTriangleDistSq.
    Polygon poly = p->mPolygon;
    if (fabsf(planeDistance(p->mPolygon.mPlane, mEye)) < 1.0f && poly.distanceFrom(mEye, 1.0f) < 1.0f) {
        *out = *in;
        return 1;
    }
    for (int i = 0; i < in->mCount; i++) {
        fn_800F85D0(in->mPlanes[i], &poly, &poly);
        if (poly.mCount < 3) {
            return 0;
        }
    }
    out->mCount = 0;
    out->addPlane(in->mPlanes[0]);
    out->addPlane(in->mPlanes[1]);
    for (int i = 0; i < poly.mCount; i++) {
        int j = i + 1;
        if (j >= poly.mCount) {
            j = 0;
        }
        int a;
        int b;
        if (side) {
            a = j;
            b = i;
        } else {
            a = i;
            b = j;
        }
        Plane pl;
        planeThrough(pl, mEye, poly.mPoints[a], poly.mPoints[b]);
        out->addPlane(pl);
    }
    return 1;
}

void CellPortalGraph::fn_800F85D0(const Plane& plane, const Polygon* in, Polygon* out)
{
    // NON-MATCHING: 57 of 141 instructions differ, starting before the call to intersectLine.
    Polygon r;
    r.mCount = 0;
    int j = in->mCount - 1;
    float dj = planeDistance(plane, in->mPoints[j]);
    for (int i = 0; i < in->mCount; j = i, i++) {
        float di = planeDistance(plane, in->mPoints[i]);
        if (dj > -0.001f) {
            r.mPoints[r.mCount++] = in->mPoints[j];
        }
        if ((dj < -0.001f && di > 0.001f) || (dj > 0.001f && di < -0.001f)) {
            PlaneVec v = intersectLine(plane, (const PlaneVec&)in->mPoints[j],
                                               (const PlaneVec&)in->mPoints[i]);
            r.mPoints[r.mCount++] = *(Vec*)&v;
        }
        dj = di;
    }
    *out = r;
}

void CellPortalGraph::fn_800F8804(Portal* p)
{
    // NON-MATCHING: the corner loads come out in another order (register allocation)
    if (p->mId != mFrame) {
        p->mId = mFrame;
        DrawItem e;
        e.mRenderable = p;
        e.mMaterial = 0;
        const Vec& lo = p->mCachedBounds.getMin();
        const Vec& hi = p->mCachedBounds.getMax();
        Vec c((lo.mX + hi.mX) * 0.5f, (lo.mY + hi.mY) * 0.5f, (lo.mZ + hi.mZ) * 0.5f);
        e.mDepth = fastSqrt(distanceSq(c, mEye));
        mTransparent->push_back(e);
    }
}

// 0x800F8AD4
void CellPortalGraph::drawShadow(Renderable* shadow, float distance)
{
    DrawItem item;
    item.mMaterial = shadow->fn_801338E0();
    item.mDepth = distance;
    item.mDistance = distance;
    item.mRenderable = shadow;
    mTransparent->push_back(item);
}

static inline float clampValue(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

void Portal::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: 52 of 169 instructions differ (ours has 1 fewer), starting before the call to
    // setModelMatrix.
    if (mColor == g_whiteF) {
        return;
    }
    float a = 0.3f;
    if (!(mPortalFlags & 0x10)) {
        float t = mEyeDistance - mFadeDistance;
        if (t <= 0.0f) {
            return;
        }
        a = clampValue(t / (mOpaqueDistance - mFadeDistance), 0.0f, 1.0f);
    }
    setModelMatrix(&g_identity, 0);
    RenderMaterial tev;
    unsigned short idx[16];
    Struct_80166620_Vert v[16];
    for (int i = 15; i >= 0; i--) {
        (idx[i]) = i;
    }
    const PortalColor* col = getColor();
    Vec4 c(col->unk0, col->unk4, col->unk8, a);
    for (int i = 0; i < mPolygon.mCount; i++) {
        v[i].mPos = mPolygon.mPoints[i];
        v[i].mColor = 0xFFFFFFFF;
    }
    tev.fn_801608F4();
    tev.setMaterialColor(c);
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
    if (a < 1.0f) {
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
    tev.fn_801614FC(0);
    fn_80166620(mPolygon.mCount, idx, mPolygon.mCount, v, 0, 6, 1);
}

static inline Vec addVectors(const Vec& a, const Vec& b)  // sum
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec crossProduct(const Vec& a, const Vec& b)
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, a.mZ * b.mX - a.mX * b.mZ, a.mX * b.mY - b.mX * a.mY);
}

static inline float dotProduct(const Vec& a, const Vec& b)
{
    return a.mX * b.mX + a.mY * b.mY + a.mZ * b.mZ;
}

int Portal::fn_800F8FC0(const Vec& a, const Vec& b, LevelCell** cell, Vec* hit, float* t)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 62 of 153 instructions
    // differ.
    float tmin = -1.0f;
    if (!t) {
        t = &tmin;
    }
    float da = planeDistance(mPolygon.mPlane, a);
    float db = planeDistance(mPolygon.mPlane, b);
    if (!(da < 0.0f) != (db < 0.0f)) {
        return 0;
    }
    float s = da / (da - db);
    if (s <= *t) {
        return 0;
    }
    Vec p = addVectors(a, subtract(b, a) * s);
    const Vec& n = mPolygon.mPlane.mNormal;
    int count = mPolygon.mCount;
    const Vec* pts = mPolygon.mPoints;
    int i;
    int j = count - 1;
    for (i = 0; i < count; i++) {
        const Vec& v = pts[i];
        Vec c = crossProduct(subtract(v, pts[j]), n);
        if (dotProduct(subtract(p, v), c) > 0.0f) {
            break;
        }
        j = i;
    }
    if (i == count) {
        if (cell) {
            *cell = da < 0.0f ? mBack : mFront;
        }
        if (hit) {
            *hit = p;
        }
        *t = s;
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
            if (portal->fn_800F8FC0(from, to, &next, 0, &at) && next != cell) {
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
        entry->setBounds(*addItem->fn_v19());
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
static inline void castOnBox(LevelCell* z, Shadow* s, const AABox& box)
{
    ScratchVector<CellEntry*> es(0);
    BoxTreeLeafVector& leaves = (BoxTreeLeafVector&)es;
    es.clear();
    for (unsigned long i = 0; i < es.size(); i++) {
        leaves.begin()[i] = (*(es.begin() + i));
    }
    z->mTree.findInBox(box, leaves);
    for (unsigned long i = 0; i < leaves.size(); i++) {
        es.begin()[i] = static_cast<CellEntry*>(leaves.begin()[i]);
    }
    leaveReceivers(s);
    for (unsigned long i = 0; i < es.size(); i++) {
        Renderable* r = es.begin()[i]->mRenderable;
        if (r->receivesShadows() && (!s->mCaster || (r != s->mCaster && !s->mCaster->fn_80133868(r))) != 0) {
            r->enterShadow(s);
            s->mReceivers.push_back(r);
        }
    }
}

void LevelCell::fn_800F99D4(int frame)
{
    // NON-MATCHING: ours calls makePlane where the original inlines it; 123 of 718 instructions
    // differ (ours has 3 more), starting before the call to makePlane.
    if (mReadyFrame == frame) {
        return;
    }
    mReadyFrame = frame;
    mHidden.clear();
    for (unsigned int i = 0; i < mAntiportals.size(); i++) {
        PlaneSet f;
        Portal* p = mAntiportals[i];
        const Polygon& poly = p->mPolygon;
        float d = planeDistance(poly.mPlane, mGraph->mEye);
        if (fabsf(d) < 0.1f) {
            continue;
        }
        bool flip = true;
        if (d < 0.0f) {
            flip = false;
        }
        f.clear();
        if (flip) {
            f.addPlane(Plane(-poly.mPlane.mNormal, -poly.mPlane.mDistance));
        } else {
            f.addPlane(poly.mPlane);
        }
        for (int j = 0; j < poly.mCount; j++) {
            int k = j + 1;
            if (k >= poly.mCount) {
                k = 0;
            }
            Plane e;
            if (!flip) {
                makePlane(e, (const PlaneVec&)mGraph->mEye, (const PlaneVec&)poly.mPoints[j], (const PlaneVec&)poly.mPoints[k]);
            } else {
                makePlane(e, (const PlaneVec&)mGraph->mEye, (const PlaneVec&)poly.mPoints[k], (const PlaneVec&)poly.mPoints[j]);
            }
            f.addPlane(e);
        }
        mHidden.push_back(f);
    }
    for (CircularIterator it(mItems.next); it != CircularIterator(&mItems); ++it) {
        if (entryOfNode(it.mNode)->mRenderable->fn_80133878()) {
            entryOfNode(it.mNode)->setBounds(*entryOfNode(it.mNode)->mRenderable->fn_v19());
            LevelCell* z = this;
            entryOfNode(it.mNode)->mRenderable->fn_80132914(&z);
        }
    }
    for (unsigned int i = 0; i < mShadows.size(); i++) {
        Shadow* s = mShadows[i];
        float dist;
        int vis = s->fn_8013935C(mGraph->mEye, dist);
        if (!g_renderShadows.getValue()) {
            vis = 0;
        }
        if (vis && s->prepare(frame)) {
            if (g_singleShadow.getValue()) {
                fn_800FA500(s);
            } else if (s->renderQuad()) {
                leaveReceivers(s);
                mGraph->drawShadow(s, dist);
            } else {
                int changed = s->mDirty;
                s->mDirty = 0;
                if (changed) {
                    castOnBox(this, s, s->mBounds);
                }
            }
        } else {
            leaveReceivers(s);
        }
    }
}

static inline unsigned long hasFlag20(const Class_800FA500* o)  // flag 0x20
{
    return o->fn_v26().unk0 & 0x20;
}

static inline Vec addVecs(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec lerp(const Vec& a, const Vec& b, float t)  // from a to b
{
    return addVecs(a, subtract(b, a) * t);
}

void LevelCell::fn_800FA500(Shadow* s)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; 222 of 580 instructions differ (ours has 3 fewer),
    // starting before the call to Renderable::leaveShadow.
    int changed = s->mDirty;
    s->mDirty = 0;
    if (!changed) {
        return;
    }
    leaveReceivers(s);
    Class_800FA500* caster = static_cast<Class_800FA500*>(s->mCaster);
    Vec from = caster->getCenter();
    Vec dir((float)g_shadowDirectionX.getValue(), (float)g_shadowDirectionY.getValue(),
            (float)g_shadowDirectionZ.getValue());
    float l = dir.lengthSquared();
    if (l != 0.0f) {
        dir *= fastRsqrt(l);
    }
    float range = (float)g_singleMaxDistance.getValue();
    Vec to = subtract(from, dir * range);
    float r = caster->getRadius();
    SweepHit hit;
    AABox box;
    box.fn_8017EA60(from);
    box.fn_8017EA60(to);
    box.grow(Vec(r, r, r));
    BoxTreeLeafVector objs(0);
    findThingsInBox((BoxTree*)g_sim->unkC0, box, objs);
    Struct_800FA500_Seg seg(from, to, r);
    float best = 1.0f;
    bool found = false;
    hit.mThing = 0;
    for (unsigned long i = 0; i < objs.size(); i++) {
        Class_800FA500* o = (Class_800FA500*)objs[i];
        if (o != caster && !o->asCritter() && (!o->isPlatform() || !hasFlag20(o)) &&
            o->testSweep(&seg, &hit) && hit.mTime <= best) {
            found = true;
            best = hit.mTime;
            hit.mThing = (Thing*)o;
        }
    }
    if (found) {
        Vec p = subtract(lerp(from, to, best), Vec(0.0f, 0.0f, r));
        AABox b;
        b.fn_8017EA60(p);
        b.grow(Vec(r, r, r));
        castOnBox(this, s, b);
    }
}

#include "elem/unk_static88.h"
