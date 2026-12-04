#ifndef JACKMAIN_TITLESCREEN_H
#define JACKMAIN_TITLESCREEN_H
// The file name is made up (the original's isn't known).
// A full-screen picture (jackmain/titlescreen.cpp): the legal, Sega and title screens of
// jackmain/gameflow.cpp, with the start screen music and optionally a glowing "press start".
// The names are made up, and the unmatched functions keep their address names.

class ScreenPicture;

class SplashScreen {
public:
    SplashScreen(const char* name, int a);
    ~SplashScreen();
    void fn_800E0410();  // draws it

    /* 0x00 */ ScreenPicture* mPicture;
    /* 0x04 */ void* mPressStart;  // "press start"
    /* 0x08 */ void* mGlow;
    /* 0x0C */ int mShowPressStart;  // it shows "press start"
    /* 0x10 */ float mRect;  // its rectangle
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ int mGlowFrame;
    /* 0x24 */ int mGlowPeriod;  // in frames
    /* 0x28 */ float mGlowAlpha;
};

#endif
