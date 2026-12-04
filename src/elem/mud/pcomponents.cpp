#pragma implementation "pcomponents.h"
#line 2 "c:/ad/jack/src/elem/mud/pcomponents.cpp"
// The particle system's components. The emitters spread the particles of a frame over the time
// since the last one, moving them along with the emitter's matrix (interpolated from the last
// frame's). The names are made up.
#include "elem/macros.h"
#include <new>
#include <algorithm>
#include "elem/mud/pcomponents.h"
#include "elem/mud/particlesystem.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

static inline void matConcat(Mat& result, const Mat& left, const Mat& right)
{
    PSMTX44Concat(left.mValues, right.mValues, result.mValues);
}
void setModelMatrix(const Mat& matrix, int arg);
void drawDebugBox(const AABox& box, const Vec4& color, const Mat& matrix);  // a debug box
void rotateVector(const Mat& matrix, const Vec& in, Vec& out);  // rotates a vector
void makeAxisRotation(Mat& matrix, const Vec& axis, float angle);   // a rotation
Vec perpendicular(const Vec& vec);                            // a vector perpendicular to v
float randomFloat(float low, float high);                    // a random number
unsigned long randomInt(unsigned long count);               // a random number below n
int randomInt(int low, int high);
void transformParticle(Particle& particle, const Mat& matrix);       // moves a particle by a matrix
void transformParticles(Particle* begin, Particle* end, const Mat& matrix);

static inline Vec operator+(const Vec& left, const Vec& right)
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline Vec operator-(const Vec& left, const Vec& right)
{
    return Vec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)  // transformed
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

static inline Mat vecSub(const Mat& left, const Mat& right)
{
    Mat result = left;
    for (int i = 0; 16 > i; i++) {
        (&(*(result.mValues + 0))[0])[i] -= (&right.mValues[0][0])[i];
    }
    return result;
}

static inline Mat vecAdd(const Mat& left, const Mat& right)
{
    Mat result = left;
    for (int i = 0; 16 > i; i++) {
        (&(*(result.mValues + 0))[0])[i] += (&right.mValues[0][0])[i];
    }
    return result;
}

static inline Vec4 operator*(const Vec4& vec, float scale)
{
    return Vec4(vec.mX * scale, vec.mY * scale, vec.mZ * scale, vec.mW * scale);
}

static inline Mat vecMul(const Mat& matrix, float scale)
{
    Mat result;
    result.setRow(0, matrix.getRow(0) * scale);
    result.setRow(1, matrix.getRow(1) * scale);
    result.setRow(2, matrix.getRow(2) * scale);
    result.setRow(3, matrix.getRow(3) * scale);
    return result;
}

// A random number generator for std::random_shuffle
struct RandomGenerator {
    unsigned long operator()(unsigned long count) { return randomInt(count); }
};

// What the sinks kill: the particles older than an age
struct OlderThan {
    /* 0x00 */ float mAge;
    bool operator()(const Particle& particle) const
    {
        if (particle.mAge > mAge) {
            return 1;
        }
        return 0;
    }
};

// ... in a sphere
struct InSphereOlderThan {
    InSphereOlderThan(float age, float radiusSq, const Vec& center) : mAge(age), mRadiusSquared(radiusSq), mCenter(center) {}
    /* 0x00 */ float mAge;
    /* 0x04 */ float mRadiusSquared;
    /* 0x08 */ Vec mCenter;
    bool operator()(const Particle& particle) const
    {
        bool in = false;
        if (particle.mAge > mAge) {
            float distSq = (particle.mPosition - mCenter).lengthSquared();
            if (distSq <= mRadiusSquared) {
                in = true;
            }
        }
        return in;
    }
};

// ... in a box
struct InBox {
    InBox(const Mat& toBox, const AABox& box) : mToBox(toBox), mBox(box) {}

    /* 0x00 */ Mat mToBox;  // to the box's space
    /* 0x40 */ AABox mBox;
    int operator()(const Particle& particle) const
    {
        return mBox.contains(transformedPoint(mToBox, particle.mPosition));
    }
};

// A matrix whose third row is a direction
static inline Vec cross(const Vec& left, const Vec& right)  // cross product
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ, left.mX * right.mY - left.mY * right.mX);
}

static inline void setRows(Mat& matrix, const Vec4& row0, const Vec4& row1, const Vec4& row2, const Vec4& row3)
{
    matrix.setRow(0, row0);
    matrix.setRow(1, row1);
    matrix.setRow(2, row2);
    matrix.setRow(3, row3);
}

// 0x80120838
static void basisFromDirection(const Vec& dir, Mat& matrix)
{
    Vec zAxis = dir.normalized();
    Vec xAxis = perpendicular(zAxis).normalized();
    Vec yAxis = cross(zAxis, xAxis);
    setRows(matrix, Vec4(xAxis, 0.0f), Vec4(yAxis, 0.0f), Vec4(zAxis, 0.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f));
}

// 0x80120A78
void PointEmitter::emit(void* range, void* system)
{
    // NON-MATCHING: the original's stack frame is 0x90 bytes larger; the original copies a struct
    // field by field where ours copies words; 387 of 621 instructions differ (ours has 10 fewer),
    // starting before the call to ParticleTransform::getMatrix.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Mat prev;
    if (!mLastSystem) {
        mLastSystem = psys;
        mLastMatrix = matrix;
        prev = matrix;
    } else if (mLastSystem == psys) {
        prev = mLastMatrix;
        mLastMatrix = matrix;
    } else {
        prev = matrix;
    }
    float timeStep = psys->timeSinceEmission();
    int wanted = mRate.advance(timeStep);
    Particle* begin;
    Particle* end;
    particles->allocate(wanted, begin, end);
    if (begin == end) {
        return;
    }
    int count = end - begin;
    const Vec& pos = getPosition();
    float now = psys->timeSinceSimulation();
    float then = now - timeStep;
    const RandomRange& sizeRange = mSizeRange;
    if (!(sizeRange.mMin >= sizeRange.mMax)) {
        psys->mMaxParticleSize = sizeRange.mMax;
    } else {
        psys->mMaxParticleSize = sizeRange.mMin;
    }
    for (int i = 0; i < count; i++) {
        Vec point(0.0f, 0.0f, 0.0f);
        Vec vel(0.0f, 0.0f, 0.0f);
        Particle& particle = begin[i];
        float frac = (float)(i + 1) / (float)count;
        float age = frac * (now - then) + then;
        for (unsigned int axis = 0; axis < 3; axis++) {
            vel[axis] = mVelocity[axis] + randomFloat(-mVelocityVariation[axis], mVelocityVariation[axis]);
            point[axis] = randomFloat(-mOffset[axis], mOffset[axis]) + pos[axis] - vel[axis] * age;
        }
        particle.mPosition = point;
        particle.mVelocity = vel;
        particle.mAge = -age;
        particle.mSize = randomFloat(sizeRange.mMin, sizeRange.mMax);
        Mat delta = vecSub(matrix, prev);
        Mat between = vecAdd(prev, vecMul(delta, frac));
        transformParticle(particle, between);
    }
    if (mInheritedVelocity != 0.0f) {
        Vec newPos = transformedPoint(matrix, pos);
        Vec oldPos = transformedPoint(prev, pos);
        Vec delta = (newPos - oldPos) * (mInheritedVelocity / timeStep);
        for (int i = 0; i < count; i++) {
            begin[i].mVelocity += delta;
        }
    }
}

// 0x8012142C
void BurstEmitter::emit(void* range, void* system)
{
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    if (mTargetCount <= 0) {
        return;
    }
    float timeStep = psys->timeSinceEmission();
    int count = mRate.advance(timeStep);
    if (!count) {
        return;
    }
    int budget = mMaxParticles;
    const Vec& pos = getPosition();
    ParticleTransform** targets = mTargets;
    int targetCount = mTargetCount;
    emitBranchingLine(0.0f, particles, &budget, pos, targets, targetCount, (int)((int)floor(randomFloat(mSegments.mMin, mSegments.mMax) + 0.5)));
    Particle* end = particles->mEnd;
    Particle* first = end - (mMaxParticles - budget);
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    transformParticles(first, end, matrix);
}

// 0x80121594
// Emits a line from `from` to the middle of the targets; branches to groups of them from there
bool BurstEmitter::emitBranchingLine(float carry, ParticleRange* particles, int* budget, const Vec& from,
                                 ParticleTransform** targets, int count, int segments)
{
    // NON-MATCHING: register allocation and spills; the original also keeps the 16-byte slot at
    // 0x28 in use through the lerp, so its tangent arrays sit 0x10 higher
    float left = carry;
    Vec sum(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < count; i++) {
        Vec target = targets[i]->getPosition();
        target = transformedPoint(targets[i]->getMatrix(), target);
        sum += target;
    }
    sum *= 1.0f / count;
    sum = transformedPoint(getInverse(), sum);
    unsigned int segs;
    if (count > 1) {
        float frac = randomFloat(mBranchPoint.mMin, mBranchPoint.mMax);
        segs = (int)floor(frac * segments + 0.5);
        sum = from + (sum - from) * frac;
    } else {
        segs = segments;
    }
    if (segs > 0) {
        const RandomRange& jitter = mSmoothing;
        Vec points[3];  // points
        Vec tangentsOut[3];  // tangents out of them
        Vec tangentsIn[3];  // tangents into the next
        points[0] = from;
        points[1] = linePoint(0, segs, from, sum);
        tangentsIn[0] = points[1] - points[0];
        tangentsOut[1] = tangentsIn[0];
        for (int i = 1; segs > i; i++) {
            points[2] = linePoint(i, segs, from, sum);
            tangentsIn[1] = points[2] - points[1];
            tangentsOut[2] = tangentsIn[1];
            float smooth = randomFloat(jitter.mMin, jitter.mMax);
            Vec mid((tangentsOut[1].mX + tangentsIn[1].mX) * 0.5f, (tangentsOut[1].mY + tangentsIn[1].mY) * 0.5f, (tangentsOut[1].mZ + tangentsIn[1].mZ) * 0.5f);
            tangentsOut[1] = tangentsOut[1] + (mid - tangentsOut[1]) * smooth;
            tangentsIn[1] = tangentsIn[1] + (mid - tangentsIn[1]) * smooth;
            if (!emitHermiteLine(particles, budget, points[0], tangentsIn[0], points[1], tangentsOut[1], &left)) {
                return false;
            }
            points[0] = points[1];
            points[1] = points[2];
            tangentsIn[0] = tangentsIn[1];
            tangentsOut[1] = tangentsOut[2];
        }
        points[2] = sum;
        tangentsIn[1] = points[2] - points[1];
        tangentsOut[2] = tangentsIn[1];
        float smooth = randomFloat(jitter.mMin, jitter.mMax);
        Vec mid((tangentsOut[1].mX + tangentsIn[1].mX) * 0.5f, (tangentsOut[1].mY + tangentsIn[1].mY) * 0.5f, (tangentsOut[1].mZ + tangentsIn[1].mZ) * 0.5f);
        tangentsOut[1] = tangentsOut[1] + (mid - tangentsOut[1]) * smooth;
        tangentsIn[1] = tangentsIn[1] + (mid - tangentsIn[1]) * smooth;
        if (!emitHermiteLine(particles, budget, points[0], tangentsIn[0], points[1], tangentsOut[1], &left)) {
            return false;
        }
        emitHermiteLine(particles, budget, points[1], tangentsIn[1], points[2], tangentsOut[2], &left);
    } else {
        Vec delta = sum - from;
        emitHermiteLine(particles, budget, from, delta, sum, delta, &left);
    }
    if (count > 1 && *budget > 0) {
        RandomGenerator rng;
        std::random_shuffle(targets, targets + count, rng);
        int branches = (int)floor(randomFloat(mBranches.mMin, mBranches.mMax) + 0.5);
        if (branches > count) {
            branches = count;
        }
        int first = 0;
        int rest = segments - segs;
        for (int branch = 1; branch < branches; branch++) {
            const int next = randomInt(first + 1, count - branches + branch + 1);
            if (!emitBranchingLine(left, particles, budget, sum, targets + first, next - first, rest)) {
                return false;
            }
            first = next;
        }
        emitBranchingLine(left, particles, budget, sum, targets + first, count - first, rest);
    }
    return *budget > 0;
}

static inline Quat axisRotation(const Vec& axis, float angle)  // a rotation about an axis
{
    float lengthSq = axis.lengthSquared();
    if (fabsf(lengthSq * angle) < 1.17549435e-38f) {
        return Quat(0.0f, 0.0f, 0.0f, 1.0f);
    }
    float half = angle * 0.5f;
    float sine = sinf(half);
    Vec vec = axis * (sine * fastRsqrt(lengthSq));
    return Quat(vec.mX, vec.mY, vec.mZ, cosf(half));
}

// 0x80121F50
Vec BurstEmitter::linePoint(int i, int count, const Vec& from, const Vec& to)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 89 of 188 instructions differ
    // (ours has 1 fewer), starting before the call to randomFloat.
    float stray = randomFloat(mStrayAlong.mMin, mStrayAlong.mMax) * 0.5f / (float)(count + 1);
    stray = randomFloat(-stray, stray);
    float frac = (float)(i + 1) / (float)(count + 1) + stray;
    Vec point = from + (to - from) * frac;
    Vec dir = to - from;
    float angle = randomFloat(0.0f, 6.2831855f);
    Quat rot;
    rot = axisRotation(dir, angle);
    Vec offset = perpendicular(dir);
    rot.rotate(offset, offset);
    float dist = randomFloat(mStray.mMin, mStray.mMax);
    float lengthSq = offset.lengthSquared();
    if (lengthSq != 0.0f) {
        offset *= fastRsqrt(lengthSq) * dist;
    }
    point += offset;
    return point;
}

// 0x80122240
// Emits particles along the Hermite curve from p0 to p1, from where the last curve left off
bool BurstEmitter::emitHermiteLine(ParticleRange* particles, int* budget, const Vec& from, const Vec& fromTangent,
                                 const Vec& to, const Vec& toTangent, float* carry)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 197 of 296 instructions differ
    // (ours has 6 more), starting before the call to floor.
    Vec delta = to - from;
    float len = fastSqrt(delta.lengthSquared());
    if (len == 0.0) {
        return true;
    }
    float param = *carry * (1.0f / len);
    float step = mSpacing * (1.0f / len);
    int count = (int)floor((1.0f - param) / step);
    if (count > *budget) {
        count = *budget;
    }
    Particle* begin;
    Particle* end;
    particles->allocate(count, begin, end);
    if (begin == end) {
        return false;
    }
    Particle* particle = begin;
    Vec cubic = -delta + -delta + fromTangent + toTangent;
    Vec quadratic = delta * 3.0f - (fromTangent + fromTangent) - toTangent;
    if (param <= 1.0f) {
        do {
            float paramSq = param * param;
            float paramCubed = paramSq * param;
            Vec pos = cubic * paramCubed + quadratic * paramSq + fromTangent * param + from;
            Vec vel(mVelocity.mX + randomFloat(-mVelocityVariation.mX, mVelocityVariation.mX), mVelocity.mY + randomFloat(-mVelocityVariation.mY, mVelocityVariation.mY),
                  mVelocity.mZ + randomFloat(-mVelocityVariation.mZ, mVelocityVariation.mZ));
            particle->mPosition = pos;
            particle->mVelocity = vel;
            particle->mAge = 0.0f;
            particle->mSize = 1.0f;
            particle++;
            if (particle == end) {
                break;
            }
            param += step;
        } while (param <= 1.0f);
    }
    particles->mEnd = particle;
    *budget -= particle - begin;
    *carry = (param - 1.0f) * len;
    bool full = false;
    if (*budget > 0) {
        full = end - begin == count;
    }
    return full;
}

// 0x801226C8
void Accelerator::affect(void* range, void* system)
{
    // NON-MATCHING: 33 of 154 instructions differ (ours has 3 fewer), starting before the call to
    // ParticleSystem::timeSinceSimulation.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* end = particles->mEnd;
    Particle* particle = particles->mBegin;
    if (particle >= end) {
        return;
    }
    float timeStep = psys->timeSinceSimulation();
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Vec dir(matrix.mValues[2][0], matrix.mValues[2][1], matrix.mValues[2][2]);
    if (mRadius <= 0.0f) {
        dir *= mInnerStrength * timeStep;
        do {
            particle->mVelocity += dir;
            particle++;
        } while (particle != end);
    } else {
        float radiusSq = mRadius * mRadius;
        const Vec& center = transformedPoint(matrix, getPosition());
        dir *= timeStep;
        do {
            float distSq = (particle->mPosition - center).lengthSquared();
            if (distSq <= radiusSq) {
                particle->mVelocity += dir * (fastSqrt(distSq) / mRadius * (mOuterStrength - mInnerStrength) + mInnerStrength);
            }
            particle++;
        } while (particle != end);
    }
}

// 0x80122930
void Gravity::affect(void* range, void* system)
{
    // NON-MATCHING: 31 of 141 instructions differ (ours has 4 fewer), starting before the call to
    // ParticleSystem::timeSinceSimulation.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* end = particles->mEnd;
    Particle* particle = particles->mBegin;
    if (particle >= end) {
        return;
    }
    float timeStep = psys->timeSinceSimulation();
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Vec center = transformedPoint(matrix, getPosition());
    float pull = timeStep * mStrength;
    if (mRadius <= 0.0f) {
        do {
            Vec delta = center - particle->mPosition;
            particle->mVelocity += delta * (pull / (delta.lengthSquared() + 0.001f));
            particle++;
        } while (particle != end);
    } else {
        float radiusSq = mRadius * mRadius;
        do {
            Vec delta = center - particle->mPosition;
            float distSq = delta.lengthSquared();
            if (distSq <= radiusSq) {
                particle->mVelocity += delta * (pull / (distSq + 0.001f));
            }
            particle++;
        } while (particle != end);
    }
}

// 0x80122B64
PlaneDeflector::PlaneDeflector(float bounce, float friction, const DeflectorPlane& plane)
    : mBounce(bounce), mFriction(friction)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes larger; 39 of 67 instructions differ
    // (ours has 12 fewer), starting before the call to ParticleTransform's constructor.
    Mat matrix;
    basisFromDirection(Vec(plane.mNormal), matrix);
    Vec origin(plane.mNormal.mX * -plane.mDistance, plane.mNormal.mY * -plane.mDistance, plane.mNormal.mZ * -plane.mDistance);
    matrix.mValues[3][0] = origin.mX;
    matrix.mValues[3][1] = origin.mY;
    matrix.mValues[3][2] = origin.mZ;
    matrix.mValues[3][3] = 1.0f;
    setMatrix(matrix);
}

static inline float dot(const Vec& left, const Vec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

static inline float planeDistance(const Vec4& plane, const Vec& point)
{
    return dot(Vec(plane.mX, plane.mY, plane.mZ), point) + plane.mW;
}

// 0x80122C70
void PlaneDeflector::affect(void* range, void* system)
{
    // NON-MATCHING: 24 of 155 instructions differ (ours has 2 fewer), starting before the call to
    // ParticleSystem::timeSinceSimulation.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* end = particles->mEnd;
    Particle* particle = particles->mBegin;
    if (particle >= end) {
        return;
    }
    float timeStep = psys->timeSinceSimulation();
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Vec normal(matrix.mValues[2][0], matrix.mValues[2][1], matrix.mValues[2][2]);
    Vec center = transformedPoint(matrix, getPosition());
    Vec4 plane(normal, -dot(normal, center));
    do {
        float speedIn = dot(normal, particle->mVelocity);
        if (speedIn < 0.0f) {
            if (planeDistance(plane, particle->mPosition + particle->mVelocity * timeStep) <= 0.0f) {
                Vec normalVel = normal * speedIn;
                Vec tangentVel = particle->mVelocity - normalVel;
                particle->mVelocity = tangentVel * mFriction + -normalVel * mBounce;
            }
        }
        particle++;
    } while (particle != end);
}

// 0x80122EDC
void SphereDeflector::affect(void* range, void* system)
{
    // NON-MATCHING: the original copies the end pointer for the loop too (r6), and its first loads
    // come in another register order
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* end = particles->mEnd;
    Particle* first = particles->mBegin;
    if (first >= end) {
        return;
    }
    float timeStep = psys->timeSinceSimulation();
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Vec center = transformedPoint(matrix, getPosition());
    float radiusSq = mRadius * mRadius;
    Particle* particle = first;
    do {
        Vec delta = particle->mPosition + particle->mVelocity * timeStep - center;
        float speedIn = dot(delta, particle->mVelocity);
        if (speedIn < 0.0f) {
            float distSq = dot(delta, delta);
            if (distSq <= radiusSq) {
                delta *= speedIn / distSq;
                Vec tangentVel = particle->mVelocity - delta;
                particle->mVelocity = tangentVel * mFriction + -delta * mBounce;
            }
        }
        particle++;
    } while (particle != end);
}

static inline Vec rotatedVector(const Mat& matrix, const Vec& vec)  // rotated
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

// 0x80123118
void Vortex::affect(void* range, void* system)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; an if/else is laid out the
    // other way round; 81 of 237 instructions differ (ours has 1 fewer), starting before the call
    // to ParticleTransform::getMatrix.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* end = particles->mEnd;
    Particle* particle = particles->mBegin;
    if (particle >= end) {
        return;
    }
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Vec axis = rotatedVector(matrix, Vec(0.0f, 0.0f, 1.0f));
    Vec center = transformedPoint(matrix, getPosition());
    float timeStep = psys->timeSinceSimulation();
    float radiusSq;
    if (mRadius > 0.0f) {
        radiusSq = mRadius * mRadius;
    } else {
        radiusSq = 3.4028235e38f;
    }
    for (; particle != end; particle++) {
        Vec delta = particle->mPosition - center;
        Vec radial = delta - axis * dot(axis, delta);
        float radialSq = dot(radial, radial);
        if (radialSq > 1e-06f && radialSq <= radiusSq) {
            Vec tangent = cross(axis, radial);
            float spin = dot(particle->mVelocity, tangent) / radialSq;
            delta += (particle->mVelocity - tangent * spin) * timeStep;
            Mat rot;
            makeAxisRotation(rot, axis, spin * timeStep);
            delta = rotatedVector(rot, delta);
            particle->mVelocity = rotatedVector(rot, particle->mVelocity);
            particle->mPosition = center + delta - particle->mVelocity * timeStep;
        }
    }
}

// 0x801234CC
void Sink::kill(void* range, void* system)
{
    // NON-MATCHING: 10 of 180 instructions differ, starting before the call to find_if.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* begin = particles->mBegin;
    Particle* end = particles->mEnd;
    Particle* newEnd;
    if (mRadius <= 0.0f) {
        OlderThan older;
        older.mAge = mMaxAge;
        newEnd = std::remove_if(begin, end, older);
    } else {
        Mat matrix;
        matConcat(matrix, getMatrix(), psys->getInverse());
        Vec center = transformedPoint(matrix, getPosition());
        newEnd = std::remove_if(begin, end, InSphereOlderThan(mMaxAge, mRadius * mRadius, center));
    }
    int killed = end - newEnd;
    mKilledLast = killed;
    mKilledTotal += killed;
    particles->mEnd = newEnd;
}

// 0x8012379C
void BoxSink::kill(void* range, void* system)
{
    // NON-MATCHING: 8 of 239 instructions differ (ours has 1 more), starting before the call to
    // ParticleTransform::getMatrix.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Particle* begin = particles->mBegin;
    Particle* end = particles->mEnd;
    Mat matrix;
    matConcat(matrix, psys->getMatrix(), getInverse());
    AABox box(mSize * -0.5f, mSize * 0.5f);
    Particle* newEnd = std::remove_if(begin, end, InBox(matrix, box));
    int killed = end - newEnd;
    mKilledLast = killed;
    mKilledTotal += killed;
    particles->mEnd = newEnd;
}

// 0x80123B54
void BodyEmitter::emit(void* range, void* system)
{
    // NON-MATCHING: the original's stack frame is 0xc0 bytes larger; an if/else is laid out the
    // other way round; 430 of 674 instructions differ (ours has 8 fewer), starting before the call
    // to ParticleTransform::getMatrix.
    ParticleRange* particles = (ParticleRange*)range;
    ParticleSystem* psys = (ParticleSystem*)system;
    Mat matrix;
    matConcat(matrix, getMatrix(), psys->getInverse());
    Mat prev;
    if (!mLastSystem) {
        mLastSystem = psys;
        mLastMatrix = matrix;
        prev = matrix;
    } else if (mLastSystem == psys) {
        prev = mLastMatrix;
        mLastMatrix = matrix;
    } else {
        prev = matrix;
    }
    float timeStep = psys->timeSinceEmission();
    int wanted = mRate.advance(timeStep);
    int bones = mSkeleton->getBoneCount();
    Particle* begin;
    Particle* end;
    particles->allocate(wanted, begin, end);
    if (begin == end) {
        return;
    }
    int count = end - begin;
    const Vec& pos = getPosition();
    int base = mSkeleton->getFirstBone();
    int bone = mNextBone;
    float now = psys->timeSinceSimulation();
    float then = now - timeStep;
    const RandomRange& sizeRange = mSizeRange;
    psys->mMaxParticleSize = sizeRange.mMin >= sizeRange.mMax ? sizeRange.mMin : sizeRange.mMax;
    for (int i = 0; i < count; i++) {
        if (bone >= bones) {
            bone = 0;
        }
        Vec point(0.0f, 0.0f, 0.0f);
        Vec vel(0.0f, 0.0f, 0.0f);
        Particle& particle = begin[i];
        float frac = (float)(i + 1) / (float)count;
        float age = frac * (now - then) + then;
        Mat boneMatrix;
        mSkeleton->getBoneMatrix(bone + base, boneMatrix);
        point = transformedPoint(boneMatrix, point);
        for (int axis = 0; axis < 3; axis++) {
            vel[axis] = mVelocity[axis] + randomFloat(-mVelocityVariation[axis], mVelocityVariation[axis]);
            point[axis] = point[axis] + randomFloat(-mOffset[axis], mOffset[axis]) - vel[axis] * age;
        }
        particle.mPosition = point;
        particle.mVelocity = vel;
        particle.mAge = -age;
        particle.mSize = randomFloat(sizeRange.mMin, sizeRange.mMax);
        Mat delta = vecSub(matrix, prev);
        Mat between = vecAdd(prev, vecMul(delta, frac));
        transformParticle(particle, between);
        bone++;
    }
    mNextBone = bone;
    if (mInheritedVelocity != 0.0f) {
        Vec newPos = transformedPoint(matrix, pos);
        Vec oldPos = transformedPoint(prev, pos);
        Vec delta = (newPos - oldPos) * (mInheritedVelocity / timeStep);
        for (int i = 0; i < count; i++) {
            begin[i].mVelocity += delta;
        }
    }
}

// 0x80125A08
void PointEmitter::debugDraw(const void* color)
{
    ParticleComponent::debugDraw(color);
    setModelMatrix(getMatrix(), 0);
    drawDebugBox(AABox(-mOffset, mOffset), Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_identity);
}

// 0x80125AC8
int BurstEmitter::reserveTargets(int count)
{
    if (count > 0) {
        mTargets = new ParticleTransform*[count];
        if (!mTargets) {
            return 0;
        }
        mTargetCapacity = count;
        mTargetCount = 0;
    }
    return 1;
}

// 0x80125B24
void BurstEmitter::addTarget(ParticleTransform* target)
{
    mTargets[mTargetCount] = target;
    mTargetCount++;
}

// 0x80125B44
void NullComponent::affect(void* range, void* system)
{
    ParticleRange* particles = (ParticleRange*)range;
    float timeStep = ((ParticleSystem*)system)->timeSinceSimulation();
    Particle* end = particles->mEnd;
    for (Particle* particle = particles->mBegin; particle != end; particle++) {
        particle->mPosition += particle->mVelocity * timeStep;
        particle->mAge += timeStep;
    }
}

// 0x80125BF8
Accelerator::Accelerator(float strength) : mInnerStrength(strength), mOuterStrength(strength), mRadius(0.0f)
{
}

// 0x80125C5C
Accelerator::Accelerator(const Vec& direction) : mRadius(0.0f)
{
    Mat matrix;
    basisFromDirection(direction, matrix);
    setMatrix(matrix);
    float length = fastSqrt(direction.lengthSquared());
    mInnerStrength = mOuterStrength = length;
}

// 0x80125D0C
Gravity::Gravity(float strength, const Vec& pos) : mStrength(strength), mRadius(0.0f)
{
    translate(pos);
}

// 0x80125D7C
void BoxSink::debugDraw(const void* color)
{
    ParticleComponent::debugDraw(color);
    setModelMatrix(getMatrix(), 0);
    drawDebugBox(AABox(mSize * -0.5f, mSize * 0.5f), *(const Vec4*)color, g_identity);
}

// 0x80125E58
void BodyEmitter::debugDraw(const void* color)
{
    ParticleComponent::debugDraw(color);
    setModelMatrix(getMatrix(), 0);
    drawDebugBox(AABox(-mOffset, mOffset), Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_identity);
}
