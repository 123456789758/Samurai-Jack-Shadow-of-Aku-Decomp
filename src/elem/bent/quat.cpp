#line 2 "c:/ad/jack/src/elem/bent/quat.cpp"
// The file name is made up (the original's isn't known).
// Quaternions (products, conversion from and to matrices, powers, interpolation, packing into 32
// bits) and matrix inverses. Built without automatic inlining (cflags_game_O2): the functions are
// in source order.
#include <new>
#include <math.h>

#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"

// Shared constants (the reciprocal square root uses 0.5 and 3)
float g_floatHalf = 0.5f;
float g_floatOne = 1.0f;
float g_floatTwo = 2.0f;
float g_floatThree = 3.0f;
float g_floatFour = 4.0f;
float g_floatEight = 8.0f;
float g_float16 = 16.0f;
float g_float32 = 32.0f;
float g_float64 = 64.0f;
float g_float128 = 128.0f;
float g_float256 = 256.0f;
float g_float512 = 512.0f;
float g_float1024 = 1024.0f;
float g_float2048 = 2048.0f;
float g_float4096 = 4096.0f;
float g_float8192 = 8192.0f;
float g_float16384 = 16384.0f;
float g_float32768 = 32768.0f;
float g_float65536 = 65536.0f;
int g_useDosPaths = 0;  // 8.3 file names (elem/bent/filepath.cpp)
int lbl_803BF344 = 0;
int lbl_803BF348 = 0;
int lbl_803BF34C = 0;

static int s_nextAxis[3] = {1, 2, 0};
static int s_prevAxis[3] = {2, 0, 1};
static int lbl_802B1638[34] = {0};

void rotateVector(const Mat& m, const Vec& in, Vec& out);  // elem/bent/vecmath.cpp

static inline float reciprocalSqrt(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    estimate = -(estimate * estimate * value - g_floatThree) * (estimate * g_floatHalf);
    return estimate;
}

static inline float squareRoot(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float estimateSq = estimate * estimate;
    float half = estimate * g_floatHalf;
    estimate = -(estimateSq * value - g_floatThree) * half;
    float result = value * estimate;
    asm("fsel %0,%0,%0,%1" : "+f"(result) : "f"(value));
    return result;
}


// 0x8018D6C8
// How far along the line from start to end it crosses the plane
float intersectFraction(const Vec4& plane, const Vec& start, const Vec& end)
{
    float startDist = plane.mX * start.mX + plane.mY * start.mY + plane.mZ * start.mZ;
    float endDist = plane.mX * end.mX + plane.mY * end.mY + plane.mZ * end.mZ;
    return (-plane.mW - startDist) / (endDist - startDist);
}

// 0x8018D71C
Quat& Quat::operator*=(const Quat& other)
{
    float newX = mX * other.mW + mY * other.mZ - mZ * other.mY + mW * other.mX;
    float newY = -mX * other.mZ + mY * other.mW + mZ * other.mX + mW * other.mY;
    float newZ = mX * other.mY - mY * other.mX + mZ * other.mW + mW * other.mZ;
    float newW = -mX * other.mX - mY * other.mY - mZ * other.mZ + mW * other.mW;
    mX = newX;
    mY = newY;
    mZ = newZ;
    mW = newW;
    return *this;
}

// 0x8018D7A0
Quat operator*(const Quat& first, const Quat& second)
{
    return Quat(first.mX * second.mW + first.mY * second.mZ - first.mZ * second.mY + first.mW * second.mX,
                -first.mX * second.mZ + first.mY * second.mW + first.mZ * second.mX + first.mW * second.mY,
                first.mX * second.mY - first.mY * second.mX + first.mZ * second.mW + first.mW * second.mZ,
                -first.mX * second.mX - first.mY * second.mY - first.mZ * second.mZ + first.mW * second.mW);
}

static inline float element(const Mat& matrix, int row, int column)
{
    return matrix.mValues[row][column];
}

// 0x8018D824
void Quat::setFromMatrix(const Mat& rotation)
{
    float trace = element(rotation, 0, 0) + element(rotation, 1, 1) + element(rotation, 2, 2);
    if (trace > 0.0f) {
        float root = squareRoot(trace + 1.0f);
        float factor = 0.5f / root;
        mX = (element(rotation, 1, 2) - element(rotation, 2, 1)) * factor;
        mY = (element(rotation, 2, 0) - element(rotation, 0, 2)) * factor;
        mZ = (element(rotation, 0, 1) - element(rotation, 1, 0)) * factor;
        mW = root * 0.5f;
    } else {
        int major = 0;
        int minor1 = 1;
        int minor2 = 2;
        if (element(rotation, 1, 1) > element(rotation, 0, 0)) {
            major = 1;
            minor1 = 2;
            minor2 = 0;
        }
        if (element(rotation, 2, 2) > element(rotation, major, major)) {
            major = 2;
            minor1 = 0;
            minor2 = 1;
        }
        float root = squareRoot(element(rotation, major, major) - element(rotation, minor1, minor1) - element(rotation, minor2, minor2) + 1.0f);
        float factor = 0.5f / root;
        (*this)[major] = root * 0.5f;
        (*this)[minor1] = (element(rotation, major, minor1) + element(rotation, minor1, major)) * factor;
        (*this)[minor2] = (element(rotation, major, minor2) + element(rotation, minor2, major)) * factor;
        mW = (element(rotation, minor1, minor2) - element(rotation, minor2, minor1)) * factor;
    }
}

// 0x8018D9FC
// The same with a uniform scale in the matrix
void Quat::setFromScaledMatrix(const Mat& rotation)
{
    Vec row(element(rotation, 0, 0), element(rotation, 0, 1), element(rotation, 0, 2));
    float scale = 1.0f / squareRoot(row.lengthSquared());
    float trace = (element(rotation, 0, 0) + element(rotation, 1, 1) + element(rotation, 2, 2)) * scale;
    if (trace > 0.0f) {
        float root = squareRoot(trace + 1.0f);
        float factor = scale * 0.5f / root;
        mX = (element(rotation, 1, 2) - element(rotation, 2, 1)) * factor;
        mY = (element(rotation, 2, 0) - element(rotation, 0, 2)) * factor;
        mZ = (element(rotation, 0, 1) - element(rotation, 1, 0)) * factor;
        mW = root * 0.5f;
    } else {
        int major = 0;
        int minor1 = 1;
        int minor2 = 2;
        if (element(rotation, 1, 1) > element(rotation, 0, 0)) {
            major = 1;
            minor1 = 2;
            minor2 = 0;
        }
        if (element(rotation, 2, 2) > element(rotation, major, major)) {
            major = 2;
            minor1 = 0;
            minor2 = 1;
        }
        float root = squareRoot((element(rotation, major, major) - element(rotation, minor1, minor1) - element(rotation, minor2, minor2)) * scale + 1.0f);
        float factor = scale * 0.5f / root;
        (*this)[major] = root * 0.5f;
        (*this)[minor1] = (element(rotation, major, minor1) + element(rotation, minor1, major)) * factor;
        (*this)[minor2] = (element(rotation, major, minor2) + element(rotation, minor2, major)) * factor;
        mW = (element(rotation, minor1, minor2) - element(rotation, minor2, minor1)) * factor;
    }
}

// 0x8018DC18
void Quat::toMatrix(Mat& out) const
{
    float x2 = mX + mX;
    float y2 = mY + mY;
    float z2 = mZ + mZ;
    float wx = x2 * mW;
    float wy = y2 * mW;
    float wz = z2 * mW;
    float xx = x2 * mX;
    float xy = y2 * mX;
    float xz = z2 * mX;
    float yy = y2 * mY;
    float yz = z2 * mY;
    float zz = z2 * mZ;
    out.mValues[0][0] = 1.0f - (yy + zz);
    out.mValues[0][1] = xy + wz;
    out.mValues[0][2] = xz - wy;
    out.mValues[1][0] = xy - wz;
    out.mValues[1][1] = 1.0f - (xx + zz);
    out.mValues[1][2] = yz + wx;
    out.mValues[2][0] = xz + wy;
    out.mValues[2][1] = yz - wx;
    out.mValues[2][2] = 1.0f - (xx + yy);
    out.mValues[3][0] = 0.0f;
    out.mValues[3][1] = 0.0f;
    out.mValues[3][2] = 0.0f;
    out.mValues[0][3] = 0.0f;
    out.mValues[1][3] = 0.0f;
    out.mValues[2][3] = 0.0f;
    out.mValues[3][3] = 1.0f;
}

// 0x8018DCDC
// One axis of the rotation
Vec Quat::axisOf(int i) const
{
    // NON-MATCHING: register allocation and the order of the table loads
    int prev = s_prevAxis[i];
    int next = s_nextAxis[i];
    Vec axis;
    float prev2 = (*this)[prev] + (*this)[prev];
    float next2 = (*this)[next] + (*this)[next];
    (&axis.mX)[i] = 1.0f - ((prev2 * (*this)[prev]) + (next2 * (*this)[next]));
    (*((&axis.mX) + next)) = mW * prev2 + next2 * (*this)[i];
    (&axis.mX)[prev] = (*this)[i] * prev2 - next2 * mW;
    return axis;
}

static inline float clampBetween(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

static inline float wrapBetween(float value, float low, float high)  // into [low, high)
{
    float range = high - low;
    float result = fmodf(value - low, range);
    if (result < 0.0f) {
        result += range;
    }
    return result + low;
}

// 0x8018DD74
// The rotation with its angle scaled
Quat Quat::scaleAngle(float factor) const
{
    float angle = factor * wrapBetween(acosf(clampBetween(mW, -1.0f, 1.0f)) * 2.0f, -3.1415927f, 3.1415927f);
    Quat result;
    Vec axis(mX, mY, mZ);
    Quat& resultRef = result;
    float lengthSq = axis.lengthSquared();
    if (fabsf(lengthSq * angle) < 1.1754944e-38f) {
        resultRef.set(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float halfAngle = angle * 0.5f;
        float sine = sinf(halfAngle);
        Vec axisPart = axis * (sine * reciprocalSqrt(lengthSq));
        resultRef.set(axisPart, cosf(halfAngle));
    }
    return result;
}

static inline void normalizeInPlace(Vec& vec)
{
    float lengthSq = vec.lengthSquared();
    if (lengthSq != 0.0f) {
        float scale = fastRsqrt(lengthSq);
        vec.mX *= scale;
        vec.mY *= scale;
        vec.mZ *= scale;
    }
}

static inline Vec sum(const Vec& first, const Vec& second)
{
    return Vec(first.mX + second.mX, first.mY + second.mY, first.mZ + second.mZ);
}

static inline Vec crossProduct(const Vec& first, const Vec& second)
{
    return Vec(first.mY * second.mZ - first.mZ * second.mY, first.mZ * second.mX - first.mX * second.mZ, first.mX * second.mY - first.mY * second.mX);
}

// The shortest rotation from first halfway to second
static inline Quat halfwayRotation(const Vec& first, const Vec& second)
{
    Vec from(first);
    normalizeInPlace(from);
    Vec to(second);
    normalizeInPlace(to);
    Vec halfway = sum(from, to).normalized();
    Vec axis = crossProduct(from, halfway);
    Quat result;
    result.set(axis, from.mX * halfway.mX + from.mY * halfway.mY + from.mZ * halfway.mZ);
    return result;
}

// 0x8018DF30
// Interpolates the swing (the rotation of an axis) and the twist about it separately
Quat interpolateSwingTwist(const Quat& from, const Quat& to, int axis, float frac)
{
    // NON-MATCHING: register allocation: the stack slot of the first normalized axis is kept in a register
    Vec fromAxis = from.axisOf(axis);
    Vec toAxis = to.axisOf(axis);
    Quat swing = halfwayRotation(fromAxis, toAxis);
    Quat twist = (from * swing).inverse() * to;
    return twist.scaleAngle(frac) * from * swing.scaleAngle(frac);
}

// 0x8018E230
Quat interpolateSwingTwistAbout(const Quat& from, const Quat& to, const Vec& axis, float frac)
{
    // NON-MATCHING: as interpolateSwingTwist
    Vec fromAxis;
    from.rotate(axis, fromAxis);
    Vec toAxis;
    to.rotate(axis, toAxis);
    Quat swing = halfwayRotation(fromAxis, toAxis);
    Quat twist = (from * swing).inverse() * to;
    return twist.scaleAngle(frac) * from * swing.scaleAngle(frac);
}

// second, or its negation if that is closer to first
static inline Quat sameHemisphere(const Quat& first, const Quat& second)
{
    if (first.mX * second.mX + first.mY * second.mY + first.mZ * second.mZ + first.mW * second.mW >= 0.0f) {
        return second;
    }
    return Quat(-second.mX, -second.mY, -second.mZ, -second.mW);
}

// 0x8018E558
// Normalized linear interpolation
Quat nlerp(const Quat& from, const Quat& to, float frac)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 63 of 103 instructions differ
    // (ours has 9 fewer).
    Quat near = sameHemisphere(from, to);
    Quat delta(near.mX - from.mX, near.mY - from.mY, near.mZ - from.mZ, near.mW - from.mW);
    Quat step(delta.mX * frac, delta.mY * frac, delta.mZ * frac, delta.mW * frac);
    Quat result(step.mX + from.mX, from.mY + step.mY, step.mZ + from.mZ, from.mW + step.mW);
    float norm = fastRsqrt(result.lengthSquared());
    if (result.mW < 0.0f) {
        norm = -norm;
    }
    return Quat(result.mX * norm, result.mY * norm, result.mZ * norm, result.mW * norm);
}

// 0x8018E6F4
// Spherical linear interpolation
Quat slerp(const Quat& from, const Quat& to, float frac)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; 98 of 142 instructions differ
    // (ours has 5 fewer), starting before the call to acosf.
    Quat start = from;
    Quat end = to;
    float cosine = (start.mW * end.mW) + ((start.mY * end.mY) + (start.mX * end.mX) + start.mZ * end.mZ);
    if (cosine < 0.0f) {
        start = Quat(-start.mX, -start.mY, -start.mZ, -start.mW);
        cosine = -cosine;
    }
    if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    float sine = squareRoot(1.0f - cosine * cosine);
    float angle = acosf(cosine);
    if (sine < 0.001f) {
        return end;
    }
    float invSine = 1.0f / sine;
    float startWeight = sinf((1.0f - frac) * angle) * invSine;
    float endWeight = sinf(frac * angle) * invSine;
    Quat startPart(start.mX * startWeight, start.mY * startWeight, start.mZ * startWeight, start.mW * startWeight);
    Quat endPart(end.mX * endWeight, end.mY * endWeight, end.mZ * endWeight, end.mW * endWeight);
    return Quat(startPart.mX + endPart.mX, startPart.mY + endPart.mY, startPart.mZ + endPart.mZ, startPart.mW + endPart.mW);
}

inline void Quat::toRotationInline(Mat& matrix) const
{
    float x2 = mX + mX;
    float y2 = mY + mY;
    float z2 = mZ + mZ;
    float wx = x2 * mW;
    float wy = y2 * mW;
    float wz = z2 * mW;
    float xx = x2 * mX;
    float xy = y2 * mX;
    float xz = z2 * mX;
    float yy = y2 * mY;
    float yz = z2 * mY;
    float zz = z2 * mZ;
    matrix.mValues[0][0] = 1.0f - (yy + zz);
    matrix.mValues[0][1] = xy + wz;
    matrix.mValues[0][2] = xz - wy;
    matrix.mValues[1][0] = xy - wz;
    matrix.mValues[1][1] = 1.0f - (xx + zz);
    matrix.mValues[1][2] = yz + wx;
    matrix.mValues[2][0] = xz + wy;
    matrix.mValues[2][1] = yz - wx;
    matrix.mValues[2][2] = 1.0f - (xx + yy);
}

static inline Vec rotated(const Mat& matrix, const Vec& in)
{
    Vec result;
    rotateVector(matrix, in, result);
    return result;
}

// 0x8018E92C
void Quat::rotate(const Vec& in, Vec& out) const
{
    Mat matrix;
    toRotationInline(matrix);
    out = rotated(matrix, in);
}

// 0x8018EA34
// Packed as the index of the largest component (2 bits) and the other three (10 bits each)
unsigned long Quat::packQuat() const
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 38 of 107 instructions differ
    // (ours has 7 fewer), starting before the call to floor.
    int idx0 = 0;
    int idx1 = 1;
    int idx2 = 2;
    int big = 3;
    if (fabsf(mX) > fabsf(mW)) {
        big = 0;
        idx0 = 1;
        idx1 = 2;
        idx2 = 3;
    }
    if (fabsf(mY) > fabsf((*this)[big])) {
        idx0 = 0;
        big = 1;
        idx1 = 2;
        idx2 = 3;
    }
    if (fabsf(mZ) > fabsf((*this)[big])) {
        idx0 = 0;
        idx1 = 1;
        big = 2;
        idx2 = 3;
    }
    float scale = 1.0f / (*this)[big];
    Quat scaled(mX * scale, mY * scale, mZ * scale, mW * scale);
    int packed0 = (int)floor(scaled[idx0] * 511.0f + 0.5) + 511;
    int packed1 = (int)floor(scaled[idx1] * 511.0f + 0.5) + 511;
    int packed2 = (int)floor(scaled[idx2] * 511.0f + 0.5) + 511;
    return (big << 30) | (packed0 << 20) | (packed1 << 10) | packed2;
}

// 0x8018EBE0
void Quat::unpackQuat(unsigned long packed)
{
    // NON-MATCHING: 50 of 95 instructions differ.
    int big = packed >> 30;
    int idx0 = big > 0 ? 0 : 1;
    int idx1 = big > 1 ? 1 : 2;
    int idx2 = big > 2 ? 2 : 3;
    Quat result;
    result[idx0] = (float)(int)(((packed >> 20) & 0x3FF) - 511);
    result[idx1] = (float)(int)(((packed >> 10) & 0x3FF) - 511);
    result[idx2] = (float)(int)((packed & 0x3FF) - 511);
    result[big] = 511.0f;
    float norm = fastRsqrt(result.lengthSquared());
    if (result.mW < 0.0f) {
        norm = -norm;
    }
    result.mX *= norm;
    result.mY *= norm;
    result.mZ *= norm;
    result.mW *= norm;
    *this = result;
}

// 0x8018ED5C
// Only the 3x3 part
void Quat::toRotation(Mat& out) const
{
    toRotationInline(out);
}

// 0x8018EDFC
// With a translation
void Quat::toTransform(const Vec& position, Mat& out) const
{
    float x2 = mX + mX;
    float y2 = mY + mY;
    float z2 = mZ + mZ;
    float wx = x2 * mW;
    float wy = y2 * mW;
    float wz = z2 * mW;
    float xx = x2 * mX;
    float xy = y2 * mX;
    float xz = z2 * mX;
    float yy = y2 * mY;
    float yz = z2 * mY;
    float zz = z2 * mZ;
    out.mValues[0][0] = 1.0f - (yy + zz);
    out.mValues[0][1] = xy + wz;
    out.mValues[0][2] = xz - wy;
    out.mValues[0][3] = 0.0f;
    out.mValues[1][0] = xy - wz;
    out.mValues[1][1] = 1.0f - (xx + zz);
    out.mValues[1][2] = yz + wx;
    out.mValues[1][3] = 0.0f;
    out.mValues[2][0] = xz + wy;
    out.mValues[2][1] = yz - wx;
    out.mValues[2][2] = 1.0f - (xx + yy);
    out.mValues[2][3] = 0.0f;
    out.mValues[3][0] = position.mX;
    out.mValues[3][1] = position.mY;
    out.mValues[3][2] = position.mZ;
    out.mValues[3][3] = 1.0f;
}

// 0x8018EECC
// The rows of its matrix
Vec Quat::getXAxis() const
{
    float z2 = mZ + mZ;
    float y2 = mY + mY;
    return Vec(1.0f - (y2 * mY + z2 * mZ), z2 * mW + y2 * mX, z2 * mX - y2 * mW);
}

// 0x8018EF1C
Vec Quat::getYAxis() const
{
    float x2 = mX + mX;
    float z2 = mZ + mZ;
    float wx = x2 * mW;
    float wz = z2 * mW;
    float xx = x2 * mX;
    float xy = x2 * mY;
    float yz = z2 * mY;
    float zz = z2 * mZ;
    return Vec(xy - wz, 1.0f - (xx + zz), yz + wx);
}

// 0x8018EF6C
Vec Quat::getZAxis() const
{
    float x2 = mX + mX;
    float y2 = mY + mY;
    float wx = x2 * mW;
    float wy = y2 * mW;
    float xx = x2 * mX;
    float xz = x2 * mZ;
    float yz = y2 * mZ;
    float yy = y2 * mY;
    return Vec(xz + wy, yz - wx, 1.0f - (xx + yy));
}

// 0x8018EFBC
// Limits the rotation to maxAngle
void Quat::clampAngle(float maxAngle)
{
    if (mW < 0.0f) {
        mX = -mX;
        mY = -mY;
        mZ = -mZ;
        mW = -mW;
    }
    float minCos = cosf(maxAngle * 0.5f);
    if (mW < minCos) {
        float scale = squareRoot((1.0f - minCos * minCos) / (mX * mX + mY * mY + mZ * mZ));
        mW = minCos;
        mX *= scale;
        mY *= scale;
        mZ *= scale;
    }
}

// 0x8018F0B0
float angleBetween(const Quat& first, const Quat& second)
{
    Quat delta = first * second.inverse();
    float half = fabsf(acosf(delta.mW));
    return half + half;
}

// 0x8018F144
// The inverse of a 4x4 matrix
void invertMatrix(const Mat& in, Mat& out)
{
    // Cramer's rule (Intel's SSE inverse, read from the matrix itself: in[i][j] is the transposed
    // source element); the result goes through a local, so out may be in
    const float* mat = &in.mValues[0][0];
    float* res = &out.mValues[0][0];
    float tmp[12];
    float dst[16];
    tmp[0] = mat[10] * mat[15];
    tmp[1] = mat[14] * mat[11];
    tmp[2] = mat[6] * mat[15];
    tmp[3] = mat[14] * mat[7];
    tmp[4] = mat[6] * mat[11];
    tmp[5] = mat[10] * mat[7];
    tmp[6] = mat[2] * mat[15];
    tmp[7] = mat[14] * mat[3];
    tmp[8] = mat[2] * mat[11];
    tmp[9] = mat[10] * mat[3];
    tmp[10] = mat[2] * mat[7];
    tmp[11] = mat[6] * mat[3];
    dst[0] = tmp[0] * mat[5] + tmp[3] * mat[9] + tmp[4] * mat[13];
    dst[0] -= tmp[1] * mat[5] + tmp[2] * mat[9] + tmp[5] * mat[13];
    dst[1] = tmp[1] * mat[1] + tmp[6] * mat[9] + tmp[9] * mat[13];
    dst[1] -= tmp[0] * mat[1] + tmp[7] * mat[9] + tmp[8] * mat[13];
    dst[2] = tmp[2] * mat[1] + tmp[7] * mat[5] + tmp[10] * mat[13];
    dst[2] -= tmp[3] * mat[1] + tmp[6] * mat[5] + tmp[11] * mat[13];
    dst[3] = tmp[5] * mat[1] + tmp[8] * mat[5] + tmp[11] * mat[9];
    dst[3] -= tmp[4] * mat[1] + tmp[9] * mat[5] + tmp[10] * mat[9];
    dst[4] = tmp[1] * mat[4] + tmp[2] * mat[8] + tmp[5] * mat[12];
    dst[4] -= tmp[0] * mat[4] + tmp[3] * mat[8] + tmp[4] * mat[12];
    dst[5] = tmp[0] * mat[0] + tmp[7] * mat[8] + tmp[8] * mat[12];
    dst[5] -= tmp[1] * mat[0] + tmp[6] * mat[8] + tmp[9] * mat[12];
    dst[6] = tmp[3] * mat[0] + tmp[6] * mat[4] + tmp[11] * mat[12];
    dst[6] -= tmp[2] * mat[0] + tmp[7] * mat[4] + tmp[10] * mat[12];
    dst[7] = tmp[4] * mat[0] + tmp[9] * mat[4] + tmp[10] * mat[8];
    dst[7] -= tmp[5] * mat[0] + tmp[8] * mat[4] + tmp[11] * mat[8];
    tmp[0] = mat[8] * mat[13];
    tmp[1] = mat[12] * mat[9];
    tmp[2] = mat[4] * mat[13];
    tmp[3] = mat[12] * mat[5];
    tmp[4] = mat[4] * mat[9];
    tmp[5] = mat[8] * mat[5];
    tmp[6] = mat[0] * mat[13];
    tmp[7] = mat[12] * mat[1];
    tmp[8] = mat[0] * mat[9];
    tmp[9] = mat[8] * mat[1];
    tmp[10] = mat[0] * mat[5];
    tmp[11] = mat[4] * mat[1];
    dst[8] = tmp[0] * mat[7] + tmp[3] * mat[11] + tmp[4] * mat[15];
    dst[8] -= tmp[1] * mat[7] + tmp[2] * mat[11] + tmp[5] * mat[15];
    dst[9] = tmp[1] * mat[3] + tmp[6] * mat[11] + tmp[9] * mat[15];
    dst[9] -= tmp[0] * mat[3] + tmp[7] * mat[11] + tmp[8] * mat[15];
    dst[10] = tmp[2] * mat[3] + tmp[7] * mat[7] + tmp[10] * mat[15];
    dst[10] -= tmp[3] * mat[3] + tmp[6] * mat[7] + tmp[11] * mat[15];
    dst[11] = tmp[5] * mat[3] + tmp[8] * mat[7] + tmp[11] * mat[11];
    dst[11] -= tmp[4] * mat[3] + tmp[9] * mat[7] + tmp[10] * mat[11];
    dst[12] = tmp[2] * mat[10] + tmp[5] * mat[14] + tmp[1] * mat[6];
    dst[12] -= tmp[4] * mat[14] + tmp[0] * mat[6] + tmp[3] * mat[10];
    dst[13] = tmp[8] * mat[14] + tmp[0] * mat[2] + tmp[7] * mat[10];
    dst[13] -= tmp[6] * mat[10] + tmp[9] * mat[14] + tmp[1] * mat[2];
    dst[14] = tmp[6] * mat[6] + tmp[11] * mat[14] + tmp[3] * mat[2];
    dst[14] -= tmp[10] * mat[14] + tmp[2] * mat[2] + tmp[7] * mat[6];
    dst[15] = tmp[10] * mat[10] + tmp[4] * mat[2] + tmp[9] * mat[6];
    dst[15] -= tmp[8] * mat[6] + tmp[11] * mat[10] + tmp[5] * mat[2];
    float det = mat[0] * dst[0] + mat[4] * dst[1] + mat[8] * dst[2] + mat[12] * dst[3];
    det = 1.0f / det;
    for (int j = 0; j < 16; j++) {
        res[j] = dst[j] * det;
    }
}

// 0x8018F5CC
// Inverse of an affine matrix
void invertAffine(const Mat& matrix, Mat& out)
{
    // NON-MATCHING: register allocation (the same instructions; the original also computes m20 * m31
    // before m10 * m31)
    float m00 = matrix.mValues[0][0];
    float m01 = matrix.mValues[0][1];
    float m02 = matrix.mValues[0][2];
    float m10 = matrix.mValues[1][0];
    float m11 = matrix.mValues[1][1];
    float m12 = matrix.mValues[1][2];
    float m20 = matrix.mValues[2][0];
    float m21 = matrix.mValues[2][1];
    float m22 = matrix.mValues[2][2];
    float m30 = matrix.mValues[3][0];
    float m31 = matrix.mValues[3][1];
    float m32 = matrix.mValues[3][2];
    float c00 = m22 * m11 - m21 * m12;
    float c01 = m02 * m21 - m22 * m01;
    float c02 = m01 * m12 - m02 * m11;
    float det = 1.0f / (m00 * c00 + m10 * c01 + m20 * c02);
    out.mValues[3][3] = 1.0f;
    out.mValues[2][3] = 0.0f;
    out.mValues[0][3] = 0.0f;
    out.mValues[1][3] = 0.0f;
    out.mValues[0][0] = c00 * det;
    out.mValues[0][1] = c01 * det;
    out.mValues[0][2] = c02 * det;
    out.mValues[1][0] = (m12 * m20 - m10 * m22) * det;
    out.mValues[1][1] = (m22 * m00 - m02 * m20) * det;
    out.mValues[1][2] = (m10 * m02 - m12 * m00) * det;
    out.mValues[2][0] = (m10 * m21 - m20 * m11) * det;
    out.mValues[2][1] = (m20 * m01 - m00 * m21) * det;
    out.mValues[2][2] = (m00 * m11 - m10 * m01) * det;
    out.mValues[3][0] = ((m10 * m31 * m22 + m20 * m11 * m32 + m12 * (m30 * m21)) -
                      (m10 * m21 * m32 + m20 * m31 * m12 + m30 * m11 * m22)) *
                     det;
    out.mValues[3][1] = ((m00 * m21 * m32 + m20 * m31 * m02 + m30 * m01 * m22) -
                      (m00 * m31 * m22 + m20 * m01 * m32 + m30 * m21 * m02)) *
                     det;
    out.mValues[3][2] = ((m00 * m31 * m12 + m10 * m01 * m32 + m30 * m11 * m02) -
                      (m00 * m11 * m32 + m10 * m31 * m02 + m12 * (m30 * m01))) *
                     det;
}
