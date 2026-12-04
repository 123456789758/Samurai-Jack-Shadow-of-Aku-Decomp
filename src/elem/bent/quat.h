#ifndef ELEM_BENT_QUAT_H
#define ELEM_BENT_QUAT_H
// The file name is made up (the original's isn't known).
// Quaternions (elem/bent/quat.cpp)
#include "elem/bent/vecmath.h"

class Quat {
public:
    Quat() {}
    Quat(float x, float y, float z, float w)
    {
        mX = x;
        mY = y;
        mZ = z;
        mW = w;
    }
    Quat(const Quat& other)
    {
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
        mW = other.mW;
    }
    Quat& operator=(const Quat& other)
    {
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
        mW = other.mW;
        return *this;
    }
    explicit Quat(const Mat& rotation) { setFromMatrix(rotation); }
    float& operator[](int index) { return (&mX)[index]; }
    bool operator!=(const Quat& other) const
    {
        return mX != other.mX || mY != other.mY || mZ != other.mZ || mW != other.mW;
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
    const float& operator[](int index) const { return (&mX)[index]; }
    float lengthSquared() const { return mX * mX + mY * mY + mZ * mZ + mW * mW; }
    Quat inverse() const
    {
        float scale = -(1.0f / lengthSquared());
        return Quat(mX * scale, mY * scale, mZ * scale, -mW * scale);
    }

    Quat& operator*=(const Quat& other);
    void setFromMatrix(const Mat& rotation);
    void setFromScaledMatrix(const Mat& rotation);
    void toMatrix(Mat& out) const;
    Vec fn_8018DCDC(int axis) const;  // one axis of the rotation
    Quat scaleAngle(float factor) const;
    void rotate(const Vec& in, Vec& out) const;
    unsigned long fn_8018EA34() const;  // packed into 32 bits
    void fn_8018EBE0(unsigned long packed);  // unpacked
    void toRotation(Mat& out) const;
    inline void toRotationInline(Mat& out) const;
    void toTransform(const Vec& position, Mat& out) const;
    Vec getXAxis() const;
    Vec getYAxis() const;
    Vec getZAxis() const;
    void clampAngle(float maxAngle);

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mZ;
    /* 0x0C */ float mW;
};

Quat operator*(const Quat& first, const Quat& second);

#endif
