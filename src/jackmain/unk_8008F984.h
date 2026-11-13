#ifndef JACKMAIN_UNK_8008F984_H
#define JACKMAIN_UNK_8008F984_H
// The board where enemies post rescue calls (jackmain/unk_8008F984.cpp): who calls and where to
// come. It is cleared every 30 frames. All names are placeholders (see CLAUDE.md).
#include <vector>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80194800.h"

class Class_80044144;
class Class_80192DE8;

struct Struct_80090868_Call {
    int unk0;
    Class_80044144* unk4;  // who calls
    Vec unk8;  // where to come
};

class Class_80090868 : public Class_80191558 {
public:
    Class_80090868();
    Class_80090868(Class_80192DE8* mgr);
    virtual void fn_801916B8();  // clears it

    void fn_8008F984(Class_80044144* ai);  // calls for help behind the player
    void fn_8008FDA0(Class_80044144* ai);  // and in front of them
    void fn_800901A0(Class_80044144* ai, const Struct_80090868_Call& call);
    bool fn_80090844();  // empty
    void fn_8009085C();  // rewinds the reading position
    Struct_80090868_Call* fn_80090930();  // the next call
    void fn_800909A0();  // removes the current one
    Struct_80090868_Call* fn_80090A30();  // the current one

    std::vector<Struct_80090868_Call> unk18;
    Struct_80090868_Call* unk28;  // the reading position (unk18.end(): none)
};

#endif
