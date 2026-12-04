#line 2 "c:/ad/jack/src/jackmain/hudmeters.cpp"
// The file name is made up (the original's isn't known).
// The HUD's health and honor bars: four pictures placed by a config table ("back", "healthBar",
// "honorBar", "front"), the bars cut to the current fractions. The names are made up, and the
// unmatched functions keep their address names.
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

void* findResource(const char* name, unsigned long tag, ResourceSet* a);
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int c);  // sets up 2D drawing
void addRect(float x, float y, float w, float h);  // draws a rectangle
void addQuad2D(const float* p0, const TexCoordPair& t0, const float* p1, const TexCoordPair& t1,
                 const float* p2, const TexCoordPair& t2, const float* p3,
                 const TexCoordPair& t3);  // draws a quad
float hudX(float x, int origin);  // a HUD x position on the screen
float hudY(float y, int origin);  // a HUD y position on the screen
inline void formatFilePath(char* buf, const char* fmt, ...);
inline void* findTexture(const char* name, ResourceSet* a);  // a texture

// 0x80087C70
HudPicture fn_80087C70(ConfigTable& table) return p
{
    // the GNU named return value: the fields are written into the caller's result
    p.mX = table.getInt("x", 0);
    p.mY = table.getInt("y", 0);
    p.mWidth = table.getInt("w", 0);
    p.mHeight = table.getInt("h", 0);
    p.mBarLength = table.getInt("len", 0);
    p.mTexture = findTexture(table.getString("texturename", 0), 0);
}

void HudMeters::fn_80087E38(float t, const HudPicture& p)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 70 of 93 instructions differ
    // (ours has 4 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), p.mTexture, 0.0f, 0xC0000, 0);
    float u = (p.mBarLength * (1.0f - t)) / p.mWidth;
    TexCoordPair t0(u, 0.0f);
    TexCoordPair t2(1.0f, 1.0f);
    float p0[2];
    float p2[2];
    p0[0] = hudX(p.mX, mOrigin);
    p0[1] = hudY(p.mY - p.mHeight, mOrigin);
    p2[0] = hudX(p.mWidth * (1.0f - u) + p.mX, mOrigin);
    p2[1] = hudY(p.mY, mOrigin);
    float p1[2];
    p1[0] = p2[0];
    p1[1] = p0[1];
    TexCoordPair t1(t2.mU, t0.mV);
    float p3[2];
    p3[0] = p0[0];
    p3[1] = p2[1];
    TexCoordPair t3(t0.mU, t2.mV);
    addQuad2D(p0, t0, p1, t1, p2, t2, p3, t3);
}

void HudMeters::fn_80087F9C(const HudPicture& p)
{
    // NON-MATCHING: deferred here, not in the original, so the formatFilePath copy moves too; the
    // original's stack frame is 0x10 bytes larger; 19 of 73 instructions differ (ours has 1 fewer),
    // starting before the call to ceil.
    char name[0x108];
    name[0] = 0;
    const int n = (int)ceil(unk84 / (float)unk88 * 15.0f);
    formatFilePath(name, "%s%d.tif", "interface/hud/hud_lights_", n);
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    setImmediateMaterial(c, findTexture(name, 0), 0.0f, 0xC0000, 0);
    addRect(hudX(p.mX, mOrigin), hudY(p.mY - p.mHeight, mOrigin), p.mWidth, p.mHeight);
}

// White, by value: filled frame-relative at the frame base, its address kept in a register
static inline Vec4 fn_800880C0_inline()
{
    return Vec4(1.0f, 1.0f, 1.0f, 1.0f);
}

void HudMeters::fn_800880C0()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 85 instructions differ
    // (ours has 2 fewer), starting before the call to setImmediateMaterial.
    setImmediateMaterial(fn_800880C0_inline(), mBack.mTexture, 0.0f, 0xC0000, 0);
    addRect(hudX(mBack.mX, mOrigin), hudY(mBack.mY - mBack.mHeight, mOrigin), mBack.mWidth, mBack.mHeight);
    fn_80087E38((mHealth - mHealthMin) / (mHealthMax - mHealthMin), mHealthBar);
    fn_80087E38((mHonor - mHonorMin) / (mHonorMax - mHonorMin), mHonorBar);
    setImmediateMaterial(fn_800880C0_inline(), mFront.mTexture, 0.0f, 0xC0000, 0);
    addRect(hudX(mFront.mX, mOrigin), hudY(mFront.mY - mFront.mHeight, mOrigin), mFront.mWidth,
                mFront.mHeight);
}

// The sub-tables are locals of inline helpers: each keeps its own slot in the original's frame
// (an inlined function's frame is held until the constructor ends). NON-MATCHING: the original
// keeps their addresses in saved registers, as for temporaries of the member initializers, but
// fn_80087C70 takes a non-const reference, which a temporary can't bind to.
static inline HudPicture fn_80088214_inline(ConfigTable& t, const char* name)
{
    ConfigTable s(t, name);
    return fn_80087C70(s);
}

static inline int fn_80088214_inline2(ConfigTable& t, const char* name)
{
    ConfigTable s(t, name);
    return s.getInt("len", 0);
}

HudMeters::HudMeters(ConfigTable& t)
    : mBack(fn_80088214_inline(t, "back")), mHealthBar(fn_80088214_inline(t, "healthBar")),
      mHonorBar(fn_80088214_inline(t, "honorBar")), mFront(fn_80088214_inline(t, "front")),
      mOrigin(t.getInt("origin", 0)), mHealthLength(fn_80088214_inline2(t, "healthBar")),
      mHonorLength(fn_80088214_inline2(t, "honorBar"))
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
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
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
    fn_800880C0();
}

void HudMeters::fn_8008868C()
{
    // NON-MATCHING: ours has an extra `addi r3, r1, 0x8`; ours has an extra `stfs f0, 0x14(r1)`
    // near the call to setImmediateMaterial.
    drawPicture(mFront);
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
