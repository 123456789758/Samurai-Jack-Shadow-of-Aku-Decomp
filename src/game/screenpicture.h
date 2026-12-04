#ifndef GAME_SCREENPICTURE_H
#define GAME_SCREENPICTURE_H
// The file name is made up (the original's isn't known).
// A screen picture (game/screenpicture.cpp): a texture drawn in a rectangle placed relative to a
// screen edge (its origin), kept in a list that fn_800E7750 draws. The names are made up, and the
// unmatched functions keep their address names.
#include <list>
#include "elem/bent/vecmath.h"
#include "jackmain/screenpoint.h"

class ResourceSet;
class ConfigTable;
class ScreenPicture;

float hudX(float x, int origin);  // a HUD x position on the screen
float hudY(float y, int origin);  // a HUD y position on the screen

extern std::list<ScreenPicture*> g_screenPictures;  // the pictures shown

class ScreenPicture {
public:
    void moveToPoint(float x, float y, ScreenPoint& p);  // moves it to p (x and y unused)
    ScreenPicture(float x, float y, float w, float h, const char* name, int a);
    virtual ~ScreenPicture();
    int isShown();
    void setTexture(const char* name);  // shows another texture
    void moveTo(float x, float y);  // moves it
    void setCentre(float x, float y);
    void resize(float w, float h);  // resizes it
    void draw();
    ScreenPicture(ConfigTable& t);  // from a config table
    void show();
    void hide();  // hides it

    /* 0x00 */ void* mTexture;
    std::list<ScreenPicture*>::iterator mListPos;  // where it is in the list
    /* 0x08 */ float mX;
    /* 0x0C */ float mY;
    /* 0x10 */ float mWidth;
    /* 0x14 */ float mHeight;
    /* 0x18 */ float mCentre;
    /* 0x1C */ float unk1C;
    /* 0x20 */ int mOrigin;  // 1 left, 2 right (low bits); 0x10 bottom, 0x20 top
};

// A bigger picture (0x38 bytes): a picture and its size, without a vtable of its own
// (jackmain/ui.cpp's icons)
struct ScreenIcon {
    ScreenIcon(float x, float y, float w, float h, const char* name, int a) : mPicture(x, y, w, h, name, a)
    {
        unk28 = w;
        unk2C = h;
        unk30 = 0;
        unk34 = 0.0f;
    }

    /* 0x00 */ ScreenPicture mPicture;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ int unk30;
    /* 0x34 */ float unk34;
};

void fn_800E7750();  // draws them

#endif
