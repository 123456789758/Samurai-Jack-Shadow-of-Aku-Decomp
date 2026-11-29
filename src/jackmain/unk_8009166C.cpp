#line 2 "c:/ad/jack/src/jackmain/unk_8009166C.cpp"
// The game's main(): the command line, startup, and the frame loop (one or two 60 Hz steps per
// drawn frame). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 2 of 7 functions still differ (each has a note), and the unit's .sbss has 0x1C
// unreferenced bytes (803BFD7C-803BFD88, 803BFD90-803BFDA0).
#include <new>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/unk_80183234.h"
#include "elem/unk_801435C8.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/unk_8000E4D0.h"
#include "jackmain/game.h"
#include "jackmain/options.h"
#include "elem/unk_atof.h"
#include "elem/unk_basicstring.h"

extern "C" void OSResetSystem(int reset, unsigned long resetCode, int forceMenu);
extern "C" int strcasecmp(const char* a, const char* b);

// The settings' class (elem/bent/unk_801831B8.cpp)
class Class_80184180 {
public:
    void fn_801841AC(int value);
};

// The video mode (elem/unk_8015D6A8.cpp) and what the renderer is started with
struct Struct_8015D6A8;
struct Struct_8037F3CC;
struct Struct_80091784_Video {
    char unk0[0x34];  // the mode (Struct_8015D6A8)
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
};
int fn_8015D6A8(Struct_8015D6A8* v, int mode);
int fn_8015D8B4(Struct_8015D6A8* v, int progressive);
int fn_8015D914(Struct_8015D6A8* v, int letterboxed);
int fn_8015D9BC(Struct_8015D6A8* v, int w);
int fn_8015D9E8(Struct_8015D6A8* v, int h);
void fn_80164F74(float gamma, const Struct_8037F3CC* mode);  // starts the renderer

void fn_8007B4C0();  // resets the console when the reset button goes up (jackmain/game.cpp)
void fn_80081C6C();  // the disc error messages (jackmain/game.cpp)
void fn_80197828(int* argc, char*** argv);  // platform startup
struct Struct_8017260C;
Struct_8017260C* fn_80173E20(int i);  // a resource type's version
void fn_800C6BAC(int a, int slot);  // starts a level
void fn_8013BFF0(int size, int count);
void fn_80196118();
void fn_801055A0();
void fn_8013F1C0(void (*f)());
void fn_80150EC8();  // starts the sound
void fn_801462F4();  // and the music
void fn_8006C36C();
int fn_801692B4();  // the game is over
int fn_800C9D00(float dt, long long now);  // runs a step
namespace streaming {
int queueLength();  // whether the music is still playing
}
int fn_801463C0(const char* name);
void fn_801464E8(float t);
void fn_800CB620(float dt, long long now);  // draws a frame
void fn_8016927C();

extern int lbl_803BF018;  // the menus' choose button
extern int lbl_803BF020;  // and back
extern int lbl_803BF0B4;  // the frames a particle system runs ahead
extern int lbl_803BF24C;  // (elem/unk_8015DA50.cpp: the first of five)
extern Class_80183234 lbl_803BFC8C;  // "movie mode" (jackmain/game.cpp)
extern Class_80183234 lbl_803C0108;  // "no particles (on load)"
extern Class_80183234 lbl_803BFE14;
extern Class_80183234 lbl_803BFD88;
extern Class_80183234 lbl_803BFD8C;

float lbl_803BE958 = 0.0f;  // frames per second
float lbl_803BE95C = 10000.0f;  // the far plane
int lbl_803BE960 = 0;  // set from the command line
int lbl_803BE964 = 0;
int lbl_803BE968 = 600;
int lbl_803BE96C = 1;
float lbl_803BE970 = 0.0f;  // the time left over from the last frame

// How many steps to run this frame
int fn_8009166C()
{
    // NON-MATCHING: ours turns a branch into fsel; 11 of 70 instructions differ (ours has 3 fewer),
    // starting before the call to Class_80193504::fn_80193504.
    if (lbl_803BFC8C.fn_80183234_inline()) {
        return 1;
    }
    static Class_80193504 last;
    float dt = last.fn_80193504() + lbl_803BE970;
    last.fn_80193504_inline();
    int f = (int)floor(dt * 60.0f);
    int n = f > 1 ? (f < 2 ? f : 2) : 1;
    lbl_803BE970 = dt - (float)n * (1.0f / 60.0f);
    lbl_803BE970 = -(1.0f / 60.0f) < lbl_803BE970
                       ? (lbl_803BE970 < 1.0f / 60.0f ? lbl_803BE970 : 1.0f / 60.0f)
                       : -(1.0f / 60.0f);
    return n;
}

static void fn_80092424(const char* msg);

// Two strings the original has unreferenced in .rodata among main's: "english" right after "jack3"
// (a default language?) and "Update" before the frame loop's strings (a compiled-out timer?). This
// empty inline stands in for whatever took them.
static inline void fn_8009166C_note(const char* s) {}

int main(int argc, char** argv)
{
    // NON-MATCHING: the original calls OSGetTime where ours inlines it; the original's stack frame
    // is 0x8 bytes smaller; 202 of 596 instructions differ (ours has 2 fewer), starting before the
    // call to __main.
    int nosound = 0;
    int i = 1;
    fn_80196BB0(fn_80092424);
    int level = 0;
    lbl_803BF020 = 1;
    lbl_803BF018 = 0;
    int versions = 0;
    fn_8007B4C0();
    fn_80197828(&argc, &argv);
    fn_8007B4C0();
    lbl_802D06FC.unk0 = "d:\\";
    lbl_802D06FC.unk4 = "jack3";
    fn_8009166C_note("english");
    lbl_802D06FC.unk8 = 0;
    lbl_802D06FC.unkC = 0;
    fn_80191A1C(new char[0x10000], 0x10000);
    Struct_80091784_Video v;
    v.unk3C = 1;
    lbl_803BF24C = 60;
    v.unk34 = 0;
    v.unk38 = 0;
    v.unk40 = 0;
    Struct_8015D6A8* mode = (Struct_8015D6A8*)v.unk0;
    fn_8015D6A8(mode, 0);
    for (; argc > i; i++) {
        const char* a = argv[i];
        if (!strcasecmp(a, "-nosound")) {
            nosound = 1;
        } else if (!strcasecmp(a, "-nomusic")) {
        } else if (!strcasecmp(a, "-jacktoon")) {
            lbl_802D06FC.unk4 = "jack3toon";
        } else if (!strcasecmp(a, "-jack3")) {
            lbl_802D06FC.unk4 = "jack3";
        } else if (!strcasecmp(a, "-jack2")) {
            lbl_802D06FC.unk4 = "jack2";
        } else if (!strcasecmp(a, "-jack1")) {
            lbl_802D06FC.unk4 = "jack";
        } else if (!strcasecmp(a, "-noparticles")) {
            ((Class_80184180*)lbl_803C0108.unk0)->fn_801841AC(1);
        } else if (!strcasecmp(a, "-clock1")) {
            ((Class_80184180*)lbl_803BFD88.unk0)->fn_801841AC(1);
        } else if (!strcasecmp(a, "-clock2")) {
            ((Class_80184180*)lbl_803BFD88.unk0)->fn_801841AC(2);
        } else if (!strcasecmp(a, "-particlerunup")) {
            if (++i < argc) {
                lbl_803BF0B4 = atoi(argv[i]);
            }
        } else if (!strcasecmp(a, "-farclip")) {
            if (++i < argc) {
                lbl_803BE95C = atof(argv[i]);
                lbl_803BE960 = 1;
            }
        } else if (!strcasecmp(a, "-winxy")) {
            if (i + 1 < argc) {
                fn_8015D9BC(mode, atoi(argv[i + 1]));
            }
            i += 2;
            if (i < argc) {
                fn_8015D9E8(mode, atoi(argv[i]));
            }
        } else if (!strcasecmp(a, "-ntsc")) {
            fn_8015D6A8(mode, 1);
        } else if (!strcasecmp(a, "-ntscj")) {
            fn_8015D6A8(mode, 2);
        } else if (!strcasecmp(a, "-pal")) {
            fn_8015D6A8(mode, 3);
        } else if (!strcasecmp(a, "-pal60")) {
            fn_8015D6A8(mode, 4);
        } else if (!strcasecmp(a, "-mpal")) {
            fn_8015D6A8(mode, 5);
        } else if (!strcasecmp(a, "-eurgb60")) {
            fn_8015D6A8(mode, 6);
        } else if (!strcasecmp(a, "-480i")) {
            fn_8015D6A8(mode, 7);
        } else if (!strcasecmp(a, "-480p")) {
            fn_8015D6A8(mode, 8);
        } else if (!strcasecmp(a, "-720p")) {
            fn_8015D6A8(mode, 9);
        } else if (!strcasecmp(a, "-1080i")) {
            fn_8015D6A8(mode, 10);
        } else if (!strcasecmp(a, "-anamorphic")) {
            fn_8015D8B4(mode, 1);
        } else if (!strcasecmp(a, "-nonanamorphic")) {
            fn_8015D8B4(mode, 0);
        } else if (!strcasecmp(a, "-letterbox")) {
            fn_8015D914(mode, 1);
        } else if (!strcasecmp(a, "-nonletterbox")) {
            fn_8015D914(mode, 0);
        } else if (!strcasecmp(a, "-full")) {
            if (fn_8015D8B4(mode, 0)) {
                fn_8015D914(mode, 0);
            }
        } else if (!strcasecmp(a, "-player")) {
            if (++i < argc) {
                lbl_802D06FC.unk4 = argv[i];
            }
        } else if (!strcasecmp(a, "-loc")) {
            if (++i < argc) {
                lbl_802D06FC.unkC = argv[i];
            }
        } else if (!strcasecmp(a, "-movie")) {
        } else if (!strcasecmp(a, "-language")) {
            i++;
        } else if (!strcasecmp(a, "-clean")) {
        } else if (!strcasecmp(a, "-nocritters")) {
            ((Class_80184180*)lbl_803BFE14.unk0)->fn_801841AC(1);
        } else if (!strcasecmp(a, "-nobudget")) {
            ((Class_80184180*)lbl_803BFD8C.unk0)->fn_801841AC(0);
        } else if (!strcasecmp(a, "-dumpversions")) {
            versions = 1;
        } else {
            if (*a == '-') {
                exit(1);
            }
            if (!level) {
                level = 1;
                lbl_802D06FC.unk8 = a;
            }
        }
    }
    if (versions) {
        for (int k = 0; fn_80173E20(k); k++) {
        }
        exit(0);
    }
    if (level) {
        fn_800C6BAC(0, 0);
    }
    OSGetTime();
    fn_8013BFF0(0xD80000, 60);
    v.unk34 = 1;
    v.unk38 = 1;
    fn_8015D914(mode, 0);
    fn_8015D8B4(mode, 0);
    fn_80164F74(1.0f, (const Struct_8037F3CC*)&v);
    fn_8007B4C0();
    fn_80196118();
    fn_8007B4C0();
    fn_801055A0();
    fn_8013F1C0(fn_80081C6C);
    fn_8007B4C0();
    if (!nosound) {
        fn_80150EC8();
        fn_801462F4();
    }
    fn_8007B4C0();
    fn_8006C36C();
    fn_8007B4C0();
    while (!fn_801692B4()) {
        Class_80192DE8* m = fn_80192DE8();
        m->fn_80191084(m->unk0 + 1, 1.0f);
        int n = fn_8009166C();
        int steps = n;
        if (lbl_803BFD88.fn_80183234_inline()) {
            steps = 1;
        }
        long long now = OSGetTime();
        int quit = 0;
        float t = 0.0f;
        fn_8009166C_note("Update");
        for (int k = 0; k < steps; k++) {
            if (fn_800C9D00(1.0f / 60.0f, now)) {
                quit = 1;
                break;
            }
            t += 1.0 / 60.0f;
        }
        fn_8007B4C0();
        if (quit) {
            break;
        }
        if (!streaming::queueLength()) {
            char name[256];
            fn_80191BC0(name, "music/music", 0x100);
            fn_801463C0(name);
        } else {
            fn_801464E8(0.0f);
        }
        if (!nosound) {
            if (lbl_802D0F00.unk0 == 0.0f) {
            nosound = 1;
            fn_801436D0();
        }
        } else {
            if (lbl_802D0F00.unk0 != 0.0f) {
                nosound = 0;
            }
        }
        fn_800CB620(t, OSGetTime());
        lbl_803BE958 = 60.0f / (float)n;
    }
    fn_8016927C();
    return 0;
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('font', 1, 0x20);
Class_80183234 lbl_803BFD88("slow motion", 0, 0, 3, 0);
Class_80183234 lbl_803BFD8C("render budget check", 0, 0, 2, 0);

static void fn_80092424(const char* msg)
{
    OSResetSystem(1, 0, 0);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE974 = 0;
int lbl_803BE978 = 0;
int lbl_803BE97C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
