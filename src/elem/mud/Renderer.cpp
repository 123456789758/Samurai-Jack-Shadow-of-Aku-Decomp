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
static inline Renderable** fn_80134CA0_inline(Renderable** begin, Renderable** end, Renderable* value)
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
void* fn_800FB764(void* block);  // the cell graph's constructor
void fn_800F70E0(void* graph, const RenderLevelDef* level, void* arg);
void setClearColor(const Vec4& color, int mode);  // clears the screen
void disableFog();  // fog off
void setGXFog(float start, float end, const Vec4& color);  // fog
void copyDistortionTexture();
void setViewMatrix(const Mat& view);  // sets the view
void transformPoint4(const Mat& matrix, const Vec& in, Vec4& out);

// The view frustum's planes
struct Struct_8016ACEC_Plane : public Vec4 {
    Struct_8016ACEC_Plane() {}
    ~Struct_8016ACEC_Plane() {}
};

struct Struct_8016ACEC {
    /* 0x000 */ Struct_8016ACEC_Plane unk0[16];
    /* 0x100 */ int mCount;  // how many
};

const Struct_8016ACEC* getViewClipPlanes();

struct Struct_800FB8C4 {
    /* 0x00 */ struct Struct_800FB8C4_Sky {
        /* 0x00 */ char unk0[0x8];
        /* 0x08 */ int unk8;  // a cube
    }* unk0;
    /* 0x04 */ char unk4[0x8];
    /* 0x0C */ Struct_800FB8C4_Sky* unkC;
};

// 0x80133C4C
// No fog
Renderer::Renderer()
    : mFrame(100), mSectorCount(0), unk8(0), mSkyClears(0), mSectors(0), mEye(0.0f, 0.0f, 0.0f), mClearColor(0.0f, 0.0f, 0.0f, 1.0f), mCellGraph(0),
      mSkyEye(0.0f, 0.0f, 0.0f), mSkyCell(g_noCell)
{
    mFogEnd = 0.0f;
}

void Renderer::fn_80133D28(unsigned long mask, DrawList& items)
{
    // Unrolled four times by hand. NON-MATCHING: 13 of 144 instructions differ.
    int prev = 0;
    int n = items.size();
    int rem = n % 4;
    n -= rem;
    for (int i = 0; i < n; i += 4) {
        {
            DrawItem* it = &items[i];
            Renderable* r = it->mRenderable;
            if (r->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->mMaterial;
        }
        {
            DrawItem* it = &items[i + 1];
            Renderable* r = it->mRenderable;
            if (r->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->mMaterial;
        }
        {
            DrawItem* it = &items[i + 2];
            Renderable* r = it->mRenderable;
            if (r->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->mMaterial;
        }
        {
            DrawItem* it = &items[i + 3];
            Renderable* r = it->mRenderable;
            if (r->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->mMaterial;
        }
    }
    for (int j = 0; j < rem; j++) {
        {
            DrawItem* it = &items[n + j];
            Renderable* r = it->mRenderable;
            if (r->mRenderFlags & mask) {
                g_sameMaterial = it->mMaterial == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->mMaterial;
        }
    }
}

void Renderer::initializeRenderer(const RenderLevelDef* level, void* a)
{
    // NON-MATCHING: the original calls CellPortalGraph::initializeGraph, __14Class_800FB764 where
    // ours inlines it; ours calls fn_800F70E0, fn_800FB764 where the original inlines it; the
    // original's stack frame is 0x8 bytes larger; an if/else is laid out the other way round; 80 of
    // 147 instructions differ (ours has 6 fewer), starting before the call to
    // __14Class_80181E2CPCciT1.
    ELEM_SCOPE(147);
    g_shadowFadeTexture = findTexture("system/shadows/fadeout.tif", 0);
    mCellGraph = fn_800FB764(operator new(0x3C));
    int n = level->mSectorCount;
    mSectorCount = n;
    unk8 = level->unk30;
    if (n != 0) {
        mSectors = new Sector[n];
    } else {
        mSectors = 0;
    }
    fn_800F70E0(mCellGraph, level, a);
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].fn_801366E4((const char*)&level->mSectorsOffset + level->mSectorsOffset + i * 0x44, this, 1);
    }
    mSkyCell.set(level->mSky);
    float s = 1.0f / 100.0f;
    Vec c(level->mSkyViewpoint * s, level->unkC * s, level->unk10 * s);
    mSkyEye = c;
    mSkyClears = 0;
    if (!mSkyCell.isValid()) {
        return;
    }
    Struct_800FB8C4* sky = (Struct_800FB8C4*)((CellPortalGraph*)mCellGraph)->getCell(mSkyCell.mIndex);
    sky->unkC = sky->unk0;
    if (sky->unk0->unk8 == 0) {
            const float* rec = (const float*)((const char*)&level->mCellsOffset + level->mCellsOffset + mSkyCell.mIndex * 0x44);
            mClearColor[0] = rec[6];
            mClearColor[1] = rec[7];
            mClearColor[2] = rec[8];
            mClearColor[3] = rec[9];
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
static inline Vec fn_801341B4_inline(const Renderable* r)
{
    return (r->mCachedBounds.mMin + r->mCachedBounds.mMax) * 0.5f;
}

void Renderer::fn_801341B4(DrawItem* begin, DrawItem* end)
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 151 of 223 instructions differ
    // (ours has 4 fewer), starting before the call to AABox::makeEmpty.
    AABox box;
    const Vec& top = box.mMax;
    DrawItem* p;
    for (p = begin; end != p; p++) {
        box = p->mRenderable->mCachedBounds;
        Vec d(box.mMax.mX - box.mMin.mX, box.mMax.mY - box.mMin.mY, top.mZ - box.mMin.mZ);
        if (d.mZ < 2.0f && d.mX > 12.0f && d.mY > 12.0f) {
            break;
        }
    }
    if (end == p) {
        std::sort(begin, end, FartherFirst());
        return;
    }
    // a floor: what is on the eye's side of it goes first
    std::swap(*begin, *p);
    const bool above = mEye.mZ < top.mZ;
    DrawItem* lo = begin + 1;
    DrawItem* hi = end;
    for (;;) {
        for (; lo != hi; lo++) {
            if (above == (fn_801341B4_inline(lo->mRenderable).mZ < top.mZ)) {
                break;
            }
        }
        if (lo == hi) {
            break;
        }
        while (lo != hi) {
            Vec c = fn_801341B4_inline((hi - 1)->mRenderable);
            if (above != (c.mZ < top.mZ)) {
                break;
            }
            hi--;
        }
        if (lo == hi) {
            break;
        }
        std::swap(*lo++, *--hi);
    }
    std::swap(*begin, *(lo - 1));
    fn_801341B4(begin, lo - 1);
    fn_801341B4(lo, end);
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
        fn_801348B0();
    }
    sortByMaterial(mOpaque);
    fn_80133D28(1, mOpaque);
    GameShader::fn_80103B38();
    GameShader::fn_80103A90();
    copyDistortionTexture();
    sortByDepth(mTransparent);
    fn_80133D28(0x1000, mTransparent);
    fn_80133D28(4, mTransparent);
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
    Struct_8016ACEC frustum(*getViewClipPlanes());
    ((CellPortalGraph*)mCellGraph)->gatherVisible(mFrame, &mEye, (const PlaneSet*)&frustum, (LevelCell*)arg, &mOpaque,
                                                  &mTransparent);
}

// 0x801347B4
// What is in the sky's cells, without a frustum
void Renderer::drawSkyContents(void* sky, const Vec* eye)
{
    PlaneSet frustum;
    ((CellPortalGraph*)mCellGraph)->gatherVisible(mFrame, eye, &frustum, (LevelCell*)sky, &mSkyOpaque, &mSkyTransparent);
    sortByMaterial(mSkyOpaque);
    fn_80133D28(1, mSkyOpaque);
    GameShader::fn_80103B38();
    GameShader::fn_80103A90();
    sortByDepth(mSkyTransparent);
    fn_80133D28(4, mSkyTransparent);
}

void Renderer::fn_801348B0()
{
    // NON-MATCHING: 39 of 119 instructions differ (ours has 6 fewer), starting before the call to
    // CellPortalGraph::getCell.
    if (mSkyCell.isValid()) {
        Struct_800FB8C4* sky = (Struct_800FB8C4*)((CellPortalGraph*)mCellGraph)->getCell(mSkyCell.mIndex);
        sky->unkC = sky->unk0;
        if (sky->unk0->unk8 != 0) {
            Mat saved = g_view;
            Mat m = saved;
            Vec4 o(0.0f, 0.0f, 0.0f, 0.0f);
            transformPoint4(m, Vec(-mSkyEye), o);
            setViewMatrix(m);
            drawSkyContents(sky, &mSkyEye);
            setViewMatrix(saved);
        }
    }
}

#include "elem/unk_static48.h"
