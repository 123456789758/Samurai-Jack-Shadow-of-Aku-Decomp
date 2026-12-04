#ifndef ELEM_MUD_SHADOW_H
#define ELEM_MUD_SHADOW_H
#pragma interface
// The file name is made up (the original's isn't known).
// A shadow (elem/mud/shadow.cpp): a caster's shadow, rendered into a texture (or a fixed
// texture) and projected onto the renderables it falls on. renderQuad and the settings' names
// are real, the rest made up.
#include <string.h>
#include <vector>
#include "elem/mud/renderable.h"

class Shadow : public Renderable {
public:
    Shadow();
    virtual ~Shadow();
    virtual void drawBasic(int what, const void* arg);  // draws it as a quad
    virtual const AABox* getRenderBounds();

    void setUpProjection();  // sets up the projection
    Vec4 getPlane() const;  // the plane it falls on
    void computeTextureMatrix(Mat& out);  // the texture matrix
    int renderCaster();  // renders the caster into the texture
    void setFixed(const Mat& matrix, void* texture, float opacity, int blendType, int unused);
    int isCloseEnough(const Vec& eye, float& dist);  // close enough to draw
    void resetFlags();
    int getRenderFrame();
    void setDirty();
    int takeDirty();
    int hasFixedTexture();
    bool usesRenderTexture();
    void setTextureSize(int size);
    void setCaster(Renderable* caster);
    Renderable* getCaster();
    void setOpacity(float opacity);
    void setQuad(float height, int renderQuad);
    float getOpacity();
    void fallOn(Renderable* receiver);
    void clearReceivers();
    void removeReceiver(Renderable* receiver);
    const Mat* getTextureMatrix();
    const AABox* getBounds();
    int isOn();
    int isFixed();
    int getRenderQuad();
    void* getTexture();
    void setup(Renderable* caster, void* texture, float maxDistance, float radius, float depth);  // turns it on
    void allocTexture();
    int prepare(int frame);  // renders it, once a frame
    int getBlendMode();  // by the blend type
    int getCombineMode();  // by the blend type
    int renderQuad() const { return mRenderQuad; }  // real (assert, gameshader.cpp)

    // (0x00 Renderable)
    /* 0x098 */ int mRenderFrame;  // -1: never rendered
    /* 0x09C */ int mOn;
    /* 0x0A0 */ int mFixed;  // placed by a matrix, not cast
    /* 0x0A4 */ int mDirty;
    /* 0x0A8 */ int mRenderQuad;
    /* 0x0AC */ AABox mBounds;
    /* 0x0C4 */ float mQuadHeight;
    /* 0x0C8 */ float mRadius;
    /* 0x0CC */ float mDepth;
    /* 0x0D0 */ float mOpacity;
    /* 0x0D4 */ float mMaxDistance;  // the farthest it is drawn
    /* 0x0D8 */ int mBlendType;
    /* 0x0DC */ void* mTexture;  // what the caster is rendered into
    /* 0x0E0 */ void* mFixedTexture;  // instead of rendering the caster
    /* 0x0E4 */ Mat mProjection;
    /* 0x124 */ Mat mView;
    /* 0x164 */ Mat mTextureMatrix;
    /* 0x1A4 */ Renderable* mCaster;
    /* 0x1A8 */ std::vector<Renderable*> mReceivers;
    /* 0x1B8 */ Shadow* mNextDrawn;  // this frame's list (elem/mud/gameshader.cpp)
    /* 0x1BC */ struct ShadowMeshEntry* mDrawReceivers;  // what it falls on this frame
    /* 0x1C0 */ int mTextureSize;
    /* 0x1C4 */ char unk1C4[4];  // the allocation is 0x1C8 bytes (an 8-aligned member somewhere)
};

extern const int g_shadowTextureSize;  // elem/mud/nodes.cpp

// 0x80139D7C
// Inline in the header: the character constructor inlines it (jackmain/critter.cpp)
inline Shadow::Shadow() : mNextDrawn(0), mDrawReceivers(0)
{
    memset(&mTexture, 0, sizeof(mTexture));
    mRenderFlags = 4;
    mDirty = 1;
    mMaxDistance = 25.0f;
    mRenderFrame = -1;
    mOpacity = 1.0f;
    mFixed = 0;
    mTextureSize = g_shadowTextureSize;
    mRenderQuad = 0;
    mOn = 0;
    mCaster = 0;
}

#endif
