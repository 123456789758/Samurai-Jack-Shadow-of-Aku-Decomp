#ifndef ELEM_UNK_ATOF_H
#define ELEM_UNK_ATOF_H
// The file name is made up (the original's isn't known).
// The game's view of atof returns a float: all 43 calls in the game code store the result with
// stfs and no frsp, which a double result would need (rs6000.md truncdfsf2). The library's atof
// returns a double in f1, which stfs rounds the same way, so this works. How the original
// declared it is unknown; a second C declaration in a namespace is accepted by GCC 2.95 next to
// <stdlib.h>'s, and the macro keeps the call sites as `atof(s)`. Include it after the system
// headers.
#include <stdlib.h>

#ifdef __clang__
// clang (clangd, include/clangd/prodg_compat.h) doesn't accept the second declaration
#define atof(s) ((float)atof(s))
#else
namespace Float {
extern "C" float atof(const char* s);
}
#define atof(s) Float::atof(s)
#endif

#endif
