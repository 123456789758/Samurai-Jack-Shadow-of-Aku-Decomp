#line 2 "c:/ad/jack/src/elem/jointtransform.cpp"
// The file name is made up (the original's isn't known).
// Joint transforms: a joint's matrix from its translation, rotation (Euler angles or a
// quaternion) and scale with its pivots, joint orientation and rotation axis, then a billboard
// mode that turns it towards the camera. The names are made up (Maya's terms for the joint's
// parts); the unmatched builders keep their address names.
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
Quat fn_80185EF4(const Vec& e, int order);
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
    Quat euler = fn_80185EF4(Vec(rotation), def->mRotationOrder);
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

static inline void fn_8016F7FC_inline(Vec& v)  // normalizes in place
{
    float l = v.lengthSquared();
    if (0.0f != l) {
        v *= fastRsqrt(l);
    }
}

static inline Vec fn_8016F7FC_inline2(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec fn_8016F7FC_inline3(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, a.mZ * b.mX - a.mX * b.mZ,
               a.mX * b.mY - a.mY * b.mX);
}

static inline Vec fn_8016F7FC_inline4(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

static inline Vec fn_8016F7FC_inline5(const Quat& q, const Vec& v)  // rotated
{
    Vec r;
    q.rotate(v, r);
    return r;
}

static inline Vec fn_8016F7FC_inline6(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    rotateVector(m, v, r);
    return r;
}

void fn_8016F7FC(const TransformNodeDef* j, TransformContext* cam, const Vec& t, Mat& m)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 157 of 754 instructions differ
    // (ours has 1 more), starting before the call to PSMTX44Identity.
    const Vec& pv = j->mRotatePivot;
    switch (j->mKind) {
    case 0:
        cam->getWorldMatrix(m);
        break;
    case 9:
        PSMTX44Identity(m.mValues);
        break;
    case 1: {
        cam->getWorldMatrix(m);
        Vec p = pv + t;
        makeTranslation(m, fn_8016F7FC_inline4(m, p) - p);
        break;
    }
    case 2: {
        cam->getWorldMatrix(m);
        Vec p = pv + t;
        Quat q(m);
        Vec d = Quat(-q.mX, -q.mY, -q.mZ, q.mW).getZAxis();
        Quat c;
        {
            Vec a(0.0f, 0.0f, 1.0f);
            Vec b = d;
            fn_8016F7FC_inline(a);
            fn_8016F7FC_inline(b);
            Vec h = fn_8016F7FC_inline2(a, b).normalized();
            Vec axis = fn_8016F7FC_inline3(a, h);
            c.set(axis.mX, axis.mY, axis.mZ, a.mX * h.mX + a.mY * h.mY + a.mZ * h.mZ);
        }
        Quat r = q * c;
        m.setTranslation(fn_8016F7FC_inline4(m, p) - fn_8016F7FC_inline5(r, p));
        r.toRotation(m);
        break;
    }
    case 4: {
        cam->getWorldMatrix(m);
        Vec p = pv + t;
        Vec w = fn_8016F7FC_inline4(m, p);
        Vec e;
        cam->getCameraPosition(e);
        Vec d(e.mX - w.mX, e.mY - w.mY, e.mZ - w.mZ);
        Vec z(m.mValues[2][0], m.mValues[2][1], m.mValues[2][2]);
        Vec x(z.mY * d.mZ - z.mZ * d.mY, d.mX * z.mZ - z.mX * d.mZ, z.mX * d.mY - z.mY * d.mX);
        float l = x.lengthSquared();
        Vec y(z.mY * x.mZ - z.mZ * x.mY, z.mZ * x.mX - z.mX * x.mZ, z.mX * x.mY - z.mY * x.mX);
        float sx = fastSqrt(Vec(m.mValues[0][0], m.mValues[0][1], m.mValues[0][2]).lengthSquared());
        if (l != 0.0f) {
            float k = fastRsqrt(l) * sx;
            x.set(x.mX * k, x.mY * k, x.mZ * k);
        }
        float sy = fastSqrt(Vec(m.mValues[1][0], m.mValues[1][1], m.mValues[1][2]).lengthSquared());
        l = y.lengthSquared();
        if (l != 0.0f) {
            float k = sy * fastRsqrt(l);
            y.set(y.mX * k, y.mY * k, y.mZ * k);
        }
        m.mValues[0][0] = x.mX;
        m.mValues[0][1] = x.mY;
        m.mValues[0][2] = x.mZ;
        m.mValues[1][0] = y.mX;
        m.mValues[1][1] = y.mY;
        m.mValues[1][2] = y.mZ;
        m.setTranslation(w - fn_8016F7FC_inline6(m, p));
        break;
    }
    case 3: {
        cam->getWorldMatrix(m);
        Vec p = pv + t;
        Quat q;
        cam->getCameraRotation(q);
        q = Quat(q.mY, -q.mX, q.mW, -q.mZ);
        float s = fastSqrt(Vec(m.mValues[0][0], m.mValues[0][1], m.mValues[0][2]).lengthSquared());
        Vec w = fn_8016F7FC_inline4(m, p);
        m.setTranslation(w - fn_8016F7FC_inline5(q, p) * s);
        q.toRotation(m);
        scaleRows(m, s);
        break;
    }
    case 5: {
        cam->getWorldMatrix(m);
        Vec e;
        cam->getCameraPosition(e);
        m.setTranslation(e - pv);
        break;
    }
    case 7: {
        cam->getWorldMatrix(m);
        Vec e;
        Quat q;
        cam->getPlayerPosition(e);
        cam->getPlayerRotation(q);
        q.toMatrix(m);
        transformPoint4(m, Vec(-pv.mX, -pv.mY, -pv.mZ), *(Vec4*)m[3]);
        addTranslation(m, e);
        break;
    }
    case 8: {
        cam->getWorldMatrix(m);
        Vec e;
        Quat q;
        cam->getCameraPosition(e);
        cam->getCameraRotation(q);
        q.toMatrix(m);
        transformPoint4(m, Vec(-pv.mX, -pv.mY, -pv.mZ), *(Vec4*)m[3]);
        addTranslation(m, e);
        break;
    }
    case 6: {
        cam->getWorldMatrix(m);
        float l = Vec(m.mValues[2][0], m.mValues[2][1], m.mValues[2][2]).lengthSquared();
        if (fabsf(l - 1.0f) <= 0.0001f) {
            break;
        }
        float k = fastRsqrt(l);
        Vec p = pv + t;
        transformPoint4(m, p, *(Vec4*)m[3]);
        scaleRows(m, k);
        transformPoint4(m, -p, *(Vec4*)m[3]);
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
    fn_8016F7FC(def, context, translation, billboard);
    PSMTX44Concat(local.mValues, billboard.mValues, out.mValues);
}

void fn_80170504(const TransformNodeDef* j, TransformContext* cam, const Vec& t, const Vec& r, const Vec& s,
                 Mat& m, Mat& out)
{
    // NON-MATCHING: largely different code; the original calls buildJointMatrixQuat where ours inlines it;
    // ours calls __ml, fn_80185EF4, toMatrix where the original inlines it; the original's stack
    // frame is 0x50 bytes smaller; 71 of 81 instructions differ (ours has 57 more), starting before
    // the call to buildJointMatrixQuat.
    Mat b;
    buildJointMatrixQuat(j, cam, t, r, s, m);
    fn_8016F7FC(j, cam, t, b);
    PSMTX44Concat(m.mValues, b.mValues, out.mValues);
}
