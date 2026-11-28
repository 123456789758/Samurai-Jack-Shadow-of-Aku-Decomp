#ifndef ELEM_MUD_SHARED_H
#define ELEM_MUD_SHARED_H
// Named shared float variables with listeners (elem/mud/shared.cpp). All names are placeholders
// (see CLAUDE.md).
#include <list>

class Class_80140F24;  // a listener

class Class_80140FD8 {
public:
    Class_80140FD8();
    void fn_80140FD8();  // notifies the listeners
    void fn_80140FD8_inline(float v)
    {
        unk0 = v;
        if (!unk4.empty()) {
            fn_80140FD8();
        }
    }

    float unk0;
    std::list<Class_80140F24*> unk4;  // listeners
};

Class_80140FD8* fn_80141108(const char* name);  // finds or creates a variable

#endif
