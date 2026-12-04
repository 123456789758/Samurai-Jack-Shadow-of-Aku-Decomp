#ifndef ELEM_MUD_LOCATOR_H
#define ELEM_MUD_LOCATOR_H
// The file name is made up (the original's isn't known).
// A locator: a node that follows a transform and does nothing else. All its virtual functions
// (and its implicit destructor) are inline, so every file that constructs one has its vtable and
// copies; jackmain/pignodes.cpp has the first ones. The type name ("locator") is real; the class
// is named after it.
#include "elem/mud/transform.h"

class LocatorNode : public FollowerNode {
public:
    // 0x8009FC00: the implicit destructor
    // 0x8009FC20 (the first copy)
    virtual void updateNode(unsigned long flags) {}
    // 0x8009FC24 (the first copy)
    virtual int asLocator() {}
};

#endif
