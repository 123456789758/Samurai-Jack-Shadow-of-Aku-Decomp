#line 2 "c:/ad/jack/src/jackmain/unk_8009247C.cpp"
// The menus: a menu of up to 20 pages, each a titled list of items, and an animated picture item.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/configtable.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_8009247C.h"

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void fn_8015DA50(float a, const Vec4& color, void* tex, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a textured rectangle
void fn_8015E3B8();  // draws the batch

inline void fn_8006211C(char* buf, const char* fmt, ...);
inline void fn_8006523C(char* buf, const char* fmt, ...);
inline void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture

extern Class_800FFE88* g_font;  // jackmain/frontend.cpp
extern void* lbl_803BFC18;  // the selection's texture (jackmain/frontend.cpp)
extern void* lbl_803BFC1C;  // the back button's
extern int lbl_803BE6C0;  // where the select button goes alone
extern int lbl_803BE6C4;
extern int lbl_803BE6C8;  // where it goes with a back button
extern int lbl_803BE6CC;
extern int lbl_803BE6D0;  // where the back button goes
extern int lbl_803BE6D4;

// A picture that plays a numbered sequence of textures ("<name>NN.tif")
class Class_80093538 : public Class_80098D7C {
public:
    Class_80093538(const char* name, int frames, int rate);
    virtual void fn_800616B8();
    virtual void fn_80062104();  // the next picture

    int unk10;  // pictures
    int unk14;  // frames shown
    int unk18;  // frames per picture
    char unk1C[0x50];  // the name
    char unk6C[0x50];  // the current file
    void* unkBC;  // its texture
};

// A point on the screen
struct Struct_80078F5C {
    float unk0;
    float unk4;
};

// Draws a string with a font, returning where it ends (first copy in jackmain/frontend.cpp)
// NON-MATCHING: this copy is emitted after the deferred functions here; the original emits it with
// the __node_alloc pair, before the static initializer (too big to be an inline candidate there)
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Class_800FFE88* font, const Struct_80078F5C& at, T s)
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    while (*s) {
        const Struct_80100058& g = font->fn_80100324(*s);
        fn_80100058(g, p, up, right);
        p.unk0 = scale * g.unk18 + p.unk0;
        s++;
    }
    Struct_80078F5C r;
    r.unk0 = p.unk0;
    r.unk4 = p.unk4;
    return r;
}

void Class_8009301C::fn_8009247C()
{
    // NON-MATCHING: first draft (64 RTL insns: deferred and inlined into fn_80092FBC here; the
    // original keeps it out of line, first in the file)
    int n = unk10C.size();
    for (int i = 0; i < n; i++) {
        delete unk10C[i];
    }
    unk10C.clear();
}

void Class_8009301C::fn_800924E4(Class_80098D7C* item)
{
    unk10C.push_back(item);
}

void Class_8009301C::fn_8009263C()
{
    // NON-MATCHING: first draft
    int lines = 0;
    for (const char* p = unkC; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    char line[80];
    float y = (float)lines * 48.0f * 0.5f;
    for (const char* s = unkC; s; s = s + 1) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        strncpy(line, s, e - s);
        line[e - s] = 0;
        Struct_80078F5C at;
        at.unk0 = -g_font->fn_801003C8(line) * 0.5f;
        at.unk4 = y;
        float shadow[2] = {2.0f, -2.0f};
        Vec4 black(0.0f, 0.0f, 0.0f, 1.0f);
        fn_801002D4(g_font, &black);
        Struct_80078F5C p;
        p.unk0 = at.unk0 + unk120 + shadow[0];
        p.unk4 = at.unk4 + unk124 + shadow[1];
        fn_80078F5C(1.0f, g_font, p, line);
        Vec4 yellow(1.0f, 1.0f, 0.0f, 1.0f);
        fn_801002D4(g_font, &yellow);
        p.unk0 = at.unk0 + unk120;
        p.unk4 = at.unk4 + unk124;
        fn_80078F5C(1.0f, g_font, p, line);
        y -= 48.0f;
        if (!*e) {
            break;
        }
        s = e;
    }
    fn_8015E3B8();
}

void Class_8009301C::fn_80092894()
{
    // NON-MATCHING: first draft
    for (Class_80098D7C** p = unk10C.begin(); p != unk10C.end(); p++) {
        (*p)->fn_800616B8();
    }
    if (strlen(unkC)) {
        fn_8009263C();
    }
    if (!unk0 && unk4 >= 0 && unk8) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC1C, 0xC0000, 0);
        fn_8015E284((float)lbl_803BE6D0, (float)lbl_803BE6D4, 128.0f, 64.0f);
        if (unk10C[unk11C]->fn_8006210C()) {
            fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0xC0000, 0);
            fn_8015E284((float)lbl_803BE6C8, (float)lbl_803BE6CC, 128.0f, 64.0f);
        }
    } else if (unk10C[unk11C]->fn_8006210C()) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0xC0000, 0);
        fn_8015E284((float)lbl_803BE6C0, (float)lbl_803BE6C4, 128.0f, 64.0f);
    }
    fn_8015E3B8();
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);

Class_80092EF0::Class_80092EF0()
{
    unk0 = 0;
}

int Class_80092EF0::fn_80092F44()
{
    return unk0++;
}

void Class_80092EF0::fn_80092F5C()
{
    for (int i = 0; i < unk0; i++) {
        fn_80092FAC(i)->fn_800932B4();
    }
}

Class_8009301C* Class_80092EF0::fn_80092FAC(int i)
{
    return &unk4[i];
}

void Class_80092EF0::fn_80092FBC()
{
    for (int i = 0; i < unk0; i++) {
        unk4[i].fn_8009247C();
    }
    unk0 = 0;
}

Class_8009301C::Class_8009301C()
{
    unk8 = 1;
    unkC[0] = 0;
    unk11C = 0;
}

int Class_8009301C::fn_80093054()
{
    for (Class_80098D7C** p = unk10C.begin(); p != unk10C.end(); p++) {
        (*p)->fn_80062104();
    }
    if (unk0) {
        return unk0(this);
    }
    return 0;
}

void Class_8009301C::fn_800930DC(int i)
{
    if (i >= 0) {
        unk11C = i;
    }
    for (unsigned int k = 0; k < unk10C.size(); k++) {
        unk10C[k]->unk0 = k == (unsigned int)unk11C;
    }
}

void Class_8009301C::fn_8009314C(float x, float top, float bottom)
{
    // NON-MATCHING: first draft
    unsigned int n = unk10C.size() - 1;
    for (int k = 0; k < unk10C.size(); k++) {
        Class_80098D7C* item = unk10C[k];
        item->unk4 = x;
        item->unk8 = (bottom - top) / (float)n * (float)k + top;
    }
}

void Class_8009301C::fn_80093218(float x, float y, float step)
{
    for (int k = 0; k < unk10C.size(); k++) {
        Class_80098D7C* item = unk10C[k];
        item->unk4 = x;
        item->unk8 = step * (float)k + y;
    }
}

void Class_8009301C::fn_800932B4()
{
    for (Class_80098D7C** p = unk10C.begin(); p != unk10C.end(); p++) {
        (*p)->fn_80062108();
    }
    unk11C = 0;
}

void Class_8009301C::fn_80093328()
{
    for (Class_80098D7C** p = unk10C.begin(); p != unk10C.end(); p++) {
        (*p)->fn_80092EE4();
    }
}

void Class_8009301C::fn_80093390(const char* title)
{
    // NON-MATCHING: first draft
    Class_800FBE84 t("frontend");
    char gc[80];
    gc[0] = 0;
    const char* s = t.fn_800FC2A4(title, title);
    if (s) {
        fn_80191BC0(unkC, s, 0x100);
    } else {
        unkC[0] = 0;
    }
    fn_8006523C(gc, "gc_%s", title);
    s = t.fn_800FC2A4(gc, unkC);
    if (s) {
        fn_80191BC0(unkC, s, 0x100);
    } else {
        unkC[0] = 0;
    }
}

void Class_8009301C::fn_8009345C(const char* title, int arg)
{
    // NON-MATCHING: first draft
    Class_800FBE84 t("frontend");
    char gc[80];
    gc[0] = 0;
    const char* s = t.fn_800FC2A4(title, title);
    if (s) {
        fn_80191BC0(unkC, s, 0x100);
    } else {
        unkC[0] = 0;
    }
    fn_8006523C(gc, "gc_%s", title);
    fn_8006211C(unkC, t.fn_800FC2A4(gc, unkC), arg);
}

void Class_8009301C::fn_80093524(const float* pos)
{
    unk120 = pos[0];
    unk124 = pos[1];
}

Class_80093538::Class_80093538(const char* name, int frames, int rate)
{
    // NON-MATCHING: first draft
    unk10 = frames;
    unk14 = 0;
    unk18 = rate;
    if (name) {
        fn_80191BC0(unk1C, name, 0x50);
    } else {
        unk1C[0] = 0;
    }
    unk6C[0] = 0;
    unkBC = 0;
    fn_80062104();
}

void Class_80093538::fn_800616B8()
{
    if (unkBC) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkBC, 0xC0000, 0);
        fn_8015E284(unk4, unk8, 64.0f, 64.0f);
    }
}

void Class_80093538::fn_80062104()
{
    // NON-MATCHING: first draft
    fn_8006523C(unk6C, "%s%02d.tif", unk1C, unk14 / unk18);
    unkBC = fn_800625BC(unk6C, 0);
    if (++unk14 / unk18 == unk10) {
        unk14 = 0;
    }
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE980 = 0;
int lbl_803BE984 = 0;
int lbl_803BE988 = 0;
