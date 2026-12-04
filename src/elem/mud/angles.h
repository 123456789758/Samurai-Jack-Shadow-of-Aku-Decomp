#ifndef ELEM_MUD_ANGLES_H
#define ELEM_MUD_ANGLES_H
// The file name is made up (the original's isn't known).
// Heading/pitch angles of directions and rotations (elem/mud/rotations.cpp,
// elem/mud/angles.cpp). The heading is about Z (0 along +Y), the pitch about X.
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"

float getHeading(const Vec& dir);
float getHeading(const Quat& rotation);  // of its Y axis
float getPitch(const Vec& dir);
float getPitch(const Quat& rotation);
Vec directionFromAngles(float heading, float pitch);

Quat rotationFromAngles(float heading, float pitch, float roll);
Quat fn_800FC738(const Vec& dir, const Vec& up);  // looks along dir, with up as the Z axis
Quat turnUpTowards(const Quat& rotation, const Vec& up);
Quat rotationFromDirection(const Vec& dir, float roll);

#endif
