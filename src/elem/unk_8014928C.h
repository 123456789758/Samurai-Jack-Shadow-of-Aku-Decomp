#ifndef ELEM_UNK_8014928C_H
#define ELEM_UNK_8014928C_H
// A thing that is drawn (elem/unk_8014928C.cpp): its renderable is a second base, at 0x90
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"

class RenderableThing : public Thing, public Renderable {
public:
    virtual ~RenderableThing();
    virtual void zoneChanged(LevelCell* old, LevelCell* cell);
    // 0x8014A468
    virtual const AABox* fn_v19() { return &this->ThingLeaf::mLeaf.mBounds; }  // its bounds
};

#endif
