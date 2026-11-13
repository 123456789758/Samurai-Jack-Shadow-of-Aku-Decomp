#ifndef JACKMAIN_UNK_800BF880_H
#define JACKMAIN_UNK_800BF880_H
// The powerup types (jackmain/unk_800BF880.cpp): read from the Lua table powerup.type, each with a
// behaviour found by name. All names are placeholders (see CLAUDE.md).

struct Struct_800BFB80;
typedef int (*Struct_800BFB80_Fn)(Struct_800BFB80* t, void* arg);  // a behaviour

// A powerup type
struct Struct_800BFB80 {
    Struct_800BFB80();  // adds itself to the list of types

    const char* unk0;  // name
    const char* unk4;  // icon
    const char* unk8;  // icon3d
    const char* unkC;  // effect
    int unk10;  // duration
    Struct_800BFB80_Fn unk14;  // behavior
};

void fn_800BF988(const char* name, Struct_800BFB80_Fn f);  // registers a behaviour
void fn_800BFD00();  // reads the types
Struct_800BFB80* fn_800C1258(const char* name);  // a type by name (case-insensitive)
int fn_800C12D8();  // how many there are
Struct_800BFB80* fn_800C12F4(int i);

#endif
