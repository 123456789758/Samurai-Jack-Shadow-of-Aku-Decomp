#ifndef JACKMAIN_VECOPS_H
#define JACKMAIN_VECOPS_H
// The file name is made up (the original's isn't known).
// Vector arithmetic the game files use (the engine files define their own copies; += and -= are Vec
// members). The names are made up.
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

static inline float dotProduct(const Vec& left, const Vec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

// The reciprocal square root: the estimate and one Newton step
static inline float rsqrtNewton(float value)
{
    float est;
    asm("frsqrte %0,%1" : "=f"(est) : "f"(value));
    est = -(est * est * value - g_floatThree) * (est * g_floatHalf);
    return est;
}

static inline void scaleToLength(Vec& vec, float len)
{
    float lenSq = vec.lengthSquared();
    if (lenSq != 0.0f) {
        vec *= len * rsqrtNewton(lenSq);
    }
}

static inline void normalizeVec(Vec& vec)  // with the engine's reciprocal square root
{
    float lenSq = vec.lengthSquared();
    if (lenSq != 0.0f) {
        vec *= fastRsqrt(lenSq);
    }
}

static inline float distanceBetween(const Vec& left, const Vec& right)
{
    float deltaX = left.mX - right.mX;
    float deltaY = left.mY - right.mY;
    float deltaZ = left.mZ - right.mZ;
    return fastSqrt(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
}

static inline Vec crossProduct(const Vec& left, const Vec& right)
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ, left.mX * right.mY - left.mY * right.mX);
}

#endif
