#ifndef ELEM_MUD_UNK_800FCC7C_H
#define ELEM_MUD_UNK_800FCC7C_H
// Heading/pitch angles of directions and rotations (elem/mud/unk_800FC630.cpp,
// elem/mud/unk_800FCC7C.cpp). The heading is about Z (0 along +Y), the pitch about X.
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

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
