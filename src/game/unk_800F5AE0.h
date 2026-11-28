#ifndef GAME_UNK_800F5AE0_H
#define GAME_UNK_800F5AE0_H
// The cameras (game/unk_800F54D0.cpp): the base camera, a sim object with a position, a rotation
// and a field of view that goes on the sim's camera stack when started, and the level's camera
// node camera, which can turn to look at the player. All names are placeholders (see CLAUDE.md).
#include <math.h>
#include "elem/unk_80149CAC.h"
#include "elem/unk_8014B978.h"

struct Struct_800FB90C;

// The near plane's half width for half a field of view (in radians; callers convert the degrees)
inline float fn_800F5AE0_inline(const Struct_8014BD20& s, float a)  // s: the screen's aspect ratio
{
    return fn_80194800_inline6(s.unk0 * s.unk0 + s.unk4 * s.unk4) * 0.11f * tanf(a);
}

// A camera
class Class_800F5AE0 : public Class_80149CAC {
public:
    Class_800F5AE0();
    virtual ~Class_800F5AE0() { fn_800F5D40(); }
    virtual Vec fn_8014A2F0() const { return unk90; }
    virtual int fn_8014A3B4() = 0;  // what it looks at
    virtual float fn_800F5BF0();    // field of view
    virtual Vec fn_800F59E4() { return unk90; }  // where it is
    virtual Quat fn_8014A354() const { return unk9C; }
    virtual void fn_800F5A34(const Quat& rot) { unk9C = rot; }  // turns to it
    virtual void fn_8006F964(float dt) = 0;  // update
    virtual int fn_800704B4() = 0;
    virtual int fn_800F5A5C() { return 0; }
    virtual int fn_800704BC() = 0;
    virtual void fn_800F5BF8(Vec& pos, Quat& rot);  // where sounds are heard from
    virtual void fn_800F5A64() {}
    virtual void fn_800F5CEC();  // goes on the camera stack
    virtual void fn_800F5D40();  // comes off it
    int fn_800F5A68() { return unkB0; }  // on the camera stack

    void fn_800F54D0();  // its bounds
    void fn_800F5B70(const Vec& p, const Quat& rot, Struct_80132914_Zone* cell);  // places it
    void fn_800F5DA0(int on);  // starts or stops it

    Vec unk90;  // position
    Quat unk9C;  // rotation
    float unkAC;  // field of view
    int unkB0;  // on the camera stack
    char unkB4[0x4];
};

// A camera node's camera
class Class_800F5DFC : public Class_800F5AE0 {
public:
    Class_800F5DFC(int a);
    void fn_800F5AB8(float fov) { unkAC = fov; }
    void fn_800F5AC0(int a) { unkB8 = a; }
    void fn_800F5AC8(int a) { unkBC = a; }
    virtual int fn_800704B4() { return 0; }
    virtual int fn_800704BC() { return unkB8; }
    virtual int fn_8014A3B4();
    virtual void fn_8006F964(float dt);

    void fn_800F5EAC(const Struct_800FB90C& cell);  // moves it to a cell
    void fn_800F5F1C(const Vec& p, const Quat& rot);  // moves it

    int unkB8;
    int unkBC;  // it looks at the player
    int unkC0;  // it keeps its cell when moved
    char unkC4[0x4];  // the original's size is 0xC8 (see Class_80149CAC)
};

#endif
