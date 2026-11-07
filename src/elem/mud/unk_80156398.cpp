#line 2 "c:/ad/jack/src/elem/mud/unk_80156398.cpp"
// Drawing text with a font in 3D: a cursor that moves along the right axis, and down the up axis
// for new lines. All names are placeholders (see CLAUDE.md).
#include <new>
#include <stdarg.h>
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);

extern "C" int fn_801B8818(char* buf, unsigned long size, const char* fmt, va_list args);  // vsnprintf

struct Struct_801564CC {
    Class_800FFE88* unk0;  // font
    Vec unk4;              // the start of the line
    Vec unk10;             // the cursor
    Vec unk1C;             // up (one texel)
    Vec unk28;             // right (one texel)
};

void fn_801568EC(Struct_801564CC& c, int lines);
Vec fn_801569D8(Class_800FFE88* f, const Vec& pos, const Vec& up, const Vec& right, const char* b,
                const char* e);
Vec fn_80156B04(Class_800FFE88* f, const Vec& pos, const Vec& up, const Vec& right, const int* b,
                const int* e);

static inline float fn_80156398_inline(const Vec& a, const Vec& b)
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

// Moves the cursor to column x (to the next line first if it's past it and wrap is set)
void fn_80156398(Struct_801564CC& c, int wrap, float x)
{
    // NON-MATCHING: first draft
    if (wrap) {
        Vec d(c.unk10.unk0 - c.unk4.unk0, c.unk10.unk4 - c.unk4.unk4, c.unk10.unk8 - c.unk4.unk8);
        if (x * c.unk28.fn_80194800_inline2() < fn_80156398_inline(d, c.unk28)) {
            fn_801568EC(c, 1);
        }
    }
    c.unk10.unk0 = c.unk4.unk0 + c.unk28.unk0 * x;
    c.unk10.unk8 = c.unk4.unk8 + c.unk28.unk8 * x;
    c.unk10.unk4 = c.unk4.unk4 + c.unk28.unk4 * x;
}

static inline void fn_801564CC_inline(Struct_801564CC& c)  // new line
{
    Vec d = c.unk1C * (float)(c.unk0->unk4 + c.unk0->unk14);
    c.unk4.unk0 -= d.unk0;
    c.unk4.unk4 -= d.unk4;
    c.unk4.unk8 -= d.unk8;
    c.unk10 = c.unk4;
}

void fn_801564CC(Struct_801564CC& c, const char* s)
{
    // NON-MATCHING: first draft
    for (;;) {
        const char* e = s;
        while (*e && *e != '\n') {
            e++;
        }
        c.unk10 = fn_801569D8(c.unk0, c.unk10, c.unk1C, c.unk28, s, e);
        if (!*e) {
            break;
        }
        s = e + 1;
        fn_801564CC_inline(c);
    }
}

void fn_80156628(Struct_801564CC& c, const int* s)
{
    // NON-MATCHING: first draft
    for (;;) {
        const int* e = s;
        while (*e && *e != '\n') {
            e++;
        }
        c.unk10 = fn_80156B04(c.unk0, c.unk10, c.unk1C, c.unk28, s, e);
        if (!*e) {
            break;
        }
        s = e + 1;
        fn_801564CC_inline(c);
    }
}

void fn_8015677C(Struct_801564CC& c, const char* fmt, ...)
{
    // NON-MATCHING: first draft
    va_list args;
    va_list args2;
    va_start(args, fmt);
    va_start(args2, fmt);
    char buf[256];
    if (fn_801B8818(buf, sizeof(buf), fmt, args) < 0) {
        char* p;
        unsigned long size = 0x200;
        for (;;) {
            p = new char[size];
            if (fn_801B8818(p, size, fmt, args2) >= 0) {
                break;
            }
            size *= 2;
            delete p;
        }
        fn_801564CC(c, p);
        delete p;
    } else {
        fn_801564CC(c, buf);
    }
}

void fn_801568EC(Struct_801564CC& c, int lines)
{
    // NON-MATCHING: first draft
    float h = (float)(c.unk0->unk4 + c.unk0->unk14);
    float n = (float)lines;
    c.unk4.unk0 -= c.unk1C.unk0 * h * n;
    c.unk4.unk4 -= c.unk1C.unk4 * h * n;
    c.unk4.unk8 -= c.unk1C.unk8 * h * n;
    c.unk10 = c.unk4;
}

Vec fn_801569D8(Class_800FFE88* f, const Vec& pos, const Vec& up, const Vec& right, const char* b,
                const char* e)
{
    // NON-MATCHING: first draft
    Vec p(pos.unk0, pos.unk4, pos.unk8);
    while (b != e) {
        const Struct_80100058& g = f->fn_80100324(*b++);
        fn_80100058(g, p, up, right);
        Vec d = right * (float)g.unk18;
        p.unk0 += d.unk0;
        p.unk4 += d.unk4;
        p.unk8 += d.unk8;
    }
    return p;
}

Vec fn_80156B04(Class_800FFE88* f, const Vec& pos, const Vec& up, const Vec& right, const int* b,
                const int* e)
{
    // NON-MATCHING: first draft
    Vec p(pos.unk0, pos.unk4, pos.unk8);
    while (b != e) {
        const Struct_80100058& g = f->fn_80100350(*b++);
        fn_80100058(g, p, up, right);
        Vec d = right * (float)g.unk18;
        p.unk0 += d.unk0;
        p.unk4 += d.unk4;
        p.unk8 += d.unk8;
    }
    return p;
}
