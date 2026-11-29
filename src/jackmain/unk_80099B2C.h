#ifndef JACKMAIN_UNK_80099B2C_H
#define JACKMAIN_UNK_80099B2C_H
// The mover: moves a character's capsule through the world (jackmain/unk_80099B2C.cpp). All
// names are placeholders (see CLAUDE.md).
#include "elem/unk_80149624.h"

// Not the character header: the mover's file has none of the character header's statics
// (the bone names, the node graph's "NULL") in its .rodata, so it didn't include it. Files that
// need both include the character header in front of this one.

// What the mover works on (jackmain/unk_80099B2C.cpp)
// It has no user constructor: every file that makes one emits a copy of the implicit one (calls
// go to jackmain/unk_80004D5C.cpp's, the first)
struct Struct_80099B2C {
    void fn_80099B2C();  // moves it

    Class_80149CAC* unk0;  // the character, as a sim object
    float unk4;  // radius
    float unk8;  // height
    float unkC;  // time
    Vec unk10;  // position
    Vec unk1C;  // velocity
    Vec unk28;
    int unk34;
    int unk38;
    Class_80149CAC* unk3C;  // what it stands on
    Vec unk40;  // where, in the world
    Vec unk4C;  // where, on it
    Vec unk58;  // the new position
    Vec unk64;  // the new velocity
    Struct_80149624_Mat unk70;
    Struct_80149624_Hit unk84;  // the hits below, beside and above it
    Struct_80149624_Hit unkD0;
    Struct_80149624_Hit unk11C;
    int unk168;
};

// What a surface is made of, by its material's name
int fn_8009A960(const Struct_80149624_Mat* s);  // grass
int fn_8009A9A4(const Struct_80149624_Mat* s);  // sand
int fn_8009A9E8(const Struct_80149624_Mat* s);  // water
int fn_8009AA2C(const Struct_80149624_Mat* s);  // lethal

#endif
