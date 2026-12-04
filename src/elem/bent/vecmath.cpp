#line 2 "c:/ad/jack/src/elem/bent/vecmath.cpp"
// The file name is made up (the original's isn't known).
// 4x4 matrices (elem/bent/vecmath.h): row vectors, translation in row 3.
#include <new>
#include "elem/bent/vecmath.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);

static inline Vec cross(const Vec& left, const Vec& right)
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ, left.mX * right.mY - left.mY * right.mX);
}

static inline Vec operator-(const Vec& left, const Vec& right)
{
    return Vec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

static inline float dot3(const Vec& left, const Vec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

void transformPoint4(const Mat& m, const Vec& in, Vec4& out);
void rotateVector(const Mat& m, const Vec& in, Vec& out);

// 0x80194800
// A vector perpendicular to v
Vec perpendicular(const Vec& vec)
{
    float absX = absValue(vec.mX);
    float absY = absValue(vec.mY);
    if (absX < absY) {
        if (absX < absValue(vec.mZ)) {
            return Vec(0.0f, vec.mZ, -vec.mY);
        }
        return Vec(vec.mY, -vec.mX, 0.0f);
    }
    if (absY < absValue(vec.mZ)) {
        return Vec(-vec.mZ, 0.0f, vec.mX);
    }
    return Vec(vec.mY, -vec.mX, 0.0f);
}

// 0x801948A8
// Rotation by angle around axis
void makeAxisRotation(Mat& matrix, const Vec& axis, float angle)
{
    // NON-MATCHING: same instructions, different scheduling and registers
    float cosine = cosf(angle);
    float sine = sinf(angle);
    float invLength = fastRsqrt(axis.lengthSquared());
    float axisX = axis.mX * invLength;
    float axisY = axis.mY * invLength;
    float axisZ = axis.mZ * invLength;
    float versine = 1.0f - cosine;
    matrix.mValues[0][1] = (sine * axisZ) + (versine * axisX * axisY);
    matrix.mValues[1][0] = versine * axisX * axisY - sine * axisZ;
    matrix.mValues[1][2] = versine * axisY * axisZ + sine * axisX;
    matrix.mValues[0][2] = versine * axisX * axisZ - sine * axisY;
    matrix.mValues[0][0] = versine * axisX * axisX + cosine;
    matrix.mValues[1][1] = versine * axisY * axisY + cosine;
    matrix.mValues[2][2] = versine * axisZ * axisZ + cosine;
    matrix.mValues[2][0] = versine * axisX * axisZ + sine * axisY;
    matrix.mValues[2][1] = versine * axisY * axisZ - sine * axisX;
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    setFloatBits(matrix.mValues[2][3], 0);
    setFloatBits(matrix.mValues[3][0], 0);
    setFloatBits(matrix.mValues[3][1], 0);
    setFloatBits(matrix.mValues[3][2], 0);
    setFloatBits(matrix.mValues[3][3], 0x3F800000);
}

// 0x801949D4
// View matrix at eye looking at target
void makeLookAt(Mat& matrix, const Vec& eye, const Vec& target, const Vec& up)
{
    // NON-MATCHING: the original stores m[3][0] with an update store (stfsu) through a copy of m, which changes the scheduling
    Vec zAxis = (eye - target).normalized();
    Vec xAxis = cross(up, zAxis).normalized();
    Vec yAxis = cross(zAxis, xAxis);
    matrix.setColumn(0, xAxis);
    matrix.setColumn(1, yAxis);
    matrix.setColumn(2, zAxis);
    matrix.setColumn(3, Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    transformPoint4(matrix, -eye, *(Vec4*)matrix[3]);
}

static inline Vec rotateCopy(const Mat& matrix, const Vec& vec)
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

static inline void swapFloats(float& left, float& right)
{
    float saved = left;
    left = right;
    right = saved;
}

// 0x80194C2C
// Inverts a rotation and translation in place
void invertRigid(Mat& matrix)
{
    swapFloats(matrix[0][1], matrix[1][0]);
    swapFloats(matrix[0][2], matrix[2][0]);
    swapFloats(matrix[1][2], matrix[2][1]);
    Vec translation(*(const Vec*)matrix.mValues[3]);
    matrix.setTranslation(rotateCopy(matrix, -translation));
}

// 0x80194CF0
// matrix * vec, as a column vector
void multiplyColumn(const Mat& matrix, const Vec4& vec, Vec4& out)
{
    float resultX = vec.dot(matrix.getRow(0));
    float resultY = vec.dot(matrix.getRow(1));
    float resultZ = vec.dot(matrix.getRow(2));
    float resultW = vec.dot(matrix.getRow(3));
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
    out.mW = resultW;
}

// 0x80194E1C
// Reflection in a plane (normal, distance)
void makeReflection(Mat& matrix, const Vec4& plane)
{
    const Vec& normal = *(const Vec*)&plane;
    Vec point = normal * -plane.mW;
    float offset = dot3(normal, point) * 2.0f;
    matrix.setColumn(0, 1.0f - normal.mX * normal.mX * 2.0f, normal.mX * -2.0f * normal.mY, normal.mX * -2.0f * normal.mZ, offset * normal.mX);
    matrix.setColumn(1, normal.mX * -2.0f * normal.mY, 1.0f - normal.mY * normal.mY * 2.0f, normal.mY * -2.0f * normal.mZ, offset * normal.mY);
    matrix.setColumn(2, normal.mX * -2.0f * normal.mZ, normal.mY * -2.0f * normal.mZ, 1.0f - normal.mZ * normal.mZ * 2.0f, offset * normal.mZ);
    Vec4 lastColumn;
    lastColumn.mX = lastColumn.mY = lastColumn.mZ = 0.0f;
    lastColumn.mW = 1.0f;
    matrix.setColumn(3, lastColumn);
}

class MatPair {
public:
    MatPair(const Mat& first, const Mat& second) : mFirst(first), mSecond(second) {}

    /* 0x00 */ Mat mFirst;
    /* 0x40 */ Mat mSecond;
};

Mat g_identity(1.0f);
Mat g_zeroMatrix(0.0f);
MatPair g_identityPair(g_identity, g_identity);
MatPair g_zeroPair(g_zeroMatrix, g_zeroMatrix);

// 0x801951D8
Mat& makeScale(Mat& matrix, float scaleX, float scaleY, float scaleZ, float scaleW)
{
    matrix.mValues[0][0] = scaleX;
    matrix.mValues[0][1] = 0.0f;
    matrix.mValues[0][2] = 0.0f;
    matrix.mValues[0][3] = 0.0f;
    matrix.mValues[1][0] = 0.0f;
    matrix.mValues[1][1] = scaleY;
    matrix.mValues[1][2] = 0.0f;
    matrix.mValues[1][3] = 0.0f;
    matrix.mValues[2][0] = 0.0f;
    matrix.mValues[2][1] = 0.0f;
    matrix.mValues[2][2] = scaleZ;
    matrix.mValues[2][3] = 0.0f;
    matrix.mValues[3][0] = 0.0f;
    matrix.mValues[3][1] = 0.0f;
    matrix.mValues[3][2] = 0.0f;
    matrix.mValues[3][3] = scaleW;
    return matrix;
}

// 0x80195228
Mat& makeScaleFrom(Mat& matrix, const Vec4& scale)
{
    // NON-MATCHING: the original loads s.unkC first
    return makeScale(matrix, scale.mX, scale.mY, scale.mZ, scale.mW);
}

// 0x80195288
// Clears the matrix with paired-single stores
void makeZero(Mat& matrix)
{
    asm volatile("psq_st %1,0(%0),0,0\n\t"
                 "psq_st %1,8(%0),0,0\n\t"
                 "psq_st %1,16(%0),0,0\n\t"
                 "psq_st %1,24(%0),0,0\n\t"
                 "psq_st %1,32(%0),0,0\n\t"
                 "psq_st %1,40(%0),0,0\n\t"
                 "psq_st %1,48(%0),0,0\n\t"
                 "psq_st %1,56(%0),0,0"
                 :
                 : "b"(&matrix), "f"(g_floatZero)
                 : "memory");
}

// 0x801952B0
void makeTranslation(Mat& matrix, const Vec& translation)
{
    asm volatile("psq_l 1,0(%1),0,0\n\t"
                 "psq_l 2,8(%1),1,0\n\t"
                 "ps_merge10 3,2,%2\n\t"
                 "ps_merge01 4,%2,2\n\t"
                 "psq_st 3,0(%0),0,0\n\t"
                 "psq_st %2,8(%0),0,0\n\t"
                 "psq_st 4,16(%0),0,0\n\t"
                 "psq_st %2,24(%0),0,0\n\t"
                 "psq_st %2,32(%0),0,0\n\t"
                 "psq_st 3,40(%0),0,0\n\t"
                 "psq_st 1,48(%0),0,0\n\t"
                 "psq_st 2,56(%0),0,0"
                 :
                 : "b"(&matrix), "b"(&translation), "f"(g_floatZero)
                 : "fr1", "fr2", "fr3", "fr4", "memory");
}

// 0x801952E8
// matrix = rotation * matrix
void preRotate(Mat& matrix, const Vec& axis, float angle)
{
    Mat rotation;
    makeAxisRotation(rotation, axis, angle);
    PSMTX44Concat(&rotation, &matrix, &matrix);
}

// 0x80195328
// matrix = matrix * rotation
void postRotate(Mat& matrix, const Vec& axis, float angle)
{
    Mat rotation;
    makeAxisRotation(rotation, axis, angle);
    PSMTX44Concat(&matrix, &rotation, &matrix);
}

// 0x80195368
// Scales the three axis rows
void scaleRows(Mat& matrix, const Vec& scale)
{
    matrix.mValues[0][0] *= scale.mX;
    matrix.mValues[0][1] *= scale.mX;
    matrix.mValues[0][2] *= scale.mX;
    matrix.mValues[1][0] *= scale.mY;
    matrix.mValues[1][1] *= scale.mY;
    matrix.mValues[1][2] *= scale.mY;
    matrix.mValues[2][0] *= scale.mZ;
    matrix.mValues[2][1] *= scale.mZ;
    matrix.mValues[2][2] *= scale.mZ;
}

// 0x801953FC
void scaleRows(Mat& matrix, float scale)
{
    matrix.mValues[0][0] *= scale;
    matrix.mValues[0][1] *= scale;
    matrix.mValues[0][2] *= scale;
    matrix.mValues[1][0] *= scale;
    matrix.mValues[1][1] *= scale;
    matrix.mValues[1][2] *= scale;
    matrix.mValues[2][0] *= scale;
    matrix.mValues[2][1] *= scale;
    matrix.mValues[2][2] *= scale;
}

// 0x8019546C
// Scales the first three columns of all rows (the translation too)
void scaleColumns(Mat& matrix, const Vec& scale)
{
    matrix.mValues[0][0] *= scale.mX;
    matrix.mValues[0][1] *= scale.mY;
    matrix.mValues[0][2] *= scale.mZ;
    matrix.mValues[1][0] *= scale.mX;
    matrix.mValues[1][1] *= scale.mY;
    matrix.mValues[1][2] *= scale.mZ;
    matrix.mValues[2][0] *= scale.mX;
    matrix.mValues[2][1] *= scale.mY;
    matrix.mValues[2][2] *= scale.mZ;
    matrix.mValues[3][0] *= scale.mX;
    matrix.mValues[3][1] *= scale.mY;
    matrix.mValues[3][2] *= scale.mZ;
}

// 0x80195530
void scaleColumns(Mat& matrix, float scale)
{
    matrix.mValues[0][0] *= scale;
    matrix.mValues[0][1] *= scale;
    matrix.mValues[0][2] *= scale;
    matrix.mValues[1][0] *= scale;
    matrix.mValues[1][1] *= scale;
    matrix.mValues[1][2] *= scale;
    matrix.mValues[2][0] *= scale;
    matrix.mValues[2][1] *= scale;
    matrix.mValues[2][2] *= scale;
    matrix.mValues[3][0] *= scale;
    matrix.mValues[3][1] *= scale;
    matrix.mValues[3][2] *= scale;
}

// 0x801955C4
// Scales the first three columns of the axis rows
void scaleBasisColumns(Mat& matrix, const Vec& scale)
{
    matrix.mValues[0][0] *= scale.mX;
    matrix.mValues[0][1] *= scale.mY;
    matrix.mValues[0][2] *= scale.mZ;
    matrix.mValues[1][0] *= scale.mX;
    matrix.mValues[1][1] *= scale.mY;
    matrix.mValues[1][2] *= scale.mZ;
    matrix.mValues[2][0] *= scale.mX;
    matrix.mValues[2][1] *= scale.mY;
    matrix.mValues[2][2] *= scale.mZ;
}

// 0x80195658
void scaleBasisColumns(Mat& matrix, float scale)
{
    matrix.mValues[0][0] *= scale;
    matrix.mValues[0][1] *= scale;
    matrix.mValues[0][2] *= scale;
    matrix.mValues[1][0] *= scale;
    matrix.mValues[1][1] *= scale;
    matrix.mValues[1][2] *= scale;
    matrix.mValues[2][0] *= scale;
    matrix.mValues[2][1] *= scale;
    matrix.mValues[2][2] *= scale;
}

// Orthographic projections
// 0x801956C8
void ortho(Mat& matrix, float width, float height, float nearZ, float farZ)
{
    matrix.mValues[0][0] = 2.0f / width;
    float depthScale = 1.0f / (nearZ - farZ);
    setFloatBits(matrix.mValues[0][1], 0);
    setFloatBits(matrix.mValues[0][2], 0);
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][0], 0);
    matrix.mValues[1][1] = 2.0f / height;
    setFloatBits(matrix.mValues[1][2], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    setFloatBits(matrix.mValues[2][0], 0);
    setFloatBits(matrix.mValues[2][1], 0);
    matrix.mValues[2][2] = -depthScale;
    setFloatBits(matrix.mValues[2][3], 0);
    setFloatBits(matrix.mValues[3][0], 0);
    setFloatBits(matrix.mValues[3][1], 0);
    matrix.mValues[3][2] = nearZ * depthScale;
    setFloatBits(matrix.mValues[3][3], 0x3F800000);
}

// 0x8019573C
void ortho2(Mat& matrix, float width, float height, float nearZ, float farZ)
{
    matrix.mValues[0][0] = 2.0f / width;
    float depthScale = -1.0f / (farZ - nearZ);
    setFloatBits(matrix.mValues[0][1], 0);
    setFloatBits(matrix.mValues[0][2], 0);
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][0], 0);
    matrix.mValues[1][1] = 2.0f / height;
    setFloatBits(matrix.mValues[1][2], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    setFloatBits(matrix.mValues[2][0], 0);
    setFloatBits(matrix.mValues[2][1], 0);
    matrix.mValues[2][2] = depthScale;
    setFloatBits(matrix.mValues[2][3], 0);
    setFloatBits(matrix.mValues[3][0], 0);
    setFloatBits(matrix.mValues[3][1], 0);
    matrix.mValues[3][2] = farZ * depthScale;
    setFloatBits(matrix.mValues[3][3], 0x3F800000);
}

// 0x801957AC
void makeFrustum(Mat& matrix, float left, float right, float bottom, float top, float nearZ, float farZ)
{
    // NON-MATCHING: b + t is computed before b - t in the original (scheduling)
    matrix.mValues[0][0] = -2.0f / (left - right);
    float depthScale = 1.0f / (nearZ - farZ);
    setFloatBits(matrix.mValues[0][1], 0);
    setFloatBits(matrix.mValues[0][2], 0);
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][0], 0);
    matrix.mValues[1][1] = -2.0f / (bottom - top);
    setFloatBits(matrix.mValues[1][2], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    setFloatBits(matrix.mValues[2][0], 0);
    setFloatBits(matrix.mValues[2][1], 0);
    matrix.mValues[2][2] = -depthScale;
    setFloatBits(matrix.mValues[2][3], 0);
    matrix.mValues[3][0] = (left + right) / (left - right);
    matrix.mValues[3][1] = (bottom + top) / (bottom - top);
    matrix.mValues[3][2] = nearZ * depthScale;
    setFloatBits(matrix.mValues[3][3], 0x3F800000);
}

// 0x80195838
void makeOrtho(Mat& matrix, float left, float right, float bottom, float top, float nearZ, float farZ)
{
    // NON-MATCHING: b + t is computed before b - t in the original (scheduling)
    matrix.mValues[0][0] = -2.0f / (left - right);
    float depthScale = -1.0f / (farZ - nearZ);
    setFloatBits(matrix.mValues[0][1], 0);
    setFloatBits(matrix.mValues[0][2], 0);
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][0], 0);
    matrix.mValues[1][1] = -2.0f / (bottom - top);
    setFloatBits(matrix.mValues[1][2], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    setFloatBits(matrix.mValues[2][0], 0);
    setFloatBits(matrix.mValues[2][1], 0);
    matrix.mValues[2][2] = depthScale;
    setFloatBits(matrix.mValues[2][3], 0);
    matrix.mValues[3][0] = (left + right) / (left - right);
    matrix.mValues[3][1] = (bottom + top) / (bottom - top);
    matrix.mValues[3][2] = farZ * depthScale;
    setFloatBits(matrix.mValues[3][3], 0x3F800000);
}

// Perspective projections
// 0x801958C0
void frustum(Mat& matrix, float left, float right, float bottom, float top, float nearZ, float farZ)
{
    float depthScale = farZ / (nearZ - farZ);
    matrix.mValues[0][0] = 2.0f / (right - left);
    setFloatBits(matrix.mValues[0][1], 0);
    setFloatBits(matrix.mValues[0][2], 0);
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][0], 0);
    matrix.mValues[1][1] = 2.0f / (top - bottom);
    setFloatBits(matrix.mValues[1][2], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    matrix.mValues[2][0] = (left + right) / (right - left);
    matrix.mValues[2][1] = (bottom + top) / (top - bottom);
    matrix.mValues[2][2] = depthScale;
    setFloatBits(matrix.mValues[2][3], 0xBF800000);
    setFloatBits(matrix.mValues[3][0], 0);
    setFloatBits(matrix.mValues[3][1], 0);
    matrix.mValues[3][2] = nearZ * depthScale;
    setFloatBits(matrix.mValues[3][3], 0);
}

// 0x80195940
void frustum2(Mat& matrix, float left, float right, float bottom, float top, float nearZ, float farZ)
{
    matrix.mValues[0][0] = 2.0f / (right - left);
    float depthScale = farZ / (nearZ - farZ);
    setFloatBits(matrix.mValues[0][1], 0);
    setFloatBits(matrix.mValues[0][2], 0);
    setFloatBits(matrix.mValues[0][3], 0);
    setFloatBits(matrix.mValues[1][0], 0);
    matrix.mValues[1][1] = 2.0f / (top - bottom);
    setFloatBits(matrix.mValues[1][2], 0);
    setFloatBits(matrix.mValues[1][3], 0);
    matrix.mValues[2][0] = (left + right) / (right - left);
    matrix.mValues[2][1] = (bottom + top) / (top - bottom);
    matrix.mValues[3][2] = nearZ * depthScale;
    matrix.mValues[2][2] = depthScale + 1.0f;
    setFloatBits(matrix.mValues[2][3], 0xBF800000);
    setFloatBits(matrix.mValues[3][0], 0);
    setFloatBits(matrix.mValues[3][1], 0);
    setFloatBits(matrix.mValues[3][3], 0);
}

// 0x801959CC
void perspective(Mat& matrix, float fovX, float fovY, float aspect, float nearZ, float farZ)
{
    float halfWidth = tanf(fovX * 0.008726646f);
    float halfHeight = tanf(fovY * 0.008726646f);
    if (halfWidth > halfHeight * aspect) {
        halfWidth = halfHeight * aspect;
    } else {
        halfHeight = halfWidth / aspect;
    }
    frustum(matrix, -halfWidth, halfWidth, -halfHeight, halfHeight, nearZ, farZ);
}

// 0x80195AEC
void makePerspective(Mat& matrix, float fovx, float fovy, float aspect, float nearZ, float farZ)
{
    // NON-MATCHING: the inlined frustum2 computes f / (n - f) last in the original
    float halfWidth = tanf(fovx * 0.008726646f);
    float halfHeight = tanf(fovy * 0.008726646f);
    if (halfWidth > halfHeight * aspect) {
        halfWidth = halfHeight * aspect;
    } else {
        halfHeight = halfWidth / aspect;
    }
    frustum2(matrix, -halfWidth, halfWidth, -halfHeight, halfHeight, nearZ, farZ);
}

// 0x80195C18
// Transforms a point
void transformPoint(const Mat& matrix, const Vec& in, Vec& out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[1][0] + in.mZ * matrix.mValues[2][0] + matrix.mValues[3][0];
    float resultY = in.mX * matrix.mValues[0][1] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[2][1] + matrix.mValues[3][1];
    float resultZ = in.mX * matrix.mValues[0][2] + in.mY * matrix.mValues[1][2] + in.mZ * matrix.mValues[2][2] + matrix.mValues[3][2];
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
}

// 0x80195C94
// The same as transformPoint
void transformPointAlt(const Mat& matrix, const Vec& in, Vec& out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[1][0] + in.mZ * matrix.mValues[2][0] + matrix.mValues[3][0];
    float resultY = in.mX * matrix.mValues[0][1] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[2][1] + matrix.mValues[3][1];
    float resultZ = in.mX * matrix.mValues[0][2] + in.mY * matrix.mValues[1][2] + in.mZ * matrix.mValues[2][2] + matrix.mValues[3][2];
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
}

// 0x80195D10
void transformPoint4(const Mat& matrix, const Vec& in, Vec4& out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[1][0] + in.mZ * matrix.mValues[2][0] + matrix.mValues[3][0];
    float resultY = in.mX * matrix.mValues[0][1] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[2][1] + matrix.mValues[3][1];
    float resultZ = in.mX * matrix.mValues[0][2] + in.mY * matrix.mValues[1][2] + in.mZ * matrix.mValues[2][2] + matrix.mValues[3][2];
    float resultW = in.mX * matrix.mValues[0][3] + in.mY * matrix.mValues[1][3] + in.mZ * matrix.mValues[2][3] + matrix.mValues[3][3];
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
    out.mW = resultW;
}

// 0x80195DB0
void transformVec4(const Mat& matrix, const Vec4& in, Vec4& out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[1][0] + in.mZ * matrix.mValues[2][0] + in.mW * matrix.mValues[3][0];
    float resultY = in.mX * matrix.mValues[0][1] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[2][1] + in.mW * matrix.mValues[3][1];
    float resultZ = in.mX * matrix.mValues[0][2] + in.mY * matrix.mValues[1][2] + in.mZ * matrix.mValues[2][2] + in.mW * matrix.mValues[3][2];
    float resultW = in.mX * matrix.mValues[0][3] + in.mY * matrix.mValues[1][3] + in.mZ * matrix.mValues[2][3] + in.mW * matrix.mValues[3][3];
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
    out.mW = resultW;
}

// 0x80195E54
// Rotates a vector
void rotateVector(const Mat& matrix, const Vec& in, Vec& out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[1][0] + in.mZ * matrix.mValues[2][0];
    float resultY = in.mX * matrix.mValues[0][1] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[2][1];
    float resultZ = in.mX * matrix.mValues[0][2] + in.mY * matrix.mValues[1][2] + in.mZ * matrix.mValues[2][2];
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
}

// 0x80195EB8
void rotateVectorXY(const Mat& matrix, const Vec& in, float* out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[1][0] + in.mZ * matrix.mValues[2][0];
    float resultY = in.mX * matrix.mValues[0][1] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[2][1];
    out[0] = resultX;
    out[1] = resultY;
}

// 0x80195F00
// Rotates by the transpose
void rotateVectorTransposed(const Mat& matrix, const Vec& in, Vec& out)
{
    float resultX = in.mX * matrix.mValues[0][0] + in.mY * matrix.mValues[0][1] + in.mZ * matrix.mValues[0][2];
    float resultY = in.mX * matrix.mValues[1][0] + in.mY * matrix.mValues[1][1] + in.mZ * matrix.mValues[1][2];
    float resultZ = in.mX * matrix.mValues[2][0] + in.mY * matrix.mValues[2][1] + in.mZ * matrix.mValues[2][2];
    out.mX = resultX;
    out.mY = resultY;
    out.mZ = resultZ;
}

// 0x80195F64
// multiplyColumn with the rigid inverse of matrix
void multiplyColumnInverse(const Mat& matrix, const Vec4& in, Vec4& out)
{
    Mat inverse;
    inverse = matrix;
    invertRigid(inverse);
    multiplyColumn(inverse, in, out);
}

// 0x80196014
int matricesNearlyEqual(const Mat& left, const Mat& right, float epsilon)
{
    const float* leftValues = &left[0][0];
    const float* rightValues = &right[0][0];
    for (int i = 0; i < 16; i++) {
        float diff = leftValues[i] - rightValues[i];
        if (diff < -epsilon || diff > epsilon) {
            return 0;
        }
    }
    return 1;
}

// 0x80196058
int matricesEqual(const Mat& left, const Mat& right)
{
    const float* leftValues = &left.mValues[0][0] - 1;
    const float* rightValues = &right.mValues[0][0] - 1;
    int i = 16;
    do {
        if (*++leftValues != *++rightValues) {
            return 0;
        }
    } while (--i);
    return 1;
}
