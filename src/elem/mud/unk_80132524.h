#ifndef ELEM_MUD_UNK_80132524_H
#define ELEM_MUD_UNK_80132524_H
#pragma interface
// Something the renderer draws (elem/mud/unk_80132524.cpp): it knows the cells it is in and the
// lights that reach it. All names are placeholders (see CLAUDE.md).
#include <vector>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/mud/unk_80107BB0.h"

class Class_80133938;

// A light
struct Struct_80132764_Light {
    char unk0[0x14];
    Vec unk14;  // position
    char unk20[0xC];
    unsigned long unk2C;  // flags: 1 on, 4 not on renderables, 8 not on reflections
    char unk30[0x8];
    Vec unk38;  // the sphere it reaches
    float unk44;
};

// A shadow (elem/mud/unk_8013864C.h): renderables keep the shadows that fall on them
class Class_80139D7C;

// A cell of the cell graph, with its shadows and lights
#include "elem/mud/unk_800F9224.h"

class Class_80133938 {
public:
    Class_80133938();
    virtual ~Class_80133938();
    Class_80107BB0_Vec<Class_80139D7C*, 10>* fn_80133720() { return &unk8; }
    void fn_80133728(int id) { unk0 = id; }
    int fn_80133730() { return unk0; }
    int fn_80133738() { return unk70; }
    void fn_80133740(int a) { unk70 = a; }
    int fn_80133748()
    {
        if (unk78_r & 0x1000000) {
            return 1;
        }
        return 0;
    }
    void fn_80133760(int on)
    {
        if (on) {
            unk78_r |= 0x1000000;
        } else {
            unk78_r &= ~0x1000000;
        }
    }
    void fn_80133788() { unk78_r |= 2; }
    void fn_80133798() { unk78_r &= ~2; }
    void fn_801337A8(float f)
    {
        if (unk74_r != f) {
            unk74_r = f;
            unk78_r |= 2;
        }
    }
    float fn_801337C8() { return unk74_r; }
    void fn_801337D0() { unk7C_r = *fn_v19(); }  // takes in the bounds
    const Class_80039DD0* fn_80133844() { return &unk7C_r; }
    virtual float fn_8013384C() { return 3.4028235e38f; }
    virtual int fn_80133858(Struct_80132914_Zone**& zones) { return 0; }  // the zones it is in
    virtual void fn_80133860(float f) {}
    virtual void fn_80133864(float f) {}
    virtual int fn_80133868(Class_80133938* o) { return 0; }
    unsigned long fn_80133870() { return unk78_r; }
    unsigned long fn_80133878()
    {
        unsigned long f = unk78_r;
        unk78_r = f & ~0x10000;
        return f & 0x10000;
    }
    void fn_80133890() { unk78_r |= 0x10000; }
    virtual Struct_80132764_Light** fn_801338A0() { return unk3C; }
    virtual int fn_801338A8() { return unk38; }
    void fn_801338B0() { unk38 = 0; }
    virtual Quat fn_8014A354() const;  // its rotation (fn_80133BC4; the sim objects have it too)
    virtual int fn_801338BC() { return 0; }
    virtual int fn_801338C4() { return 0; }
    virtual int fn_801338CC() { return 1; }
    virtual float fn_801338D4() { return 0.0f; }
    virtual int fn_801338E0() { return -1; }
    virtual void fn_801338E8(const float* view) {}  // picks the detail level
    virtual void fn_801338EC(int what, const void* arg) { fn_80133920(what, arg); }
    virtual void fn_80133920(int what, const void* arg) {}
    virtual void fn_80133924(int what, void* arg) {}
    virtual const Class_80039DD0* fn_v19() = 0;  // its bounds
    virtual void fn_80132DD8(Struct_80132914_Zone** zones);  // gathers the lights
    virtual int fn_80133928() { return 0; }  // a reflection
    virtual int fn_80133930() { return 0; }  // receives shadows

    void fn_80132764(Struct_80132764_Light* l);  // adds a light
    void fn_80132914(Struct_80132914_Zone** zones);  // finds the shadows on it
    void fn_80132D34(Class_80139D7C* c);  // leaves a shadow
    void fn_801339AC(Struct_80132764_Light* l);  // removes a light
    void fn_80133A0C(Class_80139D7C* c);  // enters a shadow
    void fn_80133AB8(Struct_80132764_Light* l, const Vec& p, int first, int max, float* w);

    int unk0;  // id
    int unk4;
    Class_80107BB0_Vec<Class_80139D7C*, 10> unk8;  // the shadows on it
    int unk34;
    int unk38;  // lights
    Struct_80132764_Light* unk3C[5];
    Class_80107BB0_Vec<Struct_80132764_Light*, 6> unk50;
    int unk6C;
    int unk70;
    float unk74_r;
    unsigned long unk78_r;  // flags: 2 changed
    Class_80039DD0 unk7C_r;  // bounds
};

#endif
