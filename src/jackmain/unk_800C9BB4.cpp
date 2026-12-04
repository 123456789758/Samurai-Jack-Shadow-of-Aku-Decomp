#line 2 "c:/ad/jack/src/jackmain/unk_800C9BB4.cpp"
// The game's outer flow: startup, the legal and Sega logos, the intro movies (skippable), the
// title screen and attract movie, the game itself, the save menu, the adventure tally, the credits,
// and the "no controller" / "no memory card" screens. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 4 of 18 functions still differ (each has a note).
#include "elem/macros.h"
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

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void* fn_800625E8(const char* name, ResourceSet* a);  // a font
void flushImmediate();  // draws the batch
void fn_80169414();
void setClearColor(const Vec4& color, int a);
void fn_8016569C(int a);  // ends the frame
extern Vec4 g_blackF;  // the background color
void setupScreenProjection();
void loadPermanent(const char* name, int wait);  // a permanent file
FileNameSet& fn_8007B3E8();  // the permanent files (jackmain/game.cpp)
void fn_8007B4C0();  // resets the console when the reset button goes up (jackmain/game.cpp)
void createLuaState();
int runScript(lua_State* L, const char* name);  // runs a script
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
int diskGetStatus();  // the disc state
extern void (*g_waitCallback)();  // resets the console
extern void* g_defaultPool;  // the default pool (elem/mud/ResourceFile.cpp)
extern Font* lbl_803BEF24;  // a font


// A movie's scale on the screen
struct Struct_8014FBB8_Scale {
    Struct_8014FBB8_Scale() {}
    Struct_8014FBB8_Scale(float x, float y) : unk0(x), unk4(y) {}
    Struct_8014FBB8_Scale(const Struct_8014FBB8_Scale& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;
    float unk4;
};

// A movie's placement (elem/mud/gamecube/unk_8014FA34.cpp)
struct MovieParams {
    ~MovieParams() {}

    float unk0;
    float unk4;
    Struct_8014FBB8_Scale unk8;
    void* unk10;  // its memory
};
int fn_8014FBB8(const MovieParams* ctx, const char* name);  // opens a movie
float getMovieWidth(const MovieParams* ctx);  // its width
float getMovieHeight(const MovieParams* ctx);  // its height
void closeMovie(const MovieParams* ctx);  // stops it
bool isMoviePlaying(const MovieParams* ctx);  // whether it is playing
void updateMovie(const MovieParams* ctx);  // shows its next frame

int lbl_803BED7C = 0;  // the state
Class_800E0204* lbl_803BED80 = 0;  // the picture shown
int lbl_803BED84 = 0;  // frames without a controller
MovieParams* lbl_803BFF40;  // the movie
int lbl_803BFF44;  // the player's pad
float lbl_803BFF48;  // how long the picture has been shown

FileNameSet lbl_8035A3B0;

inline void fn_8006211C(char* buf, const char* fmt, ...);

#include "jackmain/unk_80078F5C.h"

// Draws a string with a font, returning where it ends
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Font* font, const Struct_80078F5C& at, T s) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Glyph& g = font->getGlyph(*q);
        drawGlyph(g, p, up, right);
        p.mX = scale * g.mAdvance + p.mX;
    }
    r.unk0 = p.mX;
    r.unk4 = p.mY;
}

// Whether a button went down this frame
static inline int fn_800C9BB4_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

int fn_800C9BB4()  // plays the movie (any of three buttons skips it); nonzero while it runs
{
    int playing = isMoviePlaying(lbl_803BFF40);
    if (playing) {
        if (!fn_80084E54()) {
            closeMovie(lbl_803BFF40);
        } else {
            updateMovie(lbl_803BFF40);
        }
    }
    for (int i = 0; i < 4; i++) {
        PadState* pad = getPad(i);
        if (fn_800C9BB4_inline(pad, 7) || fn_800C9BB4_inline(pad, 8) || fn_800C9BB4_inline(pad, 0)) {
            closeMovie(lbl_803BFF40);
        }
    }
    return playing;
}

// Five blank frames
static inline void fn_800C9D00_inline()
{
    for (int i = 0; i < 5; i++) {
        fn_80169414();
        setClearColor(g_blackF, 3);
        fn_8016569C(1);
    }
}

static inline void fn_800C9D00_inline2(TaskManager* t, float s)
{
    t->advance(t->mFrame + 1, s);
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
            FileNameSet& files = fn_8007B3E8();
            FileNameSet::iterator it;
            files.clear();
            files.insert(FileName("lua.res"));
            files.insert(FileName("font.res"));
            for (it = files.begin(); it != files.end(); ++it) {
                loadPermanent((*it).mText, 1);
            }
            setPermanentFiles(files, 1);
            createLuaState();
            fn_80090F64();
            runScript(g_luaState, "lua/init");
            fn_8009686C(&lbl_802D0F00);
            break;
        }
        case 1: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                if (getPad(i)->mConnected) {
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
            if (diskGetStatus() == 5) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            }
            fn_8007B4C0();
            lbl_803BFF48 += dt;
            TaskManager* t = getTaskManager();
            fn_800C9D00_inline2(t, 1.0f);
            if (lbl_803BFF48 < 1.0f) {
                return 0;
            }
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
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
            if (diskGetStatus() == 5) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            }
            fn_8007B4C0();
            lbl_803BFF48 += dt;
            TaskManager* t = getTaskManager();
            t->advance(t->mFrame + 1, 1.0f);
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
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
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->unk10 = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/cni") && 5 == diskGetStatus()) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(lbl_803BFF40);
                float h = s.mHeight / getMovieHeight(lbl_803BFF40);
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
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->unk10 = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/wb") && 5 == diskGetStatus()) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(lbl_803BFF40);
                float h = s.mHeight / getMovieHeight(lbl_803BFF40);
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
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->unk10 = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/adren_jan16") && 5 == diskGetStatus()) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(lbl_803BFF40);
                float h = s.mHeight / getMovieHeight(lbl_803BFF40);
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
                PadState* p = getPad(i);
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
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->unk10 = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/attract") && 5 == diskGetStatus()) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(lbl_803BFF40);
                float h = s.mHeight / getMovieHeight(lbl_803BFF40);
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
            TaskManager* t = getTaskManager();
            fn_800C9D00_inline2(t, 1.0f);
            fn_80169414();
            setClearColor(g_blackF, 3);
            setupScreenProjection();
            fn_8014BA38(0, Size2D(1.0f, 1.0f));
            char buf[0x100];
            buf[0] = 0;
            fn_8006211C(buf, "Villagers saved: %d/%d\nRelics: %d/%d\n\nStart - Resume Game\n\nSelect - Reset Game",
                        g_pMissionTracker->unk58 + g_pMissionTracker->unk60, g_pMissionTracker->unk6C,
                        g_pMissionTracker->unk70 + g_pMissionTracker->unk78 - g_pMissionTracker->unk84,
                        g_pMissionTracker->unk80);
            lbl_803BEE8C->fn_800E553C(buf);
            fn_8016569C(1);
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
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
            TaskManager* t = getTaskManager();
            fn_800C9D00_inline2(t, 1.0f);
            fn_80169414();
            setClearColor(g_blackF, 3);
            setupScreenProjection();
            fn_8014BA38(0, Size2D(1.0f, 1.0f));
            lbl_803BED80->fn_800E0410();
            fn_8016569C(1);
            for (int i = 0; i < 4; i++) {
                if (fn_800C9BB4_inline(getPad(0), 0)) {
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
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->unk10 = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/vocredits") && 5 == diskGetStatus()) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(lbl_803BFF40);
                float h = s.mHeight / getMovieHeight(lbl_803BFF40);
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
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->unk10 = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                lbl_803BFF40 = m;
            }
            if (!fn_8014FBB8(lbl_803BFF40, "movies/credits") && 5 == diskGetStatus()) {
                g_waitCallback();
                lbl_803BED7C = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(lbl_803BFF40);
                float h = s.mHeight / getMovieHeight(lbl_803BFF40);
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
            TaskManager* t = getTaskManager();
            t->advance(t->mFrame + 1, 1.0f);
            if (lbl_80357554.fn_800C8E20()) {
                lbl_80357554.fn_800C9A90();
                lbl_803BED7C = 0x17;
            }
            return 0;
        }
        case 0x22: {
            TaskManager* t = getTaskManager();
            t->advance(t->mFrame + 1, 1.0f);
            if (lbl_80357554.fn_800C8E20()) {
                lbl_80357554.fn_800C9A90();
                lbl_803BED7C = 0x1D;
            }
            return 0;
        }
        case 0x23: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                if (getPad(i)->mConnected) {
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
                PadState* p = getPad(i);
                if (p->mConnected) {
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
                PadState* p = getPad(i);
                if (p->mConnected) {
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
            g_waitCallback();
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
    setClearColor(g_blackF, 3);
    setupScreenProjection();
    fn_8014BA38(0, Size2D(1.0f, 1.0f));
    ConfigTable cfg("frontend");
    FixedString<0xFC> gcKey;
    const char* d = cfg.getString(key, key);
    FixedString<0x100> def(d);
    FixedString<0x100> text;
    fn_8006211C(gcKey.mText, "gc_%s", key);
    const char* t = cfg.getString(gcKey.mText, def.mText);
    if (t) {
        strlcpy(text.mText, t, 0x100);
    } else {
        text.mText[0] = 0;
    }
    float lh = 48.0f;
    Font* font = (Font*)fn_800625E8("font/quagmiremedium32", 0);
    selectFont(font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
    int lines = 0;
    for (const char* p = text.mText; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    float y = lines * lh * 0.5f;
    for (const char* s = text.mText; s;) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        char line[0x70];
        strncpy(line, s, e - s);
        line[e - s] = 0;
        float ny = y - lh;
        Struct_80078F5C at(-font->getTextWidth(line) * 0.5f, y);
        fn_80078F5C(1.0f, font, at, line);
        y = ny;
        if (!*e) {
            break;
        }
        s = e + 1;
    }
    flushImmediate();
    fn_8016569C(1);
}

// The same with a string
void fn_800CB450(const char* text)
{
    // NON-MATCHING: as fn_800CB1C0, 0x20 bytes of unused frame
    fn_80169414();
    setClearColor(g_blackF, 3);
    setupScreenProjection();
    fn_8014BA38(0, Size2D(1.0f, 1.0f));
    float lh = 48.0f;
    Font* font = lbl_803BEF24;
    selectFont(font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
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
        Struct_80078F5C at(-font->getTextWidth(line) * 0.5f, y);
        fn_80078F5C(1.0f, font, at, line);
        y = ny;
        if (!*e) {
            break;
        }
        s = e + 1;
    }
    flushImmediate();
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

inline void* fn_800625E8(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED88 = 0;
int lbl_803BED8C = 0;
int lbl_803BED90 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
