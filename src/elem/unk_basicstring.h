#ifndef ELEM_UNK_BASICSTRING_H
#define ELEM_UNK_BASICSTRING_H
// The file name is made up (the original's isn't known).
// Many jackmain files have an unreferenced "basic_string" in .rodata right after the 48 zero bytes:
// STLport's _String_base::_M_throw_out_of_range (or _M_throw_length_error) was instantiated at the
// end of the file but never emitted, which happens when an unused inline function calls a string
// member that can throw. Which header has that inline is unknown; this one stands in for it. The
// names are made up, and the unmatched functions keep their address names.
#include <string>

inline char fn_basicstring_inline(const std::string& s)
{
    return s.at(0);
}

#endif
