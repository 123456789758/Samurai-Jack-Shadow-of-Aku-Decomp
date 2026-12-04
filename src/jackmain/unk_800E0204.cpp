#line 2 "c:/ad/jack/src/jackmain/unk_800E0204.cpp"
// A full-screen picture (jackmain/unk_800E0204.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING (unit): every function matches; the unit still needs a link check (trylink.py)
// before it can be marked Matching.
#include "elem/macros.h"
#include <new>
#include <set>
#include "elem/bent/unk_80194800.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "game/unk_800E7480.h"
#include "jackmain/unk_800E0204.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

class ResourceSet;
void* fn_800625BC(const char* name, ResourceSet* a);  // a texture by name (jackmain/cardmenu.cpp)
void fn_80084DF4();  // waits for the files to load (jackmain/game.cpp)
int fn_801463C0(const char* name);  // plays a music stream (elem/unk_80145348.cpp)
void playMusic(float t);  // fades it in
void stopMusic(float t);  // fades it out
void setMusicBalance(float left, float right);  // the music volumes
void fn_80169414();
void setClearColor(const Vec4& color, int a);
void fn_80169674();
extern Vec4 g_blackF;  // the background color
void setupScreenProjection();
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch
void fn_8016569C(int a);  // ends the frame

// A texture's size
struct Struct_800E0204_Tex {
    char unk0[0xC];
    unsigned short unkC;  // width
    unsigned short unkE;  // height
};

Class_800E0204::Class_800E0204(const char* name, int a)
{
    FileNameSet files;
    files.insert(FileName("front/logos.res"));
    setPermanentFiles(files, 0);
    unkC = a;
    fn_80084DF4();
    Size2D s = getScreenSize();
    unk0 = new Class_800E7D00(0.0f, 0.0f, s.mWidth, s.mHeight, name, 0x11);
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
    playMusic(0.0f);
    setMusicBalance(0.0f, 0.0f);
}

void Class_800E0204::fn_800E0410()
{
    fn_80169414();
    setClearColor(g_blackF, 3);
    setupScreenProjection();
    fn_8014BA38(0, Size2D(1.0f, 1.0f));
    fn_800E7750();
    if (unkC) {
        unk28 = (float)unk20 / ((float)unk24 * 0.5f);
        if (unk28 > 1.0f) {
            unk28 = 2.0f - unk28;
        }
        unk20 = (unk20 + 1) % unk24;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk4, 0.0f, 0xC0000, 0);
        addRect(unk10, unk14, unk18, unk1C);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, unk28), unk8, 0.0f, 0xC0000, 0);
        addRect(unk10, unk14, unk18, unk1C);
    }
    flushImmediate();
    fn_8016569C(1);
}

Class_800E0204::~Class_800E0204()
{
    delete unk0;
    fn_80169674();
    stopMusic(0.25f);
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE60 = 0;
int lbl_803BEE64 = 0;
int lbl_803BEE68 = 0;

#include "elem/unk_static88.h"
