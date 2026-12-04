#line 2 "c:/ad/jack/src/elem/bent/intersect.cpp"
// The file name is made up (the original's isn't known).
// Intersection tests: rays against triangles, spheres and cylinders, point-triangle distance,
// boxes against planes, and swept spheres and capsules (elem/bent/intersect.h).
#include <new>

#include "elem/bent/vecmath.h"
#include "elem/bent/box.h"
#include "elem/bent/intersect.h"

static inline Vec operator+(const Vec& first, const Vec& second)
{
    return Vec(first.mX + second.mX, first.mY + second.mY, first.mZ + second.mZ);
}

static inline Vec operator-(const Vec& first, const Vec& second)
{
    return Vec(first.mX - second.mX, first.mY - second.mY, first.mZ - second.mZ);
}

static inline float dotProduct(const Vec& first, const Vec& second)
{
    return first.mX * second.mX + first.mY * second.mY + first.mZ * second.mZ;
}

static inline Vec crossProduct(const Vec& first, const Vec& second)
{
    return Vec(first.mY * second.mZ - first.mZ * second.mY, first.mZ * second.mX - first.mX * second.mZ, first.mX * second.mY - first.mY * second.mX);
}

// 0x80187B50
unsigned char ProgramHeader::getConstantCount() const
{
    return mConstantCount;
}

// 0x80187B58
unsigned char ProgramHeader::getVariableCount() const
{
    return mVariableCount;
}

// 0x80187B60
unsigned char ProgramHeader::getInputCount() const
{
    return mInputCount;
}

// 0x80187B68
unsigned char ProgramHeader::getOutputCount() const
{
    return mOutputCount;
}

// 0x80187B70
const float* ProgramHeader::getConstants() const
{
    return (const float*)(this + 1);
}

// 0x80187B78
const unsigned char* ProgramHeader::getCode() const
{
    return (const unsigned char*)((const unsigned long*)(this + 1) + mConstantCount);
}

// 0x80187B8C
// A ray against the front of a triangle (Moller-Trumbore)
int rayTriangleFront(const Vec& origin, const Vec& dir, const Triangle& tri, float* time, float* barycentric)
{
    Vec edge1 = tri.mVertices[1] - tri.mVertices[0];
    Vec edge2 = tri.mVertices[2] - tri.mVertices[0];
    Vec pvec = crossProduct(dir, edge2);
    float det = dotProduct(edge1, pvec);
    if (det <= 0.000001f) {
        return 0;
    }
    Vec tvec = origin - tri.mVertices[0];
    float baryU = dotProduct(tvec, pvec);
    if (baryU < 0.0f || baryU > det) {
        return 0;
    }
    Vec qvec = crossProduct(tvec, edge1);
    float baryV = dotProduct(dir, qvec);
    if (baryV < 0.0f || baryU + baryV > det) {
        return 0;
    }
    float inv = 1.0f / det;
    if (time != 0) {
        *time = dotProduct(edge2, qvec) * inv;
    }
    if (barycentric != 0) {
        barycentric[0] = baryU * inv;
        barycentric[1] = baryV * inv;
    }
    return 1;
}

// 0x80187D50
// The same against both sides
int rayTriangle(const Vec& origin, const Vec& dir, const Triangle& tri, float* time, float* barycentric)
{
    Vec edge1 = tri.mVertices[1] - tri.mVertices[0];
    Vec edge2 = tri.mVertices[2] - tri.mVertices[0];
    Vec pvec = crossProduct(dir, edge2);
    float det = dotProduct(edge1, pvec);
    if (det >= -0.000001f && det <= 0.000001f) {
        return 0;
    }
    float inv = 1.0f / det;
    Vec tvec = origin - tri.mVertices[0];
    float baryU = dotProduct(tvec, pvec) * inv;
    if (baryU < 0.0f || baryU > 1.0f) {
        return 0;
    }
    Vec qvec = crossProduct(tvec, edge1);
    float baryV = dotProduct(dir, qvec) * inv;
    if (baryV < 0.0f || baryU + baryV > 1.0f) {
        return 0;
    }
    if (time != 0) {
        *time = dotProduct(edge2, qvec) * inv;
    }
    if (barycentric != 0) {
        barycentric[0] = baryU;
        barycentric[1] = baryV;
    }
    return 1;
}

static inline unsigned int signBitOfDiff(float first, float second)  // 1 if first < second
{
    float diff = first - second;
    return *(unsigned int*)&diff >> 31;
}

static inline void storeParams(float* params, float param0, float param1)
{
    if (params != 0) {
        params[0] = param0;
        params[1] = param1;
    }
}

// 0x80187F40
// The squared distance from a point to a triangle, and the closest point's parameters along the
// two edges from v0 (Eberly's region test)
float pointTriangleDistSq(const Vec& point, const Vec& vert0, const Vec& vert1, const Vec& vert2, float* params)
{
    Vec diff;
    Vec edge0;
    Vec edge1;
    edge0 = vert1 - vert0;
    edge1 = vert2 - vert0;
    diff = vert0 - point;
    float len0Sq = dotProduct(edge0, edge0);
    float dot01 = dotProduct(edge0, edge1);
    float len1Sq = dotProduct(edge1, edge1);
    float dot0 = dotProduct(edge0, diff);
    float dot1 = dotProduct(edge1, diff);
    float diffSq = dotProduct(diff, diff);
    float det = absValue(len0Sq * len1Sq - dot01 * dot01);
    float param0 = dot01 * dot1 - len1Sq * dot0;
    float param1 = dot01 * dot0 - len0Sq * dot1;
    float tmp0;
    float tmp1;
    float numer;
    float denom;
    switch (signBitOfDiff(param0 + param1, det) | signBitOfDiff(param0, 0.0f) << 1 | signBitOfDiff(param1, 0.0f) << 2) {
    case 7:  // vertex 0
        if (dot0 < 0.0f) {
            param1 = 0.0f;
            if (-dot0 >= len0Sq) {
                param0 = 1.0f;
                storeParams(params, param0, param1);
                return absValue(len0Sq + 2.0f * dot0 + diffSq);
            }
            param0 = -dot0 / len0Sq;
            storeParams(params, param0, param1);
            return absValue(dot0 * param0 + diffSq);
        }
        param0 = 0.0f;
        if (dot1 >= 0.0f) {
            param1 = 0.0f;
            storeParams(params, param0, param1);
            return absValue(diffSq);
        }
        if (-dot1 >= len1Sq) {
            param1 = 1.0f;
            storeParams(params, param0, param1);
            return absValue(len1Sq + 2.0f * dot1 + diffSq);
        }
        param1 = -dot1 / len1Sq;
        storeParams(params, param0, param1);
        return absValue(dot1 * param1 + diffSq);
    case 3:  // param0 = 0 edge
        param0 = 0.0f;
        if (dot1 >= 0.0f) {
            param1 = 0.0f;
            storeParams(params, param0, param1);
            return absValue(diffSq);
        }
        if (-dot1 >= len1Sq) {
            param1 = 1.0f;
            storeParams(params, param0, param1);
            return absValue(len1Sq + 2.0f * dot1 + diffSq);
        }
        param1 = -dot1 / len1Sq;
        storeParams(params, param0, param1);
        return absValue(dot1 * param1 + diffSq);
    case 5:  // param1 = 0 edge
        param1 = 0.0f;
        if (dot0 >= 0.0f) {
            param0 = 0.0f;
            storeParams(params, param0, param1);
            return absValue(diffSq);
        }
        if (-dot0 >= len0Sq) {
            param0 = 1.0f;
            storeParams(params, param0, param1);
            return absValue(len0Sq + 2.0f * dot0 + diffSq);
        }
        param0 = -dot0 / len0Sq;
        storeParams(params, param0, param1);
        return absValue(dot0 * param0 + diffSq);
    case 1: {  // inside
        float inv = 1.0f / det;
        param0 *= inv;
        param1 *= inv;
        storeParams(params, param0, param1);
        return absValue(param0 * (len0Sq * param0 + dot01 * param1 + 2.0f * dot0) + param1 * (dot01 * param0 + len1Sq * param1 + 2.0f * dot1) + diffSq);
    }
    case 2:
    case 6: {  // vertex 2
        tmp0 = dot01 + dot0;
        tmp1 = len1Sq + dot1;
        if (tmp1 > tmp0) {
            numer = tmp1 - tmp0;
            denom = len0Sq - 2.0f * dot01 + len1Sq;
            if (numer >= denom) {
                param0 = 1.0f;
                param1 = 0.0f;
                storeParams(params, param0, param1);
                return absValue(len0Sq + 2.0f * dot0 + diffSq);
            }
            param0 = numer / denom;
            param1 = 1.0f - param0;
            storeParams(params, param0, param1);
            return absValue(param0 * (len0Sq * param0 + dot01 * param1 + 2.0f * dot0) + param1 * (dot01 * param0 + len1Sq * param1 + 2.0f * dot1) + diffSq);
        }
        param0 = 0.0f;
        if (tmp1 <= 0.0f) {
            param1 = 1.0f;
            storeParams(params, param0, param1);
            return absValue(len1Sq + 2.0f * dot1 + diffSq);
        }
        if (dot1 >= 0.0f) {
            param1 = 0.0f;
            storeParams(params, param0, param1);
            return absValue(diffSq);
        }
        param1 = -dot1 / len1Sq;
        storeParams(params, param0, param1);
        return absValue(dot1 * param1 + diffSq);
    }
    case 4: {  // vertex 1
        tmp0 = dot01 + dot1;
        tmp1 = len0Sq + dot0;
        if (tmp1 > tmp0) {
            numer = tmp1 - tmp0;
            denom = len0Sq - 2.0f * dot01 + len1Sq;
            if (numer >= denom) {
                param1 = 1.0f;
                param0 = 0.0f;
                storeParams(params, param0, param1);
                return absValue(len1Sq + 2.0f * dot1 + diffSq);
            }
            param1 = numer / denom;
            param0 = 1.0f - param1;
            storeParams(params, param0, param1);
            return absValue(param0 * (len0Sq * param0 + dot01 * param1 + 2.0f * dot0) + param1 * (dot01 * param0 + len1Sq * param1 + 2.0f * dot1) + diffSq);
        }
        param1 = 0.0f;
        if (tmp1 <= 0.0f) {
            param0 = 1.0f;
            storeParams(params, param0, param1);
            return absValue(len0Sq + 2.0f * dot0 + diffSq);
        }
        if (dot0 >= 0.0f) {
            param0 = 0.0f;
            storeParams(params, param0, param1);
            return absValue(diffSq);
        }
        param0 = -dot0 / len0Sq;
        storeParams(params, param0, param1);
        return absValue(dot0 * param0 + diffSq);
    }
    case 0: {  // param0 + param1 = 1 edge
        numer = len1Sq + dot1 - dot01 - dot0;
        if (numer <= 0.0f) {
            param0 = 0.0f;
            param1 = 1.0f;
            storeParams(params, param0, param1);
            return absValue(len1Sq + 2.0f * dot1 + diffSq);
        }
        denom = len0Sq - 2.0f * dot01 + len1Sq;
        if (numer >= denom) {
            param0 = 1.0f;
            param1 = 0.0f;
            storeParams(params, param0, param1);
            return absValue(len0Sq + 2.0f * dot0 + diffSq);
        }
        param0 = numer / denom;
        param1 = 1.0f - param0;
        storeParams(params, param0, param1);
        return absValue(param0 * (len0Sq * param0 + dot01 * param1 + 2.0f * dot0) + param1 * (dot01 * param0 + len1Sq * param1 + 2.0f * dot1) + diffSq);
    }
    }
    return 0.0f;
}

// 0x80188534
// A ray against a sphere: both crossing times
int raySphere(float radius, const Vec& origin, const Vec& dir, const Vec& center, float* times)
{
    float twiceDirSq = 2.0f * dotProduct(dir, dir);
    if (twiceDirSq < 0.000001f) {
        return 0;
    }
    Vec offset = origin - center;
    float twiceDot = 2.0f * dotProduct(offset, dir);
    float disc = twiceDot * twiceDot - (twiceDirSq + twiceDirSq) * (dotProduct(offset, offset) - radius * radius);
    if (disc < 0.0f) {
        return 0;
    }
    if (times != 0) {
        float root = fastSqrt(disc);
        float inv = 1.0f / twiceDirSq;
        times[0] = (-twiceDot - root) * inv;
        times[1] = (-twiceDot + root) * inv;
    }
    return 1;
}

// 0x80188648
// A ray against an infinite cylinder: the crossing times and heights along the axis
int rayCylinder(float radius, const Vec& origin, const Vec& dir, const Vec& base, const Vec& axis, float* times, float* heights)
{
    Vec offset = origin - base;
    Vec axisScaled = axis * (1.0f / dotProduct(axis, axis));
    Vec dirPerp = dir - axisScaled * dotProduct(axis, dir);
    Vec offsetPerp = offset - axisScaled * dotProduct(axis, offset);
    float dirPerpSq = dotProduct(dirPerp, dirPerp);
    float perpDot = dotProduct(dirPerp, offsetPerp);
    float disc = perpDot * perpDot - dirPerpSq * (dotProduct(offsetPerp, offsetPerp) - radius * radius);
    if (disc < 0.0f) {
        return 0;
    }
    float invA = 1.0f / dirPerpSq;
    float root = fastSqrt(disc);
    float time0 = (-perpDot - root) * invA;
    float time1 = (-perpDot + root) * invA;
    if (times != 0) {
        times[0] = time0;
        times[1] = time1;
    }
    if (heights != 0) {
        float heightRate = dotProduct(axisScaled, dir);
        float heightBase = dotProduct(axisScaled, offset);
        heights[0] = time0 * heightRate + heightBase;
        heights[1] = time1 * heightRate + heightBase;
    }
    return 1;
}

static inline float planeDistance(const Vec4& plane, const Vec& point)  // signed
{
    return dotProduct(Vec(plane.mX, plane.mY, plane.mZ), point) + plane.mW;
}

// 0x80188878
// How far the box's lowest corner is above a plane
float boxPlaneDistance(const Vec4& plane, const AABox& box)
{
    Vec corner;
    Vec boxMin(box.getMin());
    Vec boxMax(box.getMax());
    if (plane.mX > 0.0f) {
        corner[0] = boxMin.mX;
    } else {
        corner[0] = boxMax.mX;
    }
    if (plane.mY > 0.0f) {
        corner[1] = boxMin.mY;
    } else {
        corner[1] = boxMax.mY;
    }
    if (plane.mZ > 0.0f) {
        corner[2] = boxMin.mZ;
    } else {
        corner[2] = boxMax.mZ;
    }
    return planeDistance(plane, corner);
}

// 0x80188960
// -1 if a box is behind a plane, 1 if in front, 0 if it straddles it
float boxPlaneSide(const Vec4& plane, const AABox& box)
{
    Vec front;  // the corner farthest in front
    Vec back;   // the corner farthest behind
    Vec boxMin(box.getMin());
    Vec boxMax(box.getMax());
    if (plane.mX > 0.0f) {
        front[0] = boxMax.mX;
        back[0] = boxMin.mX;
    } else {
        front[0] = boxMin.mX;
        back[0] = boxMax.mX;
    }
    if (plane.mY > 0.0f) {
        front[1] = boxMax.mY;
        back[1] = boxMin.mY;
    } else {
        front[1] = boxMin.mY;
        back[1] = boxMax.mY;
    }
    if (plane.mZ > 0.0f) {
        front[2] = boxMax.mZ;
        back[2] = boxMin.mZ;
    } else {
        front[2] = boxMin.mZ;
        back[2] = boxMax.mZ;
    }
    if (planeDistance(plane, front) < 0.0f) {
        return -1.0f;
    }
    if (planeDistance(plane, back) > 0.0f) {
        return 1.0f;
    }
    return 0.0f;
}

// 0x8018A1D8
// Ray against a sphere: the first crossing ahead. NON-MATCHING: 9 of 31 instructions differ (ours
// has 1 more), starting before the call to raySphere.
int rayVsSphere(float radius, const Vec& origin, const Vec& dir, const Vec& center, float* out)
{
    float times[2];
    if (raySphere(radius, origin, dir, center, times)) {
        float hitTime = times[0];
        if (hitTime >= 0.0f || (hitTime = times[1], hitTime >= 0.0f)) {
            if (out != 0) {
                *out = hitTime;
            }
            return 1;
        }
    }
    return 0;
}

// 0x8018A250
// A ray against a cylinder from base to base + axis: the first crossing
int rayCylinderSegment(float radius, const Vec& origin, const Vec& dir, const Vec& base, const Vec& axis, float* outTime, float* outHeight)
{
    float hits[4];
    if (rayCylinder(radius, origin, dir, base, axis, hits, hits + 2) && hits[0] >= 0.0f && hits[2] >= 0.0f && hits[2] <= 1.0f) {
        if (outTime != 0) {
            *outTime = hits[0];
        }
        if (outHeight != 0) {
            *outHeight = hits[2];
        }
        return 1;
    }
    return 0;
}

// 0x80188AC8
// Moving sphere against a moving upright capsule. NON-MATCHING: 50 of 240 instructions differ (ours
// has 1 fewer), starting before the call to sweepSpheres.
int sphereVsCapsule(float radiusA, float heightA, float radiusB, float heightB, const Vec& fromA, const Vec& toA, const Vec& fromB, const Vec& toB,
                Contact* out)
{
    float reach = (heightA - radiusA) + (heightB - radiusB);
    if (reach <= 0.0f) {
        return sweepSpheres(radiusA, radiusB, fromA, toA, fromB, toB, out);
    }
    Vec rel = (toA - fromA) - (toB - fromB);
    Vec base(fromB.mX, fromB.mY, fromB.mZ - reach);
    float hitTime;
    if (rayCylinderSegment(radiusA + radiusB, fromA, rel, base, Vec(0.0f, 0.0f, reach + reach), &hitTime, 0)) {
        Vec point(rel.mX * hitTime + fromA.mX, rel.mY * hitTime + fromA.mY, rel.mZ * hitTime + fromA.mZ);
        Vec normal = fromB - point;
        normal.mZ = 0.0f;
        out->mTime = hitTime;
        out->mNormal = normal.normalized();
        out->mPoint = point - out->mNormal * radiusA;
        out->mDepth = 0.0f;
        return 1;
    }
    if (!sweepSpheres(radiusA, radiusB, fromA, fromA + rel, base, base, out)) {
        Vec top(fromB.mX, fromB.mY, fromB.mZ + reach);
        return sweepSpheres(radiusA, radiusB, fromA, fromA + rel, top, top, out) != 0;
    }
    return 1;
}
// 0x80188E88
// NON-MATCHING: two moving spheres: the first contact
int sweepSpheres(float radiusA, float radiusB, const Vec& fromA, const Vec& toA, const Vec& fromB, const Vec& toB, Contact* out)
{
    float reach = radiusA + radiusB;
    Vec relVel = (toA - fromA) - (toB - fromB);
    float quadA = dotProduct(relVel, relVel);
    Vec offset = fromA - fromB;
    float quadC = dotProduct(offset, offset);
    float quadB = dotProduct(relVel, offset);
    if (quadC < reach * reach && quadB <= 0.0f) {
        if (quadC > 0.00001f) {
            out->mNormal = offset.normalized();
        } else {
            out->mNormal.set(0.0f, 0.0f, 1.0f);
        }
        float frac = radiusA / reach;
        out->mPoint = fromA + (fromB - fromA) * frac;
        float dist = fastSqrt(quadC);
        out->mTime = 0.0f;
        out->mDepth = reach - dist;
        return 1;
    }
    float disc = quadB * quadB - quadA * (quadC - reach * reach);
    if (disc <= 0.0f) {
        return 0;
    }
    float hitTime = (-quadB - fastSqrt(disc)) / quadA;
    if (hitTime >= 0.0f && hitTime < 1.0f) {
        Vec pointA = fromA + (toA - fromA) * hitTime;
        Vec pointB = fromB + (toB - fromB) * hitTime;
        out->mNormal = (pointA - pointB).normalized();
        float frac = radiusA / reach;
        out->mDepth = 0.0f;
        out->mTime = hitTime;
        out->mPoint = ((pointB - pointA) * frac) + pointA;
        return 1;
    }
    return 0;
}
// 0x80189358
// Whether two moving spheres meet
int spheresMeet(float radius0, float radius1, const Vec& from0, const Vec& to0, const Vec& from1, const Vec& to1)
{
    float radiusSum = radius0 + radius1;
    Vec relMove = (to0 - from0) - (to1 - from1);
    float relMoveSq = dotProduct(relMove, relMove);
    Vec offset = from0 - from1;
    if (relMoveSq == 0.0f) {
        return dotProduct(offset, offset) < radiusSum * radiusSum;
    }
    float relDot = dotProduct(relMove, offset);
    float disc = relDot * relDot - relMoveSq * (dotProduct(offset, offset) - radiusSum * radiusSum);
    if (disc <= 0.0f) {
        return 0;
    }
    float time0 = (-relDot - fastSqrt(disc)) / relMoveSq;
    float time1 = (-relDot + fastSqrt(disc)) / relMoveSq;
    return time0 <= 1.0f && time1 >= 0.0f;
}

// 0x80189508
// A sphere moving along d against a triangle. NON-MATCHING: a float test the original has in the
// bso form (cror + bso; unsolved, see CLAUDE.md); the original's stack frame is 0x10 bytes smaller;
// 566 of 827 instructions differ (ours has 7 more).
int sphereVsTriangle(float radius, float tmax, const Triangle& tri, const Vec& origin, const Vec& dir, Contact* out)
{
    const Vec* verts = tri.mVertices;
    Vec normal = crossProduct(verts[1] - verts[0], verts[2] - verts[1]).normalized();
    Vec moved = (origin - verts[0]) + dir;
    if (dotProduct(moved, normal) >= radius) {
        return 0;
    }
    float approach = dotProduct(dir, normal);
    if (approach >= 0.0f) {
        return 0;
    }
    if (radius == 0.0f) {
        float hitTime;
        if (tmax != 0.0f && rayTriangleFront(origin, dir, tri, &hitTime, 0) && hitTime >= 0.0f && hitTime < tmax) {
            out->mNormal = normal;
            out->mPoint = origin + dir * hitTime;
            if (hitTime < 0.0f) {
                hitTime = 0.0f;
            }
            out->mDepth = 0.0f;
            out->mTime = hitTime;
            return 1;
        }
        return 0;
    }
    float reach = radius + 0.001f;
    float dsq;
    float bary[2];
    if (dotProduct(origin - verts[0], normal) < reach && (dsq = pointTriangleDistSq(origin, verts[0], verts[1], verts[2], bary), dsq < (reach * reach))) {
        // already touching it
        Vec closest = ((verts[2] - verts[0]) * bary[1]) + (verts[0] + (verts[1] - verts[0]) * bary[0]);
        Vec offset = origin - closest;
        if (dotProduct(dir, offset) > 0.0f) {
            return 0;
        }
        float lengthSq = dotProduct(offset, offset);
        out->mPoint = closest;
        if (lengthSq > 0.0f) {
            offset = offset.normalized();
        } else {
            offset.mY = normal.mY;
            offset.mZ = normal.mZ;
            offset.mX = normal.mX;
        }
        float dist = fastSqrt(dsq);
        out->mNormal = offset;
        out->mTime = 0.0f;
        float depth = reach - dist;
        if (depth < 0.0f) {
            depth = 0.0f;
        }
        out->mDepth = depth;
        return 1;
    }
    if (approach == 0.0f || tmax == 0.0f) {
        return 0;
    }
    Vec off = normal * radius;
    float hitTime;
    if (rayTriangleFront(origin - off, dir, tri, &hitTime, 0) && hitTime >= 0.0f && hitTime < tmax) {
        out->mNormal = normal;
        out->mPoint = (dir * hitTime - off) + origin;
        if (hitTime < 0.0f) {
            hitTime = 0.0f;
        }
        out->mDepth = 0.0f;
        out->mTime = hitTime;
        return 1;
    }
    // the vertices
    int any = 0;
    Vec hitPoint(0.0f, 0.0f, 0.0f);
    Vec hitNormal;
    float quadA = dotProduct(dir, dir);
    int i;
    for (i = 0; i < 3; i++) {
        Vec offset = origin - verts[i];
        float quadC = dotProduct(offset, offset) - radius * radius;
        float quadB = dotProduct(dir, offset);
        float disc = quadB * quadB - quadA * quadC;
        if (disc > 0.0f) {
            float time;
            if (quadB < 0.0f) {
                time = quadC / (-quadB + fastSqrt(disc));
            } else {
                time = (-quadB - fastSqrt(disc)) / quadA;
            }
            if (time >= 0.0f && time < tmax) {
                hitPoint = verts[i];
                any = 1;
                hitNormal = (offset + dir * time).normalized();
                tmax = time;
            }
        }
    }
    // the edges
    int prev = 2;
    for (i = 0; i < 3; i++) {
        Vec offset = origin - verts[i];
        Vec edge = verts[prev] - verts[i];
        float dirDotEdge = dotProduct(dir, edge);
        float edgeSq = dotProduct(edge, edge);
        float offDotEdge = dotProduct(offset, edge);
        float edgeA = quadA * edgeSq - dirDotEdge * dirDotEdge;
        float edgeC = (dotProduct(offset, offset) * edgeSq - offDotEdge * offDotEdge) - radius * radius * edgeSq;
        float edgeB = (edgeSq + edgeSq) * dotProduct(offset, dir) - (offDotEdge + offDotEdge) * dirDotEdge;
        float disc = edgeB * edgeB - edgeA * 4.0f * edgeC;
        if (disc > 0.0f) {
            float time;
            if (edgeB < 0.0f) {
                time = (edgeC + edgeC) / (-edgeB + fastSqrt(disc));
            } else {
                time = (-edgeB - fastSqrt(disc)) / (edgeA + edgeA);
            }
            if (time >= 0.0f && time < tmax) {
                float along = (time * dirDotEdge + offDotEdge) / edgeSq;
                if (along > 0.0f && along < 1.0f) {
                    any = 1;
                    hitPoint = verts[i] + edge * along;
                    hitNormal = ((dir * time - edge * along) + offset).normalized();
                    tmax = time;
                }
            }
        }
        prev = i;
    }
    if (any == 0) {
        return 0;
    }
    if (dotProduct(hitNormal, dir) < 0.0f) {
        out->mPoint = hitPoint;
        out->mNormal = hitNormal;
        out->mDepth = 0.0f;
        out->mTime = tmax;
        return any;
    }
    return 0;
}

#include "elem/unk_static88.h"
