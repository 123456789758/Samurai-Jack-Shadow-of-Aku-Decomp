#ifndef ELEM_MUD_RENDERABLE_H
#define ELEM_MUD_RENDERABLE_H
#pragma interface
// The file name is made up (the original's isn't known).
// Something the renderer draws (elem/mud/renderable.cpp): it knows the shadows that fall on
// it and the lights that reach it. Its inline members are emitted by that file, in this order.
#include <vector>
#include "elem/bent/quat.h"
#include "elem/bent/box.h"
#include "elem/mud/inplacevector.h"
#include "elem/light.h"

class Renderable;
struct DrawItem;  // elem/mud/renderlists.h


// A shadow (elem/mud/shadow.h): renderables keep the shadows that fall on them
class Shadow;

// A cell of the cell graph, with its shadows and lights
#include "elem/mud/cell.h"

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
    // Whether it crosses the view's edge (the cell graph sets it each frame)
    int needsClipping()
    {
        if (mRenderFlags & 0x1000000) {
            return 1;
        }
        return 0;
    }
    // 0x80133760
    void setNeedsClipping(int on)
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
    // How far it has faded in or out by distance (1: fully there)
    void setDistanceFade(float value)
    {
        if (mDistanceFade != value) {
            mDistanceFade = value;
            mRenderFlags |= 2;
        }
    }
    // 0x801337C8
    float getDistanceFade() { return mDistanceFade; }
    // 0x801337D0
    void storeBounds() { mCachedBounds = *getRenderBounds(); }
    // 0x80133844
    const AABox* getCachedBounds() { return &mCachedBounds; }
    // 0x8013384C
    virtual float getMaxDistance() { return 3.4028235e38f; }
    // 0x80133858
    virtual int getZones(LevelCell**& zones) { return 0; }  // and how many
    // 0x80133860
    virtual void setAlphaLevel(float value) {}  // the sectors' material alpha
    // 0x80133864
    virtual void setFadeLevel(float scale) {}  // the sectors' fade (the characters' opacity)
    // 0x80133868
    virtual int castsNoShadowOn(Renderable* receiver) { return 0; }
    // 0x80133870
    unsigned long getRenderFlags() { return mRenderFlags; }
    // 0x80133878
    // Whether it moved since the last call (its cell entry then gets its new bounds)
    unsigned long takeMoved()
    {
        unsigned long flags = mRenderFlags;
        mRenderFlags = flags & ~0x10000;
        return flags & 0x10000;
    }
    // 0x80133890
    void markMoved() { mRenderFlags |= 0x10000; }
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
    virtual int getRenderType() { return 1; }  // 0 world geometry, 1 a character, 2 particles
    // 0x801338D4
    virtual float getDepthBias() { return 0.0f; }  // added to its distance for sorting
    // 0x801338E0
    virtual int getMaterial() { return -1; }  // what the draw lists sort by
    // 0x801338E8
    virtual void selectDetail(const DrawItem* item) {}  // picks the detail level (by its depth)
    // 0x801338EC
    // Draws it in one of the renderer's passes (its flags have the pass's bit); arg: its draw list item
    virtual void drawItem(int what, const void* arg) { drawBasic(what, arg); }
    // 0x80133920
    virtual void drawBasic(int what, const void* arg) {}
    // 0x80133924
    virtual void drawWith(int what, void* arg) {}  // what 0x800: into a shadow's texture
    virtual const AABox* getRenderBounds() = 0;  // its bounds
    virtual void findLights(LevelCell** zones);
    // 0x80133928
    virtual int isReflection() { return 0; }
    // 0x80133930
    virtual int receivesShadows() { return 0; }

    void addLight(Light* light);
    void findShadows(LevelCell** zones);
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
    /* 0x74 */ float mDistanceFade;
    /* 0x78 */ unsigned long mRenderFlags;  // 1 opaque, 2 changed, 4 transparent, 0x10000 moved, 0x1000000 needs clipping
    /* 0x7C */ AABox mCachedBounds;
    /* 0x94 vtable */
};

#endif
