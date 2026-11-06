#line 2 "c:/ad/jack/src/elem/bent/unk_8018C6F0.cpp"
// Linear allocator. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_8018C6F0.h"

Class_8018C6F0::Class_8018C6F0()
{
    unk0 = 0;
    unk4 = 0;
    unk8 = 0;
}

Class_8018C6F0::Class_8018C6F0(char* base, unsigned long size)
{
    fn_8018C738(base, size);
}

// Aligns the block start to 32 bytes
void Class_8018C6F0::fn_8018C738(char* base, unsigned long size)
{
    char* p = (char*)(((unsigned long)base + 31) & ~31);
    unk8 = p;
    unk0 = p;
    unk4 = (unsigned long)base + size - (p - base);
}

void Class_8018C6F0::fn_8018C75C()
{
    unk8 = unk0;
}

char* Class_8018C6F0::fn_8018C768(unsigned long size)
{
    char* p = unk8;
    unk8 = (char*)(((unsigned long)p + size + 3) & ~3);
    return p;
}
