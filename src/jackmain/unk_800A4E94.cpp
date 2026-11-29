#line 2 "c:/ad/jack/src/jackmain/unk_800A4E94.cpp"
// The player's controller: Jack's moves, combos (the "combatScripts" nodes), weapons, pickups and
// cheats, driven by the pad. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 49 of 137 functions still differ (each has a note). Also, the .data, the map erase
// copy at 800BD2E0 and the mover constructor's local copy at 800BD8E8 are still missing.
#include <new>
#include <list>
#include <string>
#include <vector>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/configtable.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/elua.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "elem/unk_80183234.h"
#include "jackmain/vecops.h"
#include "jackmain/game.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_80004D5C.h"
#include "jackmain/unk_8000E4D0.h"
#include "jackmain/missiontracker.h"
#include "jackmain/options.h"
#include "elem/unk_80149624.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_80099B2C.h"
#include "elem/mud/unk_801053E8.h"
#include "jackmain/JackArmor.h"
#include "jackmain/unk_8008DA04.h"
#include "jackmain/dynmusic.h"
#include "jackmain/unk_800C1388.h"
#include "elem/unk_801435C8.h"
#include "jackmain/ui.h"

// The limbs' bone names
const char* lbl_8026D9B4[5] = {"L_toe", "R_toe", "L_middle1", "R_middle1", "sword"};

// Unreferenced binary data after them, extracted from main.dol at build time. The second blob is
// a font (its names are "font/quagmiremedium32"); the only pointer to it is the font global
// lbl_803BEF24 (in .sdata between ui.cpp's and game/unk_800F0768.cpp's), so both blobs probably
// belong to a later data-only file, not this one. The first one has the same byte statistics.
unsigned char lbl_8026D9C8[0x20498] = {
#include "jackmain/lbl_8026D9C8.inc"
};
unsigned char lbl_8028DE60[0x222A0] = {
#include "jackmain/lbl_8028DE60.inc"
};

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);
extern "C" void PSMTX44Identity(float m[4][4]);
float fn_8019412C(float lo, float hi);  // random in [lo, hi)
void fn_801948A8(Mat& m, const Vec& axis, float angle);  // a rotation about an axis
Class_80192DE8* fn_80084FC4();  // the effects' scheduler (jackmain/game.cpp)
extern Class_8006EAC4 lbl_802D05A4;  // the music
extern Class_80183234 lbl_803BFE9C;  // settings (defined before the freeze task)
extern Class_80183234 lbl_803BFEA0;
extern Class_80183234 lbl_803BFEA4;
extern Class_80183234 lbl_803BFEAC;
extern unsigned long lbl_803BE43C;  // what the AI is paused for (jackmain/unk_8004A994.cpp)
unsigned long fn_800D4448(Struct_800683D4_Params* p);  // its full health
float fn_80084FD4();  // the game's speeds (jackmain/game.cpp)
float fn_80084FE4();
class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long type, Class_8013EA5C* s);  // finds a resource
inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource (defined at the end)
inline void* fn_800BF22C(const char* name, Class_8013EA5C* a);  // a 'body' resource (defined at the end)
void fn_800C3878(int slot, const char* spot);  // loads the game again
extern int lbl_803BE6E4;  // the save slot (jackmain/frontend.cpp)
extern int lbl_803BEBF4;  // (defined with the jump's tunables)
extern int lbl_803BEBF8;

extern lua_State* lbl_803C00A4;
extern int lbl_803BFA3C;  // how many critters may surround the player

std::string fn_80192888(const std::string& s);  // lower case
float fn_800FCC24(const Vec& v);  // heading
void fn_80194440(float* v, float to, float dt, float rate);  // moves a value towards another
void* fn_800D408C(Struct_800683D4_Params* p, const char* name);  // an animation by name
int fn_800D4114(Struct_800683D4_Params* p, const char* name);  // a sound by name

// The sword and the bow (jackmain/unk_80089A78.cpp, jackmain/unk_8008A768.cpp)
class Class_80089A78 : public Class_800FDA70, public Class_80191558 {
public:
    Class_80089A78(Class_800683D4* c);
    virtual ~Class_80089A78();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_801916B8();
    void fn_80089FFC();  // shows the bow
    void fn_8008A10C(int kind);  // shows an arrow
    void fn_8008A6A4();  // hides the bow
    void fn_8008A6F0();  // hides the arrow
    char unk20[0x20];
};
class Class_8008A768 : public Class_800FDA70, public Class_80191558 {
public:
    Class_8008A768(Class_800683D4* c);
    virtual ~Class_8008A768();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_801916B8();
    char unk20[0x30];
    int unk50;  // the sword's element
    int unk54;  // the power level
    void fn_8008B730();  // draws it
    void fn_8008B764();  // puts it away
    void fn_8008B690(int element);  // picks a sword
    void fn_8008ACAC();  // starts its trail
    void fn_8008B708();  // stops it
};
void fn_80084FCC(float t);  // sets the game's speeds (jackmain/game.cpp)
void fn_80084FDC(float t);
void fn_8015BC74(const Vec& a, const Vec& b, const Vec4& color, int c);  // a debug line
void fn_8015C014(float r, const Vec& p, const Vec4& color);  // a debug sphere
extern Vec4 lbl_80389174;  // debug colours
extern Vec4 lbl_80389184;
extern Vec4 lbl_803891C4;
extern Class_80183234 lbl_803BFEB0;  // render/combatstuff
extern int lbl_803BFF44;  // the player's pad
extern Class_80183234 lbl_803BFC88;  // render/fade out (jackmain/game.cpp)
extern int lbl_803BFCC0;  // a movie level (jackmain/game.cpp)
extern float lbl_803BFEB4;  // the height of a fall that hurts
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
void fn_801952B0(Mat& m, const Vec& t);  // a translation
int fn_801941FC(int lo, int hi);  // a random number
unsigned long fn_801941C0(unsigned long n);  // a random number below n
extern Class_801053E8 lbl_803BFEB8;  // the pad, as level variables
extern Class_801053E8 lbl_803BFEBC;
extern Class_801053E8 lbl_803BFEC0;
extern Class_801053E8 lbl_803BFEC4;
extern Class_801053E8 lbl_803BFEC8;
extern Class_801053E8 lbl_803BFECC;
extern Class_801053E8 lbl_803BFED0;
extern Class_801053E8 lbl_803BFED4;
void* fn_80143410(Class_80142760* sim, const Struct_800FB90C* cell);  // a cell's zone


// The fader (elem/mud)
class Class_800FE7E4 {
public:
    virtual void fn_v00(float t, const Vec4& color);
    virtual void fn_v01(float t, const Vec4& color);
    virtual const Vec4* fn_v02();  // the color now
    virtual void fn_v03();
    virtual void fn_v04();
    virtual ~Class_800FE7E4();
};

// The player's damage table (jackmain/unk_800855A8.cpp)
class Class_800855A8 {
public:
    void fn_80085C40(const char* name);  // hits the player with a named amount
    static Class_800855A8* fn_80086A40();
};

// What is under a point (elem/unk_8014928C.cpp)
struct Struct_80149A1C {
    Struct_80149A1C() : unk0(0x8000), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

    unsigned long unk0;  // flags
    Vec unk4;  // push
    int unk10;
};
void fn_80149A1C(Class_8017D3F8* tree, const Vec& p, Class_80149CAC* self, Struct_80149A1C* out, float* water,
                 int a);

// A three-word message (0x1A: a camera mode; 0x1D: a noise; 0x21: a hit landed)
struct Struct_800A60B8_Cam {
    Struct_800A60B8_Cam() {}
    Struct_800A60B8_Cam(int a, int b, int c) : unk0(a), unk4(b), unk8(c) {}

    int unk0;
    int unk4;
    int unk8;
};

// What the pad and the character say this frame
// A stick: where it is, how far it is pushed and which way
struct Struct_800A4FAC_Stick {
    Class_801991F8 unk0;
    float unk8;
    float unkC;
};

struct Struct_800A4FAC {
    Mat unk0;  // the rotation
    Class_800683D4* unk40;  // the character
    float unk44;  // frame time
    Struct_800A4FAC_Stick unk48[3];  // the stick, the other stick, the triggers
    float unk78;  // the camera's heading
    float unk7C;  // the character's heading
    // The buttons: held and pressed this frame (31/30 B, 28/27 A, 26/25 X, 24/23 A, 22/21 L,
    // 18/17 R, 16/15 Y, 14/13 Z)
    bool unk80_31 : 1;
    bool unk80_30 : 1;
    bool unk80_29 : 1;
    bool unk80_28 : 1;
    bool unk80_27 : 1;
    bool unk80_26 : 1;
    bool unk80_25 : 1;
    bool unk80_24 : 1;
    bool unk80_23 : 1;
    bool unk80_22 : 1;
    bool unk80_21 : 1;
    bool unk80_20 : 1;
    bool unk80_19 : 1;
    bool unk80_18 : 1;
    bool unk80_17 : 1;
    bool unk80_16 : 1;
    bool unk80_15 : 1;
    bool unk80_14 : 1;
    bool unk80_13 : 1;
    bool unk80_12 : 1;
    bool unk80_11 : 1;
    bool unk80_10 : 1;
    bool unk80_9 : 1;
    bool unk80_8 : 1;
    bool unk80_7 : 1;
    bool unk80_6 : 1;
    bool unk80_5 : 1;
    bool unk80_4 : 1;
    bool unk80_3 : 1;
    bool unk80_2 : 1;
    bool unk80_1 : 1;
    bool unk80_0 : 1;
    float unk84;  // pitch
    unsigned int unk88_31 : 1;
    unsigned int unk88_30 : 1;  // moved by a path
    unsigned int unk88_29 : 1;  // locked on
    unsigned int unk88_0 : 29;
    int unk8C;
    unsigned int unk90_31 : 1;
    unsigned int unk90_0 : 31;
    int unk94;  // no control
    Struct_800683D4_Params* unk98;  // the character's parameters
    float unk9C;  // the heading it turns to
    Vec unkA0;
    Vec unkAC;  // the character's position
    Vec unkB8;  // how far what it stands on moved
    Vec unkC4;  // how fast it moves
    Vec unkD0;  // how it is being moved
    float unkDC;  // the new heading
    Quat unkE0;
    Quat unkF0;  // the character's rotation
    float unk100;  // the heading it moves along
    float unk104;  // how fast, 0 to 1
    Vec unk108;
    Struct_80149A1C unk114;  // the ground
    float unk128;  // the water's height
    int unk12C;
    int unk130;  // the d-pad, left/right
    std::vector<int> unk134;
    int unk144;
};

// A link from a combat node to the next ones
struct Struct_800BDAAC {
    int unk0;  // if_condition
    std::vector<int> unk4;  // callupSequence
    std::vector<std::string> unk14;  // then_goto
};

// A combat node (from combatScripts.combatNodes)
struct Struct_800A6868 {
    Struct_800A6868() { unk5C = 0; }

    std::string unk0;  // name
    std::string unk10;  // anim
    std::string unk20;
    std::string unk30;  // emote
    float unk40;  // animrate
    int unk44;  // damage
    float unk48;  // knockback
    int unk4C;  // noAutoOrient
    int unk50;  // notifytag
    int unk54;  // useAutoSakai
    int unk58;  // scrollId
    int unk5C;
    void* unk60;  // its animation
    int unk64;  // its sound
    std::vector<Struct_800BDAAC> unk68;
};

// Something a limb has hit (each is hit once per attack)
struct Struct_800ADEE0_Hit {
    Class_80149CAC* unk0;
    int unk4;  // the limb
    int unk8;  // the frame
};

// A bone's sphere
struct Struct_800AD160 {
    Struct_800AD160() : unk0(0.0f, 0.0f, 0.0f), unkC(0.0f) {}
    Struct_800AD160& operator=(const Struct_800AD160& o)
    {
        unk0.unk0 = o.unk0.unk0;
        unk0.unk4 = o.unk0.unk4;
        unk0.unk8 = o.unk0.unk8;
        unkC = o.unkC;
        return *this;
    }

    Vec unk0;
    float unkC;  // radius (0: none)
};

// The player's controller
class Class_800A5794 : public Class_80004D5C {
public:
    Class_800A5794();
    virtual ~Class_800A5794();
    virtual void fn_80006220(Class_800683D4* c, const Struct_8006C170* desc);
    virtual void fn_8006A7FC(const int* msg);
    virtual void fn_8006A804(Struct_8014A904* s);
    virtual int fn_800B81E4();  // the landing sound
    virtual void fn_801916B8();

    int fn_800A4E94(const Vec& from, const Vec& to, Struct_80149624_Hit* hit);  // finds a ladder on the way
    void fn_800A60B8(const Struct_80006514_Msg* m, int armored);  // it is hit
    Struct_800A6868* fn_800A6788(std::string name);  // a combat node
    void fn_800A6868();  // reads the combat nodes
    void fn_800A7BC4();
    void fn_800AD574(const Vec& at);
    void fn_800BDE04();
    void fn_800BE6BC(const char* sound, int a);  // plays a sound
    void fn_800BE930();
    int fn_800A7C54(Struct_800A4FAC* in);  // reads the buttons into the combo history
    int fn_800A84F4(Struct_800A4FAC* in);  // picks the next combat node
    void fn_800B9DF8(Struct_800A4FAC* in, Struct_800A6868* n);  // starts a combat node
    int fn_800BDE64(float r, const Vec& from, const Vec& to, Struct_80149624_Hit* hit, unsigned long mask);
    void fn_800BE7A8(const char* sound);  // the looped sound
    void fn_800A9DB8(Struct_800A4FAC* in);  // reads the pad and the character
    int fn_800AAC28();  // puts the player back where the sim asks
    void fn_800AAE34(float g, Struct_80099B2C* m, Struct_800A4FAC* in, const Vec& push, int a);  // moves it
    void fn_800BCC10(float pitch);
    void fn_800BE394();
    void fn_800AAFA4(Struct_800A4FAC* in, Struct_80099B2C* m, Struct_80149624_Hit* g);  // what it stands on
    int fn_800AB654();  // the idle animation
    void fn_800AB7D4(const Vec& at);
    void fn_800AB9AC();
    void fn_800B2924(Struct_800A4FAC* in, Struct_80099B2C* m);  // lands
    void fn_800BE598(float volume, const char* sound, int a);
    int fn_800BEEFC();
    void fn_800ABAD4(Struct_800A4FAC* in);  // on the ground
    void fn_800BA4CC(Struct_800A4FAC* in, int a);
    int fn_800BCA40();  // in water
    void fn_800B32D4(Struct_800A4FAC* in, Struct_80149624_Hit* g);
    void fn_800BE458(Struct_800A4FAC* in, Struct_80099B2C* m);
    int fn_800AC850(Struct_800A4FAC* in);  // jumps
    int fn_800ACB44(Struct_800A4FAC* in);  // starts a combo
    int fn_800ACC48(Struct_800A4FAC* in);  // the bow
    int fn_800ACEB0(Struct_800A4FAC* in);  // guards
    Struct_800AD160 fn_800AD160(const char* bone);  // a bone's sphere
    int fn_800AD27C(Struct_800A4FAC* in, const Struct_80149624_Hit* h);  // the sword hits
    void fn_800AD580(const Vec& at);
    void fn_800ADA30(const Vec& at);
    void fn_800BEBC4(float r, Vec p, const void* msg, int a);  // tells everything around
    int fn_800ADEE0(Struct_800A4FAC* in);  // kicks and punches
    int fn_800BE288(int limb, Class_80149CAC* o);  // the limb has hit it already
    void fn_800BDF0C();  // a punch's sound
    void fn_800BDFD0();  // a kick's sound
    void fn_800BE018();  // a sword swing's sound
    void fn_800AF0D8(int limb);  // forgets what a limb has hit
    int fn_800AF188(Struct_800A4FAC* in);  // the sword's blade
    void fn_800AF8D8(Struct_800A4FAC* in);  // attacking
    int fn_800BEB30();
    void fn_800B0098(Struct_800A4FAC* in);  // on a ladder
    void fn_800B8924(Struct_800A4FAC* in, int a);
    int fn_800B10C4(Struct_800A4FAC* in);  // starts a roll
    void fn_800B12D4(Struct_800A4FAC* in);  // rolling
    void fn_800B1620(Struct_800A4FAC* in);  // knocked back
    void fn_800B1BE4(Struct_800A4FAC* in);  // in the air
    void fn_800B2654(Struct_800A4FAC* in);  // sliding down a slope
    void fn_800B8304(float r, float a, float b, Class_800683D4* c, int damage);  // a shock wave
    void fn_800B3538();  // how long the pad has been left alone
    int fn_800B3628();  // a hit landed: freezes the game
    void fn_800B40AC(Struct_800A4FAC* in);  // the states
    void fn_800B3B84();  // touches what it stands in
    void fn_800BE4D4(Struct_800A4FAC* in);
    void fn_800B3C94(Struct_800A4FAC* in);  // carried
    int fn_800B3DA8(Struct_800A4FAC* in);  // grabs a pole
    void fn_800BEC14();  // puts its shirt back on
    int fn_800BECCC(Struct_800A4FAC* in);
    void fn_800BED8C();
    void fn_800BEE6C();
    int fn_800BEC7C(Struct_800A4FAC* in);
    void fn_800BB6D0();
    void fn_800BB51C();
    void fn_800BABCC(Struct_800A4FAC* in);
    int fn_800BA1D4(Struct_800A4FAC* in);
    int fn_800BEA34(Struct_800A4FAC* in);
    int fn_800BEEF4(Struct_800A4FAC* in);
    int fn_800BB824(Struct_800A4FAC* in);
    void fn_800BBAF0(Struct_800A4FAC* in);
    void fn_800B8E58(Struct_800A4FAC* in);
    void fn_800BA8F8(Struct_800A4FAC* in);
    void fn_800B9650(Struct_800A4FAC* in);  // shoots an arrow
    void fn_800BCE84();
    void fn_800BCFA4();
    void fn_800BC134();
    void fn_800BC6A4();
    Vec fn_800BCDA4();
    void fn_800BEF6C(float a, float b);
    void fn_800BF00C();
    void fn_800BDE5C(int s);
    int fn_800BDEC0(float t, const Vec& from, const Vec& to, Struct_80149624_Hit* hit);
    int fn_800BE11C(Struct_800A4FAC* in);
    int fn_800BE190(Struct_800A4FAC* in);
    int fn_800BE254(Struct_800A4FAC* in);
    void fn_800BE27C();
    void fn_800BE350();
    void fn_800BE860(float a);
    void fn_800BEF68();
    // --- members ---

    Class_800F05D8* unk84;  // the music's volume, in slow motion
    int unk88;  // slow motion
    Class_800FE1A0 unk8C;
    int unk98;  // the ladder step
    int unk9C;
    int unkA0;
    int unkA4;
    float unkA8;
    std::vector<Struct_800ADEE0_Hit> unkAC;  // what the limbs have hit
    std::list<Struct_800A6868*> unkBC;  // the combat nodes
    Struct_800A6868* unkC4;  // the node it is in
    Struct_800A6868* unkC8;  // the next one
    int unkCC;
    int unkD0;
    std::vector<int> unkD4;  // the inputs of the last frames
    int unkE4;
    int unkE8;
    int unkEC;
    int unkF0;
    int unkF4;
    Class_800FE1A0 unkF8;
    Class_800FE1A0 unk104;
    Class_80149CAC* unk110;  // the ladder
    Class_80149CAC* unk114;  // the rung it climbs to
    Class_80149CAC* unk118;  // the rung it is on
    float unk11C;
    float unk120;
    float unk124;
    float unk128;
    int unk12C;  // state
    int unk130;
    float unk134;
    float unk138;  // time in the level
    char unk13C[0x4];
    float unk140;
    Vec unk144;  // the ground's normal
    Vec unk150;  // the velocity of what it stood on, last frame
    int unk15C;
    float unk160;
    int unk164;
    float unk168;
    int unk16C;
    char unk170[0xC];
    Quat unk17C;
    Vec unk18C;  // the roll's velocity
    int unk198;
    int unk19C;
    int unk1A0;
    int unk1A4;  // armed
    int unk1A8;
    int unk1AC;
    int unk1B0;
    int unk1B4;
    char unk1B8[0x4];
    int unk1BC;
    Quat unk1C0;  // the rotation of what it stands on, last frame
    float unk1D0;
    unsigned int unk1D4_0 : 1;
    unsigned int unk1D4_1 : 31;
    int unk1D8;
    Class_801452A8* unk1DC;  // the looped sound
    int unk1E0;
    float unk1E4;
    float unk1E8;
    char unk1EC[0x4];
    float unk1F0;
    float unk1F4;
    int unk1F8;  // the attack's damage
    void* unk1FC;  // its shirtless model
    int unk200;
    float unk204;
};

// Tunables (most read from "controlSettings")
float lbl_803BEB00 = 0.0f;
float lbl_803BEB04 = 0.3f;
float lbl_803BEB08 = 0.5f;
float lbl_803BEB0C = 1.0f;
float lbl_803BEB10 = 0.3f;
float lbl_803BEB14 = 1.0f;
int lbl_803BEB18 = 1;  // slashDamage
int lbl_803BEB1C = 4;  // overheadDamage
int lbl_803BEB20 = 2;  // coinHonor
float lbl_803BEB24 = 15.0f;  // maxVengeanceTime
float lbl_803BEB28 = 16.0f;  // airAkuSpeedBoost
float lbl_803BEB2C = 2.5f;  // jump height
float lbl_803BEB30 = 4.0f;
float lbl_803BEB34 = 4.0f;
int lbl_803BEB38 = 500;  // doubleJumpAttackDamage
float lbl_803BEB3C = 1.0f;
int lbl_803BEB40 = 10;  // shurikenDamage
int lbl_803BEB44 = 25;  // arrowDamage
float lbl_803BEB48 = 0.25f;  // hitRumbleDuration
float lbl_803BEB4C = 1.0f;  // hitRumbleStrength
float lbl_803BEB50 = 0.2f;  // jumpRumbleDuration
float lbl_803BEB54 = 1.0f;  // jumpRumbleStrength
float lbl_803BEB58 = 0.2f;  // damageRumbleDuration
float lbl_803BEB5C = 1.0f;  // damageRumbleStrength
float lbl_803BEB60 = 30.0f;  // jumpAttackADamage
float lbl_803BEB64 = 40.0f;  // jumpAttackBDamage
int lbl_803BEB68 = 20;  // smallSushiValue
int lbl_803BEB6C = 100;  // largeSushiValue
int lbl_803BEB70 = 3;  // smallStarsValue
int lbl_803BEB74 = 5;  // largeStarsValue
int lbl_803BEB78 = 3;  // smallArrowValue
int lbl_803BEB7C = 5;  // largeArrowValue
int lbl_803BEB80 = 4;
float lbl_803BEB84 = 4.0f;
float lbl_803BEB88 = 0.05f;  // uiPadSensitivity
float lbl_803BEB8C = 0.25f;  // perHitHonorCost
Class_8008A768* lbl_803BEB90 = 0;  // the bow
Class_80089A78* lbl_803BEB94 = 0;  // the sword

Class_80088784* lbl_803BEB98 = 0;  // the armor
Class_8008DA04* lbl_803BEB9C = 0;  // the lock-on reticle
int lbl_803BEBA0 = 0;
int lbl_803BEBA4 = 0;
int lbl_803BEBA8 = 0;
unsigned int lbl_803BEBAC = 0;
unsigned int lbl_803BEBB0 = 0;
unsigned int lbl_803BEBB4 = 0;
float lbl_803BEBB8 = 3.0f;  // maxFallDuration
float lbl_803BEBBC = 0.0f;  // how fast it moves, smoothed
int lbl_803BEBC0 = 0;
int lbl_803BEBC4 = 0;
int lbl_803BEBC8 = 0;
int lbl_803BEBCC = 0;
float lbl_803BEBD0 = 0.0f;  // the pitch it looks at
int lbl_803BEBD4 = 0;  // it was locked on
int lbl_803BEBD8 = 0;  // hits in a row while down
int lbl_803BEBDC = 0;
int lbl_803BEBE0 = 0;

// Rotates a vector by a quaternion
static inline Vec fn_800A4E94_inline3(const Quat& q, const Vec& v)
{
    Vec r;
    q.fn_8018E92C(v, r);
    return r;
}

static inline Vec fn_800A4E94_inline4() { return Vec(0.0f, 0.0f, -1.0f); }  // down (as unk_800A0344.cpp's)

static inline Vec fn_800A4E94_inline5() { return Vec(0.0f, 0.0f, 1.0f); }  // up
static inline Vec fn_800A4E94_inline6() { return Vec(0.0f, 1.0f, 0.0f); }  // forward

static inline float fn_800A4E94_inline(float a, float lo, float hi)  // wraps an angle
{
    float r = fmodf(a - lo, hi - lo);
    if (r < 0.0f) {
        r += hi - lo;
    }
    return r + lo;
}

static inline float fn_800A4E94_inline2(float x, float lo, float hi)  // clamps
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

int Class_800A5794::fn_800A4E94(const Vec& from, const Vec& to, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 26 of 70 instructions differ
    // (ours has 1 fewer), starting before the call to fn_80149624.
    float r = 0.0f;
    int n = 0;
    int h = fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, r, r, r, 0x20, hit);
    do {
        if (!h || (hit->unk3C->unk88 & 0x10)) {
            break;
        }
        Vec p = from + (to - from) * hit->unk18;
        Vec q = to;
        n++;
        h = fn_80149624((Class_8017D3F8*)lbl_803C020C->things, hit->unk3C, p, q, r, r, r, 0x20, hit);
    } while (n <= 15);
    return h;
}

void fn_800A4FAC(Struct_800A4FAC* in)  // turns the character
{
    // NON-MATCHING: 22 of 406 instructions differ (ours has 1 fewer), starting before the call to
    // fmodf.
    float most = in->unk44 * 13.08997f;
    float turn;
    if (in->unk88_30) {
        in->unk9C = in->unk100;
        turn = fn_800A4E94_inline(in->unk100 - in->unk7C, -3.1415927f, 3.1415927f);
    } else {
        if (!in->unk88_29 && in->unk40->fn_8006B860()) {
            if (0.25f < in->unk48[1].unk8) {
                in->unk9C = fn_800A4E94_inline(in->unk48[1].unkC + 3.1415927f, -3.1415927f, 3.1415927f);
                most = in->unk48[1].unk8 * 2.6179938f * in->unk44;
            }
        } else if (!in->unk88_29 && in->unk48[0].unk8 > 0.25f) {
            in->unk9C = in->unk48[0].unkC;
        } else {
            static Class_801960B8_Ref<Class_800683D4> target;
            bool find = false;
            if (in->unk88_29) {
                if (!lbl_803BEBD4 || !target.fn_801960B8_inline2()) {
                    find = true;
                }
            }
            lbl_803BEBD4 = in->unk88_29;
            Class_800683D4* boss = 0;
            if (!in->unk8C && find) {
                boss = lbl_803BEB9C->unk40.fn_801960B8_inline2();
                bool near = false;
                float h;
                if (boss) {
                    Vec d = boss->fn_8014A2F0() - in->unk40->fn_8014A2F0();
                    if (d.fn_80194800_inline2() < 225.0f) {
                        near = true;
                        h = fn_800FCC50(d);
                    }
                }
                if (near) {
                    in->unk9C = h;
                } else {
                    in->unk9C = fn_800FCC7C(in->unk40->fn_8014A354());
                }
            }
            target.fn_801960B8_inline3(boss);
        }
        if (in->unk144) {
            float ax = fabsf(in->unk48[0].unk0.unk0);
            float ay = fabsf(in->unk48[0].unk0.unk4);
            float fx;
            if (ax > 0.25f) {
                fx = (ax - 0.25f) / 0.75f;
            } else {
                fx = 0.0f;
            }
            float fy;
            if (ay > 0.25f) {
                fy = (ay - 0.25f) / 0.75f;
            } else {
                fy = 0.0f;
            }
            float s;
            if (ay != 0.0f) {
                s = in->unk48[0].unk0.unk4 / ay;
            } else {
                s = 0.0f;
            }
            Class_800683D4* boss = lbl_803BEB9C->unk40.fn_801960B8_inline2();
            if (boss && fx + fy < 0.125f) {
                Vec d = boss->fn_8014A2F0() - in->unk40->fn_8014A2F0();
                lbl_803BEBD0 = (fn_800FCCB4(d) - lbl_803BEBD0) * 10.0 * in->unk44 + lbl_803BEBD0;
                in->unk9C = fn_800FCC50(d);
                most = in->unk44 * 10.0f;
            } else {
                float p = lbl_803BEBD0 + (-s * fy * 100.0 * 0.01745329238474369 * in->unk44);
                lbl_803BEBD0 = fn_800A4E94_inline2(p, -1.0470928f, 1.0470928f);
                most = fx * 100.0 * 0.01745329238474369 * in->unk44;
            }
        } else {
            lbl_803BEBD0 = 0.0f;
        }
        float t = fn_800A4E94_inline(in->unk9C - in->unk7C, -3.1415927f, 3.1415927f) * most;
        in->unk84 = lbl_803BEBD0;
        if (in->unk12C) {
            t *= 0.25f;
        }
        turn = fn_800A4E94_inline2(t, -most, most);
    }
    in->unkDC = turn + in->unk7C;
    in->unkE0 = fn_800FC630(in->unkDC, 0.0f, 0.0f);
}

void fn_800A5604(Struct_800A4FAC* in)  // which way and how fast it moves
{
    if (in->unk88_30) {
        const Vec& d = in->unkD0;
        float l = fn_80194800_inline6(d.unk0 * d.unk0 + d.unk4 * d.unk4);
        if (0.01f < l) {
            in->unk100 = fn_800FCC24(in->unkD0);
            float s = l / (in->unk98->unk118 * in->unk44);
            in->unk104 = s;
            if (1.0f < s) {
                in->unk104 = 1.0f;
            }
        } else {
            in->unk100 = in->unk7C;
            in->unk104 = 0.0f;
        }
    } else {
        float speed;
        if (0.5f < in->unk48[0].unk8) {
            speed = (in->unk48[0].unk8 - 0.5f) * 2.0f;
        } else {
            speed = 0.0f;
        }
        in->unk100 = !(speed == 0.0f) ? in->unk48[0].unkC : in->unk7C;
        fn_80194440(&lbl_803BEBBC, speed, in->unk44, 2.0f);
        in->unk104 = fn_800A4E94_inline2(lbl_803BEBBC, 0.0f, 1.0f);
    }
    in->unk108 = fn_800FCD74(in->unk100, 0.0f);
}

Class_800A5794::Class_800A5794() : unk84(0), unk88(0), unk9C(0), unkA0(0), unkA8(0.0f), unkA4(0), unkC4(0), unkC8(0), unkCC(0), unkD0(0), unkE4(0), unk140(3.4028235e38f), unk11C(0.0f), unk120(0.0f), unk124(0.0f), unk128(0.0f), unk134(0.0f), unk130(1), unk110(0), unk114(0), unk118(0), unk12C(1)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 222 of 585 instructions differ
    // (ours has 13 fewer), starting before the call to __14Class_80004D5C.
    
    Vec& r = unk144;
    r.unk0 = 0.0f;
    r.unk4 = 0.0f;
    r.unk8 = 1.0f;
    Vec& ref = unk150;
    ref.unk0 = 0.0f;
    ref[2] = 0.0f;
    ref.unk4 = 0.0f;
    unk168 = 0.0f;
    unk15C = 0;
    unk164 = 0;
    unk16C = 0;
    unk17C = fn_800FC630(0.0f, 0.0f, 0.0f);
    unk1C0.unk0 = 0.0f;
    unk198 = 0;
    unk19C = 0;
    unk1A0 = 0;
    unk1A4 = 0;
    unk1AC = 0;
    unk1B0 = 0;
    unk1B4 = 0;
    unk1BC = 0;
    __typeof__(unk1C0)& q = unk1C0;
    q.unk4 = 0.0f;
    q.unk8 = 0.0f;
    q.unkC = 1.0f;
    unk204 = 0.0f;
    unk1D0 = 0.0f;
    unk1E4 = 0.0f;
    unk1E8 = 0.0f;
    unk1F4 = 0.0f;
    unk1F0 = 1.0f;
    unk200 = 0;
    unk1D8 = 0;
    unk1DC = 0;
    unk1E0 = 0;
    unk1FC = 0;
    unk1D4_0 = 0;
    Class_800FBE84 t("controlSettings");
    lbl_803BEB14 = 0.25f;
    lbl_803BEB60 = t.fn_800FBE84_inline("jumpAttackADamage", lbl_803BEB60);
    lbl_803BEB64 = t.fn_800FBE84_inline("jumpAttackBDamage", lbl_803BEB64);
    lbl_803BEB18 = t.fn_800FBE84_inline("slashDamage", lbl_803BEB18);
    lbl_803BEB1C = t.fn_800FBE84_inline("overheadDamage", lbl_803BEB1C);
    lbl_803BEB20 = t.fn_800FBE84_inline("coinHonor", lbl_803BEB20);
    lbl_803BEB24 = t.fn_800FC214("maxVengeanceTime", lbl_803BEB24);
    lbl_803BEB68 = t.fn_800FBE84_inline("smallSushiValue", lbl_803BEB68);
    lbl_803BEB6C = t.fn_800FBE84_inline("largeSushiValue", lbl_803BEB6C);
    const char* key;
    if (g_pMissionTracker->unk4CF0 != 0) {
        if (g_pMissionTracker->unk4CF0 != 1) {
        lbl_803BEB70 = t.fn_800FBE84_inline("smallStarsValue_H", lbl_803BEB70);
        lbl_803BEB74 = t.fn_800FBE84_inline("largeStarsValue_H", lbl_803BEB74);
        lbl_803BEB78 = t.fn_800FBE84_inline("smallArrowValue_H", lbl_803BEB78);
        key = "largeArrowValue_H";
    } else {
        lbl_803BEB70 = t.fn_800FBE84_inline("smallStarsValue", lbl_803BEB70);
        lbl_803BEB74 = t.fn_800FBE84_inline("largeStarsValue", lbl_803BEB74);
        lbl_803BEB78 = t.fn_800FBE84_inline("smallArrowValue", lbl_803BEB78);
        key = "largeArrowValue";
    }
    } else {
        lbl_803BEB70 = t.fn_800FBE84_inline("smallStarsValue_E", lbl_803BEB70);
        lbl_803BEB74 = t.fn_800FBE84_inline("largeStarsValue_E", lbl_803BEB74);
        lbl_803BEB78 = t.fn_800FBE84_inline("smallArrowValue_E", lbl_803BEB78);
        key = "largeArrowValue_E";
    }
    lbl_803BEB7C = t.fn_800FBE84_inline(key, lbl_803BEB7C);
    lbl_803BEB28 = t.fn_800FC214("airAkuSpeedBoost", lbl_803BEB28);
    lbl_803BEB88 = t.fn_800FC214("uiPadSensitivity", lbl_803BEB88);
    lbl_803BEB48 = t.fn_800FC214("hitRumbleDuration", lbl_803BEB48);
    lbl_803BEB4C = t.fn_800FC214("hitRumbleStrength", lbl_803BEB4C);
    lbl_803BEB50 = t.fn_800FC214("jumpRumbleDuration", lbl_803BEB50);
    lbl_803BEB54 = t.fn_800FC214("jumpRumbleStrength", lbl_803BEB54);
    lbl_803BEB58 = t.fn_800FC214("damageRumbleDuration", lbl_803BEB58);
    lbl_803BEB5C = t.fn_800FC214("damageRumbleStrength", lbl_803BEB5C);
    lbl_803BEB38 = t.fn_800FBE84_inline("doubleJumpAttackDamage", lbl_803BEB38);
    lbl_803BEB40 = t.fn_800FBE84_inline("shurikenDamage", lbl_803BEB40);
    lbl_803BEB44 = t.fn_800FBE84_inline("arrowDamage", lbl_803BEB44);
    lbl_803BEB8C = t.fn_800FC214("perHitHonorCost", lbl_803BEB8C);
    lbl_803BEBB8 = t.fn_800FC214("maxFallDuration", lbl_803BEBB8);
    unkF0 = 0;
    unkE8 = 0;
    unkF4 = 50;
    unkEC = 50;
    fn_800BDE04();
    lbl_803BFA3C = (int)t.fn_800FC214("maxSurroundingCritter", 10.0f);
}

// Knocks it away from a point
static inline void fn_800A60B8_inline(Class_800A5794* self, const Vec& from)
{
    self->Class_8006BB78::unk0 = Vec(0.0f, 0.0f, 0.0f);
    Vec d = self->unk28->fn_8014A2F0() - from;
    float l = d.fn_80194800_inline2();
    if (l != 0.0f) {
        float s = fn_80194800_inline(l);
        d.unk0 *= s;
        d.unk4 = d.unk4 * s;
    }
    float up = fn_80194800_inline6(lbl_803BEB2C * 4.0f * 50.0f) + 0.0f;
    Vec v(d.unk0 * 4.0f, d.unk4 * 4.0f, up);
    Struct_8000E52C_Push push(self->unk28, v, 0);
    self->fn_8006A7FC((const int*)&push);
}

void Class_800A5794::fn_800A60B8(const Struct_80006514_Msg* m, int armored)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; the original copies a struct
    // field by field where ours copies words; 231 of 436 instructions differ (ours has 19 fewer),
    // starting before the call to Class_80088784::fn_80088C84.
    int damage = armored ? lbl_803BEB98->fn_80088C84(m->unk18) : m->unk18;
    Vec at = m->unk8;
    const Vec* p = &m->unk8;
    if (m->unk4) {
        p = &m->unk4->unk7C;
    }
    Vec src = *p;
    Class_800683D4* c = unk28;
    Vec d = src - c->unk7C;
    float rel = fn_800A4E94_inline(fn_800FCC50(d) - fn_800FCC7C(unk28->fn_8014A354()), -3.1415927f,
                                   3.1415927f);
    if (c->unk1B8) {
        return;
    }
    c->unk254 = 60;
    c->fn_8006B58C(damage);
    fn_800BE930();
    fn_800AD574(at);
    if (unk12C == 18) {
        unk1A0 = 0;
        lbl_803BEB94->fn_8008A6F0();
        lbl_803BEB94->fn_8008A6A4();
    }
    if (c->unk22C < 1 && c->unk18C != 99) {
        unk12C = 4;
        c->fn_8006AEFC(99, 4);
        return;
    }
    if (unk12C == 19) {
        return;
    }
    ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800A60B8_Cam(0x1A, 0, 0));
    fn_800BE6BC("characters/jack3/sounds/damage_01", 0);
    if (unk12C == 6) {
        return;
    }
    if (unk12C == 0) {
        int a = unk28->unk18C;
        if ((a - 0xEA) < 2) {
            return;
        }
        int anim = 0;
        if ((unsigned int)(a - 0x28) < 3) {
            anim = 0xEA;
        } else if ((unsigned int)(a - 0x25) < 3) {
            anim = 0xEB;
        }
        if (anim) {
            fn_80006428(anim, 0xD);
            c->unk138->fn_800F4E98(1.5f);
            c->unk138->fn_800F4ED8(1.0f, 0);
            c->unk138->unk54 = c->fn_80191558_inline5()->unk18 * 2.0f;
            return;
        }
    }
    if (unk12C == 1) {
        fn_800A60B8_inline(this, src);
        return;
    }
    if (unk12C == 15) {
        return;
    }
    unk12C = 13;
    if ((unsigned int)(unk28->unk18C - 0xE6) >= 4) {
        lbl_803BEBD8 = 0;
    } else {
        if (2 < ++lbl_803BEBD8) {
            fn_800A60B8_inline(this, src);
            lbl_803BEBD8 = 0;
            return;
        }
    }
    if (fabsf(rel) < 1.5707964f) {
        if (unk1A4) {
            c->fn_8006AEFC(0xE7, 5);
        } else {
            c->fn_8006AEFC(0xE6, 5);
        }
    } else {
        if (unk1A4) {
            c->fn_8006AEFC(0xE9, 5);
        } else {
            c->fn_8006AEFC(0xE8, 5);
        }
    }
    c->unk138->unk54 = c->fn_80191558_inline5()->unk18 * 10.0f;
}

Struct_800A6868* Class_800A5794::fn_800A6788(std::string name)
{
    std::list<Struct_800A6868*>::iterator it;
    for (it = unkBC.begin(); it != unkBC.end(); ++it) {
        Struct_800A6868* e = *it;
        if (e->unk0 == name) {
            return e;
        }
    }
    return 0;
}

void Class_800A5794::fn_800A6868()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes larger; 165 of 1239 instructions
    // differ (ours has 11 fewer), starting before the call to lua_pushstring.
    lua_State* L = lbl_803C00A4;
    Struct_800683D4_Params* params = unk28->unk134;
    lua_pushstring(L, "combatScripts");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "combatNodes");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        Class_800FBE84 t("combatScripts.combatNodes");
        t.fn_800FBD6C(name);
        Struct_800A6868* n = new Struct_800A6868;
        n->unk0 = fn_80192888(std::string(name));
        n->unk10 = fn_80192888(std::string(t.fn_800FC2A4("anim", "")));
        n->unk30 = fn_80192888(std::string(t.fn_800FC2A4("emote", "")));
        n->unk60 = fn_800D408C(params, n->unk10.c_str());
        std::string sound(t.fn_800FC2A4("sound", ""));
        n->unk64 = fn_800D4114(params, sound.empty() ? n->unk10.c_str() : sound.c_str());
        n->unk40 = t.fn_800FC214("animrate", 1.0f);
        n->unk44 = (int)t.fn_800FC214("damage", 1.0);
        n->unk48 = t.fn_800FC214("knockback", 0.0f);
        n->unk4C = t.fn_800FC140("noAutoOrient", 0);
        n->unk50 = (int)t.fn_800FC214("notifytag", 0.0) == 1;
        n->unk54 = t.fn_800FC140("useAutoSakai", 0);
        n->unk58 = t.fn_800FBE84_inline("scrollId", 0x7FFFFFFF);
        for (int i = 0;; i++) {
            Class_800FBE84 lt("combatScripts.combatNodes");
            char buf[256];
            sprintf(buf, "%s.link%d", name, i);
            if (!lt.fn_800FBD6C(buf)) {
                break;
            }
            Struct_800BDAAC link;
            link.unk0 = (int)lt.fn_800FC214("if_condition", 0.0);
            if (link.unk0 == 0) {
                Class_800FBE84 seq(lt, "callupSequence");
                for (int k = 0; k < seq.fn_800FC338(); k++) {
                    if (seq.fn_800FC3C4(k) == 2) {
                        link.unk4.push_back((int)seq.fn_800FC51C(k, 0.0));
                    }
                }
            }
            strcpy(buf, lt.fn_800FC2A4("then_goto", 0));
            char* tok = strtok(buf, " \t\r\n");
            while (tok) {
                if (!strcmp(tok, "or")) {
                    tok = strtok(0, " \t\r\n");
                    continue;
                }
                std::string s(tok);
                s = fn_80192888(s);
                link.unk14.push_back(s);
                tok = strtok(0, " \t\r\n");
            }
            n->unk68.push_back(link);
        }
        unkBC.push_back(n);
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

void Class_800A5794::fn_800A7BC4()
{
    std::list<Struct_800A6868*>::iterator it;
    for (it = unkBC.begin(); it != unkBC.end(); ++it) {
        delete *it;
    }
    unkBC.clear();
}


// A button with the stick's direction
static inline int fn_800A7C54_inline(int b, float x, float y)
{
    int v = b;
    if (fabsf(x) <= fabsf(y)) {
        if (fabsf(x) < fabsf(y)) {
            if (-0.5f > y) {
                v = b | 0x10000;
            } else if (0.5f < y) {
                v = 0x8000 | b;
            }
        }
    } else if (x < -0.5f) {
        v = b | 0x2000;
    } else if (0.5f < x) {
        v = b | 0x4000;
    }
    return v;
}

// A button press that is used up (it doesn't count again until it is let go)
static inline bool fn_800A9DB8_inline(Class_80199134* pad, int i)
{
    if (pad->fn_80199134_inline3(i) && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return true;
    }
    return false;
}

int Class_800A5794::fn_800A7C54(Struct_800A4FAC* in)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; an if/else is laid out the
    // other way round; 233 of 552 instructions differ (ours has 12 fewer), starting before the call
    // to __builtin_new.
    int busy = lbl_803BEBDC;
    if (!busy) {
        lbl_803BEBDC = 1;
        bool expired = false;
        if (0 < lbl_803BEBE0) {
            lbl_803BEBE0--;
            expired = lbl_803BEBE0 == 0;
        }
        if (expired || 32 < unkD4.size()) {
            lbl_803BEBE0 = busy;
            unkD4.erase(unkD4.begin(), unkD4.end());
        }
        float x = in->unk48[0].unk0.unk0;
        float y = in->unk48[0].unk0.unk4;
        if (in->unk80_27) {
            unsigned int v = fn_800A7C54_inline(1, x, y);
            lbl_803BEBE0 = 30;
            unkD4.push_back(v);
        }
        if (in->unk80_25) {
            unkCC = 2;
            int v = fn_800A7C54_inline(2, x, y);
            lbl_803BEBE0 = 30;
            unkD4.push_back(v);
        }
        if (in->unk80_30) {
            Class_80199134* pad = fn_801967A8(lbl_803BFF44);
            fn_800A9DB8_inline(pad, 1);
            int v = fn_800A7C54_inline(4, x, y);
            lbl_803BEBE0 = 30;
            unkD4.push_back(v);
        }
        unkC4 = fn_800A6788(std::string("base_combat_node"));
        Struct_800BDAAC* found = 0;
        for (unsigned int i = 0; unkC4->unk68.size() > i; i++) {
            Struct_800BDAAC& l = unkC4->unk68[i];
            if (l.unk0 == 0) {
                unsigned int n = l.unk4.size();
                if (n && unkD4.size() >= n) {
                    const unsigned int* a = (const unsigned int*)l.unk4.begin();
                    const unsigned int* b = (const unsigned int*)unkD4.begin() + (unkD4.size() - n);
                    unsigned int k;
                    for (k = 0; k < n; k++) {
                        unsigned int u = a[k];
                        unsigned int v = b[k];
                        if (u != v && ((u & 0x1E000) || !(v & 0x1E000) || (v & 0xFFFE1FFF) != u)) {
                            break;
                        }
                    }
                    if (k >= l.unk4.size()) {
                        found = &l;
                        break;
                    }
                }
            }
        }
        if (!(!found)) {
            if (!strcmp(found->unk14[0].c_str(), "jack_gone_mad")) {
                lbl_803BEBC4 = !lbl_803BEBC4;
                unkC4 = 0;
                unkD4.erase(unkD4.begin(), unkD4.end());
                lbl_803BEBE0 = 0;
                return 0;
            }
            unk9C = 0;
            Struct_800A6868* n = fn_800A6788(std::string(found->unk14[0].c_str()));
            if (n->unk58 == -1 || ((int*)((char*)g_pMissionTracker + 0x1DB4))[n->unk58 + 8]) {
                fn_800B9DF8(in, n);
            }
            unkD4.erase(unkD4.begin(), unkD4.end());
            lbl_803BEBE0 = 0;
        } else {
            unkC4 = 0;
        }
    }
    lbl_803BEBDC = 0;
    return unkC4 != 0;
}

int lbl_803BEBE4 = 0;  // frames before the next combo input counts

int Class_800A5794::fn_800A84F4(Struct_800A4FAC* in)
{
    // NON-MATCHING: 284 of 1337 instructions differ (ours has 16 more), starting before the call to
    // fn_801967A8.
    if (!in->unk80_22) {
        if (lbl_803BEBE4) {
            if (in->unk80_27 || in->unk80_25) {
                unkE4 = 1;
            }
            lbl_803BEBE4--;
        }
        if (unkE4) {
            return 0;
        }
    }
    if ((in->unk80_22 || (!lbl_803BEBE4 && unkC4)) && !unkC8) {
        for (unsigned int i = 0; i < unkC4->unk68.size(); i++) {
            Struct_800BDAAC& l = unkC4->unk68[i];
            unsigned long c = l.unk0;
            if (!c) {
                continue;
            }
            if ((c & 0x200000) && !unk1A4) {
                c &= ~0x200000;
            }
            if ((c & 1) && in->unk80_27) {
                unkCC = 0;
                int k = in->unk80_27;
                Class_80199134* pad = fn_801967A8(lbl_803BFF44);
                fn_800A9DB8_inline(pad, k);
                c &= ~1;
            }
            if ((c & 2) && in->unk80_25) {
                unkCC = 2;
                int k = in->unk80_25;
                Class_80199134* pad = fn_801967A8(lbl_803BFF44);
                fn_800A9DB8_inline(pad, k);
                c &= ~2;
            }
            if ((c & 4) && in->unk80_30) {
                c &= ~4;
            }
            if ((c & 8) && in->unk80_15) {
                c &= ~8;
            }
            if ((c & 0x10) && in->unk80_21) {
                c &= ~0x10;
            }
            Class_801991F8 st(in->unk48[0].unk0);
            if (c & 0x2000) {
                if (fabsf(st.unk0) > fabsf(st.unk4) && st.unk0 < -0.5f) {
                    c &= ~0x2000;
                }
            } else if (c & 0x4000) {
                if (fabsf(st.unk0) > fabsf(st.unk4) && st.unk0 > 0.5f) {
                    c &= ~0x4000;
                }
            } else if (c & 0x8000) {
                if (fabsf(st.unk4) > fabsf(st.unk0) && st.unk4 > 0.5f) {
                    c &= ~0x8000;
                }
            } else if ((c & 0x10000) && fabsf(st.unk4) > fabsf(st.unk0) && st.unk4 < -0.5f) {
                c &= ~0x10000;
            }
            if (lbl_803BFEB0.fn_80183234_inline()) {
                fn_8015C014(1.5f, in->unkAC, lbl_803891C4);
            }
            int r = 0;
            if (c & 0x20) {
                Vec d = in->unkE0.fn_8018EF1C() * 1.5f;
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        c &= ~0x20;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c & 0x40) {
                Vec d = -in->unkE0.fn_8018EF1C() * 1.5f;
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        c &= ~0x40;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c & 0x100) {
                Vec d = in->unkE0.fn_8018EECC() * 1.5f;
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        unk128 = fn_800A4E94_inline(fn_800FCC50(d) + 1.5707964f, -3.1415927f, 3.1415927f);
                        c &= ~0x100;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c & 0x80) {
                Vec d = -in->unkE0.fn_8018EECC() * 1.5f;
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        unk128 = fn_800A4E94_inline(fn_800FCC50(d) - 1.5707964f, -3.1415927f, 3.1415927f);
                        c &= ~0x80;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            // The diagonals clear the right-hand bit (0x100), not their own
            if (c & 0x200) {
                Vec d = in->unkE0.fn_8018EF1C() + -in->unkE0.fn_8018EECC();
                fn_vecops_inline2(d, 1.5f);
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        c &= ~0x100;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c & 0x800) {
                Vec d = in->unkE0.fn_8018EF1C() + in->unkE0.fn_8018EECC();
                fn_vecops_inline2(d, 1.5f);
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        c &= ~0x100;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c & 0x400) {
                Vec d = -in->unkE0.fn_8018EF1C() + -in->unkE0.fn_8018EECC();
                fn_vecops_inline2(d, 1.5f);
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        c &= ~0x100;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c & 0x1000) {
                Vec d = -in->unkE0.fn_8018EF1C() + in->unkE0.fn_8018EECC();
                fn_vecops_inline2(d, 1.5f);
                Struct_80149624_Hit h;
                r = fn_800BDE64(0.125f, in->unkAC, in->unkAC + d, &h, 0x10);
                if (r) {
                    Class_800683D4* o = (Class_800683D4*)h.unk3C->fn_8014A2D8();
                    if (o && o->unk134->unk1B4 == 0) {
                        c &= ~0x100;
                    }
                }
                if (lbl_803BFEB0.fn_80183234_inline()) {
                    fn_8015BC74(in->unkAC, in->unkAC + d, r ? lbl_80389174 : lbl_80389184, 1);
                    fn_8015C014(0.125f, in->unkAC + d, r ? lbl_80389174 : lbl_80389184);
                }
            }
            if (c == 0) {
                Struct_800A6868* best = fn_800A6788(std::string(l.unk14[0].c_str()));
                if (best) {
                    for (unsigned int k = 1; l.unk14.size() > k; k++) {
                        Struct_800A6868* o = fn_800A6788(std::string(l.unk14[k].c_str()));
                        if (o->unk5C < best->unk5C) {
                            best = o;
                        }
                    }
                    unkC8 = best;
                    if (in->unk80_27 || in->unk80_25) {
                        lbl_803BEBE4 = 5;
                    }
                    break;
                }
            }
        }
    }
    return unkC8 != 0;
}

void Class_800A5794::fn_80006220(Class_800683D4* c, const Struct_8006C170* desc)
{
    Class_80004D5C::fn_80006220(c, desc);
    c->unk134->unkF4 = lbl_803BEB08;
    c->unk134->unkF8 = lbl_803BEB0C / lbl_803BEB08;
    fn_800A6868();
    if (!lbl_803BEB94) {
        lbl_803BEB94 = new Class_80089A78(c);
    }
    if (!lbl_803BEB90) {
        lbl_803BEB90 = new Class_8008A768(c);
    }
    if (!lbl_803BEB98) {
        lbl_803BEB98 = new Class_80088784(c);
    }
    if (!lbl_803BEB9C) {
        lbl_803BEB9C = new Class_8008DA04(c);
    }
    fn_80191558_inline7(this);
}

Class_800A5794::~Class_800A5794()
{
    // NON-MATCHING: the original inlines the movement controller's destructor and calls
    // fn_800A7BC4, which ours inlines; the original's stack frame is 0x20 bytes smaller.
    fn_800BE7A8(0);
    fn_800A7BC4();
    delete lbl_803BEB94;
    lbl_803BEB94 = 0;
    delete lbl_803BEB90;
    lbl_803BEB90 = 0;
    delete lbl_803BEB98;
    lbl_803BEB98 = 0;
    delete lbl_803BEB9C;
    lbl_803BEBBC = 0.0f;
    lbl_803BEB9C = 0;
    fn_80084FCC(0.0f);
    fn_80084FDC(0.0f);
}


void Class_800A5794::fn_800A9DB8(Struct_800A4FAC* in)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; 179 of 924 instructions differ
    // (ours has 9 fewer), starting before the call to Class_801053E8::fn_80105550.
    Class_800683D4* c = unk28;
    Class_80182020_It it(lbl_803C020C->unkCC.next);
    in->unk88_30 = it != Class_80182020_It(&lbl_803C020C->unkCC);
    if (in->unk88_30) {
        in->unkD0 = *(const Vec*)((char*)it.unk0 + 8) - Vec(unk28->unk7C);
    }
    int frozen = 0;
    Struct_801431E0* s = lbl_803C020C->unkDC;
    if ((s->unk14 && !((int*)s->unk14)[3]) || s->unk0 || in->unk88_30 || lbl_803BFCC0 || unk1D8) {
        frozen = 1;
    }
    in->unk94 = frozen;
    if (frozen == 1) {
        unk11C = 0.0f;
    }
    in->unk40 = c;
    in->unk44 = fn_80191558_inline5()->unk18;
    if (lbl_803BEBA0) {
        in->unk90_31 = 0;
        in->unk88_29 = 0;
        in->unk80_31 = 0;
        in->unk80_30 = 0;
        in->unk80_29 = 0;
        in->unk80_28 = 0;
        in->unk80_27 = 0;
        in->unk80_26 = 0;
        in->unk80_25 = 0;
        in->unk80_22 = 0;
        in->unk80_21 = 0;
        in->unk80_20 = 0;
        in->unk80_19 = 0;
        in->unk80_18 = 0;
        in->unk80_17 = 0;
        in->unk80_16 = 0;
        in->unk80_15 = 0;
        in->unk80_14 = 0;
        in->unk80_13 = 0;
        in->unk80_12 = 0;
        in->unk80_11 = 0;
        in->unk8C = 0;
        in->unk48[0].unk0.fn_80199134_inline2(0.0f, 0.0f);
        in->unk48[1].unk0.fn_80199134_inline2(0.0f, 0.0f);
        in->unk12C = 0;
        lbl_803BFEB8.fn_80105550(0.0f);
        lbl_803BFEBC.fn_80105550(0.0f);
        lbl_803BFEC0.fn_80105550(0.0f);
        lbl_803BFEC4.fn_80105550(0.0f);
        lbl_803BFEC8.fn_80105550(0.0f);
        lbl_803BFECC.fn_80105550(0.0f);
        lbl_803BFED0.fn_80105550(0.0f);
        lbl_803BFED4.fn_80105550(0.0f);
        if (rand() % 10 == 0) {
            switch (rand() % 4) {
            case 0:
                in->unk48[0].unk0.fn_80199134_inline2(1.0f, 1.0f);
                break;
            default:
                in->unk80_15 = 1;
                in->unk80_16 = 1;
                break;
            }
        }
        if (rand() % 100 == 0) {
            in->unk130 = 1;
        } else {
            in->unk130 = 0;
        }
    } else if (in->unk94) {
        in->unk90_31 = 0;
        in->unk88_29 = 0;
        in->unk8C = 0;
        in->unk80_31 = 0;
        in->unk80_30 = 0;
        in->unk80_29 = 0;
        in->unk80_28 = 0;
        in->unk80_27 = 0;
        in->unk80_26 = 0;
        in->unk80_25 = 0;
        in->unk80_22 = 0;
        in->unk80_21 = 0;
        in->unk80_20 = 0;
        in->unk80_19 = 0;
        in->unk80_18 = 0;
        in->unk80_17 = 0;
        in->unk80_16 = 0;
        in->unk80_15 = 0;
        in->unk80_14 = 0;
        in->unk80_13 = 0;
        in->unk48[0].unk0.fn_80199134_inline2(0.0f, 0.0f);
        in->unk48[1].unk0.fn_80199134_inline2(0.0f, 0.0f);
        in->unk12C = 0;
        in->unk80_12 = 0;
        in->unk80_11 = 0;
        in->unk130 = 0;
        lbl_803BFEB8.fn_80105550(0.0f);
        lbl_803BFEBC.fn_80105550(0.0f);
        lbl_803BFEC0.fn_80105550(0.0f);
        lbl_803BFEC4.fn_80105550(0.0f);
        lbl_803BFEC8.fn_80105550(0.0f);
        lbl_803BFECC.fn_80105550(0.0f);
        lbl_803BFED0.fn_80105550(0.0f);
        lbl_803BFED4.fn_80105550(0.0f);
    } else {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        in->unk80_24 = pad->fn_80199134_inline3(0);
        in->unk80_23 = pad->fn_80199134_inline3(0) && !pad->unk64[0];
        in->unk80_14 = pad->fn_80199134_inline3(4);
        in->unk80_13 = pad->fn_80199134_inline3(4) && !pad->unk64[4];
        in->unk80_31 = pad->fn_80199134_inline3(1);
        in->unk80_30 = pad->fn_80199134_inline3(1) && !pad->unk64[1];
        in->unk80_28 = pad->fn_80199134_inline3(0);
        in->unk80_27 = fn_800A9DB8_inline(pad, 0);
        in->unk80_26 = pad->fn_80199134_inline3(2);
        in->unk80_25 = fn_800A9DB8_inline(pad, 2);
        in->unk80_22 = pad->fn_80199134_inline3(5);
        in->unk80_21 = pad->fn_80199134_inline3(5) && !pad->unk64[5];
        in->unk80_20 = 0;
        in->unk80_19 = 0;
        in->unk80_16 = pad->fn_80199134_inline3(3);
        in->unk80_15 = pad->fn_80199134_inline3(3) && !pad->unk64[3];
        in->unk80_18 = pad->fn_80199134_inline3(6);
        in->unk80_17 = pad->fn_80199134_inline3(6) && !pad->unk64[6];
        in->unk80_12 = pad->unk0[2].unk4 < -0.5;
        if (lbl_803BFC88.fn_80183234_inline() && lbl_803C020C->fader->fn_v02()->unkC != 0.0f) {
            in->unk80_18 = 0;
            in->unk80_17 = 0;
        }
        in->unk80_29 = 0;
        in->unk88_29 = unkC4 != 0;
        in->unk8C = unkC4 ? unkC4->unk4C != 0 : 0;
        // The sticks, unless they are still held from before
        const Class_801991F8& l = pad->unk0[0];
        if (lbl_803BEBC8 && fn_80194800_inline6(l.unk0 * l.unk0 + l.unk4 * l.unk4) > 0.1) {
            in->unk48[0].unk0.fn_80199134_inline2(0.0f, 0.0f);
        } else {
            lbl_803BEBC8 = 0;
            in->unk48[0].unk0 = l;
        }
        const Class_801991F8& r = pad->unk0[1];
        if (lbl_803BEBCC && fn_80194800_inline6(r.unk0 * r.unk0 + r.unk4 * r.unk4) > 0.1f) {
            in->unk48[1].unk0.fn_80199134_inline2(0.0f, 0.0f);
        } else {
            lbl_803BEBCC = 0;
            in->unk48[1].unk0 = r;
        }
        in->unk48[2].unk0 = pad->unk0[2];
        in->unk144 = unk1A0;
        float sens = lbl_803BEB88;
        if (!lbl_803BEBC0) {
            if (pad->unk0[2].unk0 > sens) {
                in->unk130 = 1;
                lbl_803BEBC0 = 1;
            } else if (pad->unk0[2].unk0 < -sens) {
                in->unk130 = -1;
                lbl_803BEBC0 = 1;
            } else {
                in->unk130 = 0;
            }
        } else {
            in->unk130 = 0;
            if (pad->unk0[2].unk0 <= sens && pad->unk0[2].unk0 >= -sens) {
                lbl_803BEBC0 = 0;
            }
            in->unk130 = 0;
        }
        if (pad->unk0[2].unk4 > lbl_803BEB88) {
            lbl_803BEE8C->fn_800E4488();
        } else if (pad->unk0[2].unk4 < -lbl_803BEB88) {
            lbl_803BEE8C->fn_800E3CC0();
        }
        lbl_803BFEB8.fn_80105550(in->unk80_31);
        lbl_803BFEBC.fn_80105550(in->unk80_28);
        lbl_803BFEC0.fn_80105550(in->unk80_26);
        lbl_803BFEC4.fn_80105550(in->unk80_22);
        lbl_803BFEC8.fn_80105550(in->unk80_20);
        lbl_803BFECC.fn_80105550(in->unk80_18);
        lbl_803BFED0.fn_80105550(in->unk48[0].unk0.unk0);
        lbl_803BFED4.fn_80105550(in->unk48[0].unk0.unk4);
        in->unk12C = unk12C == 1 || (unk12C == 19 && unk28->unk18C == 0xDB);
    }
    Class_80149CAC* cam = (Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C();
    in->unk78 = fn_800FCC7C(cam->fn_8014A354());
    in->unk48[0].unk8 = fn_80194800_inline6(in->unk48[0].unk0.unk0 * in->unk48[0].unk0.unk0 + in->unk48[0].unk0.unk4 * in->unk48[0].unk0.unk4);
    in->unk48[0].unkC = fn_800FCC24(*(const Vec*)&in->unk48[0].unk0.unk0) + in->unk78;
    in->unk48[1].unk8 = fn_80194800_inline6(in->unk48[1].unk0.unk0 * in->unk48[1].unk0.unk0 + in->unk48[1].unk0.unk4 * in->unk48[1].unk0.unk4);
    in->unk48[1].unkC = fn_800FCC24(*(const Vec*)&in->unk48[1].unk0.unk0) + in->unk78;
    in->unk98 = c->unk134;
    in->unk9C = unk128;
    in->unkF0 = c->fn_8014A354();
    if (unk2C.fn_801960B8_inline2() && (unk2C->unk88 & 0x20000000)) {
        Quat r = unk2C->fn_8014A354();
        Quat d = r * unk1C0.fn_8018D71C_inline2();
        float l = d.fn_8018D71C_inline();
        float k = fn_80194800_inline(l);
        if (d.unkC < 0.0f) {
            k = -k;
        }
        d.unk0 *= k;
        d.unkC *= k;
        d.unk4 *= k;
        d.unk8 *= k;
        unk1C0 = r;
        in->unkF0 *= d;
        in->unk9C += fn_800FCC7C(d);
    }
    in->unk7C = fn_800FCC7C(in->unkF0);
    in->unkA0 = c->unk7C;
    in->unkAC = in->unkA0;
    fn_800A5604(in);
    fn_800A4FAC(in);
    in->unkE0.fn_8018DC18(in->unk0);
    fn_800BCC10(in->unk84);
    in->unk128 = 0.0f;
    fn_80149A1C((Class_8017D3F8*)lbl_803C020C->things, c->unk7C, c, &in->unk114, &in->unk128, 1);
    Vec p = c->unk7C;
    c->unk20C = in->unk128;
    if (!(in->unk114.unk0 & 8)) {
        in->unk114.unk4.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
    Class_800855A8::fn_80086A40()->fn_80085C40((const char*)in->unk114.unk10);
    float rumble = 0.0f;
    if (lbl_803BEBAC) {
        lbl_803BEBAC--;
        if (lbl_803BEB4C > rumble) {
            rumble = lbl_803BEB4C;
        }
    }
    if (lbl_803BEBB0) {
        lbl_803BEBB0--;
        if (lbl_803BEB54 > rumble) {
            rumble = lbl_803BEB54;
        }
    }
    if (lbl_803BEBB4) {
        lbl_803BEBB4--;
        if (lbl_803BEB5C > rumble) {
            rumble = lbl_803BEB5C;
        }
    }
    fn_801967A8(lbl_803BFF44)->unk60[0] = lbl_802D0F00.unk8 * rumble;
}

// A place to put the player back (the sim's request)
struct Struct_800AAC28 {
    Vec unk0;
    Quat unkC;
    unsigned short unk1C;  // its cell
};

int Class_800A5794::fn_800AAC28()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 56 of 132 instructions differ
    // (ours has 1 more), starting before the call to Class_800A5794::fn_800BDE64.
    Class_800683D4* c = unk28;
    Struct_800AAC28* r = (Struct_800AAC28*)lbl_803C020C->unkDC->unk8;
    if (r) {
        Vec p = r->unk0;
        lbl_803BEBBC = 0.0f;
        Struct_80149624_Hit hit;
        Vec down = p + Vec(0.0f, 0.0f, -100.0f);
        int h = fn_800BDE64(0.0f, p, down, &hit, 0x10);
        if (h) {
            p = hit.unk0;
        }
        Vec up = p + Vec(0.0f, 0.0f, lbl_803BEB0C);
        Struct_800FB90C cell;
        cell.unk0 = r->unk1C;
        c->fn_8006B0C8(up, 0, p, r->unkC, (Struct_80132914_Zone*)fn_80143410(lbl_803C020C, &cell));
        lbl_803C020C->unkDC->unk8 = 0;
        lbl_803C020C->unkDC->unkC = (int)r;
        unk128 = fn_800FCC7C(unk28->fn_8014A354());
        if (h) {
            unk12C = 0;
        } else {
            unk12C = 1;
            fn_800BE394();
        }
        return 1;
    }
    return 0;
}

void Class_800A5794::fn_800AAE34(float g, Struct_80099B2C* m, Struct_800A4FAC* in, const Vec& push, int a)
{
    // NON-MATCHING: largely different code; the original's stack frame is 0x38 bytes larger; the
    // original copies a struct field by field where ours copies words; 95 of 92 instructions differ
    // (ours has 6 fewer), starting before the call to Struct_80099B2C::fn_80099B2C.
    m->unk34 = a;
    m->unk4 = lbl_803BEB08;
    m->unk8 = unk1F0;
    m->unk0 = in->unk40;
    m->unkC = in->unk44;
    m->unk10 = in->unkA0;
    m->unk1C = Vec(Class_8006BB78::unk0.unk0 - 0.0f, Class_8006BB78::unk0.unk4 - 0.0f,
                   Class_8006BB78::unk0.unk8 - g * in->unk44);
    m->unk28 = push;
    m->unk38 = 0;
    m->unk3C = 0;
    m->unk40 = Vec(0.0f, 0.0f, 0.0f);
    m->unk4C = Vec(0.0f, 0.0f, 0.0f);
    m->unk38 = unk1D4_0;
    m->fn_80099B2C();
    unk1D4_0 = 0;
}


// Whether a ground normal is too steep to stand on
static inline int fn_800AC850_inline(const Vec& n)
{
    return n.unk8 <= 0.7071f;
}

// Whether a ground normal is too steep to walk on
static inline int fn_800AAFA4_inline(const Vec& n)
{
    return n.unk8 <= 0.6f;
}

void Class_800A5794::fn_800AAFA4(Struct_800A4FAC* in, Struct_80099B2C* m, Struct_80149624_Hit* g)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 158 of
    // 428 instructions differ (ours has 10 fewer), starting before the call to fn_80006278.
    int flag = unk12C & 0x100;
    int state = unk12C & ~0x100;
    if (!g->unk3C) {
        unk12C = flag | 1;
        return;
    }
    if (m->unk64 == Vec(0.0f, 0.0f, 0.0f)) {
        float vz = m->unk1C.unk8;
        if (vz < in->unk44 * -50.0f * 0.5f) {
            float speed = fn_80194800_inline6(m->unk1C.fn_80194800_inline2());
            if (vz < -speed * 0.866f) {
                unk144.fn_80194800_inline4(0.0f, 0.0f, 1.0f);
                if (state && m->unk64.unk8 - m->unk1C.unk8 >= lbl_803BFEB4 && fn_80006278() > 0.5f) {
                    fn_800B2924(in, m);
                    return;
                }
                unk12C = flag;
                unk1D4_0 = 1;
                return;
            }
        }
    }
    if (0.0f < in->unk114.unk4.unk8) {
        unk12C = flag | 1;
        return;
    }
    unk144 = g->unkC;
    Class_800683D4* who = (Class_800683D4*)g->unk3C->fn_8014A2D8();
    if (!who && fn_800AAFA4_inline(unk144)) {
        Class_800683D4* c = unk28;
        if (c->unk18C == 0x5F) {
            Struct_80149624_Hit h;
            Vec v = c->fn_8014A37C() * in->unk44;
            Vec to = c->unk7C + v;
            if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, in->unkA0, to, 0.0f, lbl_803BEB08, lbl_803BEB08, 0x20, &h) &&
                h.unk3C && !h.unk3C->fn_8014A2D8() && (h.unk3C->unk88 & 0x10)) {
                float hd = fn_800FCC7C(h.unk3C->fn_8014A354());
                if (fabsf(hd - in->unkDC) < 0.7853982f && unk130 != 6) {
                    Class_8006BB78::unk0 = Vec(0.0f, 0.0f, 0.0f);
                    fn_800A9DB8_inline(fn_801967A8(lbl_803BFF44), 1);
                    unk12C = 6;
                    unk110 = h.unk3C;
                    unk1A8 = 0;
                    unk1B0 = 0;
                    unk1B4 = 0;
                    return;
                }
            }
        }
        unk12C = flag | 1;
        return;
    }
    bool slip = false;
    if ((g->unk20.unk0 & 1) || fn_800AC850_inline(g->unkC)) {
        slip = true;
    }
    if (!slip) {
        if (state == 1) {
            float d = m->unk64.unk8 - m->unk1C.unk8;
            if (d < lbl_803BFEB4 && d > lbl_803BFEB4 * 0.25f) {
                if (fn_8009A9A4(&g->unk20)) {
                    fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_sand", 0);
                } else if (fn_8009A960(&g->unk20)) {
                    fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_grass", 0);
                } else {
                    fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
                }
            }
        }
        if (state && (((m->unk64.unk8 - m->unk1C.unk8) >= lbl_803BFEB4 && 0.5f < fn_80006278()) || unk1B0)) {
            fn_800B2924(in, m);
            return;
        }
        Struct_80149624_Hit h;
        Vec down(in->unkAC.unk0 - 0.0f, in->unkAC.unk4 - 0.0f, in->unkAC.unk8 - (lbl_803BEB0C + 0.3f));
        if (!fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, in->unkAC, down, 0.0f, 0.0f, 0.0f, 0x10, &h)) {
            unk144 = g->unkC;
            unk12C = 0;
            return;
        }
        unk144 = h.unkC;
        if ((h.unk20.unk0 & 1) == 0 && 0.7071f < h.unkC.unk8) {
            unk12C = flag;
            return;
        }
    }
    if (!flag) {
        unk12C = 2;
    }
    unk160 = 0.0f;
}

void Class_800A5794::fn_800BDE04()  // loads the shirtless model
{
    if (lbl_803BEBC4) {
        unk1FC = fn_800BF22C("characters/madjack_shirtless", 0);
    } else {
        unk1FC = fn_800BF22C("characters/jack3_shirtless", 0);
    }
}

void Class_800A5794::fn_800BDE5C(int s)  // sets the state
{
    unk12C = s;
}

int Class_800A5794::fn_800BDE64(float r, const Vec& from, const Vec& to, Struct_80149624_Hit* hit, unsigned long mask)
{
    return fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, r, r, mask, hit);
}

int Class_800A5794::fn_800BDEC0(float t, const Vec& from, const Vec& to, Struct_80149624_Hit* hit)  // the ground below
{
    return fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, t, lbl_803BEB08, unk1F0, 0x10, hit);
}

void Class_800A5794::fn_800BDF0C()  // a punch's sound
{
    int r = rand() % 3;
    switch (r) {
    case 0:
        fn_800BE598(0.433f, "characters/jack3/sounds/att_punch0", 0);
        break;
    case 1:
        fn_800BE598(0.433f, "characters/jack3/sounds/att_punch1", 0);
        break;
    case 2:
        fn_800BE598(0.433f, "characters/jack3/sounds/att_punch2", 0);
        break;
    }
}

void Class_800A5794::fn_800BDFD0()  // a kick's sound
{
    int r = rand() % 1;
    switch (r) {
    case 0:
        fn_800BE598(0.433f, "characters/jack3/sounds/att_kick", 0);
        break;
    }
}

void Class_800A5794::fn_800BE018()  // a sword swing's sound
{
    int r = rand() % 4;
    switch (r) {
    case 0:
        fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing", 0);
        break;
    case 1:
        fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing1", 0);
        break;
    case 2:
        fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing2", 0);
        break;
    case 3:
        fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing3", 0);
        break;
    }
}

int fn_800BE0F4()  // the sword's element
{
    return !lbl_803BEB90 ? 0 : lbl_803BEB90->unk50;
}

int fn_800BE10C()
{
    return 0;
}

int fn_800BE114()
{
    return 0;
}

int Class_800A5794::fn_800BE11C(Struct_800A4FAC* in)  // B was pressed
{
    if (in->unk80_30) {
        fn_800A9DB8_inline(fn_801967A8(lbl_803BFF44), 1);
        return 1;
    }
    return 0;
}

int Class_800A5794::fn_800BE190(Struct_800A4FAC* in)  // a slash
{
    if (!in->unk80_27) {
        if (!lbl_803BEBF8) {
            return 0;
        }
    } else if (!lbl_803BEBF8) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        fn_800A9DB8_inline(pad, 0);
        lbl_803BEBF8 = 1;
    }
    unk12C = 7;
    unk19C = 1;
    unk1F8 = lbl_803BEB18;
    lbl_803BEBF4 = 0;
    lbl_803BEBF8 = 0;
    return 1;
}

int Class_800A5794::fn_800BE254(Struct_800A4FAC* in)  // an overhead attack
{
    if (in->unk80_25) {
        unk12C = 7;
        unk1F8 = lbl_803BEB1C;
    }
    return in->unk80_25;
}

void Class_800A5794::fn_800BE27C()  // attacks
{
    unk12C = 7;
}

int lbl_803BEBE8 = -1;  // the idle animation it came from
int lbl_803BEBEC = 0;  // frames idle

int Class_800A5794::fn_800AB654()  // the idle animation
{
    int a = unk28->unk18C;
    if ((unsigned int)(a - 0xAF) < 2 || a == 0xB) {
        if (!fn_800063C4()) {
            return a;
        }
        switch (a) {
        case 0xAF:
            return 1;
        case 0xB:
            return 10;
        case 0xB0:
            return 9;
        }
    }
    if (a == 1 || a == 9 || a == 10) {
        if (++lbl_803BEBEC <= 0x4B0) {
            return a;
        }
        lbl_803BEBE8 = a;
        lbl_803BEBEC = 0;
        if (a == 9) {
            return 9;
        }
        if (a == 10) {
            return fn_80005A98(0x21, 0);
        }
        if (fn_801941C0(100) < 5) {
            return fn_80005A98(0x1D, 0);
        }
        return fn_80005A98(0xC, 0);
    }
    if ((unsigned int)(a - 0xC) < 0x19) {
        if (!fn_800063C4()) {
            return a;
        }
        return lbl_803BEBE8;
    }
    if (unk1A4) {
        return 0xB0;
    }
    if (fn_800BEEFC() && lbl_803BEB98 && lbl_803BEB98->unk4 == -1) {
        return 0xB;
    }
    return 0xAF;
}

void Class_800A5794::fn_800AB7D4(const Vec& at)  // the sparks of a hit
{
    Mat m;
    fn_801952B0(m, at);
    Class_800FE1A0 fx;
    int kind = 0;
    if (lbl_803BEB90) {
        kind = lbl_803BEB90->unk50;
    }
    const char* name;
    switch (kind) {
    case 1:
        name = "characters/jack3/fx/fx_hit_flame";
        break;
    case 3:
        name = "characters/jack3/fx/fx_hit_ice";
        break;
    case 2:
        name = "characters/jack3/fx/fx_hit_crystal";
        break;
    case 4:
        name = "characters/jack3/fx/fx_hit_electric";
        break;
    default: {
        const char* sparks[5] = {
            "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade2",
            "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
            "characters/jack3/fx/fx_spark_blade5",
        };
        name = sparks[fn_801941FC(0, 4)];
        break;
    }
    }
    Struct_800FB90C id = fn_8014A850(unk28);
    Class_80107BB0_Vec4 cells;
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
}

void Class_800A5794::fn_800AB9AC()  // the sword swing's sound
{
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    if (unk12C != 1) {
        return;
    }
    if (!pad->fn_80199134_inline3(0) && !pad->fn_80199134_inline3(2)) {
        return;
    }
    fn_800BE018();
    fn_80006428(0x47, 4);
}


float lbl_803BEBF0 = 1.0f;  // how far ahead it looks for a ladder

// Whether a phase that went from a to b (and wraps) passed t
static inline bool fn_800ABAD4_inline(float a, float b, float t)
{
    int between = (a < t) != (b < t);
    if (b < a) {
        return !between;
    }
    return between;
}

void Class_800A5794::fn_800ABAD4(Struct_800A4FAC* in)  // on the ground
{
    // NON-MATCHING: the original keeps the foot's height in lbl_803BFE44; also a float test the
    // original has in the bso form (cror + bso; unsolved, see CLAUDE.md), and its stack frame is
    // 0x28 bytes smaller.
    Vec v = in->unk108 * (in->unk104 * in->unk98->unk118);
    Vec push = v - unk144 * (fn_vecops_inline(v, unk144) / fn_vecops_inline(unk144, unk144));
    fn_vecops_inline2(push, fn_80194800_inline6(v.fn_80194800_inline2()));
    Vec dir = push;
    Struct_80149624_Hit h;
    fn_vecops_inline2(dir, lbl_803BEBF0);
    Vec from = in->unkAC + Vec(0.0f, 0.0f, -lbl_803BEB0C * 0.5f);
    Vec to = from + dir;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, 0.05f, 0.05f, 0x20, &h) &&
        h.unk3C && !h.unk3C->fn_8014A2D8() && ((h.unk3C->unk88 & 8) || (h.unk3C->unk88 & 0x20))) {
        float d = fn_800FCC7C(h.unk3C->fn_8014A354()) - in->unkDC;
        if (((h.unk3C->unk88 & 0x20) && 2.3561945f < fabsf(d)) ||
            ((h.unk3C->unk88 & 8) && fabsf(d) < 0.7853982f)) {
            unk12C = 6;
            unk110 = h.unk3C;
            return;
        }
    }
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, push, 0);
    Class_8006BB78::unk0 = m.unk64;
    Struct_80149624_Hit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec top = m.unk58 + up;
    Vec bottom = m.unk58 - up;
    Vec foot;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, top, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->unk44;
        foot = ((bottom - top) * g.unk18) + top;
        Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
        float z = Class_8006BB78::unk0.unk8;
        if (in->unkC4.unk8 < z) {
            z = in->unkC4.unk8;
        }
        Class_8006BB78::unk0.unk8 = z;
    } else {
        if (m.unk168) {
            float z = Class_8006BB78::unk0.unk8;
            if (z > m.unk84.unk40.unk8) {
                z = m.unk84.unk40.unk8;
            }
            Class_8006BB78::unk0.unk8 = z;
        }
        foot = m.unk58;
    }
    Vec below = foot - Vec(0.0f, 0.0f, lbl_803BEB0C);
    if (fn_8009AA2C(&g.unk20)) {
        // Lethal ground
        Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
        p->fn_8006B464(0);
        ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006AEFC(99, 4);
        unk12C = 13;
        return;
    }
    bool step = false;
    float speed = fn_80194800_inline6(push.unk0 * push.unk0 + push.unk4 * push.unk4);
    Struct_800683D4_Params* params = in->unk98;
    int a = unk28->unk18C;
    int busy = fn_800063C4();
    if (!(a == 0x7B || a == 0x49 || a == 0x2C || a == 0x2D || a == 0x2E || a == 0xDC || a == 0xEA || a == 0xEB) || busy) {
        int n = -1;
        int mode = 2;
        if (0.5f > in->unk48[0].unk8 && speed < (params->unk110 / 10.0f)) {
            if (a != 0x2C || busy) {
            n = fn_800AB654();
            if (n == 1 || n == 9 || n == 10) {
                mode = 2;
            } else {
                mode = 4;
            }
        }
        } else {
            if (speed <= params->unk110) {
                step = true;
                n = unk1A4 ? 0x25 : 0x28;
            } else {
                if (!(params->unk118 * 0.8 < speed)) {
                    n = unk1A4 ? 0x26 : 0x29;
                    step = true;
                } else {
                    step = true;
                    n = unk1A4 ? 0x27 : 0x2A;
                }
            }
        }
        if (n != -1) {
            if (a != n) {
                if (fn_800BEEFC() && !(n != 0x28 && n != 0x25 && n != 0x29 && n != 0x26 && n != 0x2A && n != 0x27 &&
                                       n != 9)) {
                    fn_80006428(10, 2);
                    unk28->unk138->fn_800F4ED8(0.5f, 0);
                    fn_80006428(n, mode | 8);
                    unk28->unk138->fn_800F4ED8(0.5f, 0);
                } else {
                    fn_80006428(n, mode);
                }
                step = false;
                if (0x2B < a) {
                    if (a < 0x2F) {
                        if (!busy) {
                            unk28->unk138->unk54 = 0.5f;
                        }
                    } else {
                        if (a < 0x5F && 0x5C < a) {
                        unk28->unk138->unk54 = in->unk44 + in->unk44;
                    }
                    }
                }
            }
            fn_8000644C(fn_8000647C(speed, n));
        }
    } else {
        Class_800F0F28* anim = unk28->unk138;
        if (a == 0x49) {
            fn_800BA4CC(in, 1);
            return;
        }
        if ((unsigned int)(a - 0x2D) < 2 && speed < 0.0f) {
            if (unk1A4) {
                fn_80006428(0xB0, 4);
            } else {
                fn_80006428(0xAF, 4);
            }
            if (a == 0x2E) {
                anim->unk54 = in->unk44 * 0.125f;
            } else {
                anim->unk54 = in->unk44 * 0.5f;
            }
            return;
        }
        if (a == 0x2E) {
            fn_8000644C(fn_8000647C(speed, 0x2E));
            if (speed <= params->unk110) {
                float t = anim->fn_800F4FBC() * anim->fn_800F4FF4();
                if (0.0f < speed) {
                    fn_80006428(0x2D, 4);
                    fn_8000644C(fn_8000647C(speed, 0x2D));
                    anim->fn_800F4F40(t);
                    anim->unk54 = 0.25f;
                }
            }
        } else if (a == 0x2C && 0.0f < speed) {
            anim->fn_800F4F40(anim->fn_800F4FF4() * 0.85f);
            fn_80006428(0x28, 2);
            anim->unk54 = 0.5f;
        }
    }
    int wet = fn_800BCA40();
    if (step) {
        int which = -1;
        const char* snd = 0;
        const char* steps[8] = {
            "characters/jack3/sounds/footstep_sand02",  "characters/jack3/sounds/footstep_sand03",
            "characters/jack3/sounds/footstep_grass00", "characters/jack3/sounds/footstep_grass01",
            "characters/jack3/sounds/footstep_solid00", "characters/jack3/sounds/footstep_solid01",
            "characters/jack3/sounds/footstep_wet00",   "characters/jack3/sounds/footstep_wet01",
        };
        if (fn_800ABAD4_inline(unk1E4, unk1E8, 0.1f)) {
            which = 0;
            snd = "characters/jack3/sounds/footstep_sand02";
        }
        if (fn_800ABAD4_inline(unk1E4, unk1E8, 0.6f)) {
            which = 1;
            snd = "characters/jack3/sounds/footstep_sand03";
        }
        if (which != -1) {
            int s;
            if (fn_8009A9A4(&g.unk20)) {
                s = 0;
            } else if (fn_8009A960(&g.unk20)) {
                s = 1;
            } else {
                s = 2;
            }
            Struct_80149624_Mat unused;
            if (wet) {
                s = 3;
            }
            snd = steps[s * 2 + which];
        }
        if (snd) {
            fn_800BE598(0.433f, snd, 0);
        }
    }
    in->unk40->fn_8006B21C(0.0f, foot, 0, below, in->unkE0);
    Struct_80149624_Hit* under = &g;
    if (m.unk84.unk3C && (!g.unk3C || g.unkC.unk8 < m.unk84.unkC.unk8)) {
        under = &m.unk84;
    }
    fn_800AAFA4(in, &m, under);
    if (m.unk3C) {
        fn_800BE458(in, &m);
    } else {
        fn_800B32D4(in, &g);
    }
}


int lbl_803BEBF4 = 0;
int lbl_803BEBF8 = 0;
int lbl_803BEBFC = 0;  // starting a combo
int lbl_803BEC00 = 0;
int lbl_803BEC04 = 0;  // the bow's button was taken
int lbl_803BEC08 = 300;  // the longest guard, in frames

int Class_800A5794::fn_800AC850(Struct_800A4FAC* in)  // jumps
{
    bool thrown = (unk5C.unk0 & 4) != 0;  // thrown up by the ground
    if ((unk28->unk18C == 0x49 && !fn_800063C4()) || (!thrown && !in->unk80_30)) {
        return 0;
    }
    fn_800A9DB8_inline(fn_801967A8(lbl_803BFF44), 1);
    float up = fn_80194800_inline6((lbl_803BEB2C + lbl_803BEB2C) * 50.0f);
    Class_80149CAC* o = unk2C.fn_801960B8_inline2();
    if (o) {
        bool slip = false;
        const Vec& n = unk144;
        if ((unk5C.unk0 & 1) || fn_800AC850_inline(n)) {
            slip = true;
        }
        if (slip && !thrown) {
            Class_8006BB78::unk0.unk8 = in->unkC4.unk8;
            Class_8006BB78::unk0 += unk144 * up;
            goto jumped;
        }
    }
    Class_8006BB78::unk0.unk8 = in->unkC4.unk8;
    Class_8006BB78::unk0 += fn_800A4E94_inline5() * up;
jumped:
    fn_80006428(0x5D, 4);
    Vec below = in->unkAC - fn_800A4E94_inline5() * lbl_803BEB0C;
    unk28->fn_8006B21C(0.0f, in->unkAC, 0, below, in->unkE0);
    unk17C = in->unkE0;
    unk12C = 1;
    fn_800BE394();
    if (!thrown) {
        fn_800BE598(0.433f, "characters/jack3/sounds/jumpstart_sand", 0);
    }
    unk1A8 = 1;
    unk164 = 0;
    unk1AC = 0;
    unk1B0 = 0;
    unk1B4 = 0;
    return 1;
}

int Class_800A5794::fn_800ACB44(Struct_800A4FAC* in)  // starts a combo
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `lfs f0, 0x4(r9)` near the
    // call to Class_800A5794::fn_800BEBC4.
    if (!lbl_803BEBFC) {
        Struct_800A6868* cur = unkC4;
        lbl_803BEBFC = 1;
        if (!cur) {
            unkC4 = fn_800A6788(std::string("base_combat_node"));
            if (fn_800A84F4(in)) {
                fn_800BEBC4(10.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1D, 0, 1), 1);
                fn_800B9DF8(in, unkC8);
                return 1;
            }
        }
    }
    lbl_803BEBFC = 0;
    unkC4 = 0;
    unkE4 = 0;
    return 0;
}

int Class_800A5794::fn_800ACC48(Struct_800A4FAC* in)  // the bow
{
    if (!in->unk80_27 && !in->unk80_25 && !lbl_803BEC04) {
        return 0;
    }
    if (in->unk80_27 && !lbl_803BEC04) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        fn_800A9DB8_inline(pad, 0);
        lbl_803BEC04 = 1;
    } else if (in->unk80_25 && !lbl_803BEC04) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        fn_800A9DB8_inline(pad, 2);
        lbl_803BEC04 = 1;
    }
    unk19C = 1;
    lbl_803BEB90->unk54 = g_pMissionTracker->unk8C;
    if (-6.25f < Class_8006BB78::unk0.unk8) {
        if (unk1B0) {
            unk1B4 = 1;
        } else {
            // separate tests (a != 0x4B && a != 0x4C folds to one range test): perhaps the
            // first two branches held code that is compiled out
            int a = unk28->unk18C;
            if (a == 0x4B) {
            } else if (a == 0x4C) {
            } else {
                if (!unk1A4) {
                    lbl_803BEB90->fn_8008B730();
                    unk1A4 = 1;
                }
                if (in->unk80_27) {
                    fn_800BEBC4(5.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1D, 0, 1), 1);
                    fn_80006428(0x4B, 5);
                } else {
                    fn_800BEBC4(5.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1D, 0, 1), 1);
                    fn_80006428(0x4C, 5);
                }
            }
        }
    }
    lbl_803BEC00 = 0;
    lbl_803BEC04 = 0;
    return 1;
}

int Class_800A5794::fn_800ACEB0(Struct_800A4FAC* in)  // guards
{
    // NON-MATCHING: 17 of 172 instructions differ (ours has 1 fewer), starting before the call to
    // fn_801967A8.
    if (unk28->fn_8006B860()) {
        if (0.25f < in->unk48[1].unk8) {
            unk9C = 0;
        }
        unk128 = in->unkDC;
        fn_800BA4CC(in, 0);
        unk9C++;
        if (fn_800063C4()) {
            fn_80006428(fn_80005A98(0x52, 1), 2);
            unk28->unk138->unk54 = in->unk44 * 5.0f;
        }
        if (!in->unk80_22 || (!lbl_803BFE9C.fn_80183234_inline() && unk9C > lbl_803BEC08)) {
            if (unk28->unk18C == 0x56 && !fn_800063C4()) {
                return 1;
            }
            unk28->fn_8006B858(0);
            lbl_803BEBBC = 0.0f;
            unkD4.clear();
            unk12C = 0;
            return 0;
        }
        return 1;
    }
    if (in->unk80_21 || (in->unk80_22 && unk130 == 7)) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        int down = pad->unk18[5] > 0.0f;
        if (down && !pad->unk64[5]) {
            pad->unk64[5] = 1;
        }
        lbl_803BEB90->unk54 = g_pMissionTracker->unk8C;
        unk12C = 12;
        if (unk130 != 7) {
            fn_80006428(0x56, 5);
        } else {
            fn_80006428(fn_80005A98(0x52, 1), 2);
            unk28->unk138->unk54 = in->unk44 * 8.0f;
        }
        fn_800BE598(0.433f, "characters/jack3/sounds/guard", 0);
        if (!unk1A4) {
            lbl_803BEB90->fn_8008B730();
            unk1A4 = 1;
        }
        unk28->fn_8006B858(1);
        unk9C = 0;
        return 1;
    }
    if (unk12C == 12) {
        unk28->fn_8006B858(0);
        lbl_803BEBBC = 0.0f;
        unkD4.clear();
        unk12C = 0;
    }
    return 0;
}

Struct_800AD160 Class_800A5794::fn_800AD160(const char* bone)  // a bone's sphere
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 46 of 79 instructions differ
    // (ours has 8 more), starting before the call to PSMTX44Concat.
    int b = unk28->fn_800FDAD4(bone);
    Struct_800FDADC bm;
    unk28->fn_800FDADC(b, &bm);
    Mat m;
    unk28->fn_800FDAEC(m);
    PSMTX44Concat(bm.unk0.unk0, m.unk0, m.unk0);
    Vec p;
    fn_80195C18(m, Vec(0.0f, 0.0f, 0.0f), p);
    Struct_800AD160 r;
    r.unk0 = p;
    r.unkC = bm.unk5C;
    return r;
}

// A hit with only the type, who and where (type 3)
struct Struct_800AD27C_Msg {
    Struct_800AD27C_Msg(int type, Class_800683D4* by, const Vec& at) : unk0(type), unk4(by), unk8(at) {}

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
};

int Class_800A5794::fn_800AD27C(Struct_800A4FAC* in, const Struct_80149624_Hit* h)  // the sword hits
{
    // NON-MATCHING: an if/else is laid out the other way round; 39 of 190 instructions differ,
    // starting before the call to Class_8006EAC4::fn_8006EAB8.
    unsigned int frames = (unsigned int)(lbl_803BEB48 * 60.0f);
    lbl_803BEBAC = lbl_803BEBAC < frames ? frames : lbl_803BEBAC;
    bool hurt = false;
    Class_800683D4* c = (Class_800683D4*)h->unk3C->fn_8014A2D8();
    if (c) {
        if (!c->unk134->unk1B4) {
        Struct_800A6868* n = unkC4;
        float dmg = 3.0f;
        if (n) {
            dmg = n->unk44;
        }
        int a = unk28->unk18C;
        float d = lbl_803BEB60;
        if (a != 0x4B) {
            d = dmg;
            if (a == 0x4C) {
                d = lbl_803BEB64;
            }
        }
        if (in->unk80_18 && unk28->unk230 != 0.0f) {
            d = d + d;
        }
        int elem = lbl_803BEB90->unk50;
        float amount = d * g_pMissionTracker->fn_80093A94_inline3();
        float kb = 0.0f;
        if (n) {
            kb = n->unk48;
        }
        int health = c->unk22C;
        lbl_802D05A4.fn_8006EAB8();
        c->fn_8014A464(&Struct_80006514_Msg(unk28, h->unk0, kb, (int)amount, elem, 0));
        hurt = c->unk22C != health;
        if (hurt) {
            unkA0 = 1;
        }
        if (c->unk22C < 1) {
            unkA4++;
            if (c->unk134->unk1C4) {
                unkA4 = lbl_803BEB80;
            }
        }
        Struct_800A60B8_Cam landed(0x21, 0, elem);
        ((Class_80149CAC*)lbl_803C020C->playerCritter)->fn_8014A464(&landed);
    }
    } else {
        h->unk3C->fn_8014A464(&Struct_800AD27C_Msg(3, unk28, h->unk0));
    }
    return hurt;
}

static inline Mat operator*(const Mat& a, const Mat& b)
{
    Mat m;
    PSMTX44Concat(a.unk0, b.unk0, m.unk0);
    return m;
}

void Class_800A5794::fn_800AD574(const Vec& at)  // a monster hit's effect (disabled)
{
    // NON-MATCHING: the original keeps a 0x260-byte frame and isn't deferred.
    return;
    Class_800FE1A0 fx;
    Vec d = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - at;
    Quat q = fn_800FCBB8(d, 0.0f);
    Mat r;
    q.fn_8018DC18(r);
    Mat t;
    fn_801952B0(t, at);
    Struct_800FB90C id = fn_8014A850(unk28);
    Class_80107BB0_Vec4 cells;
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    Mat m = r * t;
    fx.fn_800FE22C("characters/jack3/fx/fx_monster_hit", &cells, 1, 0, &m, fn_80084FC4(), 9);
    char unused[0x118];  // the original's frame has 0x118 more bytes of locals that no instruction uses
}

void Class_800A5794::fn_800AD580(const Vec& at)  // a sword hit's effect
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 300 instructions differ
    // (ours has 2 fewer), starting before the call to __14Class_800FE1A0.
    Class_800FE1A0 fx;
    Vec d = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - at;
    Quat q = fn_800FCBB8(d, 0.0f);
    Mat r;
    q.fn_8018DC18(r);
    Mat t;
    fn_801952B0(t, at);
    Mat s;
    PSMTX44Scale(s.unk0, 2.0f, 2.0f, 2.0f);
    Mat spin;
    Vec axis = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - at;
    fn_801948A8(spin, axis, fn_8019412C(-360.0f, 360.0f));
    r = r * spin;
    Mat m;
    m = r * s * t;
    {
        Struct_800FB90C id = fn_8014A850(unk28);
        Class_80107BB0_Vec4 cells;
        if (id.fn_800FB868_inline()) {
            cells.fn_80107BB0_inline2(id);
        }
        fx.fn_800FE22C("characters/jack3/fx/fx_sword_hit", &cells, 1, 0, &m, fn_80084FC4(), 9);
    }
    fn_800AB7D4(at);
}

void Class_800A5794::fn_800ADA30(const Vec& at)  // a sword miss's effect
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 300 instructions differ
    // (ours has 2 fewer), starting before the call to __14Class_800FE1A0.
    Class_800FE1A0 fx;
    Vec d = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - at;
    Quat q = fn_800FCBB8(d, 0.0f);
    Mat r;
    q.fn_8018DC18(r);
    Mat t;
    fn_801952B0(t, at);
    Mat s;
    PSMTX44Scale(s.unk0, 2.0f, 2.0f, 2.0f);
    Mat spin;
    Vec axis = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - at;
    fn_801948A8(spin, axis, fn_8019412C(-360.0f, 360.0f));
    r = r * spin;
    Mat m;
    m = r * s * t;
    {
        Struct_800FB90C id = fn_8014A850(unk28);
        Class_80107BB0_Vec4 cells;
        if (id.fn_800FB868_inline()) {
            cells.fn_80107BB0_inline2(id);
        }
        fx.fn_800FE22C("characters/jack3/fx/fx_sword_miss", &cells, 1, 0, &m, fn_80084FC4(), 9);
    }
    fn_800AB7D4(at);
}


// The limbs' bones (L_toe, R_toe, L_middle1, R_middle1, sword): defined at the top of the file
// (their strings come right after the header's bone names in .rodata).

// A limb's sweep from where it was to where it is: hits what is in the way, once per attack
static inline int fn_800ADEE0_inline(Class_800A5794* self, Struct_800A4FAC* in, int limb,
                                     const Struct_800AD160& prev, const Struct_800AD160& cur,
                                     Struct_80149624_Hit& h)
{
    if (cur.unkC == 0.0f) {
        return 0;
    }
    bool moved = false;
    if (cur.unk0.unk0 != prev.unk0.unk0 || prev.unk0.unk4 != cur.unk0.unk4 || prev.unk0.unk8 != cur.unk0.unk8 ||
        prev.unkC != cur.unkC) {
        moved = true;
    }
    if (!moved) {
        return 0;
    }
    Vec from = prev.unk0;
    Vec to = cur.unk0;
    if (!fn_80149624((Class_8017D3F8*)lbl_803C020C->things, self->unk28, from, to, 0.0f, cur.unkC, cur.unkC, 0x10, &h) ||
        self->fn_800BE288(limb, h.unk3C)) {
        return 0;
    }
    Struct_800ADEE0_Hit e;
    e.unk0 = h.unk3C;
    e.unk4 = limb;
    e.unk8 = lbl_803C020C->scheduler->unk0;
    self->unkAC.push_back(e);
    if (self->fn_800AD27C(in, &h)) {
        self->fn_800AD580(h.unk0);
    } else {
        self->fn_800ADA30(h.unk0);
    }
    return 1;
}

int Class_800A5794::fn_800ADEE0(Struct_800A4FAC* in)  // kicks and punches
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 381 of 1158 instructions differ (ours has 8 more), starting before the call
    // to Class_800A5794::fn_800AD160.
    static Struct_800AD160 lbl_802D3798;  // where the limbs were last frame
    static Struct_800AD160 lbl_802D37A8;
    static Struct_800AD160 lbl_802D37B8;
    static Struct_800AD160 lbl_802D37C8;
    Struct_800AD160 lToe;
    Struct_800AD160 rToe;
    Struct_800AD160 lHand;
    Struct_800AD160 rHand;
    if (unk28->unk138 && unkC4) {
        rToe = fn_800AD160((lbl_8026D9B4[1]));
        lToe = fn_800AD160(lbl_8026D9B4[0]);
        rHand = fn_800AD160(lbl_8026D9B4[3]);
        lHand = fn_800AD160(lbl_8026D9B4[2]);
    }
    if (0.1f > unk28->unk138->fn_800F4FBC()) {
        lbl_802D37A8 = rToe;
        lbl_802D3798 = lToe;
        lbl_802D37C8 = rHand;
        lbl_802D37B8 = lHand;
    }
    int hit = 0;
    Struct_80149624_Hit h;
    if (fn_800ADEE0_inline(this, in, 1, lbl_802D37A8, rToe, h)) {
        fn_800BDFD0();
        hit = 1;
    }
    if (fn_800ADEE0_inline(this, in, 0, lbl_802D3798, lToe, h)) {
        fn_800BDFD0();
        hit = 1;
    }
    if (fn_800ADEE0_inline(this, in, 3, lbl_802D37C8, rHand, h)) {
        fn_800BDF0C();
        hit = 1;
    }
    if (fn_800ADEE0_inline(this, in, 2, lbl_802D37B8, lHand, h)) {
        fn_800BDF0C();
        hit = 1;
    }
    lbl_802D37C8 = rHand;
    lbl_802D3798 = lToe;
    lbl_802D37A8 = rToe;
    lbl_802D37B8 = lHand;
    return hit;
}


int Class_800A5794::fn_800BE288(int limb, Class_80149CAC* o)  // the limb has hit it in the last half second
{
    for (unsigned int i = 0; i < unkAC.size(); i++) {
        if (unkAC[i].unk4 == limb && unkAC[i].unk0 == o) {
            if (lbl_803C020C->scheduler->unk0 - unkAC[i].unk8 < 31) {
                return 1;
            }
            unkAC[i].unk0 = 0;
        }
    }
    return 0;
}

void Class_800A5794::fn_800AF0D8(int limb)  // forgets what a limb (-1: all) has hit
{
    if (limb == -1) {
        unkAC.clear();
        return;
    }
    for (unsigned int i = 0; i < unkAC.size(); i++) {
        if (unkAC[i].unk4 == limb) {
            unkAC[i].unk0 = 0;
        }
    }
}

// Sweeps a segment against the world for the character. The original keeps the radii in saved
// FPRs across the sweeps, so they were this inline's parameters.
static inline int fn_800AF188_inline(Class_800683D4* c, float t, float r, const Vec& a, const Vec& b,
                                     Struct_80149624_Hit* h)
{
    return fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, a, b, t, r, r, 0x10, h);
}

int Class_800A5794::fn_800AF188(Struct_800A4FAC* in)  // the sword's blade
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 205 of 470 instructions differ (ours has 2 more),
    // starting before the call to Class_800F0F28::fn_800F4F54.
    static Vec lbl_802D37D8;  // the tip, last frame
    int ret = 0;  // the hilt
    static Vec lbl_802D37E4;
    Class_800F0F28* a = unk28->unk138;
    Vec tip;
    Vec sw;
    Vec hilt;
    if (a) {
        a->fn_800F4CA0(a->fn_800F4F54(), "m_sword_switch", unk28->unk190, &sw.unk0, 8, 11);
        tip = Vec(fn_800AD160("m_swordtip").unk0);
        hilt = Vec(fn_800AD160("m_gun").unk0);
    }
    if (unkD0 || sw.unk4 == 0.0f) {
        lbl_802D37D8 = tip;
        lbl_802D37E4 = hilt;
        return 0;
    }
    {
        Struct_80149624_Hit h;
        bool moved = false;
        if (lbl_802D37D8.unk0 != tip.unk0 || lbl_802D37D8.unk4 != tip.unk4 || lbl_802D37D8.unk8 != tip.unk8) {
            moved = true;
        }
        if (moved) {
            Vec end = hilt + (tip - hilt).fn_80194800_inline3();
            bool hit = false;
            if (fn_800AF188_inline(unk28, 0.0f, 0.125f, hilt, end, &h) ||
                fn_800AF188_inline(unk28, 0.0f, 0.125f, lbl_802D37D8, tip, &h) ||
                fn_800AF188_inline(unk28, 0.0f, 0.125f, lbl_802D37E4, tip, &h) ||
                fn_800AF188_inline(unk28, 0.0f, 0.125f, lbl_802D37D8, hilt, &h) ||
                fn_800AF188_inline(unk28, 0.0f, 0.125f, lbl_802D37E4, hilt, &h)) {
                hit = true;
            }
            if (hit) {
                if (!fn_800BE288(9, h.unk3C)) {
                    Struct_800ADEE0_Hit e;
                    e.unk0 = h.unk3C;
                    e.unk4 = 9;
                    e.unk8 = lbl_803C020C->scheduler->unk0;
                    unkAC.push_back(e);
                    ret = 1;
                    if (fn_800AD27C(in, &h)) {
                        fn_800AD580(h.unk0);
                    } else {
                        fn_800ADA30(h.unk0);
                        fn_800AB7D4(h.unk0);
                    }
                    h.unk3C->fn_8014A2D8();
                }
            } else {
                fn_800AF0D8(9);
            }
        }
    }
    lbl_802D37D8 = tip;
    lbl_802D37E4 = hilt;
    return ret;
}


void Class_800A5794::fn_800AF8D8(Struct_800A4FAC* in)  // attacking
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x28 bytes smaller; the original copies a struct
    // field by field where ours copies words; 305 of 496 instructions differ (ours has 11 fewer),
    // starting before the call to fn_801967A8.
    if (in->unk80_21 && unkC8) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        fn_800A9DB8_inline(pad, 5);
        unkC8 = 0;
        return;
    }
    if (unkC4) {
        if (!unk1A4) {
            lbl_803BEB90->fn_8008B730();
            fn_800BE6BC("characters/jack3/sounds/sheath_out", 0);
        }
        unk1A4 = 1;
        unk28->fn_8006B858(1);
        fn_800AF188(in);
        fn_800ADEE0(in);
        unkD0 = 0;
        if (unkC8 && fn_800BEB30()) {
            fn_800BEBC4(10.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1E, 0, 0), 1);
            fn_800B9DF8(in, unkC8);
            fn_800BEBC4(5.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1D, 0, 0), 1);
        } else {
            if (fn_800063C4()) {
                if (in->unk80_22) {
                    lbl_803BEBCC = 1;
                    unk12C = 12;
                } else {
                    unk28->fn_8006B858(0);
                    unk12C = 0;
                }
                unkC4 = 0;
                unkC8 = 0;
                fn_800BEBC4(10.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1E, 0, 1), 1);
            } else {
                fn_800A84F4(in);
            }
        }
    }
    Quat turn;
    Vec move;
    unk28->unk138->fn_800F109C(in->unk44, &move, &turn, 0);
    move *= 0.016666668f / in->unk44 * 60.0f;
    move = fn_800A4E94_inline3(in->unkE0, move);
    Vec d = move.fn_80194800_inline3();
    // No moving off a ledge while attacking
    Struct_80149624_Hit h;
    Vec from = d + in->unkA0;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, 0.0f, 0.0f, 0x10, &h) != 1) {
        move *= 0.0f;
    }
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, move, 0);
    Struct_80149624_Hit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec bottom = m.unk58 - up;
    Vec foot = m.unk58;
    Class_8006BB78::unk0 = m.unk64;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, foot, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->unk44;
        bottom = ((bottom - foot) * g.unk18) + foot;
        Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
        float z = Class_8006BB78::unk0.unk8;
        if (in->unkC4.unk8 < z) {
            z = in->unkC4.unk8;
        }
        Class_8006BB78::unk0.unk8 = z;
    } else {
        if (m.unk168) {
            float z = Class_8006BB78::unk0.unk8;
            if (m.unk84.unk40.unk8 < z) {
                z = m.unk84.unk40.unk8;
            }
            Class_8006BB78::unk0.unk8 = z;
        }
    }
    if (fn_8009AA2C(&g.unk20)) {
        unkC8 = 0;
        unkC4 = 0;
        in->unk40->fn_8006B464(0);
        in->unk40->fn_8006AEFC(99, 4);
        unk12C = 13;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, lbl_803BEB0C);
        in->unk40->fn_8006B21C(0.0f, foot, 0, below, in->unkE0);
    }
}


float lbl_803BEC0C = 0.0f;  // how far it has slid down to the next rung
float lbl_803BEC10 = 1.5707964f;
float lbl_803BEC14 = 0.5235988f;
float lbl_803BEC18 = 8.726646f;
float lbl_803BEC1C = 3.0f;
float lbl_803BEC20 = 6.0f;
float lbl_803BEC24 = 0.1f;
float lbl_803BEC28 = 50.0f;

// Messages for the camera on a ladder (0x18: let go of the player's heading; 0x1B: the heading's
// limits; 0x1C: the pitch)
struct Struct_800B0098_Cam {
    Struct_800B0098_Cam(int a, int b) : unk0(a), unk4(b) {}
    int unk0;
    int unk4;
};
struct Struct_800B0098_Cam2 {
    Struct_800B0098_Cam2(int a, int b, float c, float d, int e) : unk0(a), unk4(b), unk8(c), unkC(d), unk10(e) {}
    int unk0;
    int unk4;
    float unk8;
    float unkC;
    int unk10;
};
struct Struct_800B0098_Cam3 {
    Struct_800B0098_Cam3(int a, int b, float c, int d) : unk0(a), unk4(b), unk8(c), unkC(d) {}
    int unk0;
    int unk4;
    float unk8;
    int unkC;
};

// The rung above (up > 0) or below a rung
static inline void fn_800B0098_inline(Class_800A5794* self, Class_80149CAC* rung, float up,
                                      Class_80149CAC*& out)
{
    Struct_80149624_Hit h;
    Vec off(0.0f, 0.0f, up);
    Vec p = rung->fn_8014A2F0();
    const Vec q = p + off;
    if (self->fn_800A4E94(p, q, &h)) {
        out = h.unk3C;
    }
}

void Class_800A5794::fn_800B0098(Struct_800A4FAC* in)  // on a ladder
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 452 of
    // 1035 instructions differ (ours has 16 fewer), starting before the call to
    // Class_8008A768::fn_8008B764.
    static float lbl_803BFE64 = 25.0f * Class_80191558::unk8->unk18;
    int a = unk28->unk18C;
    if (!unk110) {
        unk12C = 0;
        return;
    }
    if (unk98 == 0) {
        unk114 = 0;
        unk118 = 0;
        if (unk1A4) {
            unk1A4 = 0;
            lbl_803BEB90->fn_8008B764();
        }
        unk98++;
    }
    if (unk98 == 1) {
        // Gets on
        Vec lp = unk110->fn_8014A2F0();
        Vec rel = lp - in->unkAC;
        Vec at(0.0f, 0.0f, 0.0f);
        Quat r = unk110->fn_8014A354();
        Vec off = -r.fn_8018EF1C() * 0.5f;
        at = lp + off;
        at.unk8 = in->unkAC.unk8;
        unk128 = fn_800A4E94_inline(fn_800FCC7C(unk110->fn_8014A354()), -3.1415927f, 3.1415927f);
        Quat face = fn_800FC630(unk128, 0.0f, 0.0f);
        Struct_80149624_Hit g;
        Vec from = at;
        Vec to = at - Vec(0.0f, 0.0f, 0.1f);
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
            to = from + (to - from) * g.unk18;
        }
        Vec below = at - Vec(0.0f, 0.0f, lbl_803BEB0C);
        unk28->fn_8006B21C(0.0f, at, 0, below, face);
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B0098_Cam(0x18, 0));
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B0098_Cam2(0x1B, 0, -1.2566371f, 1.2566371f, 0));
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B0098_Cam3(0x1C, 0, 1.2566371f, 0));
        unk98++;
    }
    if (unk98 == 2) {
        Class_80149CAC* l = unk110;
        unk98 = 3;
        if (0x10 & l->unk88) {
            fn_80006428(0xBA, 2);
            unk98 = 8;
            unk118 = unk110;
        } else {
            if (l->unk88 & 0x20) {
                fn_80006428(0xB8, 5);
                fn_800B0098_inline(this, unk110, -1.5f, unk118);
            } else {
                fn_800B0098_inline(this, l, 1.0f, unk118);
                fn_80006428(0xB4, 5);
            }
        }
    }
    if (unk98 == 3) {
        if (!fn_800063C4()) {
            fn_800B8924(in, 1);
            return;
        }
        unk98++;
    }
    if (unk98 == 4) {
        if (in->unk80_30) {
            Class_80199134* pad = fn_801967A8(lbl_803BFF44);
            fn_800A9DB8_inline(pad, 1);
            unk98 = 7;
        }
        if (unk98 == 4) {
            float y = in->unk48[0].unk0.unk4;
            int mode = 4;
            int anim;
            if (fabsf(y) > fabsf(in->unk48[0].unk0.unk0)) {
                if (!(0.0f < y)) {
                    if (y < 0.0f) {
                unk98 = 5;
                anim = 0xB7;
                if (!unk118) {
                    unk118 = unk110;
                }
                fn_800B0098_inline(this, unk118, -1.0f, unk114);
                if (!unk114) {
                    anim = 0xB9;
                    unk98 = 6;
                }
            }
                } else {
                unk98 = 5;
                anim = 0xB3;
                if (!unk118) {
                    unk118 = unk110;
                }
                fn_800B0098_inline(this, unk118, 1.0f, unk114);
                if (!unk114) {
                    anim = 0xB5;
                    unk98 = 6;
                }
            }
            } else {
                mode = 2;
                anim = 0xB6;
            }
            fn_80006428(anim, mode);
        }
    }
    if (unk98 == 5) {
        if (!fn_800063C4()) {
            // Hangs between the two rungs
            Vec a = unk114->fn_8014A2F0();
            Vec b = unk118->fn_8014A2F0();
            Quat q = fn_800FC630(in->unk7C, 0.0f, 0.0f);
            Vec off = -q.fn_8018EF1C() * 0.5f;
            Vec pa = a + off;
            Vec pb = off + b;
            float t = unk28->unk138->fn_800F4FBC();
            Vec p = pb * (1.0f - t) + pa * t;
            Vec below = p - Vec(0.0f, 0.0f, lbl_803BEB0C);
            Class_800683D4* c = unk28;
            c->fn_8006B21C(0.0f, p, 0, below, c->fn_8014A354());
        } else {
            unk98 = 4;
            if (unk114) {
                unk118 = unk114;
                unk114 = 0;
            }
        }
    }
    if (unk98 == 6) {
        if (!fn_800063C4()) {
            fn_800B8924(in, 1);
        } else {
            unk12C = 1;
            unk98 = 0;
            unk110 = 0;
            unk114 = 0;
            unk118 = 0;
        }
    }
    if ((unsigned int)(unk98 - 7) < 2) {
        // Slides down
        if (a != 0xBA) {
            fn_80006428(0xBA, 2);
        }
        if (0.5f < in->unk48[0].unk0.unk0) {
            unk98 = 8;
        }
        if (1.0f <= lbl_803BEC0C) {
            unk118 = unk114;
            unk114 = 0;
            lbl_803BEC0C = 0.0f;
            if (unk98 == 8) {
                unk98 = 4;
                return;
            }
        }
        if (!unk114) {
            fn_800B0098_inline(this, unk118, -1.0f, unk114);
            if (!unk114) {
                fn_80006428(0xB9, 4);
                unk98 = 6;
                return;
            }
        }
        float rate = 8.0f;
        if (unk98 == 7) {
            rate = 16.0f;
        }
        lbl_803BEC0C = fn_800A4E94_inline2(in->unk44 * rate + lbl_803BEC0C, 0.0f, 1.0f);
        // Hangs between the two rungs
        Vec a = unk114->fn_8014A2F0();
        Vec b = unk118->fn_8014A2F0();
        Quat q = fn_800FC630(in->unk7C, 0.0f, 0.0f);
        Vec off = -q.fn_8018EF1C() * 0.5f;
        Vec pa = a + off;
        Vec pb = off + b;
        Vec p = pb * (1.0f - lbl_803BEC0C) + pa * lbl_803BEC0C;
        Vec below = p - Vec(0.0f, 0.0f, lbl_803BEB0C);
        Class_800683D4* c = unk28;
        c->fn_8006B21C(0.0f, p, 0, below, c->fn_8014A354());
    }
}


int Class_800A5794::fn_800B10C4(Struct_800A4FAC* in)  // starts a roll
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 63 of 135 instructions differ
    // (ours has 3 more), starting before the call to fn_801967A8.
    int r = 0;
    if (in->unk88_31) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        fn_800A9DB8_inline(pad, 8);
        unk12C = 11;
        unk17C = in->unkE0;
        unk18C = in->unk108 * in->unk98->unk118;
        Vec p = unk18C - unk144 * (fn_vecops_inline(unk18C, unk144) / fn_vecops_inline(unk144, unk144));
        fn_vecops_inline2(p, fn_80194800_inline6(unk18C.fn_80194800_inline2()));
        unk18C = p;
        fn_80006428(0x51, 4);
        r = 1;
    }
    return r;
}

void Class_800A5794::fn_800B12D4(Struct_800A4FAC* in)  // rolling
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x20 bytes smaller; 137 of 211 instructions differ
    // (ours has 2 fewer), starting before the call to __15Struct_80099B2C.
    unk1F0 = 0.5f;
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, unk18C, 0);
    Class_8006BB78::unk0 = m.unk64;
    Struct_80149624_Hit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec foot = m.unk58;
    Vec bottom = m.unk58 - up;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, foot, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->unk44;
        bottom = ((bottom - foot) * g.unk18) + foot;
        Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
        float z = Class_8006BB78::unk0.unk8;
        if (in->unkC4.unk8 < z) {
            z = in->unkC4.unk8;
        }
        Class_8006BB78::unk0.unk8 = z;
    } else {
        if (m.unk168) {
            float z = Class_8006BB78::unk0.unk8;
            if (m.unk84.unk40.unk8 < z) {
                z = m.unk84.unk40.unk8;
            }
            Class_8006BB78::unk0.unk8 = z;
        }
    }
    Vec at = bottom;
    Vec below = at - Vec(0.0f, 0.0f, unk1F0);
    in->unk40->fn_8006B21C(0.0f, at, 0, below, unk17C);
    if (m.unk3C) {
        fn_800BE458(in, &m);
    } else {
        fn_800B32D4(in, &g);
    }
    if (0.7f < unk28->unk138->fn_800F4FBC()) {
        unk12C = 0;
        unk1F0 = 1.0f;
    }
}

void Class_800A5794::fn_800B1620(Struct_800A4FAC* in)  // knocked back
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x28 bytes smaller; 257 of 369 instructions differ
    // (ours has 9 fewer), starting before the call to Class_800F0F28::fn_800F109C.
    Vec move;
    Quat turn;
    unk28->unk138->fn_800F109C(in->unk44, &move, &turn, 0);
    move *= 0.016666668f / in->unk44 * 60.0f;
    move = fn_800A4E94_inline3(in->unkE0, move);
    Vec d = move.fn_80194800_inline3();
    // No moving off a ledge
    Struct_80149624_Hit h;
    Vec from = d + in->unkA0;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, 0.0f, 0.0f, 0x10, &h) != 1) {
        move *= 0.0f;
    }
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, move, 0);
    Struct_80149624_Hit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Class_8006BB78::unk0 = m.unk64;
    Vec bottom = m.unk58 - up;
    Vec foot = m.unk58;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, foot, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->unk44;
        bottom = ((bottom - foot) * g.unk18) + foot;
        Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
        float z = Class_8006BB78::unk0.unk8;
        if (in->unkC4.unk8 < z) {
            z = in->unkC4.unk8;
        }
        Class_8006BB78::unk0.unk8 = z;
    } else {
        if (m.unk168) {
            float z = Class_8006BB78::unk0.unk8;
            if (m.unk84.unk40.unk8 < z) {
                z = m.unk84.unk40.unk8;
            }
            Class_8006BB78::unk0.unk8 = z;
        }
    }
    Class_800683D4* c;
    if (fn_8009AA2C(&g.unk20)) {
        unkC4 = 0;
        unkC8 = 0;
        in->unk40->fn_8006B464(0);
        c = in->unk40;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, lbl_803BEB0C);
        in->unk40->fn_8006B21C(0.0f, foot, 0, below, in->unkF0);
        c = in->unk40;
        if (0 < c->unk22C || unk12C == 4) {
            int s = unk130;
            if (s != 1 && s != 23) {
                if (!fn_800063C4()) {
                    return;
                }
                s = in->unk80_22;
                if (s) {
                    unk9C = 0;
                    fn_80006428(0x53, 2);
                    s = 12;
                }
            }
            unk12C = s;
            return;
        }
    }
    c->fn_8006AEFC(99, 4);
    unk12C = 4;
}

void Class_800A5794::fn_800B1BE4(Struct_800A4FAC* in)  // in the air
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; 344 of 669 instructions differ
    // (ours has 1 more), starting before the call to powf.
    Vec vel = Class_8006BB78::unk0;
    Class_800683D4* c = unk28;
    bool lifted = false;
    float s = in->unk104 * c->unk134->unk118;
    float wx = in->unk108.unk0 * s;
    float wy = in->unk108.unk4 * s;
    float g = 50.0f - vel.unk8 * 0.025f;
    Vec want(wx, wy, vel.unk8);
    Vec v;
    if (in->unk114.unk0 & 8) {
        // An updraft
        want = in->unk114.unk4 + (want * 0.1f);
        if (in->unk114.unk4.unk8 != 0.0f) {
            g = 0.0f;
            lifted = true;
        } else {
            want.unk8 = vel.unk8;
        }
        float k = powf(0.3f, in->unk44);
        v = want + (vel - want) * k;
    } else {
        float k = powf(0.05f, in->unk44);
        v = want + (vel - want) * k;
    }
    if (in->unk80_29) {
        // Gliding
        if (v.unk8 < 0.0f) {
            v.unk8 = 0.0f;
        }
        if (in->unk80_30) {
            Class_80199134* pad = fn_801967A8(lbl_803BFF44);
            fn_800A9DB8_inline(pad, 1);
            v.unk0 = in->unk108.unk0 * s * 0.5f + v.unk0;
            v.unk4 = in->unk108.unk4 * s * 0.5f + v.unk4;
            v.unk8 = v.unk8 + 20.0f;
            fn_80006428(0xA1, 4);
            fn_800BE6BC("fx/sound/player/flap", 0);
        }
    }
    int a = unk28->unk18C;
    if (a == 0x48) {
        v.unk8 = -100.0f;
    }
    Class_8006BB78::unk0 = v;
    Struct_80099B2C m;
    fn_800AAE34(g, &m, in, Class_8006BB78::unk0, 1);
    Class_8006BB78::unk0 = m.unk64;
    if (unk1B4 && a == 0x48) {
        // The dive attack hits what is under it
        Vec down = Vec(0.0f, 0.0f, -1.0f) * (-Class_8006BB78::unk0.unk8 * 4.0f + c->fn_8014A3BC());
        Struct_80149624_Hit h;
        Vec p = c->fn_8014A2F0();
        Vec to = c->fn_8014A2F0() + down;
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, p, to, 0.0f, 0.0f, 0.0f, 0x10, &h) &&
            h.unk3C->fn_8014A3C8()) {
            h.unk3C->fn_8014A464(&Struct_800AD27C_Msg(3, (Class_800683D4*)h.unk3C, h.unk0));
        }
    }
    Quat rot = in->unkE0;
    if (!(unk12C & 0x100) && a != 0x61) {
        if ((unsigned int)(a - 0x4B) < 2) {
            fn_800AF188(in);
        } else if (a == 0xDB || a == 0xBE || a == 0x48) {
        } else if (a == 0x47) {
            Class_8006BB78::unk0.unk0 = 0.0f;
            Class_8006BB78::unk0.unk4 = 0.0f;
            m.unk64 = Class_8006BB78::unk0;
            if (fn_800063C4()) {
                fn_80006428(0x48, 3);
            }
        } else if (a == 0xBD) {
            if (fn_800063C4()) {
                fn_80006428(0xBE, 2);
            }
        } else if (a == 0x60) {
            if (fn_800063C4()) {
                fn_80006428(0x5F, 4);
            }
            if (0.75f <= c->unk138->fn_800F4FBC() && unk1B4) {
                // The dive attack
                if (!unk1A4) {
                    lbl_803BEB90->fn_8008B730();
                    unk1A4 = 1;
                }
                fn_80006428(0x47, 5);
                fn_8000644C(2.0f);
                fn_800BE6BC("characters/jack3/sounds/djump_attack_begin", 0);
                Vec drop(0.0f, 0.0f, -1.0f * 20.0f);
                Struct_80149624_Hit h;
                Vec to = c->unk7C + drop;
                if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, c->unk7C, to, 0.0f, lbl_803BEB30, lbl_803BEB30, 0x10, &h)) {
                    fn_800BEBC4(lbl_803BEB30, h.unk0, &Struct_800A60B8_Cam(0x1D, 0, 1), 1);
                }
                Class_8006BB78::unk0.unk4 = 0.0f;
                Class_8006BB78::unk0.unk0 = 0.0f;
                Class_8006BB78::unk0.unk8 = fn_80194800_inline6(lbl_803BEB2C * 4.0f * 50.0f);
                m.unk64 = Class_8006BB78::unk0;
            }
        } else if (lifted) {
            fn_80006428(0x62, 2);
        } else if ((unsigned int)(a - 0x58) <= 4) {
            if (fn_800063C4()) {
                fn_80006428(0x61, 2);
            }
        } else if (0.0f < Class_8006BB78::unk0.unk8) {
            if ((unsigned int)(a - 0x5D) >= 2) {
                fn_80006428(0x5D, 4);
            }
        } else if (unk1A8 && 0.0f > Class_8006BB78::unk0.unk8 && unk1AC) {
            // The double jump
            unk1AC = 0;
            unk1B0 = 1;
            fn_80006428(0x60, 4);
            Class_8006BB78::unk0.unk8 = fn_80194800_inline6((lbl_803BEB2C + lbl_803BEB2C) * 50.0f);
            m.unk64 = Class_8006BB78::unk0;
        } else {
            fn_80006428(0x5F, 2);
        }
    }
    Class_8006BB78::unk0 = m.unk64;
    Vec below = m.unk58 - Vec(0.0f, 0.0f, lbl_803BEB0C);
    unk204 += in->unkAC.unk8 - m.unk58.unk8;
    if (unk12C & 0x100) {
        unk28->fn_8006B390(m.unk58 - m.unk10);
    } else {
        unk28->fn_8006B21C(0.0f, m.unk58, 0, below, rot);
    }
    fn_800AAFA4(in, &m, &m.unk84);
    fn_800BE458(in, &m);
}

float lbl_803BEC2C = 2.0f;  // how fast it slides

void Class_800A5794::fn_800B2654(Struct_800A4FAC* in)  // sliding down a slope
{
    // NON-MATCHING: 80 of 182 instructions differ (ours has 2 more), starting before the call to
    // fn_8000647C.
    float fall = in->unk44 * 50.0f;
    unk12C = 2;  // (unused)
    Vec d = Class_8006BB78::unk0 - in->unkC4;
    float s = in->unk44 * lbl_803BEC2C * in->unk104;
    Vec up;
    Vec push;
    Quat rot;
    push = Class_8006BB78::unk0 + in->unk108 * s + fn_800A4E94_inline4() * fall;
    up = fn_800A4E94_inline5();
    int anim;
    float speed = 1.0f;
    if (in->unk48[0].unk8 != 0.0f) {
        anim = 0x28;
        speed = fn_8000647C(in->unk104 * unk28->unk134->unk118, 0x28);
    } else {
        anim = 1;
    }
    rot = in->unkE0;
    if (in->unk80_31 && in->unk80_29) {
        push.unk8 = 30.0f;
    }
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, push, 0);
    Class_8006BB78::unk0 = m.unk64;
    fn_80006428(anim, 2);
    fn_8000644C(speed);
    unk28->fn_8006B21C(0.0f, m.unk58, 0, m.unk58 - Vec(0.0f, 0.0f, lbl_803BEB0C), rot);
    fn_800AAFA4(in, &m, &m.unk84);
    fn_800BE458(in, &m);
}

void Class_800A5794::fn_800BE350()
{
    if (unk1B0) {
        return;
    }
    unk1AC = 1;
}

void fn_800BE368()  // loads the game again
{
    fn_800C3878(lbl_803BE6E4, lbl_802D06FC.unk10);
}

void Class_800A5794::fn_800BE394()  // forgets what it stands on
{
    unk5C = Struct_80149624_Mat();
    unk2C = 0;
}

void Class_800A5794::fn_800BE458(Struct_800A4FAC* in, Struct_80099B2C* m)  // what it stands on after a move
{
    Class_80149CAC* o = m->unkD0.unk3C;
    if (o && o != m->unk84.unk3C) {
        fn_80006350(o, m->unkD0.unk0, (int)&m->unkD0.unk20);
    }
    // (a compiled-out use of these two tests; the dead stores stand in for it)
    if (m->unk11C.unk3C && m->unk84.unk3C) {
        o = 0;
    } else {
        o = m->unk11C.unk3C;
    }
    fn_800B32D4(in, &m->unk84);
}


// A camera shake (type 0x17: how long, how hard)
struct Struct_800B2924_Cam {
    Struct_800B2924_Cam(int a, int b, int c, float d) : unk0(a), unk4(b), unk8(c), unkC(d) {}
    int unk0;
    int unk4;
    int unk8;  // frames
    float unkC;
};

void Class_800A5794::fn_800B2924(Struct_800A4FAC* in, Struct_80099B2C* m)  // lands
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; the original copies a struct
    // field by field where ours copies words; 233 of 620 instructions differ, starting before the
    // call to fn_800D4448.
    Vec pos = m->unk58;
    Vec below = pos - Vec(0.0f, 0.0f, lbl_803BEB0C);
    Struct_800683D4_Params* p = in->unk40->unk134;
    float fell = unk204;
    float lo = p->unk1D8;
    float hi = p->unk1DC;
    float boost = g_pMissionTracker->unk94[g_pMissionTracker->unk88] * 5.0f;
    unk204 = 0.0f;
    float t = (fell - lo) / ((boost + hi) - lo);
    if (0.0f <= t) {
        // A fall that hurts
        int hp = fn_800D4448(in->unk40->unk134);
        in->unk40->fn_8006B58C((int)((float)hp * g_pMissionTracker->unk94[g_pMissionTracker->unk88] *
                                     (t > 0.0f ? (t < 1.0 ? t : 1.0f) : 0.0f) * 0.125));
        in->unk40->unk254 = 60;
        if (((Class_800683D4*)lbl_803C020C->playerCritter)->unk22C < 1) {
            fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
            ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006AEFC(99, 4);
            unk12C = 13;
            return;
        }
        fn_800BE6BC("characters/jack3/sounds/damage_01", 0);
    }
    Class_8006BB78::unk0 = m->unk84.unk40;
    in->unk40->fn_8006B21C(0.0f, m->unk58, 0, below, in->unkE0);
    int a = unk28->unk18C;
    if (a == 0x4B || a == 0x4C) {
        in->unk40->fn_8006AEFC(0xB0, 4);
        in->unk40->unk138->unk54 = in->unk44 + in->unk44;
        fn_800BEBC4(10.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1E, 0, 1), 1);
    } else if (a == 0xDB) {
        in->unk40->fn_8006AEFC(0xDC, 4);
        in->unk40->unk138->unk54 = in->unk44 + in->unk44;
    } else if (a == 0x48) {
        in->unk40->fn_8006AEFC(0x49, 4);
        in->unk40->unk138->unk54 = in->unk44 + in->unk44;
        fn_800BEBC4(10.0f, unk28->unk7C, &Struct_800A60B8_Cam(0x1E, 0, 1), 1);
        unk12C = 10;
        if (unk1B4) {
            // The dive attack lands: a shock wave
            Vec pos = unk28->unk7C;
            const char* fx = "characters/jack3/fx/fx_dj_attack1";
            Struct_80149624_Hit h;
            Vec from = pos + Vec(0.0f, 0.0f, lbl_803BEB0C + 0.0f);
            Vec to = pos - Vec(0.0f, 0.0f, lbl_803BEB0C);
            if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, 0.0f, 0.0f, 0x100, &h)) {
                fx = "fx/fx_splash";
            }
            if (fx) {
                Vec at = m->unk58;
                at.unk8 -= in->unk40->fn_8014A3BC() * in->unk40->unk134->unkF8;
                Mat mt;
                fn_801952B0(mt, at);
                Class_800FE1A0 e;
                Struct_800FB90C id = fn_8014A850(unk28);
                Class_80107BB0_Vec4 cells;
                if (id.fn_800FB868_inline()) {
                    cells.fn_80107BB0_inline2(id);
                }
                e.fn_800FE2E8(fx, &cells, 0, 0, &mt, -1);
            }
            fn_800B8304(lbl_803BEB30 * 0.1f, lbl_803BEB34, lbl_803BEB3C, in->unk40, lbl_803BEB38);
            fn_800B8304(lbl_803BEB30, lbl_803BEB34, lbl_803BEB3C, in->unk40, 0);
            fn_800BEBC4(lbl_803BEB30 + lbl_803BEB30, unk28->fn_8014A2F0(), &Struct_800A60B8_Cam(0x1E, 0, 1), 1);
            lbl_803BEBAC = lbl_803BEBAC < 60 ? 60 : lbl_803BEBAC;
            ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B2924_Cam(0x17, 0, 30, 0.5f));
            return;
        }
    } else if (a == 0xBE) {
        in->unk40->fn_8006AEFC(0xBF, 4);
    } else if (in->unk104 != 0.0f) {
        // Lands running
        Vec v = in->unk108 * (in->unk104 * (in->unk98->unk118 + unk1F4));
        Vec push = v - unk144 * (fn_vecops_inline(v, unk144) / fn_vecops_inline(unk144, unk144));
        fn_vecops_inline2(push, fn_80194800_inline6(v.fn_80194800_inline2()));
        int n = 0x2E;
        float speed = fn_80194800_inline6(push.unk0 * push.unk0 + push.unk4 * push.unk4);
        if (speed < in->unk98->unk110) {
            n = 0x2D;
        }
        fn_80006428(n, 4);
        in->unk40->unk138->fn_800F4E98(fn_8000647C(speed, n));
        in->unk40->unk138->unk54 = in->unk44 + in->unk44;
    } else {
        in->unk40->fn_8006AEFC(0x2C, 4);
        in->unk40->unk138->unk54 = in->unk44 + in->unk44;
    }
    unk12C = 0;
    if (fn_8009A9A4(&m->unk70)) {
        fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_sand", 0);
    } else if (fn_8009A960(&m->unk70)) {
        fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_grass", 0);
    } else {
        fn_800BE598(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
    }
    unsigned int frames = (unsigned int)(lbl_803BEB50 * 60.0f);
    lbl_803BEBB0 = lbl_803BEBB0 < frames ? frames : lbl_803BEBB0;
    unk1A8 = 0;
    unk1B0 = 0;
    unk1B4 = 0;
}

void Class_800A5794::fn_800B32D4(Struct_800A4FAC* in, Struct_80149624_Hit* g)  // what it stands on
{
    // NON-MATCHING: 19 of 154 instructions differ (ours has 1 more), starting before the call to
    // Class_80004D5C::fn_80006350.
    if (!g->unk3C) {
        unk5C = Struct_80149624_Mat();
        unk2C = 0;
        return;
    }
    fn_80006350(g->unk3C, g->unk0, (int)&g->unk20);
    unk2C = g->unk3C;
    unk40 = g->unk0;
    unk34 = unk2C.fn_801960B8_inline2()->fn_8014A8BC(g->unk0);
    unk1C0 = unk2C.fn_801960B8_inline2()->fn_8014A354();
    unk5C = g->unk20;
}

void Class_800A5794::fn_800B3538()  // how long the pad has been left alone
{
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    if (pad->fn_80199134_inline3(1) || pad->fn_80199134_inline3(5) || pad->fn_80199134_inline3(0) || pad->fn_80199134_inline3(2) ||
        pad->fn_80199134_inline3(8) || pad->fn_80199134_inline3(6) || pad->fn_80199134_inline3(6) ||
        fn_80194800_inline6(pad->unk0[0].unk0 * pad->unk0[0].unk0 + pad->unk0[0].unk4 * pad->unk0[0].unk4) != 0.0f) {
        unk11C = 0.0f;
    } else {
        unk11C = unk11C + Class_80191558::unk8->unk18;
    }
}

// Freezes the game for a few frames when a hit lands
// The globals the static initializer builds, in its order
Class_80183234 lbl_803BFE90("control type", 0, 0, 2, 0);
Class_801053E8 lbl_803BFE94("sword_handle", 0.0f);
Class_801053E8 lbl_803BFE98("sakai_mode", 0.0f);
Class_80183234 lbl_803BFE9C("control/disableGuardTimer", 0, 0, 2, 0);
Class_80183234 lbl_803BFEA0("control/freezeFrame", 1, 0, 2, 0);
Class_80183234 lbl_803BFEA4("control/freezeFrameTweak", 5, 0, 0x3D, 0);
Class_80183234 lbl_803BFEA8("control/noPassiveReticle", 0, 0, 2, 0);
Class_80183234 lbl_803BFEAC("render/hitzones", 0, 0, 2, 0);
Class_80183234 lbl_803BFEB0("render/combatstuff", 0, 0, 2, 0);
float lbl_803BFEB4 = fn_80194800_inline6(250.0f);
Class_800FE1A0 lbl_802D3A18;
Class_801053E8 lbl_803BFEB8("PadJumpButton", 0.0f);
Class_801053E8 lbl_803BFEBC("PadAttack1Button", 0.0f);
Class_801053E8 lbl_803BFEC0("PadAttack2Button", 0.0f);
Class_801053E8 lbl_803BFEC4("PadGuardButton", 0.0f);
Class_801053E8 lbl_803BFEC8("PadFirstPersonButton", 0.0f);
Class_801053E8 lbl_803BFECC("PadVengeanceButton", 0.0f);
Class_801053E8 lbl_803BFED0("PadStick1X", 0.0f);
Class_801053E8 lbl_803BFED4("PadStick1Y", 0.0f);

class Class_800BF2B8 : public Class_80191558 {
public:
    Class_800BF2B8() : Class_80191558(fn_80192DE8(), 7) {}
    virtual ~Class_800BF2B8();
    virtual void fn_801916B8();

    int unk18;  // on
    float unk1C;  // the speeds to put back
    float unk20;
    int unk24;  // frames left
};

Class_800BF2B8 lbl_802D3A24;

int Class_800A5794::fn_800B3628()  // a hit landed: freezes the game
{
    int a = unkA0;
    if (a == 1 && (unkA0 = 0, lbl_803BFEA0.fn_80183234_inline())) {
        lbl_802D3A24.unk24 = lbl_803BFEA4.fn_80183234_inline();
        lbl_802D3A24.unk18 = a;
        if (!lbl_802D3A24.fn_80191558_inline()) {
            lbl_802D3A24.unk1C = fn_80084FD4();
            lbl_802D3A24.unk20 = fn_80084FE4();
            fn_80084FCC(0.0f);
            fn_80084FDC(0.0f);
            Class_80192DE8* s = lbl_802D3A24.fn_80191558_inline5();
            lbl_802D3A24.unkC = s->unk0 + 1;
            lbl_802D3A24.fn_80191558_inline4(&s->unk31C[lbl_802D3A24.unkC & 63]);
        }
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B2924_Cam(0x17, 0, 2, 0.0625f));
        return 1;
    }
    int r = 1;
    if (!lbl_802D3A24.unk18) {
        r = 0;
    }
    return r;
}

void Class_800A5794::fn_801916B8()  // update
{
    // NON-MATCHING: 131 of 262 instructions differ (ours has 13 fewer), starting before the call to
    // __15Struct_800A4FAC.
    fn_800B3538();
    if (300.0f < unk11C && unk8C.fn_800FE5E0() && lbl_803BEB98->unk4 == -1) {
        unk12C = 24;
    }
    int was = unk12C;
    Struct_800A4FAC in;
    if (unk12C == 23) {
        in.unk94 = 1;
    }
    fn_800A9DB8(&in);
    if (in.unk94) {
        lbl_803BE43C |= 1;
    } else {
        lbl_803BE43C &= ~1;
    }
    fn_80191558_inline7(this);
    unk28->unk138->fn_800F5384();
    if (lbl_803BFEAC.fn_80183234_inline()) {
        // Shows the sword and the limbs
        Vec tip = fn_800AD160("m_swordtip").unk0;
        Vec hilt = fn_800AD160("m_gun").unk0;
        Struct_800AD160 rToe = fn_800AD160((lbl_8026D9B4[1]));
        Struct_800AD160 lToe = fn_800AD160(lbl_8026D9B4[0]);
        Struct_800AD160 rHand = fn_800AD160(lbl_8026D9B4[3]);
        Struct_800AD160 lHand = fn_800AD160(lbl_8026D9B4[2]);
        Vec d = (tip - hilt).fn_80194800_inline3();
        fn_8015C014(0.125f, hilt, lbl_80389184);
        fn_8015C014(0.125f, hilt + d, lbl_80389184);
        fn_8015C014(rToe.unkC, Vec(rToe.unk0), lbl_803891C4);
        fn_8015C014(lToe.unkC, lToe.unk0, lbl_803891C4);
        fn_8015C014(rHand.unkC, rHand.unk0, lbl_803891C4);
        fn_8015C014(lHand.unkC, lHand.unk0, lbl_803891C4);
    }
    unk1E8 = unk28->unk138->fn_800F4FBC();
    fn_800B40AC(&in);
    unk1E4 = unk28->unk138->fn_800F4FBC();
    fn_800B3B84();
    fn_800BE4D4(&in);
    unk130 = was;
    float t = 0.0f;
    if (unk12C == was) {
        t = Class_80191558::unk8->unk18 + unk134;
    }
    unk134 = t;
    unk138 += Class_80191558::unk8->unk18;
    unk28->unk1B8 = 0 < unk28->unk254;
}

// A character's position, by value: the copy is filled frame-relative with its address passed
// straight on, where a `Vec(c->unk7C)` temporary at the frame base goes through the copy
// constructor's `this` register
static inline Vec fn_800BE6BC_inline(const Class_800683D4* c)
{
    return c->unk7C;
}

void Class_800A5794::fn_800B3B84()  // touches what it stands in
{
    Vec p = fn_800BE6BC_inline(unk28);
    Struct_80149624_Hit h;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, p, p, 0.0f, 1.5f, 1.5f, 0x80, &h)) {
        h.unk3C->fn_8014A464(&Struct_80004D5C_Msg(unk28, p, &h.unk20));
    }
}

void Class_800A5794::fn_800B3C94(Struct_800A4FAC* in)  // carried
{
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, Vec(0.0f, 0.0f, 0.0f), 0);
    Class_8006BB78::unk0 = m.unk64;
    in->unk40->fn_8006B390(m.unk58 - m.unk10);
    fn_800BE458(in, &m);
}

int lbl_803BEC30 = 0;  // looking for a pole

int Class_800A5794::fn_800B3DA8(Struct_800A4FAC* in)  // grabs a pole
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes larger; 59 of 193 instructions differ,
    // starting before the call to fn_8018EF1C.
    if (in->unk80_27) {
        Struct_80149624_Hit h;
        lbl_803BEC30 = 1;
        Vec from = Vec(unk28->unk7C) - in->unkE0.fn_8018EF1C() * 0.5f;
        Vec to = Vec(unk28->unk7C) + in->unkE0.fn_8018EF1C() * 0.5f;
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, 1.0f, 1.0f, 0x20, &h) &&
            h.unk3C && !h.unk3C->fn_8014A2D8() && (h.unk3C->unk88 & 0x80)) {
            Vec p(h.unk3C->fn_8014A2F0().unk0, h.unk3C->fn_8014A2F0().unk4, unk28->fn_8014A2F0().unk8);
            unk28->fn_800683D4(0.0f, p, h.unk3C->fn_8014A354());
            unk128 = fn_800FCC7C(h.unk3C->fn_8014A354());
            fn_80006428(0xDD, 4);
            unk12C = 20;
            return 1;
        }
        lbl_803BEC30 = 0;
    }
    return 0;
}

void Class_800A5794::fn_800BE4D4(Struct_800A4FAC* in)  // in water: the looped sound
{
    if (in->unk128 != 0.0f) {
        if (unk1E0 != 1) {
        unk1E0 = 1;
    }
    } else {
        if (unk1E0) {
            unk1E0 = 0;
            fn_800BE7A8(0);
        }
    }
}


// A bone of an animation player (its matrix and whether it is overridden)
void fn_800C3878(int slot, const char* spot);  // loads the game again
extern int lbl_803BE56C;  // god mode (jackmain/unk_80062640.cpp)
extern int lbl_803BE6E4;  // the save slot (jackmain/frontend.cpp)
extern Vec4 lbl_80389154;  // colours
extern Vec4 lbl_80389164;

int lbl_803BEC34 = 0;  // the sword's trail is on
int lbl_803BEC38 = 0;  // fading out
int lbl_803BEC3C = 0;
int lbl_803BEC40 = 0;  // the hat weaving's step

// Scales a bone's first three rows
static inline void fn_800B40AC_inline(Mat& m, float s)
{
    m.unk0[0][0] *= s;
    m.unk0[0][1] *= s;
    m.unk0[0][2] = m.unk0[0][2] * s;
    m.unk0[0][3] *= s;
    m.unk0[1][0] *= s;
    m.unk0[1][1] *= s;
    m.unk0[1][2] *= s;
    m.unk0[1][3] *= s;
    m.unk0[2][0] *= s;
    m.unk0[2][1] *= s;
    m.unk0[2][2] *= s;
    m.unk0[2][3] *= s;
}

// An effect on the character, in its cell
static inline void fn_800B40AC_inline2(Class_800A5794* self, Class_800FE1A0& fx, const char* name, const Mat* m)
{
    Class_80107BB0_Vec4 cells;
    const Struct_800FB90C id = fn_8014A850(self->unk28);
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    Class_800FDA70* parent = 0;
    if (self->unk28) {
        parent = self->unk28;
    }
    fx.fn_800FE2E8(name, &cells, 0, parent, m, -1);
}

// A colour scaled
static inline Vec4 fn_800B40AC_inline3(const Vec4& c, float k)
{
    return Vec4(k * c.unk0, c.unk4 * k, c.unk8 * k, c.unkC * k);
}

void Class_800A5794::fn_800B40AC(Struct_800A4FAC* in)  // the states
{
    // NON-MATCHING: the original inlines the reticle's setters; its stack frame is 0x18 bytes
    // larger and an if/else is laid out the other way round (579 of 2276 instructions differ).
    Class_800683D4* c = unk28;
    // Mad Jack
    if (!unk200) {
        void* body;
        if (lbl_803BEBC4 && (body = fn_800BF22C("characters/madjack_body", 0))) {
            float k = 0.75f;
            lbl_803C020C->fader->fn_v01(0.0f, Vec4(fn_800B40AC_inline3(lbl_80389174, k)));
            lbl_803C020C->fader->fn_v00(2.0f, Vec4(fn_800B40AC_inline3(lbl_80389174, k)));
            fn_800BDE04();
            unk28->fn_8006AC28(body);
            lbl_803BEB98->fn_800899F8();
            unk200 = 1;
        }
    } else {
        void* body;
        if (!lbl_803BEBC4 && (body = fn_800BF22C("characters/jack3", 0))) {
            lbl_803C020C->fader->fn_v01(0.0f, lbl_80389154);
            lbl_803C020C->fader->fn_v00(2.0f, lbl_80389154);
            fn_800BDE04();
            unk28->fn_8006AC28(body);
            lbl_803BEB98->fn_800899F8();
            unk200 = 0;
        }
    }
    if (unk12C != 20 && !unkF8.fn_800FE5E0()) {
        unkF8.fn_800FE3B8(0);
        unkF8.fn_800FDDC8();
    }
    if (unk1A0) {
        unk12C = 18;
    }
    // The reticle
    int frames;
    if (unk12C == 18) {
        if (lbl_803BFEA8.fn_80183234_inline()) {
            lbl_803BEB9C->unk68 = 0;
        }
        lbl_803BEB9C->fn_8008F3DC(0);
        lbl_803BEB9C->fn_8008F64C(0.19634955f, 0.19634955f);
        lbl_803BEB9C->fn_8008F514(50.0f);
        frames = 15;
    } else {
        if (lbl_803BFEA8.fn_80183234_inline()) {
            lbl_803BEB9C->unk68 = 1;
        }
        lbl_803BEB9C->fn_8008F3DC(0);
        lbl_803BEB9C->fn_8008F64C(3.1415927f, 0.7853982f);
        lbl_803BEB9C->fn_8008F514(25.0f);
        frames = 30;
    }
    lbl_803BEB9C->unk64 = frames;
    lbl_803BEB9C->unk78 = fn_800FC630(in->unkDC, in->unk84, 0.0f);
    // A fall that is too long kills it
    if (in->unk12C && !in->unk80_29) {
        unk120 += in->unk44;
        if (unk120 > lbl_803BEBB8 && c->unk22C) {
            c->fn_8014A464(&Struct_800B0098_Cam(0x2F, 0));
        }
    } else {
        unk120 = 0.0f;
    }
    unkA8 += 0.016666668f;
    if (unkA8 >= lbl_803BEB84) {
        unkA8 = 0.0f;
        unkA4--;
        if (unkA4 < 0) {
            unkA4 = 0;
        }
    }
    // Shirtless when hurt
    if (lbl_803BEB98->unk4 == -1) {
        if (unk28->unk22C < 50) {
            if (!unk198 && unk1FC) {
                unk28->fn_8006AC28(unk1FC);
                unk198 = 1;
            }
        } else if (unk198) {
            fn_800BEC14();
            unk198 = 0;
        }
    }
    if (!fn_800B3628()) {
        if (fn_800BECCC(in)) {
            fn_800BED8C();
        } else {
            fn_800BEE6C();
        }
        if (fn_800BEC7C(in)) {
            fn_800BB51C();
            if (!lbl_803BE56C && !g_pMissionTracker->unk4CF4) {
                unk28->fn_8006B6E8(-((float)unk28->unk134->unk1BC / lbl_803BEB24) * 0.016666668f *
                                   g_pMissionTracker->unkC4[g_pMissionTracker->unk90]);
            }
        } else {
            fn_800BB6D0();
        }
    }
    // The d-pad picks a sword
    if (in->unk130 == 1) {
        for (int i = 1; i < 6; i++) {
            int k;
            if (lbl_803BEB90 && ((k = (lbl_803BEB90->unk50 + i) % 5) == 0 || 0 < g_pMissionTracker->unk124[k])) {
                lbl_803BEB90->fn_8008B690(k);
                break;
            }
        }
    } else if (in->unk130 == -1) {
        for (int i = 1; i < 6; i++) {
            int k;
            if (lbl_803BEB90 &&
                ((k = (lbl_803BEB90->unk50 - (i - 5)) % 5) == 0 || 0 < g_pMissionTracker->unk124[k])) {
                lbl_803BEB90->fn_8008B690(k);
                break;
            }
        }
    }
    if (unk28->unk230 == 0.0 && lbl_803BEB90) {
        lbl_803BEB90->fn_8008B690(0);
    }
    // Riding what it stands on
    Class_80149CAC* o = unk2C.fn_801960B8_inline2();
    if (o && o->unk88 & 0x20000000) {
        Vec old = unk40;
        unk40 = o->fn_8014A8DC(unk34);
        in->unkB8 = unk40 - old;
        in->unkC4 = o->fn_8014A398(unk40) * (o->Class_80191558::unk8->unk18 / in->unk44);
        in->unkAC += in->unkB8;
        if (unk15C) {
            Class_8006BB78::unk0 += (in->unkC4 - unk150);
        }
        unk150 = in->unkC4;
        unk15C = 1;
    } else {
        in->unkB8.unk0 = 0.0f;
        in->unkB8.unk4 = 0.0f;
        in->unkB8.unk8 = 0.0f;
        in->unkC4.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
        unk15C = 0;
    }
    if (fn_800AAC28()) {
        return;
    }
    if ((unk12C & 0x100) && (fn_800063C4() || unk134 >= unk140)) {
        unk12C &= ~0x100;
        unk140 = 3.4028235e+38f;
    }
    // The sword's trail
    Struct_800AD160 tip = fn_800AD160("m_swordtip");
    Class_800F0F28* anim = unk28->unk138;
    bool stop;
    if (!lbl_803BEC34) {
        stop = !unk1A4;
        if (unk1A4 && tip.unkC != 0.0f) {
            lbl_803BEB90->fn_8008ACAC();
            lbl_803BEC34 = 1;
        }
    } else {
        stop = !unk1A4 || tip.unkC == 0.0f;
    }
    if (stop) {
        if (unk12C != 7 && unkC4) {
            unkC4 = 0;
            unkC8 = 0;
        }
        lbl_803BEB90->fn_8008B708();
        lbl_803BEC34 = 0;
    }
    if (unk1A4 && 10.0f < unk11C && unk12C != 16) {
        fn_80006428(0xB1, 4);
        unk12C = 16;
    }
    fn_800BABCC(in);
    if (unk12C != 6) {
        unk98 = 0;
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B0098_Cam2(0x1B, 0, 0.0f, 0.0f, 1));
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800B0098_Cam3(0x1C, 0, 0.0f, 1));
    }
    for (;;) {
        switch (unk12C) {
        case 4:  // dying
            fn_800B8924(in, 0);
            if (!fn_800063C4()) {
                return;
            }
            unk12C = 5;
            return;
        case 5:  // dead: fades out and loads again
            if (!lbl_803BEC38) {
                lbl_803C020C->fader->fn_v01(0.25f, lbl_80389164);
                lbl_803BEC38 = 1;
                return;
            }
            if (lbl_803C020C->fader->fn_v02()->unkC >= 1.0f) {
                lbl_803BEC38 = 0;
                lbl_803C020C->unkDC->unk4 = 1;
                fn_800C3878(lbl_803BE6E4, lbl_802D06FC.unk10);
                return;
            }
            return;
        case 23:
            if (unk138 > 1.8f) {
                unk12C = 1;
                return;
            }
            return;
        case 0:  // on the ground
            unk128 = in->unk9C;
            if (fn_800BA1D4(in) || fn_800ACEB0(in) || fn_800AC850(in) || fn_800ACB44(in) || fn_800BEA34(in) ||
                fn_800BEEF4(in)) {
                return;
            }
            fn_800ABAD4(in);
            return;
        case 19:
            fn_800BA8F8(in);
            return;
        case 6:  // on a ladder
            fn_800B0098(in);
            return;
        case 22:
            if (fn_800A7C54(in)) {
                return;
            }
            fn_800BBAF0(in);
            return;
        case 11:  // rolling
            unk128 = in->unk9C;
            fn_800B12D4(in);
            return;
        case 12:  // guarding
            fn_800BA4CC(in, 1);
            if (fn_800BB824(in) || fn_800A7C54(in)) {
                return;
            }
            fn_800ACEB0(in);
            return;
        case 7:  // attacking
            unk128 = in->unk9C;
            fn_800AF8D8(in);
            return;
        case 2:  // sliding
            unk128 = in->unk9C;
            if (fn_800AC850(in)) {
                return;
            }
            fn_800B2654(in);
            return;
        case 1:
        case 0x101: {  // in the air
            unk128 = in->unk9C;
            bool jump;
            if (in->unk80_30) {
                Class_80199134* pad = fn_801967A8(lbl_803BFF44);
                fn_800A9DB8_inline(pad, 1);
                jump = true;
            } else {
                jump = false;
            }
            if (jump && !unk1B0) {
                unk1AC = 1;
            }
            fn_800ACC48(in);
            fn_800B1BE4(in);
            return;
        }
        case 0x100:  // carried
            fn_800B3C94(in);
            return;
        case 13:  // knocked back
            fn_800B1620(in);
            return;
        case 15:
            fn_800BA4CC(in, 1);
            if (!fn_800063C4()) {
                return;
            }
            if (in->unk80_22 != 0) {
                unk9C = 0;
                unk12C = 12;
                return;
            }
            unk12C = 0;
            return;
        case 16: {  // puts the sword away
            if (fn_800063C4()) {
                unk12C = 0;
                return;
            }
            if (!anim) {
                return;
            }
            Vec sw;
            anim->fn_800F4CA0(anim->fn_800F4F54(), "m_sword_switch", unk28->unk190, &sw.unk0, 8, 11);
            if (sw.unk4 != 0.0f) {
                unk1A4 = 0;
                lbl_803BEB90->fn_8008B764();
            }
            fn_800B8924(in, 0);
            return;
        }
        case 18: {  // holds the sword up
            fn_800BA4CC(in, 1);
            if (fn_800BA1D4(in)) {
                return;
            }
            Class_800683D4* j = unk28;
            Vec below = j->unk7C - Vec(0.0f, 0.0f, lbl_803BEB0C);
            j->fn_8006B21C(0.0f, j->unk7C, 0, below, in->unkE0);
            unk128 = in->unkDC;
            int a = unk28->unk18C;
            int z = in->unk80_14;
            if (!z && a != 0xC5) {
                fn_80006428(0xC5, 4);
                unk1A0 = 0;
                lbl_803BEB94->fn_8008A6F0();
                fn_800BCC10(0.0f);
                ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800A60B8_Cam(0x1A, z, z));
            }
            if (!fn_800063C4()) {
                return;
            }
            if (a == 0xC5) {
                unk12C = 0;
                lbl_803BEB94->fn_8008A6A4();
                return;
            }
            if (a == 0xC1 || a == 0xC4) {
                fn_80006428(0xC0, 2);
            }
            return;
        }
        case 17: {  // draws the sword
            fn_800B8924(in, 0);
            if (lbl_803BEC3C && (fn_800BEA34(in) || fn_800ACB44(in) || fn_800AC850(in))) {
                lbl_803BEC3C = 0;
                return;
            }
            if (unk130 == 1) {
                fn_800B8E58(in);
                unk12C = 1;
                return;
            }
            Vec sw;
            anim->fn_800F4CA0(anim->fn_800F4F54(), "m_sword_switch", unk28->unk190, &sw.unk0, 8, 11);
            if (fn_800063C4()) {
                unk12C = 0;
                lbl_803BEC3C = 0;
                return;
            }
            if (lbl_803BEC3C) {
                return;
            }
            if (sw.unk4 == 0.0f) {
                return;
            }
            fn_800B8E58(in);
            lbl_803BEC3C = 1;
            return;
        }
        case 20:
            fn_800BA4CC(in, 1);
            if (!fn_800063C4()) {
                return;
            }
            if (unk28->unk18C == 0xDE) {
                unkF8.fn_800FE3B8(1);
                unkF8.fn_800FDDC8();
            }
            lbl_803BE43C &= ~1;
            unk12C = 0;
            return;
        case 21: {  // a shrine's gift
            fn_800BA4CC(in, 1);
            unk168 += Class_80191558::unk8->unk18;
            if (!fn_800063C4()) {
                return;
            }
            switch (unk28->unk18C) {
            case 0xDF: {
                fn_80006428(0xE0, 2);
                Mat m;
                PSMTX44Identity(m.unk0);
                char name[256];
                switch (unk16C) {
                case 0:
                    sprintf(name, "hub_effect/heavenly_light/fx_heavenly_light_red");
                    break;
                case 1:
                    sprintf(name, "hub_effect/heavenly_light/fx_heavenly_light");
                    break;
                case 2:
                    sprintf(name, "hub_effect/heavenly_light/fx_heavenly_light_yellow");
                    break;
                }
                fn_800B40AC_inline2(this, unk104, name, &m);
                unk104.fn_800FE4EC("m_anchor");
                unk168 = 0.0f;
                return;
            }
            case 0xE0:
                if (unk168 <= 3.0f) {
                    return;
                }
                unk104.fn_800FE3B8(1);
                unk104.fn_800FDDC8();
                fn_80006428(0xE1, 4);
                return;
            case 0xE1: {
                int k = unk16C;
                lbl_803BE43C &= ~1;
                unk12C = 0;
                switch (k) {
                case 0:
                    g_pMissionTracker->fn_80095754(g_pMissionTracker->unk88 + 1);
                    unk28->fn_8006B668();
                    break;
                case 1:
                    g_pMissionTracker->fn_800957EC(g_pMissionTracker->unk90 + 1);
                    unk28->fn_8006B784();
                    break;
                case 2:
                    g_pMissionTracker->fn_800957A0(g_pMissionTracker->unk8C + 1);
                    break;
                }
                return;
            }
            }
            return;
        }
        case 10:
            fn_800BA4CC(in, 1);
            if (fn_800063C4()) {
                unk12C = 0;
            }
            return;
        case 14:
            if (fn_800063C4()) {
                unk12C = 0;
            }
            return;
        case 24: {  // weaves a hat while idle
            static Class_800DFF98 lbl_802D37F0(unk28->Class_80191558::unk8, 8);
            static Class_800FE1A0 lbl_802D3814;
            if (unk1A4) {
                lbl_803BEB90->fn_8008B764();
                unk1A4 = 0;
            }
            Class_80199134* pad = fn_801967A8(lbl_803BFF44);
            bool touched;
            if (pad->fn_80199134_inline3(1) || pad->fn_80199134_inline3(5) || 0.0f < pad->unk18[0] || pad->fn_80199134_inline3(2) ||
                pad->fn_80199134_inline3(8) || pad->fn_80199134_inline3(6) || pad->fn_80199134_inline3(6)) {
                touched = true;
            } else {
                touched = fn_80194800_inline6(pad->unk0[0].unk0 * pad->unk0[0].unk0 +
                                              pad->unk0[0].unk4 * pad->unk0[0].unk4) != 0.0f;
            }
            if (touched) {
                lbl_802D37F0.fn_800E01F8();
                lbl_803BEC40 = 0;
                if (!lbl_802D3814.fn_800FE5E0()) {
                    lbl_802D3814.fn_800FE3B8(1);
                    lbl_802D3814.fn_800FDDC8();
                    unk12C = 0;
                    return;
                }
            }
            fn_800BA4CC(in, 1);
            switch (lbl_803BEC40) {
            case 0:
                c->fn_8006AEFC(0xE3, 4);
                fn_800B40AC_inline2(this, lbl_802D3814, "characters/jack3/fx/fx_hatweaving", 0);
                lbl_803BEC40++;
                return;
            case 1:
                if (!fn_800063C4()) {
                    return;
                }
                lbl_803BEC40++;
                return;
            case 2:
                lbl_802D37F0.fn_800E0068(10.0f);
                c->fn_8006AEFC(0xE4, 3);
                lbl_803BEC40++;
                return;
            case 3:
                if (lbl_802D37F0.unk20 != 3) {
                    return;
                }
                lbl_802D3814.fn_800FE3B8(1);
                fn_800B40AC_inline2(this, lbl_802D3814, "characters/jack3/fx/fx_hat", 0);
                c->fn_8006AEFC(0xE5, 5);
                lbl_803BEC40++;
                lbl_802D37F0.fn_800E01F8();
                return;
            case 4:
                if (!fn_800063C4()) {
                    return;
                }
                lbl_803BEC40++;
                return;
            case 5: {
                lbl_802D3814.fn_800FE3B8(1);
                fn_800B40AC_inline2(this, unk8C, "characters/jack3/fx/fx_armor_hat", 0);
                Class_800F0F28* a = unk28->unk138;
                Struct_800F5360* b = a->fn_800F4AFC("hair");
                if (b) {
                    fn_800B40AC_inline(b->unk0, 0.0f);
                    b->unkBC = 1;
                }
                b = a->fn_800F4AFC("pony1");
                if (b) {
                    fn_800B40AC_inline(b->unk0, 0.0f);
                    b->unk0.unk0[3][0] = 0.0f;
                    b->unk0.unk0[3][1] = 0.0f;
                    b->unk0.unk0[3][2] = 0.0f;
                    b->unk0.unk0[3][3] = 1.0f;
                    b->unkBC = 1;
                }
                unk12C = 0;
                lbl_803BEC40 = 0;
                return;
            }
            }
            break;
        }
        }
    }
}


extern Mat lbl_8038AE7C;  // the identity
class Class_80044144;
Class_80044144* fn_80059F28(Class_80004D5C* old);  // an AI controller in its place (jackmain/unk_80059A88.cpp)

int lbl_803BEC44 = 0;  // things that keep it busy

// Takes the woven hat off
static inline void fn_8006A7FC_inline(Class_800A5794* self)
{
    if (!(!self->unk8C.fn_800FE5E0())) {
        return;
    }
    Class_800F0F28* a = self->unk28->unk138;
    Struct_800F5360* b = a->fn_800F4AFC("hair");
    if (b) {
            b->unk0.fn_80194CF0_inline3(0, lbl_8038AE7C.fn_80194CF0_inline2(0));
            b->unk0.fn_80194CF0_inline3(1, lbl_8038AE7C.fn_80194CF0_inline2(1));
            b->unk0.fn_80194CF0_inline3(2, lbl_8038AE7C.fn_80194CF0_inline2(2));
            b->unkBC = 0;
        }
    b = a->fn_800F4AFC("pony1");
    if (b != 0) {
            b->unkBC = 0;
        }
    self->unk8C.fn_800FE3B8(0);
    self->unk8C.fn_800FDDC8();
}

// Puts its shirt back on
static inline void fn_8006A7FC_inline2(Class_800A5794* self)
{
    if (self->unk198) {
        self->fn_800BEC14();
        self->unk198 = 0;
    }
}

// Takes its shirt off when it is hurt, and puts it back on when it isn't (without armor)
static inline void fn_8006A7FC_inline4(Class_800A5794* self)
{
    if (lbl_803BEB98->unk4 != -1) {
        return;
    }
    Class_800683D4* c = self->unk28;
    if (c->unk22C < 50) {
        if (self->unk198) {
            return;
        }
        if (!self->unk1FC) {
            return;
        }
        c->fn_8006AC28(self->unk1FC);
        self->unk198 = 1;
    } else {
        fn_8006A7FC_inline2(self);
    }
}

void Class_800A5794::fn_8006A7FC(const int* msg)  // a message
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 413 of
    // 1907 instructions differ (ours has 9 more), starting before the call to
    // Class_8008A768::fn_8008B764.
    Class_800683D4* c;
    int hp;
    switch (msg[0]) {
    case 0x2D:
        *(int*)msg[2] = lbl_803BEB9C->unk40.fn_801960B8_inline2() == (Class_800683D4*)msg[1];
        return;
    case 0x26: {  // a shrine
        if (unk12C == 21) {
            return;
        }
        lbl_803BE43C |= 1;
        if (unk1A4) {
            lbl_803BEB90->fn_8008B764();
            unk1A4 = 0;
        }
        unk16C = msg[2];
        Quat q = ((Class_80149CAC*)msg[1])->fn_8014A354();
        float k = fn_80194800_inline(q.fn_8018D71C_inline());
        if (q.unkC < 0.0f) {
            k = -k;
        }
        q.unk0 *= k;
        q.unk4 *= k;
        q.unk8 *= k;
        q.unkC *= k;
        Vec at = ((Class_80149CAC*)msg[1])->fn_8014A2F0();
        Vec to(at.unk0, at.unk4, unk28->unk7C.unk8);
        Struct_80149624_Hit h;
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, at, to, 0.0f, 0.01f, 0.01f, 0x10, &h)) {
            to = h.unk0;
        }
        Vec up = to + Vec(0.0f, 0.0f, lbl_803BEB0C);
        unk28->fn_8006B0C8(up, 0, to, q, unk28->unk78);
        unk128 = fn_800FCC7C(q);
        fn_80006428(0xDF, 5);
        unk12C = 21;
        return;
    }
    case 0x25: {  // uses a key
        if (unk12C == 20) {
            return;
        }
        lbl_803BE43C |= 1;
        if (unk1A4) {
            lbl_803BEB90->fn_8008B764();
            unk1A4 = 0;
        }
        Quat q = ((Class_80149CAC*)msg[1])->fn_8014A354();
        Vec p = ((Class_80149CAC*)msg[1])->fn_8014A2F0() - q.fn_8018EF1C();
        p.unk8 = unk28->fn_8014A2F0().unk8;
        unk28->fn_800683D4(0.0f, p, q);
        unk128 = fn_800FCC7C(q);
        fn_80006428(msg[2], 5);
        if (msg[2] == 0xDE) {
            fn_800B40AC_inline2(this, unkF8, "characters/jack3/fx/fx_key", 0);
            unkF8.fn_800FE4EC("m_gun");
        }
        unk12C = 20;
        return;
    }
    case 0x2A:
        unk11C = 0.0f;
        if (!unk28->fn_8006B860()) {
            return;
        }
        unk28->fn_8006B858(0);
        fn_80006428(0xAC, 4);
        unk12C = 15;
        return;
    case 0x2B: {
        int s = unk12C;
        if (s == 4) {
            return;
        }
        if (s == 13 && unk28->unk22C < 1) {
            return;
        }
        if (s == 20) {
            return;
        }
        unk12C = 23;
        unk138 = 0.0f;
        return;
    }
    case 0x29: {  // knocked back
        if ((unsigned int)(unk12C - 4) < 2) {
            return;
        }
        c = unk28;
        if (c->unk1B8) {
            return;
        }
        if ((unsigned int)(c->unk18C - 0xDB) < 2) {
            return;
        }
        unk11C = 0.0f;
        c->fn_8006B858(0);
        Vec v = *(const Vec*)&msg[2];
        unk128 = fn_800FCC50(-v);
        Class_8006BB78::unk0 = v;
        fn_80006428(0xDB, 4);
        unk12C = 19;
        unk28->unk254 = 150;
        return;
    }
    case 3: {  // a hit
        int s = unk12C;
        if (s == 20 || s == 4 || s == 5) {
            return;
        }
        if (unk28->unk1B8) {
            return;
        }
        unk11C = 0.0f;
        lbl_802D05A4.fn_8006EAB8();
        const Struct_80006514_Msg* m = (const Struct_80006514_Msg*)msg;
        const Vec* at = &m->unk8;
        if (m->unk4) {
            at = &m->unk4->unk7C;
        }
        Vec from = *at;
        float rel = fn_800A4E94_inline(fn_800FCC50(from - unk28->unk7C) - fn_800FCC7C(unk28->fn_8014A354()),
                                       -3.1415927f, 3.1415927f);
        if (unkC4 && m->unk4 && m->unk4->fn_8014A2D8()) {
            unk28->fn_8006B858(0);
            if (fabsf(rel) < 1.5707964) {
                // Parries it
                unkC4 = 0;
                unkC8 = 0;
                fn_80006428(0xAC, 4);
                unk12C = 15;
                return;
            }
        }
        if (unk28->fn_8006B860()) {
            // Blocks it
            if (m->unk4 && m->unk4->fn_8014A2D8()) {
                Vec d = (unk28->unk7C - from).fn_80194800_inline3() * 10.0f;
                Class_8006BB78::unk0 = d;
                Class_8006BB78::unk0.unk8 = fn_80194800_inline6(25.0f);
            }
            fn_800AB7D4(m->unk8);
            lbl_803BEB90->unk54 = g_pMissionTracker->unk8C;
            if (fabsf(rel) < 0.7853982f) {
                if ((int)fn_801941C0(100) < 50) {
                    fn_80006428(0xD5, 5);
                } else {
                    fn_80006428(0xD4, 5);
                }
            } else if (!(fabsf(rel) >= 2.3561945)) {
                if (0.0f < rel) {
                    fn_80006428(0xD6, 5);
                } else {
                    fn_80006428(0xD7, 5);
                }
            } else {
                if (0.0f < rel) {
                fn_80006428(0xD8, 5);
            } else {
                fn_80006428(0xD9, 5);
            }
            }
            unk9C = 0;
            return;
        }
        Class_801053E8 v("game_camera_vulnerable_player");
        if (!lbl_803C020C->cameraStack->fn_800F6838() && v.fn_80105530() == 0.0f) {
            return;
        }
        fn_8006A7FC_inline(this);
        fn_800A60B8(m, 1);
        return;
    }
    case 0x23: {  // loses honor
        unk11C = 0.0f;
        lbl_802D05A4.fn_8006EAB8();
        if (!lbl_803BE56C && !g_pMissionTracker->unk4CF4 && 0.0f < unk28->unk230) {
            unk28->fn_8006B6E8((float)-msg[2]);
        }
        Mat m;
        PSMTX44Identity(m.unk0);
        Class_800FE1A0 fx;
        fn_800B40AC_inline2(this, fx, "fx/fx_honor_hit", &m);
        Class_80107BB0_Vec4 cells(fn_8014A850(unk28));
        fx.fn_800FE4A0(cells);
        return;
    }
    case 0xE:
        lbl_803BEC44++;
        unk11C = 0.0f;
        if (lbl_803BEC44 != 1) {
            return;
        }
        unk1D8 = 1;
        return;
    case 0xD:
        lbl_803BEC44--;
        unk11C = 0.0f;
        if (lbl_803BEC44 < 0) {
            lbl_803BEC44 = 0;
        }
        if (lbl_803BEC44) {
            return;
        }
        unk1D8 = 0;
        return;
    case 0xF:  // a pickup
        switch (msg[2]) {
        case 0:
            unk28->fn_8006B6E8((float)lbl_803BEB20);
            return;
        case 1:
            unk28->fn_8006B784();
            return;
        case 11:
            unk28->fn_8006B58C(-lbl_803BEB68);
            fn_8006A7FC_inline4(this);
            return;
        case 2:
            unk28->fn_8006B668();
            fn_8006A7FC_inline4(this);
            return;
        case 7:
            unkE8 += lbl_803BEB70;
            hp = unkE8;
            if (hp > unkEC) {
                hp = unkEC;
            }
            unkE8 = hp;
            return;
        case 8:
            unkE8 += lbl_803BEB74;
            hp = unkE8;
            if (hp > unkEC) {
                hp = unkEC;
            }
            unkE8 = hp;
            return;
        case 9:
            unkF0 += lbl_803BEB78;
            hp = unkF0;
            if (hp > unkF4) {
                hp = unkF4;
            }
            unkF0 = hp;
            return;
        case 10:
            unkF0 += lbl_803BEB7C;
            hp = unkF0;
            if (hp > unkF4) {
                hp = unkF4;
            }
            unkF0 = hp;
            return;
        case 4:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            lbl_803BEB98->fn_80088784(0);
            return;
        case 5:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            lbl_803BEB98->fn_80088784(1);
            return;
        case 6:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            lbl_803BEB98->fn_80088784(3);
            return;
        case 3:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            lbl_803BEB98->fn_80088784(2);
            return;
        case 15:
            unk28->fn_8006B868(1);
            return;
        case 12:
            g_pMissionTracker->unk70 += 1;
            return;
        case 13:
            g_pMissionTracker->unk70 += 5;
            return;
        case 14:
            g_pMissionTracker->unk70 += 25;
            return;
        case 0x1C:
            lbl_802D06FC.unk10 = (const char*)msg[4];
            return;
        default:
            return;
        }
    case 0x10: {  // a cheat
        const char* shurikens = "Infinite Shurikens";
        const char* arrows = "Infinite Arrows";
        const char* lotus = "Unattended Lotus";
        size_t n1 = strlen(shurikens);
        size_t n2 = strlen(arrows);
        size_t n3 = strlen(lotus);
        if (!strncmp((const char*)msg[2] + 0x20, shurikens, n1)) {
            lbl_803BEBA4 = *(const int*)msg[3];
            return;
        }
        if (!strncmp((const char*)msg[2] + 0x20, arrows, n2)) {
            lbl_803BEBA8 = *(const int*)msg[3];
            return;
        }
        if (!strncmp((const char*)msg[2] + 0x20, lotus, n3)) {
            lbl_803BEBA0 = *(const int*)msg[3];
            lbl_803BEBA4 = lbl_803BEBA0;
            lbl_803BEBA8 = lbl_803BEBA0;
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Default")) {
            if (lbl_803BEB90) {
                lbl_803BEB90->fn_8008B690(0);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Fire")) {
            if (lbl_803BEB90) {
                g_pMissionTracker->unk124[1] = (g_pMissionTracker->unk124[1] + 1) % 3;
                if (g_pMissionTracker->unk124[1] != 0) {
                    lbl_803BEB90->fn_8008B690(1);
                } else {
                    lbl_803BEB90->fn_8008B690(0);
                }
            }
            unk28->fn_8006B784();
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Crystal")) {
            if (lbl_803BEB90) {
                g_pMissionTracker->unk124[2] = (g_pMissionTracker->unk124[2] + 1) % 3;
                if (g_pMissionTracker->unk124[2] != 0) {
                    lbl_803BEB90->fn_8008B690(2);
                } else {
                    lbl_803BEB90->fn_8008B690(0);
                }
            }
            unk28->fn_8006B784();
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Ice")) {
            if (lbl_803BEB90) {
                g_pMissionTracker->unk124[3] = (g_pMissionTracker->unk124[3] + 1) % 3;
                if (g_pMissionTracker->unk124[3] != 0) {
                    lbl_803BEB90->fn_8008B690(3);
                } else {
                    lbl_803BEB90->fn_8008B690(0);
                }
            }
            unk28->fn_8006B784();
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Electric")) {
            if (lbl_803BEB90) {
                g_pMissionTracker->unk124[4] = (g_pMissionTracker->unk124[4] + 1) % 3;
                if (g_pMissionTracker->unk124[4] != 0) {
                    lbl_803BEB90->fn_8008B690(4);
                } else {
                    lbl_803BEB90->fn_8008B690(0);
                }
            }
            unk28->fn_8006B784();
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Default")) {
            fn_8006A7FC_inline2(this);
            if (lbl_803BEB98) {
                lbl_803BEB98->fn_80088784(-1);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Bamboo")) {
            fn_8006A7FC_inline2(this);
            if (lbl_803BEB98) {
                lbl_803BEB98->fn_80088784(0);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Rock")) {
            fn_8006A7FC_inline2(this);
            if (lbl_803BEB98) {
                lbl_803BEB98->fn_80088784(1);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Leather")) {
            fn_8006A7FC_inline2(this);
            if (lbl_803BEB98) {
                lbl_803BEB98->fn_80088784(2);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Urban")) {
            fn_8006A7FC_inline2(this);
            if (lbl_803BEB98) {
                lbl_803BEB98->fn_80088784(3);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Body : Default")) {
            fn_8006A7FC_inline2(this);
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Body : Shirtless")) {
            if (lbl_803BEB98->unk4 != -1 || unk198 || !unk1FC) {
                return;
            }
            unk28->fn_8006AC28(unk1FC);
            unk198 = 1;
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Unlock Scroll Combos")) {
            g_pMissionTracker->fn_80095C84(9, 0);
            g_pMissionTracker->fn_80095C84(10, 0);
            g_pMissionTracker->fn_80095C84(11, 0);
            g_pMissionTracker->fn_80095C84(12, 0);
            g_pMissionTracker->fn_80095C84(13, 0);
            g_pMissionTracker->fn_80095C84(14, 0);
            g_pMissionTracker->fn_80095C84(15, 0);
            g_pMissionTracker->fn_80095C84(16, 0);
            g_pMissionTracker->fn_80095C84(17, 0);
            g_pMissionTracker->fn_80095C84(18, 0);
            g_pMissionTracker->fn_80095C84(19, 0);
            g_pMissionTracker->fn_80095C84(20, 0);
        }
        return;
    }
    case 0x11:
        *(int*)msg[3] = unkE8;
        *(int*)msg[4] = unkEC;
        return;
    case 0x12:
        unkE8 = msg[2];
        return;
    case 0x13:
        *(int*)msg[3] = unkF0;
        *(int*)msg[4] = unkF4;
        return;
    case 0x14:
        unkF0 = msg[2];
        return;
    case 0x15:
        *(int*)msg[2] = unk28->fn_8006B884();
        return;
    case 0x20:
        lbl_803BEB90->fn_8008B690(msg[2]);
        return;
    case 0x21:  // a hit landed
        if (!lbl_803BE56C && !g_pMissionTracker->unk4CF4 && msg[2]) {
            unk28->fn_8006B6E8(-((float)unk28->unk134->unk1BC / lbl_803BEB24) * lbl_803BEB8C);
        }
        if (unk28->unk230 != 0.0f) {
            return;
        }
        lbl_803BEB90->fn_8008B690(0);
        return;
    case 0x22:
        if (lbl_803BEB90) {
            *(int*)msg[2] = lbl_803BEB90->unk50;
            return;
        }
        *(int*)msg[2] = 0;
        return;
    case 0x27:  // an AI takes over
        if (fn_80191558_inline()) {
            fn_801913F8();
        }
        unk28->fn_8006ACF8((Class_8006BB78*)fn_80059F28(this), 1);
        unk28->fn_8014A464(msg);
        return;
    case 0x2C:  // its health changed
        fn_8006A7FC_inline4(this);
        return;
    case 0x2F:
        unk12C = 5;
        return;
    default:
        return;
    }
}

int Class_800A5794::fn_800B81E4()  // the landing sound
{
    float k = 0.433f;
    void* d = fn_8000E4A4("characters/jack3/sounds/jumpland_sand", 0);
    if (d) {
        Class_801452A8* s = fn_8014458C((const Struct_801500D4_Data*)d, 0, 0);
        if (s) {
            if (s->fn_80144954()) {
                s->fn_80144AD0(fn_800BE6BC_inline(unk28));
            }
            s->fn_80144A18(fn_8019412C(-k, k));
            s->fn_80144B28();
            s->fn_80144BEC();
        }
    }
    return 0;
}

void fn_8014928C(Class_8017D3F8* tree, const Class_80039DD0& box, Class_8017D3F8_Vec& out);  // what is in the box

// A segment test against an object (Class_80149CAC::fn_8014A8A4; jackmain/aicombat.cpp has the same)
struct Struct_800B8304_Seg {
    Class_800683D4* unk0;  // who asks
    float unk4;
    float unk8;  // radius
    float unkC;  // height
    float unk10;
    float unk14;
    unsigned long unk18;  // mask
    Vec unk1C;
    Vec unk28;
    Vec unk34;
    Vec unk40;
};

void Class_800A5794::fn_800B8304(float r, float h, float kb, Class_800683D4* c, int damage)  // a shock wave
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes smaller; the original copies a struct
    // field by field where ours copies words; 194 of 392 instructions differ (ours has 16 fewer),
    // starting before the call to __14Class_80191A44Ul.
    Class_8017D3F8_Vec found(0);
    Class_80039DD0 box;
    box.fn_8017EA60(c->fn_8014A2F0());
    box.fn_80039DD0_inline4(Vec(r, r, h));
    fn_8014928C((Class_8017D3F8*)lbl_803C020C->things, box, found);
    if (found.unkC != 0) {
        Struct_800B8304_Seg seg;
        seg.unk0 = c;
        seg.unk4 = 0.0f;
        Vec p = c->fn_8014A2F0();
        seg.unk28 = seg.unk1C = p;
        seg.unk8 = r;
        seg.unkC = h;
        if (r == 0.0f || h == 0.0f) {
        seg.unk14 = 1.0f;
        seg.unk10 = 1.0f;
    } else {
        seg.unk14 = r / h;
        seg.unk10 = h / r;
    }
        seg.unk18 = 0x10;
        seg.unk34.fn_80194800_inline4(p.unk0, p.unk4, p.unk8 * seg.unk14);
        seg.unk40.fn_80194800_inline4(p.unk0, p.unk4, p.unk8 * seg.unk14);
        for (unsigned long i = 0; i < found.unkC; i++) {
        Class_80149CAC* o = (Class_80149CAC*)found[i];
        if (o == c) {
            continue;
        }
        Struct_80149624_Hit hit;
        if (!o->fn_8014A8A4(&seg, &hit) || 1.0f < hit.unk18) {
            continue;
        }
        Class_800683D4* t = (Class_800683D4*)o->fn_8014A2D8();
        if (!t) {
            continue;
        }
        if (t->unk88 & 0x200) {  // it bounces the player off
            Vec f = unk28->fn_8014A354().fn_8018EF1C();
            Vec v(-f.unk0 * 16.0f, -f.unk4 * 16.0f, fn_80194800_inline6(lbl_803BEB2C * 8.0f * 50.0f));
            Struct_8000E52C_Push push(t, v, 0);
            fn_8006A7FC((const int*)&push);
            return;
        }
        if (t->unk134 && !t->unk134->unk1B4) {
            float d = (float)damage;
            Vec a = c->fn_8014A2F0();
            Vec b = o->fn_8014A2F0();
            float dx = a.unk0 - b.unk0;
            float dy = a.unk4 - b.unk4;
            float l = fn_80194800_inline6(dx * dx + dy * dy);
            float f = (1.0f / lbl_803BEB30) * (lbl_803BEB30 - l);
            float amount = 0.0f;
            if (f != 0.0f) {
                amount = d / f;
            }
            int hp = t->unk22C;
            t->fn_8014A464(&Struct_80006514_Msg(unk28, hit.unk0, kb, (int)amount, lbl_803BEB90->unk50,
                                    (int)"double_jump_attack"));
            if (hp != t->unk22C) {
                fn_800AD580(hit.unk0);
                unkA0 = 1;
            }
            if (t->unk22C < 1) {
                unkA4++;
                if (t->unk134->unk1C4) {
                    unkA4 = lbl_803BEB80;
                }
            }
        }
    }
    }
}

void Class_800A5794::fn_800B8924(Struct_800A4FAC* in, int a)  // moved by the animation
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 38 of 333 instructions differ (ours has 3 fewer), starting before the call to
    // __15Struct_80099B2C.
    Vec move;
    Quat turn;
    unk28->unk138->fn_800F109C(in->unk44, &move, &turn, 0);
    move = fn_800A4E94_inline3(in->unkE0, move);
    Vec to;
    Vec below;
    if (!a) {
        Struct_80149624_Hit g;
        Struct_80099B2C m;
        fn_800AAE34(50.0f, &m, in, move, 0);
        Class_8006BB78::unk0 = m.unk64;
        Vec foot = m.unk58;
        Vec bottom = foot - Vec(0.0f, 0.0f, 0.1f);
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, foot, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
            float inv = 1.0f / in->unk44;
            bottom = foot + ((bottom - foot) * g.unk18);
            Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
            float z = Class_8006BB78::unk0.unk8;
            if (in->unkC4.unk8 < z) {
                z = in->unkC4.unk8;
            }
            Class_8006BB78::unk0.unk8 = z;
        } else {
            if (m.unk168) {
                float z = Class_8006BB78::unk0.unk8;
                if (m.unk84.unk40.unk8 < z) {
                    z = m.unk84.unk40.unk8;
                }
                Class_8006BB78::unk0.unk8 = z;
            }
        }
        to = bottom;
        below = to - Vec(0.0f, 0.0f, lbl_803BEB0C);
        in->unk40->fn_8006B21C(0.0f, to, 0, below, in->unkF0 * turn);
        if (m.unk3C) {
            fn_800BE458(in, &m);
        } else {
            fn_800B32D4(in, &g);
        }
        return;
    }
    to = unk28->fn_8014A2F0() + move;
    below = to - Vec(0.0f, 0.0f, lbl_803BEB0C);
    in->unk40->fn_8006B21C(0.0f, to, 0, below, unk28->fn_8014A354() * turn);
}

// Where a projectile starts: a point and its cell
void Class_800A5794::fn_800B8E58(Struct_800A4FAC* in)  // throws a shuriken
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 175 of 512 instructions differ
    // (ours has 2 more), starting before the call to PSMTX44Concat.
    Class_800683D4* t = lbl_803BEB9C->unk40.fn_801960B8_inline2();
    if (!lbl_803BEBA4) {
        unkE8--;
    } else {
        unkE8 = 50;
    }
    Vec dir;
    if (t) {
        int b = t->fn_800FDAD4("m_target");
        Struct_800FDADC bm;
        t->fn_800FDADC(b, &bm);
        Mat m;
        t->fn_800FDAEC(m);
        PSMTX44Concat(bm.unk0.unk0, m.unk0, m.unk0);
        dir = Vec(lbl_803BEB9C->unk88) - unk28->fn_8014A2F0();
        fn_vecops_inline2(dir, 50.0f);
        Vec at = in->unkA0;
        const Vec below = at - Vec(0.0f, 0.0f, lbl_803BEB0C);
        float h = fn_800FCC50(dir);
        in->unk40->fn_8006B21C(in->unk44, at, 0, below, fn_800FC630(h, 0.0f, 0.0f));
        unk128 = h;
    } else {
        Quat q = unk28->fn_8014A354();
        dir = fn_800A4E94_inline3(q, Vec(0.0f, 50.0f, 0.0f));
    }
    static Struct_800C2FE0 lbl_802D3820[5] = {
        {"characters/jack3/fx/fx_throwing_star", "characters/jack3/fx/fx_spark_blade",
         "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade",
         "characters/jack3/fx/fx_spark_blade", 0, (float)lbl_803BEB40, 0, 0, "star"},
        {"characters/jack3/fx/fx_throwing_star_fire", "characters/jack3/fx/fx_hit_flame",
         "characters/jack3/fx/fx_hit_flame", "characters/jack3/fx/fx_hit_flame",
         "characters/jack3/fx/fx_hit_flame", 0, (float)lbl_803BEB40, 0, 0, "flame_star"},
        {"characters/jack3/fx/fx_throwing_star_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", 0, (float)lbl_803BEB40, 0, 0, "crystal_star"},
        {"characters/jack3/fx/fx_throwing_star_ice", "characters/jack3/fx/fx_hit_ice",
         "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice",
         0, (float)lbl_803BEB40, 0, 0, "ice_star"},
        {"characters/jack3/fx/fx_throwing_star_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", 0, (float)lbl_803BEB40, 0, 0, "electric_star"},
    };
    int e = 0;
    if (lbl_803BEB90) {
        e = lbl_803BEB90->unk50;
    }
    const Struct_800C2FE0* d = &lbl_802D3820[e];
    Struct_800C1388_At at;
    at.unk0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    at.unkC = 0xFFFFFFFF;
    at.unk0 = Vec(fn_800AD160(unk1A4 ? "m_gun_L" : "m_gun").unk0);
    at.unkC = fn_8014A850(unk28).unk0;
    if (unk12C == 1) {
        at.unk0 += -in->unkE0.fn_8018EF1C() * 4.0f;
    }
    Class_800683D4* c = unk28;
    Vec off(fn_8019412C(0.0f, 2.0f), 0.0f, fn_8019412C(0.0f, 1.0f));
    Vec v = dir + off;
    Class_800C1388* p = fn_800C2FE0(d, c, &at, &v, &Vec(0.0f, 0.0f, fn_80191558_inline5()->unk18 * -100.0f), 0, 0.0f);
    if (p) {
        p->fn_800C1644(d->unk0, 1, 0);
        if (t) {
            t->fn_8014A464(&Struct_800A60B8_Cam(0x1F, 0, (int)"shuriken"));
        }
    }
}

void Class_800A5794::fn_800B9650(Struct_800A4FAC* in)  // shoots an arrow
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 129 of 492 instructions differ
    // (ours has 2 more), starting before the call to PSMTX44Concat.
    Class_800683D4* t = lbl_803BEB9C->unk40.fn_801960B8_inline2();
    if (!lbl_803BEBA8) {
        unkF0--;
    } else {
        unkF0 = 50;
    }
    Vec dir;
    if (t) {
        int b = t->fn_800FDAD4("m_target");
        Struct_800FDADC bm;
        t->fn_800FDADC(b, &bm);
        Mat m;
        t->fn_800FDAEC(m);
        PSMTX44Concat(bm.unk0.unk0, m.unk0, m.unk0);
        dir = Vec(lbl_803BEB9C->unk88) - unk28->fn_8014A2F0();
        fn_vecops_inline2(dir, 80.0f);
        Vec at = in->unkA0;
        const Vec below = at - Vec(0.0f, 0.0f, lbl_803BEB0C);
        float h = fn_800FCC50(dir);
        in->unk40->fn_8006B21C(in->unk44, at, 0, below, fn_800FC630(h, 0.0f, 0.0f));
        unk128 = h;
    } else {
        Quat q = unk28->fn_8014A354() * fn_800FC630(0.0f, in->unk84, 0.0f);
        dir = fn_800A4E94_inline3(q, Vec(0.0f, 80.0f, 0.0f));
    }
    static Struct_800C2FE0 lbl_802D38FC[5] = {
        {"characters/jack3/fx/fx_arrow", "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade",
         "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade", 0, (float)lbl_803BEB44, 0, 0,
         "arrow"},
        {"characters/jack3/fx/fx_arrow_fire", "characters/jack3/fx/fx_hit_flame", "characters/jack3/fx/fx_hit_flame",
         "characters/jack3/fx/fx_hit_flame", "characters/jack3/fx/fx_hit_flame", 0, (float)lbl_803BEB44, 0, 0,
         "flame_arrow"},
        {"characters/jack3/fx/fx_arrow_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", 0, (float)lbl_803BEB44, 0, 0, "crystal_arrow"},
        {"characters/jack3/fx/fx_arrow_ice", "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice",
         "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice", 0, (float)lbl_803BEB44, 0, 0,
         "ice_arrow"},
        {"characters/jack3/fx/fx_arrow_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", 0, (float)lbl_803BEB44, 0, 0, "electric_arrow"},
    };
    int e = 0;
    if (lbl_803BEB90) {
        e = lbl_803BEB90->unk50;
    }
    const Struct_800C2FE0* d = &lbl_802D38FC[e];
    Struct_800C1388_At at;
    at.unk0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    at.unkC = 0xFFFFFFFF;
    at.unk0 = Vec(fn_800AD160(unk1A4 ? "m_gun_L" : "m_gun").unk0);
    at.unkC = fn_8014A850(unk28).unk0;
    if (unk12C == 1) {
        at.unk0 += -in->unkE0.fn_8018EF1C() * 4.0f;
    }
    Class_800C1388* p = fn_800C2FE0(d, unk28, &at, &dir, &Vec(0.0f, 0.0f, fn_80191558_inline5()->unk18 * -50.0f), 0, 0.0f);
    if (p) {
        p->fn_800C1644(d->unk0, 1, 0);
        if (t) {
            t->fn_8014A464(&Struct_800A60B8_Cam(0x1F, 0, (int)lbl_802D38FC[0].unk24));
        }
    }
}

static inline void fn_800B9DF8_inline(Class_800A5794* self, const char* name)  // plays a sound where it is
{
    void* d = fn_8000E4A4(name, 0);
    if (d) {
        Class_801452A8* s = fn_8014458C((const Struct_801500D4_Data*)d, 0, 0);
        if (s) {
            if (s->fn_80144954() != 0) {
                s->fn_80144AD0(fn_800BE6BC_inline(self->unk28));
            }
            s->fn_80144B28();
            s->fn_80144BEC();
        }
    }
}

void Class_800A5794::fn_800B9DF8(Struct_800A4FAC* in, Struct_800A6868* n)  // starts a combat node
{
    if (!n) {
        return;
    }
    unkC4 = n;
    unkC8 = 0;
    if (unkAC.size()) {
        fn_800AF0D8(-1);
    }
    if (!unk1A4) {
        lbl_803BEB90->fn_8008B730();
        unk1A4 = 1;
    }
    Class_8006BB78::unk0 = Vec(0.0f, 0.0f, 0.0f);
    unk28->fn_8006AFF4((int)unkC4->unk60, unkC4->unk64, 4);
    unk28->unk138->unk54 = in->unk44;
    fn_8000644C(unkC4->unk40);
    if (!unkC4->unk64) {
        switch (rand() % 4) {
        case 0:
            fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing", 0);
            break;
        case 1:
            fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing1", 0);
            break;
        case 2:
            fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing2", 0);
            break;
        case 3:
            fn_800BE598(0.1f, "characters/jack3/sounds/sword_swing3", 0);
            break;
        }
    }
    unk28->unk138->unk54 = in->unk44 * 0.1f;
    unkC4->unk5C = lbl_803C020C->scheduler->unk0;
    unk12C = 7;
    unkD4.clear();
    if (unkC4->unk54) {
        unkA4 = lbl_803BEB80;
    }
    unkD0 = 1;
    switch (unkCC) {
    case 0:
        if (unkC4->unk30.size()) {
            fn_800B9DF8_inline(this, unkC4->unk30.c_str());
        } else {
            fn_800BCE84();
        }
        lbl_803BEB90->unk54 = g_pMissionTracker->unk8C;
        break;
    case 2:
        if (unkC4->unk30.size()) {
            fn_800B9DF8_inline(this, unkC4->unk30.c_str());
        } else {
            fn_800BCFA4();
        }
        lbl_803BEB90->unk54 = g_pMissionTracker->unk8C + 4;
        break;
    }
}

int lbl_803BEC48 = 0;  // the arrows' element

int Class_800A5794::fn_800BA1D4(Struct_800A4FAC* in)  // the bow
{
    unsigned int anim = unk28->unk18C;
    if (in->unk80_13 || in->unk80_14) {
        if ((in->unk130 || lbl_803BEC48 != lbl_803BEB90->unk50) && (lbl_803BEBA8 || unkF0)) {
            lbl_803BEB94->fn_8008A6F0();
            lbl_803BEB94->fn_8008A10C(lbl_803BEB90->unk50);
            lbl_803BEC48 = lbl_803BEB90->unk50;
        }
        if (unk130 != 18 || in->unk80_23) {
            Class_80199134* pad = fn_801967A8(lbl_803BFF44);
            fn_800A9DB8_inline(pad, 0);
            if (lbl_803BEBA8 || unkF0) {
                lbl_803BEB94->fn_8008A10C(lbl_803BEB90->unk50);
            }
            if (!unk1A0) {
                if (unk1A4) {
                    lbl_803BEB90->fn_8008B764();
                    unk1A4 = 0;
                }
                fn_80006428(0xC1, 5);
                unk1A0 = 1;
                lbl_803BEBC8 = 1;
                ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800A60B8_Cam(0x1A, 0, 4));
            } else if (anim == 0xC0) {
                fn_80006428(0xC2, 5);
            }
            unk12C = 18;
            lbl_803BEB94->fn_80089FFC();
            return 1;
        }
        bool fire = false;
        // The original tests 0xC4 (shot) where the drawing state 0xC0 belongs, so its last branch
        // never runs.
        if (anim == 0xC4) {  // drawing
            if (in->unk80_24 && 0.8f < unk28->unk138->fn_800F4FBC()) {
                fn_80006428(0xC2, 4);
            }
        } else if (anim == 0xC1) {
        } else if (anim == 0xC2) {  // drawn
            if (fn_800063C4()) {
                if (!in->unk80_28) {
                    fire = true;
                } else {
                    fn_80006428(0xC3, 2);
                }
            }
        } else if (anim == 0xC3) {
            if (!in->unk80_24) {
                fire = true;
            }
        } else if (anim == 0xC4) {  // shot
            if (fn_800063C4() && !in->unk80_24) {
                fn_80006428(0xC0, 2);
            }
        }
        if (fire) {
            fn_80006428(0xC4, 5);
            if (lbl_803BEBA8 || unkF0) {
                fn_800B9650(in);
                if (!unkF0) {
                    lbl_803BEB94->fn_8008A6F0();
                }
            }
        }
    }
    return 0;
}

void Class_800A5794::fn_800BA4CC(Struct_800A4FAC* in, int a)  // stands, turned by the animation
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 122 of 267 instructions differ (ours has 2 fewer),
    // starting before the call to __15Struct_80099B2C.
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, Vec(0.0f, 0.0f, 0.0f), 0);
    Vec foot = m.unk58;
    Struct_80149624_Hit g;
    Class_8006BB78::unk0 = m.unk64;
    Vec bottom = foot - Vec(0.0f, 0.0f, 0.1f);
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, foot, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->unk44;
        bottom = foot + ((bottom - foot) * g.unk18);
        Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
        float z = Class_8006BB78::unk0.unk8;
        if (in->unkC4.unk8 < z) {
            z = in->unkC4.unk8;
        }
        Class_8006BB78::unk0.unk8 = z;
    } else {
        if (m.unk168) {
            float z = Class_8006BB78::unk0.unk8;
            if (m.unk84.unk40.unk8 < z) {
                z = m.unk84.unk40.unk8;
            }
            Class_8006BB78::unk0.unk8 = z;
        }
    }
    if (fn_8009AA2C(&g.unk20)) {  // lethal
        if (unk28->fn_8006B860()) {
            fn_8006A7FC((const int*)&Struct_800A60B8_Cam(0x2A, (int)g.unk3C, 0));
        }
        in->unk40->fn_8006B464(0);
        in->unk40->fn_8006AEFC(99, 4);
        unk12C = 13;
        return;
    }
    Vec below = bottom - Vec(0.0f, 0.0f, lbl_803BEB0C);
    Quat q = in->unkE0;
    if (a) {
        q = in->unkF0;
    }
    in->unk40->fn_8006B21C(0.0f, bottom, 0, below, q);
    if (m.unk3C) {
        fn_800BE458(in, &m);
    } else {
        fn_800B32D4(in, &g);
    }
}

void Class_800A5794::fn_800BA8F8(Struct_800A4FAC* in)  // pushed back
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 95 of 181 instructions differ (ours has 17 fewer), starting before the call to
    // __15Struct_80099B2C.
    Class_800683D4* c = unk28;
    if (c->unk18C == 0xDB) {
        Class_8006BB78::unk0 = Class_8006BB78::unk0;
        Struct_80099B2C m;
        fn_800AAE34(100.0f, &m, in, Class_8006BB78::unk0, 1);
        Vec below = m.unk58 - Vec(0.0f, 0.0f, lbl_803BEB0C);
        Class_8006BB78::unk0 = m.unk64;
        Vec back(-Class_8006BB78::unk0.unk0, -Class_8006BB78::unk0.unk4, 0.0f);
        unk28->fn_8006B21C(0.0f, Vec(m.unk58), 0, below, fn_800FC630(fn_800FCC24(back), 0.0f, 0.0f));
        if (m.unkD0.unk3C && m.unkD0.unk3C != m.unk84.unk3C) {
            fn_80006350(m.unkD0.unk3C, m.unkD0.unk0, (int)&m.unkD0.unk20);
        }
        fn_800B32D4(in, &m.unk84);
        bool wall = false;
        if (m.unk168 && 0.7071f < m.unk84.unkC.unk8) {
            wall = true;
        }
        if ((wall || m.unk3C) && 0.6f < m.unk84.unkC.unk8) {
            Class_8006BB78::unk0 = m.unk84.unk40;
            in->unk40->fn_8006B21C(0.0f, m.unk58, 0, below, in->unkF0);
            fn_80006428(0xDC, 4);
        }
    } else if (c->unk18C == 0xDC) {
        if (!fn_800063C4()) {
            fn_800B8924(in, 0);
            return;
        }
        int s;
        if (unk28->unk22C < 1) {
            fn_80006428(99, 4);
            s = 4;
        } else {
            s = in->unk80_22;
            if (s) {
                s = 12;
            }
        }
        unk12C = s;
    }
}


int lbl_803BEC4C = 0;  // it was in water last frame
int lbl_803BEC50 = 0;  // frames since the last ripple

static inline Mat fn_800BABCC_inline(const Mat& a, const Mat& b)  // a product
{
    Mat r;
    PSMTX44Concat(a.unk0, b.unk0, r.unk0);
    return r;
}

void Class_800A5794::fn_800BABCC(Struct_800A4FAC* in)  // ripples and splashes in water
{
    // NON-MATCHING: 135 of 597 instructions differ (ours has 1 more), starting before the call to
    // Class_800A5794::fn_800AD160.
    Class_800683D4* c = unk28;
    int wet = 0;
    Vec at;
    Vec feet = Vec(c->unk7C) - Vec(0.0f, 0.0f, lbl_803BEB0C);
    Vec knee = feet;
    knee.unk8 += 0.5f;
    Vec head = feet;
    head.unk8 += lbl_803BEB0C * 2.5f;
    Vec root = fn_800AD160("root").unk0;
    Struct_80149624_Hit h;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, root + Vec(0.0f, 0.0f, lbl_803BEB0C + 1.0f), root - Vec(0.0f, 0.0f, lbl_803BEB0C), 0.0f, 0.0f, 0.0f, 0x100, &h)) {
        at = h.unk0;
        float speed = fn_80194800_inline6(Class_8006BB78::unk0.unk0 * Class_8006BB78::unk0.unk0 +
                                          Class_8006BB78::unk0.unk4 * Class_8006BB78::unk0.unk4);
        lbl_803BEC50++;
        float max = unk28->unk134->unk118;
        float s = fn_800A4E94_inline2(speed, 0.0f, max) / max;
        if ((float)lbl_803BEC50 > (s * 5.0f) + ((1.0f - s) * 30.0f)) {
            lbl_803BEC50 = 0;
            Mat m;
            fn_801952B0(m, at);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), (float)rand());
            m = fn_800BABCC_inline(r, m);
            Class_800FE1A0 fx;
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(unk28));
                fx.fn_800FE2E8("fx/fx_ripple", &cells, 1, 0, &m, -1);
            }
            fx.fn_800FE3B8(0);
            Class_80107BB0_Vec4 cells(fn_8014A850(unk28));
            fx.fn_800FE4A0(cells);
        }
        wet = 1;
        if (!lbl_803BEC4C && 4.0f < Class_8006BB78::unk0.fn_80194800_inline2()) {  // it just went in
            Vec step = Vec(Class_8006BB78::unk0.unk0, Class_8006BB78::unk0.unk4, 0.0f) * in->unk44 * 10.0f;
            Mat m;
            fn_801952B0(m, at + step);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), (float)rand());
            m = fn_800BABCC_inline(r, m);
            Class_800FE1A0 fx;
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(unk28));
                fx.fn_800FE2E8("fx/fx_splash", &cells, 1, 0, &m, -1);
            }
            fx.fn_800FE3B8(0);
            Class_80107BB0_Vec4 cells(fn_8014A850(unk28));
            fx.fn_800FE4A0(cells);
        }
    }
    lbl_803BEC4C = wet;
}

void Class_800A5794::fn_800BE598(float k, const char* sound, int a)  // plays a sound at a random pitch
{
    void* d = fn_8000E4A4(sound, 0);
    if (d) {
        unsigned long f = 0;
        if (a) {
            f = 0x20;
        }
        Class_801452A8* s = fn_8014458C((const Struct_801500D4_Data*)d, f, 0);
        if (s) {
            if (s->fn_80144954()) {
                s->fn_80144AD0(fn_800BE6BC_inline(unk28));
            }
            s->fn_80144A18(fn_8019412C(-k, k));
            s->fn_80144B28();
            s->fn_80144BEC();
        }
    }
}

void Class_800A5794::fn_800BE6BC(const char* sound, int a)  // plays a sound
{
    void* d = fn_8000E4A4(sound, 0);
    if (d) {
        unsigned long f = 0;
        if (a) {
            f = 0x20;
        }
        Class_801452A8* s = fn_8014458C((const Struct_801500D4_Data*)d, f, 0);
        if (s) {
            if (s->fn_80144954()) {
                s->fn_80144AD0(fn_800BE6BC_inline(unk28));
            }
            s->fn_80144B28();
            s->fn_80144BEC();
        }
    }
}

void Class_800A5794::fn_800BE7A8(const char* sound)  // the looped sound
{
    if (unk1DC) {
        unk1DC->fn_80144B5C();
        unk1DC->fn_80144BEC();
        unk1DC = 0;
    }
    if (sound) {
        void* d = fn_8000E4A4(sound, 0);
        if (d) {
            unk1DC = fn_8014458C((const Struct_801500D4_Data*)d, 0x10, 0);
            unk1DC->fn_80144B28();
        }
    }
}

void Class_800A5794::fn_800BE860(float a)  // a hit reaction, by where the hit came from
{
    // NON-MATCHING: 19 of 52 instructions differ (ours has 4 fewer), starting before the call to
    // Class_80004D5C::fn_80006428.
    int n;
    if (fabsf(a) < 0.7853982f) {
        n = !(fn_801941C0(100) < 50) ? 0xD4 : 0xD5;
    } else if (fabsf(a) < 2.3561945f) {
        n = a <= 0.0f ? 0xD7 : 0xD6;
    } else {
        if (a <= 0.0f) {
            fn_80006428(0xD9, 5);
            return;
        }
        n = 0xD8;
    }
    fn_80006428(n, 5);
}

void Class_800A5794::fn_800BE930()  // shirtless when it is hurt
{
    if (lbl_803BEB98->unk4 != -1) {
        return;
    }
    if (unk28->unk22C < 50) {
        if (unk198 || !unk1FC) {
            return;
        }
        unk28->fn_8006AC28(unk1FC);
        unk198 = 1;
    } else {
        if (!unk198) {
            return;
        }
        fn_800BEC14();
        unk198 = 0;
    }
}

void Class_800A5794::fn_8006A804(Struct_8014A904* s)  // whether it can be paused
{
    int v = 0;
    if (!(unk12C & 0x100)) {
        Struct_801431E0* d = lbl_803C020C->unkDC;
        if ((!d->unk14 || ((const int*)d->unk14)[3]) && !lbl_803C020C->unkDC->unk0 && !unk1D8) {
            v = 1;
        }
    }
    ((int*)s)[7] = v;
}

Class_8006BB78* fn_800BEA0C()  // the player's controller
{
    return new Class_800A5794;
}

int Class_800A5794::fn_800BEA34(Struct_800A4FAC* in)  // throws a shuriken
{
    if (!((!lbl_803BEBA4 && !unkE8) || !in->unk80_15)) {
        if (unk12C != 1) {
            if (unk1A4) {
                fn_80006428(0xBC, 4);
            } else {
                fn_80006428(0xBB, 4);
            }
            unk28->unk138->unk54 = in->unk44 * 0.1f;
        }
        unk12C = 17;
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        fn_800A9DB8_inline(pad, 3);
        return 1;
    }
    return 0;
}

int Class_800A5794::fn_800BEB30()  // the animation has passed the sword switch
{
    Class_800F0F28* a = unk28->unk138;
    if (!a || !unkC4) {
        return 1;
    }
    void* anim = unkC4->unk60;
    float v[4];
    float* p = v;
    a->fn_800F4CA0(a->fn_800F4F54(), "m_sword_switch", (int)anim, p, 8, 11);
    return p[2] != 0.0f;
}

void Class_800A5794::fn_800BEBC4(float r, Vec p, const void* msg, int a)  // tells everything around
{
    Vec q = p;
    unk28->fn_80068834(r, q, msg, a);
}

int fn_800BEC0C()
{
    return 0;
}

void Class_800A5794::fn_800BEC14()  // puts its shirt back on
{
    void* m;
    if (lbl_803BEBC4) {
        m = fn_800BF22C("characters/madjack", 0);
    } else {
        m = fn_800BF22C("characters/jack3", 0);
    }
    if (m) {
        unk28->fn_8006AC28(m);
    }
}

int Class_800A5794::fn_800BEC7C(Struct_800A4FAC* in)  // vengeance can start
{
    if (unk1BC || in->unk94) {
        return 0;
    }
    if (in->unk80_18 && unk28->unk230 != 0.0f) {
        return 1;
    }
    return 0;
}

int Class_800A5794::fn_800BECCC(Struct_800A4FAC* in)  // vengeance goes on
{
    if (lbl_803BFE98.fn_80105530() == 0.0f && !unk1D8) {
        if (unkA4 >= lbl_803BEB80) {
            unkA4 = 0;
            return 1;
        }
        if (unk1BC && unk12C != 19 && unk12C != 13 && unk12C != 15) {
            if (unk124 <= 0.0f) {
                unk124 = 0.0f;
            } else {
                unk124 -= 0.016666668f;
                return 1;
            }
        }
    }
    return 0;
}

void Class_800A5794::fn_800BED8C()  // vengeance starts
{
    // NON-MATCHING: the original has an extra `lis r9, lbl_80232898@ha`; ours has an extra `lis r9,
    // [.rodata]+0x1818@ha` near the call to Class_800F67EC::fn_800F681C.
    if (unk1BC) {
        return;
    }
    Class_800F0F28* a = unk28->unk138;
    float sp = a->fn_800F4FF4();
    float t = sp - sp * a->fn_800F4FBC();
    t = t + t;
    if (3.0f > t) {
        unk124 = 3.0f;
    } else {
        unk124 = t;
    }
    ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800A60B8_Cam(0x1A, 0, 3));
    fn_800BEF6C(0.5f, 0.5f);
    unk1BC = 1;
}

void Class_800A5794::fn_800BEE6C()  // vengeance ends
{
    if (!unk1BC) {
        return;
    }
    fn_800BF00C();
    unk1BC = 0;
    if (!unk1A0) {
        ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_800A60B8_Cam(0x1A, 0, 0));
    }
}

int Class_800A5794::fn_800BEEF4(Struct_800A4FAC* in)
{
    return 0;
}

int Class_800A5794::fn_800BEEFC()  // it is down to a quarter of its health
{
    return unk28->unk22C < (int)((float)unk28->unk134->unk198 * 0.25f);
}

void Class_800A5794::fn_800BEF68()
{
}

void Class_800A5794::fn_800BB51C()  // the Sakai starts
{
    if (lbl_803BFE98.fn_80105530() == 1.0f) {
        return;
    }
    fn_800BE6BC("characters/jack3/sounds/sakai_start", 0);
    fn_800BE7A8("characters/jack3/sounds/sakai_loop1");
    lbl_803BFE98.fn_80105550(1.0f);
    fn_800BEF6C(0.5f, 0.0625f);
}

void Class_800A5794::fn_800BB6D0()  // the Sakai ends
{
    if (lbl_803BFE98.fn_80105530() == 0.0f) {
        return;
    }
    lbl_803BFE98.fn_80105550(0.0f);
    fn_800BE6BC("characters/jack3/sounds/sakai_end", 0);
    fn_800BE7A8(0);
    fn_800BF00C();
}

int Class_800A5794::fn_800BB824(Struct_800A4FAC* in)  // a sidestep
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 85 of 179 instructions differ
    // (ours has 16 fewer), starting before the call to fn_801967A8.
    if (!in->unk80_22) {
        return 0;
    }
    if (!in->unk80_30) {
        return 0;
    }
    int anim = -1;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    fn_800A9DB8_inline(pad, 1);
    Vec s(in->unk48[0].unk0.unk0, in->unk48[0].unk0.unk4, 0.0f);
    Vec w;
    ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A354().fn_8018E92C(s, w);
    s.unk0 = w.unk0;
    s.unk4 = w.unk4;
    s.unk8 = w.unk8;
    in->unkE0.fn_8018D71C_inline2().fn_8018E92C(s, w);
    s = w;
    if (fabsf(s.unk4) < fabsf(s.unk0)) {
        if (s.unk0 < -0.5f) {
            anim = 200;
        } else if (0.5f < s.unk0) {
            anim = 199;
        }
    } else if (fabsf(s.unk0) < fabsf(s.unk4)) {
        if (s.unk4 < -0.5f) {
            anim = 0xC6;
        } else if (0.5f < s.unk4) {
            anim = 0xC9;
        }
    }
    if (anim != -1) {
        fn_80006428(anim, 4);
        unk12C = 22;
        Vec p = in->unk40->fn_8014A2F0();
        int msg[2] = {0x2E, 0};
        unk28->fn_80068834(10.0f, p, msg, 1);
        unkD4.clear();
        return 1;
    }
    return 0;
}

void Class_800A5794::fn_800BBAF0(Struct_800A4FAC* in)  // sidestepping
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; the original copies a struct
    // field by field where ours copies words; 239 of 401 instructions differ (ours has 6 fewer),
    // starting before the call to fn_800063C4.
    if (fn_800063C4()) {
        int s = in->unk80_22;
        if (s) {
            lbl_803BEBCC = 1;
            unk12C = 12;
            unk9C = 0;
            return;
        }
        unk12C = s;
        return;
    }
    Quat face = in->unkF0;
    Class_800683D4* t = lbl_803BEB9C->unk40.fn_801960B8_inline2();
    if (t) {
        Vec d = t->fn_8014A2F0() - unk28->fn_8014A2F0();
        unk128 = fn_800FCC50(d);
        face = fn_800FC630(fn_800FCC50(d), 0.0f, 0.0f);
    }
    Vec move;
    Quat turn;
    unk28->unk138->fn_800F109C(in->unk44, &move, &turn, 0);
    move *= 0.016666668f / in->unk44 * 60.0f;
    move = fn_800A4E94_inline3(face, move);
    Vec d = move.fn_80194800_inline3();
    // No moving off a ledge
    Struct_80149624_Hit h;
    Vec from = d + in->unkAC;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, from, to, 0.0f, 0.0f, 0.0f, 0x10, &h) != 1) {
        move *= 0.0f;
    }
    Struct_80099B2C m;
    fn_800AAE34(50.0f, &m, in, move, 0);
    Vec up(0.0f, 0.0f, 0.1f);
    Struct_80149624_Hit g;
    Vec foot = m.unk58;
    Class_8006BB78::unk0 = m.unk64;
    Vec bottom = m.unk58 - up;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk28, foot, bottom, 0.0f, lbl_803BEB08, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->unk44;
        bottom = ((bottom - foot) * g.unk18) + foot;
        Class_8006BB78::unk0 = (bottom - in->unkA0) * inv;
    }
    if (fn_8009AA2C(&g.unk20)) {
        in->unk40->fn_8006B464(0);
        in->unk40->fn_8006AEFC(99, 4);
        unk12C = 13;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, lbl_803BEB0C);
        in->unk40->fn_8006B21C(0.0f, foot, 0, below, face);
    }
}

void Class_800A5794::fn_800BC134()  // turns the neck towards the target
{
    // NON-MATCHING: 76 of 349 instructions differ (ours has 1 more), starting before the call to
    // fn_800FC738.
    Class_800F0F28* a = 0;
    if (unk28) {
        a = unk28->unk138;
    }
    if (!a || !lbl_803BEB9C) {
        return;
    }
    Class_800683D4* t = lbl_803BEB9C->unk40.fn_801960B8_inline2();
    Struct_800F5360* b = a->fn_800F4AFC("neck1");
    if (!b) {
        return;
    }
    if (unk12C) {
        b->unkBC = 0;
        return;
    }
    Quat inv = unk28->fn_8014A354().fn_8018D71C_inline2();
    Vec cur(b->unk0.fn_80194CF0_inline2(1).unk0, b->unk0.fn_80194CF0_inline2(1).unk4,
            b->unk0.fn_80194CF0_inline2(1).unk8);
    Quat q;
    Vec look;
    if (t) {
        look = fn_800A4E94_inline3(inv, t->fn_8014A2F0() - unk28->fn_8014A2F0());
    } else {
        look = fn_800A4E94_inline6();
    }
    q = fn_800FC738(cur + (look - cur) * 0.016666668f * 4.0f, fn_800A4E94_inline5());
    if (0.19634955f < fabsf((float)(fn_800A4E94_inline(fn_800FCC50(look) - fn_800FCC50(fn_800A4E94_inline6()), -3.1415927f,
                                 3.1415927f)))) {
        b->unkBC = 1;
    } else if ((look - cur).fn_80194800_inline2() < 0.1f) {
        b->unkBC = 0;
    }
    if (fabsf(fn_800FCC50(look - Vec(0.0f, 1.0f, 0.0f))) < 1.4137167f) {
        float l = q.fn_8018D71C_inline();
        float k = fn_80194800_inline(l);
        if (q.unkC < 0.0f) {
            k = -k;
        }
        q.unkC *= k;
        q.unk0 *= k;
        q.unk8 *= k;
        q.unk4 *= k;
        Mat m;
        q.fn_8018DC18(m);
        *(Vec4*)b->unk0.unk0[0] = *(const Vec4*)m.unk0[0];
        *(Vec4*)b->unk0.unk0[1] = *(const Vec4*)m.unk0[1];
        *(Vec4*)b->unk0.unk0[2] = *(const Vec4*)m.unk0[2];
    }
}

void Class_800A5794::fn_800BC6A4()  // turns the head towards the target
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes smaller; the original copies a struct
    // field by field where ours copies words; 164 of 231 instructions differ (ours has 9 fewer),
    // starting before the call to Class_800F0F28::fn_800F4AFC.
    Class_800F0F28* a = 0;
    if (unk28) {
        a = unk28->unk138;
    }
    if (!a || !lbl_803BEB9C) {
        return;
    }
    Class_800683D4* t = lbl_803BEB9C->unk40.fn_801960B8_inline2();
    Struct_800F5360* b = a->fn_800F4AFC("head");
    if (!b) {
        return;
    }
    Quat inv = unk28->fn_8014A354().fn_8018D71C_inline2();
    Vec4 r1 = *(const Vec4*)b->unk0.unk0[1];
    Vec4 r2 = r1;
    Vec4 r3 = r1;
    Vec cur(r1.unk0, r1.unk4, r1.unk8);
    b->unkBC = 1;
    Vec look;
    if (!(!t || 1.5707964f <= fabsf(fn_800FCC7C(*(const Quat*)&r1)))) {
        Vec d = t->fn_8014A2F0() - unk28->fn_8014A2F0();
        inv.fn_8018E92C(d, look);
    } else {
        inv.fn_8018E92C(Vec(0.0f, 1.0f, 0.0f), look);
    }
    // The original turns towards the bone's own direction here; the target's is dropped
    Vec v = cur + (Vec(r2.unk0, r2.unk4, r2.unk8) - cur) * 0.016666668f;
    *(Vec*)&r3 = look;
    Quat q = fn_800FC738(v, Vec(0.0f, 0.0f, 1.0f));
    Mat m;
    q.fn_8018DC18(m);
    *(Vec4*)b->unk0.unk0[0] = *(const Vec4*)m.unk0[0];
    *(Vec4*)b->unk0.unk0[1] = *(const Vec4*)m.unk0[1];
    *(Vec4*)b->unk0.unk0[2] = *(const Vec4*)m.unk0[2];
}

int Class_800A5794::fn_800BCA40()  // in water
{
    Class_800683D4* c = unk28;
    int wet = 0;
    // The same points as the ripples' (unused here)
    Vec feet = Vec(c->unk7C) - Vec(0.0f, 0.0f, lbl_803BEB0C);
    Vec knee = feet;
    knee.unk8 += 0.5f;
    Vec head = feet;
    head.unk8 += lbl_803BEB0C * 2.5f;
    Vec root = c->unk7C;
    Struct_80149624_Hit h;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, root + Vec(0.0f, 0.0f, lbl_803BEB0C + 1.0f), root - Vec(0.0f, 0.0f, lbl_803BEB0C), 0.0f, 0.0f, 0.0f, 0x100, &h)) {
        wet = 1;
    }
    return wet;
}

void Class_800A5794::fn_800BCC10(float pitch)  // bends the spine to aim the bow
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 31 of 102 instructions differ
    // (ours has 1 more), starting before the call to Class_800F0F28::fn_800F4AFC.
    Class_800F0F28* a = 0;
    if (unk28) {
        a = unk28->unk138;
    }
    if (!a) {
        return;
    }
    Struct_800F5360* b = a->fn_800F4AFC("spine1");
    if (unk1A0) {
        static Mat lbl_802D39D8 = b->unk0;
        b->unkBC = 1;
        Mat m;
        fn_800FC630(0.0f, 0.0f, pitch).fn_8018DC18(m);
        b->unk0 = m;
    } else {
        b->unkBC = 0;
    }
}

Vec Class_800A5794::fn_800BCDA4()  // which way the spine faces, aiming the bow
{
    Class_800F0F28* a;
    if (!unk1A0 || !(a = unk28 ? unk28->unk138 : 0)) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    Struct_800F5360* b = a->fn_800F4AFC("spine1");
    Quat q = *(const Quat*)b->unk0.unk0[1];
    Vec d = -q.fn_8018EF6C();
    return d;
}

const char* lbl_803BEC54[] = {"characters/jack3/sounds/jack_attack02"};
const char* lbl_803BEC58[] = {"characters/jack3/sounds/jack_attack01", "characters/jack3/sounds/jack_attack10"};

void Class_800A5794::fn_800BCE84()  // a shout
{
    fn_800BE598(0.1f, lbl_803BEC54[fn_801941C0(1) % 1], 0);
}

void Class_800A5794::fn_800BCFA4()  // another shout
{
    fn_800BE598(0.1f, lbl_803BEC58[fn_801941C0(2) % 2], 0);
}

void Class_800A5794::fn_800BEF6C(float a, float b)  // slow motion
{
    if (unk88) {
        return;
    }
    fn_80084FCC(a);
    fn_80084FDC(b);
    if (unk84) {
        delete unk84;
        unk84 = 0;
    }
    unk84 = new Class_800F05D8(fn_800F03EC(0));
    unk84->fn_800F0730(-0.8f);
    unk88 = 1;
}

void Class_800A5794::fn_800BF00C()  // back to normal speed
{
    if (!unk88) {
        return;
    }
    fn_80084FCC(1.0f);
    fn_80084FDC(1.0f);
    if (unk84) {
        delete unk84;
        unk84 = 0;
    }
    unk88 = 0;
}

void fn_800BF078(Class_800683D4* player)  // the level ends: no more special modes
{
    // NON-MATCHING: too big to be deferred here; the original's is.
    Class_800A5794* c = (Class_800A5794*)player->unk13C;
    c->fn_800BB6D0();
    c->fn_800BEE6C();
    c->fn_800BF00C();
}

inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

inline void* fn_800BF22C(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'body', a);
}

inline Class_800BF2B8::~Class_800BF2B8()
{
    if (fn_80191558_inline()) {
        if (fn_80191558_inline()) {  // the original tests it twice
            fn_801913F8();
        }
    }
}

inline void Class_800BF2B8::fn_801916B8()  // counts down, then puts the speeds back
{
    if (--unk24 >= 1) {
        fn_80191558_inline7(this);
    } else {
        fn_80084FCC(unk1C);
        fn_80084FDC(unk20);
        unk18 = 0;
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
