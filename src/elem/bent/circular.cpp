#line 2 "c:/ad/jack/src/elem/bent/circular.cpp"
// Circular doubly linked list node. Only the consistency check is out of line; the rest of the
// class is inlined into its users. The class and method names are placeholders (see CLAUDE.md);
// the field names come from the assert strings.
#include <new>
#include "elem/bent/debug.h"

class Class_80182020 {
public:
    void fn_80182020();

    Class_80182020* next;
    Class_80182020* prev;
};

void Class_80182020::fn_80182020()
{
#line 73
    ELEM_ASSERT(this);
    ELEM_ASSERT(next->prev == this);
    ELEM_ASSERT(prev->next == this);
    for (Class_80182020* node = next; node != this; node = node->next) {
        ELEM_ASSERT(node->next->prev == node);
        ELEM_ASSERT(node->prev->next == node);
    }
}
