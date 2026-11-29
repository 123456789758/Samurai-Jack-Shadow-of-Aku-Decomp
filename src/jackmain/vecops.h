#ifndef JACKMAIN_VECOPS_H
#define JACKMAIN_VECOPS_H
// Vector arithmetic the game files use (the engine files define their own copies; += and -= are
// Vec members). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

// Divides by the reciprocal, which the original computes at run time even for a literal
// (unk_80006514.cpp's midpoint `/ 2.0f`: a pool load of each constant and an fdivs)
static inline Vec operator/(const Vec& a, float s)
{
    return a * (1.0f / s);
}

static inline float fn_vecops_inline(const Vec& a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

static inline float fn_vecops_inline5(float x)  // reciprocal square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    e = -(e * e * x - lbl_803BF300) * (e * lbl_803BF2F4);
    return e;
}

static inline void fn_vecops_inline2(Vec& v, float len)  // scales it to that length
{
    float l = v.fn_80194800_inline2();
    if (l != 0.0f) {
        v *= len * fn_vecops_inline5(l);
    }
}

static inline void fn_vecops_inline6(Vec& v)  // normalizes it (the engine's reciprocal square root)
{
    float l = v.fn_80194800_inline2();
    if (l != 0.0f) {
        v *= fn_80194800_inline(l);
    }
}

static inline float fn_vecops_inline3(const Vec& a, const Vec& b)  // distance
{
    float x = a.unk0 - b.unk0;
    float y = a.unk4 - b.unk4;
    float z = a.unk8 - b.unk8;
    return fn_80194800_inline6(x * x + y * y + z * z);
}

static inline Vec fn_vecops_inline4(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

#endif
