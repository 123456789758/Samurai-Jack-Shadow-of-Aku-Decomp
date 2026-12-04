#line 2 "c:/ad/jack/src/elem/mud/nodecells.cpp"
// The file name is made up (the original's isn't known).
// A node's cells (from its effect graph, or from its type), and a follower's rotation.
#include "elem/macros.h"
#include <new>
#include "elem/mud/transform.h"
#include "elem/mud/inplacevector.h"
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"
#include "elem/mud/effectGraph.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// A located node's data: the cells it is in (after the follower node's NodeDef)
struct LocatedNodeDef {
    /* 0x00 */ char unk0[0x20];  // the NodeDef (elem/mud/nodegraph.h)
    /* 0x20 */ int mCellCount;
    /* 0x24 */ int mCells;  // self-relative: CellId[mCellCount]
};

// 0x80107BB0
CellList getNodeCells(Node* node)
{
    // NON-MATCHING: 87 of 170 instructions differ (ours has 16 fewer).
    CellList cells;
    EffectGraph* effect = (EffectGraph*)node->mGraph->asEffectGraph();
    if (effect) {
        cells = CellList(effect->currentCells);
    } else {
        const LocatedNodeDef* def = (const LocatedNodeDef*)node->mDef;
        const CellId* defCells = (const CellId*)((const char*)&def->mCells + def->mCells);
        cells.assign(defCells, defCells + def->mCellCount);
    }
    return cells;
}

// 0x80107F2C
Quat getFollowedRotation(FollowerNode* node)
{
    return Quat(node->getFollowedMatrix());
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
