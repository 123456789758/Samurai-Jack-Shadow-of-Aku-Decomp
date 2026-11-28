#ifndef ELEM_UNK_801960B8_LIST_H
#define ELEM_UNK_801960B8_LIST_H
// A parent list (elem/bent/unk_801960B8.h) that detaches its children when it goes away; the
// engine's mud classes derive from it or have it as a member. All names are placeholders (see
// CLAUDE.md).
#include "elem/bent/unk_801960B8.h"

class Class_801960B8_List : public Class_801960B8 {
public:
    ~Class_801960B8_List() { fn_801960B8(); }
};

// A weak pointer to an object whose list (a Class_801960B8 base) it is in: the object detaches it
// (sets it to null) when it goes away
template <class T>
class Class_801960B8_Ref : public Class_801960B8_Child {
public:
    Class_801960B8_Ref()
    {
        unk0 = 0;
        unk4 = 0;
    }
    Class_801960B8_Ref(T* p)  // converts p inside, after "this" is known
    {
        Class_801960B8* list = p;
        if (list) {
            unk0 = list;
            unk4 = list->unk0;
            list->unk0 = this;
        } else {
            unk0 = 0;
            unk4 = 0;
        }
    }
    ~Class_801960B8_Ref()
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
    }
    void fn_801960B8_inline3(Class_801960B8* list)  // refers to another object
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
        if (list) {
            unk0 = list;
            unk4 = list->unk0;
            list->unk0 = this;
        } else {
            unk0 = 0;
            unk4 = 0;
        }
    }
    void fn_801960B8_inline4()  // refers to nothing
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
        unk4 = 0;
        unk0 = 0;
    }
    Class_801960B8_Ref& operator=(T* p)  // refers to p (or to nothing): converts p first
    {
        Class_801960B8* list = p;
        fn_801960B8_inline3(list);
        return *this;
    }
    T* fn_801960B8_inline2() const { return static_cast<T*>(unk0); }
    T* operator->() const { return static_cast<T*>(unk0); }
};

#endif
