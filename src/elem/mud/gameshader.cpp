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
static inline Shadow** findShadow(Shadow** first, Shadow** last,
                                                   Shadow* shadow)
{
    return std::find(first, last, shadow);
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

inline int MaterialDef::hasFlag10() const
{
    if (mFlags & 0x10) {
        return 1;
    }
    return 0;
}

// 0x801049AC
// The animation time of the materials
void GameShader::advanceTime(float timeStep)
{
    g_frameTime = timeStep;
    g_shaderTime += timeStep;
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
    setupStage(stage, &mDef->mLayers[layer]);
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
        setupType0(0);
    } else {
        setupType3();
    }
    PSMTX44Identity(mTexMatrices[0].mValues);
    Vec shift(0.0f, -0.1f, 0.0f);
    Vec scale(1.0f, -0.9f, 1.0f);
    makeTranslation(mTexMatrices[0], shift);
    scaleRows(mTexMatrices[0], scale);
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

// 0x80104FA8
void GameShader::queueShadowPasses(MeshBatch* mesh)
{
    // NON-MATCHING: ours has an extra `mr r12, r7`; the original has an extra `mr r12, r7`.
    if (!g_renderShadows.getValue() || mTranslucent || (mTev.mFlags & 1) == 0 || !mShadowPassMask) {
        return;
    }
    InPlaceVector<Shadow*, 10>& shadows = mShadows;
    for (Shadow** entry = shadows.mData; entry != shadows.mEnd; entry++) {
        if ((int)mShadowPassMask >> (entry - shadows.mData) & 1) {
            queueShadow(*entry, mesh);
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

// 0x80100640
void GameShader::setupStage(int stage, const MaterialLayer* layer)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 81 of 201 instructions differ
    // (ours has 11 fewer), starting before the call to findTexture.
    void* tex;
    if (layer->mByName != 0) {
        tex = findTexture((const char*)&layer->mTexture + layer->mTexture.mOffset, 0);
    } else {
        tex = 0;
        if (layer->mTexture.mOffset != 1) {
            tex = (char*)&layer->mTexture + layer->mTexture.mOffset;
        }
    }
    mTev.setStage(stage, tex, layer->mCoordMode, layer->mFlags);
    MaterialStage& matStage = mTev.mStages[stage];
    float time = g_shaderTime;
    matStage.mMatrix = 0;
    if (layer->mFrameSpeed != 0.0f) {
        matStage.mFrame = layer->mFrameSpeed * time;
    } else {
        matStage.mFrame = layer->mFrame;
    }
    if (layer->mMatrixMode == 2) {
        for (int i = 0; i < 4; i++) {
            for (int col = 0; col < 4; col++) {
                (*(mTexMatrices[stage].mValues + i))[col] = layer->mMatrix[i][col];
            }
        }
        matStage.mMatrix = &mTexMatrices[stage];
        return;
    }
    float offsetU;
    if (layer->mScroll.mU != 0.0f) {
        float scrolled = layer->mScroll.mU * time;
        offsetU = scrolled - (int)floor(scrolled);
    } else {
        offsetU = layer->mOffset.mU;
    }
    float offsetV;
    if (layer->mScroll.mV != 0.0f) {
        float scrolled = layer->mScroll.mV * time;
        offsetV = scrolled - (int)floor(scrolled);
    } else {
        offsetV = layer->mOffset.mV;
    }
    bool moved = false;
    bool any = false;
    if (offsetU != 0.0f || offsetV != 0.0f) {
        moved = true;
    }
    if (moved || layer->mRotation != 0.0f || layer->mScale != 1.0f) {
        any = true;
    }
    if (any) {
        Mat& matrix = mTexMatrices[stage];
        PSMTX44Identity(matrix.mValues);
        makeTranslation(matrix, Vec(offsetU, offsetV, 0.0f));
        preRotate(matrix, Vec(0.0f, 0.0f, 1.0f), layer->mRotation * 0.017453292f);
        scaleRows(matrix, Vec(layer->mScale, layer->mScale, 1.0f));
        if (matricesEqual(matrix, g_identity) != 1) {
            matStage.mMatrix = &matrix;
        }
    }
}

// 0x80100964
void GameShader::setupType10()
{
    // NON-MATCHING: 64 of 179 instructions differ (ours has 9 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    updateTranslucency(0);
    RenderMaterial& tev = mTev;
    tev.mStageCount = 1;
    mTev.setOpCount(1);
    mTev.mBlendMode = 1;
    float alpha = mFade * mAlpha * mDef->mAlpha + 0.1f;
    mTev.setMaterialColor(Vec4(alpha, alpha, alpha, alpha));
    if (mDef->mType == 0xB) {
        const float* debugColor = (*(s_debugColors + hashWord(mDef->mBlendMode) % 6));
        mTev.setMaterialColor(Vec4(debugColor[0], debugColor[1], debugColor[2], 1.0f));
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

// 0x80100F44
void GameShader::setupType21()
{
    // NON-MATCHING: 63 of 120 instructions differ (ours has 6 fewer), starting before the call to
    // GameShader::setupType0.
    RenderMaterial& tev = mTev;
    if (g_fallbackPass || mDef->mLayerCount < 2) {
        setupType0(0);
        return;
    }
    updateTranslucency(0);
    float alpha = mFade * mAlpha * mDef->mAlpha;
    tev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
    tev.setOpCount(2);
    tev.mStageCount = 2;
    int i = 0;
    setupLayerStage(i, 0);
    (*(tev.mColorOps + 0)).mInputA = 3;
    (tev.mColorOps[i]).mKind = 0x16;
    tev.mColorOps[i].mInputB = 1;
    (tev.mAlphaOps[i]).mInputA = 4;
    tev.mAlphaOps[i].mKind = 0x16;
    tev.mAlphaOps[i].mInputB = 4;
    i++;
    setupLayerStage(i, 1);
    tev.mStages[1].mFlags = 0xC0000;
    tev.mStages[1].mCoordMode = 0xB;
    tev.mColorOps[i].mInputA = 3;
    tev.mColorOps[i].mKind = 1;
    tev.mColorOps[i].mInputB = 2;
    tev.mAlphaOps[i].mInputA = 4;
    tev.mAlphaOps[i].mKind = 0x16;
    tev.mAlphaOps[i].mInputB = 2;
}

// 0x80101124
void GameShader::setupType0(int type1)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 77 of 166 instructions differ
    // (ours has 6 fewer), starting before the call to RenderMaterial::setMaterialColor.
    RenderMaterial& tev = mTev;
    MaterialDef* def = mDef;
    int layerCount = def->mLayerCount;
    if (layerCount > 1) {
        layerCount = 1;
    }
    updateTranslucency(layerCount);
    MaterialOp* colorOps = tev.mColorOps;
    float alpha = mFade * mAlpha * mDef->mAlpha;
    tev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
    tev.setOpCount(1);
    tev.mBlendMode = blendModeFor(def->mBlendMode);
    if (def->mLayerCount >= 1) {
        tev.mStageCount = 1;
        setupLayerStage(0, 0);
        if (!mDef->hasFlag10()) {
            colorOps[0].mInputA = 3;
            colorOps[0].mKind = 0x16;
            colorOps[0].mInputB = 1;
        } else {
            colorOps[0].mKind = 2;
            colorOps[0].mInputB = 1;
            colorOps[0].mInputA = 3;
        }
        tev.mAlphaOps[0].mKind = 1;
        tev.mAlphaOps[0].mInputB = 4;
        tev.mAlphaOps[0].mInputA = 3;
    } else {
        tev.mStageCount = 0;
        clearStage(0);
        colorOps[0].mInputA = 1;
        colorOps[0].mKind = 0x16;
        colorOps[0].mInputB = 1;
        tev.mAlphaOps[0].mInputA = 4;
        tev.mAlphaOps[0].mKind = 0x16;
        tev.mAlphaOps[0].mInputB = 4;
    }
}

// 0x801013BC
void GameShader::setupType6()
{
    // NON-MATCHING: 75 of 178 instructions differ (ours has 1 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    if (mDef->mLayerCount < 3) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mBlendMode = blendModeFor(500);
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
    unsigned int layerCount = 3;
    if (mDef->mLayerCount == 4) {
        layerCount = 4;
        i++;
        setupLayerStage(i, 3);
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 2;
        mTev.mColorOps[i].mInputB = 2;
        mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
    }
    int ops = layerCount;
    if (mDef->hasFlag10()) {
        ops = layerCount + 1;
        clearStage(layerCount);
        (mTev.mColorOps[layerCount]).mInputA = 2;
        (*(mTev.mColorOps + layerCount)).mKind = 2;
        mTev.mColorOps[layerCount].mInputB = 1;
        mTev.mAlphaOps[layerCount].mInputA = 2;
        mTev.mAlphaOps[layerCount].mKind = 0x16;
        mTev.mAlphaOps[layerCount].mInputB = 2;
    }
    mTev.mStageCount = layerCount;
    mTev.setOpCount(ops);
}

// 0x80101684
void GameShader::setupType8()
{
    // NON-MATCHING: an if/else is laid out the other way round; 51 of 164 instructions differ (ours
    // has 8 fewer), starting before the call to RenderMaterial::setOpCount.
    MaterialDef* def = mDef;
    if (2 > def->mLayerCount) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 2;
    mTev.setOpCount(2);
    mTev.mBlendMode = blendModeFor(def->mBlendMode);
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
    int i = 0;
    setupLayerStage(i, 0);
    if (mDef->hasFlag10()) {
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

// 0x80101914
void GameShader::setupType20()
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
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
    if (!mDef->hasFlag10()) {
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

// 0x80101B40
void GameShader::setupType14()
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
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
    if (!mDef->hasFlag10()) {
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

// 0x80101D94
void GameShader::setupType15()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 114 of 183 instructions differ
    // (ours has 13 fewer), starting before the call to RenderMaterial::setMaterialColor.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    RenderMaterial& tev = mTev;
    updateTranslucency(0);
    tev.mStageCount = mDef->mLayerCount;
    tev.mBlendMode = blendModeFor(500);
    MaterialOp* colorOps = tev.mColorOps;
    MaterialOp* alphaOps = tev.mAlphaOps;
    float alpha = mAlpha * mFade * mDef->mAlpha;
    tev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
    setupLayerStage(0, 0);
    colorOps[0].mKind = 0x16;
    alphaOps[0].mInputA = 4;
    colorOps[0].mInputB = 4;
    alphaOps[0].mKind = 0x16;
    alphaOps[0].mInputB = 4;
    colorOps[0].mInputA = 3;
    setupLayerStage(1, 1);
    colorOps[1].mInputA = 3;
    colorOps[1].mKind = 10;
    colorOps[1].mInputB = 2;
    alphaOps[1].mInputA = 4;
    alphaOps[1].mKind = 0x16;
    alphaOps[1].mInputB = 2;
    int i;
    for (i = 2; mDef->mLayerCount > i; i++) {
        setupLayerStage(i, i);
        alphaOps[i].mInputB = 2;
        colorOps[i].mInputA = 3;
        colorOps[i].mKind = 10;
        colorOps[i].mInputB = 2;
        alphaOps[i].mInputA = 4;
        alphaOps[i].mKind = 0x16;
    }
    if (!mDef->hasFlag10()) {
        tev.setOpCount(mDef->mLayerCount);
    } else {
        tev.setOpCount(mDef->mLayerCount + 1);
        colorOps[i].mInputB = 1;
        alphaOps[i].mInputA = 2;
        alphaOps[i].mKind = 0x16;
        alphaOps[i].mInputB = 2;
        colorOps[i].mInputA = 2;
        colorOps[i].mKind = 2;
    }
}

// 0x80102070
// Heat haze: the screen texture through two scrolling distortion matrices
void GameShader::setupType19()
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes larger; 223 of 285 instructions differ
    // (ours has 7 fewer), starting before the call to getDistortionTexture.
    void* tex = getDistortionTexture();
    if (!tex) {
        mSetUp = 0;
        return;
    }
    RenderMaterial& tev = mTev;
    MaterialDef* def = mDef;
    int layerCount = def->mLayerCount;
    if (layerCount > 1) {
        layerCount = 1;
    }
    updateTranslucency(layerCount);
    mTranslucent = 1;
    mFadeBelowOne = 0;
    tev.mFlagBits.mLit = 0;
    tev.setOpColor(0, Vec4(mDef->mColors.mSecond, 0.0f));
    tev.setOpColor(1, Vec4(mDef->mColors.unk18.mX, mDef->mColors.unk18.mY, mDef->mColors.unk18.mZ,
                               mFade * mAlpha * mDef->mAlpha));
    tev.mStageCount = 2;
    tev.setStage(0, tex, 10, 0xC0000);
    tev.mStages[0].mFrame = 1.0f;
    tev.setStage(1, tex, 9, 0xC0000);
    tev.mStages[1].mFrame = 1.0f;
    const MaterialLayer& layer = mDef->mLayers[0];
    float height = layer.mOffset.mV;
    float freq = 6.2831855f / layer.mScale;
    float cosRot = cosf(layer.mRotation * 0.017453292f);
    float halfHeight = height * 0.5f;
    float sinRot = sinf(mDef->mLayers[0].mRotation * 0.017453292f);
    float offsetU = mDef->mLayers[0].mOffset.mU;
    float base = mDef->mColors.mFirst.mX;
    float* screenSize = getScreenSizeFloats();
    float screenWidth = screenSize[0];
    float screenScale = screenSize[1] * 0.001953125f;
    float (*matrix0)[4] = mTexMatrices[0].mValues;
    float (*matrix1)[4] = mTexMatrices[1].mValues;
    matrix1[0][0] = screenWidth * 0.001953125f * 0.75f;
    matrix0[0][0] = 0.625f;
    matrix0[0][1] = -0.46875f;
    matrix0[2][0] = 0.8f;
    matrix0[2][1] = -1.0f;
    matrix0[0][2] = -0.6f;
    matrix0[0][3] = 1.0f;
    matrix0[1][0] = halfHeight;
    matrix0[1][1] = height;
    matrix0[1][2] = freq;
    matrix0[1][3] = 1.0f;
    matrix0[2][2] = 0.003921569f;
    matrix0[2][3] = 1.0f;
    matrix0[3][0] = cosRot;
    matrix0[3][1] = sinRot;
    matrix0[3][2] = offsetU;
    matrix0[3][3] = 0.0f;
    matrix1[0][1] = screenScale * -0.35f;
    matrix1[0][2] = base;
    matrix1[1][0] = halfHeight;
    matrix1[0][3] = 1.0f;
    matrix1[1][1] = height;
    matrix1[1][2] = freq;
    matrix1[2][0] = 0.5f;
    matrix1[2][1] = screenScale * 0.35f;
    matrix1[2][2] = 0.003921569f;
    matrix1[3][0] = cosRot;
    matrix1[3][1] = sinRot;
    matrix1[3][2] = offsetU;
    matrix1[3][3] = 0.0f;
    matrix1[1][3] = 1.0f;
    matrix1[2][3] = 1.0f;
    tev.mStages[0].mMatrix = &mTexMatrices[0];
    tev.mStages[1].mMatrix = &mTexMatrices[1];
    tev.setOpCount(3);
    tev.mAlphaRef = 1.0f;
    int i = 0;
    tev.mColorOps[i].mOutput = 1;
    tev.mColorOps[i].mInputA = 3;
    tev.mColorOps[i].mKind = 1;
    tev.mColorOps[i].mInputB = 1;
    tev.mAlphaOps[i].mInputA = 4;
    (tev.mAlphaOps[i]).mKind = 0x16;
    (*(tev.mAlphaOps + i)).mInputB = 4;
    tev.mAlphaCompare = 0;
    i++;
    tev.mColorOps[i].mInputA = 3;
    (*(tev.mColorOps + i)).mKind = 1;
    tev.mColorOps[i].mInputB = 4;
    tev.mAlphaOps[i].mInputA = 1;
    tev.mAlphaOps[i].mKind = 1;
    tev.mAlphaOps[i].mInputB = 4;
    i++;
    tev.mColorOps[i].mInputA = 2;
    tev.mColorOps[i].mKind = 0xD;
    tev.mColorOps[i].mInputB = 1;
    tev.mAlphaOps[i].mInputA = 4;
    tev.mAlphaOps[i].mKind = 0x16;
    (*(tev.mAlphaOps + i)).mInputB = 4;
    tev.mBlendMode = 0;
    tev.mFlagBits.mDepthUpdate = 0;
}

// 0x801024E4
void GameShader::setupType23()
{
    // NON-MATCHING: 53 of 186 instructions differ (ours has 9 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    if (mDef->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mBlendMode = blendModeFor(500);
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
    int i = 0;
    setupLayerStage(i, 0);
    if (!mDef->hasFlag10()) {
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
    float rotation = mDef->mLayers[1].mRotation;
    if (mDef->mType == 0x19 && rotation > -0.01 && 0.01f > rotation) {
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
        mDef->mLayers[1].mRotation = rotation;
        mTev.mColorOps[i].mInputA = 3;
        mTev.mColorOps[i].mKind = 3;
        mTev.mColorOps[i].mInputB = 2;
        mTev.mAlphaOps[i].mInputA = 4;
        mTev.mAlphaOps[i].mKind = 0x16;
        mTev.mAlphaOps[i].mInputB = 2;
    }
}

// 0x801027CC
void GameShader::setupType17()
{
    // NON-MATCHING: 114 of 300 instructions differ (ours has 5 fewer), starting before the call to
    // RenderMaterial::setOpCount.
    MaterialDef* def = mDef;
    if (def->mLayerCount < 2) {
        mSetUp = 0;
        return;
    }
    if (def->mLayerCount > 2) {
        updateTranslucency(0);
        mTev.mStageCount = 3;
        mTev.setOpCount(4);
        mTev.mBlendMode = blendModeFor(500);
        float alpha = mFade * mAlpha * mDef->mAlpha;
        mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
        if (!mDef->hasFlag10()) {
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
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
    int i = 0;
    setupLayerStage(i, 0);
    if (!mDef->hasFlag10()) {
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

// 0x80102C7C
void GameShader::setupType3()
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
    float alpha = (mFade * mAlpha) * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
    if (!mDef->hasFlag10()) {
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

// 0x80102ED4
void GameShader::setupType24()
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
    if (!mDef->hasFlag10()) {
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

// 0x801030D4
void GameShader::setupType13()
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
    float alpha = mFade * mAlpha * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
    if (!mDef->hasFlag10()) {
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

// 0x80103334
void GameShader::setupType9()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 49 of 182 instructions differ
    // (ours has 1 more), starting before the call to RenderMaterial::setOpCount.
    MaterialDef* def = mDef;
    if (def->mLayerCount < 4) {
        mSetUp = 0;
        return;
    }
    updateTranslucency(0);
    mTev.mStageCount = 4;
    mTev.setOpCount(5);
    mTev.mBlendMode = blendModeFor(def->mBlendMode);
    float alpha = (mFade * mAlpha) * mDef->mAlpha;
    mTev.setMaterialColor(Vec4(1.0f, 1.0f, 1.0f, alpha));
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
    if (!mDef->hasFlag10()) {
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

// 0x80103608
// The fallback: a plain color, no textures
void GameShader::setupPlainColor(const Vec4& color)
{
    // NON-MATCHING: 42 of 71 instructions differ (ours has 3 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    setUp();
    mTev.setOpCount(1);
    mTev.mStageCount = 0;
    mTev.setMaterialColor(color);
    RenderMaterial& tev = mTev;
    tev.mBlendMode = 0;
    tev.mAlphaCompare = 0;
    tev.mAlphaRef = 0.0f;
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
    mPlainColor = 1;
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
        setupType0(1);
        break;
    case 8:
        setupType8();
        break;
    case 9:
        setupType9();
        break;
    case 0:
    case 4:
        setupType0(0);
        break;
    case 6:
        setupType6();
        break;
    case 3:
        setupType3();
        break;
    case 24:
        setupType24();
        break;
    case 10:
    case 11:
        setupType10();
        break;
    case 18:
        setupType18();
        break;
    case 12:
        setupType12();
        break;
    case 13:
        setupType13();
        break;
    case 14:
        setupType14();
        break;
    case 15:
        setupType15();
        break;
    case 16:
        setupType16();
        break;
    case 17:
        setupType17();
        break;
    case 23:
    case 25:
        setupType23();
        break;
    case 19:
        setupType19();
        break;
    case 20:
        setupType20();
        break;
    case 21:
        setupType21();
        break;
    case 22:
        setupType21();
        break;
    }
    mStageCount = tev.mStageCount;
    mOpCount = tev.getOpCount();
    mPlainColor = 0;
}

// 0x80103A90
void GameShader::beginFrame()
{
    for (Shadow* shadow = g_drawnShadows; shadow;) {
        Shadow* next = shadow->mNextDrawn;
        shadow->mDrawReceivers = 0;
        shadow->mNextDrawn = 0;
        shadow = next;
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

// 0x80103B38
void GameShader::drawShadows()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 62 of 113 instructions differ
    // (ours has 7 more), starting before the call to Shadow::getBlendMode.
    for (Shadow* shadow = g_drawnShadows; shadow; shadow = shadow->mNextDrawn) {
        Vec4 color(1.0f, 1.0f, 1.0f, shadow->mOpacity + shadow->mOpacity);
        s_shadowTev.mBlendMode = shadow->getBlendMode();
        int i = 0;
        if (s_shadowTev.mBlendMode == 1) {
            s_shadowTev.mColorOps[i].mKind = 3;
            float grey = (1.0f - shadow->mOpacity) * 0.5f;
            color = Vec4(grey, grey, grey, 1.0f);
        } else {
            s_shadowTev.mColorOps[i].mKind = 0x16;
        }
        s_shadowTev.mColorOps[i].mInputA = 3;
        s_shadowTev.mColorOps[i].mInputB = 4;
        s_shadowTev.mAlphaOps[i].mInputA = 3;
        s_shadowTev.mAlphaOps[i].mKind = 1;
        s_shadowTev.mAlphaOps[i].mInputB = 4;
        s_shadowTev.setMaterialColor(color);
        shadow->computeTextureMatrix(shadow->mTextureMatrix);
        void* tex;
        if (shadow->mOn && !shadow->mFixedTexture) {
            tex = shadow->mTexture;
        } else {
            tex = shadow->mFixedTexture;
        }
        (*(s_shadowTev.mStages + i)).mMatrix = &shadow->mTextureMatrix;
        s_shadowTev.setStage(0, tex, 7, 0x10C0000);
        for (ShadowMeshEntry* entry = shadow->mDrawReceivers; entry; entry = entry->mNext) {
            MeshBatch* mesh = entry->mMesh;
            setModelMatrix(*mesh->mMatrices, 0);
            s_shadowTev.apply(mesh->mVertexFormat == 1);
            drawMesh(mesh);
        }
    }
}

// 0x80103CE0
// The pass that draws it with its shadows, after one without them (type 21)
void GameShader::drawType21(MeshBatch* mesh, int clip)
{
    // NON-MATCHING: the original has `lwz r0, 0xc(r31)` where ours has `lwz r0, 0x164(r30)`; ours
    // has an extra `mr r4, r7`.
    g_fallbackPass = 1;
    mSetUp = 0;
    setUp();
    if (!mSetUp) {
        return;
    }
    RenderMaterial& tev = mTev;
    if (clip != 0) {
        tev.mFlagBits.b8 = 1;
    } else {
        tev.mFlagBits.b8 = 0;
    }
    tev.mFlagBits.mUnlit = 1;
    tev.mFlagBits.b19 = 0;
    tev.mFlagBits.mCullBack = 0;
    tev.mFlagBits.mCullFront = 0;
    tev.mFlagBits.mCullNone = 0;
    tev.mFlagBits.mCullBack = 1;
    tev.apply(mesh->mVertexFormat == 1);
    drawMesh(mesh);
    g_fallbackPass = 0;
    mSetUp = 0;
    setUp();
    tev.mFlagBits.b19 = 0;
    tev.mFlagBits.mCullBack = 0;
    tev.mFlagBits.mCullFront = 0;
    tev.mFlagBits.mCullNone = 0;
    tev.mFlagBits.mCullFront = 1;
    if (clip != 0) {
        tev.mFlagBits.b8 = 1;
    } else {
        tev.mFlagBits.b8 = 0;
    }
    tev.mFlagBits.mUnlit = 0;
    addShadowStages();
    tev.apply(mesh->mVertexFormat == 1);
    drawMesh(mesh);
    queueShadowPasses(mesh);
}

// 0x80103ECC
void GameShader::drawBatch(MeshBatch* mesh, int clip)
{
    // NON-MATCHING: the original has `lwz r0, 0xc(r31)` where ours has `lwz r0, 0x164(r30)`; ours
    // has an extra `mr r4, r7`.
    bool twoPass = false;
    if (mDef->mType == 0x15) {
        twoPass = mPlainColor == 0;
    }
    if (twoPass) {
        drawType21(mesh, clip);
        return;
    }
    setUp();
    if (!mSetUp) {
        return;
    }
    RenderMaterial& tev = mTev;
    if (clip != 0) {
        tev.mFlagBits.b8 = 1;
    } else {
        tev.mFlagBits.b8 = 0;
    }
    tev.mFlagBits.mUnlit = 0;
    addShadowStages();
    tev.apply(mesh->mVertexFormat == 1);
    drawMesh(mesh);
    queueShadowPasses(mesh);
}

// 0x8010406C
void GameShader::drawBatchAgain(MeshBatch* mesh, int clip)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 17 of 83 instructions differ
    // (ours has 1 fewer), starting before the call to GameShader::drawType21.
    bool twoPass = false;
    if (mDef->mType == 0x15) {
        twoPass = mPlainColor == 0;
    }
    if (twoPass) {
        drawType21(mesh, clip);
    } else if (mSetUp) {
        mTev.isReady();
        drawMesh(mesh);
        queueShadowPasses(mesh);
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

// 0x8010432C
void GameShader::addShadowStages()
{
    // NON-MATCHING: 84 of 162 instructions differ, starting before the call to
    // RenderMaterial::setOpCount.
    mShadowPassMask = 0;
    Shadow** entry = mShadows.mData;
    if (entry == mShadows.mEnd || !g_renderShadows.getValue() || mTranslucent) {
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
    for (; entry != mShadows.mEnd; entry++) {
        Shadow* s = *entry;  // (the assert's text names it s)
        ELEM_ASSERT(2323, !s->renderQuad());
        if (s->mRenderFrame != g_renderFrame) {
            continue;
        }
        if (g_forceFallback.getValue() || tex > 6 || s->mOpacity < 1.0f) {
            mShadowPassMask |= 1 << (entry - mShadows.mData);
            continue;
        }
        mTev.mStages[tex].mFrame = 0.0f;
        s->computeTextureMatrix(s->mTextureMatrix);
        mTev.mStages[tex].mMatrix = &s->mTextureMatrix;
        void* shadowTex;
        if (s->mOn && !s->mFixedTexture) {
            shadowTex = s->mTexture;
        } else {
            shadowTex = s->mFixedTexture;
        }
        mTev.setStage(tex, shadowTex, 7, 0x10C0000);
        int kind = s->getCombineMode();
        mTev.mColorOps[ops].mInputA = 3;
        mTev.mColorOps[ops].mKind = kind;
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
