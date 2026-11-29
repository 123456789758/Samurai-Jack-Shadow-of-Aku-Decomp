#ifndef ELEM_UNK_80147104_H
#define ELEM_UNK_80147104_H
// What the "Super-Deluxe Character Preview Tool" (elem/unk_80147104.cpp) works on. All names are
// placeholders (see CLAUDE.md).
#include <map>
#include <set>
#include "elem/unk_8008D2AC.h"

class Class_8012FCD0;  // an animated model (elem/mud/unk_8012E958.cpp)

typedef void (*Func_80147104)(void* data);

struct Struct_80147104_Name {
    char unk0[0x40];
};

struct Struct_80147104_Name2 {
    char unk0[0x40];
};

// The two maps have no constructors of their own: their synthesized ones are out of line
class Class_80148264 : public std::map<int, Struct_80147104_Name> {
};

class Class_801482CC : public std::map<int, Struct_80147104_Name2> {
};

struct Struct_80147104 {
    Struct_80147104(Class_8012FCD0* model);

    Class_8012FCD0* unk0;
    Func_80147104 unk4;  // called when something changed
    void* unk8;
    Class_80148264 unkC;  // models by id
    Class_801482CC unk1C;  // attachment points
    int unk2C;          // the attachment model, or -1
    Class_8008D2AC<0x40> unk30;  // the attachment point
    std::set<int> unk70;  // the channels that are targets
};

#endif
