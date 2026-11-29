#ifndef JACKMAIN_UNK_80065CA8_H
#define JACKMAIN_UNK_80065CA8_H
// The characters (sim objects with a skeleton, animations and parameters) and the base of their
// controllers (jackmain/unk_80065CA8.cpp). Only what other files use is declared so far. All
// names are placeholders (see CLAUDE.md).
#include <string>
#include <vector>
#include <memory>
#include <hash_map>
#include "elem/unk_8014928C.h"
#include "elem/unk_801960B8_list.h"
#include "elem/mud/unk_80132524.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/unk_800FDB24.h"

struct Struct_80149624_Hit;
struct Struct_801500D4_Data;
struct Struct_8014A904;
class Class_800683D4;
class Class_8006BB78;
class Class_800E8328;
class Class_800654EC;
class Class_801452A8;
struct Struct_8006C170;

// Bone names. Most jackmain files have the strings in .rodata after the node graph's "NULL" and
// these pointers, unreferenced, first in their .sdata.
static const char* lbl_80065CA8_0 = "m_root";
static const char* lbl_80065CA8_1 = "m_head";
static const char* lbl_80065CA8_2 = "m_grab";
static const char* lbl_80065CA8_3 = "m_alpha";
static const char* lbl_80065CA8_4 = "m_damage";
static const char* lbl_80065CA8_5 = "m_damage2";
static const char* lbl_80065CA8_6 = "m_hitLocation";
static const char* lbl_80065CA8_7 = "m_waterSurface";

// An attack of a species (its "attackInfo" tables, jackmain/species.cpp)
struct Struct_800D4398 {
    ~Struct_800D4398() {}

    const char* unk0;  // animName
    int unk4;  // damage
    int unk8;  // knockdown
    int unkC;  // unblockable
    int unk10;  // rumble
    int unk14;  // trackPlayer
};

// A species: a character's parameters, from the Lua table "species" (jackmain/species.cpp). The
// keys are in the comments.
struct Struct_800683D4_Params {
    Struct_800683D4_Params(const char* name);
    ~Struct_800683D4_Params();

    char unk0[0x50];   // its name
    char unk50[0x50];  // resourceName (its model)
    char unkA0[0x50];  // soundDir
    int unkF0;    // useSkeletonCollision: its bounds follow its animation
    float unkF4;  // baseCollisionRadius
    float unkF8;  // collisionAspectRatio: height, in radii
    float unkFC;  // anchorZ: how high its model sits
    float unk100;  // defaultScale
    float unk104;  // boundRadius: how much its bounds are grown
    float unk108;  // farClip: the farthest it is drawn
    float unk10C;  // awakeDistance: how far from the player it can be before it sleeps
    float unk110;  // walkSpeed
    float unk114;  // walkAnimSpeed
    float unk118;  // runSpeed
    float unk11C;  // runAnimSpeed
    float unk120;  // turnSpeed
    unsigned long unk124;  // showFeatures: its sim flags
    int unk128;  // alwaysGlued
    float unk12C;  // attackRadius
    float unk130;  // shadowSize: its shadow's radius, in radii
    float unk134;  // clipPlaneOffset: its shadow's depth
    char unk138[0x50];  // shadowTextureName
    float unk188;  // soundMinDist
    float unk18C;  // soundMaxDist
    float unk190;  // ambientCutoffDistance: its looped sound's far distance
    float unk194;  // knockback
    int unk198;  // hitPoints
    int unk19C;  // hitPoints_Normal
    int unk1A0;  // hitPoints_Easy
    int unk1A4;  // hitPoints_Hard
    int unk1A8;  // damage, then damage_Hard
    int unk1AC;  // damage_Normal
    int unk1B0;  // damage_Easy
    int unk1B4;  // friendly: takes no hits
    int unk1B8;  // canGuard
    int unk1BC;  // maxHonor
    float unk1C0;  // deflectionMultiplier
    int unk1C4;  // cinematicDeath: a kill counts as several
    int unk1C8;  // cameraLOSFade: it fades when the camera looks away
    int unk1CC;  // useJackScheduler: its animations run on the second scheduler
    int unk1D0;  // fallMinDamagePoints
    int unk1D4;  // fallMaxDamagePoints
    float unk1D8;  // fallDamageBegin
    float unk1DC;  // fallDamageEnd
    const char* unk1E0;  // childSpecies
    const void* unk1E4[5];  // weapon1-5: its guns
    int unk1F8[5];  // chargeLength1-5: the frame each gun's shot comes out
    unsigned char unk20C;  // vulnerable: the damage types it is weak to
    unsigned char unk20D;  // immune: the ones it is resistant to
    char unk20E[0x2];
    const char* unk210;  // pickupType: what it drops
    int unk214;  // pickupCount
    const char* unk218;  // defaultScript (its name if none)
    const char* unk21C;  // specialAI: its behaviours' prefix
    const char* unk220;  // augEffect
    const char* unk224;  // trailEffect: its hit effect
    float unk228;  // reticleOffsetScale
    int unk22C;  // canDeflect
    std::vector<Struct_800D4398> unk230;  // its attacks
    float unk240[4];  // lodThreshold0-3: the distances of its detail levels
    void* unk250;  // its model
    int unk254[0xEF];  // its animations, by number (jackmain/unk_80065CA8.cpp's names)
    void* unk610;  // its shadow's texture
    const struct Struct_801500D4_Data* unk614;  // its looped sound
    std::hash_multimap<int, const Struct_801500D4_Data*>* unk618;  // its animations' sounds
};
#include "game/unk_800F0768.h"  // the animation player

// A bone of a weapon: its position and radius (0: not used)
struct Struct_80086B44_Res {
    const Vec& fn_80086B44_inline() const { return unk0; }  // the position

    Vec unk0;
    float unkC;
};

// What a weapon bone has hit (a class: its vector keeps STLport's element destroy loops)
struct Struct_80086B44_Hit {
    Struct_80086B44_Hit(Class_80149CAC* o) : unk0(o) {}

    Class_80149CAC* unk0;
};

// A weapon's hit detection, made on demand (jackmain/unk_80086B44.cpp): up to 21 bones of the
// character, named by the user (3: the hand, 9: the tip, ...), each sweeping a sphere from its last
// position; what each bone has hit since its last reset is remembered.
class Class_80086B44 {
public:
    Class_80086B44(Class_800683D4* c, void (*hit)(Class_800683D4* c, int i, Struct_80149624_Hit* h));
    ~Class_80086B44();
    int fn_800876C0(int i);  // whether bone i is used
    float fn_800876F8(int i);  // bone i's radius
    Vec fn_8008773C(int i);  // bone i's position
    void fn_800877A0(int i, const char* name);  // sets bone i
    int fn_800879DC(int i);  // whether i is a bone
    int fn_800879EC(float r, const Vec& from, const Vec& to, Struct_80149624_Hit* hit, unsigned long mask);
    void fn_80087B0C(int i);  // draws bone i (-1: all of them)
    virtual Struct_80086B44_Res fn_80087250(int i);  // bone i
    virtual int fn_80087A4C(int i, Class_80149CAC* target);  // whether bone i has hit the target
    virtual int fn_80086D70(int i, int again);  // sweeps bone i (-1: all of them)
    virtual void fn_800871B4(int i);  // forgets what bone i has hit (-1: all of them)

    std::vector<Struct_80086B44_Hit> unk0[21];  // what each bone has hit
    Vec unk150[21];  // their last positions
    int unk24C[21];  // their last positions are stale
    Class_801960B8_Ref<Class_800683D4> unk2A0;  // the character
    std::string unk2A8[21];  // the bones' names
    void (*unk3F8)(Class_800683D4* c, int i, Struct_80149624_Hit* h);
};

// What made a character (a spawner): its list comes first, then its vtable pointer
class Class_800683D4_Owner : public Class_801960B8 {
public:
    virtual void fn_v00();
    virtual void fn_v01();
    virtual void fn_v02(int i);  // its character i was removed
    virtual void fn_v03(int i);  // its character i is gone for good
    virtual void fn_v04();
    virtual void fn_v05();
    virtual const char* fn_v06();  // its name
};

// A character (jackmain/unk_80065CA8.cpp): a simulated object, a renderable and a transform node
// (the parent of its effects)
class Class_800683D4 : public Class_8014A6C8, public Class_800FDA70 {
public:
    Class_800683D4(const Struct_8006C170* desc);
    virtual ~Class_800683D4();
    virtual void fn_801916B8();  // update
    virtual int fn_8014A2D8();
    virtual Vec fn_8014A8BC(const Vec& p) const;
    virtual Vec fn_8014A8DC(const Vec& p) const;
    virtual Quat fn_8014A354() const;
    virtual Vec fn_8014A37C() const;
    virtual int fn_8014A3B4();
    virtual float fn_8014A3BC();
    virtual int fn_8014A8A4(const void* seg, void* hit);
    virtual int fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out);
    virtual void fn_8014A904(Struct_8014A904* out);
    virtual void fn_8014A464(const void* e);
    virtual float fn_8013384C();
    virtual void fn_801338EC(int what, const void* arg);
    virtual void fn_80133924(int what, void* arg);
    virtual const Class_80039DD0* fn_v19();
    virtual int fn_80133928();
    virtual void fn_800FDAEC(Mat& m);
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual int fn_800FDAD4(const char* name);
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);
    virtual void fn_800FDA80(Class_80133938* r);
    virtual void fn_800FDA84(Class_80133938* r);
    virtual void fn_v21();  // updates its bounds
    virtual void fn_v22(int a);  // removes it

    // The fields that both the simulated object and the renderable have
    using Class_80149CAC::unk74;
    using Class_80149CAC::unk78;
    using Class_80149CAC::unk7C;

    void fn_8006678C(const Struct_8006C170* desc);  // sets its species
    void fn_80066E68();  // removes it for good
    void fn_80066F58();  // respawns it
    static Class_800683D4* fn_80067064(int id);
    static Class_800683D4* fn_80067120(const char* owner, int i);
    void fn_80067EC0(const Struct_801500D4_Data* sound, int a);  // the animation's sound
    void fn_80068070();  // updates its sounds
    void fn_800683D4(float t, const Vec& pos, const Quat& rot);  // places it
    void fn_800684C4(const Vec& pos, const Quat& rot, Struct_80132914_Zone* cell);
    float fn_800685B8(float a, int b);
    void fn_80068728(const char* fx);
    int fn_80068834(float r, const Vec& p, const void* msg, int a);  // tells everything around
    void fn_80068980();  // fades it when the camera looks away
    void fn_80069340();  // its flash
    void fn_800696B0();
    int fn_8006A838();
    float fn_8006A840();
    Struct_800683D4_Params* fn_8006A850();
    Class_800F0F28* fn_8006A884();
    Class_800F0F28* fn_8006A88C();
    int fn_8006A894();
    int fn_8006A89C();
    Class_800E8328* fn_8006A8E4(int i);
    void fn_8006A90C(Class_80149CAC* o);
    int fn_8006A980();
    void fn_8006A988(int a);
    int fn_8006A990();
    void fn_8006A998(int a);
    int fn_8006A9A0();
    int fn_8006A9A8();
    void fn_8006A9B0(int a);
    int fn_8006A9B8();
    float fn_8006A9C0();
    void fn_8006A9C8(float a);
    float fn_8006A9D0();
    int fn_8006A9D8();
    void fn_8006A9E0(int a);
    void fn_8006A9E8(Class_80086B44* a);
    Class_80086B44* fn_8006A9F0();
    float fn_8006A9F8();
    void fn_8006AA00(float a);
    int fn_8006AA0C();
    void fn_8006AA14(int a);
    int fn_8006AA1C();
    int fn_8006AA34();
    void fn_8006AA3C();
    void fn_8006AA48();
    float fn_8006AA54();
    void fn_8006AA5C(int a);
    int fn_8006AA80();
    void fn_8006AA88(float a);
    float fn_8006AA90();
    void fn_8006AA98(int n);
    int fn_8006AABC();
    void fn_8006AAC4();
    int fn_8006AAD0();
    void fn_8006AAD8(int a);
    float fn_8006AAE0();
    void fn_8006AAE8(float a);
    Class_801960B8* fn_8006AAF0();
    int fn_8006AAF8();
    void fn_8006AB00(int a);
    int fn_8006AB08();
    void fn_8006AC28(void* model);  // changes its model
    void fn_8006ACF8(Class_8006BB78* c, int a);  // gives it a controller
    void fn_8006AD64(float a);
    void fn_8006AD9C(Mat& m);  // its transform without the scale
    void fn_8006ADEC(Mat& m);  // its transform
    void fn_8006AEFC(int anim, int mode);  // plays an animation
    void fn_8006AFF4(int anim, int a, int b);
    void fn_8006B0C8(const Vec& p, const char* bone, const Vec& to, const Quat& rot, Struct_80132914_Zone* cell);
    void fn_8006B21C(float t, const Vec& a, const char* bone, const Vec& c, const Quat& rot);
    void fn_8006B390(const Vec& d);  // moves it
    void fn_8006B444(float damage);
    void fn_8006B464(int a);
    int fn_8006B58C(int a);
    void fn_8006B668();  // full health
    float fn_8006B6E8(float a);  // gives it honor
    void fn_8006B784();  // full honor
    float fn_8006B7F0();  // its most honor
    void fn_8006B858(int a);
    int fn_8006B860();
    int fn_8006B868(int n);  // gives it keys
    void fn_8006B87C(int n);
    int fn_8006B884();
    void fn_8006B8CC(Vec* p, Vec* d);  // where it was last hit
    void fn_8006B918(const Vec* p, const Vec* d);
    void fn_8006B964();
    void fn_8006B98C();
    void fn_8006BBD4(Class_800E8328* gun, int i);  // gives it a gun
    int fn_8006BC38(int a);
    void fn_8006BC44();
    int fn_8006BC90();  // the player can see it

    Class_800654EC* unk130;  // what checks whether the player can see it
    Struct_800683D4_Params* unk134;
    Class_800F0F28* unk138;
    Class_8006BB78* unk13C;  // its controller
    float unk140;  // how far it is from the camera
    float unk144;  // scale
    Quat unk148;   // rotation
    Vec unk158;    // where its model is
    Class_80039DD0 unk164;  // bounds
    Class_801960B8_Ref<Class_800683D4_Owner> unk17C;  // what made it
    int unk184;  // its number there
    int unk188;  // id
    int unk18C;  // the current animation
    int unk190;  // its resource
    Class_801452A8* unk194;  // the animation's sound
    Class_801452A8* unk198[5];  // sounds that are fading out
    int unk1AC;
    int unk1B0[2];
    int unk1B8;
    Class_800FE1A0 unk1BC;
    Class_800FE1A0 unk1C8;  // an effect (fn_80068728)
    Class_800FE1A0 unk1D4;  // its hit effect
    std::vector<Class_80133938*> unk1E0;  // what is attached to it
    Vec unk1F0;  // where it was last hit
    Vec unk1FC;  // the direction it was hit in
    int unk208;
    float unk20C;  // the water's height
    float unk210;  // how long it has been far from the player
    int unk214;
    float unk218;  // detail level
    float unk21C;  // the detail level it goes to
    float unk220;
    float unk224;  // opacity
    float unk228;  // how much it is knocked back
    int unk22C;  // health
    float unk230;  // honor
    int unk234;
    int unk238;
    int unk23C;  // its AI state
    int unk240;
    int unk244;  // keys
    float unk248;
    int unk24C;  // its flash's state
    int unk250;
    int unk254;  // how long it flashes
    int unk258;
    int unk25C;
    int unk260;  // being born
    float unk264;
    Class_801452A8* unk268;  // its looped sound
    std::auto_ptr<Class_800E8328> unk26C[5];  // its guns
    Class_801960B8_Ref<Class_80149CAC> unk280;  // its target
    Class_80086B44* unk288;
    int unk28C;
    int unk290;
    char unk294[0x44];
};

// The base of the controllers (jackmain/unk_80065CA8.cpp)
class Class_8006BB78 {
public:
    Class_8006BB78();
    virtual ~Class_8006BB78();
    virtual void fn_80006220(Class_800683D4* c, const Struct_8006C170* desc);
    virtual void fn_8006A7FC(const int* msg);
    virtual void fn_8006A800();
    virtual void fn_8006A804(Struct_8014A904* s);
    virtual int fn_8006A808();  // it can be respawned
    virtual Class_80149CAC* fn_80006208();

    void fn_8006A810();
    void fn_8006A814(const Vec& v);  // sets the velocity

    Vec unk0;  // velocity
};

// What it takes to make a character (jackmain/unk_8006C170.cpp)
struct Struct_8006C170 {
    Struct_8006C170();
    ~Struct_8006C170();  // fn_8006C1DC
    Class_800683D4* fn_8006C204(int* ok);  // makes it (or has it respawned)

    Class_801960B8* unk0;  // what makes it (Class_800683D4_Owner)
    int unk4;  // its number there
    Struct_800683D4_Params* unk8;  // its species
    const char* unkC;  // its name
    void* unk10;  // its cell
    Vec unk14;  // position
    Quat unk20;  // rotation
    Class_8006BB78* unk30;  // its controller (none: a new one)
    Class_80149CAC* unk34;  // what it stands on
    int unk38;
    int unk3C;  // it starts with its first animation
    int unk40;
    int unk44;
    int unk48;
};

Struct_800683D4_Params* fn_8006C2DC(const char* name);  // a species

// What respawns characters (lbl_803C020C->unkFC)
class Class_80066F58_Spawner {
public:
    virtual void fn_v00(const Struct_8006C170* d);  // respawns one
    virtual int fn_v01(Class_800683D4* c);  // whether it can sleep (jackmain/unk_800CC354.cpp)
    virtual int fn_v02(const Struct_8006C170* d);   // whether it has to wait
};

#endif
