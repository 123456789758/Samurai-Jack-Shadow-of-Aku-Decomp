#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/sector.cpp"
// The file name is made up (the original's isn't known).
// The level's sectors and their shared shaders (elem/mud/sector.h).
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/mud/sector.h"
#include "elem/settings.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/cell.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

extern "C" void PSMTX44Identity(float matrix[4][4]);
void setModelMatrix(const Mat& matrix, int unused);  // loads the model matrix
void removeRenderable(LevelCell* zone, Renderable* renderable);  // removes it

class GameShader {  // a shader
public:
    GameShader();
    ~GameShader() {}
    void drawBatch(const MeshBatch* batch, int pass);  // sets it up and draws
    void drawBatchAgain(const MeshBatch* batch, int pass);  // draws, already set up

    /* 0x000 */ char unk0[0x100];
    /* 0x100 */ int* mDef;
    /* 0x104 */ char unk104[0x8];
    /* 0x10C */ int mSetUp;
    /* 0x110 */ char unk110[0x8];
    /* 0x118 */ InPlaceVector<void*, 10> mShadows;
    /* 0x144 */ char unk144[0x470 - 0x144];
};

void setDef(GameShader* shader, unsigned long mesh, Renderable* renderable);
void setAlpha(GameShader* shader, float value);
void setFade(GameShader* shader, float value);
int isTranslucent(GameShader* shader);
void setupPlainColor(GameShader* shader, const Vec4& color);

extern unsigned long g_renderFrame;  // the frame
extern int g_sameMaterial;  // the item being drawn has the previous one's material (Renderer.cpp)
SettingHandle g_reuseShaders("renderer/reuse shaders", 1, 0, 2, 0);
inline ShaderCache::ShaderCache() {}

ShaderCache g_shaderCache;

inline ShaderKey::ShaderKey()
{
    memset(this, 0, sizeof(*this));
}

inline ShaderKey::ShaderKey(const ShaderKey& other)
{
    memset(this, 0, sizeof(*this));
    memcpy(this, &other, sizeof(*this));
    mShadows = other.mShadows;
}

// A self-relative pointer
static inline const void* relPointer(const int* ptr)
{
    return (const char*)ptr + *ptr;
}

// 1 is none
static inline const void* relPointerOrNull(const int* ptr)
{
    return *ptr == 1 ? 0 : relPointer(ptr);
}

// The first element of a self-relative array
static inline const char* elements(const SectorArray& array)
{
    return (const char*)&array.mOffset + array.mOffset;
}

// 0x801362A4
bool ShaderKey::equals(const ShaderKey& other) const
{
    if (mMaterial != other.mMaterial) {
        return false;
    }
    if (mLightCount != other.mLightCount) {
        return false;
    }
    for (int i = 0; i < mLightCount; i++) {
        if (mLights[i] != other.mLights[i]) {
            return false;
        }
    }
    bool same;
    if (mShadows.size() != other.mShadows.size()) {
        same = false;
    } else {
        same = std::equal((Shadow* const*)mShadows.mData, (Shadow* const*)mShadows.mEnd, (Shadow* const*)other.mShadows.mData);
    }
    if (!same) {
        return false;
    }
    if (unk4C != other.unk4C) {
        return false;
    }
    if (unk48 != other.unk48) {
        return false;
    }
    return unk50 == other.unk50;
}

// 0x801363AC
// Among those for the key's mesh
ShaderKey* ShaderCache::findShader(const ShaderKey& key)
{
    mLast = mKeys.find(key.mMaterial);
    if (mLast != mKeys.end()) {
        while (mLast != mKeys.end() && (*mLast).first == key.mMaterial) {
            if ((*mLast).second->equals(key)) {
                return (*mLast).second;
            }
            ++mLast;
        }
    }
    return 0;
}

// 0x801364D4
ShaderKey* ShaderCache::addShader(const ShaderKey& key)
{
    ShaderKey* added = new ShaderKey(key);
    added->mShader = new GameShader;
    added->mDrawFrame = 0;
    added->mSetupFrame = 0;
    added->mRefCount = 1;
    mKeys.insert(Map_801362A4::value_type(key.mMaterial, added));
    return added;
}

// 0x801365F8
ShaderKey::~ShaderKey()
{
    if (mShader) {
        delete mShader;
        mShader = 0;
    }
}

// Lets go of a shader: the last reference deletes it
static inline void releaseShader(ShaderKey* key)
{
    if (!key) {
        return;
    }
    ShaderCache& cache = g_shaderCache;
    if (--key->mRefCount != 0) {
        return;
    }
    cache.mLast = cache.mKeys.find(key->mMaterial);
    if (cache.mLast != cache.mKeys.end()) {
        while (cache.mLast != cache.mKeys.end() && (*cache.mLast).first == key->mMaterial) {
            if ((*cache.mLast).second->equals(*key)) {
                delete key;
                cache.mKeys.erase(cache.mLast);
                break;
            }
            ++cache.mLast;
        }
    }
}

// The renderer (elem/mud/Renderer.h; including that header changes this file's object, so only
// the field used here)
class Renderer {
public:
    /* 0x00 */ char unk0[0x60];
    /* 0x60 */ CellPortalGraph* mCellGraph;
};

// 0x801366E4
void Sector::setUp(const void* data, Renderer* renderer, int zones)
{
    // NON-MATCHING: 10 of 132 instructions differ, starting before the call to
    // CellPortalGraph::getCell.
    const SectorDef* def = (const SectorDef*)data;
    mIsReflection = 0;
    mDistanceFade = 1.0f;
    PSMTX44Identity(mMatrix.mValues);
    mFadeLevel = mAlphaLevel = 1.0f;
    mLocalBounds = def->mBounds;
    mBoundsValid = 0;
    mRenderFlags = 2;
    mSectorFlags = def->mFlags;
    unkF8 = 0.0f;
    mLightCount = 0;
    mShaderKey = 0;
    if (zones) {
        for (int i = 0; i < def->mZoneIds.mCount; i++) {
            const unsigned short* idx = (const unsigned short*)elements(def->mZoneIds);
            LevelCell* cell = renderer->mCellGraph->getCell(idx[i]);
            cell->addRenderable(this);
            mZones.pushBackAtSize(cell);
        }
    }
    int count = def->mDetailLevels.mCount;
    if (count > 4) {
        count = 4;
    }
    for (int i = 0; i < count; i++) {
        const DetailLevelDef& record = ((const DetailLevelDef*)elements(def->mDetailLevels))[i];
        const DetailLevelData* rec = (const DetailLevelData*)((const char*)&record + record.mData);
        DetailLevel level;
        level.mData = rec;
        level.mMaterial = relPointerOrNull(&rec->mMaterial);
        level.mMaxDistance = ((const DetailLevelDef*)elements(def->mDetailLevels))[i].mMaxDistance;
        mLevels.pushBackAtSize(level);
    }
}

// 0x801368F4
Sector::~Sector()
{
    setZones(0, 0);
    releaseShader(mShaderKey);
}

// 0x80136B88
void Sector::setZones(LevelCell** zones, int count)
{
    // NON-MATCHING: the original calls LevelCell::removeRenderable where ours inlines it;
    // ours calls removeRenderable where the original inlines it; the original's stack frame is 0x8 bytes
    // larger; 47 of 94 instructions differ (ours has 5 fewer), starting before the call to
    // LevelCell::removeRenderable.
    if (count > 7) {
        count = 7;
    }
    if ((int)mZones.size() == count) {
        int i = 0;
        if (count == 0) {
            return;
        }
        for (;;) {
            if (mZones.mData[i] != zones[i]) {
                break;
            }
            i++;
            if (i == count) {
                return;
            }
        }
    }
    while (mZones.mData != mZones.mEnd) {
        removeRenderable(mZones.mEnd[-1], this);
        if (mZones.mData != mZones.mEnd) {
            mZones.erase(mZones.mEnd - 1, mZones.mEnd);
        }
    }
    for (int i = 0; i < count; i++) {
        LevelCell* zone = *zones++;
        if (zone) {
            zone->addRenderable(this);
            mZones.pushBack(zone);
        }
    }
}

// 0x80136D00
void Sector::selectDetail(const DrawItem* item)
{
    // NON-MATCHING: the original calls GameShader::setDef, GameShader::setAlpha,
    // GameShader::setFade where ours inlines it; ours calls setDef, setAlpha,
    // setFade where the original inlines it; the original's stack frame is 0x8 bytes smaller;
    // 88 of 324 instructions differ, starting before the call to memset.
    mRenderFlags &= ~0x200D;
    if (mAlphaLevel * mFadeLevel <= 0.0f) {
        mDrawnLevel = 0;
        return;
    }
    int i = 0;
    mDrawnLevel = 0;
    int count = mLevels.size();
    // A goto loop: the original's loop isn't one to the loop optimizer (n - 1 is recomputed
    // inside it, i * 12 isn't strength-reduced); every for/while form gets both
    goto test;
next:
    i++;
test:
    if (!(item->mDepth <= mLevels.begin()[i].mMaxDistance) && i < count - 1) {
        goto next;
    }
    if (i == count - 1 && item->mDepth > mLevels.begin()[i].mMaxDistance + 15.0f) {
        return;
    }
    DetailLevel* level = &mLevels.begin()[i];
    mDrawnLevel = level->mData;
    if (mDrawnLevel && mDrawnLevel->mVertexCount == 0) {
        mDrawnLevel = 0;
        return;
    }
    ShaderKey key;
    key.mShadows = mShadows;
    key.mLightCount = getLightCount();
    for (int light = 0; light < key.mLightCount; light++) {
        key.mLights[light] = getLights()[light];
    }
    key.unk48 = mDistanceFade;
    key.unk4C = mAlphaLevel;
    key.unk50 = mFadeLevel;
    key.mMaterial = (unsigned long)level->mMaterial;
    if (!mShaderKey || !mShaderKey->equals(key)) {
        ShaderKey* found = g_shaderCache.findShader(key);
        if (mShaderKey != found) {
            releaseShader(mShaderKey);
            if (found) {
                found->mRefCount++;
            }
        }
        if (!found) {
            found = g_shaderCache.addShader(key);
        }
        mShaderKey = found;
    }
    if (mShaderKey->mSetupFrame != g_renderFrame) {
        mShaderKey->mSetupFrame = g_renderFrame;
        setDef(mShaderKey->mShader, key.mMaterial, this);
        setAlpha(mShaderKey->mShader, mAlphaLevel);
        setFade(mShaderKey->mShader, mFadeLevel * mDistanceFade);
    }
    if (mFadeLevel < 1.0f || isTranslucent(mShaderKey->mShader)) {
        mRenderFlags |= 0x2006;
    } else {
        mRenderFlags |= 0xB;
    }
    const DetailLevelData* drawn = mDrawnLevel;
    __typeof__(mBatch)& ref = mBatch;
    ref.mFlags = 2;
    ref.mIndexCount = drawn->mIndices.mCount;
    ref.mVertexCount = drawn->mVertexCount;
    ref.mPrimitive = 5;
    ref.mVertexFormat = drawn->mVertexFormat;
    ref.mIndices = (const char*)&drawn->mIndices.mOffset + drawn->mIndices.mOffset;
    ref.mVertices = relPointerOrNull(&drawn->mVertices);
    ref.mLevelData = mDrawnLevel->mBatchData;
    bool changed = false;
    int* shaderDef = mShaderKey->mShader->mDef;
    if (shaderDef && *shaderDef) {
        changed = true;
    }
    if (!changed) {
        mRenderFlags &= ~2;
    }
}

// 0x80137210
// Draws the current detail level (0x800: the shadow pass); with the shaders reused, a shader
// already set up this frame for the previous item's material only draws
void Sector::drawItem(int what, const void* arg)
{
    if (mDrawnLevel) {
        setModelMatrix(mMatrix, 0);
        mBatch.mMatrices = &mMatrix;
        mBatch.mLevelData = mDrawnLevel->mBatchData;
        if (what == 0x800) {
            setupPlainColor(mShaderKey->mShader, Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            const DetailLevelData* level = mDrawnLevel;
            MeshBatch batch;
            batch.mFlags = 2;
            const SectorArray& indices = level->mIndices;
            batch.mIndexCount = indices.mCount;
            batch.mVertexCount = level->mVertexCount;
            batch.mVertexFormat = level->mVertexFormat;
            batch.mPrimitive = 5;
            batch.mIndices = elements(indices);
            batch.mVertices = relPointerOrNull(&level->mVertices);
            batch.mLevelData = mDrawnLevel->mBatchData;
            mShaderKey->mShader->drawBatch(&batch, 0);
            mShaderKey->mShader->mSetUp = 0;
        } else {
            if (!g_reuseShaders.getValue() || mShaderKey->mDrawFrame != g_renderFrame || !g_sameMaterial) {
                mShaderKey->mShader->drawBatch(&mBatch, 1);
                mShaderKey->mDrawFrame = g_renderFrame;
            } else {
                mShaderKey->mShader->drawBatchAgain(&mBatch, 1);
            }
        }
    }
}

// 0x80138284
void Sector::remapPointers(const std::map<const void*, void*>& remap)
{
    int count = mLevels.size();
    for (int i = 0; i < count; i++) {
        mLevels[i].mMaterial = (void*)remapPointer(remap, relPointerOrNull(&mLevels[i].mData->mMaterial));
    }
}

// 0x8013830C
// Not drawn until it has a detail level
Sector::Sector()
{
    mAlphaLevel = mFadeLevel = unkF8 = 0.0f;
    mSectorFlags = 0;
    mBoundsValid = 0;
    mIsReflection = 0;
    unk170 = 0.0f;
    mShaderKey = 0;
    mDrawnLevel = 0;
    memset(&mBatch, 0, sizeof(mBatch));
}

// 0x801383A0
void Sector::drawWith(int what, void* arg)
{
    if (what != 0x800) {
        setModelMatrix(mMatrix, 0);
        int stage = 0;
        if (mRenderFlags & 0x1000000) {
            stage = 1;
        }
        ((GameShader*)arg)->drawBatch(&mBatch, stage);
    }
}

// 0x80138400
// Its zones when it has more than one
int Sector::getZones(LevelCell**& zones)
{
    if (mZones.size() >= 2) {
        zones = mZones.mData;
        return mZones.size();
    }
    return 1;
}

// 0x80138434
void Sector::setAlphaLevel(float value)
{
    if (mAlphaLevel != value) {
        mAlphaLevel = value;
        mRenderFlags |= 2;
    }
}

// 0x80138454
void Sector::setFadeLevel(float scale)
{
    if (mFadeLevel != scale) {
        mFadeLevel = scale;
        mRenderFlags |= 2;
    }
}

#include "elem/unk_static48.h"
