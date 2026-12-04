#line 2 "c:/ad/jack/src/elem/bent/circular.cpp"
// Circular doubly linked list node (elem/bent/circular.h). Only the consistency check is out of
// line; the rest of the class is inlined into its users.
#include <new>
#include "elem/bent/debug.h"
#include "elem/bent/circular.h"

// 0x80182020
void CircularNode::check()
{
    ELEM_ASSERT(73, this);
    ELEM_ASSERT(74, next->prev == this);
    ELEM_ASSERT(75, prev->next == this);
    for (CircularNode* node = next; node != this; node = node->next) {
        ELEM_ASSERT(77, node->next->prev == node);
        ELEM_ASSERT(78, node->prev->next == node);
    }
}
