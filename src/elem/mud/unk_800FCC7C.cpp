#line 2 "c:/ad/jack/src/elem/mud/unk_800FCC7C.cpp"
// Heading/pitch angles of a direction (elem/mud/unk_800FCC7C.h), and an abstract class that weak
// references can point to.
#include <new>
#include <math.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_801960B8.h"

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

class Class_800FCE04 : public RefList {
public:
    Class_800FCE04();
    virtual ~Class_800FCE04();
    virtual Vec fn_v01(const Vec& p) = 0;
    virtual void fn_v02() = 0;
    virtual void fn_800FCE6C();
    virtual void fn_800FCE70(const Vec& point, Vec& out, float m[4][4]);  // fn_v01, and an identity
    virtual int fn_800FCEE4();
    virtual const char* fn_800FCEEC();
};

// 0x800FCE04
Class_800FCE04::Class_800FCE04()
{
}

// 0x800FCE20
Class_800FCE04::~Class_800FCE04()
{
    detachAll();
}

// 0x800FCE6C
void Class_800FCE04::fn_800FCE6C()
{
}

// 0x800FCE70
void Class_800FCE04::fn_800FCE70(const Vec& point, Vec& out, float matrix[4][4])
{
    out = fn_v01(point);
    PSMTX44Identity(matrix);
}

// 0x800FCEE4
int Class_800FCE04::fn_800FCEE4()
{
    return 0;
}

// 0x800FCEEC
const char* Class_800FCE04::fn_800FCEEC()
{
    return "";
}
