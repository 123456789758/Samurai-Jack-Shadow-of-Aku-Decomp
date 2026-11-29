// 4x4 matrices and vectors (elem/bent/unk_80194800.cpp). All names are placeholders (see CLAUDE.md).
#ifndef ELEM_BENT_UNK_80194800_H
#define ELEM_BENT_UNK_80194800_H

#include <math.h>

extern float lbl_803BF2F0;  // 0.0f (elem/bent/unk_80180B00.cpp)
extern float lbl_803BF2F4;  // 0.5f (elem/bent/unk_8018D6C8.cpp)
extern float lbl_803BF300;  // 3.0f

// One Newton step on the hardware reciprocal square root estimate
static inline float fn_80194800_inline(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float h = e * lbl_803BF2F4;
    return -(e * e * x - lbl_803BF300) * h;
}

// Square root: x times the reciprocal square root, 0 for 0
static inline float fn_80194800_inline6(float x)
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

// Stores a float constant's bits with an integer store
static inline void fn_801956C8_inline(float& f, unsigned int bits)
{
    *(unsigned int*)&f = bits;
}

class Class_80194800_Vec {
public:
    Class_80194800_Vec() {}
    Class_80194800_Vec(float x, float y, float z)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
    }
    Class_80194800_Vec(const Class_80194800_Vec& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
    }
    void fn_80194800_inline4(float x, float y, float z)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
    }
    Class_80194800_Vec operator-() const { return Class_80194800_Vec(-unk0, -unk4, -unk8); }
    Class_80194800_Vec operator*(float s) const { return Class_80194800_Vec(unk0 * s, unk4 * s, unk8 * s); }
    Class_80194800_Vec& operator*=(float s)
    {
        unk0 *= s;
        unk4 *= s;
        unk8 *= s;
        return *this;
    }
    Class_80194800_Vec& operator+=(const Class_80194800_Vec& o)
    {
        unk0 += o.unk0;
        unk4 += o.unk4;
        unk8 += o.unk8;
        return *this;
    }
    Class_80194800_Vec& operator-=(const Class_80194800_Vec& o)
    {
        unk0 -= o.unk0;
        unk4 -= o.unk4;
        unk8 -= o.unk8;
        return *this;
    }
    float& operator[](int i) { return (&unk0)[i]; }
    const float& operator[](int i) const { return (&unk0)[i]; }
    bool operator==(const Class_80194800_Vec& o) const { return unk0 == o.unk0 && unk4 == o.unk4 && unk8 == o.unk8; }
    bool operator!=(const Class_80194800_Vec& o) const { return unk0 != o.unk0 || unk4 != o.unk4 || unk8 != o.unk8; }
    float fn_80194800_inline2() const { return unk0 * unk0 + unk4 * unk4 + unk8 * unk8; }  // length squared
    Class_80194800_Vec fn_80194800_inline3() const  // normalized
    {
        float l = fn_80194800_inline2();
        if (l != 0.0f) {
            return *this * fn_80194800_inline(l);
        }
        return *this;
    }

    float unk0;
    float unk4;
    float unk8;
};

class Class_80194800_Vec4 {
public:
    Class_80194800_Vec4() {}
    Class_80194800_Vec4(float x, float y, float z, float w)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
        unkC = w;
    }
    Class_80194800_Vec4(const Class_80194800_Vec& v, float w)
    {
        unk0 = v.unk0;
        unk4 = v.unk4;
        unk8 = v.unk8;
        unkC = w;
    }
    Class_80194800_Vec4(const Class_80194800_Vec4& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
        unkC = o.unkC;
    }
    Class_80194800_Vec4& operator=(const Class_80194800_Vec4& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
        unkC = o.unkC;
        return *this;
    }
    void fn_80194800_inline8(float x, float y, float z, float w)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
        unkC = w;
    }
    void fn_80194800_inline9(const Class_80194800_Vec& v, float w)
    {
        unk0 = v.unk0;
        unk4 = v.unk4;
        unk8 = v.unk8;
        unkC = w;
    }
    float& operator[](int i) { return (&unk0)[i]; }
    const float& operator[](int i) const { return (&unk0)[i]; }
    float fn_80194CF0_inline(const Class_80194800_Vec4& v) const { return unk0 * v.unk0 + unk4 * v.unk4 + unk8 * v.unk8 + unkC * v.unkC; }  // dot

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

typedef Class_80194800_Vec Vec;

static inline float fn_80194800_inline5(float x)
{
    return fabsf(x);
}
typedef Class_80194800_Vec4 Vec4;

// x wrapped into [lo, hi). The original computes hi - lo at run time, so the bounds were this
// inline's parameters, not literals (jackmain/unk_8003F26C.cpp's turning helpers).
static inline float fn_80194800_inline7(float x, float lo, float hi)
{
    float r = fmodf(x - lo, hi - lo);
    if (r < 0.0f) {
        r += hi - lo;
    }
    return r + lo;
}

class Class_80194800_Mat {
public:
    Class_80194800_Mat() {}
    Class_80194800_Mat(float d)  // d on the diagonal
    {
        unk0[0][0] = d;
        unk0[0][1] = 0.0f;
        unk0[0][2] = 0.0f;
        unk0[0][3] = 0.0f;
        unk0[1][0] = 0.0f;
        unk0[1][1] = d;
        unk0[1][2] = 0.0f;
        unk0[1][3] = 0.0f;
        unk0[2][0] = 0.0f;
        unk0[2][1] = 0.0f;
        unk0[2][2] = d;
        unk0[2][3] = 0.0f;
        unk0[3][0] = 0.0f;
        unk0[3][1] = 0.0f;
        unk0[3][2] = 0.0f;
        unk0[3][3] = d;
    }
    float* operator[](int i) { return unk0[i]; }
    const float* operator[](int i) const { return unk0[i]; }
    Vec4 fn_80194CF0_inline2(int i) const { return *(const Vec4*)unk0[i]; }  // row
    void fn_80194CF0_inline3(int i, const Vec4& v)  // sets a row
    {
        unk0[i][0] = v.unk0;
        unk0[i][1] = v.unk4;
        unk0[i][2] = v.unk8;
        unk0[i][3] = v.unkC;
    }
    void fn_80194E1C_inline(int c, float a, float b, float d, float e)  // column
    {
        unk0[0][c] = a;
        unk0[1][c] = b;
        unk0[2][c] = d;
        unk0[3][c] = e;
    }
    void fn_801949D4_inline(int c, const Vec& v) { fn_80194E1C_inline(c, v.unk0, v.unk4, v.unk8, 0.0f); }  // column
    void fn_801949D4_inline2(int c, const Vec4& v) { fn_80194E1C_inline(c, v.unk0, v.unk4, v.unk8, v.unkC); }  // column
    void fn_80194C2C_inline2(const Vec& v)
    {
        unk0[3][0] = v.unk0;
        unk0[3][1] = v.unk4;
        unk0[3][2] = v.unk8;
    }

    float unk0[4][4];
};

typedef Class_80194800_Mat Mat;

extern Mat lbl_8038AE7C;  // identity

void fn_80195C18(const Mat& m, const Vec& in, Vec& out);  // transforms a point

#endif
