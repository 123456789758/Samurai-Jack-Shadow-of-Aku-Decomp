#ifndef JACKMAIN_UNK_80087C70_H
#define JACKMAIN_UNK_80087C70_H
// The HUD's health and honor meters (jackmain/unk_80087C70.cpp), made by the HUD of
// jackmain/ui.h. All names are placeholders (see CLAUDE.md).
#include "elem/mud/configtable.h"

// A picture of the HUD
struct Struct_80087C70 {
    Struct_80087C70& fn_80088494();  // clears it

    float unk0;  // x
    float unk4;  // y
    float unk8;  // width
    float unkC;  // height
    float unk10;  // length of its bar
    void* unk14;  // texture
};

class Class_80088214 {
public:
    Class_80088214(Class_800FBE84& t);
    virtual ~Class_80088214();
    void fn_80087E38(float t, const Struct_80087C70& p);  // draws a bar, t full
    void fn_80087F9C(const Struct_80087C70& p);  // draws the lights
    void fn_800880C0();  // draws it
    void fn_800884B8(const Struct_80087C70& p);  // draws a picture
    void fn_8008865C();
    void fn_80088660();
    int fn_80088664();
    void fn_8008866C();
    void fn_8008868C();  // draws the front

    Struct_80087C70 unk0;  // back
    Struct_80087C70 unk18;  // health bar
    Struct_80087C70 unk30;  // honor bar
    Struct_80087C70 unk48;  // front
    int unk60;  // origin
    int unk64;  // health bar length
    int unk68;  // honor bar length
    float unk6C;  // health: least
    float unk70;  // most
    float unk74;  // current
    float unk78;  // honor: least
    float unk7C;  // most
    float unk80;  // current
    float unk84;
    int unk88;
};

#endif
