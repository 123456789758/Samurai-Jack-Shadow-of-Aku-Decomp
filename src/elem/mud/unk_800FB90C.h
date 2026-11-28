#ifndef ELEM_MUD_UNK_800FB90C_H
#define ELEM_MUD_UNK_800FB90C_H
// The id of a cell of the cell and portal graph (elem/mud/cellportalgraph.h). The lists of the cells
// an object is in (Class_80107BB0_Vec4) hold these: a struct, so STLport erases them with its element
// loop rather than memmove. All names are placeholders (see CLAUDE.md).

struct Struct_800FB90C;
// No cell (elem/unk_8016CECC.cpp). Declared while the type is still incomplete, as in the
// original: every use reaches it with lis/addi, not through r13.
extern Struct_800FB90C lbl_803C0364;

// The id of a cell (0xFFFF: none)
struct Struct_800FB90C {
    bool fn_800FB868_inline() const { return unk0 != 0xFFFF; }  // valid
    void fn_800FB868_inline2(unsigned long cell) { unk0 = cell; }

    unsigned short unk0;
};

#endif
