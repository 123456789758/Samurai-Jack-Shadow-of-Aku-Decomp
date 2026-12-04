#ifndef ELEM_WEAKREF_H
#define ELEM_WEAKREF_H
// The file name is made up (the original's isn't known).
// Weak references (the links are in elem/bent/pad.h).
#include "elem/bent/pad.h"

// A RefList that clears its weak references when it goes away; the engine's mud classes derive
// from it or have it as a member
class ScopedRefList : public RefList {
public:
    ~ScopedRefList() { detachAll(); }
};

// A pointer to an object with a RefList base that becomes null when the object goes away
template <class T>
class WeakRef : public RefLink {
public:
    WeakRef()
    {
        mList = 0;
        mNext = 0;
    }
    WeakRef(T* target)  // converts target inside, after "this" is known
    {
        RefList* list = target;
        if (list) {
            mList = list;
            mNext = list->mFirst;
            list->mFirst = this;
        } else {
            mList = 0;
            mNext = 0;
        }
    }
    ~WeakRef()
    {
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
    }
    void attach(RefList* list)
    {
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        if (list) {
            mList = list;
            mNext = list->mFirst;
            list->mFirst = this;
        } else {
            mList = 0;
            mNext = 0;
        }
    }
    void clear()
    {
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        mNext = 0;
        mList = 0;
    }
    WeakRef& operator=(T* p)  // converts p first
    {
        RefList* list = p;
        attach(list);
        return *this;
    }
    T* get() const { return static_cast<T*>(mList); }
    T* operator->() const { return static_cast<T*>(mList); }
};

#endif
