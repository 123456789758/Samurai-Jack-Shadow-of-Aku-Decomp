#line 2 "c:/ad/jack/src/elem/unk_8016CECC.cpp"
// The id that means "no cell". All names are placeholders (see CLAUDE.md).
#include <new>

// Declared before the type is complete (as elem/mud/unk_800FB90C.h does): lis/addi addressing.
struct Struct_8016CECC;
extern Struct_8016CECC lbl_803C0364;

struct Struct_8016CECC {
    // With the value as a parameter, the store isn't CSE'd with the static initializer's 0xFFFF test.
    Struct_8016CECC(unsigned short v = 0xFFFF) : unk0(v) {}

    unsigned short unk0;
};

Struct_8016CECC lbl_803C0364;
