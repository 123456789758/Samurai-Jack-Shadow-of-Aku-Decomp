#line 2 "c:/ad/jack/src/jackmain/unk_800E0204.cpp"
// A full-screen picture (jackmain/unk_800E0204.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: first draft
#include <new>
#include <set>
#include "elem/bent/unk_80194800.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "game/unk_800E7480.h"
#include "jackmain/unk_800E0204.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

class Class_8013EA5C;
void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture by name (jackmain/cardmenu.cpp)
void fn_80084DF4();  // waits for the files to load (jackmain/game.cpp)
int fn_801463C0(const char* name);  // plays a music stream (elem/unk_80145348.cpp)
void fn_801464E8(float t);  // fades it in
void fn_801465C0(float t);  // fades it out
void fn_80146F54(float left, float right);  // the music volumes
void fn_80169414();
void fn_801691D8(const Vec4& color, int a);
void fn_80169674();
extern Vec4 lbl_80389164;  // the background color
void fn_8014B978();
void fn_8014BA38(unsigned long align, const float* pos);
void fn_8015DA50(float a, const Vec4& color, void* tex, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a textured rectangle
void fn_8015E3B8();  // draws the batch
void fn_8016569C(int a);  // ends the frame

// A texture's size
struct Struct_800E0204_Tex {
    char unk0[0xC];
    unsigned short unkC;  // width
    unsigned short unkE;  // height
};

Class_800E0204::Class_800E0204(const char* name, int a)
{
    // NON-MATCHING: first draft
    Set_8035C6C0 files;
    files.insert(Class_8013E05C_Name("front/logos.res"));
    fn_8013CCDC(files, 0);
    unkC = a;
    fn_80084DF4();
    Struct_8014BD20 s = fn_8014BD20();
    unk0 = new Class_800E7D00(0.0f, 0.0f, s.unk0, s.unk4, name, 0x11);
    if (unkC) {
        unk20 = 0;
        unk24 = 70;
        unk4 = fn_800625BC("logos/press_start.tif", 0);
        unk8 = fn_800625BC("logos/press_start_glow.tif", 0);
        unk10 = -270.0f;
        unk14 = -170.0f;
        unk18 = ((Struct_800E0204_Tex*)unk4)->unkC;
        unk1C = ((Struct_800E0204_Tex*)unk4)->unkE;
    }
    fn_801463C0("music/start_screen");
    fn_801464E8(0.0f);
    fn_80146F54(0.0f, 0.0f);
}

void Class_800E0204::fn_800E0410()
{
    // NON-MATCHING: first draft
    fn_80169414();
    fn_801691D8(lbl_80389164, 3);
    fn_8014B978();
    float pos[2];
    pos[0] = 1.0f;
    pos[1] = 1.0f;
    fn_8014BA38(0, pos);
    fn_800E7750();
    if (unkC) {
        unk28 = (float)unk20 / ((float)unk24 * 0.5f);
        if (unk28 > 1.0f) {
            unk28 = 2.0f - unk28;
        }
        unk20 = (unk20 + 1) % unk24;
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk4, 0xC0000, 0);
        fn_8015E284(unk10, unk14, unk18, unk1C);
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, unk28), unk8, 0xC0000, 0);
        fn_8015E284(unk10, unk14, unk18, unk1C);
    }
    fn_8015E3B8();
    fn_8016569C(1);
}

Class_800E0204::~Class_800E0204()
{
    // NON-MATCHING: first draft
    delete unk0;
    fn_80169674();
    fn_801465C0(0.25f);
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE60 = 0;
int lbl_803BEE64 = 0;
int lbl_803BEE68 = 0;
