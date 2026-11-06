#ifndef ELEM_BENT_UNK_80191A1C_H
#define ELEM_BENT_UNK_80191A1C_H
// A stack of scratch memory blocks (elem/bent/unk_80191A1C.cpp): a block starts where the previous
// one ends and is given back by its destructor. All names are placeholders (see CLAUDE.md).

class Class_80191A44 {
public:
    Class_80191A44(unsigned long size);
    ~Class_80191A44();
    unsigned long fn_80191AE0(unsigned long size);  // resizes it (rounded, clamped to the memory)

    Class_80191A44* unk0;  // previous block
    char* unk4;            // start
    char* unk8;            // end
};

struct Class_80191A44_Heap {
    char* unk0;            // start (32-aligned)
    char* unk4;            // end
    Class_80191A44* unk8;  // top block
};

extern Class_80191A44_Heap lbl_803895E0;

void fn_80191A1C(char* p, unsigned long size);

unsigned long fn_80191B14(char* dst, const char* src, unsigned long size);  // strlcat
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
unsigned long fn_80191C34(int* dst, const int* src, unsigned long size);    // strlcpy, 32-bit

#endif
