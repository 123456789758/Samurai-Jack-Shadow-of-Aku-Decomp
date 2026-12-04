#line 2 "c:/ad/jack/src/elem/mud/angles.cpp"
// The file name is made up (the original's isn't known).
// Heading/pitch angles of a direction (elem/mud/angles.h), and an abstract class that weak
// references can point to.
#include <new>
#include <math.h>
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include "elem/bent/pad.h"

extern "C" void PSMTX44Identity(float m[4][4]);

// 0x800FCC7C
float getHeading(const Quat& rotation)
{
    Vec axis = rotation.getYAxis();
    return atan2f(-axis.mX, axis.mY);
}

static inline float reciprocalSqrt(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float half = estimate * g_floatHalf;
    estimate = (-(estimate * estimate * value - g_floatThree)) * half;
    return estimate;
}

// 0x800FCCB4
float getPitch(const Vec& dir)
{
    float height = dir.mZ;
    return asinf(height * reciprocalSqrt(dir.lengthSquared()));
}

// 0x800FCD0C
float getPitch(const Quat& rotation)
{
    return getPitch(rotation.getYAxis());
}

// 0x800FCD74
Vec directionFromAngles(float heading, float pitch)
{
    float dirX = -sinf(heading);
    float dirY = cosf(heading);
    float horizontal = cosf(pitch);
    float dirZ = sinf(pitch);
    return Vec(dirX * horizontal, dirY * horizontal, dirZ);
}

class GeneratorOwner : public RefList {
public:
    GeneratorOwner();
    virtual ~GeneratorOwner();
    virtual Vec fn_v01(const Vec& p) = 0;
    virtual void fn_v02() = 0;
    virtual void fn_800FCE6C();
    virtual void fn_800FCE70(const Vec& point, Vec& out, float m[4][4]);  // fn_v01, and an identity
    virtual int fn_800FCEE4();
    virtual const char* fn_800FCEEC();
};

// 0x800FCE04
GeneratorOwner::GeneratorOwner()
{
}

// 0x800FCE20
GeneratorOwner::~GeneratorOwner()
{
    detachAll();
}

// 0x800FCE6C
void GeneratorOwner::fn_800FCE6C()
{
}

// 0x800FCE70
void GeneratorOwner::fn_800FCE70(const Vec& point, Vec& out, float matrix[4][4])
{
    out = fn_v01(point);
    PSMTX44Identity(matrix);
}

// 0x800FCEE4
int GeneratorOwner::fn_800FCEE4()
{
    return 0;
}

// 0x800FCEEC
const char* GeneratorOwner::fn_800FCEEC()
{
    return "";
}
