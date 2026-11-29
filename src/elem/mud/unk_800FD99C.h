#ifndef ELEM_MUD_UNK_800FD99C_H
#define ELEM_MUD_UNK_800FD99C_H
#pragma interface
// An abstract class with a list of children (elem/mud/unk_800FD99C.cpp, which implements this
// header). The members before the destructor and the destructor are inline (derived destructors
// elsewhere inline it), the rest aren't (unk_80107F98.cpp calls fn_800FDADC). All names are
// placeholders (see CLAUDE.md).
#include "elem/unk_801960B8_list.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

class Class_80133938;

struct Struct_800FDADC {
    Mat unk0;
    Quat unk40;  // rotation
    Vec unk50;   // position
    float unk5C;  // radius
    Vec unk60;   // scale
    int unk6C;   // valid
    int unk70;
};

// Holds the children list: derived constructors store it before the vptr, so it belongs to a base
// (see CLAUDE.md)
class Class_800FDA70_Base {
public:
    Class_801960B8_List unk0;  // its children
};

class Class_800FDA70 : public Class_800FDA70_Base {
public:
    virtual void fn_800FDAEC(Mat& m);  // its matrix
    virtual void fn_v02(Class_80107BB0_Vec4& out) = 0;
    virtual void fn_800FDAF0(float* v);  // effect control values
    virtual void fn_800FDAF4(const float* v);  // sets the effect control values
    virtual int fn_800FDAD4(const char* name);  // a bone by name
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);  // a bone
    virtual int fn_800FDA70();
    virtual int fn_800FDA78();
    virtual void fn_800FDA80(Class_80133938* r);  // attaches a renderable
    virtual void fn_800FDA84(Class_80133938* r);  // detaches it
    virtual ~Class_800FDA70();
};

inline int Class_800FDA70::fn_800FDA70()
{
    return 0;
}

inline int Class_800FDA70::fn_800FDA78()
{
    return 0;
}

inline void Class_800FDA70::fn_800FDA80(Class_80133938* r)
{
}

inline void Class_800FDA70::fn_800FDA84(Class_80133938* r)
{
}

inline Class_800FDA70::~Class_800FDA70()
{
}

#endif
