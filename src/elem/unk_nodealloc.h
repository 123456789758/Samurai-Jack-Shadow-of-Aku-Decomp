#ifndef ELEM_UNK_NODEALLOC_H
#define ELEM_UNK_NODEALLOC_H
// The file name is made up (the original's isn't known).
// Many game files have copies of STLport's __node_alloc _S_chunk_alloc and _M_allocate (but not
// _M_deallocate) even when they use no containers (elem/mud/transform.cpp). An unused inline
// function that calls __node_alloc::allocate instantiates them, so some widely included header has
// one. It goes with the 48 zero bytes of unk_static48.h in the mud files seen so far, but not in
// all of the bent files, so it's a separate header for now. The names are made up, and the
// unmatched functions keep their address names.
#include <memory>

inline void* fn_nodealloc_inline(unsigned long n)
{
    return std::__node_alloc<false, 0>::allocate(n);
}

#endif
