#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/Renderer.cpp"
// The renderer (elem/mud/Renderer.h).
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include "elem/mud/Renderer.h"
#include "elem/mud/gameshader.h"
#include "elem/bent/scope.h"
#include "elem/twig/restype.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/unk_nodealloc.h"
#include <algorithm>

// The original has a copy of STLport's find over renderable pointers here that nothing calls: an
// unused inline instantiates it (which header had it, and its element type, are unknown)
static inline Renderable** findRenderable(Renderable** begin, Renderable** end, Renderable* value)
{
    return std::find(begin, end, value);
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

SettingHandle g_oldStyleSorting("renderer/old style sorting", 1, 0, 2, 0);
SettingHandle g_skyCube("render/sky cube", 1, 0, 2, 0);
SettingHandle g_forceColorClear("render/force color clear", 0, 0, 2, 0);
int g_sameMaterial;  // the item being drawn has the previous one's material
extern SettingHandle g_renderWireframe;
extern Vec g_eye;  // the camera's position
extern Mat g_view;
extern float g_frameTime;
void* g_shadowFadeTexture;

void* findTexture(const char* name, ResourceSet* fileSet);  // a texture
void* newCellGraph(void* block);  // the cell graph's constructor
void fn_800F70E0(void* graph, const RenderLevelDef* level, void* arg);
void setClearColor(const Vec4& color, int mode);  // clears the screen
void disableFog();  // fog off
void setGXFog(float start, float end, const Vec4& color);  // fog
void copyDistortionTexture();
void setViewMatrix(const Mat& view);  // sets the view
void transformPoint4(const Mat& matrix, const Vec& in, Vec4& out);

// The view frustum's planes
struct ClipPlane : public Vec4 {
    ClipPlane() {}
    ~ClipPlane() {}
};

struct ClipPlanes {
    /* 0x000 */ ClipPlane mPlanes[16];
    /* 0x100 */ int mCount;  // how many
};

const ClipPlanes* getViewClipPlanes();


// 0x80133C4C
// No fog
Renderer::Renderer()
    : mFrame(100), mSectorCount(0), unk8(0), mSkyClears(0), mSectors(0), mEye(0.0f, 0.0f, 0.0f), mClearColor(0.0f, 0.0f, 0.0f, 1.0f), mCellGraph(0),
      mSkyEye(0.0f, 0.0f, 0.0f), mSkyCell(g_noCell)
{
    mFogEnd = 0.0f;
}

void Renderer::drawList(unsigned long mask, DrawList& items)
{
    // Unrolled four times by hand. NON-MATCHING: 13 of 144 instructions differ.
    int prev = 0;
    int count = items.size();
    int remaining = count % 4;
    count -= remaining;
    for (int i = 0; i < count; i += 4) {
        {
            DrawItem* it = &items[i];
            Renderable* renderable = it->mRenderable;
            if (renderable->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                renderable->drawItem(mask, it);
            }
            prev = it->mMaterial;
        }
        {
            DrawItem* it = &items[i + 1];
            Renderable* renderable = it->mRenderable;
            if (renderable->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                renderable->drawItem(mask, it);
            }
            prev = it->mMaterial;
        }
        {
            DrawItem* it = &items[i + 2];
            Renderable* renderable = it->mRenderable;
            if (renderable->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                renderable->drawItem(mask, it);
            }
            prev = it->mMaterial;
        }
        {
            DrawItem* it = &items[i + 3];
            Renderable* renderable = it->mRenderable;
            if (renderable->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                renderable->drawItem(mask, it);
            }
            prev = it->mMaterial;
        }
    }
    for (int extra = 0; extra < remaining; extra++) {
        {
            DrawItem* it = &items[count + extra];
            Renderable* renderable = it->mRenderable;
            if (renderable->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                renderable->drawItem(mask, it);
            }
            prev = it->mMaterial;
        }
    }
}

// 0x80133F68
void Renderer::initializeRenderer(const RenderLevelDef* level, void* arg)
{
    // NON-MATCHING: the original calls CellPortalGraph::initializeGraph, __14Class_800FB764 where
    // ours inlines it; ours calls fn_800F70E0, newCellGraph where the original inlines it; the
    // original's stack frame is 0x8 bytes larger; an if/else is laid out the other way round; 80 of
    // 147 instructions differ (ours has 6 fewer), starting before the call to
    // __14Class_80181E2CPCciT1.
    ELEM_SCOPE(147);
    g_shadowFadeTexture = findTexture("system/shadows/fadeout.tif", 0);
    mCellGraph = newCellGraph(operator new(0x3C));
    int count = level->mSectorCount;
    mSectorCount = count;
    unk8 = level->unk30;
    if (count != 0) {
        mSectors = new Sector[count];
    } else {
        mSectors = 0;
    }
    fn_800F70E0(mCellGraph, level, arg);
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].setUp((const SectorDef*)((const char*)&level->mSectorsOffset + level->mSectorsOffset) + i, this, 1);
    }
    mSkyCell.set(level->mSky);
    float scale = 1.0f / 100.0f;
    Vec viewpoint(level->mSkyViewpoint * scale, level->unkC * scale, level->unk10 * scale);
    mSkyEye = viewpoint;
    mSkyClears = 0;
    if (!mSkyCell.isValid()) {
        return;
    }
    LevelCell* sky = ((CellPortalGraph*)mCellGraph)->getCell(mSkyCell.mIndex);
    sky->mNextItem = sky->mItems.next;
    // nothing in the sky cell (an empty list's "first entry" is the cell itself, whose mRenderable
    // overlaps mItemCount)
    if (!static_cast<CircularLink<CellEntry>*>(sky->mItems.next)->owner()->mRenderable) {
        const CellRecord* rec = (const CellRecord*)((const char*)&level->mCellsOffset + level->mCellsOffset) + mSkyCell.mIndex;
        mClearColor[0] = rec->mClearColor[0];
        mClearColor[1] = rec->mClearColor[1];
        mClearColor[2] = rec->mClearColor[2];
        mClearColor[3] = rec->mClearColor[3];
        mSkyClears = 1;
    }
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

// The center of a renderable's bounds
static inline Vec centerOf(const Renderable* renderable)
{
    return (renderable->mCachedBounds.mMin + renderable->mCachedBounds.mMax) * 0.5f;
}

// 0x801341B4
void Renderer::sortItems(DrawItem* begin, DrawItem* end)
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 151 of 223 instructions differ
    // (ours has 4 fewer), starting before the call to AABox::makeEmpty.
    AABox box;
    const Vec& top = box.mMax;
    DrawItem* item;
    for (item = begin; end != item; item++) {
        box = item->mRenderable->mCachedBounds;
        Vec extent(box.mMax.mX - box.mMin.mX, box.mMax.mY - box.mMin.mY, top.mZ - box.mMin.mZ);
        if (extent.mZ < 2.0f && extent.mX > 12.0f && extent.mY > 12.0f) {
            break;
        }
    }
    if (end == item) {
        std::sort(begin, end, FartherFirst());
        return;
    }
    // a floor: what is on the eye's side of it goes first
    std::swap(*begin, *item);
    const bool above = mEye.mZ < top.mZ;
    DrawItem* low = begin + 1;
    DrawItem* high = end;
    for (;;) {
        for (; low != high; low++) {
            if (above == (centerOf(low->mRenderable).mZ < top.mZ)) {
                break;
            }
        }
        if (low == high) {
            break;
        }
        while (low != high) {
            Vec center = centerOf((high - 1)->mRenderable);
            if (above != (center.mZ < top.mZ)) {
                break;
            }
            high--;
        }
        if (low == high) {
            break;
        }
        std::swap(*low++, *--high);
    }
    std::swap(*begin, *(low - 1));
    sortItems(begin, low - 1);
    sortItems(low, end);
}

// 0x80134530
// The sky, the opaque items by material, then the transparent ones farthest first
void Renderer::renderFrame()
{
    int clear = mSkyClears;
    if (g_forceColorClear.getValue() || g_renderWireframe.getValue()) {
        clear = 1;
    }
    setClearColor(mClearColor, clear ? 3 : 2);
    if (mFogEnd > 0.0f) {
        setGXFog(mFogStart, mFogEnd, mFogColor);
    } else {
        disableFog();
    }
    if (g_skyCube.getValue()) {
        drawSky();
    }
    sortByMaterial(mOpaque);
    drawList(1, mOpaque);
    GameShader::drawShadows();
    GameShader::beginFrame();
    copyDistortionTexture();
    sortByDepth(mTransparent);
    drawList(0x1000, mTransparent);
    drawList(4, mTransparent);
    g_frameTime = 0.0f;
}

// 0x80134678
// From the camera, through the cell graph's portals
void Renderer::gatherVisible(void* arg)
{
    mFrame++;
    mEye = g_eye;
    mOpaque.clear();
    mTransparent.clear();
    ClipPlanes frustum(*getViewClipPlanes());
    ((CellPortalGraph*)mCellGraph)->gatherVisible(mFrame, &mEye, (const PlaneSet*)&frustum, (LevelCell*)arg, &mOpaque,
                                                  &mTransparent);
}

// 0x801347B4
// What is in the sky's cells, without a frustum
void Renderer::drawSkyContents(LevelCell* sky, const Vec* eye)
{
    PlaneSet frustum;
    ((CellPortalGraph*)mCellGraph)->gatherVisible(mFrame, eye, &frustum, sky, &mSkyOpaque, &mSkyTransparent);
    sortByMaterial(mSkyOpaque);
    drawList(1, mSkyOpaque);
    GameShader::drawShadows();
    GameShader::beginFrame();
    sortByDepth(mSkyTransparent);
    drawList(4, mSkyTransparent);
}

// 0x801348B0
void Renderer::drawSky()
{
    // NON-MATCHING: 39 of 119 instructions differ (ours has 6 fewer), starting before the call to
    // CellPortalGraph::getCell.
    if (mSkyCell.isValid()) {
        LevelCell* sky = ((CellPortalGraph*)mCellGraph)->getCell(mSkyCell.mIndex);
        sky->mNextItem = sky->mItems.next;
        if (static_cast<CircularLink<CellEntry>*>(sky->mItems.next)->owner()->mRenderable) {  // something in it
            Mat saved = g_view;
            Mat matrix = saved;
            Vec4 zero(0.0f, 0.0f, 0.0f, 0.0f);
            transformPoint4(matrix, Vec(-mSkyEye), zero);
            setViewMatrix(matrix);
            drawSkyContents(sky, &mSkyEye);
            setViewMatrix(saved);
        }
    }
}

#include "elem/unk_static48.h"
