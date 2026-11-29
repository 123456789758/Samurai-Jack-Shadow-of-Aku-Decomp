#ifndef JACKMAIN_UNK_80004D5C_H
#define JACKMAIN_UNK_80004D5C_H
// A character's movement controller (jackmain/unk_80004D5C.cpp). All names are placeholders (see
// CLAUDE.md).
#include "elem/unk_801960B8_list.h"
#include "elem/unk_80149624.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_80099B2C.h"

// A contact message (type 2)
struct Struct_80004D5C_Msg {
    Struct_80004D5C_Msg(Class_80149CAC* from, const Vec& p, const void* x)
        : unk0(2), unk4(from), unk8(p), unk14(x)
    {
    }

    int unk0;
    Class_80149CAC* unk4;
    Vec unk8;
    const void* unk14;
};

class Class_80004D5C : public Class_8006BB78, public Class_80191558 {
public:
    Class_80004D5C();
    virtual ~Class_80004D5C() {}
    virtual void fn_80006220(Class_800683D4* c, const Struct_8006C170* desc);  // sets the character
    virtual Class_80149CAC* fn_80006208();         // what it stands on

    void fn_8000610C(int a);
    int fn_80006114() const;
    Class_800683D4* fn_8000611C() const;
    Quat fn_80006124() const;
    Vec fn_8000616C() const;
    void* fn_80006194() const;
    void* fn_800061A0();
    float fn_800061AC() const;  // heading
    Struct_800683D4_Params* fn_800061F0() const;
    int fn_800061FC() const;
    float fn_80006278() const;  // time since the character was set
    void fn_800062BC();
    int fn_80006310(const Quat& rot, const Vec& v, int a, int b);
    void fn_80006350(Class_80149CAC* o, const Vec& p, int x);
    int fn_800063C4() const;
    void fn_80006428(int anim, int mode);
    void fn_8000644C(float speed);  // sets the animation's speed
    float fn_8000647C(float d, int anim) const;

    void fn_80004E38();  // snaps the character to the ground
    void fn_80005158(const Quat& rot);  // rides what it stands on
    void fn_80005318(const Quat& rot);
    int fn_80005404(float t, const Quat& rot, const Vec& v, int a, int b);  // moves the character
    void fn_8000593C(float t, float g, Struct_80099B2C* m, const Vec& pos, const Vec& v);
    int fn_80005A98(int anim, int keep);  // picks a variant of the animation

    Class_800683D4* unk28;  // the character
    Class_801960B8_Ref<Class_80149CAC> unk2C;  // what it stands on
    Vec unk34;  // where, on it
    Vec unk40;  // where, in the world
    Quat unk4C;  // its rotation
    Struct_80149624_Mat unk5C;
    Vec unk70;  // the ground's normal
    int unk7C;
    unsigned long unk80;  // when the character was set
};

#endif
