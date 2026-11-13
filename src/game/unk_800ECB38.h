#ifndef GAME_UNK_800ECB38_H
#define GAME_UNK_800ECB38_H
// A set of points registered by name (game/unk_800ECB38.cpp): the paths that the enemies'
// behaviours follow (the critter generators are ones). The behaviours' copy of this class is
// Class_800ECCE8 in jackmain/unk_8000E4D0.h. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

// A point and its cell
struct Struct_8009F438 {
    Vec unk0;
    int unkC;
};

class Class_800ECB38 {
public:
    virtual int fn_800A0164() = 0;  // how many
    virtual Struct_8009F438 fn_8009F438(int i) = 0;  // one
    virtual ~Class_800ECB38();
    void fn_800ECB38(const char* name);  // registers it under that name
    void fn_800ECC20();  // unregisters it
};

Class_800ECB38* fn_800ECCE8(const char* name);  // the one registered under that name

#endif
