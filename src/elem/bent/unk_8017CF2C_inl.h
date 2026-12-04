#ifndef ELEM_BENT_UNK_8017CF2C_INL_H
#define ELEM_BENT_UNK_8017CF2C_INL_H
#pragma interface
// The bounding box tree's leaf removal and refit, inline for the tree's own files only: other files
// see just their declarations in unk_8017CF2C.h and call the copies elem/bent/unk_8017E22C.cpp
// emits, while elem/bent/unk_8017CF2C.cpp inlines them. Where the original keeps them is unknown.
#include "elem/bent/unk_8017CF2C.h"

// 0x8017E354
// Takes a leaf out: its sibling replaces their parent, and the branch the leaf brought (which may
// be in use elsewhere in the tree) moves into the parent's storage
inline void BoxTree::removeLeaf(BoxTreeLeaf* leaf)
{
    BoxTreeBranch* branch = leaf->mParent;
    if (branch == 0) {
        leaf->mTree = 0;
        return;
    }
    BoxTreeBranch* parent = branch->mParent;
    BoxTreeNode* sibling = branch->mChildren[leaf == branch->mChildren[0]];
    sibling->mParent = parent;
    replaceChild(parent, branch, sibling);
    refitFrom(parent);
    moveBranch(&leaf->mBranch, branch);
    leaf->mTree = 0;
}

// 0x8017E484
// Refits a branch and its ancestors
inline void BoxTree::refitFrom(BoxTreeBranch* branch)
{
    for (; branch != 0; branch = branch->mParent) {
        branch->refit();
    }
}

#endif
