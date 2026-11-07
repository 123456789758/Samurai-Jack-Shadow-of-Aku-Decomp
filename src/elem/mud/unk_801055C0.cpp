#line 2 "c:/ad/jack/src/elem/mud/unk_801055C0.cpp"
// The node types: registers each type name with a function that allocates and constructs its node
// (elem/mud/nodegraph.cpp creates the nodes by type name). Most node classes are in
// elem/mud/unk_80116DBC.cpp, which isn't decompiled yet: their declarations here only give the
// base, the size and what the constructor sets. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

typedef Class_80110DEC* (*Func_8010E6A4)(const Struct_80110DEC_Type* def, Class_80111804* alloc);
void fn_8010E6A4(const char* name, Func_8010E6A4 create);  // registers a node type

// A locator: a node that follows a transform and does nothing else. All its virtual functions
// (and its implicit destructor) are inline: jackmain/pignodes.cpp has the first copies (and the
// vtable that the code here uses), this file has unused ones, so the class comes from a header that
// pignodes.cpp includes too.
class Class_8009FC00 : public Class_800FD498 {
public:
    virtual void fn_v06(unsigned long flags) {}
    virtual int fn_801109D4() {}
};

// Nodes with constructors of their own
class Class_80154CFC : public Class_800FD498 {  // elem/mud/unk_80153C68.cpp
public:
    Class_80154CFC();
    virtual void fn_v06(unsigned long flags);
    char unk24[0x38];
};

class Class_8011DBFC : public Class_80110DEC {
public:
    Class_8011DBFC();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x4];
};

class Class_8011C8F8 : public Class_80110DEC {
public:
    Class_8011C8F8();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_80158E94 : public Class_80110DEC {  // elem/mud/effectnode.cpp
public:
    Class_80158E94();
    virtual void fn_v06(unsigned long flags);
};

class Class_80158928 : public Class_800FD498 {  // elem/mud/effectnode.cpp
public:
    Class_80158928();
    virtual void fn_v06(unsigned long flags);
    char unk24[0x34];
};

class Class_80159088 : public Class_80110DEC {  // elem/unk_80158FAC.cpp
public:
    Class_80159088();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x4];
};

class Class_8011DCC8 : public Class_80110DEC {
public:
    Class_8011DCC8();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x60];
};

class Class_8011DDA0 : public Class_80110DEC {
public:
    Class_8011DDA0();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x2C];
};

class Class_8011E250 : public Class_80110DEC {
public:
    Class_8011E250();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x8];
};

class Class_8011C298 : public Class_80110DEC {
public:
    Class_8011C298();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xB8];
};

class Class_8011C5E8 : public Class_80110DEC {
public:
    Class_8011C5E8();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_801096B4 : public Class_80110DEC {  // elem/mud/unk_80108FD0.cpp
public:
    Class_801096B4();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x8];
};

class Class_8011CB74 : public Class_80110DEC {
public:
    Class_8011CB74();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011D220 : public Class_80110DEC {
public:
    Class_8011D220();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011D648 : public Class_80110DEC {
public:
    Class_8011D648();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x10];
};

class Class_8011D320 : public Class_80110DEC {
public:
    Class_8011D320();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011D124 : public Class_80110DEC {
public:
    Class_8011D124();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011CC70 : public Class_80110DEC {
public:
    Class_8011CC70();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011DA64 : public Class_80110DEC {
public:
    Class_8011DA64();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011CF2C : public Class_80110DEC {
public:
    Class_8011CF2C();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011D90C : public Class_80110DEC {
public:
    Class_8011D90C();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x4];
};

class Class_8011D7B4 : public Class_80110DEC {
public:
    Class_8011D7B4();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x4];
};

class Class_8011D4DC : public Class_80110DEC {
public:
    Class_8011D4DC();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x10];
};

class Class_8011D028 : public Class_80110DEC {
public:
    Class_8011D028();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011C9D8 : public Class_80110DEC {
public:
    Class_8011C9D8();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_8011CD6C : public Class_80110DEC {
public:
    Class_8011CD6C();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_80129BB0 : public Class_800FD498 {  // elem/mud/platformnode.cpp
public:
    Class_80129BB0();
    virtual void fn_v06(unsigned long flags);
    char unk24[0x3C];
};

class Class_8011E05C : public Class_80110DEC {
public:
    Class_8011E05C();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0xC];
};

class Class_801400AC : public Class_80110DEC {  // elem/mud/unk_8013F730.cpp
public:
    Class_801400AC();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x4];
};

class Class_8011C680 : public Class_80110DEC {
public:
    Class_8011C680();
    virtual void fn_v06(unsigned long flags);
    char unk1C[0x24];
};

// A transform's base at 0x70 (the transform overrides all of it)
class Class_8011BA24_Base {
public:
    virtual void fn_8011BEBC() = 0;
    virtual void fn_8011BF4C() = 0;
    virtual void fn_8011BFD0() = 0;
    virtual void fn_8011C05C() = 0;
    virtual void fn_8011C0FC() = 0;
    virtual void fn_8011C184() = 0;
    virtual ~Class_8011BA24_Base() {}
};

// A transform node: a node that follows a transform and is one
class Class_8011BA24 : public Class_801109DC, public Class_8011BA24_Base {
public:
    Class_8011BA24();
    virtual void fn_v06(unsigned long flags);
    virtual Vec fn_800FD474() const;
    virtual int fn_800FD490();
    virtual void fn_8011BEBC();
    virtual void fn_8011BF4C();
    virtual void fn_8011BFD0();
    virtual void fn_8011C05C();
    virtual void fn_8011C0FC();
    virtual void fn_8011C184();

    int unk74;
    int unk78;
    int unk7C;
    char unk80[0x40];
};

// Nodes whose constructors are inline
class Class_8011B5C0 : public Class_80110DEC {
public:
    virtual ~Class_8011B5C0();
    virtual void fn_v06(unsigned long flags);
};

class Class_80118558 : public Class_80110DEC {
public:
    virtual ~Class_80118558();
    virtual void fn_v06(unsigned long flags);
};

class Class_8011B508 : public Class_8011BA24 {
public:
    virtual ~Class_8011B508();
    virtual void fn_v06(unsigned long flags);
};

// Class_8011B670's base at 0x1C (it overrides all of it)
class Class_8011B670_Base {
public:
    virtual void fn_8011C580() = 0;
    virtual void fn_8011C5AC() = 0;
};

class Class_8011B670 : public Class_80110DEC, public Class_8011B670_Base {
public:
    Class_8011B670() : unk20(0) {}
    virtual ~Class_8011B670();
    virtual void fn_v06(unsigned long flags);
    virtual void fn_8011C580();
    virtual void fn_8011C5AC();

    int unk20;
};

class Class_80119CA0 : public Class_80110DEC {
public:
    Class_80119CA0() : unk1C(0) {}
    virtual ~Class_80119CA0();
    virtual void fn_v06(unsigned long flags);

    int unk1C;
};

class Class_80117588 : public Class_80110DEC {
public:
    virtual ~Class_80117588();
    virtual void fn_v06(unsigned long flags);
};

class Class_80119924 : public Class_8009FC00 {
public:
    Class_80119924() : unk24(0) {}
    virtual ~Class_80119924();
    virtual void fn_v06(unsigned long flags);

    int unk24;
};

struct Struct_8011A4F0 {
    Struct_8011A4F0() : unk4(0) {}

    int unk0;
    int unk4;
};

class Class_8011A4F0 : public Class_800FD498 {
public:
    Class_8011A4F0() : unk30(0), unk34(0)
    {
        // NON-MATCHING: first draft (its fn_80106344 copy, fn_80106F10, has an 8 bytes larger frame)
    }
    virtual ~Class_8011A4F0();
    virtual void fn_v06(unsigned long flags);

    char unk24[0xC];
    int unk30;
    int unk34;
    Struct_8011A4F0 unk38;
};

// An empty circular list
struct Struct_8011B95C_List {
    Struct_8011B95C_List() : unk0(this), unk4(this) {}

    Struct_8011B95C_List* unk0;
    Struct_8011B95C_List* unk4;
};

class Class_8011B95C : public Class_8009FC00 {
public:
    virtual ~Class_8011B95C();
    virtual void fn_v06(unsigned long flags);

    Struct_8011B95C_List unk24;
    char unk2C[0xC];
};

class Class_80119F28 : public Class_80110DEC {
public:
    virtual ~Class_80119F28();
    virtual void fn_v06(unsigned long flags);

    char unk1C[0xC];
};

class Class_80190C40 {  // elem/bent/unk_8018F7D0.cpp
public:
    Class_80190C40();
    ~Class_80190C40();

    char unk0[0x28];
};

class Class_8011A410 : public Class_8009FC00 {
public:
    virtual ~Class_8011A410();
    virtual void fn_v06(unsigned long flags);

    Class_80190C40 unk24;
};

class Class_8013F2F8 : public Class_80110DEC {  // elem/mud/unk_8013F2F8.cpp
public:
    virtual void fn_v06(unsigned long flags);
};

class Class_800F05D8 {  // elem/mud/audioducking.cpp
public:
    Class_800F05D8(void* handle = 0);
    ~Class_800F05D8();

    char unk0[0xC];
};

class Class_8011B688 : public Class_80110DEC {
public:
    virtual ~Class_8011B688();
    virtual void fn_v06(unsigned long flags);

    Class_800F05D8 unk1C[5];
};

class Class_801183AC : public Class_80110DEC {
public:
    virtual ~Class_801183AC();
    virtual void fn_v06(unsigned long flags);
};

class Class_80117658 : public Class_80110DEC {
public:
    virtual ~Class_80117658();
    virtual void fn_v06(unsigned long flags);
};

class Class_8011A384 : public Class_8009FC00 {
public:
    virtual ~Class_8011A384();
    virtual void fn_v06(unsigned long flags);
};

// Allocates and constructs a node
template <class T>
Class_80110DEC* fn_80106344(Class_80111804* alloc)
{
    void* p = alloc->fn_v01(sizeof(T));
    if (p) {
        return new (p) T;
    }
    return 0;
}

// The node types' create functions
Class_80110DEC* fn_80105C84(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80154CFC>(alloc);
}

Class_80110DEC* fn_80105CA8(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011DBFC>(alloc);
}

Class_80110DEC* fn_80105CCC(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011C8F8>(alloc);
}

Class_80110DEC* fn_80105CF0(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011B5C0>(alloc);
}

Class_80110DEC* fn_80105D14(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80118558>(alloc);
}

Class_80110DEC* fn_80105D38(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80158E94>(alloc);
}

Class_80110DEC* fn_80105D5C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80158928>(alloc);
}

Class_80110DEC* fn_80105D80(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80159088>(alloc);
}

Class_80110DEC* fn_80105DA4(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011DCC8>(alloc);
}

Class_80110DEC* fn_80105DC8(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011DDA0>(alloc);
}

Class_80110DEC* fn_80105DEC(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011E250>(alloc);
}

Class_80110DEC* fn_80105E10(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011B508>(alloc);
}

Class_80110DEC* fn_80105E34(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011C298>(alloc);
}

Class_80110DEC* fn_80105E58(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011B670>(alloc);
}

Class_80110DEC* fn_80105E7C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80119CA0>(alloc);
}

Class_80110DEC* fn_80105EA0(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011C5E8>(alloc);
}

Class_80110DEC* fn_80105EC4(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8009FC00>(alloc);
}

Class_80110DEC* fn_80105EE8(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_801096B4>(alloc);
}

Class_80110DEC* fn_80105F0C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80117588>(alloc);
}

Class_80110DEC* fn_80105F30(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011CB74>(alloc);
}

Class_80110DEC* fn_80105F54(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D220>(alloc);
}

Class_80110DEC* fn_80105F78(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D648>(alloc);
}

Class_80110DEC* fn_80105F9C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D320>(alloc);
}

Class_80110DEC* fn_80105FC0(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D124>(alloc);
}

Class_80110DEC* fn_80105FE4(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011CC70>(alloc);
}

Class_80110DEC* fn_80106008(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011DA64>(alloc);
}

Class_80110DEC* fn_8010602C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011CF2C>(alloc);
}

Class_80110DEC* fn_80106050(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D90C>(alloc);
}

Class_80110DEC* fn_80106074(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D7B4>(alloc);
}

Class_80110DEC* fn_80106098(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D4DC>(alloc);
}

Class_80110DEC* fn_801060BC(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011D028>(alloc);
}

Class_80110DEC* fn_801060E0(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011C9D8>(alloc);
}

Class_80110DEC* fn_80106104(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011CD6C>(alloc);
}

Class_80110DEC* fn_80106128(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80129BB0>(alloc);
}

Class_80110DEC* fn_8010614C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80119924>(alloc);
}

Class_80110DEC* fn_80106170(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011E05C>(alloc);
}

Class_80110DEC* fn_80106194(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011A4F0>(alloc);
}

Class_80110DEC* fn_801061B8(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011B95C>(alloc);
}

Class_80110DEC* fn_801061DC(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80119F28>(alloc);
}

Class_80110DEC* fn_80106200(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011A410>(alloc);
}

Class_80110DEC* fn_80106224(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8013F2F8>(alloc);
}

Class_80110DEC* fn_80106248(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_801400AC>(alloc);
}

Class_80110DEC* fn_8010626C(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011C680>(alloc);
}

Class_80110DEC* fn_80106290(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011B688>(alloc);
}

Class_80110DEC* fn_801062B4(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_801183AC>(alloc);
}

Class_80110DEC* fn_801062D8(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_80117658>(alloc);
}

Class_80110DEC* fn_801062FC(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011BA24>(alloc);
}

Class_80110DEC* fn_80106320(const Struct_80110DEC_Type* def, Class_80111804* alloc)
{
    return fn_80106344<Class_8011A384>(alloc);
}

void fn_801055C0()
{
    fn_8010E6A4("body", fn_80105C84);
    fn_8010E6A4("blendWeighted", fn_80105CA8);
    fn_8010E6A4("camera", fn_80105CCC);
    fn_8010E6A4("combiner", fn_80105CF0);
    fn_8010E6A4("damper", fn_80105D14);
    fn_8010E6A4("effectControl", fn_80105D38);
    fn_8010E6A4("effect", fn_80105D5C);
    fn_8010E6A4("expression", fn_80105D80);
    fn_8010E6A4("gameSaveControl", fn_80105DA4);
    fn_8010E6A4("gameState", fn_80105DC8);
    fn_8010E6A4("helpnode", fn_80105DEC);
    fn_8010E6A4("joint", fn_80105E10);
    fn_8010E6A4("lod", fn_80105E34);
    fn_8010E6A4("latch", fn_80105E58);
    fn_8010E6A4("levelSwitch", fn_80105E7C);
    fn_8010E6A4("light", fn_80105EA0);
    fn_8010E6A4("locator", fn_80105EC4);
    fn_8010E6A4("luaScript", fn_80105EE8);
    fn_8010E6A4("mathNode", fn_80105F0C);
    fn_8010E6A4("pAccelerator", fn_80105F30);
    fn_8010E6A4("pBodyEmitter", fn_80105F54);
    fn_8010E6A4("pBoxSink", fn_80105F78);
    fn_8010E6A4("pBurstEmitter", fn_80105F9C);
    fn_8010E6A4("pEmitter", fn_80105FC0);
    fn_8010E6A4("pGravity", fn_80105FE4);
    fn_8010E6A4("pNull", fn_80106008);
    fn_8010E6A4("pPlaneDeflector", fn_8010602C);
    fn_8010E6A4("pRendererB", fn_80106050);
    fn_8010E6A4("pRenderer", fn_80106074);
    fn_8010E6A4("pSink", fn_80106098);
    fn_8010E6A4("pSphereDeflector", fn_801060BC);
    fn_8010E6A4("pSystem", fn_801060E0);
    fn_8010E6A4("pVortex", fn_80106104);
    fn_8010E6A4("platform", fn_80106128);
    fn_8010E6A4("playerLocation", fn_8010614C);
    fn_8010E6A4("polyTrail", fn_80106170);
    fn_8010E6A4("projector", fn_80106194);
    fn_8010E6A4("puppetMaster", fn_801061B8);
    fn_8010E6A4("randomNumber", fn_801061DC);
    fn_8010E6A4("rumble", fn_80106200);
    fn_8010E6A4("sequencer", fn_80106224);
    fn_8010E6A4("shader", fn_80106248);
    fn_8010E6A4("sndfx", fn_8010626C);
    fn_8010E6A4("audioBusManipulator", fn_80106290);
    fn_8010E6A4("timer", fn_801062B4);
    fn_8010E6A4("toggle", fn_801062D8);
    fn_8010E6A4("transform", fn_801062FC);
    fn_8010E6A4("worldLocator", fn_80106320);
}

#include "elem/unk_static48.h"
