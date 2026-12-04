#line 2 "c:/ad/jack/src/jackmain/unk_80087C70.cpp"
// The HUD's health and honor bars: four pictures placed by a config table ("back", "healthBar",
// "honorBar", "front"), the bars cut to the current fractions.
// All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/unk_80194800.h"
#include "elem/mud/configtable.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_80087C70.h"

class ResourceSet;

#include "elem/mud/material.h"  // TexCoordPair

void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int c);  // sets up 2D drawing
void addRect(float x, float y, float w, float h);  // draws a rectangle
void addQuad2D(const float* p0, const TexCoordPair& t0, const float* p1, const TexCoordPair& t1,
                 const float* p2, const TexCoordPair& t2, const float* p3,
                 const TexCoordPair& t3);  // draws a quad
float fn_800E7840(float x, int origin);  // a HUD x position on the screen
float fn_800E7908(float y, int origin);  // a HUD y position on the screen
inline void fn_8004E8B8(char* buf, const char* fmt, ...);
inline void* fn_800625BC(const char* name, ResourceSet* a);  // a texture

Struct_80087C70 fn_80087C70(ConfigTable& t) return p
{
    // the GNU named return value: the fields are written into the caller's result
    p.unk0 = t.getInt("x", 0);
    p.unk4 = t.getInt("y", 0);
    p.unk8 = t.getInt("w", 0);
    p.unkC = t.getInt("h", 0);
    p.unk10 = t.getInt("len", 0);
    p.unk14 = fn_800625BC(t.getString("texturename", 0), 0);
}

void Class_80088214::fn_80087E38(float t, const Struct_80087C70& p)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 70 of 93 instructions differ
    // (ours has 4 more), starting before the call to setImmediateMaterial.
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), p.unk14, 0.0f, 0xC0000, 0);
    float u = (p.unk10 * (1.0f - t)) / p.unk8;
    TexCoordPair t0(u, 0.0f);
    TexCoordPair t2(1.0f, 1.0f);
    float p0[2];
    float p2[2];
    p0[0] = fn_800E7840(p.unk0, unk60);
    p0[1] = fn_800E7908(p.unk4 - p.unkC, unk60);
    p2[0] = fn_800E7840(p.unk8 * (1.0f - u) + p.unk0, unk60);
    p2[1] = fn_800E7908(p.unk4, unk60);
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

void Class_80088214::fn_80087F9C(const Struct_80087C70& p)
{
    // NON-MATCHING: deferred here, not in the original, so the fn_8004E8B8 copy moves too; the
    // original's stack frame is 0x10 bytes larger; 19 of 73 instructions differ (ours has 1 fewer),
    // starting before the call to ceil.
    char name[0x108];
    name[0] = 0;
    const int n = (int)ceil(unk84 / (float)unk88 * 15.0f);
    fn_8004E8B8(name, "%s%d.tif", "interface/hud/hud_lights_", n);
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    setImmediateMaterial(c, fn_800625BC(name, 0), 0.0f, 0xC0000, 0);
    addRect(fn_800E7840(p.unk0, unk60), fn_800E7908(p.unk4 - p.unkC, unk60), p.unk8, p.unkC);
}

// White, by value: filled frame-relative at the frame base, its address kept in a register
static inline Vec4 fn_800880C0_inline()
{
    return Vec4(1.0f, 1.0f, 1.0f, 1.0f);
}

void Class_80088214::fn_800880C0()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 85 instructions differ
    // (ours has 2 fewer), starting before the call to setImmediateMaterial.
    setImmediateMaterial(fn_800880C0_inline(), unk0.unk14, 0.0f, 0xC0000, 0);
    addRect(fn_800E7840(unk0.unk0, unk60), fn_800E7908(unk0.unk4 - unk0.unkC, unk60), unk0.unk8, unk0.unkC);
    fn_80087E38((unk74 - unk6C) / (unk70 - unk6C), unk18);
    fn_80087E38((unk80 - unk78) / (unk7C - unk78), unk30);
    setImmediateMaterial(fn_800880C0_inline(), unk48.unk14, 0.0f, 0xC0000, 0);
    addRect(fn_800E7840(unk48.unk0, unk60), fn_800E7908(unk48.unk4 - unk48.unkC, unk60), unk48.unk8,
                unk48.unkC);
}

// The sub-tables are locals of inline helpers: each keeps its own slot in the original's frame
// (an inlined function's frame is held until the constructor ends). NON-MATCHING: the original
// keeps their addresses in saved registers, as for temporaries of the member initializers, but
// fn_80087C70 takes a non-const reference, which a temporary can't bind to.
static inline Struct_80087C70 fn_80088214_inline(ConfigTable& t, const char* name)
{
    ConfigTable s(t, name);
    return fn_80087C70(s);
}

static inline int fn_80088214_inline2(ConfigTable& t, const char* name)
{
    ConfigTable s(t, name);
    return s.getInt("len", 0);
}

Class_80088214::Class_80088214(ConfigTable& t)
    : unk0(fn_80088214_inline(t, "back")), unk18(fn_80088214_inline(t, "healthBar")),
      unk30(fn_80088214_inline(t, "honorBar")), unk48(fn_80088214_inline(t, "front")),
      unk60(t.getInt("origin", 0)), unk64(fn_80088214_inline2(t, "healthBar")),
      unk68(fn_80088214_inline2(t, "honorBar"))
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 91 of 127 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_800FBE84RC14Class_800FBE84PCc.
    unk6C = 0;
    unk70 = 0;
    unk74 = 0;
    unk78 = 0;
    unk7C = 0;
    unk80 = 0;
    fn_8008865C();
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

Struct_80087C70& Struct_80087C70::fn_80088494()
{
    unk0 = 0.0f;
    unk4 = 0.0f;
    unk8 = 0.0f;
    unkC = 0.0f;
    unk10 = 0.0f;
    return *this;
}

void Class_80088214::fn_800884B8(const Struct_80087C70& p)
{
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    setImmediateMaterial(c, p.unk14, 0.0f, 0xC0000, 0);
    addRect(fn_800E7840(p.unk0, unk60), fn_800E7908(p.unk4 - p.unkC, unk60), p.unk8, p.unkC);
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

Class_80088214::~Class_80088214()
{
    fn_80088660();
}

void Class_80088214::fn_8008865C()
{
}

void Class_80088214::fn_80088660()
{
}

int Class_80088214::fn_80088664()
{
    return 1;
}

void Class_80088214::fn_8008866C()
{
    fn_800880C0();
}

void Class_80088214::fn_8008868C()
{
    // NON-MATCHING: ours has an extra `addi r3, r1, 0x8`; ours has an extra `stfs f0, 0x14(r1)`
    // near the call to setImmediateMaterial.
    fn_800884B8(unk48);
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
