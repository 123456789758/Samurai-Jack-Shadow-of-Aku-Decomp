#ifndef ELEM_MUD_SHARED_H
#define ELEM_MUD_SHARED_H
// Named shared float variables with listeners (elem/mud/shared.cpp). All names are placeholders
// (see CLAUDE.md).

struct Struct_80140FD8_Link {
    Struct_80140FD8_Link* unk0;  // next
    Struct_80140FD8_Link* unk4;  // previous
    void* unk8;                  // listener
};

class Class_80140FD8 {
public:
    void fn_80140FD8();  // notifies the listeners
    void fn_80140FD8_inline(float v)
    {
        unk0 = v;
        if (unk8->unk0 != unk8) {
            fn_80140FD8();
        }
    }

    float unk0;
    int unk4;
    Struct_80140FD8_Link* unk8;  // listeners (circular list head)
};

Class_80140FD8* fn_80141108(const char* name);  // finds or creates a variable

#endif
