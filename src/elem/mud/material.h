#ifndef ELEM_MUD_MATERIAL_H
#define ELEM_MUD_MATERIAL_H
// The file name is made up (the original's isn't known).
// Material descriptions ('gshd' resources), drawn by elem/mud/gameshader.cpp. The shader node
// (elem/mud/shadernode.cpp) and a jackmain effect (jackmain/critter.cpp) copy them: the
// copies of a layer's texture pointer keep pointing at the same texture, and the user-written
// copy constructors of the members make the implicit copies block moves (the first copies of
// the implicit ones are in jackmain/critter.cpp). The names are made up.
#include "elem/bent/vecmath.h"

// A self-relative pointer (1 for none); a copy points at the same place. The accessors come first:
// the copies inline them only if they are compiled before them.
struct RelativePtr {
    const char* get() const { return (const char*)this + mOffset; }
    const char* getOrNull() const { return mOffset == 1 ? 0 : get(); }
    RelativePtr() {}
    RelativePtr(const char* target) { mOffset = !target ? 1 : target - (const char*)this; }
    RelativePtr(const RelativePtr& other)
    {
        const char* target = other.getOrNull();
        mOffset = !target ? 1 : target - (const char*)this;
    }
    RelativePtr& operator=(const RelativePtr& other)
    {
        const char* target = other.getOrNull();
        mOffset = !target ? 1 : target - (const char*)this;
        return *this;
    }

    /* 0x00 */ int mOffset;
};

// A pair of texture coordinates (also the immediate drawing's, elem/immediate.cpp). The copy
// constructor makes it BLKmode: its temporaries get their stack slots when expanded, before an
// inlined callee's frame (immediate.cpp's addLine2D, addTriangle2D).
struct TexCoordPair {
    TexCoordPair() {}
    TexCoordPair(float u, float v) : mU(u), mV(v) {}
    TexCoordPair(const TexCoordPair& other) : mU(other.mU), mV(other.mV) {}
    bool operator!=(const TexCoordPair& other) const { return mU != other.mU || mV != other.mV; }

    /* 0x00 */ float mU;
    /* 0x04 */ float mV;
};

// A texture layer of a material
struct MaterialLayer {
    // 0x8006A5E0: the implicit assignment
    // 0x8006BD50: the implicit copy constructor
    MaterialLayer() {}
    void resetTransform()  // no movement, offset, scale or rotation
    {
        mOffset = TexCoordPair(0.0f, 0.0f);
        mScroll = mOffset;
        mFrame = 0.0f;
        mFrameSpeed = 0.0f;
        mScale = 1.0f;
        mRotation = 0.0f;
        mFlags = 0;
        mMatrixMode = 0;
    }

    /* 0x00 */ int mByName;  // mTexture points at its name, not at the texture
    /* 0x04 */ RelativePtr mTexture;
    /* 0x08 */ float mFrameSpeed;  // per second, or 0 for a fixed mFrame
    /* 0x0C */ float mFrame;  // the image of an animated texture
    /* 0x10 */ int mCoordMode;  // MaterialStage::mCoordMode
    /* 0x14 */ unsigned long mFlags;  // 0x20000000: translucent
    /* 0x18 */ float mScale;
    /* 0x1C */ float mRotation;  // in degrees
    /* 0x20 */ TexCoordPair mOffset;
    /* 0x28 */ TexCoordPair mScroll;  // the scrolling speed
    /* 0x30 */ float unk30;
    /* 0x34 */ int mMatrixMode;  // 2: mMatrix is the texture matrix
    /* 0x38 */ float mMatrix[4][4];
};

// A material's colors
struct MaterialColors {
    /* 0x00 */ Vec mSecond;
    /* 0x0C */ Vec mFirst;
    /* 0x18 */ Vec unk18;
    /* 0x24 */ Vec mThird;
    /* 0x30 */ float unk30;
};

// A material description
struct MaterialDef {
    // 0x8006A6D0: the implicit copy constructor
    int hasFlag10() const;  // mFlags & 0x10 (what it means is unknown: it changes the TEV color stages)

    /* 0x00 */ int mMoves;  // it needs its texture matrices every frame
    /* 0x04 */ int mType;
    /* 0x08 */ MaterialColors mColors;
    /* 0x3C */ unsigned long mFlags;
    /* 0x40 */ float mAlpha;
    /* 0x44 */ int unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ int mOpaqueMode;  // when it is opaque: 0 unless translucent, 1 always, else never
    /* 0x50 */ int mBlendMode;  // 500: by the alpha
    /* 0x54 */ int mLayerCount;
    /* 0x58 */ MaterialLayer mLayers[4];  // only mLayerCount of them are stored
};

#endif
