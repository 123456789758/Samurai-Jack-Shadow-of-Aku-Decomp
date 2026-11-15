#line 2 "c:/ad/jack/src/jackmain/unk_80087C70.cpp"
// The HUD's health and honor bars: four pictures placed by a config table ("back", "healthBar",
// "honorBar", "front"), the bars cut to the current fractions.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/unk_80194800.h"
#include "elem/mud/configtable.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_80087C70.h"

class Class_8013EA5C;

struct Struct_8015DA50_UV {
    float unk0;
    float unk4;
};

void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void fn_8015DA50(float a, const Vec4& color, void* tex, int b, int c);  // sets up 2D drawing
void fn_8015E284(float x, float y, float w, float h);  // draws a rectangle
void fn_8015E730(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1,
                 const float* p2, const Struct_8015DA50_UV& t2, const float* p3,
                 const Struct_8015DA50_UV& t3);  // draws a quad
float fn_800E7840(float x, int origin);  // a HUD x position on the screen
float fn_800E7908(float y, int origin);  // a HUD y position on the screen
inline void fn_8004E8B8(char* buf, const char* fmt, ...);
inline void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture

Struct_80087C70 fn_80087C70(Class_800FBE84& t)
{
    // NON-MATCHING: first draft
    Struct_80087C70 p;
    p.unk0 = (int)t.fn_800FC214("x", 0);
    p.unk4 = (int)t.fn_800FC214("y", 0);
    p.unk8 = (int)t.fn_800FC214("w", 0);
    p.unkC = (int)t.fn_800FC214("h", 0);
    p.unk10 = (int)t.fn_800FC214("len", 0);
    p.unk14 = fn_800625BC(t.fn_800FC2A4("texturename", 0), 0);
    return p;
}

void Class_80088214::fn_80087E38(float t, const Struct_80087C70& p)
{
    // NON-MATCHING: first draft
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    fn_8015DA50(0.0f, c, p.unk14, 0xC0000, 0);
    float u = (p.unk10 * (1.0f - t)) / p.unk8;
    Struct_8015DA50_UV t0;
    Struct_8015DA50_UV t1;
    Struct_8015DA50_UV t2;
    Struct_8015DA50_UV t3;
    t0.unk0 = u;
    t0.unk4 = 0.0f;
    t2.unk0 = 1.0f;
    t2.unk4 = 1.0f;
    t1.unk0 = t2.unk0;
    t1.unk4 = t0.unk4;
    t3.unk0 = t0.unk0;
    t3.unk4 = t2.unk4;
    float p0[2];
    float p1[2];
    float p2[2];
    float p3[2];
    p0[0] = fn_800E7840(p.unk0, unk60);
    p0[1] = fn_800E7908(p.unk4 - p.unkC, unk60);
    p2[0] = fn_800E7840(p.unk8 * (1.0f - u) + p.unk0, unk60);
    p2[1] = fn_800E7908(p.unk4, unk60);
    p1[0] = p2[0];
    p1[1] = p0[1];
    p3[0] = p0[0];
    p3[1] = p2[1];
    fn_8015E730(p0, t0, p1, t1, p2, t2, p3, t3);
}

void Class_80088214::fn_80087F9C(const Struct_80087C70& p)
{
    // NON-MATCHING: first draft (deferred here, not in the original, so the fn_8004E8B8 copy moves too)
    char name[0x108];
    name[0] = 0;
    const int n = (int)ceil(unk84 / (float)unk88 * 15.0f);
    fn_8004E8B8(name, "%s%d.tif", "interface/hud/hud_lights_", n);
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    fn_8015DA50(0.0f, c, fn_800625BC(name, 0), 0xC0000, 0);
    fn_8015E284(fn_800E7840(p.unk0, unk60), fn_800E7908(p.unk4 - p.unkC, unk60), p.unk8, p.unkC);
}

void Class_80088214::fn_800880C0()
{
    // NON-MATCHING: first draft
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    fn_8015DA50(0.0f, c, unk0.unk14, 0xC0000, 0);
    fn_8015E284(fn_800E7840(unk0.unk0, unk60), fn_800E7908(unk0.unk4 - unk0.unkC, unk60), unk0.unk8, unk0.unkC);
    fn_80087E38((unk74 - unk6C) / (unk70 - unk6C), unk18);
    fn_80087E38((unk80 - unk78) / (unk7C - unk78), unk30);
    c = Vec4(1.0f, 1.0f, 1.0f, 1.0f);
    fn_8015DA50(0.0f, c, unk48.unk14, 0xC0000, 0);
    fn_8015E284(fn_800E7840(unk48.unk0, unk60), fn_800E7908(unk48.unk4 - unk48.unkC, unk60), unk48.unk8,
                unk48.unkC);
}

Class_80088214::Class_80088214(Class_800FBE84& t)
{
    // NON-MATCHING: first draft
    {
        Class_800FBE84 s(t, "back");
        unk0 = fn_80087C70(s);
    }
    {
        Class_800FBE84 s(t, "healthBar");
        unk18 = fn_80087C70(s);
    }
    {
        Class_800FBE84 s(t, "honorBar");
        unk30 = fn_80087C70(s);
    }
    {
        Class_800FBE84 s(t, "front");
        unk48 = fn_80087C70(s);
    }
    unk60 = (int)t.fn_800FC214("origin", 0);
    {
        Class_800FBE84 s(t, "healthBar");
        unk64 = (int)s.fn_800FC214("len", 0);
    }
    {
        Class_800FBE84 s(t, "honorBar");
        unk68 = (int)s.fn_800FC214("len", 0);
    }
    unk80 = 0;
    unk6C = 0;
    unk70 = 0;
    unk74 = 0;
    unk78 = 0;
    unk7C = 0;
    fn_8008865C();
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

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
    fn_8015DA50(0.0f, c, p.unk14, 0xC0000, 0);
    fn_8015E284(fn_800E7840(p.unk0, unk60), fn_800E7908(p.unk4 - p.unkC, unk60), p.unk8, p.unkC);
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
    fn_800884B8(unk48);
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

#include "elem/unk_static48.h"
