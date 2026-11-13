#ifndef GAME_UNK_800E7FA8_H
#define GAME_UNK_800E7FA8_H
// A character's gun (game/unk_800E7FA8.cpp): a task with the gun's model attached to the
// character's "m_gun" bone, its muzzle and charge effects, and a timer between shots. Its type
// (Struct_800E8328_Params) is looked up by name; the type's factory makes it. All names are
// placeholders (see CLAUDE.md).
#include <memory>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80194800.h"
#include "elem/unk_801960B8_list.h"
#include "jackmain/unk_800DFF98.h"
#include "jackmain/unk_80065CA8.h"

class Class_801089B0;
class Class_800C1388;
class Class_800E8328;
struct Struct_800C1388_At;

// A gun type: an entry of the Lua table "weapon.type" (game/unk_800E9838.cpp), keys in comments
struct Struct_800E8328_Params {
    Struct_800E8328_Params();  // adds itself to the list of types

    const char* unk0;  // its name
    const char* unk4;  // iconTexture
    const char* unk8;  // body: its model
    const char* unkC;  // ammo: the projectile's effect
    const char* unk10;  // wallhit
    const char* unk14;  // groundhit
    const char* unk18;  // targethit
    const char* unk1C;  // deflecthit
    const char* unk20;  // muzzle
    const char* unk24;  // charge
    const char* unk28;  // nature
    int unk2C;  // carouselIndex
    float unk30;  // speed
    float unk34;  // with gravity: its time of flight
    float unk38;  // range
    float unk3C;  // radius
    float unk40;  // knockback
    int unk44;  // damage (0: the species')
    int unk48;  // refireDelay (frames)
    int unk4C;  // gravity
    int unk50;  // unblockable
    int unk54;  // stun
    Class_800E8328* (*unk58)(Struct_800E8328_Params* p, Class_800683D4* c);  // behavior: makes one
};

void fn_800E9940(const char* name, Class_800E8328* (*fn)(Struct_800E8328_Params* p, Class_800683D4* c));
void fn_800E9CF8();  // deletes the types
void fn_800E9D84();  // reads the types
Struct_800E8328_Params* fn_800EB4BC(const char* name);  // a type by name
int fn_800EB53C();  // how many there are
Struct_800E8328_Params* fn_800EB558(int i);

class Class_800E8328 : public Class_80191558 {
public:
    virtual ~Class_800E8328();
    virtual void fn_801916B8();  // update
    virtual void fn_800E89B8();  // fires
    virtual void fn_800E8DC4();
    Class_800683D4* fn_800E933C() { return unk1C.fn_801960B8_inline2(); }  // its owner
    Struct_800E8328_Params* fn_800E9354() { return unk18; }
    Class_801089B0* fn_800E935C() { return unk24.get(); }
    void fn_800E9364(float v) { unk2C = v; }
    void fn_800E936C(const Vec& v) { unk30 = v; }
    void fn_800E938C() { unk3C = 1; }  // lobs
    void fn_800E9398() { unk40 = 1; }  // homes in on the player
    void fn_800E93A4(int v) { unk44 = v; }
    virtual void fn_800E93AC() {}
    void fn_800E93B0()  // fires
    {
        fn_800E89B8();
        fn_800E93AC();
    }
    void fn_800E9408(const Struct_800C1388_At* at)  // fires from there
    {
        fn_800E8BBC(at);
        fn_800E93AC();
    }
    void fn_800E944C()
    {
        fn_800E8DC4();
        fn_800E93AC();
    }
    static Class_800E8328* fn_800E94A4(const char* name, Class_800683D4* c);  // makes one by type name
    Class_800E8328(Struct_800E8328_Params* p, Class_800683D4* c);
    void fn_800E95C4(Class_800C1388* proj);  // starts a projectile
    int fn_800E9674();  // restarts the timer if it isn't running

    void fn_800E81F4();  // attaches the model
    void fn_800E8328(int barrel);  // to that barrel's bone
    void fn_800E85FC(const Vec* v, const Vec* a, int b, const Struct_800C1388_At* at);  // a projectile
    void fn_800E8828();  // the muzzle effect
    void fn_800E88F0();  // winds up
    void fn_800E8BBC(const Struct_800C1388_At* at);

    Struct_800E8328_Params* unk18;
    Class_801960B8_Ref<Class_800683D4> unk1C;  // the owner
    std::auto_ptr<Class_801089B0> unk24;  // the model
    std::auto_ptr<Class_801089B0> unk28;  // the charge effect
    float unk2C;
    Vec unk30;  // the projectile's velocity
    int unk3C;  // lobbed
    int unk40;  // homing
    int unk44;
    Class_800DFF98 unk48;  // between shots
    std::auto_ptr<Class_801089B0> unk6C;  // the muzzle effect
};

#endif
