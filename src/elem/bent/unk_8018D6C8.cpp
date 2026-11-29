#line 2 "c:/ad/jack/src/elem/bent/unk_8018D6C8.cpp"
// Quaternions (products, conversion from and to matrices, powers, interpolation, packing into 32
// bits) and matrix inverses. Built without automatic inlining (cflags_game_O2): the functions are
// in source order. All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>

#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

// Shared constants (the reciprocal square root uses 0.5 and 3)
float lbl_803BF2F4 = 0.5f;
float lbl_803BF2F8 = 1.0f;
float lbl_803BF2FC = 2.0f;
float lbl_803BF300 = 3.0f;
float lbl_803BF304 = 4.0f;
float lbl_803BF308 = 8.0f;
float lbl_803BF30C = 16.0f;
float lbl_803BF310 = 32.0f;
float lbl_803BF314 = 64.0f;
float lbl_803BF318 = 128.0f;
float lbl_803BF31C = 256.0f;
float lbl_803BF320 = 512.0f;
float lbl_803BF324 = 1024.0f;
float lbl_803BF328 = 2048.0f;
float lbl_803BF32C = 4096.0f;
float lbl_803BF330 = 8192.0f;
float lbl_803BF334 = 16384.0f;
float lbl_803BF338 = 32768.0f;
float lbl_803BF33C = 65536.0f;
int lbl_803BF340 = 0;  // use 8.3 names (elem/bent/unk_8018C784.cpp)
int lbl_803BF344 = 0;
int lbl_803BF348 = 0;
int lbl_803BF34C = 0;

static int lbl_802B1620[3] = {1, 2, 0};  // next axis
static int lbl_802B162C[3] = {2, 0, 1};  // previous axis
static int lbl_802B1638[34] = {0};

void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector

static inline float fn_8018D6C8_inline2(float x)  // reciprocal square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    e = -(e * e * x - lbl_803BF300) * (e * lbl_803BF2F4);
    return e;
}

static inline float fn_8018D6C8_inline(float x)  // square root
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


// The parameter where the line from a to b crosses the plane
float fn_8018D6C8(const Vec4& p, const Vec& a, const Vec& b)
{
    float da = p.unk0 * a.unk0 + p.unk4 * a.unk4 + p.unk8 * a.unk8;
    float db = p.unk0 * b.unk0 + p.unk4 * b.unk4 + p.unk8 * b.unk8;
    return (-p.unkC - da) / (db - da);
}

Quat& Quat::operator*=(const Quat& b)
{
    float x = unk0 * b.unkC + unk4 * b.unk8 - unk8 * b.unk4 + unkC * b.unk0;
    float y = -unk0 * b.unk8 + unk4 * b.unkC + unk8 * b.unk0 + unkC * b.unk4;
    float z = unk0 * b.unk4 - unk4 * b.unk0 + unk8 * b.unkC + unkC * b.unk8;
    float w = -unk0 * b.unk0 - unk4 * b.unk4 - unk8 * b.unk8 + unkC * b.unkC;
    unk0 = x;
    unk4 = y;
    unk8 = z;
    unkC = w;
    return *this;
}

Quat operator*(const Quat& a, const Quat& b)
{
    return Quat(a.unk0 * b.unkC + a.unk4 * b.unk8 - a.unk8 * b.unk4 + a.unkC * b.unk0,
                -a.unk0 * b.unk8 + a.unk4 * b.unkC + a.unk8 * b.unk0 + a.unkC * b.unk4,
                a.unk0 * b.unk4 - a.unk4 * b.unk0 + a.unk8 * b.unkC + a.unkC * b.unk8,
                -a.unk0 * b.unk0 - a.unk4 * b.unk4 - a.unk8 * b.unk8 + a.unkC * b.unkC);
}

static inline float fn_8018D824_inline(const Mat& m, int r, int c)
{
    return m.unk0[r][c];
}

void Quat::fn_8018D824(const Mat& m)
{
    // NON-MATCHING: register allocation of the square root (f11/f12 swapped)
    float tr = fn_8018D824_inline(m, 0, 0) + fn_8018D824_inline(m, 1, 1) + fn_8018D824_inline(m, 2, 2);
    if (tr > 0.0f) {
        float s = fn_8018D6C8_inline(tr + 1.0f);
        float t = 0.5f / s;
        unk0 = (fn_8018D824_inline(m, 1, 2) - fn_8018D824_inline(m, 2, 1)) * t;
        unk4 = (fn_8018D824_inline(m, 2, 0) - fn_8018D824_inline(m, 0, 2)) * t;
        unk8 = (fn_8018D824_inline(m, 0, 1) - fn_8018D824_inline(m, 1, 0)) * t;
        unkC = s * 0.5f;
    } else {
        int i = 0;
        int j = 1;
        int k = 2;
        if (fn_8018D824_inline(m, 1, 1) > fn_8018D824_inline(m, 0, 0)) {
            i = 1;
            j = 2;
            k = 0;
        }
        if (fn_8018D824_inline(m, 2, 2) > fn_8018D824_inline(m, i, i)) {
            i = 2;
            j = 0;
            k = 1;
        }
        float s = fn_8018D6C8_inline(fn_8018D824_inline(m, i, i) - fn_8018D824_inline(m, j, j) - fn_8018D824_inline(m, k, k) + 1.0f);
        float t = 0.5f / s;
        (*this)[i] = s * 0.5f;
        (*this)[j] = (fn_8018D824_inline(m, i, j) + fn_8018D824_inline(m, j, i)) * t;
        (*this)[k] = (fn_8018D824_inline(m, i, k) + fn_8018D824_inline(m, k, i)) * t;
        unkC = (fn_8018D824_inline(m, j, k) - fn_8018D824_inline(m, k, j)) * t;
    }
}

// The same for a matrix with a uniform scale
void Quat::fn_8018D9FC(const Mat& m)
{
    Vec row(fn_8018D824_inline(m, 0, 0), fn_8018D824_inline(m, 0, 1), fn_8018D824_inline(m, 0, 2));
    float scale = 1.0f / fn_8018D6C8_inline(row.fn_80194800_inline2());
    float tr = (fn_8018D824_inline(m, 0, 0) + fn_8018D824_inline(m, 1, 1) + fn_8018D824_inline(m, 2, 2)) * scale;
    if (tr > 0.0f) {
        float s = fn_8018D6C8_inline(tr + 1.0f);
        float t = scale * 0.5f / s;
        unk0 = (fn_8018D824_inline(m, 1, 2) - fn_8018D824_inline(m, 2, 1)) * t;
        unk4 = (fn_8018D824_inline(m, 2, 0) - fn_8018D824_inline(m, 0, 2)) * t;
        unk8 = (fn_8018D824_inline(m, 0, 1) - fn_8018D824_inline(m, 1, 0)) * t;
        unkC = s * 0.5f;
    } else {
        int i = 0;
        int j = 1;
        int k = 2;
        if (fn_8018D824_inline(m, 1, 1) > fn_8018D824_inline(m, 0, 0)) {
            i = 1;
            j = 2;
            k = 0;
        }
        if (fn_8018D824_inline(m, 2, 2) > fn_8018D824_inline(m, i, i)) {
            i = 2;
            j = 0;
            k = 1;
        }
        float s = fn_8018D6C8_inline((fn_8018D824_inline(m, i, i) - fn_8018D824_inline(m, j, j) - fn_8018D824_inline(m, k, k)) * scale + 1.0f);
        float t = scale * 0.5f / s;
        (*this)[i] = s * 0.5f;
        (*this)[j] = (fn_8018D824_inline(m, i, j) + fn_8018D824_inline(m, j, i)) * t;
        (*this)[k] = (fn_8018D824_inline(m, i, k) + fn_8018D824_inline(m, k, i)) * t;
        unkC = (fn_8018D824_inline(m, j, k) - fn_8018D824_inline(m, k, j)) * t;
    }
}

void Quat::fn_8018DC18(Mat& m) const
{
    float x2 = unk0 + unk0;
    float y2 = unk4 + unk4;
    float z2 = unk8 + unk8;
    float wx = x2 * unkC;
    float wy = y2 * unkC;
    float wz = z2 * unkC;
    float xx = x2 * unk0;
    float xy = y2 * unk0;
    float xz = z2 * unk0;
    float yy = y2 * unk4;
    float yz = z2 * unk4;
    float zz = z2 * unk8;
    m.unk0[0][0] = 1.0f - (yy + zz);
    m.unk0[0][1] = xy + wz;
    m.unk0[0][2] = xz - wy;
    m.unk0[1][0] = xy - wz;
    m.unk0[1][1] = 1.0f - (xx + zz);
    m.unk0[1][2] = yz + wx;
    m.unk0[2][0] = xz + wy;
    m.unk0[2][1] = yz - wx;
    m.unk0[2][2] = 1.0f - (xx + yy);
    m.unk0[3][0] = 0.0f;
    m.unk0[3][1] = 0.0f;
    m.unk0[3][2] = 0.0f;
    m.unk0[0][3] = 0.0f;
    m.unk0[1][3] = 0.0f;
    m.unk0[2][3] = 0.0f;
    m.unk0[3][3] = 1.0f;
}

// One axis of the rotation
Vec Quat::fn_8018DCDC(int i) const
{
    // NON-MATCHING: register allocation and the order of the table loads
    int k = lbl_802B162C[i];
    int j = lbl_802B1620[i];
    Vec v;
    float k2 = (*this)[k] + (*this)[k];
    float j2 = (*this)[j] + (*this)[j];
    (&v.unk0)[i] = 1.0f - ((k2 * (*this)[k]) + (j2 * (*this)[j]));
    (*((&v.unk0) + j)) = unkC * k2 + j2 * (*this)[i];
    (&v.unk0)[k] = (*this)[i] * k2 - j2 * unkC;
    return v;
}

static inline float fn_8018DD74_inline(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

static inline float fn_8018DD74_inline2(float x, float lo, float hi)  // wrap into [lo, hi)
{
    float range = hi - lo;
    float r = fmodf(x - lo, range);
    if (r < 0.0f) {
        r += range;
    }
    return r + lo;
}

// The rotation with its angle scaled by t
Quat Quat::fn_8018DD74(float t) const
{
    float a = t * fn_8018DD74_inline2(acosf(fn_8018DD74_inline(unkC, -1.0f, 1.0f)) * 2.0f, -3.1415927f, 3.1415927f);
    Quat q;
    Vec axis(unk0, unk4, unk8);
    Quat& r = q;
    float l = axis.fn_80194800_inline2();
    if (fabsf(l * a) < 1.1754944e-38f) {
        r.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        float h = a * 0.5f;
        float sn = sinf(h);
        Vec v = axis * (sn * fn_8018D6C8_inline2(l));
        r.fn_8018DD74_inline4(v, cosf(h));
    }
    return q;
}

static inline void fn_8018DF30_inline(Vec& v)  // normalize
{
    float l = v.fn_80194800_inline2();
    if (l != 0.0f) {
        float r = fn_80194800_inline(l);
        v.unk0 *= r;
        v.unk4 *= r;
        v.unk8 *= r;
    }
}

static inline Vec fn_8018DF30_inline2(const Vec& a, const Vec& b)  // sum
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec fn_8018DF30_inline3(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

// The shortest rotation from a halfway to b
static inline Quat fn_8018DF30_inline4(const Vec& a, const Vec& b)
{
    Vec na(a);
    fn_8018DF30_inline(na);
    Vec nb(b);
    fn_8018DF30_inline(nb);
    Vec h = fn_8018DF30_inline2(na, nb).fn_80194800_inline3();
    Vec c = fn_8018DF30_inline3(na, h);
    Quat q;
    q.fn_8018DD74_inline4(c, na.unk0 * h.unk0 + na.unk4 * h.unk4 + na.unk8 * h.unk8);
    return q;
}

// Interpolates the swing (the rotation of an axis) and the twist about it separately
Quat fn_8018DF30(const Quat& a, const Quat& b, int axis, float t)
{
    // NON-MATCHING: register allocation: the stack slot of the first normalized axis is kept in a register
    Vec va = a.fn_8018DCDC(axis);
    Vec vb = b.fn_8018DCDC(axis);
    Quat r = fn_8018DF30_inline4(va, vb);
    Quat twist = (a * r).fn_8018D71C_inline2() * b;
    return twist.fn_8018DD74(t) * a * r.fn_8018DD74(t);
}

Quat fn_8018E230(const Quat& a, const Quat& b, const Vec& v, float t)
{
    // NON-MATCHING: as fn_8018DF30
    Vec va;
    a.fn_8018E92C(v, va);
    Vec vb;
    b.fn_8018E92C(v, vb);
    Quat r = fn_8018DF30_inline4(va, vb);
    Quat twist = (a * r).fn_8018D71C_inline2() * b;
    return twist.fn_8018DD74(t) * a * r.fn_8018DD74(t);
}

// Normalized linear interpolation
static inline Quat fn_8018E558_inline(const Quat& a, const Quat& b)
{
    if (a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8 + a.unkC * b.unkC >= 0.0f) {
        return b;
    }
    return Quat(-b.unk0, -b.unk4, -b.unk8, -b.unkC);
}

Quat fn_8018E558(const Quat& a, const Quat& b, float t)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 63 of 103 instructions differ
    // (ours has 9 fewer).
    Quat c = fn_8018E558_inline(a, b);
    Quat d(c.unk0 - a.unk0, c.unk4 - a.unk4, c.unk8 - a.unk8, c.unkC - a.unkC);
    Quat s(d.unk0 * t, d.unk4 * t, d.unk8 * t, d.unkC * t);
    Quat q(s.unk0 + a.unk0, a.unk4 + s.unk4, s.unk8 + a.unk8, a.unkC + s.unkC);
    float n = fn_80194800_inline(q.fn_8018D71C_inline());
    if (q.unkC < 0.0f) {
        n = -n;
    }
    return Quat(q.unk0 * n, q.unk4 * n, q.unk8 * n, q.unkC * n);
}

// Spherical linear interpolation
Quat fn_8018E6F4(const Quat& a, const Quat& b, float t)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; 98 of 142 instructions differ
    // (ours has 5 fewer), starting before the call to acosf.
    Quat p = a;
    Quat q = b;
    float c = (p.unkC * q.unkC) + ((p.unk4 * q.unk4) + (p.unk0 * q.unk0) + p.unk8 * q.unk8);
    if (c < 0.0f) {
        p = Quat(-p.unk0, -p.unk4, -p.unk8, -p.unkC);
        c = -c;
    }
    if (c > 1.0f) {
        c = 1.0f;
    }
    float s = fn_8018D6C8_inline(1.0f - c * c);
    float o = acosf(c);
    if (s < 0.001f) {
        return q;
    }
    float r = 1.0f / s;
    float sa = sinf((1.0f - t) * o) * r;
    float sb = sinf(t * o) * r;
    Quat pa(p.unk0 * sa, p.unk4 * sa, p.unk8 * sa, p.unkC * sa);
    Quat qb(q.unk0 * sb, q.unk4 * sb, q.unk8 * sb, q.unkC * sb);
    return Quat(pa.unk0 + qb.unk0, pa.unk4 + qb.unk4, pa.unk8 + qb.unk8, pa.unkC + qb.unkC);
}

inline void Quat::fn_8018ED5C_inline(Mat& m) const
{
    float x2 = unk0 + unk0;
    float y2 = unk4 + unk4;
    float z2 = unk8 + unk8;
    float wx = x2 * unkC;
    float wy = y2 * unkC;
    float wz = z2 * unkC;
    float xx = x2 * unk0;
    float xy = y2 * unk0;
    float xz = z2 * unk0;
    float yy = y2 * unk4;
    float yz = z2 * unk4;
    float zz = z2 * unk8;
    m.unk0[0][0] = 1.0f - (yy + zz);
    m.unk0[0][1] = xy + wz;
    m.unk0[0][2] = xz - wy;
    m.unk0[1][0] = xy - wz;
    m.unk0[1][1] = 1.0f - (xx + zz);
    m.unk0[1][2] = yz + wx;
    m.unk0[2][0] = xz + wy;
    m.unk0[2][1] = yz - wx;
    m.unk0[2][2] = 1.0f - (xx + yy);
}

static inline Vec fn_8018E92C_inline(const Mat& m, const Vec& in)
{
    Vec v;
    fn_80195E54(m, in, v);
    return v;
}

void Quat::fn_8018E92C(const Vec& in, Vec& out) const
{
    Mat m;
    fn_8018ED5C_inline(m);
    out = fn_8018E92C_inline(m, in);
}

// Packed as the index of the largest component (2 bits) and the other three (10 bits each)
unsigned long Quat::fn_8018EA34() const
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 38 of 107 instructions differ
    // (ours has 7 fewer), starting before the call to floor.
    int a = 0;
    int b = 1;
    int c = 2;
    int big = 3;
    if (fabsf(unk0) > fabsf(unkC)) {
        big = 0;
        a = 1;
        b = 2;
        c = 3;
    }
    if (fabsf(unk4) > fabsf((*this)[big])) {
        a = 0;
        big = 1;
        b = 2;
        c = 3;
    }
    if (fabsf(unk8) > fabsf((*this)[big])) {
        a = 0;
        b = 1;
        big = 2;
        c = 3;
    }
    float s = 1.0f / (*this)[big];
    Quat q(unk0 * s, unk4 * s, unk8 * s, unkC * s);
    int pa = (int)floor(q[a] * 511.0f + 0.5) + 511;
    int pb = (int)floor(q[b] * 511.0f + 0.5) + 511;
    int pc = (int)floor(q[c] * 511.0f + 0.5) + 511;
    return (big << 30) | (pa << 20) | (pb << 10) | pc;
}

void Quat::fn_8018EBE0(unsigned long packed)
{
    // NON-MATCHING: 50 of 95 instructions differ.
    int big = packed >> 30;
    int a = big > 0 ? 0 : 1;
    int b = big > 1 ? 1 : 2;
    int c = big > 2 ? 2 : 3;
    Quat q;
    q[a] = (float)(int)(((packed >> 20) & 0x3FF) - 511);
    q[b] = (float)(int)(((packed >> 10) & 0x3FF) - 511);
    q[c] = (float)(int)((packed & 0x3FF) - 511);
    q[big] = 511.0f;
    float n = fn_80194800_inline(q.fn_8018D71C_inline());
    if (q.unkC < 0.0f) {
        n = -n;
    }
    q.unk0 *= n;
    q.unk4 *= n;
    q.unk8 *= n;
    q.unkC *= n;
    *this = q;
}

void Quat::fn_8018ED5C(Mat& m) const
{
    fn_8018ED5C_inline(m);
}

void Quat::fn_8018EDFC(const Vec& pos, Mat& m) const
{
    float x2 = unk0 + unk0;
    float y2 = unk4 + unk4;
    float z2 = unk8 + unk8;
    float wx = x2 * unkC;
    float wy = y2 * unkC;
    float wz = z2 * unkC;
    float xx = x2 * unk0;
    float xy = y2 * unk0;
    float xz = z2 * unk0;
    float yy = y2 * unk4;
    float yz = z2 * unk4;
    float zz = z2 * unk8;
    m.unk0[0][0] = 1.0f - (yy + zz);
    m.unk0[0][1] = xy + wz;
    m.unk0[0][2] = xz - wy;
    m.unk0[0][3] = 0.0f;
    m.unk0[1][0] = xy - wz;
    m.unk0[1][1] = 1.0f - (xx + zz);
    m.unk0[1][2] = yz + wx;
    m.unk0[1][3] = 0.0f;
    m.unk0[2][0] = xz + wy;
    m.unk0[2][1] = yz - wx;
    m.unk0[2][2] = 1.0f - (xx + yy);
    m.unk0[2][3] = 0.0f;
    m.unk0[3][0] = pos.unk0;
    m.unk0[3][1] = pos.unk4;
    m.unk0[3][2] = pos.unk8;
    m.unk0[3][3] = 1.0f;
}

Vec Quat::fn_8018EECC() const
{
    float z2 = unk8 + unk8;
    float y2 = unk4 + unk4;
    return Vec(1.0f - (y2 * unk4 + z2 * unk8), z2 * unkC + y2 * unk0, z2 * unk0 - y2 * unkC);
}

Vec Quat::fn_8018EF1C() const
{
    float x2 = unk0 + unk0;
    float z2 = unk8 + unk8;
    float wx = x2 * unkC;
    float wz = z2 * unkC;
    float xx = x2 * unk0;
    float xy = x2 * unk4;
    float yz = z2 * unk4;
    float zz = z2 * unk8;
    return Vec(xy - wz, 1.0f - (xx + zz), yz + wx);
}

Vec Quat::fn_8018EF6C() const
{
    float x2 = unk0 + unk0;
    float y2 = unk4 + unk4;
    float wx = x2 * unkC;
    float wy = y2 * unkC;
    float xx = x2 * unk0;
    float xz = x2 * unk8;
    float yz = y2 * unk8;
    float yy = y2 * unk4;
    return Vec(xz + wy, yz - wx, 1.0f - (xx + yy));
}

// Limits the rotation to maxAngle
void Quat::fn_8018EFBC(float maxAngle)
{
    // NON-MATCHING: register allocation of the square root
    if (unkC < 0.0f) {
        unk0 = -unk0;
        unk4 = -unk4;
        unk8 = -unk8;
        unkC = -unkC;
    }
    float c = cosf(maxAngle * 0.5f);
    if (unkC < c) {
        float s = fn_8018D6C8_inline((1.0f - c * c) / (unk0 * unk0 + unk4 * unk4 + unk8 * unk8));
        unkC = c;
        unk0 *= s;
        unk4 *= s;
        unk8 *= s;
    }
}

// The angle between two rotations
float fn_8018F0B0(const Quat& a, const Quat& b)
{
    Quat d = a * b.fn_8018D71C_inline2();
    float r = fabsf(acosf(d.unkC));
    return r + r;
}

// Inverse of a 4x4 matrix (cofactors)
void fn_8018F144(const Mat& m, Mat& out)
{
    // Cramer's rule (Intel's SSE inverse, read from the matrix itself: m[i][j] is the transposed
    // source element); the result goes through a local, so out may be m
    const float* mat = &m.unk0[0][0];
    float* res = &out.unk0[0][0];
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

// Inverse of an affine matrix
void fn_8018F5CC(const Mat& m, Mat& out)
{
    // NON-MATCHING: register allocation (the same instructions; the original also computes m20 * m31
    // before m10 * m31)
    float m00 = m.unk0[0][0];
    float m01 = m.unk0[0][1];
    float m02 = m.unk0[0][2];
    float m10 = m.unk0[1][0];
    float m11 = m.unk0[1][1];
    float m12 = m.unk0[1][2];
    float m20 = m.unk0[2][0];
    float m21 = m.unk0[2][1];
    float m22 = m.unk0[2][2];
    float m30 = m.unk0[3][0];
    float m31 = m.unk0[3][1];
    float m32 = m.unk0[3][2];
    float c00 = m22 * m11 - m21 * m12;
    float c01 = m02 * m21 - m22 * m01;
    float c02 = m01 * m12 - m02 * m11;
    float det = 1.0f / (m00 * c00 + m10 * c01 + m20 * c02);
    out.unk0[3][3] = 1.0f;
    out.unk0[2][3] = 0.0f;
    out.unk0[0][3] = 0.0f;
    out.unk0[1][3] = 0.0f;
    out.unk0[0][0] = c00 * det;
    out.unk0[0][1] = c01 * det;
    out.unk0[0][2] = c02 * det;
    out.unk0[1][0] = (m12 * m20 - m10 * m22) * det;
    out.unk0[1][1] = (m22 * m00 - m02 * m20) * det;
    out.unk0[1][2] = (m10 * m02 - m12 * m00) * det;
    out.unk0[2][0] = (m10 * m21 - m20 * m11) * det;
    out.unk0[2][1] = (m20 * m01 - m00 * m21) * det;
    out.unk0[2][2] = (m00 * m11 - m10 * m01) * det;
    out.unk0[3][0] = ((m10 * m31 * m22 + m20 * m11 * m32 + m12 * (m30 * m21)) -
                      (m10 * m21 * m32 + m20 * m31 * m12 + m30 * m11 * m22)) *
                     det;
    out.unk0[3][1] = ((m00 * m21 * m32 + m20 * m31 * m02 + m30 * m01 * m22) -
                      (m00 * m31 * m22 + m20 * m01 * m32 + m30 * m21 * m02)) *
                     det;
    out.unk0[3][2] = ((m00 * m31 * m12 + m10 * m01 * m32 + m30 * m11 * m02) -
                      (m00 * m11 * m32 + m10 * m31 * m02 + m12 * (m30 * m01))) *
                     det;
}
