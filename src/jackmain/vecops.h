#ifndef JACKMAIN_VECOPS_H
#define JACKMAIN_VECOPS_H
// The file name is made up (the original's isn't known).
// Vector arithmetic the game files use (the engine files define their own copies; += and -= are Vec
// members). The names are made up, and the unmatched functions keep their address names.
#include "elem/bent/vecmath.h"

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

// Divides by the reciprocal, which the original computes at run time even for a literal
// (aimonsters.cpp's midpoint `/ 2.0f`: a pool load of each constant and an fdivs)
static inline Vec operator/(const Vec& a, float s)
{
    return a * (1.0f / s);
}

static inline float fn_vecops_inline(const Vec& a, const Vec& b)  // dot
{
    return a.mX * b.mX + a.mY * b.mY + a.mZ * b.mZ;
}

static inline float fn_vecops_inline5(float x)  // reciprocal square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    e = -(e * e * x - g_floatThree) * (e * g_floatHalf);
    return e;
}

static inline void fn_vecops_inline2(Vec& v, float len)  // scales it to that length
{
    float l = v.lengthSquared();
    if (l != 0.0f) {
        v *= len * fn_vecops_inline5(l);
    }
}

static inline void fn_vecops_inline6(Vec& v)  // normalizes it (the engine's reciprocal square root)
{
    float l = v.lengthSquared();
    if (l != 0.0f) {
        v *= fastRsqrt(l);
    }
}

static inline float fn_vecops_inline3(const Vec& a, const Vec& b)  // distance
{
    float x = a.mX - b.mX;
    float y = a.mY - b.mY;
    float z = a.mZ - b.mZ;
    return fastSqrt(x * x + y * y + z * z);
}

static inline Vec fn_vecops_inline4(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, a.mZ * b.mX - a.mX * b.mZ, a.mX * b.mY - a.mY * b.mX);
}

#endif
