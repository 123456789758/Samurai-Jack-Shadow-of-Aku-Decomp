#ifndef ELEM_RENDERTHING_H
#define ELEM_RENDERTHING_H
// The file name is made up (the original's isn't known).
// A thing that is drawn (elem/thing.cpp): its renderable is a second base, at 0x90
#include "elem/thing.h"
#include "elem/mud/renderable.h"

class RenderableThing : public Thing, public Renderable {
public:
    virtual ~RenderableThing();
    virtual void zoneChanged(LevelCell* old, LevelCell* cell);
    // 0x8014A468
    virtual const AABox* getRenderBounds() { return &this->ThingLeaf::mLeaf.mBounds; }  // its bounds
};

#endif
