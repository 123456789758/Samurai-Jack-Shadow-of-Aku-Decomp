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

void setWorldOffset(float a, const Vec& v);
void loadModelView();
void setupVertices(int n, int a, const void* b, int c);  // the vertex format
void invertRigid(Mat& m);  // inverts it
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
extern float g_modelMatrices[4][4];  // the current model matrix
extern float g_view[4][4];

union FifoWord {
    /* 0x00 */ float f;
    /* 0x00 */ unsigned long u;
};

// the graphics FIFO, as a member of the processor interface's registers
struct ProcessorInterface {
    /* 0x0000 */ char pad[0x8000];
    /* 0x8000 */ FifoWord mFifo;
};

#define GX_FIFO (((volatile ProcessorInterface*)0xCC000000)->mFifo)

static inline float setAges(float age, float start, float end)  // where t is in [t0, t1]
{
    if (age <= start) {
        return 0.0f;
    }
    if (age >= end) {
        return 1.0f;
    }
    return (age - start) / (end - start);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec rotatedBy(const Mat& matrix, const Vec& vec)  // rotated
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

inline Vec ColorRamp::valueAt(float age) const
{
    return mColors[0] + (mColors[1] - mColors[0]) * ::setAges(age, mStartAge, mEndAge);
}

inline float ValueRamp::valueAt(float age) const
{
    return (mTo - mFrom) * ::setAges(age, mStartAge, mEndAge) + mFrom;
}

static inline int valueAt(float value)  // a color component as a byte
{
    int i = (int)floor(value * 256.0f);
    if (i > 0) {
        int result = 0xFF;  // compared from a register in the original
        if (result > i) {
            result = i;
        }
        return result;
    }
    return 0;
}

static inline unsigned long toRGBA(const Vec4& color)  // as RGBA bytes
{
    return valueAt(color.mX) << 24 | valueAt(color.mY) << 16 |
           valueAt(color.mZ) << 8 | valueAt(color.mW);
}

static inline void emitVertex(const Vec& pos, unsigned long color, float texU, float texV)
{
    GX_FIFO.f = pos.mX;
    GX_FIFO.f = pos.mY;
    GX_FIFO.f = pos.mZ;
    GX_FIFO.f = GX_FIFO.f = 0.0f;
    GX_FIFO.f = 1.0f;
    GX_FIFO.u = color;
    GX_FIFO.f = texU;
    GX_FIFO.f = texV;
    GX_FIFO.f = 0.0f;
    GX_FIFO.f = 0.0f;
}

// 0x8015FB00
int drawQuads(float unused, ParticleLook* look, unsigned long count, Particle* particle, int mode, void* arg)
{
    // NON-MATCHING: the age ramps' loads and the vertex writes are scheduled differently, and the
    // reciprocal square root computes e * 0.5 last (as one expression; fastRsqrt's form
    // matches more of the other units)
    setWorldOffset(1.0f, Vec(0.0f, 0.0f, 0.0f));
    loadModelView();
    static RenderMaterial s_particleMaterial;
    if (count) {
        void* tex = look->mTexture;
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
        s_particleMaterial.mBlendMode = look->mBlendMode;
        s_particleMaterial.setOpCount(1);
        s_particleMaterial.mFlagBits.mDepthUpdate = 0;
        s_particleMaterial.mFlagBits.mLit = 0;
        s_particleMaterial.mAlphaCompare = 0;
        s_particleMaterial.mAlphaRef = 0.0f;
        s_particleMaterial.apply(0);
        // the camera's right and up axes in the world
        Vec right(1.0f, 0.0f, 0.0f);
        Vec up(0.0f, 1.0f, 0.0f);
        {
            Mat matrix;
            PSMTX44Concat(g_modelMatrices, g_view, matrix.mValues);
            invertRigid(matrix);
            right = rotatedBy(matrix, right);
            up = rotatedBy(matrix, up);
        }
        float lengthSq = right.lengthSquared();
        if (lengthSq != 0.0f) {
            right *= fastRsqrt(lengthSq);
        }
        lengthSq = up.lengthSquared();
        if (lengthSq != 0.0f) {
            up *= fastRsqrt(lengthSq);
        }
        unsigned int left = (int)(count << 4) >> 4;
        setupVertices(count, 0, 0, 1);
        GXBegin(0x90, 0, left * 6);
        for (; left > 0; left--, particle++) {
            float age = particle->mAge + look->mSinceUpdate;
            float size = look->mSize.valueAt(age) * particle->mSize;
            unsigned long col = toRGBA(Vec4(look->mColor.valueAt(age), look->mAlpha.valueAt(age)));
            Vec pos(particle->mVelocity.mX * look->mSinceUpdate + particle->mPosition.mX, particle->mVelocity.mY * look->mSinceUpdate + particle->mPosition.mY,
                  particle->mVelocity.mZ * look->mSinceUpdate + particle->mPosition.mZ);
            Vec halfRight = right * size;
            Vec halfUp = up * size;
            Vec corner;
            corner = pos - halfRight - halfUp;
            emitVertex(corner, col, 0.0f, 0.0f);
            corner = pos + halfRight - halfUp;
            emitVertex(corner, col, 1.0f, 0.0f);
            corner = pos - halfRight + halfUp;
            emitVertex(corner, col, 0.0f, 1.0f);
            corner = pos - halfRight + halfUp;
            emitVertex(corner, col, 0.0f, 1.0f);
            corner = pos + halfRight - halfUp;
            emitVertex(corner, col, 1.0f, 0.0f);
            corner = pos + halfRight + halfUp;
            emitVertex(corner, col, 1.0f, 1.0f);
        }
    }
    return 0;
}

// A material
class ParticleQuadMaterial : public RenderMaterial {
public:
    ParticleQuadMaterial();
};

// 0x80160590
ParticleQuadMaterial::ParticleQuadMaterial()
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
