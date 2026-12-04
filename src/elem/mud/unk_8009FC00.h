#ifndef ELEM_MUD_UNK_8009FC00_H
#define ELEM_MUD_UNK_8009FC00_H
// A locator: a node that follows a transform and does nothing else. All its virtual functions
// (and its implicit destructor) are inline, so every file that constructs one has its vtable and
// copies; jackmain/pignodes.cpp has the first ones. The type name ("locator") is real; the class
// is named after it.
#include "elem/mud/unk_800FCEF8.h"

class LocatorNode : public FollowerNode {
public:
    virtual void updateNode(unsigned long flags) {}
    virtual int asLocator() {}
};

#endif
