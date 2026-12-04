#ifndef ELEM_MUD_CELLPOSITION_H
#define ELEM_MUD_CELLPOSITION_H
// The file name is made up (the original's isn't known).
// A position and the cell it is in: where an effect, a damage zone or a projectile starts, and
// what an effect's bone position is returned as (elem/mud/attachedeffect.cpp)
#include "elem/bent/vecmath.h"
#include "elem/mud/cellid.h"

struct CellPosition {
    CellPosition() : mPosition(0.0f, 0.0f, 0.0f), mCell(0xFFFFFFFF) {}
    CellPosition(const Vec& p, unsigned long cell) : mPosition(p), mCell(cell) {}
    CellPosition(const Vec& pos, const CellId& cell) : mPosition(pos), mCell(cell.mIndex) {}

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ unsigned long mCell;  // 0xFFFFFFFF: none
};

#endif
