#line 2 "c:/ad/jack/src/elem/materials.cpp"
// The file name is made up (the original's isn't known).
// Materials (see elem/tev.h): applying one sets the blend and alpha compare modes, the
// depth and cull modes, its textures (with a cache of GX texture objects per texture resource,
// dropped when the resource's memory moves), the texture coordinate generators and matrices, the
// TEV stages and the channels; only state that changed is sent (the cached GX state is elsewhere,
// elem/rancid). The names are made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include "elem/tev.h"
#include "elem/bent/staged.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" {
struct GXTexObj {
    /* 0x00 */ char unk0[0x20];
};
struct GXTlutObj {
    /* 0x00 */ char unk0[0xC];
};
void GXSetBlendMode(int type, int src, int dst, int op);
void GXSetAlphaCompare(int comp0, unsigned char ref0, int op, int comp1, unsigned char ref1);
void GXSetZCompLoc(unsigned char before);
void GXSetZMode(unsigned char compare, int func, unsigned char update);
void GXSetCullMode(int mode);
void GXInitTlutObj(GXTlutObj* obj, void* lut, int fmt, unsigned short n);
void GXInitTexObj(GXTexObj* obj, void* image, unsigned short w, unsigned short h, int fmt, int wrapS, int wrapT,
                  unsigned char mipmap);
void GXInitTexObjCI(GXTexObj* obj, void* image, unsigned short w, unsigned short h, int fmt, int wrapS, int wrapT,
                    unsigned char mipmap, unsigned long tlut);
void GXInitTexObjLOD(GXTexObj* obj, int minFilt, int magFilt, float minLod, float maxLod, float bias,
                     unsigned char clamp, unsigned char edge, int aniso);
void GXLoadPosMtxImm(const float m[3][4], unsigned long id);
void GXLoadNrmMtxImm(const float m[3][4], unsigned long id);
void GXLoadTexMtxImm(const float m[][4], unsigned long id, int type);
void GXSetCurrentMtx(unsigned long id);
void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
void PSMTX44Transpose(const float a[4][4], float t[4][4]);
unsigned long PSMTXInverse(const float a[3][4], float inv[3][4]);
void PSMTXTranspose(const float a[3][4], float t[3][4]);
struct GXColor {
    unsigned char r, g, b, a;
};
void GXSetNumTexGens(unsigned char n);
void GXSetNumTevStages(unsigned char n);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetTexCoordGen2(int dst, int func, int src, unsigned long mtx, unsigned char normalize, unsigned long pt);
void GXInitTexObjWrapMode(GXTexObj* obj, int s, int t);
void GXInitTexObjMaxLOD(GXTexObj* obj, float lod);
void GXInitTexObjTlut(GXTexObj* obj, unsigned long tlut);
void GXLoadTexObj(GXTexObj* obj, int map);
void GXLoadTlut(GXTlutObj* obj, unsigned long tlut);
void GXTexModeSync();
void GXFlush();
void GXSetChanAmbColor(int chan, GXColor c);
void GXSetChanMatColor(int chan, GXColor c);
void GXSetChanCtrl(int chan, unsigned char enable, int amb, int mat, unsigned long mask, int diff, int attn);
void GXSetTevColorOp(int stage, int op, int bias, int scale, unsigned char clamp, int reg);
void GXSetTevAlphaOp(int stage, int op, int bias, int scale, unsigned char clamp, int reg);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
void GXSetTevColor(int reg, GXColor c);
}

// the cached GX state (elem/rancid)
extern int g_blendType;  // blend mode
extern int g_blendSrc;
extern int g_blendDst;
extern int g_blendOp;
extern int g_alphaComp0;  // alpha compare
extern unsigned char g_alphaRef0;
extern int g_alphaOp;
extern int g_alphaComp1;
extern unsigned char g_alphaRef1;
extern unsigned char g_zCompLoc;  // z compare location
extern unsigned char g_zCompare;  // z mode
extern int g_zFunc;
extern unsigned char g_zUpdate;
extern int g_cullMode;
extern int g_currentMatrix;
extern int g_clipEnabled;
extern float g_modelMatrices[4][4];  // the current model matrix
extern float g_view[4][4];
extern float g_loadedPosMatrices[3][4];  // the loaded position matrix
extern float g_loadedNrmMatrices[3][4];  // the loaded normal matrix
extern Vec g_worldOffset;
extern int g_texturesUsed;  // textures used this frame
extern int g_textureKBUsed;  // their size (KB)

int gxTextureFormat(int format);  // elem/texformat.cpp
int gxColorIndexFormat(int format);
int gxPaletteFormat(int format);
void transformPoint4(const Mat& m, const Vec& p, Vec4& out);
int matricesEqual(const Mat& a, const Mat& b);  // equal

// A texture resource
// A texture's palette
struct TexturePalette {
    /* 0x0 */ int mEntries;  // self-relative
    /* 0x4 */ unsigned short mCount;
    /* 0x6 */ unsigned char mFormat;
    /* 0x7 */ unsigned char unk7;
};

struct TextureData {
    /* 0x00 */ struct TextureObjects* mObjects;  // its GX objects, once made
    /* 0x04 */ char unk4[0x4];
    /* 0x08 */ unsigned char mFormat;
    /* 0x09 */ unsigned char mImageCount;  // the images of an animated texture
    /* 0x0A */ unsigned char unkA;
    /* 0x0B */ unsigned char mMipLevels;
    /* 0x0C */ unsigned short mWidth;
    /* 0x0E */ unsigned short mHeight;
    /* 0x10 */ int mPalette;  // self-relative, 1 for none: its TexturePalette
    /* 0x14 */ int mImages[1];  // self-relative
};

struct TextureImageObject {
    /* 0x00 */ GXTexObj mObject;
    /* 0x20 */ int mLastFrame;  // the frame it was last used
};

struct TexturePaletteObject {
    /* 0x00 */ GXTlutObj mObject;
    /* 0x0C */ int mLastFrame;
};

// A texture resource's GX objects
struct TextureObjects : public CircularNode {
    TextureObjects(TextureData* texture);
    ~TextureObjects();

    /* 0x00 CircularNode */
    /* 0x08 */ TextureData* mTexture;
    /* 0x0C */ TextureImageObject* mImages;  // one per image
    /* 0x10 */ TexturePaletteObject* mPalette;
};

extern CircularNode g_textureObjects;  // all GX texture objects

// A self-relative pointer, and one that can be null (1)
static inline void* relative(const int* offset)
{
    return (char*)offset + *offset;
}

static inline void* relativeOrNull(const int* offset)
{
    return *offset == 1 ? 0 : relative(offset);
}

// 0x8016445C
TextureObjects::TextureObjects(TextureData* texture)
{
    mTexture = texture;
    mImages = texture->mImageCount ? new TextureImageObject[texture->mImageCount] : 0;
    mPalette = (int*)relativeOrNull(&texture->mPalette) ? new TexturePaletteObject : 0;
    moveToBack(&g_textureObjects, this);
}

// 0x801644FC
TextureObjects::~TextureObjects()
{
    mTexture->mObjects = 0;
    if (mImages) {
        delete[] mImages;
    }
    delete mPalette;
}

// Drops the GX objects of textures in memory that moves
class TextureMemoryListener : public StageListener {
public:
    virtual void onReady(StagedObject* obj);
    // 0x8016467C
    virtual ~TextureMemoryListener()
    {
    }
};

struct ProjectionMatrix {
    ProjectionMatrix(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13, float m20, float m21, float m22,
                    float m23, float m30, float m31, float m32, float m33)
    {
        mValues[0][0] = m00;
        (*(mValues + 0))[1] = m01;
        mValues[0][2] = m02;
        (*(mValues[0] + 3)) = m03;
        mValues[1][0] = m10;
        mValues[1][1] = m11;
        mValues[1][2] = m12;
        mValues[1][3] = m13;
        mValues[2][0] = m20;
        mValues[2][1] = m21;
        mValues[2][2] = m22;
        mValues[2][3] = m23;
        mValues[3][0] = m30;
        mValues[3][1] = m31;
        (*(mValues + 3))[2] = m32;
        mValues[3][3] = m33;
    }

    /* 0x00 */ float mValues[4][4];
};

int g_alphaCompareFuncs[9] = {0, 0, 1, 2, 3, 4, 5, 6, 7};  // alpha compare functions
CircularNode g_textureObjects;  // all GX texture objects
TextureMemoryListener g_textureMemoryListener;
ProjectionMatrix g_projectionBias(0.5f, 0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f,
                             1.0f);  // projected textures
Mat g_stageProjections[8];  // the texture stages' projections
float g_lastViewModel[4][4];     // the last view and model
int g_stageCoordModes[8];          // the texture stages' kinds
int g_appliedStageCount = 0;  // number of texture stages
int g_texMatricesChanged = 0;
int g_textureFrame = 0;  // frame

static inline void setBlendModeCached(int type, int src, int dst, int op)  // blend mode
{
    if (g_blendType != type || g_blendSrc != src || g_blendDst != dst || g_blendOp != op) {
        g_blendType = type;
        g_blendSrc = src;
        g_blendDst = dst;
        g_blendOp = op;
        GXSetBlendMode(type, src, dst, op);
    }
}

static inline void setAlphaCompareCached(int comp0, unsigned char ref0, int op, int comp1, unsigned char ref1)  // alpha compare
{
    if (g_alphaComp0 != comp0 || g_alphaRef0 != ref0 || g_alphaOp != op || g_alphaComp1 != comp1 ||
        g_alphaRef1 != ref1) {
        g_alphaComp0 = comp0;
        g_alphaRef0 = ref0;
        g_alphaOp = op;
        g_alphaComp1 = comp1;
        g_alphaRef1 = ref1;
        GXSetAlphaCompare(comp0, ref0, op, comp1, ref1);
    }
}

static inline void setZCompLocCached(unsigned char before)  // z compare location
{
    if (g_zCompLoc != before) {
        g_zCompLoc = before;
        GXSetZCompLoc(before);
    }
}

// 0x801605F4
void applyBlendMode(const RenderMaterial* material)
{
    int mode = material->mBlendMode;
    if (mode != 0) {
        int src, dst;
        switch (mode) {
        case 1:
            src = 0;
            dst = 2;
            break;
        case 2:
            src = 2;
            dst = 2;
            break;
        case 3:
            src = 1;
            dst = 1;
            break;
        case 4:
            src = 4;
            dst = 5;
            break;
        case 5:
            src = 4;
            dst = 1;
            break;
        case 6:
            src = 1;
            dst = 5;
            break;
        case 10:
            src = 0;
            dst = 4;
            break;
        default:
            fatalError("This blend mode makes no sense");
        }
        setBlendModeCached(1, src, dst, 0xF);
    } else {
        setBlendModeCached(0, 4, 5, 0);
    }
    int compare = material->mAlphaCompare;
    if (compare != 0) {
        setAlphaCompareCached(g_alphaCompareFuncs[compare], (int)floor(material->mAlphaRef * 255.0f), 0, 7, 0);
        setZCompLocCached(0);
    } else {
        setAlphaCompareCached(7, 0, 0, 7, 0);
        setZCompLocCached(1);
    }
}

// 0x801608F4
void RenderMaterial::setUpPlain()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 32 of 42 instructions differ,
    // starting before the call to RenderMaterial::setStage.
    mAlphaOps[0].mInputA = 3;
    mAlphaOps[0].mInputB = 4;
    mOpCount = 1;
    mColorOps[0].mInputA = 3;
    mColorOps[0].mInputB = 1;
    mAlphaOps[0].mKind = 1;
    mStageCount = 1;
    mColorOps[0].mKind = 1;
    setStage(0, 0, 0, 0);
    mMaterialColorSet = 0;
    for (int i = 0; i < 8; i++) {
        mStages[i].mMatrix = 0;
        *(int*)&mColorOps[i].mOutput = 0;
        *(int*)&mAlphaOps[i].mOutput = 0;
        mOpColorSet[i] = 0;
    }
}

// 0x8016099C
void TextureMemoryListener::onReady(StagedObject* obj)
{
    // NON-MATCHING: sched1 moves the null test and the 0 for the store up into the range test's
    // block (the original's loop wasn't a scheduling region: more RTL there)
    CircularIterator it(g_textureObjects.next);
    while (it != CircularIterator(&g_textureObjects)) {
        TextureObjects* objects = static_cast<TextureObjects*>(it.mNode);
        ++it;
        if ((char*)objects->mTexture >= (char*)obj->getData() &&
            (char*)objects->mTexture < (char*)obj->getData() + obj->getSize()) {
            delete objects;
        }
    }
}

// 0x80160A64
void loadTextureObject(RenderMaterial* material, TextureData* texture, int image)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 211 instructions differ
    // (ours has 11 fewer), starting before the call to addGlobalStageListener.
    if (!texture->mObjects) {
        if (g_textureMemoryListener.empty()) {
            addGlobalStageListener(&g_textureMemoryListener);
        }
        texture->mObjects = new TextureObjects(texture);
        TexturePalette* const pal = (TexturePalette*)relativeOrNull(&texture->mPalette);
        if (pal) {
            void* lut = relativeOrNull(&pal->mEntries);
            GXInitTlutObj(&texture->mObjects->mPalette->mObject, lut, gxPaletteFormat(pal->mFormat), pal->mCount);
        }
        for (int i = 0; i < texture->mImageCount; i++) {
            GXTexObj* obj = &texture->mObjects->mImages[i].mObject;
            int* off = &texture->mImages[i * texture->unkA * texture->mMipLevels];
            void* img = relativeOrNull(off);
            if (pal) {
                GXInitTexObjCI(obj, img, texture->mWidth, texture->mHeight, gxColorIndexFormat(texture->mFormat), 1, 1, 0, 0);
            } else {
                GXInitTexObj(obj, img, texture->mWidth, texture->mHeight, gxTextureFormat(texture->mFormat), 1, 1, 0);
            }
            if (texture->mMipLevels >= 2) {
                GXInitTexObjLOD(obj, pal ? 4 : 5, 1, 0.0f, (float)(texture->mMipLevels - 1), 0.0f, 0, 0, 0);
            } else {
                GXInitTexObjLOD(obj, 1, 1, 0.0f, 1.0f, 0.0f, 0, 0, 0);
            }
        }
    }
    TextureImageObject* imageObject = &texture->mObjects->mImages[image];
    if (imageObject->mLastFrame != g_textureFrame) {
        imageObject->mLastFrame = g_textureFrame;
        g_texturesUsed++;
        g_textureKBUsed += (texture->mWidth * texture->mHeight) / 1024;
    }
    TexturePaletteObject* paletteObject = texture->mObjects->mPalette;
    if (paletteObject && paletteObject->mLastFrame != g_textureFrame) {
        paletteObject->mLastFrame = g_textureFrame;
    }
}

static inline void setZModeCached(unsigned char compare, int func, unsigned char update)  // z mode
{
    if (g_zCompare != compare || g_zFunc != func || g_zUpdate != update) {
        g_zUpdate = update;
        g_zCompare = compare;
        g_zFunc = func;
        GXSetZMode(compare, func, update);
    }
}

static inline void setCullModeCached(int mode)  // cull mode
{
    if (g_cullMode != mode) {
        g_cullMode = mode;
        GXSetCullMode(mode);
    }
}

// 0x80160DB0
void applyDepthAndCull(const RenderMaterial* material)
{
    unsigned long flags = material->mFlags;
    int update = 0;
    if (flags & 1) {
        update = 1;
    }
    if (flags & 0x10) {
        setZModeCached(1, 7, update);
    } else if (flags & 0x20) {
        setZModeCached(1, 3, update);
    } else if (flags & 0x40) {
        setZModeCached(1, 6, update);
    } else if (flags & 0x80) {
        setZModeCached(1, 2, update);
    }
    flags = material->mFlags;
    if (flags & 0x10000) {
        setCullModeCached(0);
    } else if (flags & 0x20000) {
        setCullModeCached(1);
    } else if (flags & 0x40000) {
        setCullModeCached(2);
    }
    if (material->mFlags & 0x100) {
        g_clipEnabled = 0;
    } else {
        g_clipEnabled = 1;
    }
}

static inline void copy12(float* dest, const float* source)
{
    for (int i = 0; i < 12; i++) {
        dest[i] = source[i];
    }
}

// The same 3x4 matrix (NON-MATCHING: the original's loops pre-increment both pointers and keep no
// result value)
static inline int copyMatrix34(const float* first, const float* second)
{
    for (int i = 0; i < 12; i++) {
        if (*first++ != *second++) {
            return 0;
        }
    }
    return 1;
}

static inline Mat matProduct(const Mat& matrix, const Mat& right)  // a product
{
    Mat result;
    PSMTX44Concat(matrix.mValues, right.mValues, result.mValues);
    return result;
}

// 0x80160FD0
void loadModelView()
{
    // NON-MATCHING: an if/else is laid out the other way round; 105 of 346 instructions differ
    // (ours has 15 more), starting before the call to PSMTX44Concat.
    Mat matrix = matProduct(*(const Mat*)g_modelMatrices, *(const Mat*)g_view);
    transformPoint4(matrix, g_worldOffset, *(Vec4*)matrix[3]);
    if (matricesEqual(*(const Mat*)g_lastViewModel, matrix) != 1) {
        *(Mat*)g_lastViewModel = matrix;
        PSMTX44Transpose(matrix.mValues, matrix.mValues);
        if (!copyMatrix34(g_loadedPosMatrices[0], matrix.mValues[0])) {
            copy12(g_loadedPosMatrices[0], matrix.mValues[0]);
            GXLoadPosMtxImm((const float(*)[4])matrix.mValues, 0);
        }
        float inv[3][4];
        float normalMatrix[3][4];
        PSMTXInverse((const float(*)[4])matrix.mValues, inv);
        PSMTXTranspose(inv, normalMatrix);
        if (!copyMatrix34(g_loadedNrmMatrices[0], normalMatrix[0])) {
            copy12(g_loadedNrmMatrices[0], normalMatrix[0]);
            GXLoadNrmMtxImm(normalMatrix, 0);
        }
        if (g_currentMatrix != 0) {
            g_currentMatrix = 0;
            GXSetCurrentMtx(0);
        }
        g_texMatricesChanged = 1;
    }
    if (g_texMatricesChanged) {
        for (int i = 0; g_appliedStageCount > i; i++) {
            switch (g_stageCoordModes[i]) {
            case 7: {
                Mat transposed;
                transposed = matProduct(*(const Mat*)g_modelMatrices, g_stageProjections[i]);
                transformPoint4(transposed, g_worldOffset, *(Vec4*)transposed[3]);
                transposed.setColumn(2, Vec4(transposed.mValues[0][3], transposed.mValues[1][3], transposed.mValues[2][3], transposed.mValues[3][3]));
                PSMTX44Transpose(transposed.mValues, transposed.mValues);
                GXLoadTexMtxImm(transposed.mValues, i * 3 + 0x21, 0);
                break;
            }
            case 4: {
                Mat transposed;
                transposed = matProduct(*(const Mat*)g_modelMatrices, g_stageProjections[i]);
                transformPoint4(transposed, g_worldOffset, *(Vec4*)transposed[3]);
                PSMTX44Transpose(transposed.mValues, transposed.mValues);
                GXLoadTexMtxImm(transposed.mValues, i * 3 + 0x21, 0);
                break;
            }
            }
        }
        g_texMatricesChanged = 0;
    }
}

// The cached GX state (reset by elem/skinning.cpp)
struct GXTevStageState {  // a TEV stage, 0x54
    /* 0x00 */ int mColorOp;  // GXSetTevColorOp's arguments
    /* 0x04 */ int mColorBias;
    /* 0x08 */ int mColorScale;
    /* 0x0C */ unsigned char mColorClamp;
    /* 0x10 */ int mColorReg;
    /* 0x14 */ int mColorInputs[4];
    /* 0x24 */ int mAlphaOp;
    /* 0x28 */ int mAlphaBias;
    /* 0x2C */ int mAlphaScale;
    /* 0x30 */ unsigned char mAlphaClamp;
    /* 0x34 */ int mAlphaReg;
    /* 0x38 */ int mAlphaInputs[4];
    /* 0x48 */ int mOrder;  // GXSetTevOrder's arguments: the texture coordinates
    /* 0x4C */ int mTexMap;
    /* 0x50 */ int mColorChannel;
};

struct GXTexGenState {  // a texture coordinate generator
    /* 0x00 */ int mFunction;
    /* 0x04 */ int mSource;
    /* 0x08 */ int mMatrix;
    /* 0x0C */ unsigned char mNormalize;
    /* 0x10 */ int unk10;
};

struct GXChannelState {  // a color channel
    /* 0x00 */ GXColor mAmbient;
    /* 0x04 */ unsigned char mAmbientStale;  // the ambient color is stale
    /* 0x05 */ unsigned char mMaterialStale;  // the material color is
    /* 0x06 */ GXColor mMaterial;
    /* 0x0A */ unsigned char mEnabled;
    /* 0x0C */ int mAmbientSource;
    /* 0x10 */ int mMaterialSource;
    /* 0x14 */ int mLights;
    /* 0x18 */ int mDiffuseFunction;
    /* 0x1C */ int mAttenuationFunction;
};

struct GXTevColorState {  // a TEV color register
    /* 0x00 */ short mColor[4];
};

extern GXTevStageState g_tevStageStates[16];
extern GXTexGenState g_texGenStates[8];
extern GXChannelState g_channelStates[9];
extern GXTevColorState g_tevColorStates[4];
extern unsigned char g_texGenCount;  // number of texture coordinate generators
extern unsigned char g_tevStageCount;  // number of TEV stages
extern int g_vertexLighting;  // 0 none, 1-2 lit, 3 environment mapped (elem/rancid)
extern Vec4 g_blackF;  // the background color
extern float g_waterWaves[4][4];  // the water effect's parameters (elem/rancid)
extern float g_waterScroll[4][4];
extern Vec4 g_waterColor;
extern Vec4 g_waterDeepColor;
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const GXColor g_gxZero = {0, 0, 0, 0};
extern const GXColor g_gxBlack = {0, 0, 0, 0};
extern const GXColor g_gxWhite = {0xFF, 0xFF, 0xFF, 0xFF};
extern const int lbl_803C2BC4 = 0;  // unreferenced

struct LightParams;
Vec4* computeLighting(Vec4* out, int n, LightParams** lights, const Vec4& scale, const Vec4& ambScale,
                  const Vec4& ambAdd, int vtxColor);
void setSkinLerp(float f, int on);

static inline void gxTevOrder(int stage, int coord, int map, int color)  // TEV order
{
    if (g_tevStageStates[stage].mOrder != coord || g_tevStageStates[stage].mTexMap != map || g_tevStageStates[stage].mColorChannel != color) {
        g_tevStageStates[stage].mOrder = coord;
        g_tevStageStates[stage].mTexMap = map;
        g_tevStageStates[stage].mColorChannel = color;
        GXSetTevOrder(stage, coord, map, color);
    }
}

static inline void gxTexCoordGen(int coord, int func, int src, int mtx)  // texture coordinates
{
    if (g_texGenStates[coord].mFunction != func || g_texGenStates[coord].mSource != src || g_texGenStates[coord].mMatrix != mtx ||
        g_texGenStates[coord].mNormalize != 0 || 0x3C != g_texGenStates[coord].unk10) {
        g_texGenStates[coord].mFunction = func;
        g_texGenStates[coord].mSource = src;
        g_texGenStates[coord].mMatrix = mtx;
        g_texGenStates[coord].mNormalize = 0;
        g_texGenStates[coord].unk10 = 0x3C;
        GXSetTexCoordGen2(coord, func, src, mtx, 0, 0x7D);
    }
}

static inline void gxAmbient(int chan, GXColor color)  // ambient color
{
    if (g_channelStates[chan].mAmbient.r != color.r || g_channelStates[chan].mAmbient.g != color.g || g_channelStates[chan].mAmbient.b != color.b || g_channelStates[chan].mAmbient.a != color.a || 0 != g_channelStates[chan].mAmbientStale) {
        g_channelStates[chan].mAmbientStale = 0;
        g_channelStates[chan].mAmbient = color;
        GXSetChanAmbColor(chan, color);
    }
}

static inline void gxMatColor(int chan, GXColor color)  // material color
{
    if (g_channelStates[chan].mMaterial.r != color.r || g_channelStates[chan].mMaterial.g != color.g || g_channelStates[chan].mMaterial.b != color.b || g_channelStates[chan].mMaterial.a != color.a || 0 != g_channelStates[chan].mMaterialStale) {
        g_channelStates[chan].mMaterialStale = 0;
        g_channelStates[chan].mMaterial = color;
        GXSetChanMatColor(chan, color);
    }
}

static inline void gxUnlitChannel(int chan, int amb)  // a channel lit by nothing
{
    if (g_channelStates[chan].mEnabled != 1 || g_channelStates[chan].mAmbientSource != amb || g_channelStates[chan].mMaterialSource != 0 || g_channelStates[chan].mLights != 0 || 0 != g_channelStates[chan].mDiffuseFunction || 2 != g_channelStates[chan].mAttenuationFunction) {
        (*(g_channelStates + chan)).mAttenuationFunction = 2;
        g_channelStates[chan].mLights = 0;
        g_channelStates[chan].mDiffuseFunction = 0;
        g_channelStates[chan].mMaterialSource = 0;
        g_channelStates[chan].mEnabled = 1;
        (*(g_channelStates + chan)).mAmbientSource = amb;
        GXSetChanCtrl(chan, 1, amb, 0, 0, 0, 2);
    }
}

static inline void gxColorOp(int stage, int op, int bias, int scale, int reg)
{
    if (g_tevStageStates[stage].mColorOp != op || g_tevStageStates[stage].mColorBias != bias || g_tevStageStates[stage].mColorScale != scale || g_tevStageStates[stage].mColorClamp != 1 || reg != g_tevStageStates[stage].mColorReg) {
        g_tevStageStates[stage].mColorBias = bias;
        g_tevStageStates[stage].mColorScale = scale;
        g_tevStageStates[stage].mColorOp = op;
        (*(g_tevStageStates + stage)).mColorClamp = 1;
        g_tevStageStates[stage].mColorReg = reg;
        GXSetTevColorOp(stage, op, bias, scale, 1, reg);
    }
}

static inline void gxColorInputs(int stage, int a, int b, int c, int d)
{
    if (g_tevStageStates[stage].mColorInputs[0] != a || (*(g_tevStageStates[stage].mColorInputs + 1)) != b || g_tevStageStates[stage].mColorInputs[2] != c || g_tevStageStates[stage].mColorInputs[3] != d) {
        g_tevStageStates[stage].mColorInputs[3] = d;
        (*(g_tevStageStates + stage)).mColorInputs[0] = a;
        g_tevStageStates[stage].mColorInputs[1] = b;
        g_tevStageStates[stage].mColorInputs[2] = c;
        GXSetTevColorIn(stage, a, b, c, d);
    }
}

static inline void gxAlphaOp(int stage, int op, int bias, int scale, int reg)
{
    if (g_tevStageStates[stage].mAlphaOp != op || g_tevStageStates[stage].mAlphaBias != bias || g_tevStageStates[stage].mAlphaScale != scale || g_tevStageStates[stage].mAlphaClamp != 1 || g_tevStageStates[stage].mAlphaReg != reg) {
        g_tevStageStates[stage].mAlphaOp = op;
        g_tevStageStates[stage].mAlphaBias = bias;
        g_tevStageStates[stage].mAlphaScale = scale;
        (*(g_tevStageStates + stage)).mAlphaClamp = 1;
        g_tevStageStates[stage].mAlphaReg = reg;
        GXSetTevAlphaOp(stage, op, bias, scale, 1, reg);
    }
}

static inline void gxAlphaInputs(int stage, int a, int b, int c, int d)
{
    if ((*(g_tevStageStates[stage].mAlphaInputs + 0)) != a || (*(g_tevStageStates[stage].mAlphaInputs + 1)) != b || g_tevStageStates[stage].mAlphaInputs[2] != c || g_tevStageStates[stage].mAlphaInputs[3] != d) {
        g_tevStageStates[stage].mAlphaInputs[0] = a;
        (*(g_tevStageStates[stage].mAlphaInputs + 1)) = b;
        g_tevStageStates[stage].mAlphaInputs[2] = c;
        g_tevStageStates[stage].mAlphaInputs[3] = d;
        GXSetTevAlphaIn(stage, a, b, c, d);
    }
}

static inline unsigned char colorByte(float comp)  // a color component as a byte
{
    int i = (int)floor(comp * 256.0f);
    int value;
    if (i > 0) {
        value = 0xFF;
        if (value > i) {
            value = i;
        }
    } else {
        value = 0;
    }
    return value;
}

static inline void gxTevColor(int reg, const Vec4& color)  // a TEV color register
{
    GXColor gxColor;
    gxColor.r = colorByte(color.mX);
    gxColor.g = colorByte(color.mY);
    gxColor.b = colorByte(color.mZ);
    gxColor.a = colorByte(color.mW);
    if ((*(g_tevColorStates[reg].mColor + 0)) != gxColor.r || (*(g_tevColorStates[reg].mColor + 1)) != gxColor.g || g_tevColorStates[reg].mColor[2] != gxColor.b || gxColor.a != g_tevColorStates[reg].mColor[3]) {
        g_tevColorStates[reg].mColor[3] = gxColor.a;
        (*(g_tevColorStates + reg)).mColor[0] = gxColor.r;
        g_tevColorStates[reg].mColor[1] = gxColor.g;
        g_tevColorStates[reg].mColor[2] = gxColor.b;
        GXSetTevColor(reg, gxColor);
    }
}

// a texture matrix for 2D coordinates from a 4x4 one
static inline void texMatrix2D(Mat& matrix, const Mat* matrices, int i)
{
    (*(matrix.mValues[0] + 0)) = matrices->mValues[0][0];
    matrix.mValues[0][1] = (*(matrices->mValues[1] + 0));
    matrix.mValues[1][0] = matrices->mValues[0][1];
    matrix.mValues[0][2] = matrices->mValues[3][0];
    (*(matrix.mValues + 0))[3] = 0.0f;
    matrix.mValues[1][1] = matrices->mValues[1][1];
    matrix.mValues[1][2] = matrices->mValues[3][1];
    matrix.mValues[1][3] = 0.0f;
    GXLoadTexMtxImm(matrix.mValues, i * 3 + 0x21, 1);
}

// A matrix product
static inline Mat matrixProduct(const float left[4][4], const float right[4][4])
{
    Mat matrix;
    PSMTX44Concat(left, right, matrix.mValues);
    return matrix;
}

// a color input of an operation
static inline int colorInput(int source, int reg)
{
    switch (source) {
    case 1:
        return 6;  // the lit color (C2)
    case 2:
        return 0;  // the previous stage
    case 4:
        return reg;  // the texture
    case 3:
        return 8;
    }
    return 15;
}

// an alpha input of an operation
static inline int alphaInput(int source, int reg)
{
    switch (source) {
    case 1:
        return 5;  // rasterized
    case 2:
        return 0;  // the previous stage
    case 4:
        return reg;  // the texture
    case 3:
        return 4;
    }
    return 7;
}

// 0x801614FC
int RenderMaterial::apply(int flag)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; an if/else is laid out the
    // other way round; 1798 of 2886 instructions differ (ours has 9 more), starting before the call
    // to applyDepthAndCull.
    int i;
    Mat matrix;  // a texture stage's matrix
    g_vertexLighting = 0;
    applyDepthAndCull(this);
    unsigned char stageCount = mStageCount + 1;
    if (stageCount != g_texGenCount) {
        g_texGenCount = stageCount;
        GXSetNumTexGens(stageCount);
    }
    gxTevOrder(0, 0xFF, 0xFF, 4);
    g_appliedStageCount = mStageCount;
    for (i = 0; i < g_appliedStageCount; i++) {
        if (mStages[i].mTexture) {
            TextureData* texture = (TextureData*)(*(mStages + i)).mTexture;
            int frame = (int)floor(mStages[i].mFrame);
            unsigned int images = texture->mImageCount;
            int img;
            if (frame < 0) {
                img = images - (((images - (frame + 1)) % images) + 1);
            } else {
                img = (unsigned int)frame % images;
            }
            loadTextureObject(this, texture, img);
            TexturePaletteObject* palette = texture->mObjects->mPalette;
            GXTexObj* obj = &texture->mObjects->mImages[img].mObject;
            GXInitTexObjWrapMode(obj, !(mStages[i].mFlags & 0x40000), !(mStages[i].mFlags & 0x80000));
            if (!(!(mStages[i].mFlags & 0x1000000))) {
                GXInitTexObjMaxLOD(obj, 0.0f);
            } else {
                GXInitTexObjMaxLOD(obj, texture->mMipLevels - 1);
            }
            int coord = i + 1;
            if (palette) {
                GXTexModeSync();
                GXFlush();
                GXLoadTlut(&palette->mObject, coord);
                GXInitTexObjTlut(obj, coord);
            }
            GXLoadTexObj(obj, coord);
            g_stageCoordModes[i] = mStages[i].mCoordMode;
            int id = i * 3 + 0x21;
            switch (mStages[i].mCoordMode) {
            case 0:
            case 1:
                if (mStages[i].mMatrix) {
                    texMatrix2D(matrix, mStages[i].mMatrix, i);
                    gxTexCoordGen(coord, 1, 4, id);
                } else {
                    gxTexCoordGen(coord, 1, 4, 0x3C);
                }
                break;
            case 2:
                if (!mStages[i].mMatrix) {
                    gxTexCoordGen(coord, 1, 5, 0x3C);
                } else {
                    texMatrix2D(matrix, mStages[i].mMatrix, i);
                    gxTexCoordGen(coord, 1, 5, id);
                }
                break;
            case 3:
            case 6:
                gxTexCoordGen(coord, 1, 1, 0x3C);
                break;
            case 7: {
                // projected in the world
                Mat* projection = &g_stageProjections[i];
                if ((*(mStages + i)).mMatrix) {
                    *projection = *mStages[i].mMatrix;
                    matrix = matrixProduct(g_modelMatrices, mStages[i].mMatrix->mValues);
                } else {
                    *projection = g_identity;
                    matrix = *(const Mat*)g_modelMatrices;
                }
                g_texMatricesChanged = 1;
                gxTexCoordGen(coord, 0, 0, id);
                break;
            }
            case 4: {
                // projected from the eye
                Mat* projection = &g_stageProjections[i];
                if (mStages[i].mMatrix) {
                    *projection = matrixProduct(g_view, mStages[i].mMatrix->mValues);
                    matrix = matrixProduct(matrixProduct(g_modelMatrices, g_view).mValues, mStages[i].mMatrix->mValues);
                } else {
                    *projection = *(const Mat*)g_view;
                    matrix = matrixProduct(g_modelMatrices, g_view);
                }
                *projection = matrix;
                g_texMatricesChanged = 1;
                gxTexCoordGen(coord, 0, 0, id);
                break;
            }
            case 8:
                g_vertexLighting = 1;
                if (!mStages[i].mMatrix) {
                    gxTexCoordGen(coord, 1, 5, 0x3C);
                } else {
                    texMatrix2D(matrix, mStages[i].mMatrix, i);
                    gxTexCoordGen(coord, 1, 5, id);
                }
                break;
            case 5:
                g_vertexLighting = 2;
                if (!mStages[i].mMatrix) {
                    gxTexCoordGen(coord, 1, 5, 0x3C);
                } else {
                    texMatrix2D(matrix, mStages[i].mMatrix, i);
                    gxTexCoordGen(coord, 1, 5, id);
                }
                break;
            case 10:
                // its refraction
                *(Mat*)g_waterScroll = *mStages[i].mMatrix;
                g_waterDeepColor = mOpColors[i];
                g_vertexLighting = 3;
                gxTexCoordGen(coord, 1, 4, 0x3C);
                break;
            case 9:
                // the water's reflection
                *(Mat*)g_waterWaves = *mStages[i].mMatrix;
                g_waterColor = mOpColors[i];
                g_vertexLighting = 3;
                gxTexCoordGen(coord, 1, 5, 0x3C);
                break;
            case 11:
                gxTexCoordGen(coord, 10, 0x13, 0x3C);
                break;
            }
            gxTevOrder(coord, coord, coord, 4);
        } else {
            gxTevOrder(i + 1, 0xFF, 0xFF, 4);
        }
    }
    for (i = mStageCount + 1; i < 8; i++) {
        gxTevOrder(i, 0xFF, 0xFF, 4);
    }

    // the lighting
    int lit = 0;
    Vec4 amb;
    if (!(!(mFlags & 0x200))) {
        setSkinLerp(0.01f, 1);
        gxAmbient(4, g_gxZero);
        gxMatColor(4, g_gxZero);
        amb = g_blackF;
        gxUnlitChannel(4, 0);
    } else {
        setSkinLerp(0.0f, 0);
        if (mFlags & 0x1000) {
            lit = 1;
            Vec4 row;
            computeLighting(&row, mLightCount, (LightParams**)mLights, mSecondColor, mFirstColor, mThirdColor, flag);
            amb = row;
        } else {
            gxAmbient(4, g_gxBlack);
            gxMatColor(4, g_gxWhite);
            amb = g_blackF;
            gxUnlitChannel(4, flag == 0);
        }
    }

    // which color registers are taken
    int used[3];
    memset(used, 0, sizeof(used));
    stageCount = mOpCount + 1;
    if (g_tevStageCount != stageCount) {
        g_tevStageCount = stageCount;
        GXSetNumTevStages(stageCount);
    }
    int keep = 1;
    if (!lit) {
        keep = 0;
        for (i = 0; i < mOpCount; i++) {
            if (mColorOps[i].mInputA == 1 || mColorOps[i].mInputB == 1) {
                keep = 1;
                break;
            }
            if (mColorOps[i].mOutput == 1) {
                break;
            }
        }
        if (!keep) {
            for (i = 0; i < mOpCount; i++) {
                if (mAlphaOps[i].mInputA == 1 || mAlphaOps[i].mInputB == 1) {
                    keep = 1;
                    break;
                }
                if (mAlphaOps[i].mOutput == 1) {
                    break;
                }
            }
        }
    }
    // the first stage: the lit color, kept in the third register when an operation needs it
    if (keep) {
        gxColorOp(0, 0, 0, 0, 3);
        used[2] = 1;
    } else {
        gxColorOp(0, 0, 0, 0, 0);
    }
    if (lit) {
        gxTevColor(2, amb);
        gxColorInputs(0, 15, 10, 12, 4);
        used[1] = 1;
    } else {
        gxColorInputs(0, 15, 10, 12, 15);
    }
    gxAlphaOp(0, 0, 0, 0, 3);
    gxAlphaInputs(0, 5, 6, 6, 7);
    if (mMaterialColorSet) {
        gxTevColor(1, mMaterialColor);
        used[0] = 1;
    }

    // the operations' colors
    int ccolor[8];
    int calpha[8];
    int aalpha[8];
    for (i = 0; i < mOpCount; i++) {
        int c = 2;
        int ca = 3;
        int a = 1;
        if ((*(mOpColorSet + i))) {
            if (!used[0]) {
                used[0] = 1;
                gxTevColor(1, mOpColors[i]);
            } else if (!used[1]) {
                used[1] = 1;
                gxTevColor(2, mOpColors[i]);
                c = 4;
                ca = 5;
                a = 2;
            } else {
                used[2] = 1;
                gxTevColor(3, mOpColors[i]);
                ca = 7;
                a = 3;
                c = 6;
            }
        }
        aalpha[i] = a;
        ccolor[i] = c;
        calpha[i] = ca;
    }

    // the operations' stages
    for (i = 0; i < mOpCount; i++) {
        int stage = i + 1;
        const MaterialOp& opDef = mColorOps[i];
        int inputA = colorInput(opDef.mInputA, ccolor[i]);
        int inputB = colorInput(opDef.mInputB, ccolor[i]);
        int a = 15;
        int b = inputA;
        int c = inputB;
        int d = 15;
        int op = 0;
        int bias = 0;
        int scale = 0;
        switch (opDef.mKind) {
        case 1:
            break;
        case 2:
            scale = 1;
            break;
        case 5:
            scale = 2;
            break;
        case 3:
            d = inputB;
            c = 12;
            break;
        case 4:
            a = inputB;
            d = inputA;
            b = 15;
            c = inputA;
            break;
        case 9:
            a = inputB;
            c = 11;
            break;
        case 0x18:
            scale = 1;
            c = 9;
            break;
        case 0x19:
            c = 9;
            break;
        case 10:
            a = inputB;
            c = 9;
            break;
        case 11:
            a = inputB;
            c = calpha[i];
            break;
        case 12:
            break;
        case 13:
            a = inputB;
            c = 1;
            break;
        case 0x16:
            d = inputA;
            b = 15;
            c = 15;
            break;
        case 0x17:
            d = inputB;
            b = 15;
            c = 15;
            break;
        case 6:
            bias = 1;
            a = inputA;
            b = inputB;
            c = 12;
            break;
        case 7:
            bias = 1;
            scale = 1;
            a = inputA;
            b = inputB;
            c = 12;
            break;
        case 8:
            op = 1;
            d = inputA;
            b = 12;
            break;
        case 15:
            d = 0;
            b = 1;
            c = 8;
            break;
        }
        int reg = 0;
        switch (opDef.mOutput) {
        case 0:
            reg = 0;
            break;
        case 1:
            reg = 3;
            break;
        }
        gxColorOp(stage, op, bias, scale, reg);
        gxColorInputs(stage, a, b, c, d);

        const MaterialOp& projection = mAlphaOps[i];
        inputA = alphaInput(projection.mInputA, aalpha[i]);
        inputB = alphaInput(projection.mInputB, aalpha[i]);
        a = 7;
        b = inputA;
        c = inputB;
        d = 7;
        op = 0;
        bias = 0;
        scale = 0;
        switch (projection.mKind) {
        case 1:
            break;
        case 2:
            scale = 1;
            break;
        case 5:
            scale = 2;
            break;
        case 3:
            d = inputB;
            c = 6;
            break;
        case 4:
            a = inputB;
            d = inputA;
            b = 7;
            c = inputA;
            break;
        case 9:
            a = inputB;
            c = 5;
            break;
        case 0x18:
            scale = 1;
            c = 4;
            break;
        case 10:
            a = inputB;
            c = 4;
            break;
        case 11:
            a = inputB;
            c = aalpha[i];
            break;
        case 13:
            a = inputB;
            c = 0;
            break;
        case 0x16:
            d = inputA;
            b = 7;
            c = 7;
            break;
        case 0x17:
            d = inputB;
            b = 7;
            c = 7;
            break;
        case 6:
            bias = 1;
            a = inputA;
            b = inputB;
            c = 6;
            break;
        case 7:
            c = 6;
            bias = 1;
            scale = 1;
            a = inputA;
            b = inputB;
            break;
        case 8:
            op = 1;
            d = inputA;
            b = 6;
            break;
        case 15:
            break;
        }
        reg = 0;
        switch (projection.mOutput) {
        case 0:
            reg = 0;
            break;
        case 1:
            reg = 3;
            break;
        }
        gxAlphaOp(stage, op, bias, scale, reg);
        gxAlphaInputs(stage, a, b, c, d);
    }
    applyBlendMode(this);
    return 1;
}

// 0x801641F0
RenderMaterial::RenderMaterial()
{
    // NON-MATCHING: 24 of 44 instructions differ (ours has 1 fewer).
    mBlendMode = 0;
    mAlphaCompare = 7;
    mFlags = 0x4020021;
    mAlphaRef = 0.1f;
    mMaterialColorSet = 0;
    for (int i = 0; i < 8; i++) {
        mColorOps[i].mOutput = 0;
        mAlphaOps[i].mOutput = 0;
        mOpColorSet[i] = 0;
    }
}

// 0x801643E0
void RenderMaterial::setMaterialColor(const Vec4& color)
{
    mMaterialColor = color;
    mMaterialColorSet = 1;
}

// 0x80164410
void RenderMaterial::setOpColor(int op, const Vec4& color)
{
    mOpColors[op] = color;
    (mOpColorSet[op]) = 1;
}

// 0x8016444C
int RenderMaterial::getOpCount()
{
    return mOpCount;
}

// 0x80164454
void RenderMaterial::setOpCount(int count)
{
    mOpCount = count;
}

// 0x80164574
void releaseTextureObjects(TextureData* texture)
{
    if (texture->mObjects) {
        delete texture->mObjects;
    }
}

// 0x801645E8
void deleteTextureObjects()
{
    // NON-MATCHING: the original reads the first element through the symbol (`lwz r31,
    // g_textureObjects@sda21`); ours goes through the list address kept for the loop test
    while (!g_textureObjects.empty()) {
        TextureObjects* objects = static_cast<TextureObjects*>(g_textureObjects.next);
        if (objects) {
            delete objects;
        }
    }
}

// 0x801646C8
int RenderMaterial::isReady()
{
    return 1;
}

// 0x801646D0
void toTexMatrix2x4(const float matrix[4][4], float out[2][4])
{
    float m10 = matrix[1][0];
    float m00 = matrix[0][0];
    float m01 = matrix[0][1];
    out[0][0] = m00;
    out[0][1] = m10;
    out[0][2] = matrix[3][0];
    out[0][3] = 0.0f;
    out[1][0] = m01;
    out[1][1] = matrix[1][1];
    out[1][2] = matrix[3][1];
    out[1][3] = 0.0f;
}

// 0x80164714
void forgetViewModel()
{
    memset(g_lastViewModel, 0, sizeof(g_lastViewModel));
}

// 0x80164744
void RenderMaterial::setStage(int stage, void* texture, int coordMode, int flags)
{
    mStages[stage].mCoordMode = coordMode;
    mStages[stage].mFlags = flags;
    mStages[stage].mTexture = texture;
}

// 0x80164764
int lessThan(unsigned long first, unsigned long second)
{
    return second < first;
}

#include "elem/unk_static88.h"
