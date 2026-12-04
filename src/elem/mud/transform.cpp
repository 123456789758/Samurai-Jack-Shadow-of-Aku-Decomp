#pragma implementation "transform.h"
#line 2 "c:/ad/jack/src/elem/mud/transform.cpp"
// The file name is made up (the original's isn't known).
// A transform (matrix and scale) that nodes can follow, and the node that follows one
// (elem/mud/transform.h).
#include "elem/macros.h"
#include <new>
#include "elem/mud/transform.h"
#include "elem/mud/nodes.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

extern "C" void PSMTX44Identity(float m[4][4]);
int matricesEqual(const Mat& a, const Mat& b);  // elem/bent/vecmath.cpp

// 0x800FD270
void Transform::reset()
{
    PSMTX44Identity(mMatrix.mValues);
    mFirstFollower = 0;
    mScale = 1.0f;
}

// 0x800FD2B0
void Transform::markFollowers(unsigned long flags)
{
    for (FollowerNode* node = mFirstFollower; node; node = node->getNextFollower()) {
        node->markDirty(flags);
    }
}

// 0x800FD30C
void Transform::setMatrix(const Mat& matrix)
{
    if (matricesEqual(mMatrix, matrix) != 1) {
        mMatrix = matrix;
        markFollowers(0x40000000);
    }
}

// 0x800FD408
void Transform::setScale(float scale)
{
    if (scale != mScale) {
        mScale = scale;
        markFollowers(1);
    }
}

// 0x800FD474
Vec Transform::getScaleVector() const
{
    return Vec(1.0f, 1.0f, 1.0f);
}

// 0x800FD490
int Transform::getFollowedNode()
{
    return 0;
}

// 0x800FD498
FollowerNode::FollowerNode() : mTransform(0), mNextFollower(0)
{
}

// 0x800FD4E0
// Follows the transform of the node its data names, if any
int FollowerNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    if (mDef->mFollowedNode != -1) {
        follow(mGraph->getNode(mDef->mFollowedNode)->asTransformNode());
    }
    return 1;
}

// 0x800FD568
float FollowerNode::getWorldScale()
{
    float scale = mAttributes[0];
    if (mTransform) {
        scale *= mTransform->getScale();
    }
    return scale;
}

// 0x800FD588
const Mat& FollowerNode::getFollowedMatrix()
{
    if (mTransform) {
        return mTransform->mMatrix;
    }
    return g_identity;
}

// 0x800FD5A0
void FollowerNode::follow(Transform* transform)
{
    mTransform = transform;
    mNextFollower = transform->mFirstFollower;
    transform->mFirstFollower = this;
}

#include "elem/unk_static48.h"
