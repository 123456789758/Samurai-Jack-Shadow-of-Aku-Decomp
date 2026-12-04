#line 2 "c:/ad/jack/src/jackmain/pausemenu.cpp"
// The pause menu: resume, stats, options (music, sound, rumble, defaults) and quit with a "quit?"
// page. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80194800.h"
#include "elem/mud/configtable.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8009247C.h"
#include "jackmain/options.h"
#include "jackmain/pausemenu.h"
#include "jackmain/ui.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

class ResourceSet;
class Class_800E0E98;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void fn_80079434(const char* name);  // plays a sound (jackmain/frontend.cpp)
void pauseAllSounds();  // pauses the sounds
void resumeAllSounds();  // resumes them

inline void fn_8006211C(char* buf, const char* fmt, ...);
inline void* fn_800625BC(const char* name, ResourceSet* a);  // a texture
inline void* fn_800625E8(const char* name, ResourceSet* a);  // a font

extern int lbl_803BFF44;  // the player's pad
extern void* lbl_803BFC18;  // the selection's texture (jackmain/frontend.cpp)
extern void* lbl_803BFC1C;  // the back button's
extern int lbl_803BE6C0;  // where the select button goes alone (jackmain/frontend.cpp)
extern int lbl_803BE6C4;
extern int lbl_803BE6C8;  // where it goes with a back button
extern int lbl_803BE6CC;
extern int lbl_803BE6D0;  // where the back button goes
extern int lbl_803BE6D4;

int lbl_803BE9E8 = 0;  // the selection's pulse
int lbl_803BE9EC = 30;  // its period in frames
int lbl_803BE9F0 = 0;
static Font* g_font = 0;
float lbl_803BE9F8[2] = {30.0f, 110.0f};  // where the switch's arrow goes
float lbl_803BEA00 = 69.0f;  // how far the setting's bar is above the item
float lbl_803BEA04 = 63.0f;  // and its arrow below that

float lbl_8026D848[4] = {5.0f, 46.0f, 103.0f, 156.0f};  // where the slider's arrow goes
int lbl_8026D858[16] = {0};

int lbl_803BFDC8;  // what was chosen
float lbl_803BFDCC;  // the selection's brightness
int lbl_803BFDD0;  // the page shown
int lbl_803BFDD4;  // the main page
int lbl_803BFDD8;  // the options
int lbl_803BFDDC;  // "quit?"
void* lbl_803BFDE0;  // the slider's bar
void* lbl_803BFDE4;  // the switch's
void* lbl_803BFDE8;  // the arrow
void* lbl_803BFDEC;  // the bright arrow
int lbl_803BFDF0;
int lbl_803BFDF4;
int lbl_803BFDF8;
int lbl_803BFDFC;

#include "jackmain/unk_80078F5C.h"

// Draws a string with a font, returning where it ends (first copy in jackmain/frontend.cpp)
// NON-MATCHING: this copy is emitted at the end of the file; the original's comes with the
// __node_alloc pair, before the static initializer (and is 0x14 bytes smaller)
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

// A button: a texture and a bright one by name, and what choosing it does
class Class_80098E4C : public Class_80098D7C {
public:
    Class_80098E4C(const char* name, Struct_80078F5C size, void (*fn)(void*), void* arg);
    virtual void fn_800616B8();
    virtual void fn_80092ED4() {}
    virtual void fn_80092ED8() {}
    virtual void fn_80092EDC();
    virtual void fn_80092EE4();
    virtual int fn_8006210C() { return 1; }

    void (*unk10)(void* arg);  // called when it is chosen
    void* unk14;  // dark
    void* unk18;  // bright
    char unk1C[0x100];
    char unk11C[0x100];
    void* unk21C;  // the argument
    Struct_80078F5C unk220;  // size
};

// A button with a line of text next to it
class Class_80098F88 : public Class_80098E4C {
public:
    Class_80098F88(const char* name, const Struct_80078F5C& size, void (*fn)(void*),
                   void (*update)(Class_80098F88*, void*), void* arg);
    virtual void fn_800616B8();
    virtual void fn_80062104() { unk228(this, unk22C); }

    void (*unk228)(Class_80098F88* item, void* arg);  // fills in the text
    void* unk22C;
    char unk230[0x28];  // the text
};

// A setting with four levels (off, low, medium, high)
class Class_80099074 : public Class_80098D7C {
public:
    Class_80099074(const char* name, const Struct_80078F5C& size, int def, int value, void (*fn)(int));
    virtual void fn_800616B8();
    virtual void fn_80092ED4();
    virtual void fn_80092ED8();
    virtual void fn_80092EDC() {}
    virtual void fn_80062108();
    virtual void fn_80092EE4();

    void (*unk10)(int value);  // called when it changes
    void* unk14;  // dark
    void* unk18;  // bright
    Struct_80078F5C unk1C;  // size
    int unk24;  // value
    int unk28;  // the default
    char unk2C[0x100];
    char unk12C[0x100];
};

// A setting that is off or on
class Class_80099260 : public Class_80098D7C {
public:
    Class_80099260(const char* name, const Struct_80078F5C& size, int def, int value, void (*fn)(int));
    virtual void fn_800616B8();
    virtual void fn_80092ED4();
    virtual void fn_80092ED8();
    virtual void fn_80092EDC() {}
    virtual void fn_80062108();
    virtual void fn_80092EE4();

    void (*unk10)(int value);  // called when it changes
    void* unk14;  // dark
    void* unk18;  // bright
    Struct_80078F5C unk1C;  // size
    int unk24;  // value
    int unk28;  // the default
    char unk2C[0x100];
    char unk12C[0x100];
};

Class_80098D7C::Class_80098D7C() : unk0(0)
{
    
}

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    (*(buf + 0xFF)) = 0;
}

Class_80098E4C::Class_80098E4C(const char* name, Struct_80078F5C size, void (*fn)(void*), void* arg)
{
    // NON-MATCHING: register allocation differs near the call to fn_8006211C.
    unk10 = fn;
    unk1C[0] = 0;
    unk11C[0] = 0;
    unk21C = arg;
    unk220.unk0 = size.unk0;
    unk220.unk4 = size.unk4;
    fn_8006211C(unk1C, "pausemenu/%sdark.tif", name);
    fn_8006211C(unk11C, "pausemenu/%sbright.tif", name);
    unk14 = fn_800625BC(unk1C, 0);
    unk18 = fn_800625BC(unk11C, 0);
}

void Class_80098E4C::fn_80092EE4()
{
    unk14 = fn_800625BC(unk1C, 0);
    unk18 = fn_800625BC(unk11C, 0);
}

void Class_80098E4C::fn_80092EDC()
{
    if (unk10) {
        unk10(unk21C);
    }
}

Class_80098F88::Class_80098F88(const char* name, const Struct_80078F5C& size, void (*fn)(void*),
                               void (*update)(Class_80098F88*, void*), void* arg)
    : Class_80098E4C(name, size, fn, arg)
{
    // NON-MATCHING: register allocation differs near the call to fn_8006211C.
    unk228 = update;
    unk22C = arg;
    unk230[0] = 0;
}

Class_80099074::Class_80099074(const char* name, const Struct_80078F5C& size, int def, int value, void (*fn)(int))
{
    // NON-MATCHING: register allocation differs near the call to fn_8006211C.
    unk1C.unk0 = size.unk0;
    unk1C.unk4 = size.unk4;
    unk24 = value;
    unk28 = def;
    unk2C[0] = 0;
    unk12C[0] = 0;
    fn_8006211C(unk2C, "pausemenu/%sdark.tif", name);
    fn_8006211C(unk12C, "pausemenu/%sbright.tif", name);
    unk14 = fn_800625BC(unk2C, 0);
    unk18 = fn_800625BC(unk12C, 0);
    unk10 = fn;
}

void Class_80099074::fn_80092EE4()
{
    unk14 = fn_800625BC(unk2C, 0);
    unk18 = fn_800625BC(unk12C, 0);
}

void Class_80099074::fn_80092ED4()
{
    if (--unk24 < 0) {
        unk24 = 0;
    }
    if (unk10) {
        unk10(unk24);
    }
}

void Class_80099074::fn_80092ED8()
{
    if (++unk24 > 3) {
        unk24 = 3;
    }
    if (unk10) {
        unk10(unk24);
    }
}

void Class_80099074::fn_80062108()
{
    unk24 = unk28;
    if (unk10) {
        unk10(unk28);
    }
}

Class_80099260::Class_80099260(const char* name, const Struct_80078F5C& size, int def, int value, void (*fn)(int))
{
    // NON-MATCHING: register allocation differs near the call to fn_8006211C.
    unk1C.unk0 = size.unk0;
    unk1C.unk4 = size.unk4;
    unk24 = value;
    unk28 = def;
    unk2C[0] = 0;
    unk12C[0] = 0;
    fn_8006211C(unk2C, "pausemenu/%sdark.tif", name);
    fn_8006211C(unk12C, "pausemenu/%sbright.tif", name);
    unk14 = fn_800625BC(unk2C, 0);
    unk18 = fn_800625BC(unk12C, 0);
    unk10 = fn;
}

void Class_80099260::fn_80092EE4()
{
    unk14 = fn_800625BC(unk2C, 0);
    unk18 = fn_800625BC(unk12C, 0);
}

void Class_80099260::fn_80092ED4()
{
    if (--unk24 < 0) {
        unk24 = 0;
    }
    if (unk10) {
        unk10(unk24);
    }
}

void Class_80099260::fn_80092ED8()
{
    if (++unk24 > 1) {
        unk24 = 1;
    }
    if (unk10) {
        unk10(unk24);
    }
}

void Class_80099260::fn_80062108()
{
    unk24 = unk28;
    if (unk10) {
        unk10(unk28);
    }
}

void Class_80098E4C::fn_800616B8()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk220.unk0, unk220.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFDCC), unk18, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk220.unk0, unk220.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, unk220.unk0, unk220.unk4);
    }
}

void Class_80098F88::fn_800616B8()
{
    // NON-MATCHING: 14 of 141 instructions differ, starting before the call to fn_801967E8.
    ELEM_ASSERT(181, g_font);
    selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    Struct_80078F5C off(2.0f, 32.0f);
    Struct_80078F5C at = unk4 + off;
    at.unk0 += unk220.unk0;
    fn_80078F5C(1.0f, g_font, at, (const char*)unk230);
    float a = lbl_803BFDCC;
    if (!unk0) {
        a = 1.0f;
    }
    ELEM_ASSERT(200, g_font);
    selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, a)));
    off = Struct_80078F5C(0.0f, 34.0f);
    at = unk4 + off;
    at.unk0 += unk220.unk0;
    fn_80078F5C(1.0f, g_font, at, (const char*)unk230);
    Class_80098E4C::fn_800616B8();
}

void Class_80099074::fn_800616B8()
{
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk1C.unk0, unk1C.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFDCC), unk18, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk1C.unk0, unk1C.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, unk1C.unk0, unk1C.unk4);
    }
    const Struct_80078F5C& p = unk4;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFDE0, 0.0f, 0xC0000, 0);
    addRect(p.unk0, p.unk4 - lbl_803BEA00, unk1C.unk0, unk1C.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFDE8, 0.0f, 0xC0000, 0);
    addRect(p.unk0 + lbl_8026D848[unk24], p.unk4 - lbl_803BEA00 + lbl_803BEA04, 24.0f, 24.0f);
    if (unk0) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFDCC), lbl_803BFDEC, 0.0f, 0xC0000, 0);
        addRect(p.unk0 + lbl_8026D848[unk24], p.unk4 - lbl_803BEA00 + lbl_803BEA04, 24.0f, 24.0f);
    }
}

void Class_80099260::fn_800616B8()
{
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk1C.unk0, unk1C.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFDCC), unk18, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk1C.unk0, unk1C.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, unk1C.unk0, unk1C.unk4);
    }
    const Struct_80078F5C& p = unk4;
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFDE4, 0.0f, 0xC0000, 0);
    addRect(p.unk0, p.unk4 - lbl_803BEA00, unk1C.unk0, unk1C.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFDE8, 0.0f, 0xC0000, 0);
    addRect(p.unk0 + lbl_803BE9F8[unk24], p.unk4 - lbl_803BEA00 + lbl_803BEA04, 24.0f, 24.0f);
    if (unk0) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFDCC), lbl_803BFDEC, 0.0f, 0xC0000, 0);
        addRect(p.unk0 + lbl_803BE9F8[unk24], p.unk4 - lbl_803BEA00 + lbl_803BEA04, 24.0f, 24.0f);
    }
}

void Class_800996E4::fn_80097744()
{
    lbl_803BFC18 = fn_800625BC("pausemenu/select_violet.tif", 0);
    lbl_803BFC1C = fn_800625BC("pausemenu/back_blue.tif", 0);
    lbl_803BFDE0 = fn_800625BC("pausemenu/offlomedhi.tif", 0);
    lbl_803BFDE4 = fn_800625BC("pausemenu/offon.tif", 0);
    lbl_803BFDEC = fn_800625BC("pausemenu/arrowbright.tif", 0);
    lbl_803BFDE8 = fn_800625BC("pausemenu/arrowdark.tif", 0);
    g_font = (Font*)fn_800625E8("font/quagmiremedium32", 0);
    ELEM_ASSERT(627, g_font);
    for (int i = 0; i < lbl_803BE9F0; i++) {
        fn_80092FAC(i)->fn_80093328();
    }
}

void fn_8009944C(void* arg)  // resume
{
    lbl_803BFDC8 = 0;
}

void fn_80099458(void* arg)  // stats
{
    lbl_803BFDC8 = 1;
}

void fn_80099464(void* arg)  // options
{
    lbl_803BFDD0 = lbl_803BFDD8;
}

void fn_80099470(void* arg)  // quit
{
    lbl_803BFDD0 = lbl_803BFDDC;
    ((Class_800996E4*)arg)->unk1730->fn_800930DC(1);
}

void fn_800994A0(void* arg)  // yes
{
    lbl_803BFDC8 = 2;
}

void fn_800994AC(void* arg)  // no
{
    lbl_803BFDD0 = lbl_803BFDD4;
}

void fn_800994B8(void* arg)  // the default settings
{
    ((Class_800996E4*)arg)->fn_80092F5C();
}

void fn_800994D8(int level)  // the music volume
{
    ConfigTable t("settings");
    float v[4];
    v[0] = 0.0f;
    v[1] = t.getFloat("musicLow", 0.3f);
    v[2] = t.getFloat("musicMed", 0.6f);
    v[3] = t.getFloat("musicHi", 1.0f);
    fn_80096E84(v[level], &lbl_802D0F00);
}

void fn_80099594(int level)  // the sound volume
{
    ConfigTable t("settings");
    float v[4];
    v[0] = 0.0f;
    v[1] = t.getFloat("soundLow", 0.3f);
    v[2] = t.getFloat("soundMed", 0.6f);
    v[3] = t.getFloat("soundHi", 1.0f);
    fn_80096E18(v[level], &lbl_802D0F00);
    if (level) {
        fn_80079434("pausemenu/soundtest");
    }
}

void fn_80099664(int on)  // rumble
{
    ConfigTable t("settings");
    float v[2];
    v[0] = 0.0f;
    v[1] = t.getFloat("rumbleHi", 1.0f);
    lbl_802D0F00.unk8 = v[on];
}

void Class_800996E4::fn_8009786C()
{
    // NON-MATCHING: 77 of 852 instructions differ, starting before the call to
    // ConfigTable::getFloat.
    if (m_bAlreadyInitted) {
        return;
    }
    m_bAlreadyInitted = 1;
    ConfigTable ui("uiSettings");
    lbl_803BE6C0 = ui.getInt("backAlonePosX", lbl_803BE6C0);
    lbl_803BE6C4 = ui.getInt("backAlonePosY", lbl_803BE6C4);
    lbl_803BE6D0 = ui.getInt("backRightPosX", lbl_803BE6D0);
    lbl_803BE6D4 = ui.getInt("backRightPosY", lbl_803BE6D4);
    lbl_803BE6C8 = ui.getInt("selectLeftPosX", lbl_803BE6C8);
    lbl_803BE6CC = ui.getInt("selectLeftPosY", lbl_803BE6CC);
    pauseAllSounds();
    lbl_803BFDC8 = 3;
    lbl_803BFDD4 = fn_80092F44();
    lbl_803BFDD8 = fn_80092F44();
    lbl_803BFDDC = fn_80092F44();
    lbl_803BFC18 = fn_800625BC("pausemenu/select_violet.tif", 0);
    lbl_803BFC1C = fn_800625BC("pausemenu/back_blue.tif", 0);
    lbl_803BFDE0 = fn_800625BC("pausemenu/offlomedhi.tif", 0);
    lbl_803BFDE4 = fn_800625BC("pausemenu/offon.tif", 0);
    lbl_803BFDEC = fn_800625BC("pausemenu/arrowbright.tif", 0);
    lbl_803BFDE8 = fn_800625BC("pausemenu/arrowdark.tif", 0);

    unk1728 = fn_80092FAC(lbl_803BFDD4);
    unk1728->fn_800924E4(new Class_80098E4C("resume", Struct_80078F5C(192.0f, 96.0f), fn_8009944C, 0));
    unk1728->fn_800924E4(new Class_80098E4C("stats", Struct_80078F5C(192.0f, 96.0f), fn_80099458, 0));
    unk1728->fn_800924E4(new Class_80098E4C("options", Struct_80078F5C(192.0f, 96.0f), fn_80099464, 0));
    unk1728->fn_800924E4(new Class_80098E4C("quit", Struct_80078F5C(192.0f, 96.0f), fn_80099470, this));
    unk1728->fn_80093218(-230.0f, 60.0f, -64.0f);
    unk1728->fn_800932B4();
    unk1728->fn_800930DC(-1);
    unk1728->unk4 = lbl_803BFDD4;

    unk172C = fn_80092FAC(lbl_803BFDD8);
    ConfigTable t("settings");
    int music = t.getInt("defaultMusic", 2);
    int sound = t.getInt("defaultSound", 3);
    int rumble = t.getInt("defaultRumble", 1);
    float musicLevels[4];
    float soundLevels[4];
    musicLevels[0] = 0.0f;
    musicLevels[1] = t.getFloat("musicLow", 0.3f);
    musicLevels[2] = t.getFloat("musicMed", 0.6f);
    musicLevels[3] = t.getFloat("musicHi", 1.0f);
    soundLevels[0] = 0.0f;
    soundLevels[1] = t.getFloat("soundLow", 0.3f);
    soundLevels[2] = t.getFloat("soundMed", 0.6f);
    soundLevels[3] = t.getFloat("soundHi", 1.0f);
    t.getFloat("rumbleHi", 1.0f);
    int i;
    int best = 0;
    float d = fabsf(lbl_802D0F00.unk4 - musicLevels[0]);
    for (i = 1; i < 4; i++) {
        if (fabsf(lbl_802D0F00.unk4 - musicLevels[i]) < d) {
            best = i;
            d = fabsf(lbl_802D0F00.unk4 - musicLevels[i]);
        }
    }
    unk172C->fn_800924E4(new Class_80099074("options/music", Struct_80078F5C(192.0f, 96.0f), music, best, fn_800994D8));
    best = 0;
    d = fabsf(lbl_802D0F00.unk0 - soundLevels[0]);
    for (i = 1; i < 4; i++) {
        if (fabsf(lbl_802D0F00.unk0 - (*(soundLevels + i))) < d) {
            best = i;
            d = fabsf(lbl_802D0F00.unk0 - (*(soundLevels + i)));
        }
    }
    unk172C->fn_800924E4(new Class_80099074("options/sound", Struct_80078F5C(192.0f, 96.0f), sound, best, fn_80099594));
    {
        int on = lbl_802D0F00.unk8 > 0.5;
        unk172C->fn_800924E4(new Class_80099260("options/rumble", Struct_80078F5C(192.0f, 96.0f), rumble, on, fn_80099664));
    }
    unk172C->fn_800924E4(new Class_80098E4C("options/default", Struct_80078F5C(192.0f, 96.0f), fn_800994B8, this));
    unk172C->fn_8009314C(-270.0f, 120.0f, -200.0f);
    unk172C->fn_800930DC(-1);
    unk172C->unk4 = lbl_803BFDD4;

    unk1730 = fn_80092FAC(lbl_803BFDDC);
    unk1730->fn_80093390("verify_quit");
    unk1730->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    unk1730->fn_800924E4(new Class_80098E4C("yes", Struct_80078F5C(192.0f, 96.0f), fn_800994A0, 0));
    unk1730->fn_800924E4(new Class_80098E4C("no", Struct_80078F5C(192.0f, 96.0f), fn_800994AC, 0));
    unk1730->fn_8009314C(-230.0f, 30.0f, -64.0f);
    unk1730->fn_800932B4();
    unk1730->fn_800930DC(1);
    lbl_803BFDD0 = lbl_803BFDD4;
    unk1730->unk4 = lbl_803BFDD4;
}

Class_800996E4::Class_800996E4()
{
    m_bAlreadyInitted = 0;
}

void Class_800996E4::fn_8009971C()
{
    m_bAlreadyInitted = 0;
    lbl_803BEE8C->fn_800E56F8();
    lbl_803BEE8C->fn_800E1B30();
    lbl_803BEE8C->fn_800E3C30();
    resumeAllSounds();
    fn_80092FBC();
}

void Class_800996E4::fn_80099770()
{
    ELEM_ASSERT(777, m_bAlreadyInitted);
    lbl_803BFDCC = (float)lbl_803BE9E8 / ((float)lbl_803BE9EC * 0.5f);
    if (lbl_803BFDCC > 1.0f) {
        lbl_803BFDCC = 2.0f - lbl_803BFDCC;
    }
    lbl_803BE9E8 = (lbl_803BE9E8 + 1) % lbl_803BE9EC;
    fn_80092FAC(lbl_803BFDD0)->fn_80092894();
}

void fn_80099880(Class_8009301C* page)  // chooses
{
    page->unk10C[page->unk11C]->fn_80092EDC();
    fn_80079434("pausemenu/select");
}

void fn_800998D0(Class_8009301C* page)  // backs out
{
    if (lbl_803BFDD0 == lbl_803BFDD4) {
        lbl_803BFDC8 = 0;
    }
    if (page->unk4 >= 0) {
        lbl_803BFDD0 = page->unk4;
    }
}

void fn_800998FC(Class_8009301C* page)  // left
{
    page->unk10C[page->unk11C]->fn_80092ED4();
}

void fn_80099940(Class_8009301C* page)  // right
{
    page->unk10C[page->unk11C]->fn_80092ED8();
}

void fn_80099984(Class_8009301C* page)  // up
{
    if (--page->unk11C < 0) {
        page->unk11C = 0;
    } else {
        fn_80079434("pausemenu/change");
    }
    page->fn_800930DC(-1);
}

void fn_800999E4(Class_8009301C* page)  // down
{
    if ((unsigned int)++page->unk11C >= page->unk10C.size()) {
        page->unk11C = page->unk10C.size() - 1;
    } else {
        fn_80079434("pausemenu/change");
    }
    page->fn_800930DC(-1);
}

// Whether a button went down this frame
static inline int fn_800985BC_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

int Class_800996E4::fn_800985BC()
{
    // NON-MATCHING: ours calls Class_8009301C::fn_800930DC, fn_80079434 where the original inlines
    // it; the original's stack frame is 0x8 bytes larger; 61 of 211 instructions differ, starting
    // before the call to getPad.
    int moved = 0;
    float t = 0.05f;
    PadState* pad = getPad(lbl_803BFF44);
    Class_8009301C* page = fn_80092FAC(lbl_803BFDD0);
    if (fn_800985BC_inline(pad, 0)) {
        moved = 1;
        fn_80099880(page);
    } else if (fn_800985BC_inline(pad, 1)) {
        fn_800998D0(page);
        moved = 1;
    } else if (fn_800985BC_inline(pad, 7)) {
        moved = 1;
        lbl_803BFDC8 = 0;
    } else {
        static int pushed[3];
        for (int i = 0; i < 3; i++) {
            PadAxis& s = pad->mAxes[i];
            if (pushed[i]) {
                if (s.mX >= -t && s.mX <= t && s.mY >= (-t) && s.mY <= t) {
                pushed[i] = 0;
            }
            } else {
                if (s.mX < -t) {
                    pushed[i] = 1;
                    fn_800998FC(page);
                } else if (s.mX > t) {
                    pushed[i] = 1;
                    fn_80099940(page);
                } else if (s.mY < -t) {
                    pushed[i] = 1;
                    fn_800999E4(page);
                } else if (s.mY > t) {
                    pushed[i] = 1;
                    fn_80099984(page);
                } else {
                    continue;
                }
                moved = 1;
            }
        }
    }
    return moved;
}

void Class_800996E4::fn_80099A54()
{
    lbl_803BFDD0 = lbl_803BFDD4;
    unk1728->fn_800932B4();
    unk1728->fn_800930DC(-1);
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

inline void* fn_800625E8(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

// NON-MATCHING: the original ends with four more copies of the item base's defaults
// (fn_80092ED4/ED8/EDC/EE4) before the _GLOBAL_ stub

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA08 = 0;
int lbl_803BEA0C = 0;
int lbl_803BEA10 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
