#ifndef ELEM_MUD_GAMESHADER_H
#define ELEM_MUD_GAMESHADER_H
#pragma interface
// The game's materials (elem/mud/gameshader.cpp): a material description (a type and up to four
// texture layers) turned into a TEV setup, and the shadows drawn on what uses it. gameshader.cpp
// implements this header, so it emits all the inline functions. All names are placeholders (see
// CLAUDE.md).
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

void fn_80166508(Struct_80166508* m);  // draws it
void fn_8016A9DC(void* p, int a);
void* fn_801696B4();          // the screen texture
void* fn_801696C4();          // the screen texture, for distortion
float* fn_801692BC();         // the screen size
class Class_8013EA5C;
void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture by name (jackmain/cardmenu.cpp)
void* fn_8013C9B0(void* m, unsigned long type, const char* name);  // a resource (Renderer.h)

// A texture layer of a material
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
    float unk28;  // scrolling speed
    float unk2C;
    int unk30;
    int unk34;    // 2: unk38 is the texture matrix
    float unk38[4][4];
};

// A material description
struct Struct_801049C8_Def {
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
    static void fn_801049AC(float dt)
    {
        lbl_803BEFB4 = dt;
        lbl_803BEFB0 += dt;
    }
    static float fn_801049C0() { return lbl_803BEFB0; }
    Class_801049C8()
    {
        // NON-MATCHING: first draft
        unk100 = 0;
        unk104 = 1.0f;
        unk464 = Vec(0.0f, 0.0f, 0.0f);
        unk10C = 0;
        unk148 = 0;
        unk108 = 1.0f;
    }
    void fn_80104A64(float a)
    {
        if (unk104 == a) {
            return;
        }
        unk104 = a;
        unk10C = 0;
    }
    void fn_80104A80(float a)
    {
        if (unk108 == a) {
            return;
        }
        unk108 = a;
        unk10C = 0;
    }
    // Whether it is translucent, given its first n layers
    void fn_80104A9C(int n)
    {
        // NON-MATCHING: first draft
        unk45C = 0;
        unk458 = 0;
        if (unk104 * unk100->unk40 < 1.0f) {
            unk458 = 1;
        }
        for (int i = 0; i < n; i++) {
            if (unk100->unk58[i].unk14 & 0x20000000) {
                unk458 = 1;
            }
        }
        if (unk108 < 1.0f) {
            unk45C = 1;
        }
        bool opaque;
        if (unk100->unk4C == 0) {
            opaque = unk458 == 0;
        } else {
            opaque = unk100->unk4C == 1;
        }
        if (opaque) {
            unk158.unkC |= 1;
            return;
        }
        unk158.unkC &= ~1;
    }
    int fn_80104B60() { return 0; }
    // The TEV blend mode for a description's
    int fn_80104B68(int mode)
    {
        // NON-MATCHING: first draft
        if (mode != 500) {
            if (mode != 0) {
                unk458 = 1;
            }
            if (mode == 3) {
                mode = 5;
            }
            return mode;
        }
        if (unk458 == 0 && unk45C == 0) {
            return 0;
        }
        return 4;
    }
    void fn_80104BBC(int stage, int layer) { fn_80100640(stage, &unk100->unk58[layer]); }
    void fn_80104BEC(int stage) { unk158.fn_80164744(stage, 0, 0, 0); }
    void fn_80104C1C() {}
    void fn_80104C20()  // type 16
    {
        // NON-MATCHING: first draft
        void* t = fn_801696B4();
        if (t) {
            Struct_801049C8_Layer* l = &unk100->unk58[0];
            l->unk0 = 0;
            l->unk4 = (char*)t - (char*)&l->unk4;
        }
        if (unk100->unk54 < 2) {
            fn_80101124(0);
        } else {
            fn_80102C7C();
        }
        PSMTX44Identity(unk0[0].unk0);
        fn_801952B0(unk0[0], Vec(0.0f, -0.1f, 0.0f));
        fn_80195368(unk0[0], Vec(1.0f, -0.9f, 1.0f));
        unk158.unk64[0].unk10 = &unk0[0];
    }
    Vec4 fn_80104CF8(const Vec& c)  // sets the first color, returns the old one
    {
        // NON-MATCHING: first draft
        Vec old = unk100->unk14;
        unk100->unk14 = c;
        fn_80100558();
        return Vec4(old.unk0, old.unk4, old.unk8, 1.0f);
    }
    Vec4 fn_80104DB0(const Vec& c)  // the third
    {
        // NON-MATCHING: first draft
        Vec old = unk100->unk2C;
        unk100->unk2C = c;
        fn_80100558();
        return Vec4(old.unk0, old.unk4, old.unk8, 1.0f);
    }
    Vec4 fn_80104E68(const Vec& c)  // the second
    {
        // NON-MATCHING: first draft
        Vec old = unk100->unk8;
        unk100->unk8 = c;
        fn_80100558();
        return Vec4(old.unk0, old.unk4, old.unk8, 1.0f);
    }
    int fn_80104F20()  // whether it is translucent
    {
        fn_80103724();
        return unk458;
    }
    static void fn_80104F50(Class_80139D7C* s, Struct_80166508* m)  // queues a shadow on m
    {
        if (lbl_803BEFC4 == 0) {
            return;
        }
        if (!s->unk1BC) {
            s->unk1B8 = lbl_803BEFC8;
            lbl_803BEFC8 = s;
        }
        lbl_803BEFC4--;
        Struct_80104F50* e = &lbl_803B4DD0[lbl_803BEFC4];
        e->unk4 = m;
        e->unk0 = s->unk1BC;
        s->unk1BC = e;
    }
    void fn_80104FA4() {}
    void fn_80104FA8(Struct_80166508* m)  // queues the shadows that need a pass of their own
    {
        // NON-MATCHING: first draft
        if (!lbl_803C006C.fn_80183234_inline() || unk458 || !(unk158.unkC & 1) || !unk148) {
            return;
        }
        for (Class_80139D7C** p = unk118.unk0; p != unk118.unk8; p++) {
            if (unk148 >> (p - unk118.unk0) & 1) {
                fn_80104F50(*p, m);
            }
        }
    }
    void fn_80105074() { unk10C = 0; }
    bool fn_80105080(const Struct_801049C8_Def* d)
    {
        return memcmp(unk100, d, sizeof(Struct_801049C8_Def) -
                                     (4 - d->unk54) * sizeof(Struct_801049C8_Layer)) == 0;
    }
    void fn_801050BC()
    {
        // NON-MATCHING: first draft
        if (unk100->unk0 == 0) {
            for (int i = 0; i < unk100->unk54; i++) {
                bool scrolls = false;
                if (unk100->unk58[i].unk28 != 0.0f || unk100->unk58[i].unk2C != 0.0f) {
                    scrolls = true;
                }
                if (scrolls) {
                    unk100->unk0 = 1;
                    return;
                }
                if (unk100->unk58[i].unk8 != 0.0f) {
                    unk100->unk0 = 1;
                    return;
                }
            }
        }
    }
    static void* fn_8010517C(void* m, const char* name) { return fn_8013C9B0(m, 'surf', name); }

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
