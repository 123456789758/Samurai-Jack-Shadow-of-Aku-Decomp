#ifndef ELEM_BENT_VALLOCATOR_H
#define ELEM_BENT_VALLOCATOR_H
// Allocator interface on top of the debug heap, and a variant with a byte budget.
// The method names come from __FUNCTION__ strings; the rest are placeholders (see CLAUDE.md).
#pragma interface

class Class_80194548 {
public:
    virtual void* allocate(unsigned long size);
    virtual void* allocate(unsigned long size, const char* file, int line);
    virtual void fn_80194624(void* p);
};

class Class_80194534 : public Class_80194548 {
public:
    Class_80194534(unsigned long limit) : unk4(limit) {}
    virtual void* allocate(unsigned long size);
    virtual void* allocate(unsigned long size, const char* file, int line);
    virtual void fn_80194624(void* p);

    unsigned long unk4;
};

#endif
