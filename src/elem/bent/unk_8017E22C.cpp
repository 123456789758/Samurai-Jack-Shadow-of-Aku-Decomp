#pragma implementation "unk_8017CF2C.h"
#pragma implementation "unk_8017CF2C_inl.h"
#line 2 "c:/ad/jack/src/elem/bent/unk_8017E22C.cpp"
// The bounding box tree's helpers (the inline functions of unk_8017CF2C.h), axis-aligned and
// oriented boxes. Built at -O2: the calls between its functions aren't inlined.
#include <new>

#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_8017CF2C_inl.h"

float randomFloat(float lo, float hi);  // elem/bent/unk_80194040.cpp
void makeTranslation(Mat& m, const Vec& t);  // elem/bent/unk_80194800.cpp

static inline float squareRoot(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float estimateSq = estimate * estimate;
    float half = estimate * g_floatHalf;
    estimate = -(estimateSq * value - g_floatThree) * half;
    float result = value * estimate;
    asm("fsel %0,%0,%0,%1" : "+f"(result) : "f"(value));
    return result;
}

static inline float clampBetween(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

static inline void clampInto(float& out, float value, float low, float high)
{
    out = value > low ? (value < high ? value : high) : low;
}

// The min and max keep their branches (fcmpu, cror, then a branch): the jump skips "second = first" when
// the test fails, and a float test can't be reversed, so jump.c doesn't make an fsel of it.
static inline float minOf(float first, float second)
{
    if (second >= first) {
        second = first;
    }
    return second;
}

static inline float maxOf(float first, float second)
{
    if (second <= first) {
        second = first;
    }
    return second;
}

static inline Vec operator+(const Vec& first, const Vec& second)
{
    return Vec(first.mX + second.mX, first.mY + second.mY, first.mZ + second.mZ);
}

static inline Vec operator-(const Vec& first, const Vec& second)
{
    return Vec(first.mX - second.mX, first.mY - second.mY, first.mZ - second.mZ);
}

static inline Vec crossProduct(const Vec& first, const Vec& second)
{
    return Vec(first.mY * second.mZ - second.mY * first.mZ, second.mX * first.mZ - second.mZ * first.mX, first.mX * second.mY - first.mY * second.mX);
}

static inline Vec& rowRef(Mat& matrix, int row)
{
    return *(Vec*)matrix.mValues[row];
}

static inline const Vec& rowOf(const Mat& matrix, int row)
{
    return *(const Vec*)matrix.mValues[row];
}

static inline const Vec& xyzOf(const Vec4& vec)
{
    return *(const Vec*)&vec;
}

static inline float dotProduct(const Vec& first, const Vec& second)
{
    return (first.mX * second.mX) + (first.mY * second.mY) + second.mZ * first.mZ;
}

// 0x8017E4E8
int BoxTree::getDepth(const BoxTreeNode* node) const
{
    int depth = 0;
    for (BoxTreeBranch* branch = node->mParent; branch != 0; branch = branch->mParent) {
        depth++;
    }
    return depth;
}

// 0x8017E50C
// The loop's body was compiled out (a debug print?)
void BoxTree::walkToRoot(const BoxTreeNode* node) const
{
    for (BoxTreeBranch* branch = node->mParent; branch != 0; branch = branch->mParent) {
    }
}

// 0x8017E528
// The overlapping leaf pairs under node
void BoxTree::collectPairsWithin(BoxTreeLeafVector& out, BoxTreeNode* node)
{
    if (!node->isLeaf()) {
        BoxTreeBranch* branch = (BoxTreeBranch*)node;
        collectPairsWithin(out, branch->mChildren[0]);
        collectPairsWithin(out, branch->mChildren[1]);
        collectPairs(out, branch->mChildren[0], branch->mChildren[1]);
    }
}

// 0x8017E590
BoxTreeIterator BoxTree::end()
{
    BoxTreeIterator it;
    it.mNode = &mSentinel;
    return it;
}

// 0x8017E59C
// The first leaf after the sentinel
BoxTreeIterator BoxTree::begin()
{
    BoxTreeIterator it;
    it.mNode = &mSentinel;
    it.next();
    return it;
}

// 0x8017E5E0
void BoxTreeIterator::next()
{
    BoxTreeNode* node = mNode;
    for (;;) {
        BoxTreeBranch* parent = node->mParent;
        if (parent == 0) {
            break;
        }
        if (node != parent->mChildren[1]) {
            node = parent->mChildren[1];
            break;
        }
        node = node->mParent;
    }
    while (!node->isLeaf()) {
        node = ((BoxTreeBranch*)node)->mChildren[0];
    }
    mNode = node;
}

// 0x8017E624
void BoxTreeIterator::previous()
{
    BoxTreeNode* node = mNode;
    for (;;) {
        BoxTreeBranch* parent = node->mParent;
        if (parent == 0) {
            break;
        }
        if (node != parent->mChildren[0]) {
            node = parent->mChildren[0];
            break;
        }
        node = node->mParent;
    }
    while (!node->isLeaf()) {
        node = ((BoxTreeBranch*)node)->mChildren[1];
    }
    mNode = node;
}

// 0x8017E668
// A bit for each side the point is outside of: bits 0-3 below the minimum, 4-7 above the maximum
// (a z below also sets bit 0)
int ShortBox::outcode(const short* point) const
{
    int code = (unsigned int)(point[0] - mMin[0]) >> 31;
    code |= ((unsigned int)(point[1] - mMin[1]) >> 30) & 2;
    code |= ((point[2] - mMin[2]) >> 31) & 5;
    code |= ((unsigned int)(point[3] - mMin[3]) >> 28) & 8;
    code |= ((unsigned int)(mMax[0] - point[0]) >> 27) & 16;
    code |= ((unsigned int)(mMax[1] - point[1]) >> 26) & 32;
    code |= ((unsigned int)(mMax[2] - point[2]) >> 25) & 64;
    code |= ((unsigned int)(mMax[3] - point[3]) >> 24) & 128;
    return code;
}

// 0x8017E70C
// The same for a box
int ShortBox::outcode(const ShortBox& other) const
{
    int code = (unsigned int)(other.mMax[0] - mMin[0]) >> 31;
    code |= ((unsigned int)(other.mMax[1] - mMin[1]) >> 30) & 2;
    code |= ((other.mMax[2] - mMin[2]) >> 31) & 5;
    code |= ((unsigned int)(other.mMax[3] - mMin[3]) >> 28) & 8;
    code |= ((unsigned int)(mMax[0] - other.mMin[0]) >> 27) & 16;
    code |= ((unsigned int)(mMax[1] - other.mMin[1]) >> 26) & 32;
    code |= ((unsigned int)(mMax[2] - other.mMin[2]) >> 25) & 64;
    code |= ((unsigned int)(mMax[3] - other.mMin[3]) >> 24) & 128;
    return code;
}

// 0x8017E7B0
int AABox::contains(const Vec& point) const
{
    return point.mX >= getMin().mX && point.mX <= getMax().mX &&
           point.mY >= getMin().mY && point.mY <= getMax().mY &&
           point.mZ >= getMin().mZ && point.mZ <= getMax().mZ;
}

// 0x8017E830
int AABox::containsBox(const AABox& other) const
{
    return other.getMin().mX >= getMin().mX && other.getMax().mX <= getMax().mX &&
           other.getMin().mY >= getMin().mY && other.getMax().mY <= getMax().mY &&
           other.getMin().mZ >= getMin().mZ && other.getMax().mZ <= getMax().mZ;
}

// 0x8017E8C0
int AABox::overlaps(const AABox& other) const
{
    return getMin().mX <= other.getMax().mX && other.getMin().mX <= getMax().mX &&
           getMin().mY <= other.getMax().mY && other.getMin().mY <= getMax().mY &&
           getMin().mZ <= other.getMax().mZ && other.getMin().mZ <= getMax().mZ;
}

static inline void clampPoint(const AABox& box, Vec& out, const Vec& point)  // the closest point
{
    out.mX = clampBetween(point.mX, box.mMin.mX, box.getMax().mX);
    out.mY = clampBetween(point.mY, box.mMin.mY, box.getMax().mY);
    out.mZ = clampBetween(point.mZ, box.mMin.mZ, box.getMax().mZ);
}

static inline float distanceSquared(const Vec& first, const Vec& second)  // distance squared
{
    float deltaX = first.mX - second.mX;
    float deltaY = first.mY - second.mY;
    float deltaZ = first.mZ - second.mZ;
    return deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
}

// NON-MATCHING: 16 of 68 instructions differ.
int AABox::fn_8017E950(const Vec& c, float r, Vec* out) const
{
    Vec q;
    clampPoint(*this, q, c);
    if (distanceSquared(c, q) <= r * r) {
        if (out != 0) {
            *out = q;
        }
        return 1;
    }
    return 0;
}

// NON-MATCHING: an if/else is laid out the other way round; 24 of 43 instructions differ.
void AABox::fn_8017EA60(const Vec& p)
{
    mMin.mX = minOf(p.mX, mMin.mX);
    mMin.mY = minOf(p.mY, mMin.mY);
    mMin.mZ = minOf(p.mZ, mMin.mZ);
    mMax.mX = maxOf(p.mX, mMax.mX);
    mMax.mY = maxOf(p.mY, mMax.mY);
    mMax.mZ = maxOf(p.mZ, mMax.mZ);
}

// NON-MATCHING: an if/else is laid out the other way round; 22 of 45 instructions differ.
void AABox::fn_8017EB0C(const AABox& a, const AABox& b)
{
    mMin.mX = minOf(a.mMin.mX, b.mMin.mX);
    mMin.mY = minOf(a.mMin.mY, b.mMin.mY);
    mMin.mZ = minOf(a.mMin.mZ, b.mMin.mZ);
    mMax.mX = maxOf(a.getMax().mX, b.getMax().mX);
    mMax.mY = maxOf(a.getMax().mY, b.getMax().mY);
    mMax.mZ = maxOf(a.getMax().mZ, b.getMax().mZ);
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& point)
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

void AABox::fn_8017EBC0(const Mat& m, AABox& out) const
{
    if (isEmpty()) {
        out.makeEmpty();
        return;
    }
    Vec c = transformedPoint(m, mMin);
    Vec ex = rowOf(m, 0) * (mMax.mX - mMin.mX);
    Vec ey = rowOf(m, 1) * (mMax.mY - mMin.mY);
    Vec ez = rowOf(m, 2) * (mMax.mZ - mMin.mZ);
    out.mMax = out.mMin = c;
    out.fn_8017EA60(c + ex);
    out.fn_8017EB0C(out, AABox(out.mMin + ey, out.mMax + ey));
    out.fn_8017EB0C(out, AABox(out.mMin + ez, out.mMax + ez));
}

// 0x8017EE70
Vec AABox::closestPoint(const Vec& point) const
{
    return Vec(clampBetween(point.mX, mMin.mX, getMax().mX), clampBetween(point.mY, mMin.mY, getMax().mY),
               clampBetween(point.mZ, mMin.mZ, getMax().mZ));
}

// NON-MATCHING: 48 of 84 instructions differ (ours has 1 fewer).
Vec AABox::fn_8017EF0C(int i) const
{
    switch (i) {
    case 0:
        return mMin;
    case 2:
        return Vec(mMax.mX, mMax.mY, mMin.mZ);
    case 1:
        return Vec(mMax.mX, mMin.mY, mMin.mZ);
    case 3:
        return Vec(mMin.mX, mMax.mY, mMin.mZ);
    case 5:
        return Vec(mMax.mX, mMin.mY, mMax.mZ);
    case 4:
        return Vec(mMin.mX, mMin.mY, mMax.mZ);
    case 7:
        return Vec(mMin.mX, mMax.mY, mMax.mZ);
    case 6:
        return mMax;
    }
    return (mMin + mMax) * 0.5f;
}

// 0x8017F05C
// An axis-aligned box
OrientedBox& OrientedBox::setBounds(const Vec& min, const Vec& max)
{
    mHalfSize = (max - min) * 0.5f;
    makeTranslation(mTransform, (max + min) * 0.5f);
    return *this;
}

OrientedBox& OrientedBox::fn_8017F14C(const Vec& a, const Vec& b, float r, float r2)
{
    // NON-MATCHING: the original keeps a branch for the default radius (ours is a pair of
    // fsel). It also reuses d for cross(up, d) (normalized in place, then row 0), with up built
    // in each arm of a conditional argument; that form is closer but objdiff aligns it worse.
    if (r2 == -1.0f) {
        r2 = r;
    }
    Vec d;
    d = (b - a) * 0.5f + a;
    rowRef(mTransform, 3) = d;
    d = b - a;
    float h = squareRoot(d.lengthSquared()) * 0.5f;
    float l = d.lengthSquared();
    if (l != 0.0f) {
        d *= fastRsqrt(l);
    }
    rowRef(mTransform, 1) = d;
    Vec up;
    if (absValue(d.mZ) > 0.9f) {
        up.set(0.0f, 1.0f, 0.0f);
    } else {
        up = Vec(0.0f, 0.0f, 1.0f);
    }
    rowRef(mTransform, 0) = crossProduct(up, d).normalized();
    rowRef(mTransform, 2) = crossProduct(rowOf(mTransform, 0), rowOf(mTransform, 1));
    mTransform.mValues[0][3] = 0.0f;
    mTransform.mValues[3][3] = 1.0f;
    mTransform.mValues[2][3] = 0.0f;
    mTransform.mValues[1][3] = 0.0f;
    mHalfSize.mX = h + r;
    mHalfSize.mY = r + h;
    mHalfSize.mZ = h + r2;
    return *this;
}

int OrientedBox::fn_8017F4C8(const Vec& p) const
{
    // NON-MATCHING: the original has d at the frame base (0x8) and the row at 0x18, and reads d
    // through a pointer register in the dot product; declaring d first adds a temporary
    Vec4 r = mTransform.getRow(3);
    const Vec& v = *(const Vec*)&r;
    Vec d = p - v;
    for (int i = 0; i < 3; i++) {
        r = *(const Vec4*)mTransform.mValues[i];
        if (absValue(dotProduct(d, v)) > (&mHalfSize.mX)[i]) {
            return 0;
        }
    }
    return 1;
}

// Separating axes. NON-MATCHING: the original's stack frame is 0x10 bytes larger; 376 of 399
// instructions differ (ours has 11 fewer).
int OrientedBox::fn_8017F5A8(const OrientedBox& b) const
{
    Vec t;
    t = xyzOf(mTransform.getRow(3)) - xyzOf(b.mTransform.getRow(3));
    float R[3][3];
    float AR[3][3];
    float T[3];
    bool parallel = false;
    const float* ea = &mHalfSize.mX;
    const float* eb = &b.mHalfSize.mX;

    for (int j = 0; j < 3; j++) {
        R[0][j] = dotProduct(rowOf(mTransform, 0), rowOf(b.mTransform, j));
        AR[0][j] = absValue(R[0][j]);
        if (AR[0][j] > 0.999999f) {
            parallel = true;
        }
    }
    T[0] = dotProduct(rowOf(mTransform, 0), t);
    if (absValue(T[0]) > ea[0] + AR[0][0] * eb[0] + eb[1] * AR[0][1] + AR[0][2] * eb[2]) {
        return 0;
    }
    for (int j = 0; j < 3; j++) {
        R[1][j] = dotProduct(rowOf(mTransform, 1), rowOf(b.mTransform, j));
        AR[1][j] = absValue(R[1][j]);
        if (AR[1][j] > 0.999999f) {
            parallel = true;
        }
    }
    T[1] = dotProduct(rowOf(mTransform, 1), t);
    if (absValue(T[1]) > ea[1] + eb[0] * AR[1][0] + eb[1] * AR[1][1] + eb[2] * AR[1][2]) {
        return 0;
    }
    for (int j = 0; j < 3; j++) {
        R[2][j] = dotProduct(rowOf(mTransform, 2), rowOf(b.mTransform, j));
        AR[2][j] = absValue(R[2][j]);
        if (AR[2][j] > 0.999999f) {
            parallel = true;
        }
    }
    T[2] = dotProduct(rowOf(mTransform, 2), t);
    if (absValue(T[2]) > ea[2] + eb[0] * AR[2][0] + eb[1] * AR[2][1] + AR[2][2] * eb[2]) {
        return 0;
    }
    if (ea[0] * AR[0][0] + AR[1][0] * ea[1] + ea[2] * AR[2][0] + eb[0] < absValue(dotProduct(rowOf(b.mTransform, 0), t))) {
        return 0;
    }
    if (absValue(dotProduct(rowOf(b.mTransform, 1), t)) > ea[0] * AR[0][1] + AR[1][1] * ea[1] + ea[2] * AR[2][1] + eb[1]) {
        return 0;
    }
    if (absValue(dotProduct(rowOf(b.mTransform, 2), t)) > ea[0] * AR[0][2] + AR[1][2] * ea[1] + ea[2] * AR[2][2] + eb[2]) {
        return 0;
    }
    if (parallel) {
        return 1;
    }
    if (ea[1] * AR[2][0] + ea[2] * AR[1][0] + eb[1] * AR[0][2] + eb[2] * AR[0][1] < absValue(T[2] * R[1][0] - R[2][0] * T[1])) {
        return 0;
    }
    if (absValue(T[2] * R[1][1] - T[1] * R[2][1]) > ea[1] * AR[2][1] + ea[2] * AR[1][1] + eb[0] * AR[0][2] + eb[2] * AR[0][0]) {
        return 0;
    }
    if (absValue(T[2] * R[1][2] - T[1] * R[2][2]) > ea[1] * AR[2][2] + ea[2] * AR[1][2] + eb[0] * AR[0][1] + eb[1] * AR[0][0]) {
        return 0;
    }
    if (absValue(T[0] * R[2][0] - T[2] * R[0][0]) > ea[0] * AR[2][0] + ea[2] * AR[0][0] + eb[1] * AR[1][2] + eb[2] * AR[1][1]) {
        return 0;
    }
    if (absValue(T[0] * R[2][1] - T[2] * R[0][1]) > ea[0] * AR[2][1] + ea[2] * AR[0][1] + eb[0] * AR[1][2] + eb[2] * AR[1][0]) {
        return 0;
    }
    if (absValue(T[0] * R[2][2] - T[2] * R[0][2]) > ea[0] * AR[2][2] + ea[2] * AR[0][2] + eb[0] * AR[1][1] + eb[1] * AR[1][0]) {
        return 0;
    }
    if (absValue(T[1] * R[0][0] - T[0] * R[1][0]) > ea[0] * AR[1][0] + ea[1] * AR[0][0] + eb[1] * AR[2][2] + eb[2] * AR[2][1]) {
        return 0;
    }
    if (absValue(T[1] * R[0][1] - T[0] * R[1][1]) > ea[0] * AR[1][1] + ea[1] * AR[0][1] + eb[0] * AR[2][2] + eb[2] * AR[2][0]) {
        return 0;
    }
    if (absValue(T[1] * R[0][2] - T[0] * R[1][2]) > ea[0] * AR[1][2] + ea[1] * AR[0][2] + eb[0] * AR[2][1] + eb[1] * AR[2][0]) {
        return 0;
    }
    return 1;
}

// Separating axes against an axis-aligned box. NON-MATCHING: the original's stack frame is 0x8
// bytes larger and it copies a struct field by field where ours copies words; 340 of 396
// instructions differ (ours has 2 fewer).
int OrientedBox::fn_8017FBE4(const AABox& b) const
{
    Vec e = (b.mMax - b.mMin) * 0.5f;
    Vec d = xyzOf(mTransform.getRow(3)) - (e + b.mMin);
    const float* x = &mHalfSize.mX;
    int i;
    for (i = 0; i < 3; i++) {
        Vec4 a0 = mTransform.getRow(0);
        Vec4 a1 = mTransform.getRow(1);
        Vec4 a2 = mTransform.getRow(2);
        // the original scales all three by the same extent
        if (absValue((&d.mX)[i]) > (&e.mX)[i] + absValue(a0[i]) * x[i] + absValue(a1[i]) * x[i] + absValue(a2[i]) * x[i]) {
            return 0;
        }
    }
    for (i = 0; i < 3; i++) {
        if (absValue(dotProduct(d, rowOf(mTransform, i))) > x[i] + e.mX * absValue(mTransform.getRow(i)[0]) + e.mY * absValue(mTransform.getRow(i)[1]) + e.mZ * absValue(mTransform.getRow(i)[2])) {
            return 0;
        }
    }
    Mat a;
    float t;
    a.mValues[0][0] = absValue(mTransform.mValues[0][0]);
    a.mValues[0][1] = absValue(mTransform.mValues[0][1]);
    a.mValues[0][2] = absValue(mTransform.mValues[0][2]);
    a.mValues[1][0] = absValue(mTransform.mValues[1][0]);
    a.mValues[1][1] = absValue(mTransform.mValues[1][1]);
    a.mValues[1][2] = absValue(mTransform.mValues[1][2]);
    a.mValues[2][0] = absValue(mTransform.mValues[2][0]);
    a.mValues[2][1] = absValue(mTransform.mValues[2][1]);
    a.mValues[2][2] = absValue(mTransform.mValues[2][2]);
    t = absValue(d.mZ * mTransform.getRow(0)[1] - d.mY * mTransform.getRow(0)[2]);
    if (t > (x[1] * a.mValues[2][0] + x[2] * a.mValues[1][0]) + (e.mY * a.mValues[0][2] + e.mZ * a.mValues[0][1])) {
        return 0;
    }
    t = absValue(d.mZ * mTransform.getRow(1)[1] - d.mY * mTransform.getRow(1)[2]);
    if (t > (x[0] * a.mValues[2][0] + x[2] * a.mValues[0][0]) + (e.mY * a.mValues[1][2] + e.mZ * a.mValues[1][1])) {
        return 0;
    }
    t = absValue(d.mZ * mTransform.getRow(2)[1] - d.mY * mTransform.getRow(2)[2]);
    if (t > (x[0] * a.mValues[1][0] + x[1] * a.mValues[0][0]) + (e.mY * a.mValues[2][2] + e.mZ * a.mValues[2][1])) {
        return 0;
    }
    t = absValue(d.mX * mTransform.getRow(0)[2] - d.mZ * mTransform.getRow(0)[0]);
    if (t <= (x[1] * a.mValues[2][1] + x[2] * a.mValues[1][1]) + ((e.mZ * a.mValues[0][0]) + (e.mX * a.mValues[0][2]))) {
        t = absValue(d.mX * mTransform.getRow(1)[2] + d.mZ * mTransform.getRow(1)[0]);
        if (t > (x[0] * a.mValues[2][1] + x[2] * a.mValues[0][1]) + (e.mX * a.mValues[1][2] + e.mZ * a.mValues[1][0])) {
            return 0;
        }
        t = absValue(d.mX * mTransform.getRow(2)[2] - d.mZ * mTransform.getRow(2)[0]);
        if (t > (e.mX * a.mValues[2][2] + e.mZ * a.mValues[2][0]) + (x[0] * a.mValues[1][1] + x[1] * a.mValues[0][1])) {
            return 0;
        }
        t = absValue(d.mY * mTransform.getRow(0)[0] - d.mX * mTransform.getRow(0)[1]);
        if (t > (e.mX * a.mValues[0][1] + e.mY * a.mValues[0][0]) + (x[1] * a.mValues[2][2] + x[2] * a.mValues[1][2])) {
            return 0;
        }
        t = absValue(d.mY * mTransform.getRow(1)[0] - d.mX * mTransform.getRow(1)[1]);
        if (t > (e.mX * a.mValues[1][1] + e.mY * a.mValues[1][0]) + (x[0] * a.mValues[2][2] + x[2] * a.mValues[0][2])) {
            return 0;
        }
        t = absValue(d.mY * mTransform.getRow(2)[0] - d.mX * mTransform.getRow(2)[1]);
        if (t > (e.mX * a.mValues[2][1] + e.mY * a.mValues[2][0]) + (x[0] * a.mValues[1][2] + x[1] * a.mValues[0][2])) {
            return 0;
        }
        return 1;
    }
    return 0;
}

// NON-MATCHING: an if/else is laid out the other way round; 17 of 149 instructions differ, starting
// before the call to OrientedBox::setBounds.
int OrientedBox::fn_80180214(const ShortBoxPair& b) const
{
    Vec lo((float)b.mMin0[0], (float)b.mMin0[1], (float)b.mMin0[2]);
    Vec hi((float)b.mMax0[0], (float)b.mMax0[1], (float)b.mMax0[2]);
    OrientedBox o0;
    o0.setBounds(lo, hi);
    int r0 = fn_8017F5A8(o0);
    lo.set((float)b.mMin1[0], (float)b.mMin1[1], (float)b.mMin1[2]);
    hi.set((float)b.mMax1[0], (float)b.mMax1[1], (float)b.mMax1[2]);
    OrientedBox o1;
    o1.setBounds(lo, hi);
    int r1 = fn_8017F5A8(o1);
    int r = r0 != 0;
    if (r1 != 0) {
        r |= 2;
    }
    return r;
}

// The corners of a cube, in the order of fn_8017EF0C
static Vec s_cubeCorners[8] = {
    Vec(-1.0f, -1.0f, -1.0f), Vec(1.0f, -1.0f, -1.0f), Vec(1.0f, 1.0f, -1.0f), Vec(-1.0f, 1.0f, -1.0f),
    Vec(-1.0f, -1.0f, 1.0f),  Vec(1.0f, -1.0f, 1.0f),  Vec(1.0f, 1.0f, 1.0f),  Vec(-1.0f, 1.0f, 1.0f),
};

// NON-MATCHING: the original's stack frame is 0x8 bytes larger; 71 of 124 instructions differ (ours
// has 1 fewer).
Vec OrientedBox::fn_80180468(int i) const
{
    return xyzOf(mTransform.getRow(3)) + xyzOf(mTransform.getRow(0)) * s_cubeCorners[i][0] * mHalfSize[0] + xyzOf(mTransform.getRow(1)) * s_cubeCorners[i][1] * mHalfSize[1] + xyzOf(mTransform.getRow(2)) * s_cubeCorners[i][2] * mHalfSize[2];
}

// 0x80180658
Vec OrientedBox::randomPoint() const
{
    const Vec& half = mHalfSize;
    Vec local(randomFloat(-half.mX, half.mX), randomFloat(-half.mY, half.mY), randomFloat(-half.mZ, half.mZ));
    Vec out;
    transformPoint(mTransform, local, out);
    return out;
}

// 0x80180914
int AABox::overlapsSphere(const Vec& center, float radius) const
{
    float distSq = 0.0f;
    for (int i = 0; i < 3; i++) {
        float value = (&center.mX)[i];
        if (value < (&mMin.mX)[i]) {
            float delta = value - (&mMin.mX)[i];
            distSq += delta * delta;
        } else if (value > (&mMax.mX)[i]) {
            float delta = value - (&mMax.mX)[i];
            distSq += delta * delta;
        }
    }
    return distSq <= radius * radius;
}

// 0x80180974
float AABox::distance(const Vec& point) const
{
    const Vec& closest = closestPoint(point);
    float deltaX = point.mX - closest.mX;
    float deltaY = point.mY - closest.mY;
    float deltaZ = point.mZ - closest.mZ;
    return squareRoot(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
}

// 0x80180A04
Vec AABox::randomPoint() const
{
    const Vec& max = mMax;
    return Vec(randomFloat(mMin.mX, max.mX), randomFloat(mMin.mY, max.mY), randomFloat(mMin.mZ, max.mZ));
}

// 0x80180A80
AABox& AABox::scale(float factor)
{
    mMin *= factor;
    mMax *= factor;
    return *this;
}

// 0x8018079C
int ShortBoxPair::contains(const short* point) const
{
    int pointX = point[0];
    int pointY = point[1];
    int pointZ = point[2];
    return ((((unsigned int)((pointX - mMin0[0]) | (pointY - mMin0[1]) | (pointZ - mMin0[2]) | (mMax0[0] - pointX) | (mMax0[1] - pointY) | (mMax0[2] - pointZ)) >> 31) |
             (((unsigned int)((pointX - mMin1[0]) | (pointY - mMin1[1]) | (pointZ - mMin1[2]) | (mMax1[0] - pointX) | (mMax1[1] - pointY) | (mMax1[2] - pointZ)) >> 30) & 2)) ^
            3);
}

// 0x80180854
int ShortBoxPair::overlaps(const ShortBox& other) const
{
    return ((unsigned int)((mMin0[0] - other.mMax[0]) & (mMin0[1] - other.mMax[1]) & (mMin0[2] - other.mMax[2]) & (other.mMin[0] - mMax0[0]) &
                           (other.mMin[1] - mMax0[1]) & (other.mMin[2] - mMax0[2])) >>
            31) |
           (((unsigned int)((mMin1[0] - other.mMax[0]) & (mMin1[1] - other.mMax[1]) & (mMin1[2] - other.mMax[2]) & (other.mMin[0] - mMax1[0]) &
                            (other.mMin[1] - mMax1[1]) & (other.mMin[2] - mMax1[2])) >>
             30) &
            2);
}
