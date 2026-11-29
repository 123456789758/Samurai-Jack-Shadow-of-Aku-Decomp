#line 2 "c:/ad/jack/src/jackmain/unk_800C9BB4.cpp"
// The game's outer flow: startup, the legal and Sega logos, the intro movies (skippable), the
// title screen and attract movie, the game itself, the save menu, the adventure tally, the credits,
// and the "no controller" / "no memory card" screens. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 4 of 18 functions still differ (each has a note).
#include <new>
#include "elem/unk_8008D2AC.h"
#include <set>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/configtable.h"
#include "elem/mud/elua.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/resourcemanager.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/game.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegamemenu.h"
#include "elem/unk_8014B978.h"
#include "jackmain/unk_800E0204.h"
#include "jackmain/ui.h"
#include "elem/unk_basicstring.h"

extern "C" int strncasecmp(const char* a, const char* b, unsigned int n);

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

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void* fn_800625E8(const char* name, Class_8013EA5C* a);  // a font
void fn_8015E3B8();  // draws the batch
void fn_80169414();
void fn_801691D8(const Vec4& color, int a);
void fn_8016569C(int a);  // ends the frame
extern Vec4 lbl_80389164;  // the background color
void fn_8014B978();
void fn_8013F118(const char* name, int wait);  // a permanent file
Set_8035C6C0& fn_8007B3E8();  // the permanent files (jackmain/game.cpp)
void fn_8007B4C0();  // resets the console when the reset button goes up (jackmain/game.cpp)
void fn_80108BE8();
int fn_80108CA4(lua_State* L, const char* name);  // runs a script
void fn_80090F64();  // registers the scripts' character functions
class Class_80096D80;
void fn_8009686C(Class_80096D80* o);  // the defaults from the "settings" table
extern Class_80096D80 lbl_802D0F00;  // the options
int fn_80084D3C(const char* level, int toShell);  // plays a movie level
void fn_80084CF0(const char* level, const char* spot);  // starts a level
int fn_80084E54();  // whether the disc is fine
int fn_80084F28();  // how the game ended
void fn_80084F4C();  // deletes the game
void fn_80084EB4();  // back to the front end
long long fn_80084F04(float dt);  // draws the game
void fn_80081D70();  // the disc error messages
int fn_801976B0();  // the disc state
extern void (*lbl_803C01CC)();  // resets the console
extern void* lbl_803BF118;  // the default pool (elem/mud/ResourceFile.cpp)
extern Class_800FFE88* lbl_803BEF24;  // a font


// A movie's scale on the screen
struct Struct_8014FBB8_Scale {
    Struct_8014FBB8_Scale() {}
    Struct_8014FBB8_Scale(float x, float y) : unk0(x), unk4(y) {}
    Struct_8014FBB8_Scale(const Struct_8014FBB8_Scale& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;
    float unk4;
};

// A movie's placement (elem/mud/gamecube/unk_8014FA34.cpp)
struct Struct_8014FBB8 {
    ~Struct_8014FBB8() {}

    float unk0;
    float unk4;
    Struct_8014FBB8_Scale unk8;
    void* unk10;  // its memory
};
int fn_8014FBB8(const Struct_8014FBB8* ctx, const char* name);  // opens a movie
float fn_8014FE60(const Struct_8014FBB8* ctx);  // its width
float fn_8014FEA8(const Struct_8014FBB8* ctx);  // its height
void fn_8014FFA4(const Struct_8014FBB8* ctx);  // stops it
bool fn_8014FFD0(const Struct_8014FBB8* ctx);  // whether it is playing
void fn_8014FFFC(const Struct_8014FBB8* ctx);  // shows its next frame

int lbl_803BED7C = 0;  // the state
Class_800E0204* lbl_803BED80 = 0;  // the picture shown
int lbl_803BED84 = 0;  // frames without a controller
Struct_8014FBB8* lbl_803BFF40;  // the movie
int lbl_803BFF44;  // the player's pad
float lbl_803BFF48;  // how long the picture has been shown

Set_8035C6C0 lbl_8035A3B0;

inline void fn_8006211C(char* buf, const char* fmt, ...);

#include "jackmain/unk_80078F5C.h"

// Draws a string with a font, returning where it ends
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Class_800FFE88* font, const Struct_80078F5C& at, T s) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Struct_80100058& g = font->fn_80100324(*q);
        fn_80100058(g, p, up, right);
        p.unk0 = scale * g.unk18 + p.unk0;
    }
    r.unk0 = p.unk0;
    r.unk4 = p.unk4;
}

// Whether a button went down this frame
static inline int fn_800C9BB4_inline(Class_80199134* pad, int i)
{
    if (pad->fn_80199134_inline3(i) && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

int fn_800C9BB4()  // plays the movie (any of three buttons skips it); nonzero while it runs
{
    int playing = fn_8014FFD0(lbl_803BFF40);
    if (playing) {
        if (!fn_80084E54()) {
            fn_8014FFA4(lbl_803BFF40);
        } else {
            fn_8014FFFC(lbl_803BFF40);
        }
    }
    for (int i = 0; i < 4; i++) {
        Class_80199134* pad = fn_801967A8(i);
        if (fn_800C9BB4_inline(pad, 7) || fn_800C9BB4_inline(pad, 8) || fn_800C9BB4_inline(pad, 0)) {
            fn_8014FFA4(lbl_803BFF40);
        }
    }
    return playing;
}

// Five blank frames
static inline void fn_800C9D00_inline()
{
    for (int i = 0; i < 5; i++) {
        fn_80169414();
        fn_801691D8(lbl_80389164, 3);
        fn_8016569C(1);
    }
}

static inline void fn_800C9D00_inline2(Class_80192DE8* t, float s)
{
    t->fn_80191084(t->unk0 + 1, s);
}

int fn_800C9D00(float dt, long long now)  // runs a step
{
    // NON-MATCHING: loop.c hoists the block copy source address `r1+0x10` (the movie scale's
    // temporary) out of the outer loop; the original keeps it per case (99.8%)
    fn_8007B4C0();
    for (;;) {
        switch (lbl_803BED7C) {
        case 0: {
            lbl_803BED7C = 1;
            Set_8035C6C0& files = fn_8007B3E8();
            Set_8035C6C0::iterator it;
            files.clear();
            files.insert(Class_8013E05C_Name("lua.res"));
            files.insert(Class_8013E05C_Name("font.res"));
            for (it = files.begin(); it != files.end(); ++it) {
                fn_8013F118((*it).unk0, 1);
            }
            fn_8013CCDC(files, 1);
            fn_80108BE8();
            fn_80090F64();
            fn_80108CA4(lbl_803C00A4, "lua/init");
            fn_8009686C(&lbl_802D0F00);
            break;
        }
        case 1: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                if (fn_801967A8(i)->unk88) {
                    pad = true;
                    break;
                }
            }
            lbl_803BED7C = pad ? 0x24 : 0x23;
            const char* level = lbl_802D06FC.unk8;
            if (level) {
                if (!strncasecmp(level, "movies/scenes/", 14)) {
                    if (fn_80084D3C(level, 0)) {
                        lbl_803BED7C = 0x17;
                    }
                } else {
                    fn_80084CF0(level, lbl_802D06FC.unkC ? lbl_802D06FC.unkC : "startspot");
                    lbl_803BED7C = 0x17;
                }
            }
            break;
        }
        case 2:
            lbl_803BED80 = new Class_800E0204("logos/legal.tif", 0);
            lbl_803BED7C = 3;
            lbl_803BFF48 = 0.0f;
            break;
        case 3: {
            if (fn_801976B0() == 5) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            }
            fn_8007B4C0();
            lbl_803BFF48 += dt;
            Class_80192DE8* t = fn_80192DE8();
            fn_800C9D00_inline2(t, 1.0f);
            if (lbl_803BFF48 < 1.0f) {
                return 0;
            }
            for (int i = 0; i < 4; i++) {
                Class_80199134* p = fn_801967A8(i);
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                    lbl_803BED7C = 0xC;
                    fn_800C9D00_inline();
                    delete lbl_803BED80;
                    lbl_803BED80 = 0;
                    break;
                }
            }
            if (lbl_803BFF48 < 2.0f) {
                return 0;
            }
            fn_800C9D00_inline();
            if (lbl_803BED80) {
                delete lbl_803BED80;
                lbl_803BED80 = 0;
            }
            lbl_803BED7C = 6;
            break;
        }
        case 4:
            lbl_803BED80 = new Class_800E0204("logos/sega.tif", 0);
            lbl_803BED7C = 5;
            lbl_803BFF48 = 0.0f;
            break;
        case 5: {
            if (fn_801976B0() == 5) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            }
            fn_8007B4C0();
            lbl_803BFF48 += dt;
            Class_80192DE8* t = fn_80192DE8();
            t->fn_80191084(t->unk0 + 1, 1.0f);
            for (int i = 0; i < 4; i++) {
                Class_80199134* p = fn_801967A8(i);
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                    lbl_803BED7C = 10;
                    fn_800C9D00_inline();
                    delete lbl_803BED80;
                    lbl_803BED80 = 0;
                    break;
                }
            }
            if (lbl_803BFF48 < 2.0f) {
                return 0;
            }
            fn_800C9D00_inline();
            if (lbl_803BED80) {
                delete lbl_803BED80;
                lbl_803BED80 = 0;
            }
            lbl_803BED7C = 10;
            break;
        }
        case 6:
            delete lbl_803BED80;
            lbl_803BED80 = 0;
            {
                Struct_8014FBB8* m = new Struct_8014FBB8;
                m->unk0 = 0.0f;
                m->unk10 = lbl_803BF118;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/cni") && 5 == fn_801976B0()) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Struct_8014BD20 s = fn_8014BD20();
                float w = s.unk0 / fn_8014FE60(lbl_803BFF40);
                float h = s.unk4 / fn_8014FEA8(lbl_803BFF40);
                lbl_803BFF40->unk8 = Struct_8014FBB8_Scale(w, h);
                lbl_803BED7C = 7;
            }
            break;
        case 7:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete lbl_803BFF40;
            lbl_803BED7C = 8;
            lbl_803BFF40 = 0;
            break;
        case 8:
            {
                Struct_8014FBB8* m = new Struct_8014FBB8;
                m->unk0 = 0.0f;
                m->unk10 = lbl_803BF118;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/wb") && 5 == fn_801976B0()) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Struct_8014BD20 s = fn_8014BD20();
                float w = s.unk0 / fn_8014FE60(lbl_803BFF40);
                float h = s.unk4 / fn_8014FEA8(lbl_803BFF40);
                lbl_803BFF40->unk8 = Struct_8014FBB8_Scale(w, h);
                lbl_803BED7C = 9;
            }
            break;
        case 9:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete lbl_803BFF40;
            lbl_803BED7C = 4;
            lbl_803BFF40 = 0;
            break;
        case 10:
            {
                Struct_8014FBB8* m = new Struct_8014FBB8;
                m->unk0 = 0.0f;
                m->unk10 = lbl_803BF118;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/adren_jan16") && 5 == fn_801976B0()) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Struct_8014BD20 s = fn_8014BD20();
                float w = s.unk0 / fn_8014FE60(lbl_803BFF40);
                float h = s.unk4 / fn_8014FEA8(lbl_803BFF40);
                lbl_803BFF40->unk8 = Struct_8014FBB8_Scale(w, h);
                lbl_803BED7C = 11;
            }
            break;
        case 11:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete lbl_803BFF40;
            lbl_803BED7C = 12;
            lbl_803BFF40 = 0;
            break;
        case 12:
            lbl_803BED80 = new Class_800E0204("logos/title_screen.tif", 1);
            lbl_803BED7C = 13;
            lbl_803BFF48 = 0.0f;
            break;
        case 13: {
            lbl_803BFF48 += dt;
            lbl_803BED80->fn_800E0410();
            int i;
            for (i = 0; i < 4; i++) {
                Class_80199134* p = fn_801967A8(i);
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                    lbl_803BFF44 = i;
                    fn_800C9D00_inline();
                    lbl_803BED7C = 0x13;
                    delete lbl_803BED80;
                    break;
                }
            }
            if (i == 4) {
                if (lbl_803BFF48 < 15.0f) {
                    return 0;
                }
                delete lbl_803BED80;
                lbl_803BED7C = 0x11;
            }
            break;
        }
        case 0xF:
            lbl_803BED7C = 0x11;
            break;
        case 0x10:
            lbl_803BED7C = 0x11;
            break;
        case 0x14:
            lbl_803BED7C = 0x11;
            break;
        case 0x11:
            {
                Struct_8014FBB8* m = new Struct_8014FBB8;
                m->unk0 = 0.0f;
                m->unk10 = lbl_803BF118;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/attract") && 5 == fn_801976B0()) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Struct_8014BD20 s = fn_8014BD20();
                float w = s.unk0 / fn_8014FE60(lbl_803BFF40);
                float h = s.unk4 / fn_8014FEA8(lbl_803BFF40);
                lbl_803BFF40->unk8 = Struct_8014FBB8_Scale(w, h);
                lbl_803BED7C = 0x12;
            }
            break;
        case 0x12:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete lbl_803BFF40;
            lbl_803BED7C = 12;
            lbl_803BFF40 = 0;
            break;
        case 0x13:
            fn_80084EB4();
            lbl_803BED7C = 0x15;
            break;
        case 0x15:
            lbl_803BED7C = 0x16;
            break;
        case 0x16:
            fn_80084CF0(0, 0);
            lbl_803BED7C = 0x17;
            break;
        case 0x17:
            if (!fn_80084E54()) {
                return 0;
            }
            switch (fn_80084F28()) {
            case 9:
                fn_80084F4C();
                lbl_803BED7C = 0x18;
                break;
            case 2:
            case 5:
                fn_80084F4C();
                lbl_803BED7C = 0x13;
                break;
            case 6:
                lbl_803BED7C = 0x1A;
                break;
            case 1:
                lbl_803BED7C = 0x11;
                break;
            case 8:
                lbl_80357554.fn_800C7334(1);
                lbl_803BED7C = 0x22;
                break;
            case 10:
                lbl_80357554.fn_800C7334(0);
                lbl_803BED7C = 0x21;
                break;
            case 0:
                return 0;
            default:
                return 0;
            }
            break;
        case 0x1A: {
            Class_80192DE8* t = fn_80192DE8();
            fn_800C9D00_inline2(t, 1.0f);
            fn_80169414();
            fn_801691D8(lbl_80389164, 3);
            fn_8014B978();
            fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
            char buf[0x100];
            buf[0] = 0;
            fn_8006211C(buf, "Villagers saved: %d/%d\nRelics: %d/%d\n\nStart - Resume Game\n\nSelect - Reset Game",
                        g_pMissionTracker->unk58 + g_pMissionTracker->unk60, g_pMissionTracker->unk6C,
                        g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84,
                        g_pMissionTracker->unk80);
            lbl_803BEE8C->fn_800E553C(buf);
            fn_8016569C(1);
            for (int i = 0; i < 4; i++) {
                Class_80199134* p = fn_801967A8(i);
                if (fn_800C9BB4_inline(p, 8)) {
                    fn_80084EB4();
                    lbl_803BED7C = 0x17;
                }
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 0)) {
                    lbl_803BED7C = 0x17;
                }
            }
            break;
        }
        case 0x1B:
            lbl_803BED80 = new Class_800E0204("advtally/adventure_tally_bg.tif", 0);
            lbl_803BED7C = 0x1C;
            // fall through
        case 0x1C: {
            Class_80192DE8* t = fn_80192DE8();
            fn_800C9D00_inline2(t, 1.0f);
            fn_80169414();
            fn_801691D8(lbl_80389164, 3);
            fn_8014B978();
            fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
            lbl_803BED80->fn_800E0410();
            fn_8016569C(1);
            for (int i = 0; i < 4; i++) {
                if (fn_800C9BB4_inline(fn_801967A8(0), 0)) {
                    lbl_803BED7C = 0x17;
                    delete lbl_803BED80;
                    break;
                }
            }
            break;
        }
        case 0x18:
            lbl_803BED7C = 0x19;
            break;
        case 0x1F:
            {
                Struct_8014FBB8* m = new Struct_8014FBB8;
                m->unk0 = 0.0f;
                m->unk10 = lbl_803BF118;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/vocredits") && 5 == fn_801976B0()) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Struct_8014BD20 s = fn_8014BD20();
                float w = s.unk0 / fn_8014FE60(lbl_803BFF40);
                float h = s.unk4 / fn_8014FEA8(lbl_803BFF40);
                lbl_803BFF40->unk8 = Struct_8014FBB8_Scale(w, h);
                lbl_803BED7C = 0x20;
            }
            break;
        case 0x20:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete lbl_803BFF40;
            lbl_803BED7C = 0x1D;
            lbl_803BFF40 = 0;
            break;
        case 0x1D:
            {
                Struct_8014FBB8* m = new Struct_8014FBB8;
                m->unk0 = 0.0f;
                m->unk10 = lbl_803BF118;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/credits") && 5 == fn_801976B0()) {
                lbl_803C01CC();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Struct_8014BD20 s = fn_8014BD20();
                float w = s.unk0 / fn_8014FE60(lbl_803BFF40);
                float h = s.unk4 / fn_8014FEA8(lbl_803BFF40);
                lbl_803BFF40->unk8 = Struct_8014FBB8_Scale(w, h);
                lbl_803BED7C = 0x1E;
            }
            break;
        case 0x19:
            return 0;
        case 0x1E:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete lbl_803BFF40;
            lbl_803BFF40 = 0;
            fn_80084CF0("after_credits", 0);
            lbl_803BED7C = 0x17;
            break;
        case 0x21: {
            Class_80192DE8* t = fn_80192DE8();
            t->fn_80191084(t->unk0 + 1, 1.0f);
            if (lbl_80357554.fn_800C8E20()) {
                lbl_80357554.fn_800C9A90();
                lbl_803BED7C = 0x17;
            }
            return 0;
        }
        case 0x22: {
            Class_80192DE8* t = fn_80192DE8();
            t->fn_80191084(t->unk0 + 1, 1.0f);
            if (lbl_80357554.fn_800C8E20()) {
                lbl_80357554.fn_800C9A90();
                lbl_803BED7C = 0x1D;
            }
            return 0;
        }
        case 0x23: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                if (fn_801967A8(i)->unk88) {
                    pad = true;
                    break;
                }
            }
            lbl_803BED7C = pad ? 0x24 : 0x23;
            return 0;
        }
        case 0x24:
            lbl_803BED7C = 2;
            return 0;
        case 0x25: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                Class_80199134* p = fn_801967A8(i);
                if (p->unk88) {
                    pad = true;
                    if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                        lbl_803BED7C = 2;
                        return 0;
                    }
                }
            }
            if (!pad) {
                lbl_803BED7C = 0x23;
            }
            return 0;
        }
        case 0x26: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                Class_80199134* p = fn_801967A8(i);
                if (p->unk88) {
                    pad = true;
                    if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                        lbl_803BED7C = 2;
                        return 0;
                    }
                }
            }
            if (!pad) {
                lbl_803BED7C = 0x23;
            }
            return 0;
        }
        case 0x27:
            lbl_803C01CC();
            break;
        }
    }
}

// A message from the "frontend" string table, centred, line by line
void fn_800CB1C0(const char* key)
{
    // NON-MATCHING: the code is identical, but the frame has 0x20 more bytes of locals, allocated
    // after expansion and never referenced (not caller-save areas); unknown
    fn_80169414();
    fn_801691D8(lbl_80389164, 3);
    fn_8014B978();
    fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
    Class_800FBE84 cfg("frontend");
    Class_8008D2AC<0xFC> gcKey;
    const char* d = cfg.fn_800FC2A4(key, key);
    Class_8008D2AC<0x100> def(d);
    Class_8008D2AC<0x100> text;
    fn_8006211C(gcKey.unk0, "gc_%s", key);
    const char* t = cfg.fn_800FC2A4(gcKey.unk0, def.unk0);
    if (t) {
        fn_80191BC0(text.unk0, t, 0x100);
    } else {
        text.unk0[0] = 0;
    }
    float lh = 48.0f;
    Class_800FFE88* font = (Class_800FFE88*)fn_800625E8("font/quagmiremedium32", 0);
    fn_801002D4(font, &Vec4(1.0f, 1.0f, 0.0f, 1.0f));
    int lines = 0;
    for (const char* p = text.unk0; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    float y = lines * lh * 0.5f;
    for (const char* s = text.unk0; s;) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        char line[0x70];
        strncpy(line, s, e - s);
        line[e - s] = 0;
        float ny = y - lh;
        Struct_80078F5C at(-font->fn_801003C8(line) * 0.5f, y);
        fn_80078F5C(1.0f, font, at, line);
        y = ny;
        if (!*e) {
            break;
        }
        s = e + 1;
    }
    fn_8015E3B8();
    fn_8016569C(1);
}

// The same with a string
void fn_800CB450(const char* text)
{
    // NON-MATCHING: as fn_800CB1C0, 0x20 bytes of unused frame
    fn_80169414();
    fn_801691D8(lbl_80389164, 3);
    fn_8014B978();
    fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
    float lh = 48.0f;
    Class_800FFE88* font = lbl_803BEF24;
    fn_801002D4(font, &Vec4(1.0f, 1.0f, 0.0f, 1.0f));
    int lines = 0;
    for (const char* p = text; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    float y = lines * lh * 0.5f;
    for (const char* s = text; s;) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        char line[0x70];
        strncpy(line, s, e - s);
        line[e - s] = 0;
        float ny = y - lh;
        Struct_80078F5C at(-font->fn_801003C8(line) * 0.5f, y);
        fn_80078F5C(1.0f, font, at, line);
        y = ny;
        if (!*e) {
            break;
        }
        s = e + 1;
    }
    fn_8015E3B8();
    fn_8016569C(1);
}

// Draws the step; returns the game's result (the time is unused)
long long fn_800CB620(float dt, long long now)
{
    // NON-MATCHING: the original's decision tree also tests 0x1E (a node whose branches both go
    // to the end); GCC drops our empty case 0x1E, whatever its position or body
    long long r = 0;
    switch (lbl_803BED7C) {
    case 2:
    case 4:
    case 9:
    case 0xA:
    case 0xB:
    case 0xC:
    case 0xD:
    case 0x1E:
        break;
    case 3:
    case 5:
    case 6:
    case 7:
        if (lbl_803BED80) {
            lbl_803BED80->fn_800E0410();
        }
        break;
    case 0x17:
        if (fn_80084E54()) {
            r = fn_80084F04(dt);
        } else {
            fn_80081D70();
        }
        break;
    case 0x21:
    case 0x22:
        lbl_80357554.fn_800C8CCC();
        break;
    case 0x23:
        if (++lbl_803BED84 > 1800) {
            fn_800CB1C0("never_controller");
        }
        break;
    case 0x25:
        fn_800CB1C0("never_mem_card");
        break;
    case 0x26:
        fn_800CB1C0("never_space");
        break;
    }
    return r;
}

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline void* fn_800625E8(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'font', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED88 = 0;
int lbl_803BED8C = 0;
int lbl_803BED90 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
