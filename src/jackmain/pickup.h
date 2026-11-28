#ifndef JACKMAIN_PICKUP_H
#define JACKMAIN_PICKUP_H
// The pickups (jackmain/pickup.cpp): honor, armor, stars, arrows, sushi, relics, scrolls, keys,
// checkpoints and map tablets. All names are placeholders (see CLAUDE.md).
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/unk_801960B8_list.h"

// What a pickup came from (it is told when the pickup is taken)
class Class_8009B8BC_Owner : public Class_801960B8 {
public:
    virtual void fn_v00();
    virtual void fn_v01();
    virtual void fn_v02(int id);  // the pickup was taken
    virtual void fn_v03();
    virtual void fn_v04();
    virtual int fn_v05(int id);  // whether it was taken before
};

// A pickup's description (jackmain/pignodes.cpp makes them)
struct Struct_8009DE14 {
    Struct_8009DE14();
    ~Struct_8009DE14();

    Class_8009B8BC_Owner* unk0;
    int unk4;  // its id with the owner
    int unk8;  // tells the owner
    const char* unkC;  // its kind
    int unk10;
    int unk14;
    short unk18;  // its cell
    Vec unk1C;  // position
    Quat unk28;  // rotation
};

// A pickup
class Class_8009B8BC : public Class_80149CAC {
public:
    Class_8009B8BC(const Struct_8009DE14& d, int* made);
    virtual ~Class_8009B8BC();
    virtual float fn_8014A3BC();
    virtual int fn_8014A8A4(const void* seg, void* hit);
    virtual void fn_8014A464(const void* e);

    Class_801960B8_Ref<Class_8009B8BC_Owner> unk90;
    int unk98;  // its id with the owner
    int unk9C;  // tells the owner
    int unkA0;  // can't be taken (yet)
    int unkA4;  // its kind
    int unkA8;
    Class_800FE1A0 unkAC;  // its effect
    Class_800FE1A0 unkB8;  // the burst when it's taken
    char unkC4[0x4];  // the original's size is 0xC8 (see Class_80149CAC)
};

const char* fn_8009B7AC(const char* name);  // a pickup kind's name, if there is one

#endif
