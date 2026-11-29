#ifndef ELEM_MUD_GAMESHADER_H
#define ELEM_MUD_GAMESHADER_H
#pragma interface
// The game's materials (elem/mud/gameshader.cpp): a material description (a type and up to four
// texture layers) turned into a TEV setup, and the shadows drawn on what uses it. The small
// members are ordinary functions defined first in gameshader.cpp (other files call them, and
// gameshader.cpp's large functions inline them). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/unk_801641F0.h"
#include "elem/unk_80183234.h"
#include "elem/mud/unk_8013864C.h"

extern "C" void PSMTX44Identity(float m[4][4]);
void fn_801952B0(Mat& m, const Vec& t);         // translation (elem/bent/unk_80194800.cpp)
void fn_801952E8(Mat& m, const Vec& axis, float angle);  // rotation
void fn_80195368(Mat& m, const Vec& s);         // scale
int fn_80196058(const Mat& a, const Mat& b);    // equal

// What a material draws: a display list of a mesh (elem/rancid/gamecube/rancid.cpp)
struct Struct_80166508 {
    char unk0[0xC];
    int unkC;   // 1: ...
    char unk10[0x8];
    void* unk18;
};

void fn_80166508(const Struct_80166508* m);  // draws it
void fn_8016A9DC(void* p, int a);
void* fn_801696B4();          // the screen texture
void* fn_801696C4();          // the screen texture, for distortion
float* fn_801692BC();         // the screen size
class Class_8013EA5C;
void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture by name (jackmain/cardmenu.cpp)
void* fn_8013C9B0(void* m, unsigned long type, const char* name);  // a resource (Renderer.h)

// A texture layer of a material
// A pair of texture coordinates
struct Struct_801049C8_UV {
    Struct_801049C8_UV(float u, float v) : unk0(u), unk4(v) {}
    Struct_801049C8_UV(const Struct_801049C8_UV& o) : unk0(o.unk0), unk4(o.unk4) {}
    bool operator!=(const Struct_801049C8_UV& o) const { return unk0 != o.unk0 || unk4 != o.unk4; }

    float unk0;
    float unk4;
};

struct Struct_801049C8_Layer {
    int unk0;    // 0: unk4 is the offset of the texture (from unk4, 1 for none), else of its name
    int unk4;
    float unk8;  // speed of unkC, or 0
    float unkC;
    int unk10;
    unsigned long unk14;  // flags: 0x20000000 translucent
    float unk18;  // scale
    float unk1C;  // rotation, in degrees
    float unk20;  // offset
    float unk24;
    Struct_801049C8_UV unk28;  // scrolling speed
    int unk30;
    int unk34;    // 2: unk38 is the texture matrix
    float unk38[4][4];
};

// A material description
struct Struct_801049C8_Def {
    int fn_801049C8_inline() const;  // flag 0x10

    int unk0;     // it moves (it needs its texture matrices every frame)
    int unk4;     // type
    Vec unk8;     // colors
    Vec unk14;
    Vec unk20;
    Vec unk2C;
    int unk38;
    unsigned long unk3C;  // flags
    float unk40;  // alpha
    int unk44;
    float unk48;
    int unk4C;    // when it is opaque: 0 unless translucent, 1 always, else never
    int unk50;    // blend mode (500: by the alpha)
    int unk54;    // number of layers
    Struct_801049C8_Layer unk58[4];
};

// An entry of the shadow lists: a mesh a shadow falls on
struct Struct_80104F50 {
    Struct_80104F50* unk0;  // the next one
    Struct_80166508* unk4;
};

extern float lbl_803BEFB0;  // time
extern float lbl_803BEFB4;  // the last frame's length
extern int lbl_803BEFB8;    // drawing the fallback pass
extern int lbl_803BEFC4;    // free entries
extern Class_80139D7C* lbl_803BEFC8;  // the shadows drawn this frame
extern Struct_80104F50 lbl_803B4DD0[0x800];
extern Class_80183234 lbl_803C006C;  // render/shadows/render shadows
extern Class_80183234 lbl_803C0070;  // render/shadows/force fallback mode

class Class_801049C8 {
public:
    static void fn_801049AC(float dt);
    static float fn_801049C0();
    Class_801049C8();
    void fn_80104A64(float a);
    void fn_80104A80(float a);
    // Whether it is translucent, given its first n layers
    void fn_80104A9C(int n);
    int fn_80104B60();
    // The TEV blend mode for a description's
    int fn_80104B68(int mode);
    void fn_80104BBC(int stage, int layer);
    void fn_80104BEC(int stage);
    void fn_80104C1C();
    void fn_80104C20();  // type 16
    Vec4 fn_80104CF8(const Vec& c);  // sets the first color, returns the old one
    Vec4 fn_80104DB0(const Vec& c);  // the third
    Vec4 fn_80104E68(const Vec& c);  // the second
    int fn_80104F20();  // whether it is translucent
    static void fn_80104F50(Class_80139D7C* s, Struct_80166508* m);  // queues a shadow on m
    void fn_80104FA4();
    void fn_80104FA8(Struct_80166508* m);  // queues the shadows that need a pass of their own
    void fn_80105074();
    bool fn_80105080(const Struct_801049C8_Def* d);
    void fn_801050BC();
    static void* fn_8010517C(void* m, const char* name);

    void fn_80100558();  // sets the colors
    void fn_80100640(int stage, const Struct_801049C8_Layer* l);  // sets up a stage for a layer
    void fn_80100964();  // types 10, 11
    void fn_80100C30();  // 18
    void fn_80100DDC();  // 12
    void fn_80100F44();  // 21, 22
    void fn_80101124(int a);  // 0, 1, 4
    void fn_801013BC();  // 6
    void fn_80101684();  // 8
    void fn_80101914();  // 20
    void fn_80101B40();  // 14
    void fn_80101D94();  // 15
    void fn_80102070();  // 19
    void fn_801024E4();  // 23, 25
    void fn_801027CC();  // 17
    void fn_80102C7C();  // 3
    void fn_80102ED4();  // 24
    void fn_801030D4();  // 13
    void fn_80103334();  // 9
    void fn_80103608(const Vec4& c);  // a plain color
    void fn_80103724();  // sets it up, if it isn't
    static void fn_80103A90();  // starts a frame
    static void fn_80103B38();  // draws the shadows
    void fn_80103CE0(Struct_80166508* m, int a);
    void fn_80103ECC(Struct_80166508* m, int a);  // draws m
    void fn_8010406C(Struct_80166508* m, int a);  // draws m again
    void fn_801041B8(Struct_801049C8_Def* d, Class_80133938* r);  // sets its description
    void fn_8010432C();  // adds the shadows' stages

    Mat unk0[4];  // texture matrices
    Struct_801049C8_Def* unk100;
    float unk104;  // alpha
    float unk108;
    int unk10C;    // set up
    int unk110;
    int unk114;
    Class_80107BB0_Vec<Class_80139D7C*, 10> unk118;  // the shadows on it
    int unk144;
    unsigned long unk148;  // the shadows that need a pass of their own
    int unk14C;  // its texture stages
    int unk150;  // its operations
    int unk154;
    Class_801641F0 unk158;
    int unk458;  // translucent
    int unk45C;
    int unk460;
    Vec unk464;
};

#endif
