#line 2 "c:/ad/jack/src/elem/bent/md5.cpp"
// The file name is made up (the original's isn't known).
// Vector operator nodes (two input vectors, one output) and MD5 (elem/bent/md5.h).
#include <new>
#include <math.h>
#include <string.h>

#include "elem/bent/vecmath.h"
#include "elem/bent/md5.h"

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

static inline float dotProduct(const Vec& first, const Vec& second)
{
    return (first.mZ * second.mZ) + (first.mX * second.mX + first.mY * second.mY);
}

static inline Vec operator+(const Vec& first, const Vec& second)
{
    return Vec(first.mX + second.mX, first.mY + second.mY, first.mZ + second.mZ);
}

static inline Vec operator-(const Vec& first, const Vec& second)
{
    return Vec(first.mX - second.mX, first.mY - second.mY, first.mZ - second.mZ);
}

static inline Vec operator*(const Vec& first, const Vec& second)  // per component
{
    return Vec(first.mX * second.mX, first.mY * second.mY, first.mZ * second.mZ);
}

static inline Vec crossProduct(const Vec& first, const Vec& second)
{
    return Vec(first.mY * second.mZ - first.mZ * second.mY, first.mZ * second.mX - first.mX * second.mZ, second.mY * first.mX - first.mY * second.mX);
}

static inline float distanceSquared(const Vec& first, const Vec& second)
{
    float deltaX = first.mX - second.mX;
    float deltaY = first.mY - second.mY;
    float deltaZ = first.mZ - second.mZ;
    return deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
}

static inline int isNotFinite(float value)  // infinite or NaN (its exponent is all ones)
{
    if ((int)((*(unsigned long*)&value & 0x7F800000) + 0x80800000) < 0) {
        return 0;
    }
    return 1;
}

// 0x8018A2F8
// Applies operator *op (see getVectorOpName) to in[0] and in[1]; then zeroes the infinite and NaN
// components of out[0..n). NON-MATCHING: 219 of 590 instructions differ (ours has 1 more), starting
// before the call to powf.
void evaluateExpression(const int* ops, const Vec* in, int unused, Vec* out, int count)
{
    int i;
    switch (*ops) {
    case 0:
        *out = in[0] + in[1];
        break;
    case 1:
        *out = in[0] - in[1];
        break;
    case 2:
        *out = in[0] * in[1];
        break;
    case 3:
        for (i = 0; i < 3; i++) {
            (*out)[i] = in[0][i] / in[1][i];
        }
        break;
    case 4:
        for (i = 0; i < 3; i++) {
            (*out)[i] = powf(in[0][i], in[1][i]);
        }
        break;
    case 5:
        for (i = 0; i < 3; i++) {
            (*out)[i] = 1.0f / in[0][i];
        }
        break;
    case 6:
        for (i = 0; i < 3; i++) {
            (*out)[i] = fastRsqrt(in[0][i]);
        }
        break;
    case 7:
        for (i = 0; i < 3; i++) {
            (*out)[i] = squareRoot(in[0][i]);
        }
        break;
    case 8:
        for (i = 0; i < 3; i++) {
            (*out)[i] = sinf(in[0][i]);
        }
        break;
    case 9:
        for (i = 0; i < 3; i++) {
            (*out)[i] = cosf(in[0][i]);
        }
        break;
    case 10:
        for (i = 0; i < 3; i++) {
            (*out)[i] = tanf(in[0][i]);
        }
        break;
    case 11:
        for (i = 0; i < 3; i++) {
            (*out)[i] = asinf(in[0][i]);
        }
        break;
    case 12:
        for (i = 0; i < 3; i++) {
            (*out)[i] = acosf(in[0][i]);
        }
        break;
    case 13:
        for (i = 0; i < 3; i++) {
            (*out)[i] = atanf(in[0][i]);
        }
        break;
    case 14:
        for (i = 0; i < 3; i++) {
            (*out)[i] = atan2f(in[0][i], in[1][i]);
        }
        break;
    case 15:
        (*out)[0] = dotProduct(in[0], in[1]);
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 16:
        *out = crossProduct(in[0], in[1]);
        break;
    case 17:
        (*out)[0] = squareRoot(in[0].lengthSquared());
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 18:
        (*out)[0] = in[0].lengthSquared();
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 19:
        *out = in[0].normalized();
        break;
    case 20:
        (*out)[0] = squareRoot(distanceSquared(in[0], in[1]));
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 21:
        (*out)[0] = distanceSquared(in[0], in[1]);
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 22: {
        float length = squareRoot(in[0].lengthSquared() * in[1].lengthSquared());
        (*out)[0] = acosf(dotProduct(in[0], in[1]) / length);
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    }
    case 23: {
        float length = in[0].lengthSquared();
        (*out)[0] = asinf(fastRsqrt(length) * in[0][2]);
        (*out)[1] = 0.0f;
        (*out)[2] = atan2f(-in[0][0], in[0][1]);
        break;
    }
    case 24: {
        Vec delta = in[1] - in[0];
        float length = delta.lengthSquared();
        (*out)[0] = asinf(fastRsqrt(length) * delta.mZ);
        (*out)[1] = 0.0f;
        (*out)[2] = atan2f(-delta.mX, delta.mY);
        break;
    }
    case 25: {
        float dot = dotProduct(in[0], in[1]);
        (*out)[0] = squareRoot(1.0f - (dot * dot) / (in[0].lengthSquared() * in[1].lengthSquared()));
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    }
    case 26: {
        float length = squareRoot(in[0].lengthSquared() * in[1].lengthSquared());
        (*out)[0] = dotProduct(in[0], in[1]) / length;
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    }
    }
    for (i = 0; i < count; i++) {
        for (int axis = 0; axis < 3; axis++) {
            if (isNotFinite(out[i][axis])) {
                out[i][axis] = 0.0f;
            }
        }
    }
}

static const char* const s_vectorOpNames[27] = {
    "in0 + in1 -> out0",
    "in0 - in1 -> out0",
    "in0 * in1 -> out0",
    "in0 / in1 -> out0",
    "in0 ^ in1 -> out0",
    "inverse(in0) -> out0",
    "invsqrt(in0) -> out0",
    "sqrt(in0) -> out0",
    "sin(in0) -> out0",
    "cos(in0) -> out0",
    "tan(in0) -> out0",
    "asin(in0) -> out0",
    "acos(in0) -> out0",
    "atan(in0) -> out0",
    "atan2(in0, in1) -> out0",
    "dot(in0, in1) -> out0.x",
    "cross(in0, in1) -> out0",
    "length(in0) -> out0.x",
    "lengthSquared(in0) -> out0.x",
    "in0 / length(in0) -> out0",
    "dist(in0, in1) -> out0.x",
    "distSquared(in0, in1) -> out0.x",
    "angle(in0, in1) -> out0.x",
    "orient(in0) -> out0",
    "direction(in0, in1) -> out0",
    "sin(in0, in1) -> out0.x",
    "cos(in0, in1) -> out0.x",
};

// 0x8018AC2C
// What operator op of evaluateExpression computes
const char* getVectorOpName(int operation)
{
    return s_vectorOpNames[operation];
}

// Little-endian words to native ones (Plumb's byteReverse)
static inline void reverseBytes(unsigned char* buf, unsigned long longs)
{
    unsigned char* source = buf;
    do {
        *(unsigned long*)buf = (unsigned long)((unsigned)source[3] << 8 | source[2]) << 16 | ((unsigned)source[1] << 8 | source[0]);
        source += 4;
        buf += 4;
    } while (--longs);
}

// 0x8018AC40
// MD5Update. NON-MATCHING: 27 of 119 instructions differ (ours has 3 more), starting before the
// call to memcpy.
void md5Update(MD5Context* ctx, const void* data, unsigned long len)
{
    const unsigned char* buf = (const unsigned char*)data;
    unsigned long bits = ctx->mBytes[0];
    if ((ctx->mBytes[0] = bits + len) < bits) {
        ctx->mBytes[1]++;
    }
    bits = 64 - (bits & 0x3F);
    if (bits > len) {
        memcpy(ctx->mBlock + 64 - bits, buf, len);
        return;
    }
    memcpy(ctx->mBlock + 64 - bits, buf, bits);
    reverseBytes(ctx->mBlock, 16);
    buf += bits;
    len -= bits;
    for (;;) {
        md5Transform(ctx->mState, (const unsigned long*)ctx->mBlock);
        if ((int)len < 64) {
            break;
        }
        len -= 64;
        memcpy(ctx->mBlock, buf, 64);
        reverseBytes(ctx->mBlock, 16);
        buf += 64;
    }
    memcpy(ctx->mBlock, buf, len);
}

// 0x8018AE10
// MD5Final. NON-MATCHING: 30 of 110 instructions differ (ours has 1 more), starting before the call
// to memset.
void md5Final(MD5Context* ctx, unsigned char* digest)
{
    unsigned long used = ctx->mBytes[0] & 0x3F;
    unsigned char* pad = ctx->mBlock + used;
    *pad++ = 0x80;
    int count = 55 - used;
    if (count < 0) {
        memset(pad, 0, count + 8);
        reverseBytes(ctx->mBlock, 16);
        pad = ctx->mBlock;
        md5Transform(ctx->mState, (const unsigned long*)pad);
        count = 56;
    }
    memset(pad, 0, count);
    reverseBytes(ctx->mBlock, 14);
    ((unsigned long*)ctx->mBlock)[14] = ctx->mBytes[0] << 3;
    ((unsigned long*)ctx->mBlock)[15] = ctx->mBytes[1] << 3 | ctx->mBytes[0] >> 29;
    md5Transform(ctx->mState, (const unsigned long*)ctx->mBlock);
    reverseBytes((unsigned char*)ctx->mState, 4);
    memcpy(digest, ctx->mState, 16);
    memset(ctx, 0, sizeof(*ctx));
}

#define F1(x, y, z) (z ^ (x & (y ^ z)))
#define F2(x, y, z) F1(z, x, y)
#define F3(x, y, z) (x ^ y ^ z)
#define F4(x, y, z) (y ^ (x | ~z))
#define MD5STEP(f, w, x, y, z, data, s) (w += f(x, y, z) + data, w = w << s | w >> (32 - s), w += x)

// 0x8018AFC4
// MD5Transform. NON-MATCHING: the same instructions are scheduled in another order.
void md5Transform(unsigned long* buf, const unsigned long* in)
{
    unsigned long a = buf[0];
    unsigned long b = buf[1];
    unsigned long c = buf[2];
    unsigned long d = buf[3];

    MD5STEP(F1, a, b, c, d, in[0] + 0xd76aa478, 7);
    MD5STEP(F1, d, a, b, c, in[1] + 0xe8c7b756, 12);
    MD5STEP(F1, c, d, a, b, in[2] + 0x242070db, 17);
    MD5STEP(F1, b, c, d, a, in[3] + 0xc1bdceee, 22);
    MD5STEP(F1, a, b, c, d, in[4] + 0xf57c0faf, 7);
    MD5STEP(F1, d, a, b, c, in[5] + 0x4787c62a, 12);
    MD5STEP(F1, c, d, a, b, in[6] + 0xa8304613, 17);
    MD5STEP(F1, b, c, d, a, in[7] + 0xfd469501, 22);
    MD5STEP(F1, a, b, c, d, in[8] + 0x698098d8, 7);
    MD5STEP(F1, d, a, b, c, in[9] + 0x8b44f7af, 12);
    MD5STEP(F1, c, d, a, b, in[10] + 0xffff5bb1, 17);
    MD5STEP(F1, b, c, d, a, in[11] + 0x895cd7be, 22);
    MD5STEP(F1, a, b, c, d, in[12] + 0x6b901122, 7);
    MD5STEP(F1, d, a, b, c, 0xfd987193 + in[13], 12);
    MD5STEP(F1, c, d, a, b, in[14] + 0xa679438e, 17);
    MD5STEP(F1, b, c, d, a, in[15] + 0x49b40821, 22);

    MD5STEP(F2, a, b, c, d, in[1] + 0xf61e2562, 5);
    MD5STEP(F2, d, a, b, c, in[6] + 0xc040b340, 9);
    MD5STEP(F2, c, d, a, b, in[11] + 0x265e5a51, 14);
    MD5STEP(F2, b, c, d, a, in[0] + 0xe9b6c7aa, 20);
    MD5STEP(F2, a, b, c, d, in[5] + 0xd62f105d, 5);
    MD5STEP(F2, d, a, b, c, in[10] + 0x02441453, 9);
    MD5STEP(F2, c, d, a, b, in[15] + 0xd8a1e681, 14);
    MD5STEP(F2, b, c, d, a, in[4] + 0xe7d3fbc8, 20);
    MD5STEP(F2, a, b, c, d, in[9] + 0x21e1cde6, 5);
    MD5STEP(F2, d, a, b, c, in[14] + 0xc33707d6, 9);
    MD5STEP(F2, c, d, a, b, in[3] + 0xf4d50d87, 14);
    MD5STEP(F2, b, c, d, a, in[8] + 0x455a14ed, 20);
    MD5STEP(F2, a, b, c, d, in[13] + 0xa9e3e905, 5);
    MD5STEP(F2, d, a, b, c, in[2] + 0xfcefa3f8, 9);
    MD5STEP(F2, c, d, a, b, in[7] + 0x676f02d9, 14);
    MD5STEP(F2, b, c, d, a, in[12] + 0x8d2a4c8a, 20);

    MD5STEP(F3, a, b, c, d, in[5] + 0xfffa3942, 4);
    MD5STEP(F3, d, a, b, c, in[8] + 0x8771f681, 11);
    MD5STEP(F3, c, d, a, b, in[11] + 0x6d9d6122, 16);
    MD5STEP(F3, b, c, d, a, in[14] + 0xfde5380c, 23);
    MD5STEP(F3, a, b, c, d, in[1] + 0xa4beea44, 4);
    MD5STEP(F3, d, a, b, c, in[4] + 0x4bdecfa9, 11);
    MD5STEP(F3, c, d, a, b, in[7] + 0xf6bb4b60, 16);
    MD5STEP(F3, b, c, d, a, in[10] + 0xbebfbc70, 23);
    MD5STEP(F3, a, b, c, d, in[13] + 0x289b7ec6, 4);
    MD5STEP(F3, d, a, b, c, in[0] + 0xeaa127fa, 11);
    MD5STEP(F3, c, d, a, b, in[3] + 0xd4ef3085, 16);
    MD5STEP(F3, b, c, d, a, in[6] + 0x04881d05, 23);
    MD5STEP(F3, a, b, c, d, in[9] + 0xd9d4d039, 4);
    MD5STEP(F3, d, a, b, c, in[12] + 0xe6db99e5, 11);
    MD5STEP(F3, c, d, a, b, in[15] + 0x1fa27cf8, 16);
    MD5STEP(F3, b, c, d, a, in[2] + 0xc4ac5665, 23);

    MD5STEP(F4, a, b, c, d, in[0] + 0xf4292244, 6);
    MD5STEP(F4, d, a, b, c, in[7] + 0x432aff97, 10);
    MD5STEP(F4, c, d, a, b, in[14] + 0xab9423a7, 15);
    MD5STEP(F4, b, c, d, a, in[5] + 0xfc93a039, 21);
    MD5STEP(F4, a, b, c, d, in[12] + 0x655b59c3, 6);
    MD5STEP(F4, d, a, b, c, in[3] + 0x8f0ccc92, 10);
    MD5STEP(F4, c, d, a, b, in[10] + 0xffeff47d, 15);
    MD5STEP(F4, b, c, d, a, in[1] + 0x85845dd1, 21);
    MD5STEP(F4, a, b, c, d, in[8] + 0x6fa87e4f, 6);
    MD5STEP(F4, d, a, b, c, in[15] + 0xfe2ce6e0, 10);
    MD5STEP(F4, c, d, a, b, in[6] + 0xa3014314, 15);
    MD5STEP(F4, b, c, d, a, in[13] + 0x4e0811a1, 21);
    MD5STEP(F4, a, b, c, d, in[4] + 0xf7537e82, 6);
    MD5STEP(F4, d, a, b, c, in[11] + 0xbd3af235, 10);
    MD5STEP(F4, c, d, a, b, in[2] + 0x2ad7d2bb, 15);
    MD5STEP(F4, b, c, d, a, in[9] + 0xeb86d391, 21);

    buf[0] += a;
    buf[1] += b;
    buf[2] += c;
    buf[3] += d;
}

// 0x8018B90C
int digestsEqual(const void* first, const void* second)
{
    return memcmp(first, second, 16) == 0;
}

// 0x8018B938
// An order of digests
int digestLess(const void* first, const void* second)
{
    return memcmp(first, second, 16) < 0;
}

// 0x8018B960
void byteReverse(unsigned char* buf, unsigned long longs)
{
    reverseBytes(buf, longs);
}

// 0x8018B9A4
void md5Init(MD5Context* context)
{
    context->mState[0] = 0x67452301;
    context->mState[1] = 0xefcdab89;
    context->mState[2] = 0x98badcfe;
    context->mState[3] = 0x10325476;
    context->mBytes[0] = 0;
    context->mBytes[1] = 0;
}

// 0x8018B9E4
// The digest of a block of data
void md5Digest(const void* data, unsigned long size, unsigned char* digest)
{
    MD5Context context;
    MD5Context* contextPtr = &context;
    md5Init(contextPtr);
    md5Update(contextPtr, data, size);
    md5Final(contextPtr, digest);
}

#include "elem/unk_static88.h"
