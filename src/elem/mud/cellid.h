#ifndef ELEM_MUD_CELLID_H
#define ELEM_MUD_CELLID_H
// The file name is made up (the original's isn't known).
// The id of a cell of the cell and portal graph (elem/mud/cellportalgraph.h). The lists of the cells
// an object is in (CellList) hold these: a struct, so STLport erases them with its element loop
// rather than memmove.

struct CellId;
// No cell (elem/nocell.cpp). Declared while the type is still incomplete, as in the
// original: every use reaches it with lis/addi, not through r13.
extern CellId g_noCell;

struct CellId {
    bool isValid() const { return mIndex != 0xFFFF; }
    void set(unsigned long index) { mIndex = index; }

    /* 0x00 */ unsigned short mIndex;  // 0xFFFF: none
};

#endif
