#line 2 "c:/ad/jack/src/elem/bent/boxtree.cpp"
// The file name is made up (the original's isn't known).
// The bounding box tree (elem/bent/boxtree.h): Morton codes, insertion, moving leaves and the
// queries.
#include <new>
#include <math.h>

#include "elem/bent/boxtree.h"
#include "elem/bent/boxtree_inl.h"

// The 8 bits of the index, spread out to every third bit
static const unsigned long s_spreadBits[256] = {
    0x00000000, 0x00000001, 0x00000008, 0x00000009, 0x00000040, 0x00000041, 0x00000048, 0x00000049,
    0x00000200, 0x00000201, 0x00000208, 0x00000209, 0x00000240, 0x00000241, 0x00000248, 0x00000249,
    0x00001000, 0x00001001, 0x00001008, 0x00001009, 0x00001040, 0x00001041, 0x00001048, 0x00001049,
    0x00001200, 0x00001201, 0x00001208, 0x00001209, 0x00001240, 0x00001241, 0x00001248, 0x00001249,
    0x00008000, 0x00008001, 0x00008008, 0x00008009, 0x00008040, 0x00008041, 0x00008048, 0x00008049,
    0x00008200, 0x00008201, 0x00008208, 0x00008209, 0x00008240, 0x00008241, 0x00008248, 0x00008249,
    0x00009000, 0x00009001, 0x00009008, 0x00009009, 0x00009040, 0x00009041, 0x00009048, 0x00009049,
    0x00009200, 0x00009201, 0x00009208, 0x00009209, 0x00009240, 0x00009241, 0x00009248, 0x00009249,
    0x00040000, 0x00040001, 0x00040008, 0x00040009, 0x00040040, 0x00040041, 0x00040048, 0x00040049,
    0x00040200, 0x00040201, 0x00040208, 0x00040209, 0x00040240, 0x00040241, 0x00040248, 0x00040249,
    0x00041000, 0x00041001, 0x00041008, 0x00041009, 0x00041040, 0x00041041, 0x00041048, 0x00041049,
    0x00041200, 0x00041201, 0x00041208, 0x00041209, 0x00041240, 0x00041241, 0x00041248, 0x00041249,
    0x00048000, 0x00048001, 0x00048008, 0x00048009, 0x00048040, 0x00048041, 0x00048048, 0x00048049,
    0x00048200, 0x00048201, 0x00048208, 0x00048209, 0x00048240, 0x00048241, 0x00048248, 0x00048249,
    0x00049000, 0x00049001, 0x00049008, 0x00049009, 0x00049040, 0x00049041, 0x00049048, 0x00049049,
    0x00049200, 0x00049201, 0x00049208, 0x00049209, 0x00049240, 0x00049241, 0x00049248, 0x00049249,
    0x00200000, 0x00200001, 0x00200008, 0x00200009, 0x00200040, 0x00200041, 0x00200048, 0x00200049,
    0x00200200, 0x00200201, 0x00200208, 0x00200209, 0x00200240, 0x00200241, 0x00200248, 0x00200249,
    0x00201000, 0x00201001, 0x00201008, 0x00201009, 0x00201040, 0x00201041, 0x00201048, 0x00201049,
    0x00201200, 0x00201201, 0x00201208, 0x00201209, 0x00201240, 0x00201241, 0x00201248, 0x00201249,
    0x00208000, 0x00208001, 0x00208008, 0x00208009, 0x00208040, 0x00208041, 0x00208048, 0x00208049,
    0x00208200, 0x00208201, 0x00208208, 0x00208209, 0x00208240, 0x00208241, 0x00208248, 0x00208249,
    0x00209000, 0x00209001, 0x00209008, 0x00209009, 0x00209040, 0x00209041, 0x00209048, 0x00209049,
    0x00209200, 0x00209201, 0x00209208, 0x00209209, 0x00209240, 0x00209241, 0x00209248, 0x00209249,
    0x00240000, 0x00240001, 0x00240008, 0x00240009, 0x00240040, 0x00240041, 0x00240048, 0x00240049,
    0x00240200, 0x00240201, 0x00240208, 0x00240209, 0x00240240, 0x00240241, 0x00240248, 0x00240249,
    0x00241000, 0x00241001, 0x00241008, 0x00241009, 0x00241040, 0x00241041, 0x00241048, 0x00241049,
    0x00241200, 0x00241201, 0x00241208, 0x00241209, 0x00241240, 0x00241241, 0x00241248, 0x00241249,
    0x00248000, 0x00248001, 0x00248008, 0x00248009, 0x00248040, 0x00248041, 0x00248048, 0x00248049,
    0x00248200, 0x00248201, 0x00248208, 0x00248209, 0x00248240, 0x00248241, 0x00248248, 0x00248249,
    0x00249000, 0x00249001, 0x00249008, 0x00249009, 0x00249040, 0x00249041, 0x00249048, 0x00249049,
    0x00249200, 0x00249201, 0x00249208, 0x00249209, 0x00249240, 0x00249241, 0x00249248, 0x00249249,
};

// 0x8017CF2C
// The grid point a key stands for (21 bits per axis)
Vec keyToPoint(long long key)
{
    long long maskX = 0x4924924924924924LL;
    long long maskY = 0x2492492492492492LL;
    long long maskZ = 0x1249249249249249LL;
    long long keyX = key & maskX;
    long long keyY = key & maskY;
    long long keyZ = key & maskZ;
    unsigned long bit = 0x80000000;
    unsigned long long mask = 0x7000000000000000LL;
    int gridX = 0;
    int gridY = 0;
    int gridZ = 0;
    for (; mask != 0; mask >>= 3) {
        if (keyX & mask) {
            gridX += bit;
        }
        if (keyY & mask) {
            gridY += bit;
        }
        if (keyZ & mask) {
            gridZ += bit;
        }
        bit >>= 1;
    }
    return Vec(gridX * (1.0f / 262144.0f), gridY * (1.0f / 262144.0f), gridZ * (1.0f / 262144.0f));
}

// 128 cells per unit
static inline int toGrid(const float& value)
{
    return (int)floor(value * 128.0f);
}

// 0x8017D084
// The Morton code of a random point in the bounds, as a leaf's
void BoxTreeNode::computeKey()
{
    const Vec& point = mBounds.randomPoint();
    int gridX = toGrid(point.mX);
    int gridY = toGrid(point.mY);
    int gridZ = toGrid(point.mZ);
    // the bits of each axis, spread out to every third bit
    unsigned long long bitsX = (unsigned long long)s_spreadBits[gridX & 0xFF] << 2 |
                            (unsigned long long)s_spreadBits[(gridX >> 8) & 0xFF] << 26 |
                            (unsigned long long)s_spreadBits[(gridX >> 16) & 0xFF] << 50;
    unsigned long long bitsY = (unsigned long long)s_spreadBits[gridY & 0xFF] << 1 |
                            (unsigned long long)s_spreadBits[(gridY >> 8) & 0xFF] << 25 |
                            (unsigned long long)s_spreadBits[(gridY >> 16) & 0xFF] << 49;
    unsigned long long bitsZ = (unsigned long long)s_spreadBits[gridZ & 0xFF] |
                            (unsigned long long)s_spreadBits[(gridZ >> 8) & 0xFF] << 24 |
                            (unsigned long long)s_spreadBits[(gridZ >> 16) & 0xFF] << 48;
    mKey = bitsX | bitsY | bitsZ | 0x8000000000000000LL;
}

// The distance between two keys: the higher the first differing bit, the farther
static inline unsigned long long keyDistance(const BoxTreeNode* first, const BoxTreeNode* second)
{
    return (first->mKey ^ second->mKey) & 0x7FFFFFFFFFFFFFFFLL;
}

// 0x8017D268
// Puts a leaf in (its key's place, if its bounds aren't empty)
void BoxTree::insertLeaf(BoxTreeLeaf* leaf)
{
    leaf->mTree = this;
    if (leaf->mBounds.isEmpty()) {
        leaf->mParent = 0;
        return;
    }
    leaf->computeKey();
    BoxTreeNode* node = mRoot;
    for (;;) {
        if (node->isLeaf()) {
            joinAbove(node, leaf, &leaf->mBranch);
            return;
        }
        BoxTreeBranch* branch = (BoxTreeBranch*)node;
        const unsigned long long dist0 = keyDistance(leaf, branch->mChildren[0]);
        const unsigned long long dist1 = keyDistance(leaf, branch->mChildren[1]);
        if ((dist0 & dist1) > (dist0 ^ dist1)) {
            // no closer to either child: it joins here
            joinAbove(node, leaf, &leaf->mBranch);
            return;
        }
        node = dist0 > dist1 ? branch->mChildren[1] : branch->mChildren[0];
    }
}

// 0x8017D3F8
BoxTree::BoxTree()
{
    // NON-MATCHING: the code matches, but it is small enough to be inlinable (62 RTL insns, the limit
    // is 72), so it is deferred to the end of the file; the original's is not
    mSentinel.mParent = 0;
    mRoot = &mSentinel;
    mSentinel.mBounds.makeEmpty();
    mSentinel.mKey = 0x8765432112345678LL;
}

// 0x8017D49C
// Collects the leaves under node that overlap the box
void BoxTree::collectInBox(const AABox& box, BoxTreeLeafVector& out, BoxTreeNode* node)
{
    while (!node->isLeaf()) {
        BoxTreeBranch* branch = (BoxTreeBranch*)node;
        BoxTreeNode* second = branch->mChildren[1];
        BoxTreeNode* first = branch->mChildren[0];
        if (box.overlaps(second->getBounds())) {
            if (box.overlaps(first->getBounds())) {
                collectInBox(box, out, first);
            }
            node = second;
        } else {
            if (!box.overlaps(first->getBounds())) {
                return;
            }
            node = first;
        }
    }
    if (node != &mSentinel) {
        out.push_back(static_cast<BoxTreeLeaf*>(node));
    }
}

// 0x8017D608
void BoxTree::collectInOrientedBox(const OrientedBox& box, BoxTreeLeafVector& out, BoxTreeNode* node)
{
    while (!node->isLeaf()) {
        BoxTreeBranch* branch = (BoxTreeBranch*)node;
        BoxTreeNode* second = branch->mChildren[1];
        BoxTreeNode* first = branch->mChildren[0];
        if (box.overlapsAABox(second->getBounds())) {
            if (box.overlapsAABox(first->getBounds())) {
                collectInOrientedBox(box, out, first);
            }
            node = second;
        } else {
            if (!box.overlapsAABox(first->getBounds())) {
                return;
            }
            node = first;
        }
    }
    if (node != &mSentinel) {
        out.push_back(static_cast<BoxTreeLeaf*>(node));
    }
}

// 0x8017D774
void BoxTree::collectVisible(const PlaneSet* planes, BoxTreeLeafVector& out, BoxTreeNode* node)
{
    while (!node->isLeaf()) {
        BoxTreeBranch* branch = (BoxTreeBranch*)node;
        BoxTreeNode* second = branch->mChildren[1];
        BoxTreeNode* first = branch->mChildren[0];
        if (isBoxVisible(planes, (const Box*)&second->getBounds())) {
            if (isBoxVisible(planes, (const Box*)&first->getBounds())) {
                collectVisible(planes, out, first);
            }
            node = second;
        } else {
            if (!isBoxVisible(planes, (const Box*)&first->getBounds())) {
                return;
            }
            node = first;
        }
    }
    if (node != &mSentinel) {
        out.push_back(static_cast<BoxTreeLeaf*>(node));
    }
}

// 0x8017D8E0
// Finds the leaves that overlap a box
unsigned long BoxTree::findInBox(const AABox& box, BoxTreeLeafVector& out)
{
    out.clear();
    if (box.overlaps(getRoot()->getBounds())) {
        collectInBox(box, out, getRoot());
    }
    return out.size();
}

// 0x8017D9C0
unsigned long BoxTree::findInOrientedBox(const OrientedBox& box, BoxTreeLeafVector& out)
{
    out.clear();
    if (box.overlapsAABox(getRoot()->getBounds())) {
        collectInOrientedBox(box, out, getRoot());
    }
    return out.size();
}

// 0x8017DAA0
unsigned long BoxTree::findVisible(const PlaneSet* planes, BoxTreeLeafVector& out)
{
    out.clear();
    if (isBoxVisible(planes, (const Box*)&getRoot()->getBounds())) {
        collectVisible(planes, out, getRoot());
    }
    return out.size();
}

// 0x8017DB80
// The overlapping leaf pairs between two subtrees
void BoxTree::collectPairs(BoxTreeLeafVector& out, BoxTreeNode* first, BoxTreeNode* second)
{
    if (!first->mBounds.overlaps(second->mBounds)) {
        return;
    }
    if (first->isLeaf()) {
        if (second->isLeaf()) {
            out.push_back(static_cast<BoxTreeLeaf*>(first));
            out.push_back(static_cast<BoxTreeLeaf*>(second));
        } else {
            collectPairs(out, first, ((BoxTreeBranch*)second)->mChildren[0]);
            collectPairs(out, first, ((BoxTreeBranch*)second)->mChildren[1]);
        }
    } else if (second->isLeaf()) {
        collectPairs(out, ((BoxTreeBranch*)first)->mChildren[0], second);
        collectPairs(out, ((BoxTreeBranch*)first)->mChildren[1], second);
    } else {
        collectPairs(out, ((BoxTreeBranch*)first)->mChildren[0], ((BoxTreeBranch*)second)->mChildren[0]);
        collectPairs(out, ((BoxTreeBranch*)first)->mChildren[0], ((BoxTreeBranch*)second)->mChildren[1]);
        collectPairs(out, ((BoxTreeBranch*)first)->mChildren[1], ((BoxTreeBranch*)second)->mChildren[0]);
        collectPairs(out, ((BoxTreeBranch*)first)->mChildren[1], ((BoxTreeBranch*)second)->mChildren[1]);
    }
}

// 0x8017DE00
// All overlapping leaf pairs
unsigned long BoxTree::findPairs(BoxTreeLeafVector& out)
{
    out.clear();
    BoxTreeNode* root = mRoot;
    if (!root->isLeaf()) {
        BoxTreeBranch* branch = (BoxTreeBranch*)root;
        collectPairsWithin(out, branch->mChildren[0]);
        collectPairsWithin(out, branch->mChildren[1]);
        collectPairs(out, branch->mChildren[0], branch->mChildren[1]);
    }
    return out.size();
}

// 0x8017DEF8
// Moves a leaf
void BoxTreeLeaf::setBounds(const AABox& box)
{
    if (mBounds == box) {
        return;
    }
    if (mTree == 0) {
        mBounds = box;
        return;
    }
    if (!box.isEmpty() && !mBounds.isEmpty()) {
        // still around its key: it can stay where it is
        Vec point = keyToPoint(mKey);
        if (box.contains(point)) {
            mBounds = box;
            mTree->refitFrom(mParent);
            return;
        }
    }
    BoxTree* tree = mTree;
    tree->removeLeaf(this);
    mBounds = box;
    tree->insertLeaf(this);
}
