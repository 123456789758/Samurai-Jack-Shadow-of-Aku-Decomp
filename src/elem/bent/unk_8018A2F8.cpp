#line 2 "c:/ad/jack/src/elem/bent/unk_8018A2F8.cpp"
// Vector operator nodes (two input vectors, one output) and MD5 (Colin Plumb's public-domain
// implementation, changed to count bytes). First drafts. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <math.h>
#include <string.h>

#include "elem/bent/unk_80194800.h"

static inline float fn_8018A2F8_inline(float x)  // square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float t = e * e;
    float h = e * lbl_803BF2F4;
    e = -(t * x - lbl_803BF300) * h;
    float r = x * e;
    asm("fsel %0,%0,%0,%1" : "+f"(r) : "f"(x));
    return r;
}

static inline float fn_8018A2F8_inline3(const Vec& a, const Vec& b)  // dot product
{
    return (a.unk8 * b.unk8) + (a.unk0 * b.unk0 + a.unk4 * b.unk4);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec operator*(const Vec& a, const Vec& b)  // per component
{
    return Vec(a.unk0 * b.unk0, a.unk4 * b.unk4, a.unk8 * b.unk8);
}

static inline Vec fn_8018A2F8_inline2(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, b.unk4 * a.unk0 - a.unk4 * b.unk0);
}

static inline float fn_8018A2F8_inline4(const Vec& a, const Vec& b)  // squared distance
{
    float dx = a.unk0 - b.unk0;
    float dy = a.unk4 - b.unk4;
    float dz = a.unk8 - b.unk8;
    return dx * dx + dy * dy + dz * dz;
}

static inline int fn_8018A2F8_inline5(float f)  // infinite or NaN
{
    if ((int)((*(unsigned long*)&f & 0x7F800000) + 0x80800000) < 0) {
        return 0;
    }
    return 1;
}

// Applies operator *op (see fn_8018AC2C) to in[0] and in[1]; then zeroes the infinite and NaN
// components of out[0..n). NON-MATCHING: 219 of 590 instructions differ (ours has 1 more), starting
// before the call to powf.
void fn_8018A2F8(const int* op, const Vec* in, int unused, Vec* out, int n)
{
    int i;
    switch (*op) {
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
            (*out)[i] = fn_80194800_inline(in[0][i]);
        }
        break;
    case 7:
        for (i = 0; i < 3; i++) {
            (*out)[i] = fn_8018A2F8_inline(in[0][i]);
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
        (*out)[0] = fn_8018A2F8_inline3(in[0], in[1]);
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 16:
        *out = fn_8018A2F8_inline2(in[0], in[1]);
        break;
    case 17:
        (*out)[0] = fn_8018A2F8_inline(in[0].fn_80194800_inline2());
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 18:
        (*out)[0] = in[0].fn_80194800_inline2();
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 19:
        *out = in[0].fn_80194800_inline3();
        break;
    case 20:
        (*out)[0] = fn_8018A2F8_inline(fn_8018A2F8_inline4(in[0], in[1]));
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 21:
        (*out)[0] = fn_8018A2F8_inline4(in[0], in[1]);
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    case 22: {
        float l = fn_8018A2F8_inline(in[0].fn_80194800_inline2() * in[1].fn_80194800_inline2());
        (*out)[0] = acosf(fn_8018A2F8_inline3(in[0], in[1]) / l);
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    }
    case 23: {
        float l = in[0].fn_80194800_inline2();
        (*out)[0] = asinf(fn_80194800_inline(l) * in[0][2]);
        (*out)[1] = 0.0f;
        (*out)[2] = atan2f(-in[0][0], in[0][1]);
        break;
    }
    case 24: {
        Vec d = in[1] - in[0];
        float l = d.fn_80194800_inline2();
        (*out)[0] = asinf(fn_80194800_inline(l) * d.unk8);
        (*out)[1] = 0.0f;
        (*out)[2] = atan2f(-d.unk0, d.unk4);
        break;
    }
    case 25: {
        float d = fn_8018A2F8_inline3(in[0], in[1]);
        (*out)[0] = fn_8018A2F8_inline(1.0f - (d * d) / (in[0].fn_80194800_inline2() * in[1].fn_80194800_inline2()));
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    }
    case 26: {
        float l = fn_8018A2F8_inline(in[0].fn_80194800_inline2() * in[1].fn_80194800_inline2());
        (*out)[0] = fn_8018A2F8_inline3(in[0], in[1]) / l;
        (*out)[1] = 0.0f;
        (*out)[2] = 0.0f;
        break;
    }
    }
    for (i = 0; i < n; i++) {
        for (int j = 0; j < 3; j++) {
            if (fn_8018A2F8_inline5(out[i][j])) {
                out[i][j] = 0.0f;
            }
        }
    }
}

static const char* const lbl_80243E20[27] = {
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

// The description of an operator
const char* fn_8018AC2C(int op)
{
    return lbl_80243E20[op];
}

// MD5 context
struct Struct_8018AC40 {
    unsigned long unk0[4];  // state
    unsigned long unk10[2];  // byte count
    unsigned char unk18[64];  // input block
};

void fn_8018AFC4(unsigned long* buf, const unsigned long* in);

static inline void fn_8018AC40_inline(unsigned char* buf, unsigned long longs)  // byteReverse
{
    unsigned char* p = buf;
    do {
        *(unsigned long*)buf = (unsigned long)((unsigned)p[3] << 8 | p[2]) << 16 | ((unsigned)p[1] << 8 | p[0]);
        p += 4;
        buf += 4;
    } while (--longs);
}

// MD5Update. NON-MATCHING: 27 of 119 instructions differ (ours has 3 more), starting before the
// call to memcpy.
void fn_8018AC40(Struct_8018AC40* ctx, const void* data, unsigned long len)
{
    const unsigned char* buf = (const unsigned char*)data;
    unsigned long t = ctx->unk10[0];
    if ((ctx->unk10[0] = t + len) < t) {
        ctx->unk10[1]++;
    }
    t = 64 - (t & 0x3F);
    if (t > len) {
        memcpy(ctx->unk18 + 64 - t, buf, len);
        return;
    }
    memcpy(ctx->unk18 + 64 - t, buf, t);
    fn_8018AC40_inline(ctx->unk18, 16);
    buf += t;
    len -= t;
    for (;;) {
        fn_8018AFC4(ctx->unk0, (const unsigned long*)ctx->unk18);
        if ((int)len < 64) {
            break;
        }
        len -= 64;
        memcpy(ctx->unk18, buf, 64);
        fn_8018AC40_inline(ctx->unk18, 16);
        buf += 64;
    }
    memcpy(ctx->unk18, buf, len);
}

// MD5Final. NON-MATCHING: 30 of 110 instructions differ (ours has 1 more), starting before the call
// to memset.
void fn_8018AE10(Struct_8018AC40* ctx, unsigned char* digest)
{
    unsigned long t = ctx->unk10[0] & 0x3F;
    unsigned char* p = ctx->unk18 + t;
    *p++ = 0x80;
    int count = 55 - t;
    if (count < 0) {
        memset(p, 0, count + 8);
        fn_8018AC40_inline(ctx->unk18, 16);
        p = ctx->unk18;
        fn_8018AFC4(ctx->unk0, (const unsigned long*)p);
        count = 56;
    }
    memset(p, 0, count);
    fn_8018AC40_inline(ctx->unk18, 14);
    ((unsigned long*)ctx->unk18)[14] = ctx->unk10[0] << 3;
    ((unsigned long*)ctx->unk18)[15] = ctx->unk10[1] << 3 | ctx->unk10[0] >> 29;
    fn_8018AFC4(ctx->unk0, (const unsigned long*)ctx->unk18);
    fn_8018AC40_inline((unsigned char*)ctx->unk0, 4);
    memcpy(digest, ctx->unk0, 16);
    memset(ctx, 0, sizeof(*ctx));
}

#define F1(x, y, z) (z ^ (x & (y ^ z)))
#define F2(x, y, z) F1(z, x, y)
#define F3(x, y, z) (x ^ y ^ z)
#define F4(x, y, z) (y ^ (x | ~z))
#define MD5STEP(f, w, x, y, z, data, s) (w += f(x, y, z) + data, w = w << s | w >> (32 - s), w += x)

// MD5Transform. NON-MATCHING: the same instructions are scheduled in another order.
void fn_8018AFC4(unsigned long* buf, const unsigned long* in)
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

// Digests equal
int fn_8018B90C(const void* a, const void* b)
{
    return memcmp(a, b, 16) == 0;
}

// Digest order
int fn_8018B938(const void* a, const void* b)
{
    return memcmp(a, b, 16) < 0;
}

// byteReverse, out of line
void fn_8018B960(unsigned char* buf, unsigned long longs)
{
    fn_8018AC40_inline(buf, longs);
}

// MD5Init
void fn_8018B9A4(Struct_8018AC40* ctx)
{
    ctx->unk0[0] = 0x67452301;
    ctx->unk0[1] = 0xefcdab89;
    ctx->unk0[2] = 0x98badcfe;
    ctx->unk0[3] = 0x10325476;
    ctx->unk10[0] = 0;
    ctx->unk10[1] = 0;
}

// The MD5 digest of a block
void fn_8018B9E4(const void* data, unsigned long len, unsigned char* digest)
{
    Struct_8018AC40 ctx;
    Struct_8018AC40* c = &ctx;
    fn_8018B9A4(c);
    fn_8018AC40(c, data, len);
    fn_8018AE10(c, digest);
}

#include "elem/unk_static88.h"
