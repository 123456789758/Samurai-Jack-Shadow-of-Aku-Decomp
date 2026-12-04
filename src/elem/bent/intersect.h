#ifndef ELEM_BENT_INTERSECT_H
#define ELEM_BENT_INTERSECT_H
// The file name is made up (the original's isn't known).
// Intersection tests (elem/bent/intersect.cpp), which also has the accessors of the node
// programs' header
#include "elem/bent/vecmath.h"

class AABox;

// A compiled node program (run by elem/bent/expression.cpp): this header, the constants, then
// the code
class ProgramHeader {
public:
    unsigned char getConstantCount() const;
    unsigned char getVariableCount() const;
    unsigned char getInputCount() const;
    unsigned char getOutputCount() const;
    const float* getConstants() const;
    const unsigned char* getCode() const;

    /* 0x00 */ unsigned char mConstantCount;
    /* 0x01 */ unsigned char mVariableCount;
    /* 0x02 */ unsigned char mInputCount;
    /* 0x03 */ unsigned char mOutputCount;
};

struct Triangle {
    /* 0x00 */ Vec mVertices[3];
};

struct Contact {
    /* 0x00 */ Vec mPoint;
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ float mTime;  // of the movement, 0 to 1
    /* 0x1C */ float mDepth;  // when they already overlapped
};

int rayTriangleFront(const Vec& origin, const Vec& dir, const Triangle& tri, float* time, float* barycentric);
int rayTriangle(const Vec& origin, const Vec& dir, const Triangle& tri, float* time, float* barycentric);
float pointTriangleDistSq(const Vec& point, const Vec& v0, const Vec& v1, const Vec& v2, float* params);
int raySphere(float radius, const Vec& origin, const Vec& dir, const Vec& center, float* times);
int rayCylinder(float radius, const Vec& origin, const Vec& dir, const Vec& base, const Vec& axis, float* times,
                float* heights);
float boxPlaneDistance(const Vec4& plane, const AABox& box);
float boxPlaneSide(const Vec4& plane, const AABox& box);
int fn_80188AC8(float r0, float h0, float r1, float h1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Contact* out);
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Contact* out);
int spheresMeet(float radius0, float radius1, const Vec& from0, const Vec& to0, const Vec& from1, const Vec& to1);
int fn_80189508(float r, float tmax, const Triangle& tri, const Vec& o, const Vec& d, Contact* out);
int fn_8018A1D8(float r, const Vec& o, const Vec& d, const Vec& c, float* out);
int rayCylinderSegment(float radius, const Vec& origin, const Vec& dir, const Vec& base, const Vec& axis, float* time,
                       float* height);

#endif
