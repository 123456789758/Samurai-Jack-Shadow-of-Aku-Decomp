#ifndef ELEM_MUD_UNK_800FD99C_H
#define ELEM_MUD_UNK_800FD99C_H
// An abstract class with a list of children (elem/mud/unk_800FD99C.cpp). All names are
// placeholders (see CLAUDE.md).
#include "elem/unk_801960B8_list.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/bent/unk_80194800.h"

struct Struct_800FDADC {
    Mat unk0;
    char unk40[0x2C];
    int unk6C;
    int unk70;
};

class Class_800FDA70 : public Class_801960B8_List {
public:
    virtual void fn_800FDAEC(Mat& m);  // its matrix
    virtual void fn_v02(Class_80107BB0_Vec4& out) = 0;
    virtual void fn_800FDAF0(float* v);  // effect control values
    virtual void fn_800FDAF4(const float* v);  // sets the effect control values
    virtual int fn_800FDAD4(const char* name);  // a bone by name
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);  // a bone
    virtual int fn_800FDA70();
    virtual int fn_800FDA78();
    virtual void fn_800FDA80();
    virtual void fn_800FDA84();
    virtual ~Class_800FDA70();
};

#endif
