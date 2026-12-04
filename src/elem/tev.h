#ifndef ELEM_TEV_H
#define ELEM_TEV_H
// The file name is made up (the original's isn't known).
// A material's TEV setup: its texture stages, color and alpha operations and colors, applied when
// it draws (elem/materials.cpp). The names are made up.
#include "elem/bent/vecmath.h"

class Light;

// A texture stage
struct MaterialStage {
    MaterialStage() : mFlags(0xC0000), mTexture(0), mFrame(1.0f), mMatrix(0) {}

    /* 0x00 */ int mCoordMode;  // how its coordinates are generated (texture coordinates, normals, projected, ...)
    /* 0x04 */ int mFlags;  // 0x40000/0x80000: repeat in s/t, 0x1000000: no mipmaps
    /* 0x08 */ void* mTexture;  // a texture resource
    /* 0x0C */ float mFrame;  // the image of an animated texture
    /* 0x10 */ const Mat* mMatrix;  // its texture matrix, or none
};

// A color or alpha operation: a TEV stage combining two inputs
struct MaterialOp {
    /* 0x00 */ int mInputA;
    /* 0x04 */ int mKind;
    /* 0x08 */ int mInputB;
    /* 0x0C */ int mOutput;  // 0 the result, 1 a register
};

// The flags word, written bit by bit (each unknown bit is named by its number, from the least
// significant)
struct MaterialFlags {
    unsigned long b31 : 1;  // b24-b31: cleared together
    unsigned long b30 : 1;
    unsigned long b29 : 1;
    unsigned long b28 : 1;
    unsigned long b27 : 1;
    unsigned long b26 : 1;
    unsigned long b25 : 1;
    unsigned long b24 : 1;
    unsigned long : 4;
    unsigned long b19 : 1;  // 0x80000
    unsigned long mCullBack : 1;  // 0x40000; one of the cull modes
    unsigned long mCullFront : 1;  // 0x20000
    unsigned long mCullNone : 1;  // 0x10000
    unsigned long : 3;
    unsigned long mLit : 1;  // 0x1000: lit by its lights
    unsigned long : 2;
    unsigned long mUnlit : 1;  // 0x200: plain white channels, no lights
    unsigned long b8 : 1;  // 0x100
    unsigned long mDepthEqual : 1;  // 0x80; one of the depth compares
    unsigned long mDepthGreaterEqual : 1;  // 0x40
    unsigned long mDepthLessEqual : 1;  // 0x20
    unsigned long mDepthAlways : 1;  // 0x10
    unsigned long : 3;
    unsigned long mDepthUpdate : 1;  // 0x1
};

class RenderMaterial {
public:
    RenderMaterial();
    int fn_801614FC(int flag);  // applies it
    void fn_801608F4();  // (elem/mud/cellportalgraph.cpp's portals)
    void setMaterialColor(const Vec4& color);
    void setOpColor(int op, const Vec4& color);  // a register color for an operation
    int getOpCount();
    void setOpCount(int count);
    int fn_801646C8();  // returns 1
    void setStage(int stage, void* texture, int coordMode, int flags);
    void setAlphaCompare(int compare, float ref)
    {
        mAlphaCompare = compare;
        mAlphaRef = ref;
    }

    /* 0x000 */ int mBlendMode;  // 0 none, 1-6 and 10 the blend factors (applyBlendMode)
    /* 0x004 */ int mAlphaCompare;  // 0 none, else an index into the compare functions
    /* 0x008 */ float mAlphaRef;  // 0 to 1
    union {
        /* 0x00C */ unsigned long mFlags;
        /* 0x00C */ MaterialFlags mFlagBits;
    };
    // The lighting's colors (GameShader's first, second and third); three members, since an array
    // would get a construction loop
    /* 0x010 */ Vec4 mFirstColor;
    /* 0x020 */ Vec4 mSecondColor;
    /* 0x030 */ Vec4 mThirdColor;
    /* 0x040 */ int mLightCount;
    /* 0x044 */ Light* mLights[8];
    /* 0x064 */ MaterialStage mStages[8];
    /* 0x104 */ int mStageCount;
    /* 0x108 */ int mOpCount;
    /* 0x10C */ MaterialOp mColorOps[8];
    /* 0x18C */ MaterialOp mAlphaOps[8];
    /* 0x20C */ int unk20C[8];
    /* 0x22C */ int unk22C[8];
    /* 0x24C */ Vec4 mOpColors[8];
    /* 0x2CC */ int mOpColorSet[8];
    /* 0x2EC */ Vec4 mMaterialColor;
    /* 0x2FC */ int mMaterialColorSet;
};

#endif
