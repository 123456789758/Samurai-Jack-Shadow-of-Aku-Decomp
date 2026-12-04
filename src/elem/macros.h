#ifndef ELEM_MACROS_H
#define ELEM_MACROS_H
// The file name is made up (the original's isn't known).
// Small helpers for readability. Not from the original source.

// Number of elements of a fixed-size array (an int, so loop compares stay signed)
#define ARRAY_SIZE(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Four-character tag: the value GCC gives the multi-character constant 'abcd' (an int)
#define FOURCC(a, b, c, d) (((a) << 24) | ((b) << 16) | ((c) << 8) | (d))

#ifdef __cplusplus
// The address of a temporary, which lives until the end of the full expression. Stands in
// for `&T(...)`, which GCC 2.95 accepts with a warning and other compilers reject.
template <class T> inline T* tempPtr(const T& value)
{
    return const_cast<T*>(&value);
}
#endif

#endif
