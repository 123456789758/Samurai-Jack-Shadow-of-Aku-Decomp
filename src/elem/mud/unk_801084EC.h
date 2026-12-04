#ifndef ELEM_MUD_UNK_801084EC_H
#define ELEM_MUD_UNK_801084EC_H
// A position and the cell it is in, as an effect's bone position is returned
// (elem/mud/unk_80107F98.cpp)
#include "elem/bent/unk_80194800.h"

struct NodePosition {
    NodePosition() : mPosition(0.0f, 0.0f, 0.0f), mCell(0xFFFFFFFF) {}

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ unsigned long mCell;  // 0xFFFFFFFF: none
};

#endif
