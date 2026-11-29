#ifndef ELEM_MUD_UNK_801053E8_H
#define ELEM_MUD_UNK_801053E8_H
// A handle to a named shared float variable (elem/mud/unk_801053E8.cpp; its setter is in
// elem/mud/unk_80105550.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/mud/shared.h"

class Class_801053E8 {
public:
    Class_801053E8();
    Class_801053E8(const char* name);
    Class_801053E8(const char* name, float v);
    Class_801053E8(const Class_801053E8& o);  // never defined: it makes the handle BLKmode, so a
                                              // temporary's address is used directly at each call
    void fn_80105488(const char* name, float v);  // binds it if it isn't yet
    static void fn_801054EC(const char* name, float v);
    float fn_80105530();
    Class_801053E8& fn_80105550(float v);  // sets it, if it's bound

    Class_80140FD8* unk0;
};

#endif
