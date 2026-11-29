#ifndef ELEM_MUD_UNK_80119DF0_H
#define ELEM_MUD_UNK_80119DF0_H
// Where to start a level: three names (the level node's switch in elem/mud/unk_80116DBC.cpp and
// the front end's new games in jackmain/frontend.cpp fill one). All names are placeholders (see
// CLAUDE.md).

unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy

// A name buffer
struct Struct_80119DF0_Name {
    Struct_80119DF0_Name() { unk0[0] = 0; }
    void fn_80119DF0_inline2(const char* s)  // sets it
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[0x104];
};

struct Struct_80119DF0 {
    Struct_80119DF0_Name unk0;
    Struct_80119DF0_Name unk104;
    Struct_80119DF0_Name unk208;
};

#endif
