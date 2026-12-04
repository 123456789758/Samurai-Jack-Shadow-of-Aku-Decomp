#line 2 "c:/ad/jack/src/jackmain/hudmeters.cpp"
// The file name is made up (the original's isn't known).
// The HUD's health and honor bars: four pictures placed by a config table ("back", "healthBar",
// "honorBar", "front"), the bars cut to the current fractions. The names are made up; the functions
// whose purpose is unknown keep their address names.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/vecmath.h"
#include "elem/mud/configtable.h"
#include "elem/twig/restype.h"
#include "jackmain/hudmeters.h"

class ResourceSet;

#include "elem/mud/material.h"  // TexCoordPair

void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // sets up 2D drawing
void addRect(float left, float top, float width, float height);  // draws a rectangle
void addQuad2D(const float* point0, const TexCoordPair& uv0, const float* point1, const TexCoordPair& uv1,
                 const float* point2, const TexCoordPair& uv2, const float* point3,
                 const TexCoordPair& uv3);  // draws a quad
float hudX(float posX, int origin);  // a HUD x position on the screen
float hudY(float posY, int origin);  // a HUD y position on the screen
inline void formatFilePath(char* buf, const char* fmt, ...);
inline void* findTexture(const char* name, ResourceSet* set);  // a texture

// 0x80087C70
HudPicture readPicture(ConfigTable& table) NAMED_RETURN(p)
{
    NAMED_RETURN_DECL(HudPicture, p)
    // the GNU named return value: the fields are written into the caller's result
    p.mX = table.getInt("x", 0);
    p.mY = table.getInt("y", 0);
    p.mWidth = table.getInt("w", 0);
    p.mHeight = table.getInt("h", 0);
    p.mBarLength = table.getInt("len", 0);
    p.mTexture = findTexture(table.getString("texturename", 0), 0);
    NAMED_RETURN_END(p)
}

// 0x80087E38
void HudMeters::drawBar(float fill, const HudPicture& picture)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 70 of 93 instructions differ
    // (ours has 4 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), picture.mTexture, 0.0f, 0xC0000, 0);
    float uStart = (picture.mBarLength * (1.0f - fill)) / picture.mWidth;
    TexCoordPair uv0(uStart, 0.0f);
    TexCoordPair uv2(1.0f, 1.0f);
    float corner0[2];
    float corner2[2];
    corner0[0] = hudX(picture.mX, mOrigin);
    corner0[1] = hudY(picture.mY - picture.mHeight, mOrigin);
    corner2[0] = hudX(picture.mWidth * (1.0f - uStart) + picture.mX, mOrigin);
    corner2[1] = hudY(picture.mY, mOrigin);
    float corner1[2];
    corner1[0] = corner2[0];
    corner1[1] = corner0[1];
    TexCoordPair uv1(uv2.mU, uv0.mV);
    float corner3[2];
    corner3[0] = corner0[0];
    corner3[1] = corner2[1];
    TexCoordPair uv3(uv0.mU, uv2.mV);
    addQuad2D(corner0, uv0, corner1, uv1, corner2, uv2, corner3, uv3);
}

// 0x80087F9C
void HudMeters::drawLights(const HudPicture& picture)
{
    // NON-MATCHING: deferred here, not in the original, so the formatFilePath copy moves too; the
    // original's stack frame is 0x10 bytes larger; 19 of 73 instructions differ (ours has 1 fewer),
    // starting before the call to ceil.
    char name[0x108];
    name[0] = 0;
    const int lights = (int)ceil(mLightLevel / (float)mLightMax * 15.0f);
    formatFilePath(name, "%s%d.tif", "interface/hud/hud_lights_", lights);
    Vec4 white(1.0f, 1.0f, 1.0f, 1.0f);
    setImmediateMaterial(white, findTexture(name, 0), 0.0f, 0xC0000, 0);
    addRect(hudX(picture.mX, mOrigin), hudY(picture.mY - picture.mHeight, mOrigin), picture.mWidth, picture.mHeight);
}

// White, by value: filled frame-relative at the frame base, its address kept in a register
static inline Vec4 white()
{
    return Vec4(1.0f, 1.0f, 1.0f, 1.0f);
}

// 0x800880C0
void HudMeters::drawMeters()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 85 instructions differ
    // (ours has 2 fewer), starting before the call to setImmediateMaterial.
    setImmediateMaterial(white(), mBack.mTexture, 0.0f, 0xC0000, 0);
    addRect(hudX(mBack.mX, mOrigin), hudY(mBack.mY - mBack.mHeight, mOrigin), mBack.mWidth, mBack.mHeight);
    drawBar((mHealth - mHealthMin) / (mHealthMax - mHealthMin), mHealthBar);
    drawBar((mHonor - mHonorMin) / (mHonorMax - mHonorMin), mHonorBar);
    setImmediateMaterial(white(), mFront.mTexture, 0.0f, 0xC0000, 0);
    addRect(hudX(mFront.mX, mOrigin), hudY(mFront.mY - mFront.mHeight, mOrigin), mFront.mWidth,
                mFront.mHeight);
}

// The sub-tables are locals of inline helpers: each keeps its own slot in the original's frame
// (an inlined function's frame is held until the constructor ends). NON-MATCHING: the original
// keeps their addresses in saved registers, as for temporaries of the member initializers, but
// readPicture takes a non-const reference, which a temporary can't bind to.
static inline HudPicture readPictureNamed(ConfigTable& table, const char* name)
{
    ConfigTable sub(table, name);
    return readPicture(sub);
}

static inline int readBarLength(ConfigTable& table, const char* name)
{
    ConfigTable sub(table, name);
    return sub.getInt("len", 0);
}

// 0x80088214
HudMeters::HudMeters(ConfigTable& table)
    : mBack(readPictureNamed(table, "back")), mHealthBar(readPictureNamed(table, "healthBar")),
      mHonorBar(readPictureNamed(table, "honorBar")), mFront(readPictureNamed(table, "front")),
      mOrigin(table.getInt("origin", 0)), mHealthLength(readBarLength(table, "healthBar")),
      mHonorLength(readBarLength(table, "honorBar"))
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 91 of 127 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_800FBE84RC14Class_800FBE84PCc.
    mHealthMin = 0;
    mHealthMax = 0;
    mHealth = 0;
    mHonorMin = 0;
    mHonorMax = 0;
    mHonor = 0;
    fn_8008865C();
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

// 0x80088494
HudPicture& HudPicture::clear()
{
    mX = 0.0f;
    mY = 0.0f;
    mWidth = 0.0f;
    mHeight = 0.0f;
    mBarLength = 0.0f;
    return *this;
}

// 0x800884B8
void HudMeters::drawPicture(const HudPicture& picture)
{
    Vec4 color(1.0f, 1.0f, 1.0f, 1.0f);
    setImmediateMaterial(color, picture.mTexture, 0.0f, 0xC0000, 0);
    addRect(hudX(picture.mX, mOrigin), hudY(picture.mY - picture.mHeight, mOrigin), picture.mWidth, picture.mHeight);
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
    buf[0x103] = 0;
}

// 0x80088610
HudMeters::~HudMeters()
{
    fn_80088660();
}

// 0x8008865C
void HudMeters::fn_8008865C()
{
}

// 0x80088660
void HudMeters::fn_80088660()
{
}

// 0x80088664
int HudMeters::fn_80088664()
{
    return 1;
}

// 0x8008866C
void HudMeters::fn_8008866C()
{
    drawMeters();
}

// 0x8008868C
void HudMeters::drawFront()
{
    // NON-MATCHING: ours has an extra `addi r3, r1, 0x8`; ours has an extra `stfs f0, 0x14(r1)`
    // near the call to setImmediateMaterial.
    drawPicture(mFront);
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
