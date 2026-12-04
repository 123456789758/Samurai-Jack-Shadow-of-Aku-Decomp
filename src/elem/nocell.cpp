#line 2 "c:/ad/jack/src/elem/nocell.cpp"
// The file name is made up (the original's isn't known).
// The id that means "no cell": CellId (elem/mud/cellid.h), declared here as this file needs it.
#include <new>

// Declared before the type is complete (as elem/mud/cellid.h does): lis/addi addressing.
struct CellId;
extern CellId g_noCell;

struct CellId {
    // With the value as a parameter, the store isn't CSE'd with the static initializer's 0xFFFF test.
    CellId(unsigned short index = 0xFFFF) : mIndex(index) {}

    /* 0x0 */ unsigned short mIndex;
};

CellId g_noCell;
