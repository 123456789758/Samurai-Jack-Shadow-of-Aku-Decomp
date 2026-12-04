#line 2 "c:/ad/jack/src/jackmain/unk_8009247C.cpp"
// The menus: a menu of up to 20 pages, each a titled list of items, and an animated picture item.
// All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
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

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch

inline void fn_8006211C(char* buf, const char* fmt, ...);
inline void fn_8006523C(char* buf, const char* fmt, ...);
inline void* fn_800625BC(const char* name, ResourceSet* a);  // a texture

extern Font* g_font;  // jackmain/frontend.cpp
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
    FixedString<0x50> unk1C;  // the name
    FixedString<0x50> unk6C;  // the current file
    void* unkBC;  // its texture
};

// Draws a string with a font, returning where it ends (first copy in jackmain/frontend.cpp)
// NON-MATCHING: this copy is emitted after the deferred functions here; the original emits it with
// the __node_alloc pair, before the static initializer (too big to be an inline candidate there)
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Font* font, const Struct_80078F5C& at, T s) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Glyph& g = font->getGlyph(*q);
        drawGlyph(g, p, up, right);
        p.mX = scale * g.mAdvance + p.mX;
    }
    r.unk0 = p.mX;
    r.unk4 = p.mY;
}

void Class_8009301C::fn_8009247C()
{
    // NON-MATCHING: 64 RTL insns, so deferred and inlined into fn_80092FBC here; the original keeps
    // it out of line, first in the file.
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
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 62 of 150 instructions differ
    // (ours has 4 fewer), starting before the call to strncpy.
    int lines = 0;
    for (const char* p = unkC.mText; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    char line[80];
    float y = (float)lines * 48.0f * 0.5f;
    for (const char* s = unkC.mText; s; s = s + 1) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        strncpy(line, s, e - s);
        line[e - s] = 0;
        Struct_80078F5C at(-g_font->getTextWidth(line) * 0.5f, y);
        y -= 48.0f;
        Struct_80078F5C shadow(2.0f, -2.0f);
        selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
        fn_80078F5C(1.0f, g_font, at + unk120 + shadow, line);
        selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
        fn_80078F5C(1.0f, g_font, at + unk120, line);
        if (!*e) {
            break;
        }
        s = e;
    }
    flushImmediate();
}

void Class_8009301C::fn_80092894()
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `stw r29, 0x8(r1)` near the
    // call to setImmediateMaterial.
    for (Class_80098D7C** p = unk10C.begin(); p != unk10C.end(); p++) {
        (*p)->fn_800616B8();
    }
    if (strlen(unkC.mText)) {
        fn_8009263C();
    }
    if (!unk0 && unk4 >= 0 && unk8) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC1C, 0.0f, 0xC0000, 0);
        addRect((float)lbl_803BE6D0, (float)lbl_803BE6D4, 128.0f, 64.0f);
        if (unk10C[unk11C]->fn_8006210C()) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0.0f, 0xC0000, 0);
            addRect((float)lbl_803BE6C8, (float)lbl_803BE6CC, 128.0f, 64.0f);
        }
    } else if (unk10C[unk11C]->fn_8006210C()) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0.0f, 0xC0000, 0);
        addRect((float)lbl_803BE6C0, (float)lbl_803BE6C4, 128.0f, 64.0f);
    }
    flushImmediate();
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

Class_80092EF0::Class_80092EF0() : unk0(0)
{
    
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

Class_8009301C::Class_8009301C() : unk8(1)
{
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

// Places an item (the position is passed by value)
static inline void fn_8009314C_inline(Class_80098D7C* it, Struct_80078F5C p) { it->unk4 = p; }

void Class_8009301C::fn_8009314C(float x, float top, float bottom)
{
    unsigned int n = unk10C.size() - 1;
    float step = (bottom - top) / (float)n;
    for (int k = 0; k < unk10C.size(); k++) {
        fn_8009314C_inline(unk10C[k], Struct_8009314C(x, step * (float)k + top));
    }
}

void Class_8009301C::fn_80093218(float x, float y, float step)
{
    for (int k = 0; k < unk10C.size(); k++) {
        fn_8009314C_inline(unk10C[k], Struct_8009314C(x, step * (float)k + y));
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
    ConfigTable t("frontend");
    char gc[80];
    gc[0] = 0;
    unkC = t.getString(title, title);
    fn_8006523C(gc, "gc_%s", title);
    unkC = t.getString(gc, unkC.mText);
}

void Class_8009301C::fn_8009345C(const char* title, int arg)
{
    ConfigTable t("frontend");
    char gc[80];
    gc[0] = 0;
    unkC = t.getString(title, title);
    fn_8006523C(gc, "gc_%s", title);
    fn_8006211C(unkC.mText, t.getString(gc, unkC.mText), arg);
}

void Class_8009301C::fn_80093524(Struct_80078F5C pos)
{
    unk120 = pos;
}

Class_80093538::Class_80093538(const char* name, int frames, int rate)
    : unk10(frames), unk14(0), unk18(rate), unk1C(name), unkBC(0)
{
    fn_80062104();
}

void Class_80093538::fn_800616B8()
{
    if (unkBC) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkBC, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, 64.0f, 64.0f);
    }
}

void Class_80093538::fn_80062104()
{
    fn_8006523C(unk6C.mText, "%s%02d.tif", unk1C.mText, unk14 / unk18);
    unkBC = fn_800625BC(unk6C.mText, 0);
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

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE980 = 0;
int lbl_803BE984 = 0;
int lbl_803BE988 = 0;

#include "elem/unk_static88.h"
