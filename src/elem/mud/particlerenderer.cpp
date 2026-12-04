#line 2 "c:/ad/jack/src/elem/mud/particlerenderer.cpp"
// The file name is made up (the original's isn't known).
// A particle renderer: its settings (size range, blend mode, ...) and sorting the particles back to
// front along the camera's view direction. The names are made up.
#include "elem/macros.h"
#include <new>
#include <algorithm>
#include "elem/bent/vecmath.h"
#include "elem/twig/restype.h"
#include "elem/particlequads.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern Mat g_view;
extern Mat g_modelMatrices;  // the current model matrix
void invertRigid(Mat& m);
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector

struct DeeperFirst {
    bool operator()(const Particle& a, const Particle& b) const { return a.mDepth > b.mDepth; }
};

static inline float dot(const Vec& left, const Vec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

static inline void inverseViewProjection(Mat& matrix)
{
    PSMTX44Concat(g_modelMatrices.mValues, g_view.mValues, matrix.mValues);
    invertRigid(matrix);
}

static inline Vec rotatedVector(const Mat& matrix, const Vec& vec)  // rotates a vector
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

// 0x8012D558
bool checkParticleLayout()
{
    // NON-MATCHING: the original doesn't fold any of the address arithmetic, and has no constructor
    // loop (whether the fields are as far apart in consecutive particles: a layout check)
    Particle particles[2];
    return ((char*)&particles[0] - (char*)&particles[-1].mVelocity) == ((char*)&particles[1] - (char*)&particles[0].mVelocity) &&
           ((char*)&particles[0] - (char*)&particles[-1].unkC) == ((char*)&particles[1] - (char*)&particles[0].unkC);
}

// 0x8012D5A8
// Sorts particles back to front
static void sortParticles(Particle* begin, Particle* end)
{
    if (begin == end) {
        return;
    }
    Mat matrix;
    inverseViewProjection(matrix);
    Vec direction = rotatedVector(matrix, Vec(0.0f, 0.0f, -1.0f));
    for (Particle* particle = begin; particle != end; particle++) {
        particle->mDepth = dot(direction, particle->mPosition);
    }
    std::sort(begin, end, DeeperFirst());
}

class ParticleRenderer {
public:
    ParticleRenderer() : mEnabled(1) {}
    virtual void draw(float time, float unused, Particle* begin, Particle* end, void* arg) = 0;
    virtual void sort(Particle* begin, Particle* end) = 0;
    // 0x8012E8F8
    virtual ~ParticleRenderer() {}
    virtual int isSorted() = 0;
    virtual float getMaxSize() = 0;

    /* 0x00 */ int mEnabled;
    /* 0x04 vtable */
};

class StandardParticleRenderer : public ParticleRenderer {
public:
    StandardParticleRenderer();
    virtual void draw(float time, float unused, Particle* begin, Particle* end, void* arg);
    virtual void sort(Particle* begin, Particle* end);
    virtual ~StandardParticleRenderer();
    virtual int isSorted();
    virtual float getMaxSize();

    void setFlags(unsigned long flags);
    void setTexture(void* shader);
    void setColors(const Vec4& from, const Vec4& to);
    void setSizes(float lo, float hi);
    void setColorAges(float start, float end);
    void setAlphaAges(float start, float end);
    void setSizeAges(float start, float end);
    void setBlendMode(int mode);
    void setDrawMode(int mode);

    /* 0x08 */ ParticleLook mLook;  // how its particles look
    /* 0x54 */ unsigned long mFlags;   // 4: sorted
    /* 0x58 */ int mDrawMode;
};

// 0x8012E598
StandardParticleRenderer::~StandardParticleRenderer()
{
}

// 0x8012E5CC
void StandardParticleRenderer::setFlags(unsigned long flags)
{
    mFlags = flags;
}

// 0x8012E5D4
int StandardParticleRenderer::isSorted()
{
    if (mFlags & 4) {
        return 1;
    }
    return 0;
}

// 0x8012E5EC
ParticleLook::ParticleLook()
{
}

// 0x8012E600
void fn_8012E600()
{
}

// 0x8012E604
StandardParticleRenderer::StandardParticleRenderer()
{
    setBlendMode(3);
    setDrawMode(0);
}

// 0x8012E66C
void StandardParticleRenderer::setTexture(void* shader)
{
    mLook.mTexture = shader;
}

// 0x8012E674
void StandardParticleRenderer::setColors(const Vec4& from, const Vec4& to)
{
    mLook.mColor.mColors[0] = *(const Vec*)&from;
    mLook.mColor.mColors[1] = *(const Vec*)&to;
    float fromAlpha = from.mW;
    float toAlpha = to.mW;
    mLook.mAlpha.mFrom = fromAlpha;
    mLook.mAlpha.mTo = toAlpha;
}

// 0x8012E6C0
void StandardParticleRenderer::setSizes(float low, float high)
{
    mLook.mSize.mFrom = low;
    mLook.mSize.mTo = high;
}

// 0x8012E6CC
float StandardParticleRenderer::getMaxSize()
{
    // NON-MATCHING: the original loads mTo as the result and returns it on mTo >= mFrom
    // (cror gt, bsolr); this tests size <= mTo with mFrom loaded as the result (98%). The ternary,
    // if/else, goto and inline-return forms give fsel or the extra fmr
    float size = mLook.mSize.mFrom;
    if (size <= mLook.mSize.mTo) {
        size = mLook.mSize.mTo;
    }
    return size;
}

// 0x8012E6E8
void StandardParticleRenderer::setColorAges(float start, float end)
{
    mLook.mColor.setAges(start, end);
}

// 0x8012E6F8
void StandardParticleRenderer::setAlphaAges(float start, float end)
{
    mLook.mAlpha.setAges(start, end);
}

// 0x8012E708
void StandardParticleRenderer::setSizeAges(float start, float end)
{
    mLook.mSize.setAges(start, end);
}

// 0x8012E718
void StandardParticleRenderer::setBlendMode(int mode)
{
    switch (mode) {
    case 0:
        mLook.mBlendMode = mode;
        break;
    case 1:
        mLook.mBlendMode = mode;
        break;
    case 2:
        mLook.mBlendMode = 2;
        break;
    case 3:
        mLook.mBlendMode = 4;
        break;
    case 4:
        mLook.mBlendMode = 3;
        break;
    case 5:
        mLook.mBlendMode = mode;
        break;
    case 6:
        mLook.mBlendMode = mode;
        break;
    }
}

// 0x8012E780
void StandardParticleRenderer::setDrawMode(int mode)
{
    mDrawMode = mode;
}

// 0x8012E788
void StandardParticleRenderer::sort(Particle* begin, Particle* end)
{
    if (mFlags & 4) {
        sortParticles(begin, end);
    }
}

// 0x8012E7BC
void StandardParticleRenderer::draw(float time, float unused, Particle* begin, Particle* end, void* arg)
{
    mLook.mSinceUpdate = time;
    drawQuads(unused, &mLook, end - begin, begin, mDrawMode, arg);
}
