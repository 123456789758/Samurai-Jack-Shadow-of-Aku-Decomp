#ifndef ELEM_BENT_CIRCULAR_H
#define ELEM_BENT_CIRCULAR_H
// Circular doubly linked list node (elem/bent/circular.cpp) and the splicing helpers of
// elem/bent/unk_801821CC.cpp. The class and function names are placeholders (see CLAUDE.md); next,
// prev and empty() come from assert strings.

class Class_80182020 {
public:
    Class_80182020()
    {
        next = this;
        prev = this;
    }
    ~Class_80182020()
    {
        prev->next = next;
        next->prev = prev;
    }
    bool empty() const { return next == this; }
    void fn_80182020();

    Class_80182020* next;
    Class_80182020* prev;
};

// An iterator over a circular list (a user copy constructor: it lives in memory)
struct Class_80182020_It {
    Class_80182020_It(Class_80182020* n) : unk0(n) {}
    Class_80182020_It(const Class_80182020_It& o) : unk0(o.unk0) {}
    int operator!=(const Class_80182020_It& o) const { return unk0 != o.unk0; }
    bool operator==(const Class_80182020_It& o) const { return unk0 == o.unk0; }
    void operator++() { unk0 = unk0->next; }
    void operator--() { unk0 = unk0->prev; }

    Class_80182020* unk0;
};

void fn_801821CC(Class_80182020* list, Class_80182020* node);
void fn_80182200(Class_80182020* list, Class_80182020* node);
void fn_80182234(Class_80182020* list, Class_80182020* node);
void fn_80182258(Class_80182020* node);

// List node of a T (CRTP): gives the T it is a base of
template <class T>
class Class_80182020_Node : public Class_80182020 {
public:
    T* fn_80182020_inline2() { return static_cast<T*>(this); }
};

// A fixed set of T (which derives from Class_80182020) on a free list
template <class T>
class Class_80182020_Free : public Class_80182020 {
public:
    Class_80182020_Free(unsigned long n)
    {
#line 296 "c:/ad/jack/src/elem/bent/circular.h"
        unk8 = new (__FILE__, __LINE__) T[n];
        unkC = n;
        for (unsigned long i = 0; i < unkC; i++) {
            fn_80182020_inline3(unk8 + i);
        }
    }
    ~Class_80182020_Free() { delete[] unk8; }
    void fn_80182020_inline3(T* t) { fn_801821CC(this, t); }  // puts t on the free list
    T* fn_80182020_inline()  // takes one off the free list, or 0
    {
        Class_80182020* node = next;
        if (node->empty()) {
            return 0;
        }
        fn_80182258(node);
        return static_cast<T*>(node);
    }

    T* unk8;
    unsigned long unkC;
};

#endif
