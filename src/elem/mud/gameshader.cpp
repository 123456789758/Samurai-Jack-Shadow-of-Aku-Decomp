#pragma implementation "gameshader.h"
#line 2 "c:/ad/jack/src/elem/mud/gameshader.cpp"
// The game's materials (elem/mud/gameshader.h): each material type (MaterialDef::mType) has its
// own TEV setup for its layers; the shadows that fall on what it draws are added as extra stages,
// or queued to be drawn in a pass of their own at the end of the frame.
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include <algorithm>
#include "elem/mud/gameshader.h"
#include "elem/bent/debug.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

// Some header has an unused inline that calls std::find on a list of shadows: the file has a copy
// of it nothing calls
static inline Shadow** fn_801047C8_inline(Shadow** b, Shadow** e,
                                                   Shadow* s)
{
    return std::find(b, e, s);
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

extern int g_renderFrame;              // the frame (elem/mud/Renderer.cpp)
extern const Vec4 g_blackF;       // black (elem/bent/color.cpp)

float g_shaderTime = 0.0f;
float g_frameTime = 0.0f;
int g_fallbackPass = 0;
int g_freeShadowEntries = 0x800;
Shadow* g_drawnShadows = 0;
ShadowMeshEntry g_shadowEntries[0x800];

// Colors for type 11, picked by a hash of the description's unk50 (the rest of the .data object,
// 0x6CC bytes of byte tables, is unreferenced)
static float s_debugColors[6][3] = {
    {1.0f, 0.6f, 0.6f}, {1.0f, 1.0f, 0.6f}, {0.6f, 1.0f, 0.6f},
    {0.6f, 1.0f, 1.0f}, {0.6f, 0.6f, 1.0f}, {1.0f, 0.6f, 1.0f},
};

SettingHandle g_renderShadows("render/shadows/render shadows", 1, 0, 2, 0);
static RenderMaterial s_shadowTev;  // the shadow pass's
SettingHandle g_forceFallback("render/shadows/force fallback mode", 0, 0, 2, 0);

unsigned long hashWord(unsigned long key);  // a hash (elem/bent/utils.cpp)

inline int MaterialDef::fn_801049C8_inline() const
{
    if (mFlags & 0x10) {
        return 1;
    }
    return 0;
}

// 0x801049AC
// The animation time of the materials
void GameShader::advanceTime(float dt)
{
    g_frameTime = dt;
    g_shaderTime += dt;
}

// 0x801049C0
float GameShader::getTime()
{
    return g_shaderTime;
}

// 0x801049C8
GameShader::GameShader()
{
    mSetUp = 0;
    mShadowPassMask = 0;
    mFade = 1.0f;
    mDef = 0;
    mAlpha = 1.0f;
    unk464 = Vec(0.0f, 0.0f, 0.0f);
}

// 0x80104A64
void GameShader::setAlpha(float alpha)
{
    if (mAlpha == alpha) {
        return;
    }
    mAlpha = alpha;
    mSetUp = 0;
}

// 0x80104A80
void GameShader::setFade(float fade)
{
    if (mFade == fade) {
        return;
    }
    mFade = fade;
    mSetUp = 0;
}

// 0x80104A9C
// Whether it is translucent, given its first n layers
void GameShader::updateTranslucency(int count)
{
    MaterialDef* def = mDef;
    mTranslucent = 0;
    mFadeBelowOne = 0;
    if (mAlpha * def->mAlpha < 1.0f) {
        mTranslucent = 1;
    }
    for (int i = 0; i < count; i++) {
        if (def->mLayers[i].mFlags & 0x20000000) {
            mTranslucent = 1;
        }
    }
    if (mFade < 1.0f) {
        mFadeBelowOne = 1;
    }
    if (mDef->mOpaqueMode != 0) {
        if (mDef->mOpaqueMode == 1) {
            RenderMaterial& tev = mTev;
            tev.mFlagBits.mDepthUpdate = 1;
        } else {
            RenderMaterial& tev = mTev;
            tev.mFlagBits.mDepthUpdate = 0;
        }
    } else {
        if (mTranslucent != 0) {
            RenderMaterial& tev = mTev;
            tev.mFlagBits.mDepthUpdate = 0;
        } else {
            RenderMaterial& tev = mTev;
            tev.mFlagBits.mDepthUpdate = 1;
        }
    }
}

// 0x80104B60
int GameShader::fn_80104B60()
{
    return 0;
}

// 0x80104B68
// The TEV blend mode for a description's
int GameShader::blendModeFor(int mode)
{
    if (mode == 500) {
        if (mTranslucent || mFadeBelowOne) {
            return 4;
        }
        return 0;
    }
    if (mode != 0) {
        mTranslucent = 1;
    }
    if (mode == 3) {
        mode = 5;
    }
    return mode;
}

// 0x80104BBC
void GameShader::setupLayerStage(int stage, int layer)
{
    fn_80100640(stage, &mDef->mLayers[layer]);
}

// 0x80104BEC
void GameShader::clearStage(int stage)
{
    mTev.setStage(stage, 0, 0, 0);
}

// 0x80104C1C
void GameShader::fn_80104C1C()
{
}

// 0x80104C20
// Type 16: the screen texture through a scaled texture matrix (distortion)
void GameShader::setupType16()
{
    void* screen = getScreenTexture();
    if (screen) {
        MaterialLayer* layer = &mDef->mLayers[0];
        layer->mByName = 0;
        int* offset = &layer->mTexture.mOffset;
        *offset = (char*)screen - (char*)offset;
    }
    if (mDef->mLayerCount < 2) {
        fn_80101124(0);
    } else {
        fn_80102C7C();
    }
    PSMTX44Identity(mTexMatrices[0].mValues);
    Vec v0(0.0f, -0.1f, 0.0f);
    Vec v1(1.0f, -0.9f, 1.0f);
    makeTranslation(mTexMatrices[0], v0);
    scaleRows(mTexMatrices[0], v1);
    mTev.mStages[0].mMatrix = &mTexMatrices[0];
}

// 0x80104CF8
Vec4 GameShader::setFirstColor(const Vec& color)
{
    Vec4 old(mDef->mColors.mFirst, 1.0f);
    mDef->mColors.mFirst = Vec(color);
    updateColors();
    return old;
}

// 0x80104DB0
Vec4 GameShader::setThirdColor(const Vec& color)
{
    Vec4 old(mDef->mColors.mThird, 1.0f);
    mDef->mColors.mThird = Vec(color);
    updateColors();
    return old;
}

// 0x80104E68
Vec4 GameShader::setSecondColor(const Vec& color)
{
    Vec4 old(mDef->mColors.mSecond, 1.0f);
    mDef->mColors.mSecond = Vec(color);
    updateColors();
    return old;
}

// 0x80104F20
int GameShader::isTranslucent()
{
    setUp();
    return mTranslucent;
}

// 0x80104F50
// Up to 0x800 entries a frame
void GameShader::queueShadow(Shadow* shadow, MeshBatch* mesh)
{
    if (g_freeShadowEntries == 0) {
        return;
    }
    if (!shadow->mDrawReceivers) {
        shadow->mNextDrawn = g_drawnShadows;
        g_drawnShadows = shadow;
    }
    g_freeShadowEntries--;
    ShadowMeshEntry* entry = &g_shadowEntries[g_freeShadowEntries];
    entry->mMesh = mesh;
    entry->mNext = shadow->mDrawReceivers;
    shadow->mDrawReceivers = entry;
}

// 0x80104FA4
void GameShader::fn_80104FA4()
{
}

void GameShader::fn_80104FA8(MeshBatch* m)
{
    // NON-MATCHING: ours has an extra `mr r12, r7`; the original has an extra `mr r12, r7`.
    if (!g_renderShadows.getValue() || mTranslucent || (mTev.mFlags & 1) == 0 || !mShadowPassMask) {
        return;
    }
    InPlaceVector<Shadow*, 10>& v = mShadows;
    for (Shadow** p = v.mData; p != v.mEnd; p++) {
        if ((int)mShadowPassMask >> (p - v.mData) & 1) {
            queueShadow(*p, m);
        }
    }
}

// 0x80105074
void GameShader::resetSetup()
{
    mSetUp = 0;
}

// 0x80105080
bool GameShader::sameDef(const MaterialDef* def)
{
    return memcmp(mDef, def, sizeof(MaterialDef) -
                                 (4 - def->mLayerCount) * sizeof(MaterialLayer)) == 0;
}

// 0x80100558
void GameShader::updateColors()
{
    MaterialDef* def = mDef;
    Vec4 first(def->mColors.mFirst, 1.0f);
    Vec4 second(def->mColors.mSecond, 1.0f);
    Vec4 third(def->mColors.mThird, 1.0f);
    mTev.mFirstColor = first;
    mTev.mSecondColor = second;
    mTev.mThirdColor = third;
}

void GameShader::fn_80100640(int stage, const MaterialLayer* l)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 81 of 201 instructions differ
    // (ours has 11 fewer), starting before the call to findTexture.
    void* tex;
    if (l->mByName != 0) {
        tex = findTexture((const char*)&l->mTexture + l->mTexture.mOffset, 0);
    } else {
        tex = 0;
        if (l->mTexture.mOffset != 1) {
            tex = (char*)&l->mTexture + l->mTexture.mOffset;
        }
    }
    mTev.setStage(stage, tex, l->mCoordMode, l->mFlags);
    MaterialStage& s = mTev.mStages[stage];
    float t = g_shaderTime;
    s.mMatrix = 0;
    if (l->mFrameSpeed != 0.0f) {
        s.mFrame = l->mFrameSpeed * t;
    } else {
        s.mFrame = l->mFrame;
    }
    if (l->mMatrixMode == 2) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                (*(mTexMatrices[stage].mValues + i))[j] = l->mMatrix[i][j];
            }
        }
        s.mMatrix = &mTexMatrices[stage];
        return;
    }
    float u;
    if (l->mScroll.mU != 0.0f) {
        float x = l->mScroll.mU * t;
        u = x - (int)floor(x);
    } else {
        u = l->mOffset.mU;
    }
    float v;
    if (l->mScroll.mV != 0.0f) {
        float x = l->mScroll.mV * t;
        v = x - (int)floor(x);
    } else {
        v = l->mOffset.mV;
    }
    bool moved = false;
    bool any = false;
    if (u != 0.0f || v != 0.0f) {
        moved = true;
    }
    if (moved || l->mRotation != 0.0f || l->mScale != 1.0f) {
        any = true;
    }
    if (any) {
        Mat& m = mTexMatrices[stage];
        PSMTX44Identity(m.mValues);
        makeTranslation(m, Vec(u, v, 0.0f));
        preRotate(m, Vec(0.0f, 0.0f, 1.0f), l->mRotation * 0.017453292f);
        scaleRows(m, Vec(l->mScale, l->mScale, 1.0f));
        if (matricesEqual(m, g_identity) != 1) {
            s.mMatrix = &m;
        }
    }
}

void GameShader::fn_80100964()
{
    // NON-MATCHING: 64 of 179 instructions differ (ours has 9 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    updateTranslucency(0);
    RenderMaterial& s = mTev;
    s.mStageCount = 1;
    mTev.setOpCount(1);
    mTev.mBlendMode = 1;
    float a = mFade * mAlpha * mDef->mAlpha + 0.1f;
    mTev.setMaterialColor(Vec4(a, a, a, a));
    if (mDef->mType == 0xB) {
        const float* c = (*(s_debugColors + hashWord(mDef->mBlendMode) % 6));
        mTev.setMaterialColor(Vec4(c[0], c[1], c[2], 1.0f));
    }
    int i = 0;
    setupLayerStage(i, 0);
    if (mDef->mType == 0xB) {
        (*(mTev.mColorOps + i)).mInputB = 4;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 0x17;
    } else {
        i = 0;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 3;
        mTev.mColorOps[i].mInputB = 4;
    }
    i = 0;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 0x17;
    mTev.mAlphaOps[i].mInputB = 4;
    if (mDef->mLayerCount > 1) {
        mTev.mStageCount = 2;
        mTev.setOpCount(2);
        i++;
        setupLayerStage(i, 1);
        mTev.mColorOps[i].mInputA = 2;
        mTev.mColorOps[i].mKind = 4;
        mTev.mColorOps[i].mInputB = 3;
        mTev.mAlphaOps[i].mInputA = 2;
        mTev.mAlphaOps[i].mKind = 1;
        mTev.mAlphaOps[i].mInputB = 3;
    }
    mTev.mFlagBits.mDepthUpdate = 0;
    mTev.mFlagBits.mLit = 0;
    mTev.mFlagBits.b31 = 0;
    mTev.mFlagBits.b30 = 0;
    mTev.mFlagBits.b29 = 0;
    mTev.mFlagBits.b28 = 0;
    mTev.mFlagBits.b27 = 0;
    mTev.mFlagBits.b26 = 0;
    mTev.mFlagBits.b25 = 0;
    mTev.mFlagBits.b24 = 0;
    mTev.mFlagBits.b28 = 1;
    mTev.mFlagBits.mDepthEqual = 0;
    mTev.mFlagBits.mDepthGreaterEqual = 0;
    mTev.mFlagBits.mDepthLessEqual = 0;
    mTev.mFlagBits.mDepthAlways = 0;
    mTev.mFlagBits.mDepthLessEqual = 1;
}

// 0x80100C30
void GameShader::setupType18()
{
    updateTranslucency(0);
    RenderMaterial& tev = mTev;
    tev.mStageCount = 1;
    mTev.setOpCount(1);
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    int i = 0;
    setupLayerStage(i, 0);
    unsigned int mode = mDef->mBlendMode;
    if (mode == 10) {
        mTev.mBlendMode = 2;
        mTev.mColorOps[i].mInputA = 4;
        mTev.mColorOps[i].mKind = 0x19;
        mTev.mColorOps[i].mInputB = 4;
        mTev.mAlphaOps[i].mInputA = 3;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 4;
    } else {
        mTev.mBlendMode = mode;
        i = 0;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputB = 4;
        mTev.mAlphaOps[i].mInputA = 3;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 4;
    }
    tev.mFlagBits.mDepthUpdate = 0;
    tev.mFlagBits.mLit = 0;
    tev.mFlagBits.b31 = 0;
    tev.mFlagBits.b30 = 0;
    tev.mFlagBits.b29 = 0;
    tev.mFlagBits.b28 = 0;
    tev.mFlagBits.b27 = 0;
    tev.mFlagBits.b26 = 0;
    tev.mFlagBits.b25 = 0;
    tev.mFlagBits.b24 = 0;
    tev.mFlagBits.b28 = 1;
    tev.mFlagBits.mDepthEqual = 0;
    tev.mFlagBits.mDepthGreaterEqual = 0;
    tev.mFlagBits.mDepthLessEqual = 0;
    tev.mFlagBits.mDepthAlways = 0;
    tev.mFlagBits.mDepthEqual = 1;
}

// 0x80100DDC
void GameShader::setupType12()
{
    mDef->mFlags |= 0x20;
    updateTranslucency(0);
    RenderMaterial& tev = mTev;
    tev.mStageCount = 1;
    mTev.setOpCount(1);
    mTev.mBlendMode = 4;
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(alpha, alpha, alpha, alpha));
    int i = 0;
    setupLayerStage(i, 0);
    (*(mTev.mColorOps + 0)).mInputA = 3;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 1;
    mTev.mAlphaOps[i].mInputB = 4;
}

void GameShader::fn_80100F44()
{
    // NON-MATCHING: 63 of 120 instructions differ (ours has 6 fewer), starting before the call to
    // GameShader::fn_80101124.
    RenderMaterial& s = mTev;
    if (g_fallbackPass || mDef->mLayerCount < 2) {
        fn_80101124(0);
        return;
    }
    updateTranslucency(0);
    float a = mFade * mAlpha * mDef->mAlpha;
    s.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    s.setOpCount(2);
    s.mStageCount = 2;
    int i = 0;
    setupLayerStage(i, 0);
    (*(s.mColorOps + 0)).mInputA = 3;
    (s.mColorOps[i]).mKind = 0x16;
    s.mColorOps[i].mInputB = 1;
    (s.mAlphaOps[i]).mInputA = 4;
    s.mAlphaOps[i].mKind = 0x16;
    s.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    s.mStages[1].mFlags = 0xC0000;
    s.mStages[1].mCoordMode = 0xB;
    s.mColorOps[i].mInputA = 3;
    s.mColorOps[i].mKind = 1;
    s.mColorOps[i].mInputB = 2;
    s.mAlphaOps[i].mInputA = 4;
    s.mAlphaOps[i].mKind = 0x16;
    s.mAlphaOps[i].mInputB = 2;
}

void GameShader::fn_80101124(int a)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 77 of 166 instructions differ
    // (ours has 6 fewer), starting before the call to RenderMaterial::setMaterialColor.
    RenderMaterial& tev = mTev;
    MaterialDef* d = mDef;
    int n = d->mLayerCount;
    if (n > 1) {
        n = 1;
    }
    updateTranslucency(n);
    MaterialOp* c = tev.mColorOps;
    float f = mFade * mAlpha * mDef->mAlpha;
    tev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, f));
    tev.setOpCount(1);
    tev.mBlendMode = blendModeFor(d->mBlendMode);
    if (d->mLayerCount >= 1) {
        tev.mStageCount = 1;
        setupLayerStage(0, 0);
        if (!mDef->fn_801049C8_inline()) {
            c[0].mInputA = 3;
            c[0].mKind = 0x16;
            c[0].mInputB = 1;
        } else {
            c[0].mKind = 2;
            c[0].mInputB = 1;
            c[0].mInputA = 3;
        }
        tev.mAlphaOps[0].mKind = 1;
        tev.mAlphaOps[0].mInputB = 4;
        tev.mAlphaOps[0].mInputA = 3;
    } else {
        tev.mStageCount = 0;
        clearStage(0);
        c[0].mInputA = 1;
        c[0].mKind = 0x16;
        c[0].mInputB = 1;
        tev.mAlphaOps[0].mInputA = 4;
        tev.mAlphaOps[0].mKind = 0x16;
        tev.mAlphaOps[0].mInputB = 4;
    }
}

void GameShader::fn_801013BC()
{
    // NON-MATCHING: 75 of 178 instructions differ (ours has 1 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    if (mDef->mLayerCount < 3) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mBlendMode = blendModeFor(500);
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    (*(mTev.mAlphaOps + i)).mInputB = 4;
    mTev.mColorOps[i].mInputA = 3;
    (*(mTev.mColorOps + i)).mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    i++;
    setupLayerStage(i, 2);
    mTev.mAlphaOps[i].mInputA = 3;
    (*(mTev.mAlphaOps + i)).mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
    mTev.mColorOps[i].mInputA = 2;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 0xD;
    mTev.mColorOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
    unsigned int n = 3;
    if (mDef->mLayerCount == 4) {
        n = 4;
        i++;
        setupLayerStage(i, 3);
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 2;
        mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
    }
    int ops = n;
    if (mDef->fn_801049C8_inline()) {
        ops = n + 1;
        clearStage(n);
        (mTev.mColorOps[n]).mInputA = 2;
        (*(mTev.mColorOps + n)).mKind = 2;
        mTev.mColorOps[n].mInputB = 1;
        mTev.mAlphaOps[n].mInputA = 2;
        mTev.mAlphaOps[n].mKind = 0x16;
        mTev.mAlphaOps[n].mInputB = 2;
    }
    mTev.mStageCount = n;
    mTev.setOpCount(ops);
}

void GameShader::fn_80101684()
{
    // NON-MATCHING: an if/else is laid out the other way round; 51 of 164 instructions differ (ours
    // has 8 fewer), starting before the call to RenderMaterial::setOpCount.
    MaterialDef* d = mDef;
    if (2 > d->mLayerCount) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 2;
    mTev.setOpCount(2);
    mTev.mBlendMode = blendModeFor(d->mBlendMode);
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    if (mDef->fn_801049C8_inline()) {
        (*(mTev.mColorOps + i)).mInputB = 1;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 2;
    } else {
        i = 0;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputB = 4;
        mTev.mColorOps[i].mInputA = 3;
    }
    i = 0;
    mTev.mAlphaOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 0x16;
    i++;
    setupLayerStage(i, 1);
    mTev.mColorOps[i].mInputA = 2;
    mTev.mColorOps[i].mKind = 0xF;
    mTev.mColorOps[i].mInputB = 3;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
}

void GameShader::fn_80101914()
{
    // NON-MATCHING: 48 of 140 instructions differ (ours has 1 more), starting before the call to
    // RenderMaterial::setOpCount.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(4);
    mTev.mStageCount = 2;
    mTev.setOpCount(2);
    mTev.mBlendMode = 5;
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    mTev.mColorOps[i].mInputA = 4;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 1;
    mTev.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    if (!mDef->fn_801049C8_inline()) {
        i = 1;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputB = 2;
    } else {
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mColorOps[i].mInputA = 3;
    }
    i = 1;
    mTev.mAlphaOps[i].mKind = 0x17;
    mTev.mAlphaOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 3;
}

void GameShader::fn_80101B40()
{
    // NON-MATCHING: 41 of 150 instructions differ (ours has 1 more), starting before the call to
    // RenderMaterial::setOpCount.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(4);
    mTev.mStageCount = 2;
    mTev.setOpCount(2);
    mTev.mBlendMode = blendModeFor(500);
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    mTev.mColorOps[i].mInputA = 4;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 1;
    mTev.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    if (!mDef->fn_801049C8_inline()) {
        i = 1;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputB = 2;
    } else {
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mColorOps[i].mInputA = 3;
    }
    i = 1;
    mTev.mAlphaOps[i].mKind = 0x17;
    mTev.mAlphaOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 3;
}

void GameShader::fn_80101D94()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 114 of 183 instructions differ
    // (ours has 13 fewer), starting before the call to RenderMaterial::setMaterialColor.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    RenderMaterial& s = mTev;
    updateTranslucency(0);
    s.mStageCount = mDef->mLayerCount;
    s.mBlendMode = blendModeFor(500);
    MaterialOp* c = s.mColorOps;
    MaterialOp* al = s.mAlphaOps;
    float a = mAlpha * mFade * mDef->mAlpha;
    s.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    setupLayerStage(0, 0);
    c[0].mKind = 0x16;
    al[0].mInputA = 4;
    c[0].mInputB = 4;
    al[0].mKind = 0x16;
    al[0].mInputB = 4;
    c[0].mInputA = 3;
    setupLayerStage(1, 1);
    c[1].mInputA = 3;
    c[1].mKind = 10;
    c[1].mInputB = 2;
    al[1].mInputA = 4;
    al[1].mKind = 0x16;
    al[1].mInputB = 2;
    int i;
    for (i = 2; mDef->mLayerCount > i; i++) {
        setupLayerStage(i, i);
        al[i].mInputB = 2;
        c[i].mInputA = 3;
        c[i].mKind = 10;
        c[i].mInputB = 2;
        al[i].mInputA = 4;
        al[i].mKind = 0x16;
    }
    if (!mDef->fn_801049C8_inline()) {
        s.setOpCount(mDef->mLayerCount);
    } else {
        s.setOpCount(mDef->mLayerCount + 1);
        c[i].mInputB = 1;
        al[i].mInputA = 2;
        al[i].mKind = 0x16;
        al[i].mInputB = 2;
        c[i].mInputA = 2;
        c[i].mKind = 2;
    }
}

// Heat haze: the screen texture through two scrolling distortion matrices
void GameShader::fn_80102070()
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes larger; 223 of 285 instructions differ
    // (ours has 7 fewer), starting before the call to getDistortionTexture.
    void* t = getDistortionTexture();
    if (!t) {
        mSetUp = 0;
        return;
    }
    RenderMaterial& s = mTev;
    MaterialDef* d = mDef;
    int n = d->mLayerCount;
    if (n > 1) {
        n = 1;
    }
    updateTranslucency(n);
    mTranslucent = 1;
    mFadeBelowOne = 0;
    s.mFlagBits.mLit = 0;
    s.setOpColor(0, Vec4(mDef->mColors.mSecond, 0.0f));
    s.setOpColor(1, Vec4(mDef->mColors.unk18.mX, mDef->mColors.unk18.mY, mDef->mColors.unk18.mZ,
                               mFade * mAlpha * mDef->mAlpha));
    s.mStageCount = 2;
    s.setStage(0, t, 10, 0xC0000);
    s.mStages[0].mFrame = 1.0f;
    s.setStage(1, t, 9, 0xC0000);
    s.mStages[1].mFrame = 1.0f;
    const MaterialLayer& l = mDef->mLayers[0];
    float h = l.mOffset.mV;
    float k = 6.2831855f / l.mScale;
    float cs = cosf(l.mRotation * 0.017453292f);
    float hh = h * 0.5f;
    float sn = sinf(mDef->mLayers[0].mRotation * 0.017453292f);
    float e = mDef->mLayers[0].mOffset.mU;
    float base = mDef->mColors.mFirst.mX;
    float* sz = getScreenSizeFloats();
    float sx = sz[0];
    float sy = sz[1] * 0.001953125f;
    float (*m)[4] = mTexMatrices[0].mValues;
    float (*m1)[4] = mTexMatrices[1].mValues;
    m1[0][0] = sx * 0.001953125f * 0.75f;
    m[0][0] = 0.625f;
    m[0][1] = -0.46875f;
    m[2][0] = 0.8f;
    m[2][1] = -1.0f;
    m[0][2] = -0.6f;
    m[0][3] = 1.0f;
    m[1][0] = hh;
    m[1][1] = h;
    m[1][2] = k;
    m[1][3] = 1.0f;
    m[2][2] = 0.003921569f;
    m[2][3] = 1.0f;
    m[3][0] = cs;
    m[3][1] = sn;
    m[3][2] = e;
    m[3][3] = 0.0f;
    m1[0][1] = sy * -0.35f;
    m1[0][2] = base;
    m1[1][0] = hh;
    m1[0][3] = 1.0f;
    m1[1][1] = h;
    m1[1][2] = k;
    m1[2][0] = 0.5f;
    m1[2][1] = sy * 0.35f;
    m1[2][2] = 0.003921569f;
    m1[3][0] = cs;
    m1[3][1] = sn;
    m1[3][2] = e;
    m1[3][3] = 0.0f;
    m1[1][3] = 1.0f;
    m1[2][3] = 1.0f;
    s.mStages[0].mMatrix = &mTexMatrices[0];
    s.mStages[1].mMatrix = &mTexMatrices[1];
    s.setOpCount(3);
    s.mAlphaRef = 1.0f;
    int i = 0;
    s.mColorOps[i].mOutput = 1;
    s.mColorOps[i].mInputA = 3;
    s.mColorOps[i].mKind = 1;
    s.mColorOps[i].mInputB = 1;
    s.mAlphaOps[i].mInputA = 4;
    (s.mAlphaOps[i]).mKind = 0x16;
    (*(s.mAlphaOps + i)).mInputB = 4;
    s.mAlphaCompare = 0;
    i++;
    s.mColorOps[i].mInputA = 3;
    (*(s.mColorOps + i)).mKind = 1;
    s.mColorOps[i].mInputB = 4;
    s.mAlphaOps[i].mInputA = 1;
    s.mAlphaOps[i].mKind = 1;
    s.mAlphaOps[i].mInputB = 4;
    i++;
    s.mColorOps[i].mInputA = 2;
    s.mColorOps[i].mKind = 0xD;
    s.mColorOps[i].mInputB = 1;
    s.mAlphaOps[i].mInputA = 4;
    s.mAlphaOps[i].mKind = 0x16;
    (*(s.mAlphaOps + i)).mInputB = 4;
    s.mBlendMode = 0;
    s.mFlagBits.mDepthUpdate = 0;
}

void GameShader::fn_801024E4()
{
    // NON-MATCHING: 53 of 186 instructions differ (ours has 9 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mBlendMode = blendModeFor(500);
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    if (!mDef->fn_801049C8_inline()) {
        i = 0;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputB = 1;
    } else {
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mColorOps[i].mInputA = 3;
    }
    i = 0;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 4;
    float r = mDef->mLayers[1].mRotation;
    if (mDef->mType == 0x19 && r > -0.01 && 0.01f > r) {
        mTev.mStageCount = 1;
        mTev.setOpCount(1);
    } else {
        mTev.mStageCount = 2;
        mTev.setOpCount(2);
        if (mDef->mType == 0x19) {
            mDef->mLayers[1].mRotation = 0.0f;
        }
        i = 1;
        setupLayerStage(i, 1);
        mDef->mLayers[1].mRotation = r;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 3;
        mTev.mColorOps[i].mInputB = 2;
        mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
    }
}

void GameShader::fn_801027CC()
{
    // NON-MATCHING: 114 of 300 instructions differ (ours has 5 fewer), starting before the call to
    // RenderMaterial::setOpCount.
    MaterialDef* d = mDef;
    if (d->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    if (d->mLayerCount > 2) {
        updateTranslucency(0);
        mTev.mStageCount = 3;
        mTev.setOpCount(4);
        mTev.mBlendMode = blendModeFor(500);
        float a = mFade * mAlpha * mDef->mAlpha;
        mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
        int i = 0;
        setupLayerStage(i, 0);
        (*(mTev.mColorOps + i)).mInputA = 3;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputB = mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 0x17;
        mTev.mAlphaOps[i].mInputB = 3;
        i++;
        setupLayerStage(i, 1);
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 10;
        mTev.mColorOps[i].mInputB = 2;
        mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 1;
        mTev.mAlphaOps[i].mInputB = 2;
        i++;
        setupLayerStage(i, 2);
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 2;
        mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
        if (!mDef->fn_801049C8_inline()) {
            mTev.setOpCount(3);
            return;
        }
        i++;
        mTev.mColorOps[i].mInputA = 2;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mAlphaOps[i].mInputA = 2;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 2;
    mTev.setOpCount(2);
    mTev.mBlendMode = blendModeFor(500);
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    if (!mDef->fn_801049C8_inline()) {
        mTev.mFlagBits.mLit = 0;
        (*(mTev.mColorOps + i)).mInputB = 1;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 0x16;
    } else {
        mTev.mFlagBits.mLit = 1;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mColorOps[i].mInputA = 3;
    }
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 2;
    mTev.mColorOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
}

void GameShader::fn_80102C7C()
{
    // NON-MATCHING: 44 of 150 instructions differ, starting before the call to
    // RenderMaterial::setOpCount.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 2;
    mTev.setOpCount(3);
    mTev.mBlendMode = blendModeFor(500);
    float a = (mFade * mAlpha) * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputA = mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 3;
    i++;
    setupLayerStage(i, 1);
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 10;
    mTev.mColorOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 1;
    mTev.mAlphaOps[i].mInputB = 2;
    if (!mDef->fn_801049C8_inline()) {
        mTev.setOpCount(2);
        mTev.mFlagBits.mLit = 0;
    } else {
        mTev.mFlagBits.mLit = 1;
        i = 2;
        mTev.mColorOps[i].mInputA = 2;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mAlphaOps[i].mInputA = 2;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
    }
}

void GameShader::fn_80102ED4()
{
    // NON-MATCHING: 40 of 129 instructions differ (ours has 1 more), starting before the call to
    // RenderMaterial::setOpCount.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 2;
    mTev.setOpCount(3);
    mTev.mBlendMode = 0;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    int i = 0;
    setupLayerStage(i, 0);
    mTev.mAlphaOps[i].mInputB = 3;
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    i++;
    setupLayerStage(i, 1);
    mTev.mAlphaOps[i].mInputB = 2;
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 10;
    mTev.mColorOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    if (!mDef->fn_801049C8_inline()) {
        mTev.setOpCount(2);
    } else {
        i++;
        mTev.mAlphaOps[i].mInputB = 2;
        mTev.mColorOps[i].mInputA = 2;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mAlphaOps[i].mInputA = 2;
        mTev.mAlphaOps[i].mKind = 0x16;
    }
}

void GameShader::fn_801030D4()
{
    // NON-MATCHING: 49 of 156 instructions differ (ours has 4 more), starting before the call to
    // RenderMaterial::setOpCount.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(2);
    mTev.mStageCount = 2;
    mTev.setOpCount(3);
    mTev.mBlendMode = blendModeFor(500);
    float a = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    (*(mTev.mColorOps + i)).mInputA = 3;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    mTev.mColorOps[i].mKind = 10;
    mTev.mColorOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mKind = 3;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mInputB = 2;
    mTev.mColorOps[i].mInputA = 3;
    if (!mDef->fn_801049C8_inline()) {
        i = 2;
        mTev.mColorOps[i].mKind = 0x16;
        mTev.mColorOps[i].mInputA = 2;
    } else {
        i++;
        mTev.mColorOps[i].mInputA = 2;
        mTev.mColorOps[i].mKind = 2;
    }
    i = 2;
    mTev.mColorOps[i].mInputB = 1;
    mTev.mAlphaOps[i].mInputA = 2;
    mTev.mAlphaOps[i].mKind = 1;
    mTev.mAlphaOps[i].mInputB = 4;
}

void GameShader::fn_80103334()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 49 of 182 instructions differ
    // (ours has 1 more), starting before the call to RenderMaterial::setOpCount.
    MaterialDef* d = mDef;
    if (d->mLayerCount < 4) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 4;
    mTev.setOpCount(5);
    mTev.mBlendMode = blendModeFor(d->mBlendMode);
    float a = (mFade * mAlpha) * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    setupLayerStage(i, 0);
    (*(mTev.mColorOps + i)).mInputA = 3;
    mTev.mColorOps[i].mKind = 0x16;
    (*(mTev.mColorOps + i)).mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    mTev.mColorOps[i].mInputA = 2;
    mTev.mColorOps[i].mKind = 0xF;
    mTev.mColorOps[i].mInputB = 3;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
    i++;
    setupLayerStage(i, 3);
    mTev.mColorOps[i].mInputA = 2;
    mTev.mColorOps[i].mKind = 0x16;
    mTev.mColorOps[i].mInputB = 4;
    mTev.mAlphaOps[i].mInputA = 3;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
    i++;
    setupLayerStage(i, 2);
    mTev.mColorOps[i].mInputA = 3;
    mTev.mColorOps[i].mKind = 0xD;
    mTev.mColorOps[i].mInputB = 2;
    mTev.mAlphaOps[i].mInputA = 4;
    mTev.mAlphaOps[i].mKind = 0x16;
    mTev.mAlphaOps[i].mInputB = 2;
    if (!mDef->fn_801049C8_inline()) {
        mTev.setOpCount(4);
    } else {
        i = 4;
        mTev.mColorOps[i].mInputA = 2;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 1;
        mTev.mAlphaOps[i].mInputA = 2;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
    }
}

// The fallback: a plain color, no textures
void GameShader::fn_80103608(const Vec4& c)
{
    // NON-MATCHING: 42 of 71 instructions differ (ours has 3 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    setUp();
    mTev.setOpCount(1);
    mTev.mStageCount = 0;
    mTev.setMaterialColor(c);
    RenderMaterial& r = mTev;
    r.mBlendMode = 0;
    r.mAlphaCompare = 0;
    r.mAlphaRef = 0.0f;
    mTev.mColorOps[0].mInputA = 4;
    mTev.mColorOps[0].mKind = 0x16;
    mTev.mColorOps[0].mInputB = 1;
    mTev.mFirstColor = g_blackF;
    mTev.mSecondColor = g_blackF;
    mTev.mThirdColor = g_blackF;
    mTranslucent = 1;
    mTev.mFlagBits.mDepthUpdate = 0;
    mTev.mFlagBits.mDepthEqual = 0;
    mTev.mFlagBits.mDepthGreaterEqual = 0;
    mTev.mFlagBits.mDepthLessEqual = 0;
    mTev.mFlagBits.mDepthAlways = 0;
    mTev.mFlagBits.mDepthAlways = 1;
    unk110 = 1;
}

// 0x80103724
// The TEV setup for its description, once until something changes
void GameShader::setUp()
{
    if (mSetUp) {
        return;
    }
    if (!mDef) {
        return;
    }
    mSetUp = 1;
    updateColors();
    int mode = mDef->unk44;
    float amount = mDef->unk48 * mAlpha;
    if (mode == 500) {
        mTev.setAlphaCompare(5, amount);
    } else {
        mTev.setAlphaCompare(mode, amount);
    }
    RenderMaterial& tev = mTev;
    tev.mFlagBits.mLit = 1;
    if (mDef->mFlags & 0x20) {
        tev.mFlagBits.b19 = 0;
        tev.mFlagBits.mCullBack = 0;
        tev.mFlagBits.mCullFront = 0;
        tev.mFlagBits.mCullNone = 0;
        tev.mFlagBits.mCullNone = 1;
    } else if (mDef->mFlags & 0x80) {
        tev.mFlagBits.b19 = 0;
        tev.mFlagBits.mCullBack = 0;
        tev.mFlagBits.mCullFront = 0;
        tev.mFlagBits.mCullNone = 0;
        tev.mFlagBits.mCullFront = 1;
    } else {
        tev.mFlagBits.b19 = 0;
        tev.mFlagBits.mCullBack = 0;
        tev.mFlagBits.mCullFront = 0;
        tev.mFlagBits.mCullNone = 0;
        tev.mFlagBits.mCullFront = 1;
    }
    tev.mFlagBits.mDepthEqual = 0;
    tev.mFlagBits.mDepthGreaterEqual = 0;
    tev.mFlagBits.mDepthLessEqual = 0;
    tev.mFlagBits.mDepthAlways = 0;
    tev.mFlagBits.mDepthLessEqual = 1;
    switch (mDef->mType) {
    case 1:
        fn_80101124(1);
        break;
    case 8:
        fn_80101684();
        break;
    case 9:
        fn_80103334();
        break;
    case 0:
    case 4:
        fn_80101124(0);
        break;
    case 6:
        fn_801013BC();
        break;
    case 3:
        fn_80102C7C();
        break;
    case 24:
        fn_80102ED4();
        break;
    case 10:
    case 11:
        fn_80100964();
        break;
    case 18:
        setupType18();
        break;
    case 12:
        setupType12();
        break;
    case 13:
        fn_801030D4();
        break;
    case 14:
        fn_80101B40();
        break;
    case 15:
        fn_80101D94();
        break;
    case 16:
        setupType16();
        break;
    case 17:
        fn_801027CC();
        break;
    case 23:
    case 25:
        fn_801024E4();
        break;
    case 19:
        fn_80102070();
        break;
    case 20:
        fn_80101914();
        break;
    case 21:
        fn_80100F44();
        break;
    case 22:
        fn_80100F44();
        break;
    }
    mStageCount = tev.mStageCount;
    mOpCount = tev.getOpCount();
    unk110 = 0;
}

void GameShader::fn_80103A90()
{
    for (Shadow* s = g_drawnShadows; s;) {
        Shadow* n = s->mNextDrawn;
        s->mDrawReceivers = 0;
        s->mNextDrawn = 0;
        s = n;
    }
    g_freeShadowEntries = 0x800;
    int i = 0;
    s_shadowTev.mStages[i].mFrame = 0.0f;
    s_shadowTev.mFlagBits.mDepthEqual = 0;
    s_shadowTev.mFlagBits.mDepthGreaterEqual = 0;
    s_shadowTev.mFlagBits.mDepthLessEqual = 0;
    s_shadowTev.mFlagBits.mDepthAlways = 0;
    s_shadowTev.mFlagBits.mDepthEqual = 1;
    s_shadowTev.mFlagBits.b8 = 1;
    s_shadowTev.mFlagBits.mLit = 0;
    g_drawnShadows = 0;
    s_shadowTev.setOpCount(1);
    s_shadowTev.mStageCount = 1;
    s_shadowTev.mAlphaCompare = 0;
    s_shadowTev.mAlphaRef = 0.0f;
}

void GameShader::fn_80103B38()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 62 of 113 instructions differ
    // (ours has 7 more), starting before the call to Shadow::fn_8013A318.
    for (Shadow* s = g_drawnShadows; s; s = s->mNextDrawn) {
        Vec4 c(1.0f, 1.0f, 1.0f, s->mOpacity + s->mOpacity);
        s_shadowTev.mBlendMode = s->fn_8013A318();
        int i = 0;
        if (s_shadowTev.mBlendMode == 1) {
            s_shadowTev.mColorOps[i].mKind = 3;
            float g = (1.0f - s->mOpacity) * 0.5f;
            c = Vec4(g, g, g, 1.0f);
        } else {
            s_shadowTev.mColorOps[i].mKind = 0x16;
        }
        s_shadowTev.mColorOps[i].mInputA = 3;
        s_shadowTev.mColorOps[i].mInputB = 4;
        s_shadowTev.mAlphaOps[i].mInputA = 3;
        s_shadowTev.mAlphaOps[i].mKind = 1;
        s_shadowTev.mAlphaOps[i].mInputB = 4;
        s_shadowTev.setMaterialColor(c);
        s->computeTextureMatrix(s->mTextureMatrix);
        void* tex;
        if (s->mOn && !s->mFixedTexture) {
            tex = s->mTexture;
        } else {
            tex = s->mFixedTexture;
        }
        (*(s_shadowTev.mStages + i)).mMatrix = &s->mTextureMatrix;
        s_shadowTev.setStage(0, tex, 7, 0x10C0000);
        for (ShadowMeshEntry* e = s->mDrawReceivers; e; e = e->mNext) {
            MeshBatch* m = e->mMesh;
            setModelMatrix(*m->mMatrices, 0);
            s_shadowTev.fn_801614FC(m->mVertexFormat == 1);
            fn_80166508(m);
        }
    }
}

// The pass that draws it with its shadows, after one without them (type 21)
void GameShader::fn_80103CE0(MeshBatch* m, int a)
{
    // NON-MATCHING: the original has `lwz r0, 0xc(r31)` where ours has `lwz r0, 0x164(r30)`; ours
    // has an extra `mr r4, r7`.
    g_fallbackPass = 1;
    mSetUp = 0;
    setUp();
    if (!mSetUp) {
        return;
    }
    RenderMaterial& s = mTev;
    if (a != 0) {
        s.mFlagBits.b8 = 1;
    } else {
        s.mFlagBits.b8 = 0;
    }
    s.mFlagBits.mUnlit = 1;
    s.mFlagBits.b19 = 0;
    s.mFlagBits.mCullBack = 0;
    s.mFlagBits.mCullFront = 0;
    s.mFlagBits.mCullNone = 0;
    s.mFlagBits.mCullBack = 1;
    s.fn_801614FC(m->mVertexFormat == 1);
    fn_80166508(m);
    g_fallbackPass = 0;
    mSetUp = 0;
    setUp();
    s.mFlagBits.b19 = 0;
    s.mFlagBits.mCullBack = 0;
    s.mFlagBits.mCullFront = 0;
    s.mFlagBits.mCullNone = 0;
    s.mFlagBits.mCullFront = 1;
    if (a != 0) {
        s.mFlagBits.b8 = 1;
    } else {
        s.mFlagBits.b8 = 0;
    }
    s.mFlagBits.mUnlit = 0;
    fn_8010432C();
    s.fn_801614FC(m->mVertexFormat == 1);
    fn_80166508(m);
    fn_80104FA8(m);
}

void GameShader::fn_80103ECC(MeshBatch* m, int a)
{
    // NON-MATCHING: the original has `lwz r0, 0xc(r31)` where ours has `lwz r0, 0x164(r30)`; ours
    // has an extra `mr r4, r7`.
    bool b = false;
    if (mDef->mType == 0x15) {
        b = unk110 == 0;
    }
    if (b) {
        fn_80103CE0(m, a);
        return;
    }
    setUp();
    if (!mSetUp) {
        return;
    }
    RenderMaterial& s = mTev;
    if (a != 0) {
        s.mFlagBits.b8 = 1;
    } else {
        s.mFlagBits.b8 = 0;
    }
    s.mFlagBits.mUnlit = 0;
    fn_8010432C();
    s.fn_801614FC(m->mVertexFormat == 1);
    fn_80166508(m);
    fn_80104FA8(m);
}

void GameShader::fn_8010406C(MeshBatch* m, int a)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 17 of 83 instructions differ
    // (ours has 1 fewer), starting before the call to GameShader::fn_80103CE0.
    bool b = false;
    if (mDef->mType == 0x15) {
        b = unk110 == 0;
    }
    if (b) {
        fn_80103CE0(m, a);
    } else if (mSetUp) {
        mTev.fn_801646C8();
        fn_80166508(m);
        fn_80104FA8(m);
    }
}

// 0x801041B8
// Set up again when the description changes or moves
void GameShader::setDef(MaterialDef* def, Renderable* renderable)
{
    if (renderable) {
        mShadows = renderable->mShadows;
        int count = renderable->getLightCount();
        Light** lights = renderable->getLights();
        RenderMaterial& tev = mTev;
        for (int i = 0; i < count; i++) {
            tev.mLights[i] = lights[i];
        }
        tev.mLightCount = count;
    } else {
        InPlaceVector<Shadow*, 10>& shadows = mShadows;
        shadows.erase(shadows.mData, shadows.mEnd);
    }
    if (def->mMoves) {
        mSetUp = 0;
    }
    if (!mSetUp || !mDef || mDef != def) {
        if (mDef != def) {
            mDef = def;
            checkMoving();
        }
        mSetUp = 0;
    }
}

void GameShader::fn_8010432C()
{
    // NON-MATCHING: 84 of 162 instructions differ, starting before the call to
    // RenderMaterial::setOpCount.
    mShadowPassMask = 0;
    Shadow** p = mShadows.mData;
    if (p == mShadows.mEnd || !g_renderShadows.getValue() || mTranslucent) {
        return;
    }
    unsigned int ops = mOpCount;
    int tex = mStageCount;
    mTev.setOpCount(ops);
    mTev.mStageCount = tex;
    for (int i = tex; i < ops; i++) {
        mTev.setStage(i, 0, 1, 0);
        mTev.mStages[i].mFrame = 0.0f;
        mTev.mStages[i].mMatrix = 0;
    }
    for (; p != mShadows.mEnd; p++) {
        Shadow* s = *p;
        ELEM_ASSERT(2323, !s->renderQuad());
        if (s->mRenderFrame != g_renderFrame) {
            continue;
        }
        if (g_forceFallback.getValue() || tex > 6 || s->mOpacity < 1.0f) {
            mShadowPassMask |= 1 << (p - mShadows.mData);
            continue;
        }
        mTev.mStages[tex].mFrame = 0.0f;
        s->computeTextureMatrix(s->mTextureMatrix);
        mTev.mStages[tex].mMatrix = &s->mTextureMatrix;
        void* t;
        if (s->mOn && !s->mFixedTexture) {
            t = s->mTexture;
        } else {
            t = s->mFixedTexture;
        }
        mTev.setStage(tex, t, 7, 0x10C0000);
        int c = s->fn_8013A354();
        mTev.mColorOps[ops].mInputA = 3;
        mTev.mColorOps[ops].mKind = c;
        mTev.mColorOps[ops].mInputB = 2;
        mTev.mAlphaOps[ops].mInputA = 4;
        mTev.mAlphaOps[ops].mKind = 0x17;
        mTev.mAlphaOps[ops].mInputB = 2;
        ops++;
        tex++;
        mTev.setOpCount(ops);
        mTev.mStageCount = tex;
    }
}

// 0x801050BC
void GameShader::checkMoving()
{
    if (mDef->mMoves == 0) {
        for (int i = 0; i < mDef->mLayerCount; i++) {
            if (mDef->mLayers[i].mScroll != TexCoordPair(0.0f, 0.0f)) {
                mDef->mMoves = 1;
                return;
            }
            if (mDef->mLayers[i].mFrameSpeed != 0.0f) {
                mDef->mMoves = 1;
                return;
            }
        }
    }
}

// 0x8010517C
void* GameShader::findSurface(void* fileSet, const char* name)
{
    return findResource(fileSet, FOURCC('s', 'u', 'r', 'f'), name);
}


#include "elem/unk_bittables.h"

// Unreferenced: a quad as two triangles' indices, at the end of the file's .data (after the
// tables, which come from the header above)
unsigned short lbl_802B0828[6] = {0, 1, 2, 2, 3, 0};
#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
