#pragma implementation "powerupbehavior.h"
#line 2 "c:/ad/jack/src/jackmain/powerupbehavior.cpp"
// The file name is made up (the original's isn't known).
// The file that implements jackmain/powerupbehavior.h: its inline members and vtable, plus the
// headers' template copies, resource types and unreferenced data. The names are made up, and the
// unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/powerupbehavior.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEC8C = 0;
int lbl_803BEC90 = 0;
int lbl_803BEC94 = 0;

#include "elem/unk_static48.h"
