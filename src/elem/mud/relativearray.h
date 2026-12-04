#ifndef ELEM_MUD_RELATIVEARRAY_H
#define ELEM_MUD_RELATIVEARRAY_H
// The file name is made up (the original's isn't known).
// An array in a resource, found through a self-relative offset (not a #pragma interface header:
// the begin() copy would be emitted)

// A self-relative array: a count and the offset of the first element from the offset itself
struct RelativeArray {
    const int* begin() const { return (const int*)((const char*)&mOffset + mOffset); }
    const int& operator[](int i) const { return begin()[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

#endif
