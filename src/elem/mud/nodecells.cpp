#line 2 "c:/ad/jack/src/elem/mud/nodecells.cpp"
// The file name is made up (the original's isn't known).
// A node's cells (from its effect graph, or from its type), and a follower's rotation.
#include "elem/macros.h"
#include <new>
#include "elem/mud/transform.h"
#include "elem/mud/inplacevector.h"
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// What the graph's asEffectGraph returns
struct Struct_80107BB0 {
    /* 0x00 */ char unk0[0x58];
    /* 0x58 */ CellList unk58;
};

CellList fn_80107BB0(Node* n)
{
    // NON-MATCHING: 87 of 170 instructions differ (ours has 16 fewer).
    CellList v;
    Struct_80107BB0* s = (Struct_80107BB0*)n->mGraph->asEffectGraph();
    if (s) {
        v = CellList(s->unk58);
    } else {
        char* t = (char*)n->mDef;
        const CellId* b = (const CellId*)(t + 0x24 + *(int*)(t + 0x24));
        v.assign(b, b + *(int*)(t + 0x20));
    }
    return v;
}

// 0x80107F2C
Quat getFollowedRotation(FollowerNode* node)
{
    return Quat(node->getFollowedMatrix());
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
