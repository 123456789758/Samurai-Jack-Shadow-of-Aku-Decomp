#ifndef ELEM_BENT_UNK_8018C6F0_H
#define ELEM_BENT_UNK_8018C6F0_H
// Linear allocator over one block (elem/bent/unk_8018C6F0.cpp). All names are placeholders (see
// CLAUDE.md).
#include "elem/bent/memdebug.h"

class Class_8018C6F0 {
public:
    Class_8018C6F0();
    Class_8018C6F0(char* base, unsigned long size);
    void fn_8018C738(char* base, unsigned long size);  // init
    void fn_8018C75C();                                 // reset
    char* fn_8018C768(unsigned long size);              // allocate

    // Allocates its own block (inlined by its users; emitted nowhere)
    void fn_8018C6F0_inline(unsigned long size)
    {
        unkC = (char*)fn_8018BA3C(size);
        fn_8018C738(unkC, size);
    }

    char* unk0;  // block start
    unsigned long unk4;  // block size
    char* unk8;  // next free byte
    char* unkC;  // owned block
};

#endif
