#ifndef ELEM_BENT_UNK_8018BE6C_H
#define ELEM_BENT_UNK_8018BE6C_H
// Objects that are brought up in stages (elem/bent/unk_8018BE6C.cpp): a request raises the
// wanted state, and the object then advances one state at a time while its listeners (and the
// global ones) agree. All names are placeholders (see CLAUDE.md).
#include "elem/bent/circular.h"

class Class_8018C5B0;

// Iterator over a circular list
class Class_8018BE6C_It {
public:
    Class_8018BE6C_It() {}
    Class_8018BE6C_It(Class_80182020* node) : unk0(node) {}
    Class_8018BE6C_It(const Class_8018BE6C_It& o) : unk0(o.unk0) {}
    bool operator!=(const Class_8018BE6C_It& o) const { return unk0 != o.unk0; }
    bool operator==(const Class_8018BE6C_It& o) const { return unk0 == o.unk0; }
    Class_8018BE6C_It& operator++()
    {
        unk0 = unk0->next;
        return *this;
    }
    Class_8018BE6C_It& operator--()
    {
        unk0 = unk0->prev;
        return *this;
    }
    Class_80182020& operator*() const { return *unk0; }

    Class_80182020* unk0;
};

// A list head
class Class_8018BE6C_List : public Class_80182020 {
public:
    Class_8018BE6C_It begin() { return Class_8018BE6C_It(next); }
    Class_8018BE6C_It end() { return Class_8018BE6C_It(this); }
    void fn_8018BE6C_inline(Class_80182020* node) { fn_801821CC(this, node); }  // moves node to the end
};

// Listener: gets told about state changes; returns 0 to hold an object in its state
class Class_8018C4F8 : public Class_80182020 {
public:
    virtual void fn_8018C658(Class_8018C5B0* obj);  // released
    virtual int fn_8018C65C(Class_8018C5B0* obj);   // may enter state 2
    virtual int fn_8018C664(Class_8018C5B0* obj);   // may enter state 3
    virtual void fn_8018C66C(Class_8018C5B0* obj);  // entered state 3
    virtual ~Class_8018C4F8() {}
};

// List node that knows its owner
class Class_8018C5B0_Node : public Class_80182020 {
public:
    Class_8018C5B0_Node(Class_8018C5B0* owner) : unk8(owner) {}
    Class_8018C5B0* fn_8018C5B0_inline() const { return unk8; }
    Class_8018C5B0* unk8;
};

class Class_8018C5B0 {
public:
    Class_8018C5B0(void* data, int size);
    ~Class_8018C5B0();
    void fn_8018BE6C();             // release
    int fn_8018BF70(int level);     // request; 1 once it's in state 3
    void fn_8018C078();             // advance
    void fn_8018C64C(void* data, int size);
    bool fn_8018BF70_inline2() const { return unk0 == 3; }  // fully up
    void* fn_8018C5B0_inline2() const { return unk8; }  // data
    int fn_8018C5B0_inline3() const { return unkC; }    // size

    int unk0;  // state: 0 released, 1-3
    int unk4;  // frame the object reached state 2
    void* unk8;
    int unkC;
    Class_8018BE6C_List unk10;  // listeners
    Class_8018C5B0_Node unk18;  // in the list of objects still advancing
};

void fn_8018C670(Class_8018C4F8* listener);  // adds a global listener

#endif
