#line 2 "c:/ad/jack/src/elem/mud/angles.cpp"
// The file name is made up (the original's isn't known).
// Heading/pitch angles of a direction (elem/mud/angles.h), and the base of what makes
// characters at points (the critter generators of jackmain/pignodes.cpp).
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

// What made a character; the character keeps a weak reference to it (its list comes first)
class GeneratorOwner : public RefList {
public:
    GeneratorOwner();
    virtual ~GeneratorOwner();
    virtual Vec getSpawnPoint(int i) = 0;
    virtual void critterRemoved(int i) = 0;  // its character i was removed
    virtual void critterGone(int i);  // its character i is gone for good
    virtual void getRespawnPlace(int i, Vec& pos, float matrix[4][4]);
    virtual int respawns();  // whether its characters are made again
    virtual const char* getOwnerName();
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
void GeneratorOwner::critterGone(int i)
{
}

// 0x800FCE70
void GeneratorOwner::getRespawnPlace(int i, Vec& pos, float matrix[4][4])
{
    pos = getSpawnPoint(i);
    PSMTX44Identity(matrix);
}

// 0x800FCEE4
int GeneratorOwner::respawns()
{
    return 0;
}

// 0x800FCEEC
const char* GeneratorOwner::getOwnerName()
{
    return "";
}
