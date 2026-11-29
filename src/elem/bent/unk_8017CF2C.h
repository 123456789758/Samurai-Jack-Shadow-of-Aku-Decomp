#ifndef ELEM_BENT_UNK_8017CF2C_H
#define ELEM_BENT_UNK_8017CF2C_H
// A bounding box tree: the leaves are ordered by the Morton code of their center, and every leaf
// brings the internal node that joins it to the tree. Queries collect leaves into a scratch
// vector. The inline functions are emitted by elem/bent/unk_8017E22C.cpp (#pragma
// implementation); elem/bent/unk_8017CF2C.cpp has the rest. The leaf removal and the refit are in
// unk_8017CF2C_inl.h (other files call them). All names are placeholders (see
// CLAUDE.md).
#pragma interface
#include "elem/bent/unk_8017E22C.h"
#include "elem/bent/unk_80191A1C.h"

// Box-against-planes test (elem/bent/unk_801821CC.cpp)
struct Struct_8018227C_Planes;
struct Struct_8018227C_Box;
int fn_8018227C(const Struct_8018227C_Planes* planes, const Struct_8018227C_Box* box);

// A scratch block used as a vector
template <class T>
class Class_80191A44_Vec : public Class_80191A44 {
public:
    Class_80191A44_Vec(unsigned long size) : Class_80191A44(size), unkC(0) {}
    ~Class_80191A44_Vec()
    {
        T* b = fn_80191A44_inline2();
        for (T* p = b + unkC; p != b;) {
            --p;
            p->~T();
        }
    }
    unsigned long fn_80191A44_inline() const { return unkC; }  // size
    T* fn_80191A44_inline2() const { return (T*)unk4; }        // begin
    T* fn_80191A44_inline7(unsigned long i) const { return (T*)(i * sizeof(T) + (unsigned long)unk4); }
    T& operator[](unsigned long i) const { return fn_80191A44_inline2()[i]; }
    void fn_80191A44_inline3(unsigned long n)  // resize
    {
        if (n < unkC) {
            T* first = fn_80191A44_inline7(n);
            for (T* p = fn_80191A44_inline2() + unkC; p != first;) {
                --p;
                p->~T();
            }
            fn_80191AE0(n * sizeof(T));
            unkC = n;
        } else {
            unsigned long cap = fn_80191AE0(n * sizeof(T)) / sizeof(T);
            unsigned long m = n;
            if (m > cap) {
                m = cap;
            }
            T* last = fn_80191A44_inline7(m);
            for (T* p = fn_80191A44_inline2() + unkC; p != last; p++) {
                new (p) T;
            }
            unkC = m;
        }
    }
    void fn_80191A44_inline4(unsigned long n, const T& v)  // resize
    {
        if (n < unkC) {
            T* first = fn_80191A44_inline7(n);
            for (T* p = fn_80191A44_inline2() + unkC; p != first;) {
                --p;
                p->~T();
            }
            fn_80191AE0(n * sizeof(T));
            unkC = n;
        } else {
            unsigned long cap = fn_80191AE0(n * sizeof(T)) / sizeof(T);
            unsigned long m = n;
            if (m > cap) {
                m = cap;
            }
            T* last = fn_80191A44_inline7(n);
            for (T* p = fn_80191A44_inline2() + unkC; p != last; p++) {
                new (p) T(v);
            }
            unkC = m;
        }
    }
    void fn_80191A44_inline5() { fn_80191A44_inline3(0); }                      // clear
    void fn_80191A44_inline6(const T& v) { fn_80191A44_inline4(unkC + 1, v); }  // push_back

    unsigned long unkC;  // size
};

class Class_8017D084_Node;
class Class_8017D3F8;

// Tree node
class Class_8017D084 {
public:
    Class_8017D084() : unk20(0), unk24(0) {}
    bool fn_8017D084_inline() const { return unk18 < 0; }  // leaf
    const Class_80039DD0& fn_8017D084_inline4() const { return unk0; }  // bounds
    void fn_8017D084();  // sets the key from the center

    Class_80039DD0 unk0;         // bounds
    long long unk18;             // Morton code of the center; sign bit: leaf
    Class_8017D084_Node* unk20;  // parent
    Class_8017D3F8* unk24;       // tree (leaves)
};

class Class_8017D084_Node : public Class_8017D084 {
public:
    void fn_8017D084_inline2()  // refits it to its children
    {
        unk0.fn_8017EB0C(unk28[0]->unk0, unk28[1]->unk0);
        unk18 = unk28[0]->unk18 & 0x7FFFFFFFFFFFFFFFLL;
    }

    Class_8017D084* unk28[2];  // children
};

// Leaf, with the internal node that joins it to the tree
class Class_8017DEF8 : public Class_8017D084 {
public:
    void fn_8017DEF8(const Class_80039DD0& box);  // moves it

    Class_8017D084_Node unk28;
};

typedef Class_80191A44_Vec<Class_8017DEF8*> Class_8017D3F8_Vec;

// Leaf iterator
class Class_8017E590 {
public:
    void fn_8017E5E0();  // next
    void fn_8017E624();  // previous

    Class_8017D084* unk0;
};

class Class_8017D3F8 {
public:
    Class_8017D3F8();
    Class_8017D084* fn_8017D3F8_inline() const { return unk0; }  // root
    void fn_8017E22C(Class_8017D084_Node* p, Class_8017D084* from, Class_8017D084* to);
    void fn_8017E258(Class_8017D084* n, Class_8017D084* leaf, Class_8017D084_Node* node);
    void fn_8017E2C0(Class_8017D084_Node* from, Class_8017D084_Node* to);
    void fn_8017E354(Class_8017DEF8* leaf);
    void fn_8017E484(Class_8017D084_Node* node);
    void fn_8017D268(Class_8017DEF8* leaf);  // inserts a leaf
    void fn_8017D49C(const Class_80039DD0& q, Class_8017D3F8_Vec& out, Class_8017D084* n);
    void fn_8017D608(const Class_8017FBE4& q, Class_8017D3F8_Vec& out, Class_8017D084* n);
    void fn_8017D774(const Struct_8018227C_Planes* q, Class_8017D3F8_Vec& out, Class_8017D084* n);
    unsigned long fn_8017D8E0(const Class_80039DD0& q, Class_8017D3F8_Vec& out);
    unsigned long fn_8017D9C0(const Class_8017FBE4& q, Class_8017D3F8_Vec& out);
    unsigned long fn_8017DAA0(const Struct_8018227C_Planes* q, Class_8017D3F8_Vec& out);
    void fn_8017DB80(Class_8017D3F8_Vec& out, Class_8017D084* a, Class_8017D084* b);
    unsigned long fn_8017DE00(Class_8017D3F8_Vec& out);
    void fn_8017E528(Class_8017D3F8_Vec& out, Class_8017D084* n);
    int fn_8017E4E8(const Class_8017D084* n) const;  // depth
    void fn_8017E50C(const Class_8017D084* n) const;
    Class_8017E590 fn_8017E590();  // end
    Class_8017E590 fn_8017E59C();  // begin

    Class_8017D084* unk0;  // root
    Class_8017DEF8 unk8;   // sentinel leaf (empty box)
};

// Finds the leaves in a box, as a vector of the leaf class T
template <class T>
inline unsigned long fn_8017D8E0_inline(Class_8017D3F8& tree, const Class_80039DD0& q, Class_80191A44_Vec<T*>& out)
{
    out.fn_80191A44_inline5();
    Class_8017D3F8_Vec& leaves = (Class_8017D3F8_Vec&)out;
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
        leaves.fn_80191A44_inline2()[i] = *(out.fn_80191A44_inline2() + i);
    }
    tree.fn_8017D8E0(q, leaves);
    for (unsigned long i = 0; i < leaves.fn_80191A44_inline(); i++) {
        out.fn_80191A44_inline2()[i] = static_cast<T*>(leaves.fn_80191A44_inline2()[i]);
    }
    return out.fn_80191A44_inline();
}

// The same with a Class_8017FBE4 query
template <class T>
inline unsigned long fn_8017D9C0_inline(Class_8017D3F8& tree, const Class_8017FBE4& q, Class_80191A44_Vec<T*>& out)
{
    out.fn_80191A44_inline5();
    Class_8017D3F8_Vec& leaves = (Class_8017D3F8_Vec&)out;
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
        leaves.fn_80191A44_inline2()[i] = *(out.fn_80191A44_inline2() + i);
    }
    tree.fn_8017D9C0(q, leaves);
    for (unsigned long i = 0; i < leaves.fn_80191A44_inline(); i++) {
        out.fn_80191A44_inline2()[i] = static_cast<T*>(leaves.fn_80191A44_inline2()[i]);
    }
    return out.fn_80191A44_inline();
}

// Puts to in from's place among p's children
inline void Class_8017D3F8::fn_8017E22C(Class_8017D084_Node* p, Class_8017D084* from, Class_8017D084* to)
{
    if (p != 0) {
        if (p->unk28[0] == from) {
            p->unk28[0] = to;
        } else {
            p->unk28[1] = to;
        }
    } else {
        unk0 = to;
    }
}

// Joins leaf above n, with node
inline void Class_8017D3F8::fn_8017E258(Class_8017D084* n, Class_8017D084* leaf, Class_8017D084_Node* node)
{
    Class_8017D084_Node* p = n->unk20;
    n->unk20 = node;
    leaf->unk20 = node;
    node->unk20 = p;
    node->unk28[0] = n;
    node->unk28[1] = leaf;
    fn_8017E22C(p, n, node);
    fn_8017E484(node);
}

// Moves internal node from to to
inline void Class_8017D3F8::fn_8017E2C0(Class_8017D084_Node* from, Class_8017D084_Node* to)
{
    if (to == from) {
        return;
    }
    *to = *from;
    from->unk28[0]->unk20 = to;
    from->unk28[1]->unk20 = to;
    fn_8017E22C(from->unk20, from, to);
}

Vec fn_8017CF2C(long long key);  // the center a key stands for

#endif
