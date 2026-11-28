#ifndef GAME_UNK_8009F438_H
#define GAME_UNK_8009F438_H
// A point and its cell, as the paths (game/unk_800ECB38.h) return them. All names are
// placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

struct Struct_8009F438 {
    Struct_8009F438() {}
    Struct_8009F438(const Vec& p, int c) : unk0(p), unkC(c) {}

    Vec unk0;
    int unkC;
};

#endif
