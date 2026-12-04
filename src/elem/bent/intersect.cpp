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
float pointTriangleDistSq(const Vec& point, const Vec& v0, const Vec& v1, const Vec& v2, float* params)
{
    Vec diff;
    Vec e0;
    Vec e1;
    e0 = v1 - v0;
    e1 = v2 - v0;
    diff = v0 - point;
    float len0Sq = dotProduct(e0, e0);
    float dot01 = dotProduct(e0, e1);
    float len1Sq = dotProduct(e1, e1);
    float dot0 = dotProduct(e0, diff);
    float dot1 = dotProduct(e1, diff);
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

// Ray against a sphere: the first crossing ahead. NON-MATCHING: 9 of 31 instructions differ (ours
// has 1 more), starting before the call to raySphere.
int fn_8018A1D8(float r, const Vec& o, const Vec& d, const Vec& c, float* out)
{
    float t[2];
    if (raySphere(r, o, d, c, t)) {
        float x = t[0];
        if (x >= 0.0f || (x = t[1], x >= 0.0f)) {
            if (out != 0) {
                *out = x;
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

// Moving sphere against a moving upright capsule. NON-MATCHING: 50 of 240 instructions differ (ours
// has 1 fewer), starting before the call to fn_80188E88.
int fn_80188AC8(float r0, float h0, float r1, float h1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Contact* out)
{
    float h = (h0 - r0) + (h1 - r1);
    if (h <= 0.0f) {
        return fn_80188E88(r0, r1, a0, a1, b0, b1, out);
    }
    Vec rel = (a1 - a0) - (b1 - b0);
    Vec base(b0.mX, b0.mY, b0.mZ - h);
    float tt;
    if (rayCylinderSegment(r0 + r1, a0, rel, base, Vec(0.0f, 0.0f, h + h), &tt, 0)) {
        Vec p(rel.mX * tt + a0.mX, rel.mY * tt + a0.mY, rel.mZ * tt + a0.mZ);
        Vec n = b0 - p;
        n.mZ = 0.0f;
        out->mTime = tt;
        out->mNormal = n.normalized();
        out->mPoint = p - out->mNormal * r0;
        out->mDepth = 0.0f;
        return 1;
    }
    if (!fn_80188E88(r0, r1, a0, a0 + rel, base, base, out)) {
        Vec top(b0.mX, b0.mY, b0.mZ + h);
        return fn_80188E88(r0, r1, a0, a0 + rel, top, top, out) != 0;
    }
    return 1;
}
// NON-MATCHING: two moving spheres: the first contact
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Contact* out)
{
    float rr = r0 + r1;
    Vec v = (a1 - a0) - (b1 - b0);
    float a = dotProduct(v, v);
    Vec m = a0 - b0;
    float c = dotProduct(m, m);
    float b = dotProduct(v, m);
    if (c < rr * rr && b <= 0.0f) {
        if (c > 0.00001f) {
            out->mNormal = m.normalized();
        } else {
            out->mNormal.set(0.0f, 0.0f, 1.0f);
        }
        float f = r0 / rr;
        out->mPoint = a0 + (b0 - a0) * f;
        float dist = fastSqrt(c);
        out->mTime = 0.0f;
        out->mDepth = rr - dist;
        return 1;
    }
    float disc = b * b - a * (c - rr * rr);
    if (disc <= 0.0f) {
        return 0;
    }
    float t = (-b - fastSqrt(disc)) / a;
    if (t >= 0.0f && t < 1.0f) {
        Vec pa = a0 + (a1 - a0) * t;
        Vec pb = b0 + (b1 - b0) * t;
        out->mNormal = (pa - pb).normalized();
        float f = r0 / rr;
        out->mDepth = 0.0f;
        out->mTime = t;
        out->mPoint = ((pb - pa) * f) + pa;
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

// A sphere moving along d against a triangle. NON-MATCHING: a float test the original has in the
// bso form (cror + bso; unsolved, see CLAUDE.md); the original's stack frame is 0x10 bytes smaller;
// 566 of 827 instructions differ (ours has 7 more).
int fn_80189508(float r, float tmax, const Triangle& tri, const Vec& o, const Vec& d, Contact* out)
{
    const Vec* v = tri.mVertices;
    Vec n = crossProduct(v[1] - v[0], v[2] - v[1]).normalized();
    Vec q = (o - v[0]) + d;
    if (dotProduct(q, n) >= r) {
        return 0;
    }
    float dn = dotProduct(d, n);
    if (dn >= 0.0f) {
        return 0;
    }
    if (r == 0.0f) {
        float t;
        if (tmax != 0.0f && rayTriangleFront(o, d, tri, &t, 0) && t >= 0.0f && t < tmax) {
            out->mNormal = n;
            out->mPoint = o + d * t;
            if (t < 0.0f) {
                t = 0.0f;
            }
            out->mDepth = 0.0f;
            out->mTime = t;
            return 1;
        }
        return 0;
    }
    float rr = r + 0.001f;
    float dsq;
    float st[2];
    if (dotProduct(o - v[0], n) < rr && (dsq = pointTriangleDistSq(o, v[0], v[1], v[2], st), dsq < (rr * rr))) {
        // already touching it
        Vec cp = ((v[2] - v[0]) * st[1]) + (v[0] + (v[1] - v[0]) * st[0]);
        Vec m = o - cp;
        if (dotProduct(d, m) > 0.0f) {
            return 0;
        }
        float l = dotProduct(m, m);
        out->mPoint = cp;
        if (l > 0.0f) {
            m = m.normalized();
        } else {
            m.mY = n.mY;
            m.mZ = n.mZ;
            m.mX = n.mX;
        }
        float dist = fastSqrt(dsq);
        out->mNormal = m;
        out->mTime = 0.0f;
        float depth = rr - dist;
        if (depth < 0.0f) {
            depth = 0.0f;
        }
        out->mDepth = depth;
        return 1;
    }
    if (dn == 0.0f || tmax == 0.0f) {
        return 0;
    }
    Vec off = n * r;
    float t;
    if (rayTriangleFront(o - off, d, tri, &t, 0) && t >= 0.0f && t < tmax) {
        out->mNormal = n;
        out->mPoint = (d * t - off) + o;
        if (t < 0.0f) {
            t = 0.0f;
        }
        out->mDepth = 0.0f;
        out->mTime = t;
        return 1;
    }
    // the vertices
    int any = 0;
    Vec hp(0.0f, 0.0f, 0.0f);
    Vec hn;
    float a = dotProduct(d, d);
    int i;
    for (i = 0; i < 3; i++) {
        Vec m = o - v[i];
        float c = dotProduct(m, m) - r * r;
        float b = dotProduct(d, m);
        float disc = b * b - a * c;
        if (disc > 0.0f) {
            float tt;
            if (b < 0.0f) {
                tt = c / (-b + fastSqrt(disc));
            } else {
                tt = (-b - fastSqrt(disc)) / a;
            }
            if (tt >= 0.0f && tt < tmax) {
                hp = v[i];
                any = 1;
                hn = (m + d * tt).normalized();
                tmax = tt;
            }
        }
    }
    // the edges
    int j = 2;
    for (i = 0; i < 3; i++) {
        Vec m = o - v[i];
        Vec e = v[j] - v[i];
        float de = dotProduct(d, e);
        float ee = dotProduct(e, e);
        float me = dotProduct(m, e);
        float aa = a * ee - de * de;
        float cc = (dotProduct(m, m) * ee - me * me) - r * r * ee;
        float bb = (ee + ee) * dotProduct(m, d) - (me + me) * de;
        float disc = bb * bb - aa * 4.0f * cc;
        if (disc > 0.0f) {
            float tt;
            if (bb < 0.0f) {
                tt = (cc + cc) / (-bb + fastSqrt(disc));
            } else {
                tt = (-bb - fastSqrt(disc)) / (aa + aa);
            }
            if (tt >= 0.0f && tt < tmax) {
                float s = (tt * de + me) / ee;
                if (s > 0.0f && s < 1.0f) {
                    any = 1;
                    hp = v[i] + e * s;
                    hn = ((d * tt - e * s) + m).normalized();
                    tmax = tt;
                }
            }
        }
        j = i;
    }
    if (any == 0) {
        return 0;
    }
    if (dotProduct(hn, d) < 0.0f) {
        out->mPoint = hp;
        out->mNormal = hn;
        out->mDepth = 0.0f;
        out->mTime = tmax;
        return any;
    }
    return 0;
}

#include "elem/unk_static88.h"
