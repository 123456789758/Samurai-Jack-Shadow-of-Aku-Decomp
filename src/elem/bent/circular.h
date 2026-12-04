#ifndef ELEM_BENT_CIRCULAR_H
#define ELEM_BENT_CIRCULAR_H
// Circular doubly linked list node (elem/bent/circular.cpp) and the splicing helpers of
// elem/bent/unk_801821CC.cpp. A list head is a node too; an empty list points at itself.

class CircularNode {
public:
    CircularNode()
    {
        next = this;
        prev = this;
    }
    ~CircularNode()
    {
        prev->next = next;
        next->prev = prev;
    }
    bool empty() const { return next == this; }  // real (assert)
    void check();  // asserts the links are consistent

    /* 0x00 */ CircularNode* next;  // real (assert)
    /* 0x04 */ CircularNode* prev;  // real (assert)
};

// An iterator over a circular list (a user copy constructor: it lives in memory)
struct CircularIterator {
    CircularIterator(CircularNode* node) : mNode(node) {}
    CircularIterator(const CircularIterator& other) : mNode(other.mNode) {}
    int operator!=(const CircularIterator& other) const { return mNode != other.mNode; }
    bool operator==(const CircularIterator& other) const { return mNode == other.mNode; }
    void operator++() { mNode = mNode->next; }
    void operator--() { mNode = mNode->prev; }

    /* 0x00 */ CircularNode* mNode;
};

void moveToBack(CircularNode* list, CircularNode* node);  // unlinks node, links it before list
void moveToFront(CircularNode* list, CircularNode* node);  // unlinks node, links it after list
void insertRingAfter(CircularNode* list, CircularNode* ring);  // a headless ring of nodes
void unlinkNode(CircularNode* node);

// List node of a T (CRTP): gives the T it is a base of
template <class T>
class CircularLink : public CircularNode {
public:
    T* owner() { return static_cast<T*>(this); }
};

// A fixed set of T (which derives from CircularNode), kept on a free list
template <class T>
class CircularPool : public CircularNode {
public:
    CircularPool(unsigned long count)
    {
        mItems = new ("c:/ad/jack/src/elem/bent/circular.h", 296) T[count];
        mCount = count;
        for (unsigned long i = 0; i < mCount; i++) {
            release(mItems + i);
        }
    }
    ~CircularPool() { delete[] mItems; }
    void release(T* item) { moveToBack(this, item); }
    T* acquire()  // 0 if none is free
    {
        CircularNode* node = next;
        if (node->empty()) {
            return 0;
        }
        unlinkNode(node);
        return static_cast<T*>(node);
    }

    /* 0x08 */ T* mItems;
    /* 0x0C */ unsigned long mCount;
};

#endif
