#line 2 "c:/ad/jack/src/game/screenpicture.cpp"
// The file name is made up (the original's isn't known).
// The screen pictures (game/screenpicture.h). The names are made up, and the unmatched functions
// keep their address names.
// NON-MATCHING: 1 of 22 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <list>
#include <math.h>
#include "elem/mud/configtable.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "elem/screen.h"
#include "game/screenpicture.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
inline void* findTexture(const char* name, ResourceSet* a);  // a texture (defined at the end)

std::list<ScreenPicture*> g_screenPictures;

// 0x800E7CD8
void ScreenPicture::moveToPoint(float x, float y, ScreenPoint& point)
{
    moveTo(point.unk0, point.unk4);
}

// 0x800E7D00
ScreenPicture::ScreenPicture(float x, float y, float width, float height, const char* name, int arg)
{
    mX = x;
    mY = y;
    mWidth = width;
    mHeight = height;
    mOrigin = arg;
    mCentre = 0.0f;
    unk1C = 0.0f;
    mTexture = findTexture(name, 0);
    mListPos = g_screenPictures.end();
    show();
}

// 0x800E7D80
ScreenPicture::~ScreenPicture()
{
    hide();
}

// 0x800E7DCC
int ScreenPicture::isShown()
{
    return mListPos != g_screenPictures.end();
}

// 0x800E7DF8
void ScreenPicture::setTexture(const char* name)
{
    mTexture = findTexture(name, 0);
}

// 0x800E7E30
void ScreenPicture::moveTo(float x, float y)
{
    mX = x;
    mY = y;
}

// 0x800E7E3C
void ScreenPicture::setCentre(float x, float y)
{
    mCentre = x;
    unk1C = y;
}

// 0x800E7E48
void ScreenPicture::resize(float width, float height)
{
    mWidth = width;
    mHeight = height;
}

// 0x800E7E54
void ScreenPicture::draw()
{
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTexture, 0.0f, 0xC0000, 0);
    addRect(hudX(mX - mCentre, mOrigin), hudY(mY - unk1C, mOrigin), mWidth, mHeight);
}

// 0x800E7480
ScreenPicture::ScreenPicture(ConfigTable& table)
{
    mX = table.getInt("x", 0);
    mY = table.getInt("y", 0);
    mWidth = table.getInt("w", 0);
    mHeight = table.getInt("h", 0);
    mCentre = 0;
    unk1C = 0;
    mOrigin = table.getInt("origin", 0);
    mTexture = findTexture(table.getString("texturename", 0), 0);
    mListPos = g_screenPictures.end();
    show();
}

// 0x800E7654
void ScreenPicture::show()
{
    if (mListPos == g_screenPictures.end()) {
        g_screenPictures.push_back(this);
        mListPos = g_screenPictures.end();
        --mListPos;
    }
}

// 0x800E76D4
void ScreenPicture::hide()
{
    if (mListPos != g_screenPictures.end()) {
        g_screenPictures.erase(mListPos);
        mListPos = g_screenPictures.end();
    }
}

void fn_800E7750()
{
    // NON-MATCHING: sched1's interblock scheduling moves the inlined draw's argument setups
    // (r3, r5, r6) from the loop body into the loop test block; the original keeps them in the
    // body. The loop is a haifa region here (74 insns and notes, the limit is 100); in the
    // original it apparently wasn't, and its body's insn order differs slightly as well (with
    // -fno-sched-interblock ours sets r3 first), so its inline structure was different.
    std::list<ScreenPicture*>::iterator it;
    for (it = g_screenPictures.begin(); it != g_screenPictures.end(); ++it) {
        (*it)->draw();
    }
}

// 0x800E7840
float hudX(float x, int origin)
{
    Size2D size = getScreenSize();
    switch ((unsigned int)(origin & 0xF)) {
    case 1:
        return x + (int)floor(size.mWidth * -0.49f + 0.5);
    case 0:
    default:
        return x;
    case 2:
        return x + (int)floor(size.mWidth * 0.49f + 0.5);
    }
}

// 0x800E7908
float hudY(float y, int origin)
{
    Size2D size = getScreenSize();
    switch ((unsigned int)(origin & 0xF0)) {
    case 0x10:
        return y + (int)floor(size.mHeight * -0.49f + 0.5);
    case 0:
    default:
        return y;
    case 0x20:
        return y + (int)floor(size.mHeight * 0.49f + 0.5);
    }
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

#include "elem/unk_static88.h"
