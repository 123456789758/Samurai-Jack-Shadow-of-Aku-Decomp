#ifndef ELEM_MUD_UNK_80107F98_H
#define ELEM_MUD_UNK_80107F98_H
// An effect attached to a parent object (at one of its bones) or placed in the world
// (elem/mud/unk_80107F98.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_800FDB24.h"

// A place in the world
struct Struct_80107F98 {
    Vec unk0;
    unsigned long unkC;  // the cell
};

// A point and the cell it is in (a bone's position, elem/mud/unk_80107F98.cpp)
struct Struct_801084EC_At {
    Struct_801084EC_At() : unk0(0.0f, 0.0f, 0.0f), unkC(-1) {}

    Vec unk0;
    unsigned long unkC;  // the cell
};

// A link to a parent object (its list of children is at its start)
class Class_801089B0_Link : public Class_801960B8_Child {
public:
    ~Class_801089B0_Link()
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
    }
    Class_800FDA70* fn_801089B0_inline() { return (Class_800FDA70*)unk0; }
    void fn_801089B0_inline2(Class_800FDA70* p)  // moves it to a parent's list (or to none)
    {
        Class_801960B8* list = p ? &p->unk0 : 0;
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
        if (list) {
            unk0 = list;
            unk4 = list->unk0;
            list->unk0 = this;
        } else {
            unk4 = 0;
            unk0 = 0;
        }
    }
};

class Class_801089B0 : public Class_800FDA70 {
public:
    Class_801089B0();
    virtual void fn_800FDAEC(Mat& m);
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual int fn_800FDAD4(const char* name);
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);
    virtual ~Class_801089B0();

    void fn_80107F98(const char* name, const Struct_80107F98* at, unsigned long flags);
    void fn_80108190(const char* name, Class_800FDA70* parent, const char* bone, unsigned long flags);
    Struct_801084EC_At fn_801084EC(const char* name);
    bool fn_80108944();
    Class_80156C58* fn_80108968();
    Class_80110DEC* fn_8010898C(const char* name);
    void fn_80108A08(float x, float y, float z);
    void fn_80108A54();
    void fn_80108B4C();

    Class_800FE1A0 unk8;
    Class_801089B0_Link unk14;
    int unk1C;            // the parent's bone
    Struct_800FB90C unk20;  // its cell
};

#endif
