#ifndef GAME_UNK_800E7480_H
#define GAME_UNK_800E7480_H
// A screen picture (game/unk_800E7480.cpp): a texture drawn in a rectangle placed relative to a
// screen edge (its origin), kept in a list that fn_800E7750 draws. All names are placeholders (see
// CLAUDE.md).
#include <list>
#include "elem/bent/unk_80194800.h"
#include "jackmain/unk_80078F5C.h"

class Class_8013EA5C;
class Class_800FBE84;
class Class_800E7D00;

float fn_800E7840(float x, int origin);  // a HUD x position on the screen
float fn_800E7908(float y, int origin);  // a HUD y position on the screen

extern std::list<Class_800E7D00*> lbl_803BFFCC;  // the pictures shown

class Class_800E7D00 {
public:
    void fn_800E7CD8(float x, float y, Struct_80078F5C& p);  // moves it to p (x and y unused)
    Class_800E7D00(float x, float y, float w, float h, const char* name, int a);
    virtual ~Class_800E7D00();
    int fn_800E7DCC();  // shown
    void fn_800E7DF8(const char* name);  // shows another texture
    void fn_800E7E30(float x, float y);  // moves it
    void fn_800E7E3C(float x, float y);  // its centre
    void fn_800E7E48(float w, float h);  // resizes it
    void fn_800E7E54();  // draws it
    Class_800E7D00(Class_800FBE84& t);  // from a config table
    void fn_800E7654();  // shows it
    void fn_800E76D4();  // hides it

    void* unk0;  // texture
    std::list<Class_800E7D00*>::iterator unk4;  // where it is in the list
    float unk8;  // x
    float unkC;  // y
    float unk10;  // width
    float unk14;  // height
    float unk18;  // centre
    float unk1C;
    int unk20;  // origin: 1 left, 2 right (low bits); 0x10 bottom, 0x20 top
};

// A bigger picture (0x38 bytes): a picture and its size, without a vtable of its own
// (jackmain/ui.cpp's icons)
struct Struct_800E7D00_Icon {
    Struct_800E7D00_Icon(float x, float y, float w, float h, const char* name, int a) : unk0(x, y, w, h, name, a)
    {
        unk28 = w;
        unk2C = h;
        unk30 = 0;
        unk34 = 0.0f;
    }

    Class_800E7D00 unk0;  // the picture
    float unk28;
    float unk2C;
    int unk30;
    float unk34;
};

void fn_800E7750();  // draws them

#endif
