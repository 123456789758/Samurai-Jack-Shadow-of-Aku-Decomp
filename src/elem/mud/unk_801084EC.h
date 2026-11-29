#ifndef ELEM_MUD_UNK_801084EC_H
#define ELEM_MUD_UNK_801084EC_H
// A position and the cell it is in, as an effect's bone position is returned
// (elem/mud/unk_80107F98.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

struct Struct_801084EC_At {
    Struct_801084EC_At() : unk0(0.0f, 0.0f, 0.0f), unkC(-1) {}

    Vec unk0;
    unsigned long unkC;  // the cell
};

#endif
