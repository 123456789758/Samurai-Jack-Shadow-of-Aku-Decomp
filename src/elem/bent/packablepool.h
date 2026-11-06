#ifndef ELEM_BENT_PACKABLEPOOL_H
#define ELEM_BENT_PACKABLEPOOL_H
// A memory pool whose blocks can be moved to pack them together (elem/bent/packablepool.cpp).
// Class names and the members are placeholders (see CLAUDE.md).
#include "elem/bent/unk_8018BE6C.h"

// A block of the pool: a staged object (its data and size) on the pool's block list
class Class_8018C888_Block : public Class_8018C5B0, public Class_80182020_Node<Class_8018C888_Block> {
public:
    Class_8018C888_Block() : Class_8018C5B0(0, 0) {}
    char* fn_8018CF24_inline5() const  // end of the data
    {
        return (char*)fn_8018C5B0_inline2() + fn_8018C5B0_inline3();
    }

    int unk2C;  // in use
};

// Iterator over the pool's blocks
template <class T>
class Class_8018C888_It : public Class_8018BE6C_It {
public:
    Class_8018C888_It() {}
    Class_8018C888_It(Class_80182020* node) : Class_8018BE6C_It(node) {}
    T* operator->() const { return static_cast<Class_80182020_Node<T>*>(unk0)->fn_80182020_inline2(); }
};

// List of T
template <class T>
class Class_8018C888_List : public Class_80182020 {
public:
    Class_8018C888_It<T> begin() { return Class_8018C888_It<T>(next); }
    Class_8018C888_It<T> end() { return Class_8018C888_It<T>(this); }
    T* fn_8018CF24_inline() { return static_cast<T*>(prev); }  // last
};

class Class_8018D108 {
public:
    virtual Class_8018C888_Block* fn_8018CA40(int size) = 0;  // allocate
    virtual void fn_8018CC58(Class_8018C888_Block* block) = 0;  // free
    virtual void fn_8018CD94() = 0;                             // pack
    virtual char* fn_8018CF24(int size) = 0;                    // take memory off the end
    virtual ~Class_8018D108() {}
    virtual void fn_8018D1AC() = 0;                             // out of memory
};

class Class_8018C888 : public Class_8018D108 {
public:
    Class_8018C888(int size, int count);
    virtual Class_8018C888_Block* fn_8018CA40(int size);
    virtual void fn_8018CC58(Class_8018C888_Block* block);
    virtual void fn_8018CD94();
    virtual char* fn_8018CF24(int size);
    virtual ~Class_8018C888();
    virtual void fn_8018D1AC();
    static Class_8018C888* make(int size, int count);

    int unk4;   // size
    int unk8;   // size without the memory taken off the end
    char* unkC; // memory
    int unk10;  // bytes in use
    int unk14;  // most bytes ever in use
    Class_80182020_Free<Class_8018C888_Block> unk18;  // unused blocks
    Class_8018C888_List<Class_8018C888_Block> unk28;  // blocks in address order
    Class_8018C888_It<Class_8018C888_Block> unk30;     // where the next search starts
};

#endif
