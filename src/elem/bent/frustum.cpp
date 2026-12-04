#line 2 "c:/ad/jack/src/elem/bent/frustum.cpp"
// The file name is made up (the original's isn't known).
// Circular list splicing (elem/bent/circular.h), and box-against-planes tests (frustum culling).
#include <new>
#include "elem/bent/circular.h"

class Vec3 {
public:
    Vec3() {}
    Vec3(const Vec3& other)
    {
        mValues[0] = other.mValues[0];
        mValues[1] = other.mValues[1];
        mValues[2] = other.mValues[2];
    }
    float& operator[](int i) { return mValues[i]; }
    const float& operator[](int i) const { return mValues[i]; }

    /* 0x00 */ float mValues[3];
};

static inline float dot(const Vec3& left, const Vec3& right)
{
    return left.mValues[0] * right.mValues[0] + left.mValues[1] * right.mValues[1] + left.mValues[2] * right.mValues[2];
}

struct Plane {
    /* 0x00 */ Vec3 mNormal;
    /* 0x0C */ float mDistance;
};

struct PlaneSet {
    /* 0x000 */ Plane mPlanes[16];
    /* 0x100 */ int mCount;
};

struct Box {
    /* 0x00 */ Vec3 mMin;
    /* 0x0C */ Vec3 mMax;
};

// 0x801821CC
void moveToBack(CircularNode* list, CircularNode* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->next = list;
    node->prev = list->prev;
    list->prev->next = node;
    list->prev = node;
}

// 0x80182200
void moveToFront(CircularNode* list, CircularNode* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->prev = list;
    node->next = list->next;
    list->next->prev = node;
    list->next = node;
}

// 0x80182234
void insertRingAfter(CircularNode* list, CircularNode* ring)
{
    list->next->prev = ring->prev;
    ring->prev->next = list->next;
    ring->prev = list;
    list->next = ring;
}

// 0x80182258
void unlinkNode(CircularNode* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->next = node;
    node->prev = node;
}

// 0x8018227C
// 0 if the box is completely behind one of the planes
int isBoxVisible(const PlaneSet* planes, const Box* box)
{
    const Vec3& low = box->mMin;
    const Vec3& high = box->mMax;
    for (int i = 0; i < planes->mCount; i++) {
        const Plane& plane = planes->mPlanes[i];
        Vec3 corner;
        corner[0] = plane.mNormal[0] < 0.0f ? low[0] : high[0];
        corner[1] = plane.mNormal[1] < 0.0f ? low[1] : high[1];
        corner[2] = plane.mNormal[2] < 0.0f ? low[2] : high[2];
        Vec3 normal = plane.mNormal;
        if (dot(normal, corner) + plane.mDistance < 0.0f) {
            return 0;
        }
    }
    return 1;
}

// 0x80182360
// 0 unless the box is completely in front of all planes
int isBoxFullyInside(const PlaneSet* planes, const Box* box)
{
    for (int i = 0; i < planes->mCount; i++) {
        const Plane& plane = planes->mPlanes[i];
        Vec3 corner;
        const Vec3& max = box->mMax;
        Vec3 low = box->mMin;
        Vec3 high = max;
        if (plane.mNormal[0] > 0.0f) {
            corner[0] = low[0];
        } else {
            corner[0] = high[0];
        }
        if (plane.mNormal[1] > 0.0f) {
            corner[1] = low[1];
        } else {
            corner[1] = high[1];
        }
        if (plane.mNormal[2] > 0.0f) {
            corner[2] = low[2];
        } else {
            corner[2] = high[2];
        }
        Vec3 normal = plane.mNormal;
        if (dot(normal, corner) + plane.mDistance < 0.0f) {
            return 0;
        }
    }
    return 1;
}
