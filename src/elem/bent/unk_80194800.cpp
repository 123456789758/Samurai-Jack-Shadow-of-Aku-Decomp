#line 2 "c:/ad/jack/src/elem/bent/unk_80194800.cpp"
// 4x4 matrices (row vectors, translation in row 3). All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80194800.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);

static inline Vec fn_801949D4_inline3(const Vec& a, const Vec& b)  // cross
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline float fn_80194E1C_inline(const Vec& a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

void fn_80195D10(const Mat& m, const Vec& in, Vec4& out);
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);

// A vector perpendicular to v
Vec fn_80194800(const Vec& v)
{
    float ax = fn_80194800_inline5(v.unk0);
    float ay = fn_80194800_inline5(v.unk4);
    if (ax < ay) {
        if (ax < fn_80194800_inline5(v.unk8)) {
            return Vec(0.0f, v.unk8, -v.unk4);
        }
        return Vec(v.unk4, -v.unk0, 0.0f);
    }
    if (ay < fn_80194800_inline5(v.unk8)) {
        return Vec(-v.unk8, 0.0f, v.unk0);
    }
    return Vec(v.unk4, -v.unk0, 0.0f);
}

// Rotation by angle around axis
void fn_801948A8(Mat& m, const Vec& axis, float angle)
{
    // NON-MATCHING: same instructions, different scheduling and registers
    float c = cosf(angle);
    float s = sinf(angle);
    float r = fn_80194800_inline(axis.fn_80194800_inline2());
    float x = axis.unk0 * r;
    float y = axis.unk4 * r;
    float z = axis.unk8 * r;
    float t = 1.0f - c;
    m.unk0[0][1] = (s * z) + (t * x * y);
    m.unk0[1][0] = t * x * y - s * z;
    m.unk0[1][2] = t * y * z + s * x;
    m.unk0[0][2] = t * x * z - s * y;
    m.unk0[0][0] = t * x * x + c;
    m.unk0[1][1] = t * y * y + c;
    m.unk0[2][2] = t * z * z + c;
    m.unk0[2][0] = t * x * z + s * y;
    m.unk0[2][1] = t * y * z - s * x;
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    fn_801956C8_inline(m.unk0[2][3], 0);
    fn_801956C8_inline(m.unk0[3][0], 0);
    fn_801956C8_inline(m.unk0[3][1], 0);
    fn_801956C8_inline(m.unk0[3][2], 0);
    fn_801956C8_inline(m.unk0[3][3], 0x3F800000);
}

// View matrix at eye looking at target
void fn_801949D4(Mat& m, const Vec& eye, const Vec& target, const Vec& up)
{
    // NON-MATCHING: the original stores m[3][0] with an update store (stfsu) through a copy of m, which changes the scheduling
    Vec z = (eye - target).fn_80194800_inline3();
    Vec x = fn_801949D4_inline3(up, z).fn_80194800_inline3();
    Vec y = fn_801949D4_inline3(z, x);
    m.fn_801949D4_inline(0, x);
    m.fn_801949D4_inline(1, y);
    m.fn_801949D4_inline(2, z);
    m.fn_801949D4_inline2(3, Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    fn_80195D10(m, -eye, *(Vec4*)m[3]);
}

static inline Vec fn_80194C2C_inline3(const Mat& m, const Vec& v)
{
    Vec r;
    fn_80195E54(m, v, r);
    return r;
}

static inline void fn_80194C2C_inline4(float& a, float& b)
{
    float t = a;
    a = b;
    b = t;
}

// Inverts a rotation and translation in place
void fn_80194C2C(Mat& m)
{
    fn_80194C2C_inline4(m[0][1], m[1][0]);
    fn_80194C2C_inline4(m[0][2], m[2][0]);
    fn_80194C2C_inline4(m[1][2], m[2][1]);
    Vec t(*(const Vec*)m.unk0[3]);  // translation
    m.fn_80194C2C_inline2(fn_80194C2C_inline3(m, -t));
}

// m * v (column vector)
void fn_80194CF0(const Mat& m, const Vec4& v, Vec4& out)
{
    float x = v.fn_80194CF0_inline(m.fn_80194CF0_inline2(0));
    float y = v.fn_80194CF0_inline(m.fn_80194CF0_inline2(1));
    float z = v.fn_80194CF0_inline(m.fn_80194CF0_inline2(2));
    float w = v.fn_80194CF0_inline(m.fn_80194CF0_inline2(3));
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
    out.unkC = w;
}

// Reflection in a plane (normal, distance)
void fn_80194E1C(Mat& m, const Vec4& plane)
{
    const Vec& n = *(const Vec*)&plane;
    Vec p = n * -plane.unkC;
    float d = fn_80194E1C_inline(n, p) * 2.0f;
    m.fn_80194E1C_inline(0, 1.0f - n.unk0 * n.unk0 * 2.0f, n.unk0 * -2.0f * n.unk4, n.unk0 * -2.0f * n.unk8, d * n.unk0);
    m.fn_80194E1C_inline(1, n.unk0 * -2.0f * n.unk4, 1.0f - n.unk4 * n.unk4 * 2.0f, n.unk4 * -2.0f * n.unk8, d * n.unk4);
    m.fn_80194E1C_inline(2, n.unk0 * -2.0f * n.unk8, n.unk4 * -2.0f * n.unk8, 1.0f - n.unk8 * n.unk8 * 2.0f, d * n.unk8);
    Vec4 w;
    w.unk0 = w.unk4 = w.unk8 = 0.0f;
    w.unkC = 1.0f;
    m.fn_801949D4_inline2(3, w);
}

class Class_80194800_Pair {
public:
    Class_80194800_Pair(const Mat& a, const Mat& b) : unk0(a), unk40(b) {}

    Mat unk0;
    Mat unk40;
};

Mat lbl_8038AE7C(1.0f);  // identity
Mat lbl_8038AEBC(0.0f);
Class_80194800_Pair lbl_8038AEFC(lbl_8038AE7C, lbl_8038AE7C);
Class_80194800_Pair lbl_8038AF7C(lbl_8038AEBC, lbl_8038AEBC);

// Scale
Mat& fn_801951D8(Mat& m, float x, float y, float z, float w)
{
    m.unk0[0][0] = x;
    m.unk0[0][1] = 0.0f;
    m.unk0[0][2] = 0.0f;
    m.unk0[0][3] = 0.0f;
    m.unk0[1][0] = 0.0f;
    m.unk0[1][1] = y;
    m.unk0[1][2] = 0.0f;
    m.unk0[1][3] = 0.0f;
    m.unk0[2][0] = 0.0f;
    m.unk0[2][1] = 0.0f;
    m.unk0[2][2] = z;
    m.unk0[2][3] = 0.0f;
    m.unk0[3][0] = 0.0f;
    m.unk0[3][1] = 0.0f;
    m.unk0[3][2] = 0.0f;
    m.unk0[3][3] = w;
    return m;
}

Mat& fn_80195228(Mat& m, const Vec4& s)
{
    // NON-MATCHING: the original loads s.unkC first
    return fn_801951D8(m, s.unk0, s.unk4, s.unk8, s.unkC);
}

void fn_80195288(Mat& m)
{
    asm volatile("psq_st %1,0(%0),0,0\n\t"
                 "psq_st %1,8(%0),0,0\n\t"
                 "psq_st %1,16(%0),0,0\n\t"
                 "psq_st %1,24(%0),0,0\n\t"
                 "psq_st %1,32(%0),0,0\n\t"
                 "psq_st %1,40(%0),0,0\n\t"
                 "psq_st %1,48(%0),0,0\n\t"
                 "psq_st %1,56(%0),0,0"
                 :
                 : "b"(&m), "f"(lbl_803BF2F0)
                 : "memory");
}

// Translation
void fn_801952B0(Mat& m, const Vec& t)
{
    asm volatile("psq_l 1,0(%1),0,0\n\t"
                 "psq_l 2,8(%1),1,0\n\t"
                 "ps_merge10 3,2,%2\n\t"
                 "ps_merge01 4,%2,2\n\t"
                 "psq_st 3,0(%0),0,0\n\t"
                 "psq_st %2,8(%0),0,0\n\t"
                 "psq_st 4,16(%0),0,0\n\t"
                 "psq_st %2,24(%0),0,0\n\t"
                 "psq_st %2,32(%0),0,0\n\t"
                 "psq_st 3,40(%0),0,0\n\t"
                 "psq_st 1,48(%0),0,0\n\t"
                 "psq_st 2,56(%0),0,0"
                 :
                 : "b"(&m), "b"(&t), "f"(lbl_803BF2F0)
                 : "fr1", "fr2", "fr3", "fr4", "memory");
}

void fn_801952E8(Mat& m, const Vec& axis, float angle)
{
    Mat r;
    fn_801948A8(r, axis, angle);
    PSMTX44Concat(&r, &m, &m);
}

void fn_80195328(Mat& m, const Vec& axis, float angle)
{
    Mat r;
    fn_801948A8(r, axis, angle);
    PSMTX44Concat(&m, &r, &m);
}

void fn_80195368(Mat& m, const Vec& s)
{
    m.unk0[0][0] *= s.unk0;
    m.unk0[0][1] *= s.unk0;
    m.unk0[0][2] *= s.unk0;
    m.unk0[1][0] *= s.unk4;
    m.unk0[1][1] *= s.unk4;
    m.unk0[1][2] *= s.unk4;
    m.unk0[2][0] *= s.unk8;
    m.unk0[2][1] *= s.unk8;
    m.unk0[2][2] *= s.unk8;
}

void fn_801953FC(Mat& m, float s)
{
    m.unk0[0][0] *= s;
    m.unk0[0][1] *= s;
    m.unk0[0][2] *= s;
    m.unk0[1][0] *= s;
    m.unk0[1][1] *= s;
    m.unk0[1][2] *= s;
    m.unk0[2][0] *= s;
    m.unk0[2][1] *= s;
    m.unk0[2][2] *= s;
}

void fn_8019546C(Mat& m, const Vec& s)
{
    m.unk0[0][0] *= s.unk0;
    m.unk0[0][1] *= s.unk4;
    m.unk0[0][2] *= s.unk8;
    m.unk0[1][0] *= s.unk0;
    m.unk0[1][1] *= s.unk4;
    m.unk0[1][2] *= s.unk8;
    m.unk0[2][0] *= s.unk0;
    m.unk0[2][1] *= s.unk4;
    m.unk0[2][2] *= s.unk8;
    m.unk0[3][0] *= s.unk0;
    m.unk0[3][1] *= s.unk4;
    m.unk0[3][2] *= s.unk8;
}

void fn_80195530(Mat& m, float s)
{
    m.unk0[0][0] *= s;
    m.unk0[0][1] *= s;
    m.unk0[0][2] *= s;
    m.unk0[1][0] *= s;
    m.unk0[1][1] *= s;
    m.unk0[1][2] *= s;
    m.unk0[2][0] *= s;
    m.unk0[2][1] *= s;
    m.unk0[2][2] *= s;
    m.unk0[3][0] *= s;
    m.unk0[3][1] *= s;
    m.unk0[3][2] *= s;
}

void fn_801955C4(Mat& m, const Vec& s)
{
    m.unk0[0][0] *= s.unk0;
    m.unk0[0][1] *= s.unk4;
    m.unk0[0][2] *= s.unk8;
    m.unk0[1][0] *= s.unk0;
    m.unk0[1][1] *= s.unk4;
    m.unk0[1][2] *= s.unk8;
    m.unk0[2][0] *= s.unk0;
    m.unk0[2][1] *= s.unk4;
    m.unk0[2][2] *= s.unk8;
}

void fn_80195658(Mat& m, float s)
{
    m.unk0[0][0] *= s;
    m.unk0[0][1] *= s;
    m.unk0[0][2] *= s;
    m.unk0[1][0] *= s;
    m.unk0[1][1] *= s;
    m.unk0[1][2] *= s;
    m.unk0[2][0] *= s;
    m.unk0[2][1] *= s;
    m.unk0[2][2] *= s;
}

// Orthographic projections
void fn_801956C8(Mat& m, float w, float h, float n, float f)
{
    m.unk0[0][0] = 2.0f / w;
    float d = 1.0f / (n - f);
    fn_801956C8_inline(m.unk0[0][1], 0);
    fn_801956C8_inline(m.unk0[0][2], 0);
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][0], 0);
    m.unk0[1][1] = 2.0f / h;
    fn_801956C8_inline(m.unk0[1][2], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    fn_801956C8_inline(m.unk0[2][0], 0);
    fn_801956C8_inline(m.unk0[2][1], 0);
    m.unk0[2][2] = -d;
    fn_801956C8_inline(m.unk0[2][3], 0);
    fn_801956C8_inline(m.unk0[3][0], 0);
    fn_801956C8_inline(m.unk0[3][1], 0);
    m.unk0[3][2] = n * d;
    fn_801956C8_inline(m.unk0[3][3], 0x3F800000);
}

void fn_8019573C(Mat& m, float w, float h, float n, float f)
{
    m.unk0[0][0] = 2.0f / w;
    float d = -1.0f / (f - n);
    fn_801956C8_inline(m.unk0[0][1], 0);
    fn_801956C8_inline(m.unk0[0][2], 0);
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][0], 0);
    m.unk0[1][1] = 2.0f / h;
    fn_801956C8_inline(m.unk0[1][2], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    fn_801956C8_inline(m.unk0[2][0], 0);
    fn_801956C8_inline(m.unk0[2][1], 0);
    m.unk0[2][2] = d;
    fn_801956C8_inline(m.unk0[2][3], 0);
    fn_801956C8_inline(m.unk0[3][0], 0);
    fn_801956C8_inline(m.unk0[3][1], 0);
    m.unk0[3][2] = f * d;
    fn_801956C8_inline(m.unk0[3][3], 0x3F800000);
}

void fn_801957AC(Mat& m, float l, float r, float b, float t, float n, float f)
{
    // NON-MATCHING: b + t is computed before b - t in the original (scheduling)
    m.unk0[0][0] = -2.0f / (l - r);
    float d = 1.0f / (n - f);
    fn_801956C8_inline(m.unk0[0][1], 0);
    fn_801956C8_inline(m.unk0[0][2], 0);
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][0], 0);
    m.unk0[1][1] = -2.0f / (b - t);
    fn_801956C8_inline(m.unk0[1][2], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    fn_801956C8_inline(m.unk0[2][0], 0);
    fn_801956C8_inline(m.unk0[2][1], 0);
    m.unk0[2][2] = -d;
    fn_801956C8_inline(m.unk0[2][3], 0);
    m.unk0[3][0] = (l + r) / (l - r);
    m.unk0[3][1] = (b + t) / (b - t);
    m.unk0[3][2] = n * d;
    fn_801956C8_inline(m.unk0[3][3], 0x3F800000);
}

void fn_80195838(Mat& m, float l, float r, float b, float t, float n, float f)
{
    // NON-MATCHING: b + t is computed before b - t in the original (scheduling)
    m.unk0[0][0] = -2.0f / (l - r);
    float d = -1.0f / (f - n);
    fn_801956C8_inline(m.unk0[0][1], 0);
    fn_801956C8_inline(m.unk0[0][2], 0);
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][0], 0);
    m.unk0[1][1] = -2.0f / (b - t);
    fn_801956C8_inline(m.unk0[1][2], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    fn_801956C8_inline(m.unk0[2][0], 0);
    fn_801956C8_inline(m.unk0[2][1], 0);
    m.unk0[2][2] = d;
    fn_801956C8_inline(m.unk0[2][3], 0);
    m.unk0[3][0] = (l + r) / (l - r);
    m.unk0[3][1] = (b + t) / (b - t);
    m.unk0[3][2] = f * d;
    fn_801956C8_inline(m.unk0[3][3], 0x3F800000);
}

// Perspective projections
void fn_801958C0(Mat& m, float l, float r, float b, float t, float n, float f)
{
    float d = f / (n - f);
    m.unk0[0][0] = 2.0f / (r - l);
    fn_801956C8_inline(m.unk0[0][1], 0);
    fn_801956C8_inline(m.unk0[0][2], 0);
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][0], 0);
    m.unk0[1][1] = 2.0f / (t - b);
    fn_801956C8_inline(m.unk0[1][2], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    m.unk0[2][0] = (l + r) / (r - l);
    m.unk0[2][1] = (b + t) / (t - b);
    m.unk0[2][2] = d;
    fn_801956C8_inline(m.unk0[2][3], 0xBF800000);
    fn_801956C8_inline(m.unk0[3][0], 0);
    fn_801956C8_inline(m.unk0[3][1], 0);
    m.unk0[3][2] = n * d;
    fn_801956C8_inline(m.unk0[3][3], 0);
}

void fn_80195940(Mat& m, float l, float r, float b, float t, float n, float f)
{
    m.unk0[0][0] = 2.0f / (r - l);
    float d = f / (n - f);
    fn_801956C8_inline(m.unk0[0][1], 0);
    fn_801956C8_inline(m.unk0[0][2], 0);
    fn_801956C8_inline(m.unk0[0][3], 0);
    fn_801956C8_inline(m.unk0[1][0], 0);
    m.unk0[1][1] = 2.0f / (t - b);
    fn_801956C8_inline(m.unk0[1][2], 0);
    fn_801956C8_inline(m.unk0[1][3], 0);
    m.unk0[2][0] = (l + r) / (r - l);
    m.unk0[2][1] = (b + t) / (t - b);
    m.unk0[3][2] = n * d;
    m.unk0[2][2] = d + 1.0f;
    fn_801956C8_inline(m.unk0[2][3], 0xBF800000);
    fn_801956C8_inline(m.unk0[3][0], 0);
    fn_801956C8_inline(m.unk0[3][1], 0);
    fn_801956C8_inline(m.unk0[3][3], 0);
}

void fn_801959CC(Mat& m, float fovx, float fovy, float aspect, float n, float f)
{
    float x = tanf(fovx * 0.008726646f);
    float y = tanf(fovy * 0.008726646f);
    if (x > y * aspect) {
        x = y * aspect;
    } else {
        y = x / aspect;
    }
    fn_801958C0(m, -x, x, -y, y, n, f);
}

void fn_80195AEC(Mat& m, float fovx, float fovy, float aspect, float n, float f)
{
    // NON-MATCHING: the inlined fn_80195940 computes f / (n - f) last in the original
    float x = tanf(fovx * 0.008726646f);
    float y = tanf(fovy * 0.008726646f);
    if (x > y * aspect) {
        x = y * aspect;
    } else {
        y = x / aspect;
    }
    fn_80195940(m, -x, x, -y, y, n, f);
}

// Transforms a point
void fn_80195C18(const Mat& m, const Vec& in, Vec& out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[1][0] + in.unk8 * m.unk0[2][0] + m.unk0[3][0];
    float y = in.unk0 * m.unk0[0][1] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[2][1] + m.unk0[3][1];
    float z = in.unk0 * m.unk0[0][2] + in.unk4 * m.unk0[1][2] + in.unk8 * m.unk0[2][2] + m.unk0[3][2];
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
}

void fn_80195C94(const Mat& m, const Vec& in, Vec& out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[1][0] + in.unk8 * m.unk0[2][0] + m.unk0[3][0];
    float y = in.unk0 * m.unk0[0][1] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[2][1] + m.unk0[3][1];
    float z = in.unk0 * m.unk0[0][2] + in.unk4 * m.unk0[1][2] + in.unk8 * m.unk0[2][2] + m.unk0[3][2];
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
}

void fn_80195D10(const Mat& m, const Vec& in, Vec4& out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[1][0] + in.unk8 * m.unk0[2][0] + m.unk0[3][0];
    float y = in.unk0 * m.unk0[0][1] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[2][1] + m.unk0[3][1];
    float z = in.unk0 * m.unk0[0][2] + in.unk4 * m.unk0[1][2] + in.unk8 * m.unk0[2][2] + m.unk0[3][2];
    float w = in.unk0 * m.unk0[0][3] + in.unk4 * m.unk0[1][3] + in.unk8 * m.unk0[2][3] + m.unk0[3][3];
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
    out.unkC = w;
}

void fn_80195DB0(const Mat& m, const Vec4& in, Vec4& out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[1][0] + in.unk8 * m.unk0[2][0] + in.unkC * m.unk0[3][0];
    float y = in.unk0 * m.unk0[0][1] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[2][1] + in.unkC * m.unk0[3][1];
    float z = in.unk0 * m.unk0[0][2] + in.unk4 * m.unk0[1][2] + in.unk8 * m.unk0[2][2] + in.unkC * m.unk0[3][2];
    float w = in.unk0 * m.unk0[0][3] + in.unk4 * m.unk0[1][3] + in.unk8 * m.unk0[2][3] + in.unkC * m.unk0[3][3];
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
    out.unkC = w;
}

// Rotates a vector
void fn_80195E54(const Mat& m, const Vec& in, Vec& out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[1][0] + in.unk8 * m.unk0[2][0];
    float y = in.unk0 * m.unk0[0][1] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[2][1];
    float z = in.unk0 * m.unk0[0][2] + in.unk4 * m.unk0[1][2] + in.unk8 * m.unk0[2][2];
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
}

void fn_80195EB8(const Mat& m, const Vec& in, float* out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[1][0] + in.unk8 * m.unk0[2][0];
    float y = in.unk0 * m.unk0[0][1] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[2][1];
    out[0] = x;
    out[1] = y;
}

// Rotates by the transpose
void fn_80195F00(const Mat& m, const Vec& in, Vec& out)
{
    float x = in.unk0 * m.unk0[0][0] + in.unk4 * m.unk0[0][1] + in.unk8 * m.unk0[0][2];
    float y = in.unk0 * m.unk0[1][0] + in.unk4 * m.unk0[1][1] + in.unk8 * m.unk0[1][2];
    float z = in.unk0 * m.unk0[2][0] + in.unk4 * m.unk0[2][1] + in.unk8 * m.unk0[2][2];
    out.unk0 = x;
    out.unk4 = y;
    out.unk8 = z;
}

void fn_80195F64(const Mat& m, const Vec4& in, Vec4& out)
{
    Mat t;
    t = m;
    fn_80194C2C(t);
    fn_80194CF0(t, in, out);
}

int fn_80196014(const Mat& a, const Mat& b, float eps)
{
    const float* p = &a[0][0];
    const float* q = &b[0][0];
    for (int i = 0; i < 16; i++) {
        float d = p[i] - q[i];
        if (d < -eps || d > eps) {
            return 0;
        }
    }
    return 1;
}

int fn_80196058(const Mat& a, const Mat& b)
{
    const float* p = &a.unk0[0][0] - 1;
    const float* q = &b.unk0[0][0] - 1;
    int i = 16;
    do {
        if (*++p != *++q) {
            return 0;
        }
    } while (--i);
    return 1;
}
