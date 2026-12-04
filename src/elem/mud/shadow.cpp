#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/shadow.cpp"
// The file name is made up (the original's isn't known).
// Shadows (elem/mud/shadow.h).
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/mud/shadow.h"
#include "elem/mud/sector.h"
#include "elem/settings.h"
#include "elem/tev.h"
#include "jackmain/vecops.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float first[4][4], const float second[4][4], float product[4][4]);
void makeLookAt(Mat& matrix, const Vec& eye, const Vec& target, const Vec& up);  // look at
void ortho2(Mat& matrix, float width, float height, float zNear, float zFar);
void invertMatrix(const Mat& in, Mat& out);
void setModelMatrix(const Mat& matrix, int unused);  // loads the model matrix
void setViewMatrix(const Mat& view);  // sets the view
void setProjection(const Mat& projection, int mode);
struct TextureData;  // a render texture (elem/rancid/gamecube/rancid.cpp)
int beginRenderTarget(TextureData* tex);  // starts rendering into it
void endRenderTarget();  // done rendering
void* newTexture(int width, int height, int format);  // a render texture (really (unsigned short, unsigned short, int): the conversions cost 3 functions)
void deleteRenderTarget(TextureData* tex);
extern Mat g_view;
extern Mat g_projection;
extern SettingHandle g_renderShadows;  // "render/shadows/render shadows" (gameshader.cpp)
extern const int g_shadowTextureSize;

void drawMesh(const MeshBatch* batch);

// A vertex of the quad
struct ShadowQuadVertex {
    ShadowQuadVertex() {}

    /* 0x00 */ Vec unk0;
    /* 0x0C */ char unkC[0xC];
    /* 0x18 */ int mColor;
    /* 0x1C */ char unk1C[0x10];
};

struct ShadowSettings {
    ShadowSettings() : mFixedDir(1.0f, 1.0f, 5.0f) {}

    /* 0x00 */ Vec mFixedDir;  // the fixed shadows' direction
    /* 0x0C */ ShadowQuadVertex unkC[4];
};

SettingHandle g_renderCharacterShadows("render/shadows/render character shadows", 1, 0, 2, 0);
// A matrix given by its elements
struct ElementMatrix : public Mat {
    ElementMatrix(float a00, float a01, float a02, float a03, float a10, float a11, float a12, float a13,
                    float a20, float a21, float a22, float a23, float a30, float a31, float a32, float a33)
    {
        mValues[0][0] = a00;
        mValues[0][1] = a01;
        mValues[0][2] = a02;
        mValues[0][3] = a03;
        mValues[1][0] = a10;
        mValues[1][1] = a11;
        mValues[1][2] = a12;
        mValues[1][3] = a13;
        mValues[2][0] = a20;
        mValues[2][1] = a21;
        mValues[2][2] = a22;
        (*(mValues[2] + 3)) = a23;
        mValues[3][0] = a30;
        mValues[3][1] = a31;
        mValues[3][2] = a32;
        mValues[3][3] = a33;
    }
};

// to texture space: x and y scaled by a half (y flipped) and moved by a half
ElementMatrix g_toTextureSpace(0.5f, 0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f, 1.0f);
ElementMatrix g_fixedToTextureSpace(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f, 1.0f);
SettingHandle g_shadowDirectionX("render/shadows/direction X", 31, -100, 100, 0);
SettingHandle g_shadowDirectionY("render/shadows/direction Y", 11, -100, 100, 0);
SettingHandle g_shadowDirectionZ("render/shadows/direction Z", 50, 0, 100, 0);
SettingHandle g_singleMaxDistance("render/shadows/single max distance", 10, 5, 30, 0);
ShadowSettings g_shadowSettings;
Vec g_unitBoxMin(-0.5f, -0.5f, -0.5f);  // a unit box around the origin
Vec g_unitBoxMax(0.5f, 0.5f, 0.5f);
RenderMaterial lbl_8035AFFC;
RenderMaterial g_shadowMaterial;
ShadowQuadVertex g_quadVertices[4];
SettingHandle g_renderQuadShadows("render/shadows/render quad shadows", 1, 0, 2, 0);
// the quad's indices: in .data (not const) and addressed with lis/addi, so bigger than 8 bytes
// (-G8 puts smaller objects in .sdata); six, like gameshader.cpp's triangle pair before it?
unsigned short g_quadIndices[6] = {0, 1, 2, 3};

static const int s_shadowBlendModes[4] = {10, 0, 4, 5};
static const int s_shadowCombineModes[4] = {2, 23, 10, 3};

static inline Vec directionSetting()  // the direction setting
{
    return Vec((float)g_shadowDirectionX.getValue(), (float)g_shadowDirectionY.getValue(),
               (float)g_shadowDirectionZ.getValue());
}

static inline void growBounds(AABox& box, float radius, float height)  // grows the bounds
{
    if (box.isEmpty() == 0) {
        Vec extent(radius, radius, height);
        box.mMin -= extent;
        box.mMax += extent;
    }
}

static inline Vec centerOf(const AABox& box)  // the center
{
    return Vec((box.mMin.mX + box.mMax.mX) * 0.5f, (box.mMax.mY + box.mMin.mY) * 0.5f,
               (box.mMin.mZ + box.mMax.mZ) * 0.5f);
}

// 0x8013864C
void Shadow::setUpProjection()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 153 of 264 instructions differ (ours has 12 fewer), starting before the call
    // to getYAxis.
    Vec up(0.0f, 0.0f, 1.0f);
    if (mFixed == 0) {
        mBounds = mCaster->mCachedBounds;
        growBounds(mBounds, 0.0f, 2.0f);
        mDirty = 1;
        Vec dir = directionSetting();
        if (mFixedTexture) {
            dir = g_shadowSettings.mFixedDir;
        }
        float lengthSq = dir.lengthSquared();
        if (lengthSq != 0.0f) {
            dir *= fastRsqrt(lengthSq);
        }
        dir = dir * (3.0f * mRadius);
        Vec center = centerOf(mBounds);
        if (mFixedTexture) {
            Vec yAxis = mCaster->getRotation().getYAxis();
            up.mX = -yAxis.mX;
            up.mY = -yAxis.mY;
            up.mZ = yAxis.mZ;
        }
        Vec eye(center.mX + dir.mX, center.mY + dir.mY, center.mZ + dir.mZ);
        makeLookAt(mView, eye, center, up);
        float depth = mDepth;
        if (depth == 0.0f) {
            depth = mRadius / 3.0f;
        }
        float distSq = dir.lengthSquared();
        ortho2(mProjection, mRadius, mRadius, fastSqrt(distSq) + depth - 5.0f, fastSqrt(distSq) + depth);
    }
}

// 0x80138A6C
Vec4 Shadow::getPlane() const
{
    // NON-MATCHING: 53 of 152 instructions differ (ours has 6 fewer).
    Vec4 plane;
    Vec dir = directionSetting();
    float lengthSq = dir.lengthSquared();
    if (lengthSq != 0.0f) {
        dir *= fastRsqrt(lengthSq);
    }
    float depth;
    if (mDepth != 0.0f) {
        depth = mDepth;
    } else {
        depth = -mRadius * 0.25f;
    }
    Vec off(0.0f, 0.0f, depth);
    Vec center = (mBounds.mMin + mBounds.mMax) * 0.5f + off;
    Vec back = -dir;
    Vec normal = back.normalized();
    plane.set(normal.mX, normal.mY, normal.mZ, -(normal.mY * center.mY + normal.mX * center.mX + center.mZ * normal.mZ));
    return plane;
}

static inline Mat operator*(const Mat& left, const Mat& right)
{
    Mat product;
    PSMTX44Concat(left.mValues, right.mValues, product.mValues);
    return product;
}

// 0x80138CCC
// From the world to the shadow texture
void Shadow::computeTextureMatrix(Mat& out)
{
    if (mFixed) {
        out = mProjection;
    } else {
        out = mView * mProjection * g_toTextureSpace;
    }
}

// 0x80138ED8
int Shadow::renderCaster()
{
    // NON-MATCHING: only offsets or constants differ near the call to endRenderTarget; the original has
    // `li r5, 0x0` where ours has `li r4, 0x800`; the original has `li r4, 0x800` where ours has
    // `li r5, 0x0` near the call to endRenderTarget.
    if (!mFixedTexture) {
        if (!mTexture) {
            return 0;
        }
        if (!beginRenderTarget((TextureData*)mTexture)) {
            return 0;
        }
        Mat view = g_view;
        Mat projection = g_projection;
        setViewMatrix(mView);
        setProjection(mProjection, 1);
        mCaster->drawWith(0x800, 0);
        endRenderTarget();
        setViewMatrix(view);
        setProjection(projection, 0);
    }
    return 1;
}

// Shadow::hasFixedTexture (it has a fixed texture), inlined
static inline int directionSetting(const Shadow* shadow)
{
    return shadow->mFixedTexture != 0;
}

// 0x80139070
// Frees the render texture
Shadow::~Shadow()
{
    if (mOn && !directionSetting(this) && mTexture) {
        deleteRenderTarget((TextureData*)mTexture);
    }
}

// 0x8013911C
// Projected from a unit box placed by a matrix, with a fixed texture (or one to render into)
void Shadow::setFixed(const Mat& matrix, void* texture, float opacity, int blendType, int unused)
{
    AABox box(-0.5f, 0.5f);
    box.transformBy(matrix, mBounds);
    mView = matrix;
    invertMatrix(mView, mView);
    mProjection = mView * g_fixedToTextureSpace;
    mFixedTexture = texture;
    mOpacity = opacity;
    mBlendType = blendType;
    mMaxDistance = 100000.0f;
    mFixed = 1;
    mOn = 1;
    if (!directionSetting(this)) {
        mTexture = newTexture(mTextureSize, mTextureSize, 0);
    }
    mDirty = 1;
}

// 0x8013935C
int Shadow::isCloseEnough(const Vec& eye, float& dist)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 97 of 131 instructions differ.
    if (!g_renderCharacterShadows.getValue() && !directionSetting(this)) {
        return 0;
    }
    if (!mFixed && mCaster) {
        mBounds = *mCaster->getRenderBounds();
        growBounds(mBounds, 0.0f, 2.0f);
    }
    const Vec& center = centerOf(mBounds);
    Vec delta(eye.mX - center.mX, eye.mY - center.mY, eye.mZ - center.mZ);
    float length = fastSqrt(delta.lengthSquared());
    dist = length;
    if (!(mMaxDistance >= length)) {
        return 0;
    }
    return 1;
}

// 0x80139568
void Shadow::drawBasic(int what, const void* arg)
{
    // NON-MATCHING: 88 of 185 instructions differ (ours has 4 fewer), starting before the call to
    // RenderMaterial::setMaterialColor.
    if (g_renderQuadShadows.getValue()) {
        g_quadVertices[0].unk0 = Vec(mBounds.mMin.mX, mBounds.mMin.mY, mQuadHeight);
        g_quadVertices[1].unk0 = Vec(mBounds.mMax.mX, mBounds.mMin.mY, mQuadHeight);
        g_quadVertices[2].unk0 = Vec(mBounds.mMin.mX, mBounds.mMax.mY, mQuadHeight);
        g_quadVertices[3].unk0 = Vec(mBounds.mMax.mX, mBounds.mMax.mY, mQuadHeight);
        g_quadVertices[3].mColor = -1;
        g_quadVertices[0].mColor = -1;
        g_quadVertices[1].mColor = -1;
        g_quadVertices[2].mColor = -1;
        float opacity = mOpacity;
        float scale = 1.0f;
        RenderMaterial& material = g_shadowMaterial;
        if (!directionSetting(this)) {
            material.mBlendMode = 1;
        } else {
            material.mBlendMode = s_shadowBlendModes[mBlendType];
        }
        if (material.mBlendMode == 1) {
            material.mColorOps[0].mKind = 3;
            opacity = 1.0f;
            scale = (1.0f - mOpacity) * 0.5f;
        } else {
            material.mColorOps[0].mKind = 0x16;
        }
        material.mAlphaOps[0].mKind = 1;
        material.mAlphaOps[0].mInputA = 3;
        material.mAlphaOps[0].mInputB = 4;
        material.mColorOps[0].mInputA = 3;
        material.mColorOps[0].mInputB = 4;
        material.setMaterialColor(Vec4(scale, scale, scale, opacity));
        material.setOpCount(1);
        material.mStageCount = 1;
        material.mStages[0].mFrame = 0.0f;
        material.mFlagBits.mDepthEqual = 0;
        material.mFlagBits.mDepthGreaterEqual = 0;
        material.mFlagBits.mDepthLessEqual = 0;
        material.mFlagBits.mDepthAlways = 0;
        material.mFlagBits.mDepthLessEqual = 1;
        material.mFlagBits.mDepthUpdate = 0;
        material.mFlagBits.mLit = 0;
        material.mFlagBits.b8 = 1;
        computeTextureMatrix(mTextureMatrix);
        void* tex;
        if (mOn && !mFixedTexture) {
            tex = mTexture;
        } else {
            tex = mFixedTexture;
        }
        material.mStages[0].mMatrix = &mTextureMatrix;
        material.setStage(0, tex, 7, 0x10C0000);
        setModelMatrix(g_identity, 0);
        MeshBatch batch;
        batch.mFlags = 4;
        batch.mVertexCount = 4;
        batch.mVertexFormat = 0;
        batch.mPrimitive = 5;
        batch.mIndices = g_quadIndices;
        batch.mVertices = g_quadVertices;
        batch.mIndexCount = 4;
        material.apply(0);
        drawMesh(&batch);
    }
}

// 0x80139D68
const AABox* Shadow::getRenderBounds()
{
    return &mBounds;
}

// 0x80139D70
void Shadow::resetFlags()
{
    mRenderFlags = 4;
}

// 0x80139E34
int Shadow::getRenderFrame()
{
    return mRenderFrame;
}

// 0x80139E3C
void Shadow::setDirty()
{
    mDirty = 1;
}

// 0x80139E48
int Shadow::takeDirty()
{
    int dirty = mDirty;
    mDirty = 0;
    return dirty;
}

// 0x80139E5C
int Shadow::hasFixedTexture()
{
    return mFixedTexture != 0;
}

// 0x80139E74
bool Shadow::usesRenderTexture()
{
    return !hasFixedTexture();
}

// 0x80139E90
void Shadow::setTextureSize(int size)
{
    mTextureSize = size;
}

// 0x80139E98
void Shadow::setCaster(Renderable* caster)
{
    mCaster = caster;
}

// 0x80139EA0
Renderable* Shadow::getCaster()
{
    return mCaster;
}

// 0x80139EA8
void Shadow::setOpacity(float opacity)
{
    mOpacity = opacity;
}

// 0x80139EB0
void Shadow::setQuad(float height, int renderQuad)
{
    mRenderQuad = renderQuad;
    mQuadHeight = height;
}

// 0x80139EBC
float Shadow::getOpacity()
{
    return mOpacity;
}

// 0x80139EC4
// Not on its caster, nor on what the caster excludes
void Shadow::fallOn(Renderable* receiver)
{
    Renderable* caster = mCaster;
    if (!caster || (receiver != caster && !caster->castsNoShadowOn(receiver))) {
        receiver->enterShadow(this);
        mReceivers.push_back(receiver);
    }
}

// 0x8013A064
void Shadow::clearReceivers()
{
    for (Renderable** it = mReceivers.begin(); it != mReceivers.end(); it++) {
        (*it)->leaveShadow(this);
    }
    mReceivers.clear();
}

// 0x8013A0C8
void Shadow::removeReceiver(Renderable* receiver)
{
    std::vector<Renderable*>::iterator it = std::find(mReceivers.begin(), mReceivers.end(), receiver);
    if (it != mReceivers.end()) {
        receiver->leaveShadow(this);
        mReceivers.erase(it);
    }
}

// 0x8013A154
const Mat* Shadow::getTextureMatrix()
{
    computeTextureMatrix(mTextureMatrix);
    return &mTextureMatrix;
}

// 0x8013A188
const AABox* Shadow::getBounds()
{
    return &mBounds;
}

// 0x8013A190
int Shadow::isOn()
{
    return mOn;
}

// 0x8013A198
int Shadow::isFixed()
{
    return mFixed;
}

// 0x8013A1A0
int Shadow::getRenderQuad()
{
    return mRenderQuad;
}

// 0x8013A1A8
// The fixed one, or the render texture while it is on
void* Shadow::getTexture()
{
    if (mOn && !mFixedTexture) {
        return mTexture;
    }
    return mFixedTexture;
}

// 0x8013A1D0
void Shadow::setup(Renderable* caster, void* texture, float maxDistance, float radius, float depth)
{
    mOn = 1;
    mFixedTexture = texture;
    mRadius = radius;
    mDepth = depth;
    mMaxDistance = maxDistance;
    mCaster = caster;
}

// 0x8013A1F0
void Shadow::allocTexture()
{
    if (mOn && !hasFixedTexture()) {
        mTexture = newTexture(mTextureSize, mTextureSize, 0);
    }
}

// 0x8013A254
// Renders the caster into its texture the first time it is asked in a frame (allocating the
// texture the first time); 0 with shadows off
int Shadow::prepare(int frame)
{
    if (!g_renderShadows.getValue()) {
        return 0;
    }
    if (mRenderFrame != frame) {
        if (mRenderFrame == -1 && mOn && !hasFixedTexture()) {
            mTexture = newTexture(mTextureSize, mTextureSize, 0);
        }
        mRenderFrame = frame;
    } else {
        return 1;
    }
    int ready = 1;
    if (mOn) {
        setUpProjection();
        ready = renderCaster();
    }
    return ready;
}

// 0x8013A318
int Shadow::getBlendMode()
{
    return hasFixedTexture() ? s_shadowBlendModes[mBlendType] : 1;
}

// 0x8013A354
int Shadow::getCombineMode()
{
    return hasFixedTexture() ? s_shadowCombineModes[mBlendType] : 1;
}

#include "elem/unk_bittables.h"
