#ifndef ELEM_MUD_UNK_800FCC7C_H
#define ELEM_MUD_UNK_800FCC7C_H
// Heading/pitch angles of directions and rotations (elem/mud/unk_800FC630.cpp,
// elem/mud/unk_800FCC7C.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

float fn_800FCC50(const Vec& v);  // heading
float fn_800FCC7C(const Quat& q);
float fn_800FCCB4(const Vec& v);  // pitch
float fn_800FCD0C(const Quat& q);
Vec fn_800FCD74(float heading, float pitch);

Quat fn_800FC630(float heading, float pitch, float roll);
Quat fn_800FC738(const Vec& dir, const Vec& up);
Quat fn_800FC9C4(const Quat& q, const Vec& up);
Quat fn_800FCBB8(const Vec& dir, float roll);

#endif
