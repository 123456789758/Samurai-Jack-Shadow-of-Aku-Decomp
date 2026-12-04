#line 2 "c:/ad/jack/src/jackmain/titlescreen.cpp"
// The file name is made up (the original's isn't known).
// A full-screen picture (jackmain/titlescreen.h). The names are made up, and the unmatched
// functions keep their address names.
// NON-MATCHING (unit): every function matches; the unit still needs a link check (trylink.py)
// before it can be marked Matching.
#include "elem/macros.h"
#include <new>
#include <set>
#include "elem/bent/vecmath.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "game/screenpicture.h"
#include "jackmain/titlescreen.h"
#include "elem/screen.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

class ResourceSet;
void* findTexture(const char* name, ResourceSet* a);  // a texture by name (jackmain/cardmenu.cpp)
void waitForFiles();  // waits for the files to load (jackmain/game.cpp)
int fn_801463C0(const char* name);  // plays a music stream (elem/streamedmusic.cpp)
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
struct TextureSize {
    /* 0x00 */ char unk0[0xC];
    /* 0x0C */ unsigned short mWidth;
    /* 0x0E */ unsigned short mHeight;
};

// 0x800E0204
SplashScreen::SplashScreen(const char* name, int arg)
{
    FileNameSet files;
    files.insert(FileName("front/logos.res"));
    setPermanentFiles(files, 0);
    mShowPressStart = arg;
    waitForFiles();
    Size2D size = getScreenSize();
    mPicture = new ScreenPicture(0.0f, 0.0f, size.mWidth, size.mHeight, name, 0x11);
    if (mShowPressStart) {
        mGlowFrame = 0;
        mGlowPeriod = 70;
        mPressStart = findTexture("logos/press_start.tif", 0);
        mGlow = findTexture("logos/press_start_glow.tif", 0);
        mRect = -270.0f;
        unk14 = -170.0f;
        unk18 = ((TextureSize*)mPressStart)->mWidth;
        unk1C = ((TextureSize*)mPressStart)->mHeight;
    }
    fn_801463C0("music/start_screen");
    playMusic(0.0f);
    setMusicBalance(0.0f, 0.0f);
}

// 0x800E0410
void SplashScreen::fn_800E0410()
{
    fn_80169414();
    setClearColor(g_blackF, 3);
    setupScreenProjection();
    fn_8014BA38(0, Size2D(1.0f, 1.0f));
    fn_800E7750();
    if (mShowPressStart) {
        mGlowAlpha = (float)mGlowFrame / ((float)mGlowPeriod * 0.5f);
        if (mGlowAlpha > 1.0f) {
            mGlowAlpha = 2.0f - mGlowAlpha;
        }
        mGlowFrame = (mGlowFrame + 1) % mGlowPeriod;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mPressStart, 0.0f, 0xC0000, 0);
        addRect(mRect, unk14, unk18, unk1C);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, mGlowAlpha), mGlow, 0.0f, 0xC0000, 0);
        addRect(mRect, unk14, unk18, unk1C);
    }
    flushImmediate();
    fn_8016569C(1);
}

// 0x800E0D74
SplashScreen::~SplashScreen()
{
    delete mPicture;
    fn_80169674();
    stopMusic(0.25f);
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE60 = 0;
int lbl_803BEE64 = 0;
int lbl_803BEE68 = 0;

#include "elem/unk_static88.h"
