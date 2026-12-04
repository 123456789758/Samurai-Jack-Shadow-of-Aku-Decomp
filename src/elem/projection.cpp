#line 2 "c:/ad/jack/src/elem/projection.cpp"
// The file name is made up (the original's isn't known).
// The camera and projection: perspective and orthographic projections with their clip planes
// (also kept in view space), the camera's rotation and position, the model matrices, and the
// hardware lights for a draw. The names are made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" {
struct GXColor {
    unsigned char r, g, b, a;
};
struct GXLightObj {
    /* 0x00 */ char unk0[0x40];
};
void PSMTX44Transpose(const float a[4][4], float t[4][4]);
void GXSetProjection(const float m[4][4], int type);
void GXSetNumChans(unsigned char n);
void GXInitLightColor(GXLightObj* l, GXColor c);
void GXInitLightPos(GXLightObj* l, float x, float y, float z);
void GXInitLightAttn(GXLightObj* l, float a0, float a1, float a2, float k0, float k1, float k2);
void GXLoadLightObjImm(const GXLightObj* l, unsigned long id);
void GXSetChanMatColor(int chan, GXColor c);
void GXSetChanAmbColor(int chan, GXColor c);
void GXSetChanCtrl(int chan, unsigned char enable, int amb, int mat, unsigned long mask, int diff, int attn);
}

void frustum2(Mat& m, float l, float r, float b, float t, float n, float f);  // a perspective
void fn_80195838(Mat& m, float l, float r, float b, float t, float n, float f);  // an orthographic
void transformPoint4(const Mat& m, const Vec& p, Vec4& out);
void multiplyColumn(const Mat& m, const Vec4& v, Vec4& out);

// A clip plane (normal, distance)
struct ClipPlane : Vec4 {
    ~ClipPlane() {}
};

struct ClipPlanes {
    ClipPlanes() { mCount = 0; }
    void addPlane(const Vec4& plane) { (Vec4&)mPlanes[mCount++] = plane; }

    /* 0x000 */ ClipPlane mPlanes[16];
    /* 0x100 */ int mCount;
};

// A light (elem/light.cpp)
struct Struct_8016A194 {
    /* 0x00 */ int mType;  // 0 ambient, 1 point, 2 directional
    /* 0x04 */ float mColor[4];
    /* 0x14 */ float mPosOrDir[3];
    /* 0x20 */ float mAttenuation[3];
};

extern Vec g_eye;  // the camera's position
extern Quat g_cameraRotation;
extern Mat g_projection;
extern Mat g_view;
extern Mat g_modelMatrices[4];
extern Vec g_worldOffset;
ClipPlanes g_clipPlanes;
ClipPlanes g_viewClipPlanes;  // the same, in view space
Vec4 g_ambientColor;
GXLightObj g_lightObjects[8];
Struct_8016A194* g_drawLights[8];
extern GXLightObj g_loadedLights[8];
extern unsigned char g_channelCount;  // number of channels
// white and black, and a frame rate that game/animplayer.cpp reads
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const unsigned long g_whiteColor = 0xFFFFFF00;
extern const unsigned long g_blackColor = 0;
extern const float g_frameRate = 60.0f;

static inline void fn_801697F4_inline(Vec4& p, float x, float y, float z, float w)
{
    p.mX = x;
    p.mY = y;
    p.mZ = z;
    p.mW = w;
}

void updateViewClipPlanes();

static inline void fn_801697F4_inline4(const Mat& m, int type)  // loads a copy of the projection, transposed
{
    Mat p = m;
    PSMTX44Transpose(p.mValues, p.mValues);
    GXSetProjection(p.mValues, type);
}

void fn_801697F4(float l, float r, float b, float t, float n, float f)
{
    // NON-MATCHING: 59 of 235 instructions differ, starting before the call to frustum2.
    Mat m;
    frustum2(m, l, r, b, t, n, f);
    g_projection = m;
    fn_801697F4_inline4(g_projection, 0);
    ClipPlanes& c = g_clipPlanes;
    c.mCount = 0;
    c.addPlane(Vec4(0.0f, 0.0f, -1.0f, 0.0f));
    c.addPlane(Vec4(0.0f, 0.0f, 1.0f, f));
    c.addPlane(Vec4(1.0f, 0.0f, l, 0.0f));
    c.addPlane(Vec4(-1.0f, 0.0f, -r, 0.0f));
    c.addPlane(Vec4(0.0f, -1.0f, -t, 0.0f));
    c.addPlane(Vec4(0.0f, 1.0f, b, 0.0f));
    for (int i = 0; i < c.mCount; i++) {
        Vec v(c.mPlanes[i].mX, c.mPlanes[i].mY, c.mPlanes[i].mZ);
        Vec k = v.normalized();
        c.mPlanes[i].mX = k.mX;
        c.mPlanes[i].mZ = k.mZ;
        c.mPlanes[i].mY = k.mY;
    }
}

void fn_80169BA0(float l, float r, float b, float t, float n, float f)
{
    Mat& p = g_projection;
    fn_80195838(p, l, r, b, t, n, f);
    PSMTX44Transpose(p.mValues, p.mValues);
    GXSetProjection(p.mValues, 1);
    g_clipPlanes.mCount = 0;
    g_clipPlanes.addPlane(Vec4(0.0f, 0.0f, -1.0f, n));
    g_clipPlanes.addPlane(Vec4(0.0f, 0.0f, 1.0f, -f));
    g_clipPlanes.addPlane(Vec4(1.0f, 0.0f, 0.0f, -l));
    g_clipPlanes.addPlane(Vec4(-1.0f, 0.0f, 0.0f, r));
    g_clipPlanes.addPlane(Vec4(0.0f, 1.0f, 0.0f, -b));
    g_clipPlanes.addPlane(Vec4(0.0f, -1.0f, 0.0f, t));
}

// 0x80169DC8
// The camera from the view transform (world to camera)
void setViewTransform(const Quat& rotation, const Vec& offset)
{
    g_eye = -offset;
    g_cameraRotation = rotation.inverse();
    rotation.toMatrix(g_view);
    transformPoint4(g_view, offset, *(Vec4*)g_view[3]);
    g_view = g_view;  // see setCamera
    updateViewClipPlanes();
}

// 0x80169F34
// The camera from its rotation and position
void setCamera(const Quat& rotation, const Vec& pos)
{
    g_eye = pos;
    g_cameraRotation = rotation;
    rotation.inverse().toMatrix(g_view);
    transformPoint4(g_view, -pos, *(Vec4*)g_view[3]);
    g_view = g_view;  // a copy onto itself (the original's block move has the same source and destination)
    updateViewClipPlanes();
}

static inline Vec4 fn_8016A0B0_inline(const Mat& m, const Vec4& p)
{
    Vec4 v;
    multiplyColumn(m, p, v);
    return v;
}

// 0x8016A0B0
void updateViewClipPlanes()
{
    g_viewClipPlanes.mCount = 0;
    for (int i = 0; i < g_clipPlanes.mCount; i++) {
        Vec4 plane;
        plane = fn_8016A0B0_inline(g_view, g_clipPlanes.mPlanes[i]);
        g_viewClipPlanes.addPlane(plane);
    }
}

// The GX color channel shadows (the same inlines as elem/materials.cpp's: a shared header in
// the original)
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
extern GXChannelState g_channelStates[9];

static inline void fn_8016A194_inline3(int chan, GXColor c)  // ambient color
{
    if (g_channelStates[chan].mAmbient.r != c.r || g_channelStates[chan].mAmbient.g != c.g || g_channelStates[chan].mAmbient.b != c.b || g_channelStates[chan].mAmbient.a != c.a || 0 != g_channelStates[chan].mAmbientStale) {
        g_channelStates[chan].mAmbientStale = 0;
        g_channelStates[chan].mAmbient = c;
        GXSetChanAmbColor(chan, c);
    }
}

static inline void fn_8016A194_inline4(int chan, GXColor c)  // material color
{
    if (g_channelStates[chan].mMaterial.r != c.r || g_channelStates[chan].mMaterial.g != c.g || g_channelStates[chan].mMaterial.b != c.b || g_channelStates[chan].mMaterial.a != c.a || 0 != g_channelStates[chan].mMaterialStale) {
        g_channelStates[chan].mMaterialStale = 0;
        g_channelStates[chan].mMaterial = c;
        GXSetChanMatColor(chan, c);
    }
}

static inline void fn_8016A194_inline5(int chan, int amb, unsigned long mask)  // a lit channel
{
    if (g_channelStates[chan].mEnabled != 1 || g_channelStates[chan].mAmbientSource != amb || g_channelStates[chan].mMaterialSource != 0 || g_channelStates[chan].mLights != mask || 2 != g_channelStates[chan].mDiffuseFunction || 1 != g_channelStates[chan].mAttenuationFunction) {
        (*(g_channelStates + chan)).mAttenuationFunction = 1;
        g_channelStates[chan].mMaterialSource = 0;
        (*(g_channelStates + chan)).mDiffuseFunction = 2;
        g_channelStates[chan].mEnabled = 1;
        g_channelStates[chan].mAmbientSource = amb;
        g_channelStates[chan].mLights = mask;
        GXSetChanCtrl(chan, 1, amb, 0, mask, 2, 1);
    }
}

static inline unsigned char fn_8016A194_inline(float c)  // a color component as a byte
{
    int i = (int)floor(c * 256.0f);
    int r;
    if (i > 0) {
        r = 0xFF;
        if (r > i) r = i;
    } else {
        r = 0;
    }
    return r;
}

// A color as bytes
static inline GXColor fn_8016A194_inline6(Vec4 v)
{
    GXColor c;
    c.r = fn_8016A194_inline(v.mX);
    c.g = fn_8016A194_inline(v.mY);
    c.b = fn_8016A194_inline(v.mZ);
    c.a = fn_8016A194_inline(v.mW);
    return c;
}

static inline Vec4 fn_8016A194_inline7(const Vec4& a, const Vec4& b)  // component products
{
    return Vec4(a.mX * b.mX, a.mY * b.mY, a.mZ * b.mZ, a.mW * b.mW);
}

static inline Vec fn_8016A194_inline8(const Mat& m, const Vec& p)  // a point transformed
{
    Vec w;
    transformPoint(m, p, w);
    return w;
}

Vec4* fn_8016A194(Vec4* out, int n, Struct_8016A194** lights, const Vec4& scale, const Vec4& ambScale,
                  const Vec4& ambAdd, int vtxColor)
{
    // NON-MATCHING: ours calls memcmp where the original inlines it; the original's stack frame is
    // 0x10 bytes smaller; 204 of 472 instructions differ (ours has 14 fewer), starting before the
    // call to GXSetNumChans.
    if (g_channelCount != 1) {
        g_channelCount = 1;
        GXSetNumChans(1);
    }
    unsigned long mask = 0;
    fn_801697F4_inline(g_ambientColor, 0.0f, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < n; i++) {
        Struct_8016A194* l = lights[i];
        g_drawLights[i] = l;
        GXLightObj* o = &g_lightObjects[i];
        GXInitLightColor(o, fn_8016A194_inline6(fn_8016A194_inline7(*(const Vec4*)l->mColor, scale)));
        Vec p(l->mPosOrDir[0], l->mPosOrDir[1], l->mPosOrDir[2]);
        if (l->mType == 0) {
            g_ambientColor.mX += l->mColor[0];
            g_ambientColor.mY += l->mColor[1];
            g_ambientColor.mZ += l->mColor[2];
            g_ambientColor.mW += l->mColor[3];
            continue;
        }
        if (l->mType == 2) {
            float d = (p.mZ * p.mZ) + (p.mX * p.mX) + p.mY * p.mY;
            if (d != 0.0f) {
                float k = fastRsqrt(d) * 1000.0f;
                p.mX = p.mX * k;
                p.mY = p.mY * k;
                p.mZ = p.mZ * k;
            }
            p = fn_8016A194_inline8(g_view, p);
            GXInitLightPos(o, p.mX, p.mY, p.mZ);
            GXInitLightAttn(o, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        } else {
            p = fn_8016A194_inline8(g_view, p);
            GXInitLightPos(o, p.mX, p.mY, p.mZ);
            GXInitLightAttn(o, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, l->mAttenuation[2]);
        }
        if (memcmp(&g_loadedLights[i], o, sizeof(GXLightObj))) {
            g_loadedLights[i] = *o;
            GXLoadLightObjImm(o, 1 << i);
        }
        mask |= 1 << i;
    }
    g_ambientColor.mX *= ambScale.mX;
    g_ambientColor.mY *= ambScale.mY;
    g_ambientColor.mZ *= ambScale.mZ;
    g_ambientColor.mW *= ambScale.mW;
    g_ambientColor.mX += ambAdd.mX;
    g_ambientColor.mY += ambAdd.mY;
    g_ambientColor.mZ += ambAdd.mZ;
    g_ambientColor.mW = 1.0f;
    fn_8016A194_inline4(4, *(GXColor*)&g_whiteColor);
    fn_8016A194_inline3(4, *(GXColor*)&g_blackColor);
    fn_8016A194_inline5(4, vtxColor != 0, mask);
    *out = g_ambientColor;
    return out;
}

// 0x8016A9DC
void setModelMatrix(const Mat& matrix, int index)
{
    memcpy(&g_modelMatrices[index], &matrix, sizeof(Mat));
}

// 0x8016AA54
void setViewMatrix(const Mat& matrix)
{
    memcpy(&g_view, &matrix, sizeof(g_view));
}

// 0x8016AAC4
void setProjection(const Mat& matrix, int ortho)
{
    Mat copy;
    Mat& transposed = copy;  // the copy's address stays in a register: written through a reference
    transposed = g_projection = matrix;
    PSMTX44Transpose(transposed.mValues, transposed.mValues);
    int type = 0;
    if (ortho) type = 1;
    GXSetProjection(transposed.mValues, type);
}

// 0x8016ABFC
void fn_8016ABFC(float unused, const Vec& value)
{
    g_worldOffset = value;
}

// 0x8016AC20
// The fields of view in degrees; the narrower one wins
void setPerspective(float fovX, float fovY, float aspect, float zNear, float zFar)
{
    float tanX = tanf(fovX * 0.5f * 0.017453292f);
    float tanY = tanf(fovY * 0.5f * 0.017453292f);
    float limit = tanY * aspect;
    if (tanX > limit) {
        tanX = limit;
    } else {
        tanY = tanX / aspect;
    }
    fn_801697F4(-tanX, tanX, -tanY, tanY, zNear, zFar);
}

// 0x8016ACE0
ClipPlanes* getClipPlanes()
{
    return &g_clipPlanes;
}

// 0x8016ACEC
ClipPlanes* getViewClipPlanes()
{
    return &g_viewClipPlanes;
}

// 0x8016ACF8
// The same as getViewClipPlanes
ClipPlanes* fn_8016ACF8()
{
    return &g_viewClipPlanes;
}

#include "elem/unk_static88.h"
