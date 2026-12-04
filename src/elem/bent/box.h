#ifndef ELEM_BENT_BOX_H
#define ELEM_BENT_BOX_H
// The file name is made up (the original's isn't known).
// Axis-aligned and oriented boxes (elem/bent/box.cpp)
#include "elem/bent/vecmath.h"

// Empty when mMin.mX > mMax.mX
class AABox {
public:
    AABox() { makeEmpty(); }
    AABox(const Vec& min, const Vec& max) : mMin(min), mMax(max) {}
    AABox(float min, float max)
    {
        mMin.set(min, min, min);
        mMax.set(max, max, max);
    }
    void makeEmpty();
    bool isEmpty() const { return mMin.mX > mMax.mX; }
    const Vec& getMin() const { return mMin; }
    const Vec& getMax() const { return mMax; }
    void grow(const Vec& amount)  // on each side
    {
        mMin -= amount;
        mMax += amount;
    }
    bool operator==(const AABox& other) const { return mMin == other.mMin && mMax == other.mMax; }
    int contains(const Vec& point) const;
    int containsBox(const AABox& other) const;
    int overlaps(const AABox& other) const;
    int sphereContact(const Vec& center, float radius, Vec* out) const;  // overlaps the sphere
    void addPoint(const Vec& point);                          // grows it to take in the point
    void setUnion(const AABox& first, const AABox& second);        // the union
    void transformBy(const Mat& matrix, AABox& out) const;        // the bounds of the transformed box
    Vec closestPoint(const Vec& point) const;
    Vec cornerOrCenter(int i) const;  // corner i, or the center
    int overlapsSphere(const Vec& center, float radius) const;
    float distance(const Vec& point) const;
    Vec randomPoint() const;
    AABox& scale(float factor);

    /* 0x00 */ Vec mMin;
    /* 0x0C */ Vec mMax;
};

// 0x80039DD0
// Defined after the constructor, which therefore calls it (each file that constructs a box has a
// copy; the first one is in jackmain/aicombat.cpp)
inline void AABox::makeEmpty()
{
    mMin.set(3.4028235e38f, 3.4028235e38f, 3.4028235e38f);
    mMax.set(-3.4028235e38f, -3.4028235e38f, -3.4028235e38f);
}

// A box of four 16-bit coordinates
class ShortBox {
public:
    int outcode(const short* point) const;
    int outcode(const ShortBox& other) const;

    /* 0x00 */ short mMin[4];
    /* 0x08 */ short mMax[4];
};

// Two boxes of 16-bit coordinates: the minimums, then the maximums
class ShortBoxPair {
public:
    int contains(const short* point) const;  // bit 0: box 0 contains it, bit 1: box 1
    int overlaps(const ShortBox& other) const;  // the same for overlapping

    /* 0x00 */ short mMin0[3];
    /* 0x06 */ short mMin1[3];
    /* 0x0C */ short mMax0[3];
    /* 0x12 */ short mMax1[3];
};

class OrientedBox {
public:
    OrientedBox& setBounds(const Vec& min, const Vec& max);
    OrientedBox& fromCapsule(const Vec& from, const Vec& to, float radius, float endRadius);  // a capsule's bounds
    int containsPoint(const Vec& p) const;                // contains the point
    int overlapsBox(const OrientedBox& b) const;        // overlaps
    int overlapsAABox(const AABox& b) const;              // overlaps
    int whichOverlaps(const ShortBoxPair& b) const;       // which of the boxes it overlaps
    Vec cornerOf(int i) const;                       // corner i
    Vec randomPoint() const;

    /* 0x00 */ Mat mTransform;  // the axes in the rows, the center in the last one
    /* 0x40 */ Vec mHalfSize;
};

#endif
