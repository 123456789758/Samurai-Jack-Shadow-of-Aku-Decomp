#ifndef ELEM_MUD_SECTOR_H
#define ELEM_MUD_SECTOR_H
#pragma interface
// The file name is made up (the original's isn't known).
// A sector of the level (elem/mud/sector.cpp): a mesh with detail levels, drawn with a
// shader that sectors with the same shadows, lights and settings share. The settings' names are
// real, the rest made up. Its inline members are emitted by that file.
#include <map>
#include "elem/mud/renderable.h"
#include "elem/rancid/meshbatch.h"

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
    /* 0x54 */ unsigned long mMaterial;  // the detail level's material (MaterialDef), the cache's key
    /* 0x58 */ unsigned long mSetupFrame;
    /* 0x5C */ unsigned long mDrawFrame;  // the frame it was last set up for drawing in
    /* 0x60 */ int mRefCount;  // the sectors using it
    /* 0x64 */ GameShader* mShader;
};

// A self-relative array in a sector's data: a count and the offset of the first element from the
// offset itself (no inline members: sector.cpp implements this header, so they would be emitted)
struct SectorArray {
    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// A detail level's data (what it draws)
struct DetailLevelData {
    /* 0x00 */ int unk0;
    /* 0x04 */ int mMaterial;  // self-relative or 1: a MaterialDef (elem/mud/material.h)
    /* 0x08 */ SectorArray mIndices;
    /* 0x10 */ int mVertexCount;  // 0: nothing to draw
    /* 0x14 */ int mVertexFormat;
    /* 0x18 */ int mVertices;  // self-relative or 1
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ float mBatchData[1];  // MeshBatch::mLevelData
};

// A detail level in a sector's data
struct DetailLevelDef {
    /* 0x00 */ int mData;  // self-relative: its DetailLevelData
    /* 0x04 */ float mMaxDistance;  // the distance it is used up to
};

// A sector in a resource (0x44 bytes): a level's, or a part of a platform (elem/mud/platformnode.cpp)
struct SectorDef {
    /* 0x00 */ int mFlags;  // Sector::mSectorFlags
    /* 0x04 */ AABox mBounds;
    /* 0x1C */ SectorArray mZoneIds;  // unsigned shorts: the cells it is in
    /* 0x24 */ char unk24[0x18];
    /* 0x3C */ SectorArray mDetailLevels;  // DetailLevelDef
};

// A detail level of a sector
struct DetailLevel {
    /* 0x00 */ const DetailLevelData* mData;
    /* 0x04 */ const void* mMaterial;  // its MaterialDef, as loaded
    /* 0x08 */ float mMaxDistance;  // the distance it is used up to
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
    virtual float getMaxDistance() { return mLevels[mLevels.size() - 1].mMaxDistance; }  // the farthest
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
    void setAttribute25(float value) { unkF8 = value; }  // the platform node's attribute 25
    // 0x80138174
    virtual int receivesShadows() { return mSectorFlags & 1; }
    // 0x80138180
    virtual int getRenderType() { return 0; }
    // 0x80138188
    virtual int getMaterial()  // the material it sorts by
    {
        if (mDrawnLevel) {
            return (int)mShaderKey;
        }
        return -2;
    }
    // 0x801381A4
    virtual const AABox* getRenderBounds()  // in the world
    {
        if (!mBoundsValid) {
            mLocalBounds.transformBy(mMatrix, mCachedBounds);
            mBoundsValid = 1;
        }
        return &mCachedBounds;
    }
    // 0x801381F4
    virtual float getDepthBias() { return unkF8; }
    virtual int getZones(LevelCell**& zones);
    virtual void setAlphaLevel(float value);
    virtual void setFadeLevel(float scale);
    virtual void selectDetail(const DrawItem* item);
    virtual void drawItem(int what, const void* arg);
    virtual void drawWith(int what, void* arg);

    void setUp(const void* data, Renderer* renderer, int zones);  // sets it up
    void setZones(LevelCell** zones, int count);  // sets its zones
    void remapPointers(const std::map<const void*, void*>& remap);

    // (0x00 Renderable)
    /* 0x098 */ Mat mMatrix;
    /* 0x0D8 */ AABox mLocalBounds;
    /* 0x0F0 */ float mAlphaLevel;
    /* 0x0F4 */ float mFadeLevel;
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
    /* 0x174 */ const DetailLevelData* mDrawnLevel;  // the detail level being drawn (its data)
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
