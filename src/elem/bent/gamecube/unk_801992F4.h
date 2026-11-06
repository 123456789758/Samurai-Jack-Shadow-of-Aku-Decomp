#ifndef ELEM_BENT_GAMECUBE_UNK_801992F4_H
#define ELEM_BENT_GAMECUBE_UNK_801992F4_H
// R250 random number generator (elem/bent/gamecube/unk_801992F4.cpp). All names are placeholders
// (see CLAUDE.md).

typedef unsigned long u32;

class Class_801992F4 {
public:
    Class_801992F4();
    Class_801992F4(const u32* seed);
    void fn_801993D4(const u32* seed);
    void fn_80199430(long long seed);
    u32 fn_80199450();

    u32 unk0[250];
    int unk3E8;
};

#endif
