#line 2 "c:/ad/jack/src/elem/mud/rotations.cpp"
// The file name is made up (the original's isn't known).
// Rotations from angles and directions (elem/mud/angles.h).
#include <new>
#include "elem/mud/angles.h"

// Rotations about one axis, returned by value (filled frame-relative; a `Quat` constructed in
// place at the frame base goes through `this`)
static inline Quat rotationZ(float angle)
{
    return Quat(0.0f, 0.0f, sinf(angle * 0.5f), cosf(angle * 0.5f));
}

static inline Quat rotationX(float angle)
{
    return Quat(sinf(angle * 0.5f), 0.0f, 0.0f, cosf(angle * 0.5f));
}

static inline Quat rotationY(float angle)
{
    return Quat(0.0f, sinf(angle * 0.5f), 0.0f, cosf(angle * 0.5f));
}

// 0x800FC630
// The heading about Z, then the pitch about X, then the roll about Y
Quat rotationFromAngles(float heading, float pitch, float roll)
{
    Quat turn = rotationZ(heading);
    Quat tilt = rotationX(pitch);
    Quat spin = rotationY(roll);
    return turn * tilt * spin;
}

static inline void normalizeInPlace(Vec& vec)
{
    float lengthSq = vec.lengthSquared();
    if (lengthSq != 0.0f) {
        vec *= fastRsqrt(lengthSq);
    }
}

static inline Vec sum(const Vec& first, const Vec& second)
{
    return Vec(first.mX + second.mX, first.mY + second.mY, first.mZ + second.mZ);
}

static inline Vec crossProduct(const Vec& first, const Vec& second)
{
    return Vec(first.mY * second.mZ - first.mZ * second.mY, first.mZ * second.mX - first.mX * second.mZ,
               first.mX * second.mY - first.mY * second.mX);
}

// Turns the rotation's Z axis to up (through the halfway vector)
static inline Quat turnZAxisTowards(const Quat& rotation, const Vec& up)
{
    Quat turn;
    Vec from = rotation.getZAxis();
    Vec to = up;
    normalizeInPlace(from);
    normalizeInPlace(to);
    Vec halfway = sum(from, to).normalized();
    Vec axis = crossProduct(from, halfway);
    turn.set(axis.mX, axis.mY, axis.mZ, from.mX * halfway.mX + from.mY * halfway.mY + from.mZ * halfway.mZ);
    return turn * rotation;
}

static inline Quat rotationFromDirectionInline(const Vec& dir, float roll)
{
    return rotationFromAngles(getHeading(dir), getPitch(dir), roll);
}

// 0x800FC738
// Looks along dir with up as the Z axis
Quat lookAlong(const Vec& dir, const Vec& up)
{
    // NON-MATCHING: 7 of 163 instructions differ (ours has 1 fewer), starting before the call to
    // getHeading.
    float along = (up.mX * dir.mX + up.mY * dir.mY + up.mZ * dir.mZ) / dir.lengthSquared();
    Vec upPerp;
    upPerp.mX = up.mX - dir.mX * along;
    upPerp.mY = up.mY - dir.mY * along;
    upPerp.mZ = up.mZ - dir.mZ * along;
    Quat rot = rotationFromDirectionInline(dir, 0.0f);
    return turnZAxisTowards(rot, upPerp);
}

// 0x800FC9C4
Quat turnUpTowards(const Quat& rotation, const Vec& up)
{
    return turnZAxisTowards(rotation, up);
}

// 0x800FCBB8
Quat rotationFromDirection(const Vec& dir, float roll)
{
    return rotationFromDirectionInline(dir, roll);
}

// 0x800FCC24
// The same as getHeading
float getHeadingAlt(const Vec& dir)
{
    return atan2f(-dir.mX, dir.mY);
}

// 0x800FCC50
float getHeading(const Vec& dir)
{
    return atan2f(-dir.mX, dir.mY);
}

#include "elem/unk_static88.h"
