#ifndef ELEM_MACROS_H
#define ELEM_MACROS_H
// The file name is made up (the original's isn't known).
// Small helpers for readability. Not from the original source.

// Number of elements of a fixed-size array (an int, so loop compares stay signed)
#define ARRAY_SIZE(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Four-character tag: the value GCC gives the multi-character constant 'abcd' (an int)
#define FOURCC(a, b, c, d) (((a) << 24) | ((b) << 16) | ((c) << 8) | (d))

// GCC's named return value, `T f(...) return r { ... }` (the result is built in place, in the
// caller's return slot): written `T f(...) NAMED_RETURN(r) { NAMED_RETURN_DECL(T, r) ...
// NAMED_RETURN_END(r) }`. clang (clangd, include/clangd/prodg_compat.h) doesn't have the
// extension: there r is a local that is returned at the end.
#ifdef __clang__
#define NAMED_RETURN(name)
#define NAMED_RETURN_DECL(type, name) type name;
#define NAMED_RETURN_END(name) return name;
#else
#define NAMED_RETURN(name) return name
#define NAMED_RETURN_DECL(type, name)
#define NAMED_RETURN_END(name)
#endif

// GCC 2.95's cast of a temporary to a reference, `(const T&)expr` (it binds the temporary); clang
// (clangd) needs it spelled out
#ifdef __clang__
#define TEMP_CAST(type, x) reinterpret_cast<type>(static_cast<const __typeof__(x)&>(x))
#else
#define TEMP_CAST(type, x) (type)(x)
#endif

#ifdef __cplusplus
// The address of a temporary, which lives until the end of the full expression. Stands in
// for `&T(...)`, which GCC 2.95 accepts with a warning and other compilers reject.
template <class T> inline T* tempPtr(const T& value)
{
    return const_cast<T*>(&value);
}
#endif

#endif
