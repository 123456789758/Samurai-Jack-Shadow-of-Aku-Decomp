#line 2 "c:/ad/jack/src/elem/bent/plane.cpp"
// The file name is made up (the original's isn't known).
// Plane geometry, with a vector class of its own (the same layout as Vec).
// The vector helpers take some arguments as `const` values: an inlined read-only parameter keeps
// the stack temporary's address as a constant, so its fields are read back from registers, while
// references and `this` go through a pointer register.
#include <new>

extern float g_floatHalf;  // 0.5f (elem/bent/quat.cpp)
extern float g_floatThree;  // 3.0f

// One Newton step on the hardware reciprocal square root estimate
static inline float fastRsqrt(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float half = estimate * g_floatHalf;
    return -(estimate * estimate * value - g_floatThree) * half;
}

class PlaneVec {
public:
    PlaneVec() {}
    PlaneVec(float x, float y, float z)
    {
        mX = x;
        mY = y;
        mZ = z;
    }
    PlaneVec(const PlaneVec& other)
    {
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
    }
    PlaneVec& operator*=(float scale)
    {
        mX *= scale;
        mY *= scale;
        mZ *= scale;
        return *this;
    }
    PlaneVec& operator+=(const PlaneVec& other)
    {
        mX += other.mX;
        mY += other.mY;
        mZ += other.mZ;
        return *this;
    }
    float lengthSquared() const { return mX * mX + mY * mY + mZ * mZ; }
    float dot(const PlaneVec other) const { return mX * other.mX + mY * other.mY + mZ * other.mZ; }
    void normalize()
    {
        float lengthSq = lengthSquared();
        if (lengthSq != 0.0f) {
            *this *= fastRsqrt(lengthSq);
        }
    }

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mZ;
};

static inline float dotByValue(const PlaneVec left, const PlaneVec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

static inline float dot3(const PlaneVec& left, const PlaneVec& right)
{
    return left.mX * right.mX + left.mY * right.mY + left.mZ * right.mZ;
}

static inline PlaneVec crossByValue(const PlaneVec left, const PlaneVec right)
{
    return PlaneVec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ,
               left.mX * right.mY - left.mY * right.mX);
}

static inline PlaneVec cross(const PlaneVec& left, const PlaneVec& right)
{
    return PlaneVec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ,
               left.mX * right.mY - left.mY * right.mX);
}

static inline PlaneVec operator*(const PlaneVec& vec, float scale)
{
    return PlaneVec(vec.mX * scale, vec.mY * scale, vec.mZ * scale);
}

static inline PlaneVec operator+(const PlaneVec& left, const PlaneVec& right)
{
    return PlaneVec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline PlaneVec operator-(const PlaneVec& left, const PlaneVec& right)
{
    return PlaneVec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

// A plane: the points p with dot(mNormal, p) + mDistance == 0
struct Plane {
    PlaneVec getNormal() const { return PlaneVec(mNormal.mX, mNormal.mY, mNormal.mZ); }
    float dotNormal(const PlaneVec& point) const { return dot3(mNormal, point); }

    /* 0x00 */ PlaneVec mNormal;
    /* 0x0C */ float mDistance;
};

// 0x8018D264
// Moves point onto the plane if it is behind it
PlaneVec clampToPlane(const Plane& plane, const PlaneVec& point)
{
    float distance = dotByValue(plane.getNormal(), point) + plane.mDistance;
    if (distance < 0.0f) {
        return point - plane.getNormal() * distance;
    }
    return point;
}

// 0x8018D318
// Where the line through start and end crosses the plane
PlaneVec intersectLine(const Plane& plane, const PlaneVec& start, const PlaneVec& end)
{
    float startDist = plane.dotNormal(start);
    float fraction = (-plane.mDistance - startDist) / (plane.dotNormal(end) - startDist);
    PlaneVec dir = end - start;
    dir *= fraction;
    dir += start;
    return dir;
}

// 0x8018D3E4
// The plane through three points
void makePlane(Plane& out, const PlaneVec& point0, const PlaneVec& point1, const PlaneVec& point2)
{
    PlaneVec edge1 = point1 - point0;
    PlaneVec edge2 = point2 - point0;
    PlaneVec normal = cross(edge1, edge2);
    normal.normalize();
    float distance = -dot3(normal, point0);
    out.mNormal.mX = normal.mX;
    out.mNormal.mY = normal.mY;
    out.mNormal.mZ = normal.mZ;
    out.mDistance = distance;
}

// 0x8018D4F8
// The line where two planes meet; 0 if they are parallel
int intersectPlanes(const Plane& plane1, const Plane& plane2, PlaneVec& point, PlaneVec& dir)
{
    float len1Sq = plane1.getNormal().lengthSquared();
    float len2Sq = plane2.getNormal().lengthSquared();
    float dot12 = plane1.getNormal().dot(plane2.getNormal());
    float determinant = len1Sq * len2Sq - dot12 * dot12;
    if (determinant <= 1.1920929e-7f) {
        return 0;
    }
    float invDet = 1.0f / determinant;
    float coef1 = (dot12 * plane2.mDistance - len2Sq * plane1.mDistance) * invDet;
    float coef2 = (dot12 * plane1.mDistance - len1Sq * plane2.mDistance) * invDet;
    point = plane1.getNormal() * coef1 + plane2.getNormal() * coef2;
    dir = crossByValue(plane1.getNormal(), plane2.getNormal());
    return 1;
}
