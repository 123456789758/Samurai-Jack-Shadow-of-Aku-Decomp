#ifndef JACKMAIN_UNK_8006EC50_H
#define JACKMAIN_UNK_8006EC50_H
// Damage zones (jackmain/unk_8006EC50.cpp): an effect that hits the characters inside it, made with
// Class_8006F59C::fn_8006F780 and started with fn_8006EC50. All names are placeholders (see
// CLAUDE.md).
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_80107BB0.h"

class Class_800683D4;

// Where a zone is: a point and its cell
struct Struct_8006F56C {
    Vec unk0;
    int unkC;  // cell (0xFFFF: none)
};

class Class_8006F59C : public Class_800FDA70, public Class_80191558 {
public:
    Class_8006F59C(const char* fx, const Struct_8006F56C* where, const Mat& m, Class_800683D4* from, float kind,
                   float amount, int flat, float height, float inner);
    virtual ~Class_8006F59C();
    virtual void fn_801916B8();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF4(const float* v);
    void fn_8006EC50();  // starts it
    void fn_8006F56C(const Struct_8006F56C& where);
    Struct_8006F56C* fn_8006F594();
    static Class_8006F59C* fn_8006F780(const char* fx, const Struct_8006F56C* where, Class_800683D4* from,
                                       int flat, const Mat& m, float kind, float amount, float height,
                                       float inner);
    static void fn_8006F8F8(Class_8006F59C* z);

    Struct_8006F56C unk20;
    Mat unk30;
    Class_800683D4* unk70;  // whose it is
    float unk74;  // the kind of hit
    float unk78;  // how much it hurts
    int unk7C;    // it only hits within a slab
    float unk80;  // the slab's half height
    float unk84;  // how far inside the edge it stops hitting
    float unk88;  // radius
    const char* unk8C;  // its effect
    Class_800FE1A0 unk90;
};

#endif
