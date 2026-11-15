#ifndef JACKMAIN_UNK_8008DA04_H
#define JACKMAIN_UNK_8008DA04_H
#pragma interface
// The lock-on reticle (jackmain/unk_8008DA04.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_800FDB24.h"
#include "elem/unk_801960B8_list.h"
#include "jackmain/unk_80065CA8.h"

class Class_8008DA04 : public Class_800FDA70, public Class_80191558 {
public:
    Class_8008DA04(Class_800683D4* c);
    ~Class_8008DA04();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_801916B8();
    void fn_8008E2C0();  // moves the reticle
    void fn_8008E890(Class_800683D4* t);  // targets t
    void fn_8008EA30();  // looks for a target
    void fn_8008F2B4()  // forgets the targets
    {
        unk30.fn_801960B8_inline4();
        unk38.fn_801960B8_inline4();
        unk40.fn_801960B8_inline4();
    }
    void fn_8008F3DC(int mode)
    {
        if (unk58 != mode) {
            unk58 = mode;
            fn_8008F2B4();
        }
    }
    void fn_8008F514(float r)
    {
        if (unk5C != r) {
            unk5C = r;
            fn_8008F2B4();
        }
    }
    void fn_8008F64C(float yaw, float pitch)
    {
        if (unk24 != yaw || unk20 != pitch) {
            unk24 = yaw;
            unk20 = pitch;
            fn_8008F2B4();
        }
    }
    void fn_8008F794(int frames);
    void fn_8008F79C(const Quat& q);
    Class_800683D4* fn_8008F7C4();
    void fn_8008F7DC(const Vec& v);
    Vec fn_8008F7FC();
    Vec fn_8008F820();
    void fn_8008F844();  // shows it
    void fn_8008F850();  // hides it
    int fn_8008F898();  // counts a frame: nonzero when it's time to look again
    int fn_8008F8D0();  // whether it has a target
    void fn_8008F8F8();  // turns it on
    void fn_8008F904();  // turns it off

    float unk20;  // the largest pitch difference to a target
    float unk24;  // the largest heading difference
    Class_801960B8_Ref<Class_800683D4> unk28;  // the character
    Class_801960B8_Ref<Class_800683D4> unk30;  // the nearest target
    Class_801960B8_Ref<Class_800683D4> unk38;  // the target closest to the heading
    Class_801960B8_Ref<Class_800683D4> unk40;  // the target
    Class_800FE1A0 unk48;  // the reticle
    int unk54;  // on
    int unk58;  // mode: 0 nearest, 1 heading, 2 both
    float unk5C;  // range
    int unk60;  // frames since it last looked
    int unk64;  // frames between looks
    int unk68;  // hidden
    Vec unk6C;
    Quat unk78;  // the heading
    Vec unk88;  // the reticle's position
};

extern Class_8008DA04* lbl_803BEB9C;  // the player's (jackmain/unk_800A4E94.cpp)

#endif
