#ifndef ELEM_BENT_UNK_8017CF2C_INL_H
#define ELEM_BENT_UNK_8017CF2C_INL_H
#pragma interface
// The bounding box tree's leaf removal and refit, inline for the tree's own files only: other files see just
// its declaration in unk_8017CF2C.h and call the copy elem/bent/unk_8017E22C.cpp emits, while
// elem/bent/unk_8017CF2C.cpp inlines it. Where the original keeps it is unknown. All names are
// placeholders (see CLAUDE.md).
#include "elem/bent/unk_8017CF2C.h"

// Takes a leaf out: its sibling replaces their parent, which then takes the place of the leaf's
// own node
inline void Class_8017D3F8::fn_8017E354(Class_8017DEF8* leaf)
{
    Class_8017D084_Node* node = leaf->unk20;
    if (node == 0) {
        leaf->unk24 = 0;
        return;
    }
    Class_8017D084_Node* p = node->unk20;
    Class_8017D084* s = node->unk28[leaf == node->unk28[0]];
    s->unk20 = p;
    fn_8017E22C(p, node, s);
    fn_8017E484(p);
    fn_8017E2C0(&leaf->unk28, node);
    leaf->unk24 = 0;
}

// Refits node and its ancestors
inline void Class_8017D3F8::fn_8017E484(Class_8017D084_Node* node)
{
    for (; node != 0; node = node->unk20) {
        node->fn_8017D084_inline2();
    }
}

#endif
