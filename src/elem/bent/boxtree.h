#ifndef ELEM_BENT_BOXTREE_H
#define ELEM_BENT_BOXTREE_H
// The file name is made up (the original's isn't known).
// A bounding box tree: the leaves are ordered by the Morton code of a point in their bounds, and
// every leaf brings the branch that joins it to the tree. Queries collect leaves into a scratch
// vector. The inline functions are emitted by elem/bent/box.cpp (#pragma
// implementation); elem/bent/boxtree.cpp has the rest. The leaf removal and the refit are in
// boxtree_inl.h (other files call them).
#pragma interface
#include "elem/bent/box.h"
#include "elem/bent/scratch.h"

// Box-against-planes test (elem/bent/frustum.cpp)
struct PlaneSet;
struct Box;
int isBoxVisible(const PlaneSet* planes, const Box* box);

// A scratch block used as a vector
template <class T>
class ScratchVector : public ScratchBlock {
public:
    ScratchVector(unsigned long size) : ScratchBlock(size), mSize(0) {}
    ~ScratchVector()
    {
        T* start = begin();
        for (T* elem = start + mSize; elem != start;) {
            --elem;
            elem->~T();
        }
    }
    unsigned long size() const { return mSize; }
    T* begin() const { return (T*)mStart; }
    T* at(unsigned long index) const { return (T*)(index * sizeof(T) + (unsigned long)mStart); }
    T& operator[](unsigned long index) const { return begin()[index]; }
    void resize(unsigned long count)
    {
        if (count < mSize) {
            T* first = at(count);
            for (T* elem = begin() + mSize; elem != first;) {
                --elem;
                elem->~T();
            }
            resizeBytes(count * sizeof(T));
            mSize = count;
        } else {
            unsigned long capacity = resizeBytes(count * sizeof(T)) / sizeof(T);
            unsigned long newSize = count;
            if (newSize > capacity) {
                newSize = capacity;
            }
            T* last = at(newSize);
            for (T* elem = begin() + mSize; elem != last; elem++) {
                new (elem) T;
            }
            mSize = newSize;
        }
    }
    void resize(unsigned long count, const T& value)
    {
        if (count < mSize) {
            T* first = at(count);
            for (T* elem = begin() + mSize; elem != first;) {
                --elem;
                elem->~T();
            }
            resizeBytes(count * sizeof(T));
            mSize = count;
        } else {
            unsigned long capacity = resizeBytes(count * sizeof(T)) / sizeof(T);
            unsigned long newSize = count;
            if (newSize > capacity) {
                newSize = capacity;
            }
            //! @bug: at(count), not at(newSize): constructs past the end when the heap is full
            T* last = at(count);
            for (T* elem = begin() + mSize; elem != last; elem++) {
                new (elem) T(value);
            }
            mSize = newSize;
        }
    }
    void clear() { resize(0); }
    void push_back(const T& value) { resize(mSize + 1, value); }

    /* 0x0C */ unsigned long mSize;
};

class BoxTreeBranch;
class BoxTree;

class BoxTreeNode {
public:
    BoxTreeNode() : mParent(0), mTree(0) {}
    bool isLeaf() const { return mKey < 0; }
    const AABox& getBounds() const { return mBounds; }
    void computeKey();

    /* 0x00 */ AABox mBounds;
    /* 0x18 */ long long mKey;  // a Morton code; the sign bit is set in leaves
    /* 0x20 */ BoxTreeBranch* mParent;
    /* 0x24 */ BoxTree* mTree;  // set in leaves while they are in a tree
};

class BoxTreeBranch : public BoxTreeNode {
public:
    void refit()  // to its children
    {
        mBounds.fn_8017EB0C(mChildren[0]->mBounds, mChildren[1]->mBounds);
        mKey = mChildren[0]->mKey & 0x7FFFFFFFFFFFFFFFLL;
    }

    /* 0x28 */ BoxTreeNode* mChildren[2];
};

class BoxTreeLeaf : public BoxTreeNode {
public:
    void setBounds(const AABox& box);

    /* 0x28 */ BoxTreeBranch mBranch;  // the one that joins it to the tree
};

typedef ScratchVector<BoxTreeLeaf*> BoxTreeLeafVector;

// Walks the leaves in key order
class BoxTreeIterator {
public:
    void next();
    void previous();

    /* 0x00 */ BoxTreeNode* mNode;
};

class BoxTree {
public:
    BoxTree();
    BoxTreeNode* getRoot() const { return mRoot; }
    void replaceChild(BoxTreeBranch* parent, BoxTreeNode* from, BoxTreeNode* to);
    void joinAbove(BoxTreeNode* node, BoxTreeNode* leaf, BoxTreeBranch* branch);
    void moveBranch(BoxTreeBranch* from, BoxTreeBranch* to);
    void removeLeaf(BoxTreeLeaf* leaf);
    void refitFrom(BoxTreeBranch* branch);
    void insertLeaf(BoxTreeLeaf* leaf);
    void collectInBox(const AABox& box, BoxTreeLeafVector& out, BoxTreeNode* node);
    void collectInOrientedBox(const OrientedBox& box, BoxTreeLeafVector& out, BoxTreeNode* node);
    void collectVisible(const PlaneSet* planes, BoxTreeLeafVector& out, BoxTreeNode* node);
    unsigned long findInBox(const AABox& box, BoxTreeLeafVector& out);
    unsigned long findInOrientedBox(const OrientedBox& box, BoxTreeLeafVector& out);
    unsigned long findVisible(const PlaneSet* planes, BoxTreeLeafVector& out);
    void collectPairs(BoxTreeLeafVector& out, BoxTreeNode* first, BoxTreeNode* second);
    unsigned long findPairs(BoxTreeLeafVector& out);
    void collectPairsWithin(BoxTreeLeafVector& out, BoxTreeNode* node);
    int getDepth(const BoxTreeNode* node) const;
    void walkToRoot(const BoxTreeNode* node) const;
    BoxTreeIterator end();
    BoxTreeIterator begin();

    /* 0x00 */ BoxTreeNode* mRoot;
    /* 0x08 */ BoxTreeLeaf mSentinel;  // an empty leaf that is always in the tree
};

// Finds the leaves in a box, as a vector of the leaf class T
template <class T>
inline unsigned long findLeavesInBox(BoxTree& tree, const AABox& box, ScratchVector<T*>& out)
{
    out.clear();
    BoxTreeLeafVector& leaves = (BoxTreeLeafVector&)out;
    for (unsigned long i = 0; i < out.size(); i++) {
        leaves.begin()[i] = *(out.begin() + i);
    }
    tree.findInBox(box, leaves);
    for (unsigned long i = 0; i < leaves.size(); i++) {
        out.begin()[i] = static_cast<T*>(leaves.begin()[i]);
    }
    return out.size();
}

// The same in an oriented box
template <class T>
inline unsigned long findLeavesInOrientedBox(BoxTree& tree, const OrientedBox& box, ScratchVector<T*>& out)
{
    out.clear();
    BoxTreeLeafVector& leaves = (BoxTreeLeafVector&)out;
    for (unsigned long i = 0; i < out.size(); i++) {
        leaves.begin()[i] = *(out.begin() + i);
    }
    tree.findInOrientedBox(box, leaves);
    for (unsigned long i = 0; i < leaves.size(); i++) {
        out.begin()[i] = static_cast<T*>(leaves.begin()[i]);
    }
    return out.size();
}

// 0x8017E22C
// Puts to in from's place among parent's children (or at the root)
inline void BoxTree::replaceChild(BoxTreeBranch* parent, BoxTreeNode* from, BoxTreeNode* to)
{
    if (parent != 0) {
        if (parent->mChildren[0] == from) {
            parent->mChildren[0] = to;
        } else {
            parent->mChildren[1] = to;
        }
    } else {
        mRoot = to;
    }
}

// 0x8017E258
// Puts branch between node and its parent, with leaf as its second child
inline void BoxTree::joinAbove(BoxTreeNode* node, BoxTreeNode* leaf, BoxTreeBranch* branch)
{
    BoxTreeBranch* parent = node->mParent;
    node->mParent = branch;
    leaf->mParent = branch;
    branch->mParent = parent;
    branch->mChildren[0] = node;
    branch->mChildren[1] = leaf;
    replaceChild(parent, node, branch);
    refitFrom(branch);
}

// 0x8017E2C0
// Moves a branch into another one's storage
inline void BoxTree::moveBranch(BoxTreeBranch* from, BoxTreeBranch* to)
{
    if (to == from) {
        return;
    }
    *to = *from;
    from->mChildren[0]->mParent = to;
    from->mChildren[1]->mParent = to;
    replaceChild(from->mParent, from, to);
}

Vec keyToPoint(long long key);

#endif
