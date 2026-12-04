#pragma implementation "boxtree.h"
#pragma implementation "boxtree_inl.h"
#line 2 "c:/ad/jack/src/elem/bent/box.cpp"
// The file name is made up (the original's isn't known).
// The bounding box tree's helpers (the inline functions of boxtree.h), axis-aligned and
// oriented boxes. Built at -O2: the calls between its functions aren't inlined.
#include <new>

#include "elem/bent/boxtree.h"
#include "elem/bent/boxtree_inl.h"

float randomFloat(float lo, float hi);  // elem/bent/utils.cpp
void makeTranslation(Mat& m, const Vec& t);  // elem/bent/vecmath.cpp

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

static inline float distanceSquared(const Vec& first, const Vec& second)
{
    float deltaX = first.mX - second.mX;
    float deltaY = first.mY - second.mY;
    float deltaZ = first.mZ - second.mZ;
    return deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
}

// 0x8017E950
// NON-MATCHING: 16 of 68 instructions differ.
int AABox::sphereContact(const Vec& center, float radius, Vec* out) const
{
    Vec closest;
    clampPoint(*this, closest, center);
    if (distanceSquared(center, closest) <= radius * radius) {
        if (out != 0) {
            *out = closest;
        }
        return 1;
    }
    return 0;
}

// 0x8017EA60
// NON-MATCHING: an if/else is laid out the other way round; 24 of 43 instructions differ.
void AABox::addPoint(const Vec& point)
{
    mMin.mX = minOf(point.mX, mMin.mX);
    mMin.mY = minOf(point.mY, mMin.mY);
    mMin.mZ = minOf(point.mZ, mMin.mZ);
    mMax.mX = maxOf(point.mX, mMax.mX);
    mMax.mY = maxOf(point.mY, mMax.mY);
    mMax.mZ = maxOf(point.mZ, mMax.mZ);
}

// 0x8017EB0C
// NON-MATCHING: an if/else is laid out the other way round; 22 of 45 instructions differ.
void AABox::setUnion(const AABox& first, const AABox& second)
{
    mMin.mX = minOf(first.mMin.mX, second.mMin.mX);
    mMin.mY = minOf(first.mMin.mY, second.mMin.mY);
    mMin.mZ = minOf(first.mMin.mZ, second.mMin.mZ);
    mMax.mX = maxOf(first.getMax().mX, second.getMax().mX);
    mMax.mY = maxOf(first.getMax().mY, second.getMax().mY);
    mMax.mZ = maxOf(first.getMax().mZ, second.getMax().mZ);
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& point)
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

// 0x8017EBC0
void AABox::transformBy(const Mat& matrix, AABox& out) const
{
    if (isEmpty()) {
        out.makeEmpty();
        return;
    }
    Vec corner = transformedPoint(matrix, mMin);
    Vec edgeX = rowOf(matrix, 0) * (mMax.mX - mMin.mX);
    Vec edgeY = rowOf(matrix, 1) * (mMax.mY - mMin.mY);
    Vec edgeZ = rowOf(matrix, 2) * (mMax.mZ - mMin.mZ);
    out.mMax = out.mMin = corner;
    out.addPoint(corner + edgeX);
    out.setUnion(out, AABox(out.mMin + edgeY, out.mMax + edgeY));
    out.setUnion(out, AABox(out.mMin + edgeZ, out.mMax + edgeZ));
}

// 0x8017EE70
Vec AABox::closestPoint(const Vec& point) const
{
    return Vec(clampBetween(point.mX, mMin.mX, getMax().mX), clampBetween(point.mY, mMin.mY, getMax().mY),
               clampBetween(point.mZ, mMin.mZ, getMax().mZ));
}

// 0x8017EF0C
// NON-MATCHING: 48 of 84 instructions differ (ours has 1 fewer).
Vec AABox::cornerOrCenter(int i) const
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

// 0x8017F14C
OrientedBox& OrientedBox::fromCapsule(const Vec& from, const Vec& to, float radius, float endRadius)
{
    // NON-MATCHING: the original keeps a branch for the default radius (ours is a pair of
    // fsel). It also reuses d for cross(up, d) (normalized in place, then row 0), with up built
    // in each arm of a conditional argument; that form is closer but objdiff aligns it worse.
    if (endRadius == -1.0f) {
        endRadius = radius;
    }
    Vec dir;
    dir = (to - from) * 0.5f + from;
    rowRef(mTransform, 3) = dir;
    dir = to - from;
    float halfLength = squareRoot(dir.lengthSquared()) * 0.5f;
    float lengthSq = dir.lengthSquared();
    if (lengthSq != 0.0f) {
        dir *= fastRsqrt(lengthSq);
    }
    rowRef(mTransform, 1) = dir;
    Vec up;
    if (absValue(dir.mZ) > 0.9f) {
        up.set(0.0f, 1.0f, 0.0f);
    } else {
        up = Vec(0.0f, 0.0f, 1.0f);
    }
    rowRef(mTransform, 0) = crossProduct(up, dir).normalized();
    rowRef(mTransform, 2) = crossProduct(rowOf(mTransform, 0), rowOf(mTransform, 1));
    mTransform.mValues[0][3] = 0.0f;
    mTransform.mValues[3][3] = 1.0f;
    mTransform.mValues[2][3] = 0.0f;
    mTransform.mValues[1][3] = 0.0f;
    mHalfSize.mX = halfLength + radius;
    mHalfSize.mY = radius + halfLength;
    mHalfSize.mZ = halfLength + endRadius;
    return *this;
}

// 0x8017F4C8
int OrientedBox::containsPoint(const Vec& point) const
{
    // NON-MATCHING: the original has d at the frame base (0x8) and the row at 0x18, and reads d
    // through a pointer register in the dot product; declaring d first adds a temporary
    Vec4 row = mTransform.getRow(3);
    const Vec& center = *(const Vec*)&row;
    Vec delta = point - center;
    for (int i = 0; i < 3; i++) {
        row = *(const Vec4*)mTransform.mValues[i];
        if (absValue(dotProduct(delta, center)) > (&mHalfSize.mX)[i]) {
            return 0;
        }
    }
    return 1;
}

// 0x8017F5A8
// Separating axes. NON-MATCHING: the original's stack frame is 0x10 bytes larger; 376 of 399
// instructions differ (ours has 11 fewer).
int OrientedBox::overlapsBox(const OrientedBox& other) const
{
    Vec offset;
    offset = xyzOf(mTransform.getRow(3)) - xyzOf(other.mTransform.getRow(3));
    float rot[3][3];
    float absRot[3][3];
    float proj[3];
    bool parallel = false;
    const float* halfA = &mHalfSize.mX;
    const float* halfB = &other.mHalfSize.mX;

    for (int col = 0; col < 3; col++) {
        rot[0][col] = dotProduct(rowOf(mTransform, 0), rowOf(other.mTransform, col));
        absRot[0][col] = absValue(rot[0][col]);
        if (absRot[0][col] > 0.999999f) {
            parallel = true;
        }
    }
    proj[0] = dotProduct(rowOf(mTransform, 0), offset);
    if (absValue(proj[0]) > halfA[0] + absRot[0][0] * halfB[0] + halfB[1] * absRot[0][1] + absRot[0][2] * halfB[2]) {
        return 0;
    }
    for (int col = 0; col < 3; col++) {
        rot[1][col] = dotProduct(rowOf(mTransform, 1), rowOf(other.mTransform, col));
        absRot[1][col] = absValue(rot[1][col]);
        if (absRot[1][col] > 0.999999f) {
            parallel = true;
        }
    }
    proj[1] = dotProduct(rowOf(mTransform, 1), offset);
    if (absValue(proj[1]) > halfA[1] + halfB[0] * absRot[1][0] + halfB[1] * absRot[1][1] + halfB[2] * absRot[1][2]) {
        return 0;
    }
    for (int col = 0; col < 3; col++) {
        rot[2][col] = dotProduct(rowOf(mTransform, 2), rowOf(other.mTransform, col));
        absRot[2][col] = absValue(rot[2][col]);
        if (absRot[2][col] > 0.999999f) {
            parallel = true;
        }
    }
    proj[2] = dotProduct(rowOf(mTransform, 2), offset);
    if (absValue(proj[2]) > halfA[2] + halfB[0] * absRot[2][0] + halfB[1] * absRot[2][1] + absRot[2][2] * halfB[2]) {
        return 0;
    }
    if (halfA[0] * absRot[0][0] + absRot[1][0] * halfA[1] + halfA[2] * absRot[2][0] + halfB[0] < absValue(dotProduct(rowOf(other.mTransform, 0), offset))) {
        return 0;
    }
    if (absValue(dotProduct(rowOf(other.mTransform, 1), offset)) > halfA[0] * absRot[0][1] + absRot[1][1] * halfA[1] + halfA[2] * absRot[2][1] + halfB[1]) {
        return 0;
    }
    if (absValue(dotProduct(rowOf(other.mTransform, 2), offset)) > halfA[0] * absRot[0][2] + absRot[1][2] * halfA[1] + halfA[2] * absRot[2][2] + halfB[2]) {
        return 0;
    }
    if (parallel) {
        return 1;
    }
    if (halfA[1] * absRot[2][0] + halfA[2] * absRot[1][0] + halfB[1] * absRot[0][2] + halfB[2] * absRot[0][1] < absValue(proj[2] * rot[1][0] - rot[2][0] * proj[1])) {
        return 0;
    }
    if (absValue(proj[2] * rot[1][1] - proj[1] * rot[2][1]) > halfA[1] * absRot[2][1] + halfA[2] * absRot[1][1] + halfB[0] * absRot[0][2] + halfB[2] * absRot[0][0]) {
        return 0;
    }
    if (absValue(proj[2] * rot[1][2] - proj[1] * rot[2][2]) > halfA[1] * absRot[2][2] + halfA[2] * absRot[1][2] + halfB[0] * absRot[0][1] + halfB[1] * absRot[0][0]) {
        return 0;
    }
    if (absValue(proj[0] * rot[2][0] - proj[2] * rot[0][0]) > halfA[0] * absRot[2][0] + halfA[2] * absRot[0][0] + halfB[1] * absRot[1][2] + halfB[2] * absRot[1][1]) {
        return 0;
    }
    if (absValue(proj[0] * rot[2][1] - proj[2] * rot[0][1]) > halfA[0] * absRot[2][1] + halfA[2] * absRot[0][1] + halfB[0] * absRot[1][2] + halfB[2] * absRot[1][0]) {
        return 0;
    }
    if (absValue(proj[0] * rot[2][2] - proj[2] * rot[0][2]) > halfA[0] * absRot[2][2] + halfA[2] * absRot[0][2] + halfB[0] * absRot[1][1] + halfB[1] * absRot[1][0]) {
        return 0;
    }
    if (absValue(proj[1] * rot[0][0] - proj[0] * rot[1][0]) > halfA[0] * absRot[1][0] + halfA[1] * absRot[0][0] + halfB[1] * absRot[2][2] + halfB[2] * absRot[2][1]) {
        return 0;
    }
    if (absValue(proj[1] * rot[0][1] - proj[0] * rot[1][1]) > halfA[0] * absRot[1][1] + halfA[1] * absRot[0][1] + halfB[0] * absRot[2][2] + halfB[2] * absRot[2][0]) {
        return 0;
    }
    if (absValue(proj[1] * rot[0][2] - proj[0] * rot[1][2]) > halfA[0] * absRot[1][2] + halfA[1] * absRot[0][2] + halfB[0] * absRot[2][1] + halfB[1] * absRot[2][0]) {
        return 0;
    }
    return 1;
}

// 0x8017FBE4
// Separating axes against an axis-aligned box. NON-MATCHING: the original's stack frame is 0x8
// bytes larger and it copies a struct field by field where ours copies words; 340 of 396
// instructions differ (ours has 2 fewer).
int OrientedBox::overlapsAABox(const AABox& box) const
{
    Vec halfExtent = (box.mMax - box.mMin) * 0.5f;
    Vec delta = xyzOf(mTransform.getRow(3)) - (halfExtent + box.mMin);
    const float* half = &mHalfSize.mX;
    int i;
    for (i = 0; i < 3; i++) {
        Vec4 row0 = mTransform.getRow(0);
        Vec4 row1 = mTransform.getRow(1);
        Vec4 row2 = mTransform.getRow(2);
        // the original scales all three by the same extent
        if (absValue((&delta.mX)[i]) > (&halfExtent.mX)[i] + absValue(row0[i]) * half[i] + absValue(row1[i]) * half[i] + absValue(row2[i]) * half[i]) {
            return 0;
        }
    }
    for (i = 0; i < 3; i++) {
        if (absValue(dotProduct(delta, rowOf(mTransform, i))) > half[i] + halfExtent.mX * absValue(mTransform.getRow(i)[0]) + halfExtent.mY * absValue(mTransform.getRow(i)[1]) + halfExtent.mZ * absValue(mTransform.getRow(i)[2])) {
            return 0;
        }
    }
    Mat absRot;
    float sep;
    absRot.mValues[0][0] = absValue(mTransform.mValues[0][0]);
    absRot.mValues[0][1] = absValue(mTransform.mValues[0][1]);
    absRot.mValues[0][2] = absValue(mTransform.mValues[0][2]);
    absRot.mValues[1][0] = absValue(mTransform.mValues[1][0]);
    absRot.mValues[1][1] = absValue(mTransform.mValues[1][1]);
    absRot.mValues[1][2] = absValue(mTransform.mValues[1][2]);
    absRot.mValues[2][0] = absValue(mTransform.mValues[2][0]);
    absRot.mValues[2][1] = absValue(mTransform.mValues[2][1]);
    absRot.mValues[2][2] = absValue(mTransform.mValues[2][2]);
    sep = absValue(delta.mZ * mTransform.getRow(0)[1] - delta.mY * mTransform.getRow(0)[2]);
    if (sep > (half[1] * absRot.mValues[2][0] + half[2] * absRot.mValues[1][0]) + (halfExtent.mY * absRot.mValues[0][2] + halfExtent.mZ * absRot.mValues[0][1])) {
        return 0;
    }
    sep = absValue(delta.mZ * mTransform.getRow(1)[1] - delta.mY * mTransform.getRow(1)[2]);
    if (sep > (half[0] * absRot.mValues[2][0] + half[2] * absRot.mValues[0][0]) + (halfExtent.mY * absRot.mValues[1][2] + halfExtent.mZ * absRot.mValues[1][1])) {
        return 0;
    }
    sep = absValue(delta.mZ * mTransform.getRow(2)[1] - delta.mY * mTransform.getRow(2)[2]);
    if (sep > (half[0] * absRot.mValues[1][0] + half[1] * absRot.mValues[0][0]) + (halfExtent.mY * absRot.mValues[2][2] + halfExtent.mZ * absRot.mValues[2][1])) {
        return 0;
    }
    sep = absValue(delta.mX * mTransform.getRow(0)[2] - delta.mZ * mTransform.getRow(0)[0]);
    if (sep <= (half[1] * absRot.mValues[2][1] + half[2] * absRot.mValues[1][1]) + ((halfExtent.mZ * absRot.mValues[0][0]) + (halfExtent.mX * absRot.mValues[0][2]))) {
        sep = absValue(delta.mX * mTransform.getRow(1)[2] + delta.mZ * mTransform.getRow(1)[0]);
        if (sep > (half[0] * absRot.mValues[2][1] + half[2] * absRot.mValues[0][1]) + (halfExtent.mX * absRot.mValues[1][2] + halfExtent.mZ * absRot.mValues[1][0])) {
            return 0;
        }
        sep = absValue(delta.mX * mTransform.getRow(2)[2] - delta.mZ * mTransform.getRow(2)[0]);
        if (sep > (halfExtent.mX * absRot.mValues[2][2] + halfExtent.mZ * absRot.mValues[2][0]) + (half[0] * absRot.mValues[1][1] + half[1] * absRot.mValues[0][1])) {
            return 0;
        }
        sep = absValue(delta.mY * mTransform.getRow(0)[0] - delta.mX * mTransform.getRow(0)[1]);
        if (sep > (halfExtent.mX * absRot.mValues[0][1] + halfExtent.mY * absRot.mValues[0][0]) + (half[1] * absRot.mValues[2][2] + half[2] * absRot.mValues[1][2])) {
            return 0;
        }
        sep = absValue(delta.mY * mTransform.getRow(1)[0] - delta.mX * mTransform.getRow(1)[1]);
        if (sep > (halfExtent.mX * absRot.mValues[1][1] + halfExtent.mY * absRot.mValues[1][0]) + (half[0] * absRot.mValues[2][2] + half[2] * absRot.mValues[0][2])) {
            return 0;
        }
        sep = absValue(delta.mY * mTransform.getRow(2)[0] - delta.mX * mTransform.getRow(2)[1]);
        if (sep > (halfExtent.mX * absRot.mValues[2][1] + halfExtent.mY * absRot.mValues[2][0]) + (half[0] * absRot.mValues[1][2] + half[1] * absRot.mValues[0][2])) {
            return 0;
        }
        return 1;
    }
    return 0;
}

// 0x80180214
// NON-MATCHING: an if/else is laid out the other way round; 17 of 149 instructions differ, starting
// before the call to OrientedBox::setBounds.
int OrientedBox::whichOverlaps(const ShortBoxPair& pair) const
{
    Vec low((float)pair.mMin0[0], (float)pair.mMin0[1], (float)pair.mMin0[2]);
    Vec high((float)pair.mMax0[0], (float)pair.mMax0[1], (float)pair.mMax0[2]);
    OrientedBox box0;
    box0.setBounds(low, high);
    int hit0 = overlapsBox(box0);
    low.set((float)pair.mMin1[0], (float)pair.mMin1[1], (float)pair.mMin1[2]);
    high.set((float)pair.mMax1[0], (float)pair.mMax1[1], (float)pair.mMax1[2]);
    OrientedBox box1;
    box1.setBounds(low, high);
    int hit1 = overlapsBox(box1);
    int result = hit0 != 0;
    if (hit1 != 0) {
        result |= 2;
    }
    return result;
}

// The corners of a cube, in the order of cornerOrCenter
static Vec s_cubeCorners[8] = {
    Vec(-1.0f, -1.0f, -1.0f), Vec(1.0f, -1.0f, -1.0f), Vec(1.0f, 1.0f, -1.0f), Vec(-1.0f, 1.0f, -1.0f),
    Vec(-1.0f, -1.0f, 1.0f),  Vec(1.0f, -1.0f, 1.0f),  Vec(1.0f, 1.0f, 1.0f),  Vec(-1.0f, 1.0f, 1.0f),
};

// 0x80180468
// NON-MATCHING: the original's stack frame is 0x8 bytes larger; 71 of 124 instructions differ (ours
// has 1 fewer).
Vec OrientedBox::cornerOf(int i) const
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
