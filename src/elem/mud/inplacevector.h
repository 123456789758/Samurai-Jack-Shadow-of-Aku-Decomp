#ifndef ELEM_MUD_INPLACEVECTOR_H
#define ELEM_MUD_INPLACEVECTOR_H
// The file name is made up (the original's isn't known).
// A vector with room for N elements in place (the cells an object is in, its shadows, lights...).
// It never checks the capacity. Every member is inline: it has no addresses of its own.
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/mud/cellid.h"

template <class T, int N>
class InPlaceVector {
public:
    T* begin() { return mData; }
    T& operator[](int i) { return begin()[i]; }  // the index stays a parameter (subi before the scale)
    // through begin(): the end pointer's store then addresses the frame directly, which lets a
    // push right after it fold its null test and reload
    InPlaceVector() : mEnd(begin()) {}
    // The cells of one id: empty for the no-cell id (the cell overrides' `fn_v02`)
    explicit InPlaceVector(T value) : mEnd(begin())
    {
        if (value.isValid()) {
            pushBack(value);
        }
    }
    InPlaceVector(const InPlaceVector& other)
    {
        T* dest = mData;
        const T* src = other.mData;
        const T* srcEnd = other.mEnd;
        while (src != srcEnd) {
            new (dest++) T(*src++);
        }
        mEnd = dest;
    }
    ~InPlaceVector() { erase(mData, mEnd); }
    InPlaceVector& operator=(const InPlaceVector& other)
    {
        const T* srcEnd = other.mEnd;
        const T* src = other.mData;
        T* dest = mData;
        while (src != srcEnd) {
            new (dest++) T(*src++);
        }
        mEnd = dest;
        return *this;
    }
    void initFrom(const T* src, const T* srcEnd)  // copies a range into an empty one
    {
        T* dest = mData;
        while (src != srcEnd) {
            new (dest++) T(*src++);
        }
        mEnd = dest;
    }
    void assign(const T* src, const T* srcEnd)
    {
        T* dest = mData;
        for (; dest != mEnd; dest++, src++) {
            if (src == srcEnd) {
                T* rest = dest;
                for (; rest != mEnd; rest++) {  // destroys the rest (nothing to do for these types)
                }
                mEnd = dest;
                return;
            }
            *dest = *src;
        }
        for (; src != srcEnd; src++) {
            new (mEnd++) T(*src);
        }
    }
    void pushBack(const T& value)
    {
        new (mEnd) T(value);
        mEnd++;
    }
    T* erase(T* first, T* last)
    {
        for (T* elem = first; elem != last; elem++) {  // destroys them (nothing to do for these types)
        }
        std::copy(last, mEnd, first);
        mEnd -= last - first;
        return first;
    }
    unsigned long size() const { return mEnd - mData; }
    void pushBackAtSize(const T& value)  // through the size (elem/mud/sector.cpp)
    {
        new (begin() + size()) T(value);
        mEnd++;
    }
    const T* end() const { return mEnd; }

    /* 0x00 */ T mData[N];
    /* N * sizeof(T) */ T* mEnd;
};

typedef InPlaceVector<CellId, 4> CellList;  // the cells an object is in

#endif
