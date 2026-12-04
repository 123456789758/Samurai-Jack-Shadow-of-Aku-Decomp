#ifndef ELEM_SWEEP_H
#define ELEM_SWEEP_H
// The file name is made up (the original's isn't known).
// The sim's sweep query (elem/thing.cpp); its hit is in elem/collisionhit.h. The names are
// made up.
#include "elem/thing.h"
#include "elem/bent/boxtree.h"
#include "elem/collisionhit.h"

// The sweep of a capsule (unmatched, so it keeps its address name)
int fn_80149624(BoxTree* tree, Thing* self, const Vec& from, const Vec& to, float time,
                float radius, float height, unsigned long mask, SweepHit* hit);

#endif
