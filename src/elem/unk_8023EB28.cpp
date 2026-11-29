// A file with no code: its whole output is the "bad_alloc" of <new> in .rodata, between
// elem/unk_8016EB18.cpp's constants and elem/unk_8016F504.cpp's (each game file has one; the
// constructor table and .text leave no room for code or a static initializer of its own). What it
// was is unknown (its contents compiled out?). All names are placeholders (see CLAUDE.md).
#include <new>
