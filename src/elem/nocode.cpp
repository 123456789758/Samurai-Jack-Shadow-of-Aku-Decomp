// The file name is made up (the original's isn't known).
// A file with no code: its whole output is the "bad_alloc" of <new> in .rodata, between
// elem/curves.cpp's constants and elem/jointtransform.cpp's (each game file has one; the
// constructor table and .text leave no room for code or a static initializer of its own). What it
// was is unknown (its contents compiled out?). The names are made up, and the unmatched functions
// keep their address names.
#include <new>
