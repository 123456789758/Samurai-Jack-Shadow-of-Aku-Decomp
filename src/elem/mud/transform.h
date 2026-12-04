#ifndef ELEM_MUD_TRANSFORM_H
#define ELEM_MUD_TRANSFORM_H
// The file name is made up (the original's isn't known).
// A transform (matrix and scale) that nodes can follow, and the node that follows one
// (elem/mud/transform.cpp, which implements this header)
#pragma interface
#include "elem/bent/vecmath.h"
#include "elem/mud/nodegraph.h"

class FollowerNode;

class Transform {
public:
    // 0x800FD1E0
    Transform() { reset(); }
    // 0x800FD21C
    void fn_800FD21C() {}
    // 0x800FD220
    float getScale() const { return mScale; }
    // 0x800FD228
    FollowerNode* getFirstFollower() { return mFirstFollower; }
    // 0x800FD230
    const FollowerNode* getFirstFollower() const { return mFirstFollower; }

    void reset();
    void markFollowers(unsigned long flags);  // dirty
    void setMatrix(const Mat& matrix);
    void setScale(float scale);
    virtual Vec getScaleVector() const;
    virtual int getFollowedNode();

    /* 0x00 */ Mat mMatrix;
    /* 0x40 */ FollowerNode* mFirstFollower;
    /* 0x44 */ float mScale;
    /* 0x48 vtable */
};

class FollowerNode : public Node {
public:
    // 0x800FD238: the implicit destructor
    FollowerNode();
    // 0x800FD258
    virtual int asFollower() {}
    // 0x800FD25C
    virtual int findFollower() {}
    // 0x800FD260
    Transform* getTransform() { return mTransform; }
    // 0x800FD268
    FollowerNode* getNextFollower() { return mNextFollower; }

    virtual int init(NodeInitContext* ctx);
    float getWorldScale();  // its own scale (attribute 0) times the transform's
    const Mat& getFollowedMatrix();
    void follow(Transform* transform);

    /* 0x1C */ Transform* mTransform;  // the one it follows
    /* 0x20 */ FollowerNode* mNextFollower;  // of the same transform
};

#endif
