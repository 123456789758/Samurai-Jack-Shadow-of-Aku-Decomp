// The file name is made up (the original's isn't known).
// Vectors and 4x4 matrices (elem/bent/vecmath.cpp). Matrices use row vectors: a point is
// transformed as p * M, and the translation is row 3.
#ifndef ELEM_BENT_VECMATH_H
#define ELEM_BENT_VECMATH_H

#include <math.h>

// Shared float constants, read from small data
extern float g_floatZero;  // 0.0f (elem/bent/scope.cpp)
extern float g_floatHalf;  // 0.5f (elem/bent/quat.cpp)
extern float g_floatThree;  // 3.0f

// One Newton step on the hardware reciprocal square root estimate
static inline float fastRsqrt(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float half = estimate * g_floatHalf;
    return -(estimate * estimate * value - g_floatThree) * half;
}

// Square root: x times the reciprocal square root, 0 for 0
static inline float fastSqrt(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float squared = estimate * estimate;
    float half = estimate * g_floatHalf;
    estimate = -(squared * value - g_floatThree) * half;
    float result = value * estimate;
    asm("fsel %0,%0,%0,%1" : "+f"(result) : "f"(value));
    return result;
}

// Stores a float constant's bits with an integer store
static inline void setFloatBits(float& value, unsigned int bits)
{
    *(unsigned int*)&value = bits;
}

class Vec {
public:
    Vec() {}
    Vec(float x, float y, float z)
    {
        mX = x;
        mY = y;
        mZ = z;
    }
    Vec(const Vec& other)
    {
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
    }
    void set(float x, float y, float z)
    {
        mX = x;
        mY = y;
        mZ = z;
    }
    Vec operator-() const { return Vec(-mX, -mY, -mZ); }
    Vec operator*(float scale) const { return Vec(mX * scale, mY * scale, mZ * scale); }
    Vec& operator*=(float scale)
    {
        mX *= scale;
        mY *= scale;
        mZ *= scale;
        return *this;
    }
    Vec& operator+=(const Vec& other)
    {
        mX += other.mX;
        mY += other.mY;
        mZ += other.mZ;
        return *this;
    }
    Vec& operator-=(const Vec& other)
    {
        mX -= other.mX;
        mY -= other.mY;
        mZ -= other.mZ;
        return *this;
    }
    float& operator[](int i) { return (&mX)[i]; }
    const float& operator[](int i) const { return (&mX)[i]; }
    bool operator==(const Vec& other) const { return mX == other.mX && mY == other.mY && mZ == other.mZ; }
    bool operator!=(const Vec& other) const { return mX != other.mX || mY != other.mY || mZ != other.mZ; }
    float lengthSquared() const { return mX * mX + mY * mY + mZ * mZ; }
    Vec normalized() const
    {
        float lengthSq = lengthSquared();
        if (lengthSq != 0.0f) {
            return *this * fastRsqrt(lengthSq);
        }
        return *this;
    }

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mZ;
};

class Vec4 {
public:
    Vec4() {}
    Vec4(float x, float y, float z, float w)
    {
        mX = x;
        mY = y;
        mZ = z;
        mW = w;
    }
    Vec4(const Vec& xyz, float w)
    {
        mX = xyz.mX;
        mY = xyz.mY;
        mZ = xyz.mZ;
        mW = w;
    }
    Vec4(const Vec4& other)
    {
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
        mW = other.mW;
    }
    Vec4& operator=(const Vec4& other)
    {
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
        mW = other.mW;
        return *this;
    }
    void set(float x, float y, float z, float w)
    {
        mX = x;
        mY = y;
        mZ = z;
        mW = w;
    }
    void set(const Vec& xyz, float w)
    {
        mX = xyz.mX;
        mY = xyz.mY;
        mZ = xyz.mZ;
        mW = w;
    }
    float& operator[](int i) { return (&mX)[i]; }
    const float& operator[](int i) const { return (&mX)[i]; }
    float dot(const Vec4& other) const { return mX * other.mX + mY * other.mY + mZ * other.mZ + mW * other.mW; }

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mZ;
    /* 0x0C */ float mW;
};

static inline float absValue(float value)
{
    return fabsf(value);
}

// x wrapped into [lo, hi). The original computes hi - lo at run time, so the bounds were this
// inline's parameters, not literals (jackmain/aicontroller.cpp's turning helpers).
static inline float wrapValue(float value, float low, float high)
{
    float result = fmodf(value - low, high - low);
    if (result < 0.0f) {
        result += high - low;
    }
    return result + low;
}

class Mat {
public:
    Mat() {}
    Mat(float diagonal)
    {
        mValues[0][0] = diagonal;
        mValues[0][1] = 0.0f;
        mValues[0][2] = 0.0f;
        mValues[0][3] = 0.0f;
        mValues[1][0] = 0.0f;
        mValues[1][1] = diagonal;
        mValues[1][2] = 0.0f;
        mValues[1][3] = 0.0f;
        mValues[2][0] = 0.0f;
        mValues[2][1] = 0.0f;
        mValues[2][2] = diagonal;
        mValues[2][3] = 0.0f;
        mValues[3][0] = 0.0f;
        mValues[3][1] = 0.0f;
        mValues[3][2] = 0.0f;
        mValues[3][3] = diagonal;
    }
    float* operator[](int i) { return mValues[i]; }
    const float* operator[](int i) const { return mValues[i]; }
    Vec4 getRow(int row) const { return *(const Vec4*)mValues[row]; }
    void setRow(int row, const Vec4& value)
    {
        mValues[row][0] = value.mX;
        mValues[row][1] = value.mY;
        mValues[row][2] = value.mZ;
        mValues[row][3] = value.mW;
    }
    void setColumn(int column, float row0, float row1, float row2, float row3)
    {
        mValues[0][column] = row0;
        mValues[1][column] = row1;
        mValues[2][column] = row2;
        mValues[3][column] = row3;
    }
    void setColumn(int column, const Vec& value) { setColumn(column, value.mX, value.mY, value.mZ, 0.0f); }
    void setColumn(int column, const Vec4& value) { setColumn(column, value.mX, value.mY, value.mZ, value.mW); }
    void setTranslation(const Vec& value)
    {
        mValues[3][0] = value.mX;
        mValues[3][1] = value.mY;
        mValues[3][2] = value.mZ;
    }

    /* 0x00 */ float mValues[4][4];  // [row][column]
};

extern Mat g_identity;

void transformPoint(const Mat& m, const Vec& in, Vec& out);  // in * m, with the translation

#endif
