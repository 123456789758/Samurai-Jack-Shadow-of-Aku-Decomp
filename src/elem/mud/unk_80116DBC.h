#ifndef ELEM_MUD_UNK_80116DBC_H
#define ELEM_MUD_UNK_80116DBC_H
#pragma interface
// The engine's node types (elem/mud/unk_80116DBC.cpp implements this header, so it emits all
// the inline functions, in this order): transforms, lod, maths, lights, sequencers, cameras, the
// particle system and its component nodes, game state and the rest. elem/mud/unk_801055C0.cpp
// registers them by type name. The node names in comments are the registered ones; all other
// names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_8009FC00.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/circular.h"

class Class_801201F0;  // a particle component (elem/mud/unk_8011FDF4.h)
struct Struct_8011E688_Ctx;

// The context a transform's expressions read (the node's own matrix, its parent's, the camera's
// and the player's)
class Class_8011BA24_Base {
public:
    virtual void fn_8011BEBC(Mat& out) = 0;  // the world matrix
    virtual void fn_8011BF4C(Vec& out) = 0;  // the parent's position
    virtual void fn_8011BFD0(Vec& out) = 0;  // the camera's position
    virtual void fn_8011C05C(Quat& out) = 0;  // the camera's rotation
    virtual void fn_8011C0FC(Vec& out) = 0;  // the player's position
    virtual void fn_8011C184(Quat& out) = 0;  // the player's rotation
    virtual ~Class_8011BA24_Base() {}
};

// A transform node ("transform"): a node that follows a transform and is one
class Class_8011BA24 : public Class_801109DC, public Class_8011BA24_Base {
public:
    void fn_8011B494() {}
    Class_8011BA24();
    virtual ~Class_8011BA24() {}  // NON-MATCHING: first draft (its vtable stores, and the joint's and lod's, come out in another order)
    Mat* fn_8011B4E0() { return &unk80; }
    const Mat& fn_8011B4E8() { return fn_800FD588(); }
    virtual Class_801109DC* fn_801109DC() { return this; }
    const char* fn_8011B50C() { return fn_80110E50(); }
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual int fn_801109C4();
    virtual void fn_v23(void* out);
    virtual Vec fn_800FD474() const;
    virtual int fn_800FD490();
    virtual void fn_8011BEBC(Mat& out);
    virtual void fn_8011BF4C(Vec& out);
    virtual void fn_8011BFD0(Vec& out);
    virtual void fn_8011C05C(Quat& out);
    virtual void fn_8011C0FC(Vec& out);
    virtual void fn_8011C184(Quat& out);

    int fn_8011BB8C();  // whether its type has flag 0x52
    void fn_80116EF4(Struct_8011E688_Ctx* out);  // saves its state
    void fn_80117044(const Struct_8011E688_Ctx* in);  // restores it
    void fn_8011BBA8(const Mat& m);  // sets its local matrix
    void fn_8011BC98(const Mat& m);  // sets it, absolute
    void fn_8011BD8C();  // updates its transform

    int unk74;  // its local matrix is set
    int unk78;  // its position, rotation or scale has inputs
    int unk7C;  // absolute
    Mat unk80;  // its local matrix
};

// A joint ("joint")
class Class_8011B508 : public Class_8011BA24 {
public:
    virtual void fn_v06(unsigned long flags);
    virtual void fn_v23(void* out);
};

// A level of detail switch ("lod")
class Class_8011C298 : public Class_8011BA24 {
public:
    Class_8011C298();
    virtual int fn_801109E4() { return (int)this; }
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    Vec unkC0;
    float unkCC;  // the current level
    float unkD0;  // the last distance
};

// A combiner ("combiner")
class Class_8011B5C0 : public Class_80110DEC {
public:
    virtual void fn_v06(unsigned long flags);
};

// A maths node ("mathNode")
class Class_80117588 : public Class_80110DEC {
public:
    virtual void fn_v06(unsigned long flags);
};

// An audio bus manipulator ("audioBusManipulator")
class Class_80117658 : public Class_80110DEC {
public:
    virtual void fn_v06(unsigned long flags);
};

// Class_8011B670's handle on a shared variable (elem/mud/unk_80140190.cpp's)
class Class_8011B670_Base {
public:
    virtual void fn_8011C580() = 0;  // the variable changed
    virtual void fn_8011C5AC() = 0;  // the variable is gone
};

struct Struct_80141108;  // a shared variable

// A latch ("latch"): follows a shared variable
class Class_8011B670 : public Class_80110DEC, public Class_8011B670_Base {
public:
    Class_8011B670() : unk20(0) {}
    virtual int fn_80110A14() { return (int)this; }
    Struct_80141108* fn_8011B674() { return unk20; }
    virtual ~Class_8011B670();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_8011C580();
    virtual void fn_8011C5AC();

    Struct_80141108* unk20;
};

struct Struct_8015EF9C;  // a light (elem/unk_8015E9F8.cpp)

// A light ("light")
class Class_8011C5E8 : public Class_8009FC00 {
public:
    Struct_8015EF9C* fn_8011B67C() { return unk24; }
    virtual int fn_801109F4() { return (int)this; }
    Class_8011C5E8();
    virtual ~Class_8011C5E8();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    Struct_8015EF9C* unk24;
};

// An audio channel of the shader node (elem/mud/audioducking.cpp)
class Class_800F05D8 {
public:
    Class_800F05D8(void* handle = 0);
    ~Class_800F05D8();
    void fn_800F0654(void* handle);
    void fn_800F06C8(float v);
    void fn_800F0730(float v);

    char unk0[0xC];
};

// The audio shader ("shader")
class Class_8011B688 : public Class_80110DEC {
public:
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    Class_800F05D8 unk1C[5];
};

class Class_800F5DFC;  // a camera (game/unk_800F0728.cpp)

// A camera ("camera")
class Class_8011C8F8 : public Class_8009FC00 {
public:
    virtual int fn_80110A34() { return (int)this; }
    Class_8011C8F8();
    virtual ~Class_8011C8F8();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_801109C0(const void* arg);

    Class_800F5DFC* unk24;
};

// A sound effect ("sndfx")
class Class_801183AC : public Class_80110DEC {
public:
    virtual int fn_80110A1C() { return (int)this; }
    virtual void fn_v06(unsigned long flags);
};

// A damper ("damper")
class Class_80118558 : public Class_80110DEC {
public:
    virtual void fn_v06(unsigned long flags);
};

// A node with a particle component
class Class_8011B738 : public Class_8009FC00 {
public:
    Class_801201F0* fn_8011B758() { return fn_v23(); }
    virtual Class_801201F0* fn_v23() = 0;
};

// The player's start ("playerLocation")
class Class_80119924 : public Class_8009FC00 {
public:
    Class_80119924() : unk24(0) {}
    virtual int fn_80110A24() { return (int)this; }
    const char* fn_8011B7F4() { return fn_80110E50(); }
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_v23();  // puts the player there

    int unk24;  // frames until it does
};

// A level switch ("levelSwitch")
class Class_80119CA0 : public Class_80110DEC {
public:
    Class_80119CA0() : unk1C(0) {}
    virtual void fn_v06(unsigned long flags);

    void fn_80119DF0();  // switches
    const char* fn_8011DB90();
    const char* fn_8011DBB4();
    const char* fn_8011DBD8();

    int unk1C;  // frames until it does
};

// A random number ("randomNumber")
class Class_80119F28 : public Class_80110DEC {
public:
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    float unk1C;  // the next value
    float unk20;  // the last one
    float unk24;  // the time since it changed
};

// A weighted blend ("blendWeighted")
class Class_8011DBFC : public Class_80110DEC {
public:
    Class_8011DBFC();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    int unk1C;  // number of inputs
};

// A save control ("gameSaveControl")
struct Struct_8011B8E0 {
    unsigned short unk0;
};

class Class_8011DCC8 : public Class_8009FC00 {
public:
    char* fn_8011B8D8() { return unk26; }
    Struct_8011B8E0 fn_8011B8E0() const
    {
        Struct_8011B8E0 id;
        id.unk0 = unk24;
        return id;
    }
    virtual int fn_80110A2C() { return (int)this; }
    Class_8011DCC8();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    unsigned short unk24;
    char unk26[0x52];  // the level name
    int unk78;
};

// Class_8011DDA0's handle on its shared variables
class Class_8011DDA0_Base {
public:
    virtual void fn_8011DF9C() = 0;
    virtual void fn_8011DFE0() = 0;
};

// The game state ("gameState"): ten shared variables
class Class_8011DDA0 : public Class_80110DEC, public Class_8011DDA0_Base {
public:
    virtual int fn_80110A0C() { return (int)this; }
    Class_8011DDA0();
    virtual ~Class_8011DDA0();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_8011DF9C();
    virtual void fn_8011DFE0();

    Struct_80141108* fn_8011E03C(unsigned long i);

    Struct_80141108* unk20[10];
};

// A point transformed by its node ("transformPoint")
class Class_8011A384 : public Class_8009FC00 {
public:
    virtual void fn_v06(unsigned long flags);
};

// Rumble ("rumble")
class Class_80190C40 {  // elem/bent/unk_8018F7D0.cpp
public:
    Class_80190C40();
    ~Class_80190C40();
    void fn_80190C88(float a, float b);
    void fn_80190CB4(float a, float b);
    void fn_80190CE0(float a, float b, const Vec& p);
    void fn_80190D34();

    char unk0[0x28];
};

class Class_8011A410 : public Class_8009FC00 {
public:
    virtual void fn_v06(unsigned long flags);

    Class_80190C40 unk24;
};

// A puppet master ("puppetMaster"): on the sim's list while it is on
class Class_8011B95C : public Class_8009FC00 {
public:
    virtual void fn_v06(unsigned long flags);

    Class_80182020 unk24;
    Vec unk2C;  // its position
};

// A point through a matrix
inline Vec fn_8011B99C(const Mat& m, const Vec& p)
{
    Vec r;
    fn_80195C18(m, p, r);
    return r;
}

#endif
