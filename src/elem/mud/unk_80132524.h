#ifndef ELEM_MUD_UNK_80132524_H
#define ELEM_MUD_UNK_80132524_H
#pragma interface
// Something the renderer draws (elem/mud/unk_80132524.cpp): it knows the shadows that fall on
// it and the lights that reach it. Its inline members are emitted by that file, in this order.
#include <vector>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/unk_8015EC1C.h"

class Renderable;


// A shadow (elem/mud/unk_8013864C.h): renderables keep the shadows that fall on them
class Shadow;

// A cell of the cell graph, with its shadows and lights
#include "elem/mud/unk_800F9224.h"

class Renderable {
public:
    Renderable();
    virtual ~Renderable();
    // 0x80133720
    InPlaceVector<Shadow*, 10>* getShadows() { return &mShadows; }
    // 0x80133728
    void setId(int id) { mId = id; }
    // 0x80133730
    int getId() { return mId; }
    // 0x80133738
    int getShadow() { return mShadow; }
    // 0x80133740
    void setShadow(int value) { mShadow = value; }
    // 0x80133748
    int fn_80133748()
    {
        if (mRenderFlags & 0x1000000) {
            return 1;
        }
        return 0;
    }
    // 0x80133760
    void fn_80133760(int on)
    {
        if (on) {
            mRenderFlags |= 0x1000000;
        } else {
            mRenderFlags &= ~0x1000000;
        }
    }
    // 0x80133788
    void markChanged() { mRenderFlags |= 2; }
    // 0x80133798
    void clearChanged() { mRenderFlags &= ~2; }
    // 0x801337A8
    void fn_801337A8(float value)
    {
        if (unk74_r != value) {
            unk74_r = value;
            mRenderFlags |= 2;
        }
    }
    // 0x801337C8
    float fn_801337C8() { return unk74_r; }
    // 0x801337D0
    void storeBounds() { mCachedBounds = *fn_v19(); }
    // 0x80133844
    const AABox* getCachedBounds() { return &mCachedBounds; }
    // 0x8013384C
    virtual float fn_8013384C() { return 3.4028235e38f; }
    // 0x80133858
    virtual int getZones(LevelCell**& zones) { return 0; }  // the zones it is in, and how many
    // 0x80133860
    virtual void fn_80133860(float value) {}  // the platform node's attribute 9
    // 0x80133864
    virtual void fn_80133864(float scale) {}  // the platform node's world scale
    // 0x80133868
    virtual int fn_80133868(Renderable* receiver) { return 0; }  // nonzero: its shadow skips it
    // 0x80133870
    unsigned long fn_80133870() { return mRenderFlags; }
    // 0x80133878
    unsigned long fn_80133878()
    {
        unsigned long flags = mRenderFlags;
        mRenderFlags = flags & ~0x10000;
        return flags & 0x10000;
    }
    // 0x80133890
    void fn_80133890() { mRenderFlags |= 0x10000; }
    // 0x801338A0
    virtual Light** getLights() { return mLights; }
    // 0x801338A8
    virtual int getLightCount() { return mLightCount; }
    // 0x801338B0
    void clearLights() { mLightCount = 0; }
    virtual Quat getRotation() const;  // the things have it too
    // 0x801338BC
    virtual int fn_801338BC() { return 0; }
    // 0x801338C4
    virtual int fn_801338C4() { return 0; }
    // 0x801338CC
    virtual int fn_801338CC() { return 1; }
    // 0x801338D4
    virtual float fn_801338D4() { return 0.0f; }
    // 0x801338E0
    virtual int fn_801338E0() { return -1; }
    // 0x801338E8
    virtual void selectDetail(const float* view) {}  // picks the detail level
    // 0x801338EC
    virtual void fn_801338EC(int what, const void* arg) { fn_80133920(what, arg); }
    // 0x80133920
    virtual void fn_80133920(int what, const void* arg) {}
    // 0x80133924
    virtual void fn_80133924(int what, void* arg) {}
    virtual const AABox* fn_v19() = 0;  // its bounds
    virtual void fn_80132DD8(LevelCell** zones);  // gathers the lights
    // 0x80133928
    virtual int isReflection() { return 0; }
    // 0x80133930
    virtual int receivesShadows() { return 0; }

    void fn_80132764(Light* light);  // adds a light
    void fn_80132914(LevelCell** zones);  // finds the shadows on it
    void leaveShadow(Shadow* shadow);
    void removeLight(Light* light);
    void enterShadow(Shadow* shadow);
    void considerLight(Light* light, const Vec& point, int first, int max, float* strengths);

    /* 0x00 */ int mId;  // -1 initially
    /* 0x04 */ int unk4;
    /* 0x08 */ InPlaceVector<Shadow*, 10> mShadows;
    /* 0x34 */ int unk34;
    /* 0x38 */ int mLightCount;
    /* 0x3C */ Light* mLights[5];  // the strongest four of its cells, then a global one
    /* 0x50 */ InPlaceVector<Light*, 6> mAddedLights;
    /* 0x6C */ int unk6C;
    /* 0x70 */ int mShadow;
    /* 0x74 */ float unk74_r;
    /* 0x78 */ unsigned long mRenderFlags;  // 2: changed, 0x10000, 0x1000000
    /* 0x7C */ AABox mCachedBounds;
    /* 0x94 vtable */
};

#endif
