#ifndef ELEM_MUD_UNK_80107BB0_H
#define ELEM_MUD_UNK_80107BB0_H
// A vector with room for N elements in place (the cells an object is in, its shadows, lights...). All
// names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/mud/unk_800FB90C.h"

template <class T, int N>
class Class_80107BB0_Vec {
public:
    T* begin() { return unk0; }
    T& operator[](int i) { return begin()[i]; }  // the index stays a parameter (subi before the scale)
    // through begin(): the end pointer's store then addresses the frame directly, which lets a
    // push right after it fold its null test and reload
    Class_80107BB0_Vec() : unk8(begin()) {}
    // The cells of one id: empty for the no-cell id (the cell overrides' `fn_v02`)
    explicit Class_80107BB0_Vec(T x) : unk8(begin())
    {
        if (x.fn_800FB868_inline()) {
            fn_80107BB0_inline2(x);
        }
    }
    Class_80107BB0_Vec(const Class_80107BB0_Vec& o)
    {
        T* p = unk0;
        const T* q = o.unk0;
        const T* e = o.unk8;
        while (q != e) {
            new (p++) T(*q++);
        }
        unk8 = p;
    }
    ~Class_80107BB0_Vec() { fn_80107BB0_inline3(unk0, unk8); }
    Class_80107BB0_Vec& operator=(const Class_80107BB0_Vec& o)
    {
        const T* e = o.unk8;
        const T* q = o.unk0;
        T* p = unk0;
        while (q != e) {
            new (p++) T(*q++);
        }
        unk8 = p;
        return *this;
    }
    void fn_80107BB0_inline7(const T* q, const T* e)  // copies a range into an empty one
    {
        T* p = unk0;
        while (q != e) {
            new (p++) T(*q++);
        }
        unk8 = p;
    }
    void fn_80107BB0_inline(const T* b, const T* e)
    {
        T* p = unk0;
        for (; p != unk8; p++, b++) {
            if (b == e) {
                T* q = p;
                for (; q != unk8; q++) {
                }
                unk8 = p;
                return;
            }
            *p = *b;
        }
        for (; b != e; b++) {
            new (unk8++) T(*b);
        }
    }
    void fn_80107BB0_inline2(const T& x)  // push_back
    {
        new (unk8) T(x);
        unk8++;
    }
    T* fn_80107BB0_inline3(T* first, T* last)  // erase
    {
        for (T* p = first; p != last; p++) {
        }
        std::copy(last, unk8, first);
        unk8 -= last - first;
        return first;
    }
    unsigned long fn_80107BB0_inline4() const { return unk8 - unk0; }  // size
    void fn_80107BB0_inline6(const T& x)  // push_back through the size (elem/mud/unk_801362A4.cpp)
    {
        new (begin() + fn_80107BB0_inline4()) T(x);
        unk8++;
    }
    const T* fn_80107BB0_inline5() const { return unk8; }  // end

    T unk0[N];
    T* unk8;  // end
};

typedef Class_80107BB0_Vec<Struct_800FB90C, 4> Class_80107BB0_Vec4;  // the cells an object is in

#endif
