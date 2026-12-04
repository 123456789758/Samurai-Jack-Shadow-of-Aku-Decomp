#line 2 "c:/ad/jack/src/jackmain/gameflow.cpp"
// The file name is made up (the original's isn't known).
// The game's outer flow: startup, the legal and Sega logos, the intro movies (skippable), the title
// screen and attract movie, the game itself, the save menu, the adventure tally, the credits, and
// the "no controller" / "no memory card" screens. The names are made up, and the unmatched
// functions keep their address names.
// NON-MATCHING: 4 of 18 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <set>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/pad.h"
#include "elem/bent/vecmath.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/configtable.h"
#include "elem/mud/elua.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/resourcemanager.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/font.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/game.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegamemenu.h"
#include "elem/screen.h"
#include "jackmain/titlescreen.h"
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
void* findFont(const char* name, ResourceSet* a);  // a font
void flushImmediate();  // draws the batch
void fn_80169414();
void setClearColor(const Vec4& color, int a);
void fn_8016569C(int a);  // ends the frame
extern Vec4 g_blackF;  // the background color
void setupScreenProjection();
void loadPermanent(const char* name, int wait);  // a permanent file
FileNameSet& alwaysLoadedFiles();  // the permanent files (jackmain/game.cpp)
void checkReset();  // resets the console when the reset button goes up (jackmain/game.cpp)
void createLuaState();
int runScript(lua_State* L, const char* name);
void registerCritterFunctions();  // registers the scripts' character functions
class Options;
void readSettings(Options* o);  // the defaults from the "settings" table
extern Options g_options;
int playMovieLevel(const char* level, int toShell);
void startLevel(const char* level, const char* spot);
int isDiscOK();  // whether the disc is fine
int getGameResult();  // how the game ended
void deleteGame();  // deletes the game
void backToFrontend();  // back to the front end
long long drawGame(float dt);
void showDiscError();  // the disc error messages
int diskGetStatus();  // the disc state
extern void (*g_waitCallback)();  // resets the console
extern void* g_defaultPool;  // elem/mud/ResourceFile.cpp
extern Font* lbl_803BEF24;  // a font


// A movie's scale on the screen
struct MovieScale {
    MovieScale() {}
    MovieScale(float x, float y) : unk0(x), unk4(y) {}
    MovieScale(const MovieScale& o) : unk0(o.unk0), unk4(o.unk4) {}

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// A movie's placement (elem/mud/gamecube/movieplayer.cpp)
struct MovieParams {
    ~MovieParams() {}

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ MovieScale unk8;
    /* 0x10 */ void* mMemory;
};
int fn_8014FBB8(const MovieParams* ctx, const char* name);  // opens a movie
float getMovieWidth(const MovieParams* ctx);  // its width
float getMovieHeight(const MovieParams* ctx);  // its height
void closeMovie(const MovieParams* ctx);  // stops it
bool isMoviePlaying(const MovieParams* ctx);  // whether it is playing
void updateMovie(const MovieParams* ctx);  // shows its next frame

int g_introState = 0;  // the state
SplashScreen* g_splashShown = 0;  // the picture shown
int g_framesWithoutPad = 0;  // frames without a controller
MovieParams* g_movie;
int g_playerPad;
float g_splashTime;  // how long the picture has been shown

FileNameSet lbl_8035A3B0;

inline void formatText(char* buf, const char* fmt, ...);

#include "jackmain/screenpoint.h"

// Draws a string with a font, returning where it ends
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T s) return r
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

// 0x800C9BB4
int fn_800C9BB4()  // plays the movie (any of three buttons skips it); nonzero while it runs
{
    int playing = isMoviePlaying(g_movie);
    if (playing) {
        if (!isDiscOK()) {
            closeMovie(g_movie);
        } else {
            updateMovie(g_movie);
        }
    }
    for (int i = 0; i < 4; i++) {
        PadState* pad = getPad(i);
        if (fn_800C9BB4_inline(pad, 7) || fn_800C9BB4_inline(pad, 8) || fn_800C9BB4_inline(pad, 0)) {
            closeMovie(g_movie);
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
    checkReset();
    for (;;) {
        switch (g_introState) {
        case 0: {
            g_introState = 1;
            FileNameSet& files = alwaysLoadedFiles();
            FileNameSet::iterator it;
            files.clear();
            files.insert(FileName("lua.res"));
            files.insert(FileName("font.res"));
            for (it = files.begin(); it != files.end(); ++it) {
                loadPermanent((*it).mText, 1);
            }
            setPermanentFiles(files, 1);
            createLuaState();
            registerCritterFunctions();
            runScript(g_luaState, "lua/init");
            readSettings(&g_options);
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
            g_introState = pad ? 0x24 : 0x23;
            const char* level = g_gameArgs.mLevel;
            if (level) {
                if (!strncasecmp(level, "movies/scenes/", 14)) {
                    if (playMovieLevel(level, 0)) {
                        g_introState = 0x17;
                    }
                } else {
                    startLevel(level, g_gameArgs.mLocation ? g_gameArgs.mLocation : "startspot");
                    g_introState = 0x17;
                }
            }
            break;
        }
        case 2:
            g_splashShown = new SplashScreen("logos/legal.tif", 0);
            g_introState = 3;
            g_splashTime = 0.0f;
            break;
        case 3: {
            if (diskGetStatus() == 5) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            }
            checkReset();
            g_splashTime += dt;
            TaskManager* t = getTaskManager();
            fn_800C9D00_inline2(t, 1.0f);
            if (g_splashTime < 1.0f) {
                return 0;
            }
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                    g_introState = 0xC;
                    fn_800C9D00_inline();
                    delete g_splashShown;
                    g_splashShown = 0;
                    break;
                }
            }
            if (g_splashTime < 2.0f) {
                return 0;
            }
            fn_800C9D00_inline();
            if (g_splashShown) {
                delete g_splashShown;
                g_splashShown = 0;
            }
            g_introState = 6;
            break;
        }
        case 4:
            g_splashShown = new SplashScreen("logos/sega.tif", 0);
            g_introState = 5;
            g_splashTime = 0.0f;
            break;
        case 5: {
            if (diskGetStatus() == 5) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            }
            checkReset();
            g_splashTime += dt;
            TaskManager* t = getTaskManager();
            t->advance(t->mFrame + 1, 1.0f);
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                    g_introState = 10;
                    fn_800C9D00_inline();
                    delete g_splashShown;
                    g_splashShown = 0;
                    break;
                }
            }
            if (g_splashTime < 2.0f) {
                return 0;
            }
            fn_800C9D00_inline();
            if (g_splashShown) {
                delete g_splashShown;
                g_splashShown = 0;
            }
            g_introState = 10;
            break;
        }
        case 6:
            delete g_splashShown;
            g_splashShown = 0;
            {
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->mMemory = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                g_movie = m;
            }
            if (!fn_8014FBB8(g_movie, "movies/cni") && 5 == diskGetStatus()) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(g_movie);
                float h = s.mHeight / getMovieHeight(g_movie);
                g_movie->unk8 = MovieScale(w, h);
                g_introState = 7;
            }
            break;
        case 7:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete g_movie;
            g_introState = 8;
            g_movie = 0;
            break;
        case 8:
            {
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->mMemory = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                g_movie = m;
            }
            if (!fn_8014FBB8(g_movie, "movies/wb") && 5 == diskGetStatus()) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(g_movie);
                float h = s.mHeight / getMovieHeight(g_movie);
                g_movie->unk8 = MovieScale(w, h);
                g_introState = 9;
            }
            break;
        case 9:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete g_movie;
            g_introState = 4;
            g_movie = 0;
            break;
        case 10:
            {
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->mMemory = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                g_movie = m;
            }
            if (!fn_8014FBB8(g_movie, "movies/adren_jan16") && 5 == diskGetStatus()) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(g_movie);
                float h = s.mHeight / getMovieHeight(g_movie);
                g_movie->unk8 = MovieScale(w, h);
                g_introState = 11;
            }
            break;
        case 11:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete g_movie;
            g_introState = 12;
            g_movie = 0;
            break;
        case 12:
            g_splashShown = new SplashScreen("logos/title_screen.tif", 1);
            g_introState = 13;
            g_splashTime = 0.0f;
            break;
        case 13: {
            g_splashTime += dt;
            g_splashShown->fn_800E0410();
            int i;
            for (i = 0; i < 4; i++) {
                PadState* p = getPad(i);
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                    g_playerPad = i;
                    fn_800C9D00_inline();
                    g_introState = 0x13;
                    delete g_splashShown;
                    break;
                }
            }
            if (i == 4) {
                if (g_splashTime < 15.0f) {
                    return 0;
                }
                delete g_splashShown;
                g_introState = 0x11;
            }
            break;
        }
        case 0xF:
            g_introState = 0x11;
            break;
        case 0x10:
            g_introState = 0x11;
            break;
        case 0x14:
            g_introState = 0x11;
            break;
        case 0x11:
            {
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->mMemory = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                g_movie = m;
            }
            if (!fn_8014FBB8(g_movie, "movies/attract") && 5 == diskGetStatus()) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(g_movie);
                float h = s.mHeight / getMovieHeight(g_movie);
                g_movie->unk8 = MovieScale(w, h);
                g_introState = 0x12;
            }
            break;
        case 0x12:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete g_movie;
            g_introState = 12;
            g_movie = 0;
            break;
        case 0x13:
            backToFrontend();
            g_introState = 0x15;
            break;
        case 0x15:
            g_introState = 0x16;
            break;
        case 0x16:
            startLevel(0, 0);
            g_introState = 0x17;
            break;
        case 0x17:
            if (!isDiscOK()) {
                return 0;
            }
            switch (getGameResult()) {
            case 9:
                deleteGame();
                g_introState = 0x18;
                break;
            case 2:
            case 5:
                deleteGame();
                g_introState = 0x13;
                break;
            case 6:
                g_introState = 0x1A;
                break;
            case 1:
                g_introState = 0x11;
                break;
            case 8:
                g_saveMenu.fn_800C7334(1);
                g_introState = 0x22;
                break;
            case 10:
                g_saveMenu.fn_800C7334(0);
                g_introState = 0x21;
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
            formatText(buf, "Villagers saved: %d/%d\nRelics: %d/%d\n\nStart - Resume Game\n\nSelect - Reset Game",
                        g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedElsewhere, g_pMissionTracker->m_villagersTotal,
                        g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent,
                        g_pMissionTracker->m_relicsTotal);
            g_hud->fn_800E553C(buf);
            fn_8016569C(1);
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
                if (fn_800C9BB4_inline(p, 8)) {
                    backToFrontend();
                    g_introState = 0x17;
                }
                if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 0)) {
                    g_introState = 0x17;
                }
            }
            break;
        }
        case 0x1B:
            g_splashShown = new SplashScreen("advtally/adventure_tally_bg.tif", 0);
            g_introState = 0x1C;
            // fall through
        case 0x1C: {
            TaskManager* t = getTaskManager();
            fn_800C9D00_inline2(t, 1.0f);
            fn_80169414();
            setClearColor(g_blackF, 3);
            setupScreenProjection();
            fn_8014BA38(0, Size2D(1.0f, 1.0f));
            g_splashShown->fn_800E0410();
            fn_8016569C(1);
            for (int i = 0; i < 4; i++) {
                if (fn_800C9BB4_inline(getPad(0), 0)) {
                    g_introState = 0x17;
                    delete g_splashShown;
                    break;
                }
            }
            break;
        }
        case 0x18:
            g_introState = 0x19;
            break;
        case 0x1F:
            {
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->mMemory = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                g_movie = m;
            }
            if (!fn_8014FBB8(g_movie, "movies/vocredits") && 5 == diskGetStatus()) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(g_movie);
                float h = s.mHeight / getMovieHeight(g_movie);
                g_movie->unk8 = MovieScale(w, h);
                g_introState = 0x20;
            }
            break;
        case 0x20:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete g_movie;
            g_introState = 0x1D;
            g_movie = 0;
            break;
        case 0x1D:
            {
                MovieParams* m = new MovieParams;
                m->unk0 = 0.0f;
                m->mMemory = g_defaultPool;
                m->unk4 = 0.0f;
                m->unk8.unk0 = 1.0f;
                m->unk8.unk4 = 1.0f;
                g_movie = m;
            }
            if (!fn_8014FBB8(g_movie, "movies/credits") && 5 == diskGetStatus()) {
                g_waitCallback();
                g_introState = 0x27;
                return 0;
            } else {
                Size2D s = getScreenSize();
                float w = s.mWidth / getMovieWidth(g_movie);
                float h = s.mHeight / getMovieHeight(g_movie);
                g_movie->unk8 = MovieScale(w, h);
                g_introState = 0x1E;
            }
            break;
        case 0x19:
            return 0;
        case 0x1E:
            if (fn_800C9BB4()) {
                return 0;
            }
            fn_800C9D00_inline();
            delete g_movie;
            g_movie = 0;
            startLevel("after_credits", 0);
            g_introState = 0x17;
            break;
        case 0x21: {
            TaskManager* t = getTaskManager();
            t->advance(t->mFrame + 1, 1.0f);
            if (g_saveMenu.fn_800C8E20()) {
                g_saveMenu.close();
                g_introState = 0x17;
            }
            return 0;
        }
        case 0x22: {
            TaskManager* t = getTaskManager();
            t->advance(t->mFrame + 1, 1.0f);
            if (g_saveMenu.fn_800C8E20()) {
                g_saveMenu.close();
                g_introState = 0x1D;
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
            g_introState = pad ? 0x24 : 0x23;
            return 0;
        }
        case 0x24:
            g_introState = 2;
            return 0;
        case 0x25: {
            bool pad = false;
            for (int i = 0; i < 4; i++) {
                PadState* p = getPad(i);
                if (p->mConnected) {
                    pad = true;
                    if (fn_800C9BB4_inline(p, 7) || fn_800C9BB4_inline(p, 8) || fn_800C9BB4_inline(p, 0)) {
                        g_introState = 2;
                        return 0;
                    }
                }
            }
            if (!pad) {
                g_introState = 0x23;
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
                        g_introState = 2;
                        return 0;
                    }
                }
            }
            if (!pad) {
                g_introState = 0x23;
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
    formatText(gcKey.mText, "gc_%s", key);
    const char* t = cfg.getString(gcKey.mText, def.mText);
    if (t) {
        strlcpy(text.mText, t, 0x100);
    } else {
        text.mText[0] = 0;
    }
    float lh = 48.0f;
    Font* font = (Font*)findFont("font/quagmiremedium32", 0);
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
        ScreenPoint at(-font->getTextWidth(line) * 0.5f, y);
        drawText(1.0f, font, at, line);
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
        ScreenPoint at(-font->getTextWidth(line) * 0.5f, y);
        drawText(1.0f, font, at, line);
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
    switch (g_introState) {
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
        if (g_splashShown) {
            g_splashShown->fn_800E0410();
        }
        break;
    case 0x17:
        if (isDiscOK()) {
            r = drawGame(dt);
        } else {
            showDiscError();
        }
        break;
    case 0x21:
    case 0x22:
        g_saveMenu.draw();
        break;
    case 0x23:
        if (++g_framesWithoutPad > 1800) {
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

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline void* findFont(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED88 = 0;
int lbl_803BED8C = 0;
int lbl_803BED90 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
