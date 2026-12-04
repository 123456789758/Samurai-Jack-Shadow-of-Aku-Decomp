#ifndef JACKMAIN_HUDMETERS_H
#define JACKMAIN_HUDMETERS_H
// The file name is made up (the original's isn't known).
// The HUD's health and honor meters (jackmain/hudmeters.cpp), made by the HUD of jackmain/ui.h.
// The names are made up, and the unmatched functions keep their address names.
#include "elem/mud/configtable.h"

// A picture of the HUD
struct HudPicture {
    HudPicture& clear();

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mWidth;
    /* 0x0C */ float mHeight;
    /* 0x10 */ float mBarLength;
    /* 0x14 */ void* mTexture;
};

class HudMeters {
public:
    HudMeters(ConfigTable& t);
    virtual ~HudMeters();
    void fn_80087E38(float t, const HudPicture& p);  // draws a bar, t full
    void fn_80087F9C(const HudPicture& p);  // draws the lights
    void fn_800880C0();  // draws it
    void drawPicture(const HudPicture& p);
    void fn_8008865C();
    void fn_80088660();
    int fn_80088664();
    void fn_8008866C();
    void fn_8008868C();  // draws the front

    /* 0x00 */ HudPicture mBack;
    /* 0x18 */ HudPicture mHealthBar;
    /* 0x30 */ HudPicture mHonorBar;
    /* 0x48 */ HudPicture mFront;
    /* 0x60 */ int mOrigin;
    /* 0x64 */ int mHealthLength;  // health bar length
    /* 0x68 */ int mHonorLength;  // honor bar length
    /* 0x6C */ float mHealthMin;  // health: least
    /* 0x70 */ float mHealthMax;  // most
    /* 0x74 */ float mHealth;  // current
    /* 0x78 */ float mHonorMin;  // honor: least
    /* 0x7C */ float mHonorMax;  // most
    /* 0x80 */ float mHonor;  // current
    /* 0x84 */ float unk84;
    /* 0x88 */ int unk88;
};

#endif
