#ifndef ELEM_MUD_UNK_801362A4_H
#define ELEM_MUD_UNK_801362A4_H
#pragma interface
// A sector of the level (elem/mud/unk_801362A4.cpp): a mesh with detail levels, drawn with a
// shader that sectors with the same shadows, lights and settings share. The settings' names are
// real, the rest made up. Its inline members are emitted by that file.
#include <map>
#include "elem/mud/unk_80132524.h"

class Renderer;
class GameShader;  // a shader

// The key of a shared shader
struct ShaderKey {
    ShaderKey();
    ShaderKey(const ShaderKey& other);
    ~ShaderKey();
    bool equals(const ShaderKey& other) const;

    /* 0x00 */ InPlaceVector<Shadow*, 10> mShadows;
    /* 0x2C */ int unk2C;
    /* 0x30 */ int mLightCount;
    /* 0x34 */ Light* mLights[5];
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ unsigned long mMesh;  // the cache's key
    /* 0x58 */ unsigned long mSetupFrame;
    /* 0x5C */ unsigned long mDrawFrame;  // the frame it was last set up for drawing in
    /* 0x60 */ int mRefCount;  // the sectors using it
    /* 0x64 */ GameShader* mShader;
};

// A detail level of a sector
struct DetailLevel {
    /* 0x00 */ const void* mData;
    /* 0x04 */ const void* mMesh;
    /* 0x08 */ float mMaxDistance;  // the distance it is used up to
};

// What a mesh is drawn with
struct MeshBatch {
    /* 0x00 */ short unk0;  // the primitive
    /* 0x02 */ short unk2;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ const void* unk10;  // indices
    /* 0x14 */ const void* unk14;  // vertices
    /* 0x18 */ const Mat* unk18;
    /* 0x1C */ const void* unk1C;
};

class Sector : public Renderable {
public:
    Sector();
    virtual ~Sector();
    // 0x80138098
    virtual int isReflection() { return mIsReflection; }
    // 0x801380A0
    void markReflection() { mIsReflection = 1; }
    // 0x801380AC
    virtual float fn_8013384C() { return mLevels[mLevels.size() - 1].mMaxDistance; }  // the farthest
    // 0x801380DC
    void setMatrix(const Mat& matrix)
    {
        mRenderFlags |= 0x10000;
        mMatrix = matrix;
        mBoundsValid = 0;
        mRenderFlags |= 2;
    }
    // 0x80138164
    const Mat& getMatrix() { return mMatrix; }
    // 0x8013816C
    void fn_8013816C(float value) { unkF8 = value; }  // the platform node's attribute 25
    // 0x80138174
    virtual int receivesShadows() { return mSectorFlags & 1; }
    // 0x80138180
    virtual int fn_801338CC() { return 0; }
    // 0x80138188
    virtual int fn_801338E0()  // the material it sorts by
    {
        if (mDrawnLevel) {
            return (int)mShaderKey;
        }
        return -2;
    }
    // 0x801381A4
    virtual const AABox* fn_v19()  // in the world
    {
        if (!mBoundsValid) {
            mLocalBounds.fn_8017EBC0(mMatrix, mCachedBounds);
            mBoundsValid = 1;
        }
        return &mCachedBounds;
    }
    // 0x801381F4
    virtual float fn_801338D4() { return unkF8; }
    virtual int getZones(LevelCell**& zones);
    virtual void fn_80133860(float value);
    virtual void fn_80133864(float scale);
    virtual void selectDetail(const float* view);
    virtual void fn_801338EC(int what, const void* arg);
    virtual void fn_80133924(int what, void* arg);

    void fn_801366E4(const void* data, Renderer* renderer, int zones);  // sets it up
    void fn_80136B88(LevelCell** zones, int count);  // sets its zones
    void remapPointers(const std::map<const void*, void*>& remap);

    // (0x00 Renderable)
    /* 0x098 */ Mat mMatrix;
    /* 0x0D8 */ AABox mLocalBounds;
    /* 0x0F0 */ float unkF0;
    /* 0x0F4 */ float unkF4;
    /* 0x0F8 */ float unkF8;
    /* 0x0FC */ unsigned long mSectorFlags;  // 1: in cells (receives shadows)
    /* 0x100 */ int mBoundsValid;  // the world bounds are up to date
    /* 0x104 */ int mIsReflection;
    /* 0x108 */ ShaderKey* mShaderKey;
    /* 0x10C */ int unk10C;
    /* 0x110 */ InPlaceVector<LevelCell*, 8> mZones;
    /* 0x134 */ int unk134;
    /* 0x138 */ InPlaceVector<DetailLevel, 4> mLevels;
    /* 0x16C */ int unk16C;
    /* 0x170 */ float unk170;
    /* 0x174 */ const char* mDrawnLevel;  // the detail level being drawn (its data)
    /* 0x178 */ MeshBatch mBatch;
};

typedef std::multimap<unsigned long, ShaderKey*> Map_801362A4;

// The shared shaders, by mesh
class ShaderCache {
public:
    ShaderCache();
    // 0x801381FC
    ~ShaderCache() {}
    ShaderKey* findShader(const ShaderKey& key);
    ShaderKey* addShader(const ShaderKey& key);  // with one reference

    /* 0x00 */ Map_801362A4 mKeys;
    /* 0x10 */ Map_801362A4::iterator mLast;  // the last one looked at
};

#endif
