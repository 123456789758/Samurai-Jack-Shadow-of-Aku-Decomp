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
    void fn_80103ECC(const MeshBatch* batch, int pass);  // sets it up and draws
    void fn_8010406C(const MeshBatch* batch, int pass);  // draws, already set up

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
void fn_80103608(GameShader* shader, const Vec4& color);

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

// 0x801362A4
bool ShaderKey::equals(const ShaderKey& other) const
{
    if (mMesh != other.mMesh) {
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
    mLast = mKeys.find(key.mMesh);
    if (mLast != mKeys.end()) {
        while (mLast != mKeys.end() && (*mLast).first == key.mMesh) {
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
    mKeys.insert(Map_801362A4::value_type(key.mMesh, added));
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
    cache.mLast = cache.mKeys.find(key->mMesh);
    if (cache.mLast != cache.mKeys.end()) {
        while (cache.mLast != cache.mKeys.end() && (*cache.mLast).first == key->mMesh) {
            if ((*cache.mLast).second->equals(*key)) {
                delete key;
                cache.mKeys.erase(cache.mLast);
                break;
            }
            ++cache.mLast;
        }
    }
}

// A sector's data: its kind, bounds, zones and detail levels (self-relative arrays)
struct Struct_801366E4_Arr {
    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
    const void* fn_801366E4_inline() const { return (const char*)&mOffset + mOffset; }
};
struct Struct_801366E4_Rec {  // a detail level: its data (self-relative) and distance
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};
struct Struct_801366E4 {
    /* 0x00 */ int unk0;
    /* 0x04 */ AABox unk4;
    /* 0x1C */ Struct_801366E4_Arr mZoneIds;
    /* 0x24 */ char unk24[0x18];
    /* 0x3C */ Struct_801366E4_Arr mDetailLevels;
};

void Sector::fn_801366E4(const void* data, Renderer* r, int zones)
{
    // NON-MATCHING: 10 of 132 instructions differ, starting before the call to
    // CellPortalGraph::getCell.
    const Struct_801366E4* d = (const Struct_801366E4*)data;
    mIsReflection = 0;
    unk74_r = 1.0f;
    PSMTX44Identity(mMatrix.mValues);
    unkF4 = unkF0 = 1.0f;
    mLocalBounds = d->unk4;
    mBoundsValid = 0;
    mRenderFlags = 2;
    mSectorFlags = d->unk0;
    unkF8 = 0.0f;
    mLightCount = 0;
    mShaderKey = 0;
    if (zones) {
        for (int i = 0; i < d->mZoneIds.mCount; i++) {
            const unsigned short* idx = (const unsigned short*)d->mZoneIds.fn_801366E4_inline();
            LevelCell* z = (*(CellPortalGraph**)((char*)r + 0x60))->getCell(idx[i]);  // the renderer's scene
            z->addRenderable(this);
            mZones.pushBackAtSize(z);
        }
    }
    int n = d->mDetailLevels.mCount;
    if (n > 4) {
        n = 4;
    }
    for (int i = 0; i < n; i++) {
        const Struct_801366E4_Rec& rc = ((const Struct_801366E4_Rec*)d->mDetailLevels.fn_801366E4_inline())[i];
        const int* rec = (const int*)((const char*)&rc + rc.unk0);
        DetailLevel l;
        l.mData = rec;
        l.mMesh = relPointerOrNull(rec + 1);
        l.mMaxDistance = ((const Struct_801366E4_Rec*)d->mDetailLevels.fn_801366E4_inline())[i].unk4;
        mLevels.pushBackAtSize(l);
    }
}

// 0x801368F4
Sector::~Sector()
{
    fn_80136B88(0, 0);
    releaseShader(mShaderKey);
}

void Sector::fn_80136B88(LevelCell** zones, int n)
{
    // NON-MATCHING: the original calls LevelCell::removeRenderable where ours inlines it;
    // ours calls removeRenderable where the original inlines it; the original's stack frame is 0x8 bytes
    // larger; 47 of 94 instructions differ (ours has 5 fewer), starting before the call to
    // LevelCell::removeRenderable.
    if (n > 7) {
        n = 7;
    }
    if ((int)mZones.size() == n) {
        int i = 0;
        if (n == 0) {
            return;
        }
        for (;;) {
            if (mZones.mData[i] != zones[i]) {
                break;
            }
            i++;
            if (i == n) {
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
    for (int i = 0; i < n; i++) {
        LevelCell* z = *zones++;
        if (z) {
            z->addRenderable(this);
            mZones.pushBack(z);
        }
    }
}

void Sector::selectDetail(const float* view)
{
    // NON-MATCHING: the original calls GameShader::setDef, GameShader::setAlpha,
    // GameShader::setFade where ours inlines it; ours calls setDef, setAlpha,
    // setFade where the original inlines it; the original's stack frame is 0x8 bytes smaller;
    // 88 of 324 instructions differ, starting before the call to memset.
    mRenderFlags &= ~0x200D;
    if (unkF0 * unkF4 <= 0.0f) {
        mDrawnLevel = 0;
        return;
    }
    int i = 0;
    mDrawnLevel = 0;
    int n = mLevels.size();
    // A goto loop: the original's loop isn't one to the loop optimizer (n - 1 is recomputed
    // inside it, i * 12 isn't strength-reduced); every for/while form gets both
    goto test;
next:
    i++;
test:
    if (!(view[2] <= mLevels.begin()[i].mMaxDistance) && i < n - 1) {
        goto next;
    }
    if (i == n - 1 && view[2] > mLevels.begin()[i].mMaxDistance + 15.0f) {
        return;
    }
    DetailLevel* l = &mLevels.begin()[i];
    mDrawnLevel = (const char*)l->mData;
    if (mDrawnLevel && ((const int*)mDrawnLevel)[4] == 0) {
        mDrawnLevel = 0;
        return;
    }
    ShaderKey k;
    k.mShadows = mShadows;
    k.mLightCount = getLightCount();
    for (int j = 0; j < k.mLightCount; j++) {
        k.mLights[j] = getLights()[j];
    }
    k.unk48 = unk74_r;
    k.unk4C = unkF0;
    k.unk50 = unkF4;
    k.mMesh = (unsigned long)l->mMesh;
    if (!mShaderKey || !mShaderKey->equals(k)) {
        ShaderKey* f = g_shaderCache.findShader(k);
        if (mShaderKey != f) {
            releaseShader(mShaderKey);
            if (f) {
                f->mRefCount++;
            }
        }
        if (!f) {
            f = g_shaderCache.addShader(k);
        }
        mShaderKey = f;
    }
    if (mShaderKey->mSetupFrame != g_renderFrame) {
        mShaderKey->mSetupFrame = g_renderFrame;
        setDef(mShaderKey->mShader, k.mMesh, this);
        setAlpha(mShaderKey->mShader, unkF0);
        setFade(mShaderKey->mShader, unkF4 * unk74_r);
    }
    if (unkF4 < 1.0f || isTranslucent(mShaderKey->mShader)) {
        mRenderFlags |= 0x2006;
    } else {
        mRenderFlags |= 0xB;
    }
    const int* r = (const int*)mDrawnLevel;
    __typeof__(mBatch)& ref = mBatch;
    ref.mFlags = 2;
    ref.mIndexCount = r[2];
    ref.mVertexCount = r[4];
    ref.mPrimitive = 5;
    ref.mVertexFormat = r[5];
    ref.mIndices = (const char*)&r[3] + r[3];
    ref.mVertices = relPointerOrNull(r + 6);
    ref.mLevelData = (const float*)(mDrawnLevel + 0x24);
    bool b = false;
    int* p = mShaderKey->mShader->mDef;
    if (p && *p) {
        b = true;
    }
    if (!b) {
        mRenderFlags &= ~2;
    }
}

// A self-relative array: its number, then where it is
struct Struct_801338EC_Arr {
    const char* fn_801338EC_inline() const { return (const char*)&unk4 + unk4; }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

// 0x80137210
// Draws the current detail level (0x800: the shadow pass); with the shaders reused, a shader
// already set up this frame for the previous item's material only draws
void Sector::fn_801338EC(int what, const void* arg)
{
    if (mDrawnLevel) {
        setModelMatrix(mMatrix, 0);
        mBatch.mMatrices = &mMatrix;
        mBatch.mLevelData = (const float*)(mDrawnLevel + 0x24);
        if (what == 0x800) {
            fn_80103608(mShaderKey->mShader, Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            const int* level = (const int*)mDrawnLevel;
            MeshBatch batch;
            batch.mFlags = 2;
            const Struct_801338EC_Arr& indices = *(const Struct_801338EC_Arr*)(level + 2);
            batch.mIndexCount = indices.unk0;
            batch.mVertexCount = level[4];
            batch.mVertexFormat = level[5];
            batch.mPrimitive = 5;
            batch.mIndices = indices.fn_801338EC_inline();
            batch.mVertices = relPointerOrNull(level + 6);
            batch.mLevelData = (const float*)(mDrawnLevel + 0x24);
            mShaderKey->mShader->fn_80103ECC(&batch, 0);
            mShaderKey->mShader->mSetUp = 0;
        } else {
            if (!g_reuseShaders.getValue() || mShaderKey->mDrawFrame != g_renderFrame || !g_sameMaterial) {
                mShaderKey->mShader->fn_80103ECC(&mBatch, 1);
                mShaderKey->mDrawFrame = g_renderFrame;
            } else {
                mShaderKey->mShader->fn_8010406C(&mBatch, 1);
            }
        }
    }
}

// 0x80138284
void Sector::remapPointers(const std::map<const void*, void*>& remap)
{
    int count = mLevels.size();
    for (int i = 0; i < count; i++) {
        mLevels[i].mMesh = (void*)remapPointer(remap, relPointerOrNull((const int*)mLevels[i].mData + 1));
    }
}

// 0x8013830C
// Not drawn until it has a detail level
Sector::Sector()
{
    unkF0 = unkF4 = unkF8 = 0.0f;
    mSectorFlags = 0;
    mBoundsValid = 0;
    mIsReflection = 0;
    unk170 = 0.0f;
    mShaderKey = 0;
    mDrawnLevel = 0;
    memset(&mBatch, 0, sizeof(mBatch));
}

void Sector::fn_80133924(int what, void* arg)
{
    if (what != 0x800) {
        setModelMatrix(mMatrix, 0);
        int s = 0;
        if (mRenderFlags & 0x1000000) {
            s = 1;
        }
        ((GameShader*)arg)->fn_80103ECC(&mBatch, s);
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
void Sector::fn_80133860(float value)
{
    if (unkF0 != value) {
        unkF0 = value;
        mRenderFlags |= 2;
    }
}

// 0x80138454
void Sector::fn_80133864(float scale)
{
    if (unkF4 != scale) {
        unkF4 = scale;
        mRenderFlags |= 2;
    }
}

#include "elem/unk_static48.h"
