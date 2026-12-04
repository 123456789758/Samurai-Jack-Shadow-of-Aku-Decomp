#line 2 "c:/ad/jack/src/elem/jointtransform.cpp"
// The file name is made up (the original's isn't known).
// Joint transforms: a joint's matrix from its translation, rotation (Euler angles or a
// quaternion) and scale with its pivots, joint orientation and rotation axis, then a billboard
// mode that turns it towards the camera. The names are made up (Maya's terms for the joint's
// parts).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void PSMTX44Identity(float m[4][4]);

void makeTranslation(Mat& m, const Vec& t);
void scaleColumns(Mat& m, const Vec& s);  // scales it
void scaleRows(Mat& m, const Vec& s);
void scaleRows(Mat& m, float s);
void eulerToMatrix(const Vec& e, int order, Mat& m);  // a rotation from angles
Quat rotationFromEuler(const Vec& e, int order);
void transformPoint4(const Mat& m, const Vec& p, Vec4& out);
void rotateVector(const Mat& m, const Vec& v, Vec& out);

// What the transform node tells the builders (elem/mud/nodes.h)
class TransformContext {
public:
    virtual void getWorldMatrix(Mat& out);
    virtual void getParentScale(Vec& out);
    virtual void getCameraPosition(Vec& out);
    virtual void getCameraRotation(Quat& out);
    virtual void getPlayerPosition(Vec& out);
    virtual void getPlayerRotation(Quat& out);
};

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator/(const Vec& a, const Vec& b)
{
    return Vec(a.mX / b.mX, a.mY / b.mY, a.mZ / b.mZ);
}

// A transform node's NodeDef (elem/mud/nodes.cpp has its first part)
struct TransformNodeDef {
    /* 0x00 */ char unk0[0x20];  // the NodeDef
    /* 0x20 */ Vec mScalePivot;
    /* 0x2C */ Vec mScalePivotTranslation;
    /* 0x38 */ Vec mRotatePivot;
    /* 0x44 */ Vec mRotatePivotTranslation;
    /* 0x50 */ unsigned char mKind;  // what the matrix is built from: 0 the world matrix, 9 identity, else a billboard
    /* 0x51 */ unsigned char mRotationOrder;
    /* 0x52 */ char unk52[0x2];
    /* 0x54 */ unsigned char mScaleCompensate;  // a joint divides out its parent's scale
    /* 0x55 */ char unk55[0x3];
    /* 0x58 */ Quat mJointOrient;
    /* 0x68 */ Quat mRotateAxis;
};

// Moves the translation
static inline void addTranslation(Mat& matrix, const Vec& offset)
{
    matrix.mValues[3][0] += offset.mX;
    matrix.mValues[3][1] += offset.mY;
    matrix.mValues[3][2] += offset.mZ;
}

// 0x8016F504
// From Euler angles, with the pivots
void buildJointMatrix(const TransformNodeDef* def, const Vec& translation, const Vec& rotation, const Vec& scale, Mat& out)
{
    Vec scalePivot = -def->mScalePivot;
    Vec toRotatePivot = def->mScalePivot + def->mScalePivotTranslation - def->mRotatePivot;
    Vec rotatePivot = def->mRotatePivot + def->mRotatePivotTranslation;
    makeTranslation(out, scalePivot);
    scaleColumns(out, scale);
    addTranslation(out, toRotatePivot);
    Mat rotationMatrix;
    eulerToMatrix(Vec(rotation), def->mRotationOrder, rotationMatrix);
    PSMTX44Concat(out.mValues, rotationMatrix.mValues, out.mValues);
    addTranslation(out, rotatePivot + translation);
}

// 0x8016F6C4
// A joint's: the rotation between its rotate axis and joint orientation
void buildJointMatrixQuat(const TransformNodeDef* def, TransformContext* parent, const Vec& translation, const Vec& rotation,
                          const Vec& scale, Mat& out)
{
    Quat euler = rotationFromEuler(Vec(rotation), def->mRotationOrder);
    Quat joint = def->mRotateAxis * euler * def->mJointOrient;
    joint.toMatrix(out);
    if (def->mScaleCompensate) {
        Vec parentScale;
        parent->getParentScale(parentScale);
        scaleColumns(out, Vec(1.0f, 1.0f, 1.0f) / parentScale);
    }
    out.setTranslation(translation);
    scaleRows(out, scale);
}

static inline void normalizeInPlace(Vec& vec)  // normalizes in place
{
    float lengthSq = vec.lengthSquared();
    if (0.0f != lengthSq) {
        vec *= fastRsqrt(lengthSq);
    }
}

static inline Vec addVecs(const Vec& left, const Vec& right)
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline Vec crossOf(const Vec& left, const Vec& right)  // cross product
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ,
               left.mX * right.mY - left.mY * right.mX);
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)  // transformed
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

static inline Vec rotatedBy(const Quat& rot, const Vec& vec)  // rotated
{
    Vec result;
    rot.rotate(vec, result);
    return result;
}

static inline Vec rotatedBy2(const Mat& matrix, const Vec& vec)  // rotated
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

// 0x8016F7FC
void computeJoint(const TransformNodeDef* def, TransformContext* cam, const Vec& offset, Mat& matrix)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 157 of 754 instructions differ
    // (ours has 1 more), starting before the call to PSMTX44Identity.
    const Vec& pivot = def->mRotatePivot;
    switch (def->mKind) {
    case 0:
        cam->getWorldMatrix(matrix);
        break;
    case 9:
        PSMTX44Identity(matrix.mValues);
        break;
    case 1: {
        cam->getWorldMatrix(matrix);
        Vec point = pivot + offset;
        makeTranslation(matrix, transformedPoint(matrix, point) - point);
        break;
    }
    case 2: {
        cam->getWorldMatrix(matrix);
        Vec point = pivot + offset;
        Quat rot(matrix);
        Vec toCamera = Quat(-rot.mX, -rot.mY, -rot.mZ, rot.mW).getZAxis();
        Quat turn;
        {
            Vec up(0.0f, 0.0f, 1.0f);
            Vec dirAxis = toCamera;
            normalizeInPlace(up);
            normalizeInPlace(dirAxis);
            Vec halfway = addVecs(up, dirAxis).normalized();
            Vec axis = crossOf(up, halfway);
            turn.set(axis.mX, axis.mY, axis.mZ, up.mX * halfway.mX + up.mY * halfway.mY + up.mZ * halfway.mZ);
        }
        Quat result = rot * turn;
        matrix.setTranslation(transformedPoint(matrix, point) - rotatedBy(result, point));
        result.toRotation(matrix);
        break;
    }
    case 4: {
        cam->getWorldMatrix(matrix);
        Vec point = pivot + offset;
        Vec worldPos = transformedPoint(matrix, point);
        Vec eye;
        cam->getCameraPosition(eye);
        Vec toCamera(eye.mX - worldPos.mX, eye.mY - worldPos.mY, eye.mZ - worldPos.mZ);
        Vec zAxis(matrix.mValues[2][0], matrix.mValues[2][1], matrix.mValues[2][2]);
        Vec xAxis(zAxis.mY * toCamera.mZ - zAxis.mZ * toCamera.mY, toCamera.mX * zAxis.mZ - zAxis.mX * toCamera.mZ, zAxis.mX * toCamera.mY - zAxis.mY * toCamera.mX);
        float lengthSq = xAxis.lengthSquared();
        Vec yAxis(zAxis.mY * xAxis.mZ - zAxis.mZ * xAxis.mY, zAxis.mZ * xAxis.mX - zAxis.mX * xAxis.mZ, zAxis.mX * xAxis.mY - zAxis.mY * xAxis.mX);
        float scaleX = fastSqrt(Vec(matrix.mValues[0][0], matrix.mValues[0][1], matrix.mValues[0][2]).lengthSquared());
        if (lengthSq != 0.0f) {
            float scale = fastRsqrt(lengthSq) * scaleX;
            xAxis.set(xAxis.mX * scale, xAxis.mY * scale, xAxis.mZ * scale);
        }
        float scaleY = fastSqrt(Vec(matrix.mValues[1][0], matrix.mValues[1][1], matrix.mValues[1][2]).lengthSquared());
        lengthSq = yAxis.lengthSquared();
        if (lengthSq != 0.0f) {
            float scale = scaleY * fastRsqrt(lengthSq);
            yAxis.set(yAxis.mX * scale, yAxis.mY * scale, yAxis.mZ * scale);
        }
        matrix.mValues[0][0] = xAxis.mX;
        matrix.mValues[0][1] = xAxis.mY;
        matrix.mValues[0][2] = xAxis.mZ;
        matrix.mValues[1][0] = yAxis.mX;
        matrix.mValues[1][1] = yAxis.mY;
        matrix.mValues[1][2] = yAxis.mZ;
        matrix.setTranslation(worldPos - rotatedBy2(matrix, point));
        break;
    }
    case 3: {
        cam->getWorldMatrix(matrix);
        Vec point = pivot + offset;
        Quat rot;
        cam->getCameraRotation(rot);
        rot = Quat(rot.mY, -rot.mX, rot.mW, -rot.mZ);
        float rowScale = fastSqrt(Vec(matrix.mValues[0][0], matrix.mValues[0][1], matrix.mValues[0][2]).lengthSquared());
        Vec worldPos = transformedPoint(matrix, point);
        matrix.setTranslation(worldPos - rotatedBy(rot, point) * rowScale);
        rot.toRotation(matrix);
        scaleRows(matrix, rowScale);
        break;
    }
    case 5: {
        cam->getWorldMatrix(matrix);
        Vec eye;
        cam->getCameraPosition(eye);
        matrix.setTranslation(eye - pivot);
        break;
    }
    case 7: {
        cam->getWorldMatrix(matrix);
        Vec eye;
        Quat rot;
        cam->getPlayerPosition(eye);
        cam->getPlayerRotation(rot);
        rot.toMatrix(matrix);
        transformPoint4(matrix, Vec(-pivot.mX, -pivot.mY, -pivot.mZ), *(Vec4*)matrix[3]);
        addTranslation(matrix, eye);
        break;
    }
    case 8: {
        cam->getWorldMatrix(matrix);
        Vec eye;
        Quat rot;
        cam->getCameraPosition(eye);
        cam->getCameraRotation(rot);
        rot.toMatrix(matrix);
        transformPoint4(matrix, Vec(-pivot.mX, -pivot.mY, -pivot.mZ), *(Vec4*)matrix[3]);
        addTranslation(matrix, eye);
        break;
    }
    case 6: {
        cam->getWorldMatrix(matrix);
        float lengthSq = Vec(matrix.mValues[2][0], matrix.mValues[2][1], matrix.mValues[2][2]).lengthSquared();
        if (fabsf(lengthSq - 1.0f) <= 0.0001f) {
            break;
        }
        float scale = fastRsqrt(lengthSq);
        Vec point = pivot + offset;
        transformPoint4(matrix, point, *(Vec4*)matrix[3]);
        scaleRows(matrix, scale);
        transformPoint4(matrix, -point, *(Vec4*)matrix[3]);
        break;
    }
    }
}

// 0x80170494
void buildTransformMatrix(const TransformNodeDef* def, TransformContext* context, const Vec& translation,
                          const Vec& rotation, const Vec& scale, Mat& local, Mat& out)
{
    Mat billboard;
    buildJointMatrix(def, translation, rotation, scale, local);
    computeJoint(def, context, translation, billboard);
    PSMTX44Concat(local.mValues, billboard.mValues, out.mValues);
}

// 0x80170504
void computeJointTRS(const TransformNodeDef* def, TransformContext* cam, const Vec& translate, const Vec& rotate, const Vec& scale,
                 Mat& matrix, Mat& out)
{
    // NON-MATCHING: largely different code; the original calls buildJointMatrixQuat where ours inlines it;
    // ours calls __ml, rotationFromEuler, toMatrix where the original inlines it; the original's stack
    // frame is 0x50 bytes smaller; 71 of 81 instructions differ (ours has 57 more), starting before
    // the call to buildJointMatrixQuat.
    Mat base;
    buildJointMatrixQuat(def, cam, translate, rotate, scale, matrix);
    computeJoint(def, cam, translate, base);
    PSMTX44Concat(matrix.mValues, base.mValues, out.mValues);
}
