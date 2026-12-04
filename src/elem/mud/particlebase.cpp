#line 2 "c:/ad/jack/src/elem/mud/particlebase.cpp"
// The file name is made up (the original's isn't known).
// The base of the particle system's components: a matrix (with its inverse kept on demand) and a
// position; and a point component that draws a small cross. The names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include "elem/bent/box.h"
#include "elem/mud/particlebase.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
void setModelMatrix(const Mat& m, int a);
void invertMatrix(const Mat& in, Mat& out);  // inverse
int matricesEqual(const Mat& a, const Mat& b);  // equal
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
void transformPoint4(const Mat& m, const Vec& in, Vec4& out);
void drawLine(const Vec& a, const Vec& b, const Vec4& color);  // a debug line
void drawDebugBox(const AABox& box, const Vec4& color, const Mat& matrix);  // a debug box

// A point and a direction
static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)  // transforms a point
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

static inline Vec rotatedVector(const Mat& matrix, const Vec& vec)  // rotates a vector
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

struct Particle {
    /* 0x00 */ Vec mPosition;
    /* 0x0C */ char unkC[0x4];
    /* 0x10 */ Vec mVelocity;
    /* 0x1C */ char unk1C[0x14];
};

// 0x8011FDF4
ParticleTransform::ParticleTransform()
{
    mMatrix = g_identity;
    mInverse = g_identity;
    Vec& position = mPosition;
    position.mX = 0.0f;
    position.mY = 0.0f;
    position.mZ = 0.0f;
    mInverseDirty = 0;
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

// 0x8011FF08
void ParticleComponent::debugDraw(const void* color)
{
    setModelMatrix(mMatrix, 0);
    Vec extent(0.05f, 0.05f, 0.05f);
    drawDebugBox(AABox(mPosition - extent, mPosition + extent), *(const Vec4*)color, g_identity);
    drawLine(mPosition, mPosition + Vec(0.5f, 0.0f, 0.0f), Vec4(1.0f, 0.0f, 0.0f, 1.0f));
    drawLine(mPosition, mPosition + Vec(0.0f, 0.5f, 0.0f), Vec4(0.0f, 1.0f, 0.0f, 1.0f));
    drawLine(mPosition, mPosition + Vec(0.0f, 0.0f, 0.5f), Vec4(0.0f, 0.0f, 1.0f, 1.0f));
}

// 0x80120234
void ParticleComponent::affect(void* range, void* system)
{
}

// 0x80120238
void ParticleComponent::emit(void* range, void* system)
{
}

// 0x8012023C
void ParticleComponent::kill(void* range, void* system)
{
}

// 0x80120240
int ParticleComponent::affects()
{
    return 0;
}

// 0x80120248
int ParticleComponent::emits()
{
    return 0;
}

// 0x80120250
int ParticleComponent::kills()
{
    return 0;
}

// 0x80120258
int ParticleComponent::getPriority()
{
    return 0;
}

// 0x80120260
void ParticleComponent::setEnabled(int on)
{
    mEnabled = on;
}

// 0x80120268
int ParticleComponent::isEnabled()
{
    return mEnabled;
}

void transformParticle(Particle& particle, const Mat& matrix);

// 0x80120270
void transformParticles(Particle* begin, Particle* end, const Mat& matrix)
{
    for (Particle* particle = begin; particle != end; particle++) {
        transformParticle(*particle, matrix);
    }
}

// 0x801202C0
void transformParticle(Particle& particle, const Mat& matrix)
{
    particle.mPosition = transformedPoint(matrix, particle.mPosition);
    particle.mVelocity = rotatedVector(matrix, particle.mVelocity);
}

// 0x80120374
void ParticleTransform::setPosition(const Vec& pos)
{
    mPosition = pos;
}

// 0x80120394
const Vec& ParticleTransform::getPosition()
{
    return mPosition;
}

// 0x8012039C
void ParticleTransform::setMatrix(const Mat& matrix)
{
    if (mInverseDirty) {
        mMatrix = matrix;
    } else {
        if (matricesEqual(mMatrix, matrix) != 1) {
            mMatrix = matrix;
            mInverseDirty = 1;
        }
    }
}

// 0x801204C4
const Mat& ParticleTransform::getMatrix()
{
    return mMatrix;
}

// 0x801204C8
const Mat& ParticleTransform::getInverse()
{
    if (mInverseDirty) {
        mInverse = mMatrix;
        invertMatrix(mInverse, mInverse);
        mInverseDirty = 0;
    }
    return mInverse;
}

// 0x8012057C
void ParticleTransform::translate(const Vec& offset)
{
    if (offset != Vec(0.0f, 0.0f, 0.0f)) {
        mMatrix.mValues[3][0] += offset.mX;
        mMatrix.mValues[3][1] += offset.mY;
        mMatrix.mValues[3][2] += offset.mZ;
        mInverseDirty = 1;
    }
}

// 0x80120610
void ParticleTransform::translateLocal(const Vec& offset)
{
    if (offset != Vec(0.0f, 0.0f, 0.0f)) {
        transformPoint4(mMatrix, offset, *(Vec4*)mMatrix.mValues[3]);
        mInverseDirty = 1;
    }
}

// 0x8012069C
void ParticleTransform::rotateLocal(const Quat& rotation)
{
    if (rotation != Quat(0.0f, 0.0f, 0.0f, 1.0f)) {
        Mat matrix;
        rotation.toMatrix(matrix);
        PSMTX44Concat(mMatrix.mValues, matrix.mValues, mMatrix.mValues);
        mInverseDirty = 1;
    }
}

// 0x80120754
void ParticleTransform::rotate(const Quat& rotation)
{
    if (rotation != Quat(0.0f, 0.0f, 0.0f, 1.0f)) {
        Mat matrix;
        rotation.toMatrix(matrix);
        PSMTX44Concat(matrix.mValues, mMatrix.mValues, mMatrix.mValues);
        mInverseDirty = 1;
    }
}
