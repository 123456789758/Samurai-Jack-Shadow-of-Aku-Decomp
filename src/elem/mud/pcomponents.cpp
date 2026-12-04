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

static inline void fn_80120A78_concat(Mat& r, const Mat& a, const Mat& b)
{
    PSMTX44Concat(a.mValues, b.mValues, r.mValues);
}
void setModelMatrix(const Mat& m, int a);
void fn_8015AFBC(const AABox& box, const Vec4& color, const Mat& m);  // a debug box
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
void fn_801948A8(Mat& m, const Vec& axis, float angle);   // a rotation
Vec perpendicular(const Vec& v);                            // a vector perpendicular to v
float randomFloat(float lo, float hi);                    // a random number
unsigned long randomInt(unsigned long n);               // a random number below n
int randomInt(int lo, int hi);
void transformParticle(Particle& p, const Mat& m);       // moves a particle by a matrix
void transformParticles(Particle* b, Particle* e, const Mat& m);

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec transformedPoint(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

static inline Mat fn_80120A78_sub(const Mat& a, const Mat& b)
{
    Mat r = a;
    for (int i = 0; 16 > i; i++) {
        (&(*(r.mValues + 0))[0])[i] -= (&b.mValues[0][0])[i];
    }
    return r;
}

static inline Mat fn_80120A78_add(const Mat& a, const Mat& b)
{
    Mat r = a;
    for (int i = 0; 16 > i; i++) {
        (&(*(r.mValues + 0))[0])[i] += (&b.mValues[0][0])[i];
    }
    return r;
}

static inline Vec4 operator*(const Vec4& v, float s)
{
    return Vec4(v.mX * s, v.mY * s, v.mZ * s, v.mW * s);
}

static inline Mat fn_80120A78_mul(const Mat& a, float s)
{
    Mat r;
    r.setRow(0, a.getRow(0) * s);
    r.setRow(1, a.getRow(1) * s);
    r.setRow(2, a.getRow(2) * s);
    r.setRow(3, a.getRow(3) * s);
    return r;
}

// A random number generator for std::random_shuffle
struct RandomGenerator {
    unsigned long operator()(unsigned long n) { return randomInt(n); }
};

// What the sinks kill: the particles older than an age
struct OlderThan {
    /* 0x00 */ float unk0;
    bool operator()(const Particle& p) const
    {
        if (p.mAge > unk0) {
            return 1;
        }
        return 0;
    }
};

// ... in a sphere
struct InSphereOlderThan {
    InSphereOlderThan(float a, float r2, const Vec& c) : mAge(a), mRadiusSquared(r2), mCenter(c) {}
    /* 0x00 */ float mAge;
    /* 0x04 */ float mRadiusSquared;
    /* 0x08 */ Vec mCenter;
    bool operator()(const Particle& p) const
    {
        bool in = false;
        if (p.mAge > mAge) {
            float d = (p.mPosition - mCenter).lengthSquared();
            if (d <= mRadiusSquared) {
                in = true;
            }
        }
        return in;
    }
};

// ... in a box
struct InBox {
    InBox(const Mat& m, const AABox& b) : mToBox(m), unk40(b) {}

    /* 0x00 */ Mat mToBox;  // to the box's space
    /* 0x40 */ AABox unk40;
    int operator()(const Particle& p) const
    {
        return unk40.contains(transformedPoint(mToBox, p.mPosition));
    }
};

// A matrix whose third row is a direction
static inline Vec cross(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, a.mZ * b.mX - a.mX * b.mZ, a.mX * b.mY - a.mY * b.mX);
}

static inline void setRows(Mat& m, const Vec4& a, const Vec4& b, const Vec4& c, const Vec4& d)
{
    m.setRow(0, a);
    m.setRow(1, b);
    m.setRow(2, c);
    m.setRow(3, d);
}

// 0x80120838
static void basisFromDirection(const Vec& dir, Mat& matrix)
{
    Vec zAxis = dir.normalized();
    Vec xAxis = perpendicular(zAxis).normalized();
    Vec yAxis = cross(zAxis, xAxis);
    setRows(matrix, Vec4(xAxis, 0.0f), Vec4(yAxis, 0.0f), Vec4(zAxis, 0.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f));
}

void PointEmitter::emit(void* h, void* ps)
{
    // NON-MATCHING: the original's stack frame is 0x90 bytes larger; the original copies a struct
    // field by field where ours copies words; 387 of 621 instructions differ (ours has 10 fewer),
    // starting before the call to ParticleTransform::getMatrix.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Mat prev;
    if (!mLastSystem) {
        mLastSystem = psys;
        mLastMatrix = m;
        prev = m;
    } else if (mLastSystem == psys) {
        prev = mLastMatrix;
        mLastMatrix = m;
    } else {
        prev = m;
    }
    float dt = psys->timeSinceEmission();
    int n = mRate.advance(dt);
    Particle* b;
    Particle* e;
    r->fn_80130518(n, b, e);
    if (b == e) {
        return;
    }
    int count = e - b;
    const Vec& pos = getPosition();
    float t = psys->timeSinceSimulation();
    float t0 = t - dt;
    const RandomRange& range = mSizeRange;
    if (!(range.mMin >= range.mMax)) {
        psys->mMaxParticleSize = range.mMax;
    } else {
        psys->mMaxParticleSize = range.mMin;
    }
    for (int i = 0; i < count; i++) {
        Vec p(0.0f, 0.0f, 0.0f);
        Vec v(0.0f, 0.0f, 0.0f);
        Particle& q = b[i];
        float f = (float)(i + 1) / (float)count;
        float age = f * (t - t0) + t0;
        for (unsigned int k = 0; k < 3; k++) {
            v[k] = mVelocity[k] + randomFloat(-mVelocityVariation[k], mVelocityVariation[k]);
            p[k] = randomFloat(-mOffset[k], mOffset[k]) + pos[k] - v[k] * age;
        }
        q.mPosition = p;
        q.mVelocity = v;
        q.mAge = -age;
        q.mSize = randomFloat(range.mMin, range.mMax);
        Mat d = fn_80120A78_sub(m, prev);
        Mat it = fn_80120A78_add(prev, fn_80120A78_mul(d, f));
        transformParticle(q, it);
    }
    if (mInheritedVelocity != 0.0f) {
        Vec p1 = transformedPoint(m, pos);
        Vec p0 = transformedPoint(prev, pos);
        Vec d = (p1 - p0) * (mInheritedVelocity / dt);
        for (int i = 0; i < count; i++) {
            b[i].mVelocity += d;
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
    float dt = psys->timeSinceEmission();
    int count = mRate.advance(dt);
    if (!count) {
        return;
    }
    int budget = mMaxParticles;
    const Vec& pos = getPosition();
    ParticleTransform** targets = mTargets;
    int targetCount = mTargetCount;
    fn_80121594(0.0f, particles, &budget, pos, targets, targetCount, (int)((int)floor(randomFloat(mSegments.mMin, mSegments.mMax) + 0.5)));
    Particle* end = particles->mEnd;
    Particle* first = end - (mMaxParticles - budget);
    Mat matrix;
    fn_80120A78_concat(matrix, getMatrix(), psys->getInverse());
    transformParticles(first, end, matrix);
}

// Emits a line from `from` to the middle of the targets; branches to groups of them from there
bool BurstEmitter::fn_80121594(float carry, ParticleRange* r, int* budget, const Vec& from,
                                 ParticleTransform** targets, int n, int segments)
{
    // NON-MATCHING: register allocation and spills; the original also keeps the 16-byte slot at
    // 0x28 in use through the lerp, so its tangent arrays sit 0x10 higher
    float c = carry;
    Vec sum(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < n; i++) {
        Vec p = targets[i]->getPosition();
        p = transformedPoint(targets[i]->getMatrix(), p);
        sum += p;
    }
    sum *= 1.0f / n;
    sum = transformedPoint(getInverse(), sum);
    unsigned int s;
    if (n > 1) {
        float f = randomFloat(mBranchPoint.mMin, mBranchPoint.mMax);
        s = (int)floor(f * segments + 0.5);
        sum = from + (sum - from) * f;
    } else {
        s = segments;
    }
    if (s > 0) {
        const RandomRange& jitter = mSmoothing;
        Vec p[3];  // points
        Vec t[3];  // tangents out of them
        Vec u[3];  // tangents into the next
        p[0] = from;
        p[1] = fn_80121F50(0, s, from, sum);
        u[0] = p[1] - p[0];
        t[1] = u[0];
        for (int i = 1; s > i; i++) {
            p[2] = fn_80121F50(i, s, from, sum);
            u[1] = p[2] - p[1];
            t[2] = u[1];
            float k = randomFloat(jitter.mMin, jitter.mMax);
            Vec m((t[1].mX + u[1].mX) * 0.5f, (t[1].mY + u[1].mY) * 0.5f, (t[1].mZ + u[1].mZ) * 0.5f);
            t[1] = t[1] + (m - t[1]) * k;
            u[1] = u[1] + (m - u[1]) * k;
            if (!fn_80122240(r, budget, p[0], u[0], p[1], t[1], &c)) {
                return false;
            }
            p[0] = p[1];
            p[1] = p[2];
            u[0] = u[1];
            t[1] = t[2];
        }
        p[2] = sum;
        u[1] = p[2] - p[1];
        t[2] = u[1];
        float k = randomFloat(jitter.mMin, jitter.mMax);
        Vec m((t[1].mX + u[1].mX) * 0.5f, (t[1].mY + u[1].mY) * 0.5f, (t[1].mZ + u[1].mZ) * 0.5f);
        t[1] = t[1] + (m - t[1]) * k;
        u[1] = u[1] + (m - u[1]) * k;
        if (!fn_80122240(r, budget, p[0], u[0], p[1], t[1], &c)) {
            return false;
        }
        fn_80122240(r, budget, p[1], u[1], p[2], t[2], &c);
    } else {
        Vec d = sum - from;
        fn_80122240(r, budget, from, d, sum, d, &c);
    }
    if (n > 1 && *budget > 0) {
        RandomGenerator rng;
        std::random_shuffle(targets, targets + n, rng);
        int k = (int)floor(randomFloat(mBranches.mMin, mBranches.mMax) + 0.5);
        if (k > n) {
            k = n;
        }
        int j = 0;
        int rest = segments - s;
        for (int b = 1; b < k; b++) {
            const int e = randomInt(j + 1, n - k + b + 1);
            if (!fn_80121594(c, r, budget, sum, targets + j, e - j, rest)) {
                return false;
            }
            j = e;
        }
        fn_80121594(c, r, budget, sum, targets + j, n - j, rest);
    }
    return *budget > 0;
}

static inline Quat axisRotation(const Vec& axis, float ang)  // a rotation about an axis
{
    float l = axis.lengthSquared();
    if (fabsf(l * ang) < 1.17549435e-38f) {
        return Quat(0.0f, 0.0f, 0.0f, 1.0f);
    }
    float h = ang * 0.5f;
    float s = sinf(h);
    Vec v = axis * (s * fastRsqrt(l));
    return Quat(v.mX, v.mY, v.mZ, cosf(h));
}

Vec BurstEmitter::fn_80121F50(int i, int n, const Vec& a, const Vec& b)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 89 of 188 instructions differ
    // (ours has 1 fewer), starting before the call to randomFloat.
    float j = randomFloat(mStrayAlong.mMin, mStrayAlong.mMax) * 0.5f / (float)(n + 1);
    j = randomFloat(-j, j);
    float f = (float)(i + 1) / (float)(n + 1) + j;
    Vec p = a + (b - a) * f;
    Vec d = b - a;
    float ang = randomFloat(0.0f, 6.2831855f);
    Quat q;
    q = axisRotation(d, ang);
    Vec o = perpendicular(d);
    q.rotate(o, o);
    float rr = randomFloat(mStray.mMin, mStray.mMax);
    float l = o.lengthSquared();
    if (l != 0.0f) {
        o *= fastRsqrt(l) * rr;
    }
    p += o;
    return p;
}

// Emits particles along the Hermite curve from p0 to p1, from where the last curve left off
bool BurstEmitter::fn_80122240(ParticleRange* r, int* budget, const Vec& p0, const Vec& t0,
                                 const Vec& p1, const Vec& t1, float* carry)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 197 of 296 instructions differ
    // (ours has 6 more), starting before the call to floor.
    Vec d = p1 - p0;
    float len = fastSqrt(d.lengthSquared());
    if (len == 0.0) {
        return true;
    }
    float u = *carry * (1.0f / len);
    float step = mSpacing * (1.0f / len);
    int n = (int)floor((1.0f - u) / step);
    if (n > *budget) {
        n = *budget;
    }
    Particle* b;
    Particle* e;
    r->fn_80130518(n, b, e);
    if (b == e) {
        return false;
    }
    Particle* p = b;
    Vec A = -d + -d + t0 + t1;
    Vec B = d * 3.0f - (t0 + t0) - t1;
    if (u <= 1.0f) {
        do {
            float u2 = u * u;
            float u3 = u2 * u;
            Vec pos = A * u3 + B * u2 + t0 * u + p0;
            Vec v(mVelocity.mX + randomFloat(-mVelocityVariation.mX, mVelocityVariation.mX), mVelocity.mY + randomFloat(-mVelocityVariation.mY, mVelocityVariation.mY),
                  mVelocity.mZ + randomFloat(-mVelocityVariation.mZ, mVelocityVariation.mZ));
            p->mPosition = pos;
            p->mVelocity = v;
            p->mAge = 0.0f;
            p->mSize = 1.0f;
            p++;
            if (p == e) {
                break;
            }
            u += step;
        } while (u <= 1.0f);
    }
    r->mEnd = p;
    *budget -= p - b;
    *carry = (u - 1.0f) * len;
    bool ok = false;
    if (*budget > 0) {
        ok = e - b == n;
    }
    return ok;
}

void Accelerator::affect(void* h, void* ps)
{
    // NON-MATCHING: 33 of 154 instructions differ (ours has 3 fewer), starting before the call to
    // ParticleSystem::timeSinceSimulation.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* e = r->mEnd;
    Particle* p = r->mBegin;
    if (p >= e) {
        return;
    }
    float dt = psys->timeSinceSimulation();
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Vec dir(m.mValues[2][0], m.mValues[2][1], m.mValues[2][2]);
    if (mRadius <= 0.0f) {
        dir *= mInnerStrength * dt;
        do {
            p->mVelocity += dir;
            p++;
        } while (p != e);
    } else {
        float r2 = mRadius * mRadius;
        const Vec& c = transformedPoint(m, getPosition());
        dir *= dt;
        do {
            float d2 = (p->mPosition - c).lengthSquared();
            if (d2 <= r2) {
                p->mVelocity += dir * (fastSqrt(d2) / mRadius * (mOuterStrength - mInnerStrength) + mInnerStrength);
            }
            p++;
        } while (p != e);
    }
}

void Gravity::affect(void* h, void* ps)
{
    // NON-MATCHING: 31 of 141 instructions differ (ours has 4 fewer), starting before the call to
    // ParticleSystem::timeSinceSimulation.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* e = r->mEnd;
    Particle* p = r->mBegin;
    if (p >= e) {
        return;
    }
    float dt = psys->timeSinceSimulation();
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Vec c = transformedPoint(m, getPosition());
    float k = dt * mStrength;
    if (mRadius <= 0.0f) {
        do {
            Vec d = c - p->mPosition;
            p->mVelocity += d * (k / (d.lengthSquared() + 0.001f));
            p++;
        } while (p != e);
    } else {
        float r2 = mRadius * mRadius;
        do {
            Vec d = c - p->mPosition;
            float d2 = d.lengthSquared();
            if (d2 <= r2) {
                p->mVelocity += d * (k / (d2 + 0.001f));
            }
            p++;
        } while (p != e);
    }
}

PlaneDeflector::PlaneDeflector(float bounce, float friction, const DeflectorPlane& pl)
    : mBounce(bounce), mFriction(friction)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes larger; 39 of 67 instructions differ
    // (ours has 12 fewer), starting before the call to ParticleTransform's constructor.
    Mat m;
    basisFromDirection(Vec(pl.mNormal), m);
    Vec t(pl.mNormal.mX * -pl.mDistance, pl.mNormal.mY * -pl.mDistance, pl.mNormal.mZ * -pl.mDistance);
    m.mValues[3][0] = t.mX;
    m.mValues[3][1] = t.mY;
    m.mValues[3][2] = t.mZ;
    m.mValues[3][3] = 1.0f;
    setMatrix(m);
}

static inline float dot(const Vec& a, const Vec& b)
{
    return a.mX * b.mX + a.mY * b.mY + a.mZ * b.mZ;
}

static inline float planeDistance(const Vec4& pl, const Vec& q)
{
    return dot(Vec(pl.mX, pl.mY, pl.mZ), q) + pl.mW;
}

void PlaneDeflector::affect(void* h, void* ps)
{
    // NON-MATCHING: 24 of 155 instructions differ (ours has 2 fewer), starting before the call to
    // ParticleSystem::timeSinceSimulation.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* e = r->mEnd;
    Particle* p = r->mBegin;
    if (p >= e) {
        return;
    }
    float dt = psys->timeSinceSimulation();
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Vec n(m.mValues[2][0], m.mValues[2][1], m.mValues[2][2]);
    Vec c = transformedPoint(m, getPosition());
    Vec4 plane(n, -dot(n, c));
    do {
        float vd = dot(n, p->mVelocity);
        if (vd < 0.0f) {
            if (planeDistance(plane, p->mPosition + p->mVelocity * dt) <= 0.0f) {
                Vec vn = n * vd;
                Vec t = p->mVelocity - vn;
                p->mVelocity = t * mFriction + -vn * mBounce;
            }
        }
        p++;
    } while (p != e);
}

void SphereDeflector::affect(void* h, void* ps)
{
    // NON-MATCHING: the original copies the end pointer for the loop too (r6), and its first loads
    // come in another register order
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* e = r->mEnd;
    Particle* p = r->mBegin;
    if (p >= e) {
        return;
    }
    float dt = psys->timeSinceSimulation();
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Vec c = transformedPoint(m, getPosition());
    float r2 = mRadius * mRadius;
    Particle* q = p;
    do {
        Vec d = q->mPosition + q->mVelocity * dt - c;
        float vd = dot(d, q->mVelocity);
        if (vd < 0.0f) {
            float d2 = dot(d, d);
            if (d2 <= r2) {
                d *= vd / d2;
                Vec t = q->mVelocity - d;
                q->mVelocity = t * mFriction + -d * mBounce;
            }
        }
        q++;
    } while (q != e);
}

static inline Vec rotatedVector(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    rotateVector(m, v, r);
    return r;
}

void Vortex::affect(void* h, void* ps)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; an if/else is laid out the
    // other way round; 81 of 237 instructions differ (ours has 1 fewer), starting before the call
    // to ParticleTransform::getMatrix.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* e = r->mEnd;
    Particle* p = r->mBegin;
    if (p >= e) {
        return;
    }
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Vec axis = rotatedVector(m, Vec(0.0f, 0.0f, 1.0f));
    Vec c = transformedPoint(m, getPosition());
    float dt = psys->timeSinceSimulation();
    float r2;
    if (mRadius > 0.0f) {
        r2 = mRadius * mRadius;
    } else {
        r2 = 3.4028235e38f;
    }
    for (; p != e; p++) {
        Vec d = p->mPosition - c;
        Vec rad = d - axis * dot(axis, d);
        float l2 = dot(rad, rad);
        if (l2 > 1e-06f && l2 <= r2) {
            Vec t = cross(axis, rad);
            float w = dot(p->mVelocity, t) / l2;
            d += (p->mVelocity - t * w) * dt;
            Mat rot;
            fn_801948A8(rot, axis, w * dt);
            d = rotatedVector(rot, d);
            p->mVelocity = rotatedVector(rot, p->mVelocity);
            p->mPosition = c + d - p->mVelocity * dt;
        }
    }
}

void Sink::kill(void* h, void* ps)
{
    // NON-MATCHING: 10 of 180 instructions differ, starting before the call to find_if.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* b = r->mBegin;
    Particle* e = r->mEnd;
    Particle* ne;
    if (mRadius <= 0.0f) {
        OlderThan pr;
        pr.unk0 = mMaxAge;
        ne = std::remove_if(b, e, pr);
    } else {
        Mat m;
        fn_80120A78_concat(m, getMatrix(), psys->getInverse());
        Vec c = transformedPoint(m, getPosition());
        ne = std::remove_if(b, e, InSphereOlderThan(mMaxAge, mRadius * mRadius, c));
    }
    int k = e - ne;
    mKilledLast = k;
    mKilledTotal += k;
    r->mEnd = ne;
}

void BoxSink::kill(void* h, void* ps)
{
    // NON-MATCHING: 8 of 239 instructions differ (ours has 1 more), starting before the call to
    // ParticleTransform::getMatrix.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Particle* b = r->mBegin;
    Particle* e = r->mEnd;
    Mat m;
    fn_80120A78_concat(m, psys->getMatrix(), getInverse());
    AABox box(mSize * -0.5f, mSize * 0.5f);
    Particle* ne = std::remove_if(b, e, InBox(m, box));
    int k = e - ne;
    mKilledLast = k;
    mKilledTotal += k;
    r->mEnd = ne;
}

void BodyEmitter::emit(void* h, void* ps)
{
    // NON-MATCHING: the original's stack frame is 0xc0 bytes larger; an if/else is laid out the
    // other way round; 430 of 674 instructions differ (ours has 8 fewer), starting before the call
    // to ParticleTransform::getMatrix.
    ParticleRange* r = (ParticleRange*)h;
    ParticleSystem* psys = (ParticleSystem*)ps;
    Mat m;
    fn_80120A78_concat(m, getMatrix(), psys->getInverse());
    Mat prev;
    if (!mLastSystem) {
        mLastSystem = psys;
        mLastMatrix = m;
        prev = m;
    } else if (mLastSystem == psys) {
        prev = mLastMatrix;
        mLastMatrix = m;
    } else {
        prev = m;
    }
    float dt = psys->timeSinceEmission();
    int n = mRate.advance(dt);
    int nb = mSkeleton->getBoneCount();
    Particle* b;
    Particle* e;
    r->fn_80130518(n, b, e);
    if (b == e) {
        return;
    }
    int count = e - b;
    const Vec& pos = getPosition();
    int base = mSkeleton->getFirstBone();
    int idx = mNextBone;
    float t = psys->timeSinceSimulation();
    float t0 = t - dt;
    const RandomRange& range = mSizeRange;
    psys->mMaxParticleSize = range.mMin >= range.mMax ? range.mMin : range.mMax;
    for (int i = 0; i < count; i++) {
        if (idx >= nb) {
            idx = 0;
        }
        Vec p(0.0f, 0.0f, 0.0f);
        Vec v(0.0f, 0.0f, 0.0f);
        Particle& q = b[i];
        float f = (float)(i + 1) / (float)count;
        float age = f * (t - t0) + t0;
        Mat bm;
        mSkeleton->getBoneMatrix(idx + base, bm);
        p = transformedPoint(bm, p);
        for (int k = 0; k < 3; k++) {
            v[k] = mVelocity[k] + randomFloat(-mVelocityVariation[k], mVelocityVariation[k]);
            p[k] = p[k] + randomFloat(-mOffset[k], mOffset[k]) - v[k] * age;
        }
        q.mPosition = p;
        q.mVelocity = v;
        q.mAge = -age;
        q.mSize = randomFloat(range.mMin, range.mMax);
        Mat d = fn_80120A78_sub(m, prev);
        Mat it = fn_80120A78_add(prev, fn_80120A78_mul(d, f));
        transformParticle(q, it);
        idx++;
    }
    mNextBone = idx;
    if (mInheritedVelocity != 0.0f) {
        Vec p1 = transformedPoint(m, pos);
        Vec p0 = transformedPoint(prev, pos);
        Vec d = (p1 - p0) * (mInheritedVelocity / dt);
        for (int i = 0; i < count; i++) {
            b[i].mVelocity += d;
        }
    }
}

// 0x80125A08
void PointEmitter::debugDraw(const void* color)
{
    ParticleComponent::debugDraw(color);
    setModelMatrix(getMatrix(), 0);
    fn_8015AFBC(AABox(-mOffset, mOffset), Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_identity);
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
    float dt = ((ParticleSystem*)system)->timeSinceSimulation();
    Particle* end = particles->mEnd;
    for (Particle* particle = particles->mBegin; particle != end; particle++) {
        particle->mPosition += particle->mVelocity * dt;
        particle->mAge += dt;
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
    fn_8015AFBC(AABox(mSize * -0.5f, mSize * 0.5f), *(const Vec4*)color, g_identity);
}

// 0x80125E58
void BodyEmitter::debugDraw(const void* color)
{
    ParticleComponent::debugDraw(color);
    setModelMatrix(getMatrix(), 0);
    fn_8015AFBC(AABox(-mOffset, mOffset), Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_identity);
}
