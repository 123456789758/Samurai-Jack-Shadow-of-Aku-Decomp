#line 2 "c:/ad/jack/src/elem/particlequads.cpp"
// The file name is made up (the original's isn't known).
// Particles drawn as camera-facing quads: their color, alpha and size follow ramps over their
// age, and the vertices are written straight to the graphics FIFO. The particle types are named in
// elem/mud (particlequads.h); the draw function and the rest keep their address names.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/tev.h"
#include "elem/particlequads.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void GXBegin(int type, int fmt, unsigned short n);

void fn_8016ABFC(float a, const Vec& v);
void fn_80160FD0();
void setupVertices(int n, int a, const void* b, int c);  // the vertex format
void invertRigid(Mat& m);  // inverts it
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
extern float g_modelMatrices[4][4];  // the current model matrix
extern float g_view[4][4];

union Union_CC008000 {
    /* 0x00 */ float f;
    /* 0x00 */ unsigned long u;
};

// the graphics FIFO, as a member of the processor interface's registers
struct Struct_CC000000 {
    /* 0x0000 */ char pad[0x8000];
    /* 0x8000 */ Union_CC008000 unk8000;
};

#define GX_FIFO (((volatile Struct_CC000000*)0xCC000000)->unk8000)

static inline float setAges(float t, float t0, float t1)  // where t is in [t0, t1]
{
    if (t <= t0) {
        return 0.0f;
    }
    if (t >= t1) {
        return 1.0f;
    }
    return (t - t0) / (t1 - t0);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec fn_8015FB00_inline4(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    rotateVector(m, v, r);
    return r;
}

inline Vec ColorRamp::valueAt(float t) const
{
    return mColors[0] + (mColors[1] - mColors[0]) * ::setAges(t, mAges, unk1C);
}

inline float ValueRamp::valueAt(float t) const
{
    return (mTo - mFrom) * ::setAges(t, mAges, unkC) + mFrom;
}

static inline int valueAt(float c)  // a color component as a byte
{
    int i = (int)floor(c * 256.0f);
    if (i > 0) {
        int r = 0xFF;  // compared from a register in the original
        if (r > i) {
            r = i;
        }
        return r;
    }
    return 0;
}

static inline unsigned long fn_8015FB00_inline6(const Vec4& c)  // as RGBA bytes
{
    return valueAt(c.mX) << 24 | valueAt(c.mY) << 16 |
           valueAt(c.mZ) << 8 | valueAt(c.mW);
}

static inline void fn_8015FB00_inline3(const Vec& p, unsigned long c, float u, float v)
{
    GX_FIFO.f = p.mX;
    GX_FIFO.f = p.mY;
    GX_FIFO.f = p.mZ;
    GX_FIFO.f = GX_FIFO.f = 0.0f;
    GX_FIFO.f = 1.0f;
    GX_FIFO.u = c;
    GX_FIFO.f = u;
    GX_FIFO.f = v;
    GX_FIFO.f = 0.0f;
    GX_FIFO.f = 0.0f;
}

int fn_8015FB00(float a, ParticleLook* s, unsigned long count, Particle* p, int mode, void* arg)
{
    // NON-MATCHING: the age ramps' loads and the vertex writes are scheduled differently, and the
    // reciprocal square root computes e * 0.5 last (as one expression; fastRsqrt's form
    // matches more of the other units)
    fn_8016ABFC(1.0f, Vec(0.0f, 0.0f, 0.0f));
    fn_80160FD0();
    static RenderMaterial s_particleMaterial;
    if (count) {
        void* tex = s->mTexture;
        int i = 0;
        if (tex) {
            s_particleMaterial.setStage(i, tex, 1, 0);
            s_particleMaterial.mStageCount = 1;
            s_particleMaterial.mColorOps[i].mInputA = 3;
            s_particleMaterial.mColorOps[i].mKind = 1;
            s_particleMaterial.mColorOps[i].mInputB = 1;
            s_particleMaterial.mAlphaOps[i].mInputA = 3;
            s_particleMaterial.mAlphaOps[i].mKind = 1;
            s_particleMaterial.mAlphaOps[i].mInputB = 1;
        } else {
            s_particleMaterial.mStageCount = 0;
            s_particleMaterial.mColorOps[i].mInputA = 1;
            s_particleMaterial.mColorOps[i].mKind = 0x16;
            s_particleMaterial.mColorOps[i].mInputB = 1;
            s_particleMaterial.mAlphaOps[i].mInputA = 1;
            s_particleMaterial.mAlphaOps[i].mKind = 0x16;
            s_particleMaterial.mAlphaOps[i].mInputB = 1;
        }
        s_particleMaterial.mBlendMode = s->mBlendMode;
        s_particleMaterial.setOpCount(1);
        s_particleMaterial.mFlagBits.mDepthUpdate = 0;
        s_particleMaterial.mFlagBits.mLit = 0;
        s_particleMaterial.mAlphaCompare = 0;
        s_particleMaterial.mAlphaRef = 0.0f;
        s_particleMaterial.fn_801614FC(0);
        // the camera's right and up axes in the world
        Vec r(1.0f, 0.0f, 0.0f);
        Vec u(0.0f, 1.0f, 0.0f);
        {
            Mat m;
            PSMTX44Concat(g_modelMatrices, g_view, m.mValues);
            invertRigid(m);
            r = fn_8015FB00_inline4(m, r);
            u = fn_8015FB00_inline4(m, u);
        }
        float l = r.lengthSquared();
        if (l != 0.0f) {
            r *= fastRsqrt(l);
        }
        l = u.lengthSquared();
        if (l != 0.0f) {
            u *= fastRsqrt(l);
        }
        unsigned int n = (int)(count << 4) >> 4;
        setupVertices(count, 0, 0, 1);
        GXBegin(0x90, 0, n * 6);
        for (; n > 0; n--, p++) {
            float t = p->mAge + s->mSinceUpdate;
            float size = s->mSize.valueAt(t) * p->mSize;
            unsigned long col = fn_8015FB00_inline6(Vec4(s->unk4.valueAt(t), s->mAlpha.valueAt(t)));
            Vec q(p->mVelocity.mX * s->mSinceUpdate + p->mPosition.mX, p->mVelocity.mY * s->mSinceUpdate + p->mPosition.mY,
                  p->mVelocity.mZ * s->mSinceUpdate + p->mPosition.mZ);
            Vec dr = r * size;
            Vec du = u * size;
            Vec v;
            v = q - dr - du;
            fn_8015FB00_inline3(v, col, 0.0f, 0.0f);
            v = q + dr - du;
            fn_8015FB00_inline3(v, col, 1.0f, 0.0f);
            v = q - dr + du;
            fn_8015FB00_inline3(v, col, 0.0f, 1.0f);
            v = q - dr + du;
            fn_8015FB00_inline3(v, col, 0.0f, 1.0f);
            v = q + dr - du;
            fn_8015FB00_inline3(v, col, 1.0f, 0.0f);
            v = q + dr + du;
            fn_8015FB00_inline3(v, col, 1.0f, 1.0f);
        }
    }
    return 0;
}

// A material
class Class_80160590 : public RenderMaterial {
public:
    Class_80160590();
};

// 0x80160590
Class_80160590::Class_80160590()
{
}

// 0x801605C0
void fn_801605C0()
{
}

// 0x801605C4
void fn_801605C4()
{
}
