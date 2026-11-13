#ifndef ELEM_UNK_8014928C_H
#define ELEM_UNK_8014928C_H
// A simulated object that is drawn (elem/unk_8014928C.cpp): its renderable is a second base, at
// 0x90. All names are placeholders (see CLAUDE.md).
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"

class Class_8014A6C8 : public Class_80149CAC, public Class_80133938 {
public:
    virtual ~Class_8014A6C8();
    virtual void fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell);
    virtual const Class_80039DD0* fn_v19() { return (const Class_80039DD0*)Struct_80149CAC::unk0; }
};

#endif
