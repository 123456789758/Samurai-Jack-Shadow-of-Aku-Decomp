#ifndef JACKMAIN_UNK_800C1388_H
#define JACKMAIN_UNK_800C1388_H
// Projectiles (jackmain/unk_800C1388.cpp). All names are placeholders (see CLAUDE.md).
#include "jackmain/unk_80065CA8.h"

struct Struct_80149624_Hit;

// A projectile's description
struct Struct_800C2FE0 {
    const char* unk0;  // its effect
    const char* unk4;  // its effect when it hits a target
    const char* unk8;  // its blast when it hits a wall
    const char* unkC;  // its blast when it lands on the floor
    const char* unk10;
    int unk14;
    float unk18;  // damage
    float unk1C;  // the hit's force
    int unk20;  // knocks the player down
    const char* unk24;  // its kind ("star", "arrow", ...)
    int unk28;  // tells the player about the hit (message 0x2B)
};

// A point with the cell it is in
struct Struct_800C1388_At {
    Vec unk0;
    unsigned long unkC;  // the cell
};

// A projectile in flight: a transform node (its effect is attached to it) and a task
class Class_800C1388 : public Class_800FDA70, public Class_80191558 {
public:
    Class_800C1388(const Struct_800C2FE0* desc, Class_800683D4* owner, const Struct_800C1388_At* at,
                   const Vec* v, const Vec* a, int b, float r);
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual int fn_800C1C2C(Struct_80149624_Hit* hit);  // it hit something; nonzero: it is gone
    virtual void fn_800C317C();  // it timed out
    virtual void fn_801916B8();

    Class_800683D4* fn_800C2E10() const { return unk4C.operator->(); }  // who fired it
    Class_800683D4* fn_800C2E28() const { return unk8C.operator->(); }  // what it homes in on
    int fn_800C2E40() const { return unkA0; }
    Class_800FE1A0* fn_800C2E48() { return &unk54; }
    void fn_800C2E50(const Struct_800C1388_At& p) { unk60 = p; }
    void fn_800C2E78(const Vec& v) { unk70 = v; }
    void fn_800C2E98(const Vec& a) { unk7C = a; }
    Struct_800C1388_At* fn_800C2EB8() { return &unk60; }
    Vec* fn_800C2EC0() { return &unk70; }
    Vec* fn_800C2EC8() { return &unk7C; }
    void fn_800C2ED0(float s) { unkB4 = s; }
    void fn_800C2ED8(int a) { unkB8 = a; }
    int fn_800C2EE0() const { return unk88; }
    int fn_800C2EE8() const { return unkA8; }
    virtual ~Class_800C1388() {}

    void fn_800C1644(const char* fx, unsigned long flags, int frames);  // starts it
    int fn_800C17CC(float r);  // looks for a target within r
    void fn_800C19DC();  // turns towards the target
    void fn_800C2528(const Vec& n);  // its blast against a wall
    void fn_800C2620();  // its hit effect
    void fn_800C2730();
    void fn_800C3050();  // stops its effect
    int fn_800C308C(Class_800683D4* c);  // homes in on that character
    void fn_800C31E0();  // its blast on the floor
    void fn_800C3278(Mat& m);  // its matrix
    void fn_800C3328();  // moves its effect
    void fn_800C33D8();  // deletes it

    Struct_800C2FE0 unk20;
    Class_801960B8_Ref<Class_800683D4> unk4C;  // who fired it
    Class_800FE1A0 unk54;  // its effect
    Struct_800C1388_At unk60;  // where it is
    Vec unk70;  // velocity
    Vec unk7C;  // acceleration
    int unk88;  // homing
    Class_801960B8_Ref<Class_800683D4> unk8C;  // what it homes in on
    Vec unk94;  // where that is
    int unkA0;  // times out
    float unkA4;  // how long it has left
    int unkA8;  // done
    int unkAC;
    float unkB0;  // radius
    float unkB4;  // how hard it shakes the camera when it hits
    int unkB8;  // hits things that aren't characters
};

// Fires a projectile (jackmain/unk_800C1388.cpp)
Class_800C1388* fn_800C2FE0(const Struct_800C2FE0* desc, Class_800683D4* owner,
                            const Struct_800C1388_At* at, const Vec* v, const Vec* a, int b, float r);

#endif
