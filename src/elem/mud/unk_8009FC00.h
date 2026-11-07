#ifndef ELEM_MUD_UNK_8009FC00_H
#define ELEM_MUD_UNK_8009FC00_H
// A locator: a node that follows a transform and does nothing else. All its virtual functions
// (and its implicit destructor) are inline, so every file that constructs one has its vtable and
// copies; jackmain/pignodes.cpp has the first ones. All names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_800FCEF8.h"

class Class_8009FC00 : public Class_800FD498 {
public:
    virtual void fn_v06(unsigned long flags) {}
    virtual int fn_801109D4() {}
};

#endif
