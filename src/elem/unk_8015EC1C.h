#ifndef ELEM_UNK_8015EC1C_H
#define ELEM_UNK_8015EC1C_H
// Lights (elem/unk_8015EC1C.cpp): ambient, point and directional ones with a color, an attenuation
// and the radius they reach. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

class Class_8018D71C;

class Class_8015EC1C {
public:
    Class_8015EC1C();

    int unk0;  // 0 ambient, 1 point, 2 directional
    Class_80194800_Vec4 unk4;  // color
    Class_80194800_Vec unk14;  // position or direction
    Class_80194800_Vec unk20;  // attenuation: constant, linear, quadratic
    unsigned long unk2C;  // 1 on, 2 a hardware light, 0x10 negative, 0x20 changed
    int unk30;  // the attenuation's kind
    int unk34;  // id
    Class_80194800_Vec4 unk38;  // position, and the radius it reaches
};

Class_8015EC1C* fn_8015EF9C(int id, int hw);  // makes one (hw: it uses a hardware light)
void fn_8015ECBC(float r, Class_8015EC1C* l);  // sets the radius
void fn_8015EE88(Class_8015EC1C* l, const Class_80194800_Vec4& c);  // sets the color
void fn_8015F2A8(Class_8015EC1C* l);  // deletes it
void fn_8015F7D0(Class_8015EC1C* l, const Class_8018D71C& q);  // sets the direction from a rotation
float fn_8015F838(Class_8015EC1C* l, const Class_80194800_Vec& p);  // its intensity at p
float fn_8015F8B4(float d, Class_8015EC1C* l);  // its intensity at distance d
void fn_8015F8DC(Class_8015EC1C* l, int on);
void fn_8015F904(Class_8015EC1C* l, const Class_80194800_Vec& p);  // sets the position
void fn_8015F960(Class_8015EC1C* l, const Class_80194800_Vec& d);  // sets the direction
void fn_8015F998(Class_8015EC1C* l, int kind);  // sets the attenuation's kind
Class_8015EC1C* fn_8015F9A0(int id);  // a light by its id
Class_8015EC1C* fn_8015F9F8(int i);  // the i-th hardware light
int fn_8015FA5C();  // the number of lights
int fn_8015FA64();  // the number of hardware lights

#endif
