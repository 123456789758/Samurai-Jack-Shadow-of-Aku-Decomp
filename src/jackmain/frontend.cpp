#line 2 "c:/ad/jack/src/jackmain/frontend.cpp"
// The front end: the title menu's pages (new game, load and save slots, options, the memory card
// messages, the unlockable movies), their items and the code that moves through them. All names
// are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80194800.h"
#include "elem/mud/configtable.h"
#include "elem/unk_8008D2AC.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"
#include "elem/unk_80183234.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8009247C.h"
#include "jackmain/options.h"
#include "jackmain/savegame.h"
#include "jackmain/missiontracker.h"
#include "elem/unk_8014B978.h"
#include "elem/mud/levelrequest.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

#include "elem/mud/gamecube/memcard.h"

class ResourceSet;
class Class_800F04A4;
struct SoundData;
inline void* fn_800625BC(const char* name, ResourceSet* a);  // a texture (jackmain/cardmenu.cpp)
inline void* fn_800625E8(const char* name, ResourceSet* a);  // a font
inline void* fn_8000E4A4(const char* name, ResourceSet* a);  // a 'wave' resource
int playSoundOnce(const SoundData* d, unsigned long flags, Class_800F04A4* c, const Vec& p);  // plays it
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch
unsigned long strlcpy(char* dst, const char* src, unsigned long size);  // strlcpy

void fn_80084BFC();
void fn_800E5238(const char* name);  // plays a movie


extern int lbl_803BFF44;    // the player's pad
extern SettingHandle lbl_803BFFC0;  // shows the title safe area
extern SettingHandle lbl_803BFFBC;  // shows the action safe area

int lbl_803BE6C0 = 80;    // where the select button goes alone
int lbl_803BE6C4 = -190;
int lbl_803BE6C8 = 35;    // where the select button goes with a back button
int lbl_803BE6CC = -190;
int lbl_803BE6D0 = 125;   // where the back button goes
int lbl_803BE6D4 = -190;
int lbl_803BE6D8 = 0;     // frames
int lbl_803BE6DC = 30;    // the selection's pulse period, in frames
int lbl_803BE6E0 = 0;     // pages
int lbl_803BE6E4 = 0;     // the slot chosen
Font* g_font = 0;  // jackmain/unk_8009247C.cpp uses it too
float lbl_803BE6EC[2] = {30.0f, 110.0f};  // the arrow's place for off/on
float lbl_803BE6F4 = 69.0f;
float lbl_803BE6F8 = 63.0f;
int lbl_803BE6FC = 0;  // set up
int lbl_803BE700 = 0;
int lbl_803BE704 = 0;
int lbl_803BE708 = 0;
int lbl_803BE70C = 0;
float lbl_802621A0[4] = {5.0f, 46.0f, 103.0f, 156.0f};  // the arrow's place for off/low/medium/high
int lbl_802621B0[0x50] = {0};

SettingHandle lbl_803BFB84("draw frontend titles", 1, 0, 2, 0);
int lbl_803BFB88;    // the frame the save started
float lbl_803BFB8C;  // the selection's pulse
int lbl_803BFB90;    // the page shown
int lbl_803BFB94;    // main
int lbl_803BFB98;    // saving
int lbl_803BFB9C;    // save slots
int lbl_803BFBA0;    // load slots
int lbl_803BFBA4;    // options
int lbl_803BFBA8;    // no space
int lbl_803BFBAC;    // new game?
int lbl_803BFBB0;    // no cards
int lbl_803BFBB4;    // format the card (saving)
int lbl_803BFBB8;    // format the card (loading)
int lbl_803BFBBC;    // bad save game
int lbl_803BFBC0;    // strange device
int lbl_803BFBC4;    // difficulty (new game)
int lbl_803BFBC8;    // difficulty (no save)
int lbl_803BFBCC;    // overwrite?
int lbl_803BFBD0;    // empty slot
int lbl_803BFBD4;    // wrong language (saving)
int lbl_803BFBD8;    // wrong language (loading)
int lbl_803BFBDC;    // broken card
int lbl_803BFBE0;    // corrupt file
int lbl_803BFBE4;    // failed loading
int lbl_803BFBE8;    // failed saving
int lbl_803BFBEC;    // will delete? (saving)
int lbl_803BFBF0;    // will delete? (loading)
int lbl_803BFBF4;    // failed making the save file
int lbl_803BFBF8;    // failed formatting (loading)
int lbl_803BFBFC;    // failed formatting (saving)
int lbl_803BFC00;    // formatting (loading)
int lbl_803BFC04;    // formatting (saving)
int lbl_803BFC08;    // autosave
int lbl_803BFC0C;    // unlockables
int lbl_803BFC10;    // xbox dashboard
int lbl_803BFC14;    // none
void* lbl_803BFC18;  // the selection's texture
void* lbl_803BFC1C;  // the back button's
void* lbl_803BFC20;  // off/low/medium/high
void* lbl_803BFC24;  // off/on
void* lbl_803BFC28;  // the arrow
void* lbl_803BFC2C;  // the bright arrow
int lbl_803BFC30;

int lbl_802CF918[4];  // the slots' percent complete
int lbl_802CF928[4];  // the slots in use
int lbl_802CF938[3];  // the movies unlocked

inline void fn_8006211C(char* buf, const char* fmt, ...);
inline void fn_8006523C(char* buf, const char* fmt, ...);
inline void fn_8007B264(char* buf, const char* fmt, ...);

// The item base's constructor is an ordinary function (jackmain/pausemenu.cpp) that this file
// defines inline for itself: its items inline it, and it has a copy here that nothing calls.
inline Class_80098D7C::Class_80098D7C()
{
    unk0 = 0;
}

#include "jackmain/unk_80078F5C.h"

// Draws a string with a font, returning where it ends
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

// An item: a texture and a bright one by name, and what choosing it does
class Class_80079584 : public Class_80098D7C {
public:
    Class_80079584(const char* name, Struct_80078F5C size, void (*fn)())
        : unk10(fn), unk21C(size)
    {
        fn_8006211C(unk1C.mText, "frontend/%s.tif", name);
        fn_8006211C(unk11C.mText, "frontend/%s_bright.tif", name);
        unk14 = fn_800625BC(unk1C.mText, 0);
        unk18 = fn_800625BC(unk11C.mText, 0);
    }
    virtual void fn_800616B8();
    virtual void fn_80092ED4() {}
    virtual void fn_80092ED8() {}
    virtual void fn_80092EDC()
    {
        if (unk10) {
            unk10();
        }
    }
    virtual void fn_80092EE4()
    {
        unk14 = fn_800625BC(unk1C.mText, 0);
        unk18 = fn_800625BC(unk11C.mText, 0);
    }
    virtual int fn_8006210C() { return 1; }

    void (*unk10)();  // called when it is chosen
    void* unk14;  // dark
    void* unk18;  // bright
    FixedString<0x100> unk1C;
    FixedString<0x100> unk11C;
    Struct_80078F5C unk21C;  // size
};

void Class_80079584::fn_800616B8()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk21C.unk0, unk21C.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk18, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk21C.unk0, unk21C.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, unk21C.unk0, unk21C.unk4);
    }
}

// An item with a line of text next to it (a save slot's progress)
class Class_800796B8 : public Class_80079584 {
public:
    Class_800796B8(const char* name, const Struct_80078F5C& size, void (*fn)(), void (*update)(Class_800796B8*, int), int arg)
        : Class_80079584(name, size, fn)
    {
        unk224 = update;
        unk228 = arg;
        unk22C.mText[0] = 0;
    }
    virtual void fn_800616B8();
    virtual void fn_80062104() { unk224(this, unk228); }

    void (*unk224)(Class_800796B8* item, int arg);  // fills in the text
    int unk228;
    FixedString<0x28> unk22C;  // the text
};

void Class_800796B8::fn_800616B8()
{
    // NON-MATCHING: 8 of 141 instructions differ, starting before the call to selectFont.
    ELEM_ASSERT(268, g_font);
    selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
    Struct_80078F5C off(2.0f, 32.0f);
    Struct_80078F5C at = unk4 + off;
    at.unk0 += unk21C.unk0;
    fn_80078F5C(1.0f, g_font, at, (const char*)unk22C.mText);
    float a = lbl_803BFB8C;
    if (!unk0) {
        a = 1.0f;
    }
    ELEM_ASSERT(287, g_font);
    selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, a)));
    off = Struct_80078F5C(0.0f, 34.0f);
    at = unk4 + off;
    at.unk0 += unk21C.unk0;
    fn_80078F5C(1.0f, g_font, at, (const char*)unk22C.mText);
    Class_80079584::fn_800616B8();
}

// An item that is grey until it is unlocked (an unlockable movie)
class Class_800709CC : public Class_80079584 {
public:
    Class_800709CC(const char* name, const Struct_80078F5C& size, void (*fn)(), void (*update)(Class_800709CC*, int), int arg);
    virtual void fn_800616B8();
    virtual void fn_80062104() { unk224(this, unk228); }
    virtual void fn_80092EE4()
    {
        unk14 = fn_800625BC(unk1C.mText, 0);
        unk18 = fn_800625BC(unk11C.mText, 0);
        unk230 = fn_800625BC(unk238, 0);
        unk234 = fn_800625BC(unk338, 0);
    }
    void fn_800793F4(int unlocked) { unk22C = unlocked; }

    void (*unk224)(Class_800709CC* item, int arg);  // checks whether it is unlocked
    int unk228;
    int unk22C;    // unlocked
    void* unk230;  // grey
    void* unk234;  // bright grey
    char unk238[0x100];
    char unk338[0x100];
};

Class_800709CC::Class_800709CC(const char* name, const Struct_80078F5C& size, void (*fn)(),
                               void (*update)(Class_800709CC*, int), int arg)
    : Class_80079584(name, size, fn)
{
    // NON-MATCHING: register allocation differs near the call to fn_8006211C.
    unk238[0] = 0;
    unk224 = update;
    unk228 = arg;
    unk338[0] = 0;
    fn_8006211C(unk238, "frontend/%s_grey.tif", name);
    fn_8006211C(unk338, "frontend/%s_bright_grey.tif", name);
    unk230 = fn_800625BC(unk238, 0);
    unk234 = fn_800625BC(unk338, 0);
}

void Class_800709CC::fn_800616B8()
{
    // NON-MATCHING: 10 of 76 instructions differ, starting before the call to
    // Class_80079584::fn_800616B8.
    if (unk22C) {
        Class_80079584::fn_800616B8();
        return;
    }
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk230, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk21C.unk0, unk21C.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk234, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk21C.unk0, unk21C.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk230, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, unk21C.unk0, unk21C.unk4);
    }
}

// A setting with four values (off, low, medium, high), changed with left and right
class Class_80079808 : public Class_80098D7C {
public:
    Class_80079808(const char* name, const Struct_80078F5C& size, int value, void (*fn)(int))
    {
        unk1C.unk0 = size.unk0;
        unk1C.unk4 = size.unk4;
        unk24 = value;
        unk28 = value;
        unk2C[0] = 0;
        unk12C[0] = 0;
        fn_8006211C(unk2C, "frontend/%s.tif", name);
        fn_8006211C(unk12C, "frontend/%s_bright.tif", name);
        unk14 = fn_800625BC(unk2C, 0);
        unk18 = fn_800625BC(unk12C, 0);
        unk10 = fn;
    }
    virtual void fn_800616B8();
    virtual void fn_80092ED4()
    {
        if (--unk24 < 0) {
            unk24 = 0;
        }
        if (unk10) {
            unk10(unk24);
        }
    }
    virtual void fn_80092ED8()
    {
        if (++unk24 > 3) {
            unk24 = 3;
        }
        if (unk10) {
            unk10(unk24);
        }
    }
    virtual void fn_80092EDC() {}
    virtual void fn_80062108()
    {
        unk24 = unk28;
        if (unk10) {
            unk10(unk28);
        }
    }
    virtual void fn_80092EE4()
    {
        unk14 = fn_800625BC(unk2C, 0);
        unk18 = fn_800625BC(unk12C, 0);
    }

    void (*unk10)(int value);  // called when it changes
    void* unk14;  // dark
    void* unk18;  // bright
    Struct_80078F5C unk1C;  // size
    int unk24;  // value
    int unk28;  // the default
    char unk2C[0x100];
    char unk12C[0x100];
};

void Class_80079808::fn_800616B8()
{
    const Struct_80078F5C& p = unk4;
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 62 of 151 instructions differ
    // (ours has 3 fewer), starting before the call to setImmediateMaterial.
    if (unk0) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(p.unk0, p.unk4, unk1C.unk0, unk1C.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk18, 0.0f, 0xC0000, 0);
        addRect(p.unk0, p.unk4, unk1C.unk0, unk1C.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(p.unk0, p.unk4, unk1C.unk0, unk1C.unk4);
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC20, 0.0f, 0xC0000, 0);
    addRect(p.unk0, p.unk4 - lbl_803BE6F4, unk1C.unk0, unk1C.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC28, 0.0f, 0xC0000, 0);
    addRect(p.unk0 + lbl_802621A0[unk24], p.unk4 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    if (unk0) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), lbl_803BFC2C, 0.0f, 0xC0000, 0);
        addRect(p.unk0 + lbl_802621A0[unk24], p.unk4 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    }
}

// A setting that is off or on
class Class_800799F4 : public Class_80098D7C {
public:
    Class_800799F4(const char* name, const Struct_80078F5C& size, int value, void (*fn)(int))
    {
        unk1C.unk0 = size.unk0;
        unk1C.unk4 = size.unk4;
        unk24 = value;
        unk28 = value;
        unk2C[0] = 0;
        unk12C[0] = 0;
        fn_8006211C(unk2C, "frontend/%s.tif", name);
        fn_8006211C(unk12C, "frontend/%s_bright.tif", name);
        unk14 = fn_800625BC(unk2C, 0);
        unk18 = fn_800625BC(unk12C, 0);
        unk10 = fn;
    }
    virtual void fn_800616B8();
    virtual void fn_80092ED4()
    {
        if (--unk24 < 0) {
            unk24 = 0;
        }
        if (unk10) {
            unk10(unk24);
        }
    }
    virtual void fn_80092ED8()
    {
        if (++unk24 > 1) {
            unk24 = 1;
        }
        if (unk10) {
            unk10(unk24);
        }
    }
    virtual void fn_80092EDC() {}
    virtual void fn_80062108()
    {
        unk24 = unk28;
        if (unk10) {
            unk10(unk28);
        }
    }
    virtual void fn_80092EE4()
    {
        unk14 = fn_800625BC(unk2C, 0);
        unk18 = fn_800625BC(unk12C, 0);
    }

    void (*unk10)(int value);  // called when it changes
    void* unk14;  // dark
    void* unk18;  // bright
    Struct_80078F5C unk1C;  // size
    int unk24;  // value
    int unk28;  // the default
    char unk2C[0x100];
    char unk12C[0x100];
};

void Class_800799F4::fn_800616B8()
{
    const Struct_80078F5C& p = unk4;
    // NON-MATCHING: 58 of 150 instructions differ (ours has 3 fewer), starting before the call to
    // setImmediateMaterial.
    if (unk0) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(p.unk0, p.unk4, unk1C.unk0, unk1C.unk4);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk18, 0.0f, 0xC0000, 0);
        addRect(p.unk0, p.unk4, unk1C.unk0, unk1C.unk4);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(p.unk0, p.unk4, unk1C.unk0, unk1C.unk4);
    }
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC24, 0.0f, 0xC0000, 0);
    addRect(p.unk0, p.unk4 - lbl_803BE6F4, unk1C.unk0, unk1C.unk4);
    setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC28, 0.0f, 0xC0000, 0);
    addRect(p.unk0 + lbl_803BE6EC[unk24], p.unk4 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    if (unk0) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), lbl_803BFC2C, 0.0f, 0xC0000, 0);
        addRect(p.unk0 + lbl_803BE6EC[unk24], p.unk4 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    }
}

// An animation: numbered textures shown one after the other (the "please wait" Jack)
class Class_80079BE0 : public Class_80098D7C {
public:
    Class_80079BE0(const char* name, int frames, int rate);
    virtual void fn_800616B8()
    {
        if (unkBC) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkBC, 0.0f, 0xC0000, 0);
            addRect(unk4.unk0, unk4.unk4, 64.0f, 64.0f);
        }
    }
    virtual void fn_80062104();

    int unk10;  // textures
    int unk14;  // frames shown
    int unk18;  // frames per texture
    FixedString<0x50> unk1C;  // the name
    FixedString<0x50> unk6C;
    void* unkBC;  // the texture shown
};

Class_80079BE0::Class_80079BE0(const char* name, int frames, int rate) : unk10(frames), unk14(0), unk18(rate), unk1C(name), unkBC(0)
{
    fn_80062104();
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    (*(buf + 0x4F)) = 0;
}

inline void Class_80079BE0::fn_80062104()
{
    fn_8006523C(unk6C.mText, "%s%02d.tif", unk1C.mText, unk14 / unk18);
    unkBC = fn_800625BC(unk6C.mText, 0);
    if (++unk14 / unk18 == unk10) {
        unk14 = 0;
    }
}

// A page of the menu: a title, the items and things that are only drawn
class Class_800710F4 {
public:
    Class_800710F4();
    void fn_8007113C(Class_80098D7C* item);   // adds an item
    void fn_80071294(Class_80098D7C* thing);  // adds something to draw
    void fn_800713EC();  // draws the title
    void fn_800716B4();  // draws it
    void fn_800719AC(float x, float y0, float y1);  // spreads the items between y0 and y1
    void fn_8007865C();  // selects the previous item
    void fn_80078740();  // selects the next item
    int fn_80079E1C();
    void fn_80079EE8(int i);  // selects an item
    void fn_80079F58(float x, float y, float dy);  // places the items dy apart
    void fn_80079FF4();  // resets the items
    void fn_8007A0C8();  // reloads the items' textures
    void fn_8007A130(const char* key, int arg);  // sets the title from a format
    void fn_8007A1F8(const char* key);  // sets the title
    void fn_8007A2C4(const Struct_80078F5C& pos);  // where the title goes
    void fn_8007B044();  // chooses the selected item
    void fn_8007B0D8();  // goes back
    void fn_8007B108();  // left
    void fn_8007B160();  // right

    int unk0;  // the page to go back to (-1: none)
    int (*unk4)(Class_800710F4* page);  // runs it instead of the pad (a "please wait" page)
    FixedString<0x100> unk8;  // title
    std::vector<Class_80098D7C*> unk108;  // items
    std::vector<Class_80098D7C*> unk118;  // things that are only drawn
    int unk128;  // selected
    Struct_80078F5C unk12C;  // where the title goes
};

Class_800710F4 lbl_802CC7C4[41];

// Whether a button went down this frame
static inline int fn_80078834_inline(PadState* pad, int i)
{
    if ((*(pad->mButtons + i)) > 0.0f && pad->mLocked[i] == 0) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

void fn_80079434(const char* name)  // plays a sound
{
    void* s = fn_8000E4A4(name, 0);
    if (s) {
        playSoundOnce((const SoundData*)s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
    }
}

Class_800710F4* fn_80079488(int i)
{
    return &lbl_802CC7C4[i];
}

int fn_8007949C()  // adds a page
{
    return lbl_803BE6E0++;
}

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    (*(buf + 0xFF)) = 0;
}

Class_800710F4::Class_800710F4() : unk4(0)
{
    unk128 = 0;
}

void Class_800710F4::fn_8007113C(Class_80098D7C* item)
{
    unk108.push_back(item);
}

void Class_800710F4::fn_80071294(Class_80098D7C* thing)
{
    unk118.push_back(thing);
}

void Class_800710F4::fn_800713EC()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 81 of 181 instructions differ
    // (ours has 3 more), starting before the call to fn_801967E8.
    if (!lbl_803BFB84.getValue()) {
        return;
    }
    int lines = 0;
    for (const char* p = unk8.mText; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    float y = (float)lines * 48.0f * 0.5f;
    const char* s = unk8.mText;
    while (s) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        int numChars = e - s;
        ELEM_ASSERT(768, numChars>0);
        char* line = new char[numChars + 1];
        strncpy(line, s, numChars);
        line[numChars] = 0;
        float w = g_font->getTextWidth(line);
        Struct_80078F5C off(-w * 0.5f, y);
        Struct_80078F5C shadow(2.0f, -2.0f);
        selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
        fn_80078F5C(1.0f, g_font, off + unk12C + shadow, line);
        selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
        fn_80078F5C(1.0f, g_font, off + unk12C, line);
        delete[] line;
        y -= 48.0;
        s = *e ? e + 1 : 0;
    }
    flushImmediate();
}

void Class_800710F4::fn_800716B4()
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `stw r29, 0x8(r1)` near the
    // call to setImmediateMaterial.
    std::vector<Class_80098D7C*>::iterator it;
    for (it = unk108.begin(); it != unk108.end(); it++) {
        (*it)->fn_800616B8();
    }
    for (it = unk118.begin(); it != unk118.end(); it++) {
        (*it)->fn_800616B8();
    }
    if (strlen(unk8.mText)) {
        fn_800713EC();
    }
    if (!unk4) {
        if (unk0 >= 0 && unk0 != lbl_803BFC14) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC1C, 0.0f, 0xC0000, 0);
            addRect(lbl_803BE6D0, lbl_803BE6D4, 128.0f, 64.0f);
            if (unk108[unk128]->fn_8006210C()) {
                setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0.0f, 0xC0000, 0);
                addRect(lbl_803BE6C8, lbl_803BE6CC, 128.0f, 64.0f);
            }
        } else {
            if (unk108[unk128]->fn_8006210C()) {
                setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0.0f, 0xC0000, 0);
                addRect(lbl_803BE6C0, lbl_803BE6C4, 128.0f, 64.0f);
            }
        }
    }
    flushImmediate();
}

// Places an item (the position is passed by value)
static inline void fn_80079F58_inline(Class_80098D7C* it, Struct_80078F5C p) { it->unk4 = p; }

void Class_800710F4::fn_800719AC(float x, float y0, float y1)
{
    int n = unk108.size();
    if (n == 1) {
        Struct_8009314C p;
        p.unk0 = x;
        p.unk4 = (y0 + y1) * 0.5f;
        unk108[0]->unk4 = p;
        return;
    }
    float step = (y1 - y0) / (float)(unk108.size() - 1);
    for (int i = 0; i < unk108.size(); i++) {
        fn_80079F58_inline(unk108[i], Struct_8009314C(x, step * (float)i + y0));
    }
}

int Class_800710F4::fn_80079E1C()
{
    std::vector<Class_80098D7C*>::iterator it;
    for (it = unk108.begin(); it != unk108.end(); it++) {
        (*it)->fn_80062104();
    }
    for (it = unk118.begin(); it != unk118.end(); it++) {
        (*it)->fn_80062104();
    }
    int done = 0;
    if (unk4) {
        done = unk4(this);
    }
    return done;
}

void Class_800710F4::fn_80079EE8(int i)
{
    if (i >= 0) {
        unk128 = i;
    }
    for (int j = 0; j < unk108.size(); j++) {
        unk108[j]->unk0 = j == unk128;
    }
}

void Class_800710F4::fn_80079F58(float x, float y, float dy)
{
    for (int i = 0; i < unk108.size(); i++) {
        fn_80079F58_inline(unk108[i], Struct_8009314C(x, dy * (float)i + y));
    }
}

void Class_800710F4::fn_80079FF4()
{
    std::vector<Class_80098D7C*>::iterator it;
    for (it = unk108.begin(); it != unk108.end(); it++) {
        (*it)->fn_80062108();
    }
    unk128 = 0;
    fn_80079EE8(-1);
}

void Class_800710F4::fn_8007A0C8()
{
    std::vector<Class_80098D7C*>::iterator it;
    for (it = unk108.begin(); it != unk108.end(); it++) {
        (*it)->fn_80092EE4();
    }
}

void Class_800710F4::fn_8007A130(const char* key, int arg)
{
    ConfigTable cfg("frontend");
    char buf[0x50];
    buf[0] = 0;
    const char* s = cfg.getString(key, key);
    unk8 = s;
    fn_8006523C(buf, "gc_%s", key);
    fn_8006211C(unk8.mText, cfg.getString(buf, unk8.mText), arg);
}

void Class_800710F4::fn_8007A1F8(const char* key)
{
    ConfigTable cfg("frontend");
    char buf[0x50];
    buf[0] = 0;
    const char* s = cfg.getString(key, key);
    unk8 = s;
    fn_8006523C(buf, "gc_%s", key);
    s = cfg.getString(buf, unk8.mText);
    unk8 = s;
}

void Class_800710F4::fn_8007A2C4(const Struct_80078F5C& pos)
{
    unk12C = pos;
}

void fn_80071AB0()  // fills in the free blocks needed
{
    // NON-MATCHING: 16 of 59 instructions differ, starting before the call to getFreeBlocks.
    int free;
    getFreeBlocks(mc::SLOT_A, &free);
    waitForOperation();
    lbl_802CC7C4[lbl_803BFC10].fn_8007A130("xbox_dashboard", 0x17 - free);
}

void fn_8007A8FC();

void fn_80071B9C(int retry)  // new game: checks the cards for saving
{
    int r = fn_800C3FA0(1);
    fn_800C6ED8(r);
    switch (r) {
    case 0:
    case 2:
        for (int i = 0; i < 4; i++) {
            Struct_800C6E18* s = fn_800C6E18(i);
            lbl_802CF928[i] = s->unk0;
            lbl_802CF918[i] = s->unk1066E;
        }
        lbl_803BFB90 = lbl_803BFB9C;
        return;
    case 1:
        if (retry) {
            fn_8007A8FC();
            return;
        }
        lbl_803BFB90 = lbl_803BFBAC;
        return;
    case 3:
        lbl_803BFB90 = lbl_803BFBA8;
        return;
    case 4:
        lbl_803BFB90 = lbl_803BFBB0;
        return;
    case 5:
        lbl_803BFB90 = lbl_803BFBB4;
        return;
    case 9:
        lbl_803BFB90 = lbl_803BFBBC;
        return;
    case 6:
        lbl_803BFB90 = lbl_803BFBC0;
        return;
    case 7:
        lbl_803BFB90 = lbl_803BFBD4;
        return;
    case 10:
        lbl_803BFB90 = lbl_803BFBDC;
        return;
    case 0xB:
        lbl_803BFB90 = lbl_803BFBE0;
        return;
    case 0xF:
        lbl_803BFB90 = lbl_803BFBE8;
        return;
    }
    ELEM_ASSERT(1085, !"Weird status back from checkCardsForSaving");
}

void fn_80071D74()  // chronicles: which movies are unlocked
{
    int r = fn_800C6E34();
    fn_800C6ED8(r);
    switch (r) {
    case 0:
    case 2:
        for (int i = 0; i < 3; i++) {
            lbl_802CF938[i] = 0;
            for (int j = 0; j < 4; j++) {
                lbl_802CF938[i] = (lbl_802CF938[i] != 0) | (fn_800C6E18(j)->unk10670[i] != 0);
            }
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
        for (int i = 0; i < 3; i++) {
            lbl_802CF938[i] = 0;
        }
        break;
    case 0xF:
        lbl_803BFB90 = lbl_803BFBE4;  // overwritten below
        break;
    default:
        ELEM_ASSERT(1144, !"Weird status back from checkCardsForLoading");
        break;
    }
    lbl_803BFB90 = lbl_803BFC0C;
}

void fn_80071EF0()  // load game: checks the cards for loading
{
    int r = fn_800C6E34();
    fn_800C6ED8(r);
    switch (r) {
    case 0:
    case 2:
        for (int i = 0; i < 4; i++) {
            Struct_800C6E18* s = fn_800C6E18(i);
            lbl_802CF928[i] = s->unk0;
            lbl_802CF918[i] = s->unk1066E;
        }
        lbl_803BFB90 = lbl_803BFBA0;
        return;
    case 1:
        lbl_803BFB90 = lbl_803BFBAC;
        return;
    case 3:
        lbl_803BFB90 = lbl_803BFBA8;
        return;
    case 4:
        lbl_803BFB90 = lbl_803BFBB0;
        return;
    case 5:
        lbl_803BFB90 = lbl_803BFBB8;
        return;
    case 9:
        lbl_803BFB90 = lbl_803BFBBC;
        return;
    case 6:
        lbl_803BFB90 = lbl_803BFBC0;
        return;
    case 7:
        lbl_803BFB90 = lbl_803BFBD4;
        return;
    case 10:
        lbl_803BFB90 = lbl_803BFBDC;
        return;
    case 0xB:
        lbl_803BFB90 = lbl_803BFBE0;
        return;
    case 0xF:
        lbl_803BFB90 = lbl_803BFBE4;
        return;
    }
    ELEM_ASSERT(1228, !"Weird status back from checkCardsForLoading");
}

void fn_8007A2D8()  // new game
{
    fn_80071B9C(0);
}

void fn_8007A2FC()  // options
{
    lbl_803BFB90 = lbl_803BFBA4;
}

void fn_8007A308(int value)  // the music volume
{
    ConfigTable cfg("settings");
    float v[4];
    v[0] = 0.0f;
    v[1] = cfg.getFloat("musicLow", 0.3f);
    v[2] = cfg.getFloat("musicMed", 0.6f);
    v[3] = cfg.getFloat("musicHi", 1.0f);
    fn_80096E84(v[value], &lbl_802D0F00);
}

void fn_800720B0()  // "default": resets the options
{
    fn_80079488(lbl_803BFBA4)->fn_80079FF4();
}

void fn_80072194(int value)  // the sound volume
{
    ConfigTable cfg("settings");
    float v[4];
    v[0] = 0.0f;
    v[1] = cfg.getFloat("soundLow", 0.3f);
    v[2] = cfg.getFloat("soundMed", 0.6f);
    v[3] = cfg.getFloat("soundHi", 1.0f);
    fn_80096E18(v[value], &lbl_802D0F00);
    if (value) {
        fn_80079434("frontend/soundtest");
    }
}

void fn_8007A3C4(int value)  // rumble
{
    ConfigTable cfg("settings");
    float v[2];
    v[0] = 0.0f;
    v[1] = cfg.getFloat("rumbleHi", 1.0f);
    lbl_802D0F00.unk8 = v[value];
}

void fn_8007A444()  // loads slot 1
{
    lbl_803BE6E4 = 0;
    if (lbl_802CF928[0]) {
        fn_800C35D8(0);
    } else {
        lbl_803BFB90 = lbl_803BFBD0;
    }
}

void fn_8007A48C()
{
    lbl_803BE6E4 = 1;
    if (lbl_802CF928[1]) {
        fn_800C35D8(1);
    } else {
        lbl_803BFB90 = lbl_803BFBD0;
    }
}

void fn_8007A4D4()
{
    lbl_803BE6E4 = 2;
    if (lbl_802CF928[2]) {
        fn_800C35D8(2);
    } else {
        lbl_803BFB90 = lbl_803BFBD0;
    }
}

void fn_8007A51C()
{
    lbl_803BE6E4 = 3;
    if (lbl_802CF928[3]) {
        fn_800C35D8(3);
    } else {
        lbl_803BFB90 = lbl_803BFBD0;
    }
}

void fn_8007A564(Class_800796B8* item, int slot)  // a load slot's progress
{
    ConfigTable cfg("frontend");
    if (!lbl_802CF928[slot]) {
        const char* s = cfg.getString("progress_unused", "Unused");
        item->unk22C = s;
    } else {
        fn_8007B264(item->unk22C.mText, cfg.getString("progress_complete", "%d%% Complete"), lbl_802CF918[slot]);
    }
}

void fn_8007A634(Class_800796B8* item, int slot)  // a save slot's progress
{
    ConfigTable cfg("frontend");
    if (!lbl_802CF928[slot]) {
        const char* s = cfg.getString("progress_unused", "Unused");
        item->unk22C = s;
    } else {
        fn_8007B264(item->unk22C.mText, cfg.getString("progress_complete", "%d%% Complete"), lbl_802CF918[slot]);
    }
}

void fn_8007A704(Class_800709CC* item, int i)  // whether a movie is unlocked
{
    ConfigTable cfg("frontend");
    item->unk22C = lbl_802CF938[i];
}

void fn_8007A760()
{
    if (lbl_802CF938[0]) {
        fn_800E5238("movies/unlock_1");
    }
}

void fn_8007A798()
{
    if (lbl_802CF938[1]) {
        fn_800E5238("movies/unlock_2");
    }
}

void fn_8007A7D0()
{
    if (lbl_802CF938[2]) {
        fn_800E5238("movies/unlock_3");
    }
}

void fn_8007A808()  // saves in slot 1
{
    // Indexed by the global just stored: the original's `lwzx` uses the register holding the 0.
    lbl_803BE6E4 = 0;
    if (lbl_802CF928[lbl_803BE6E4]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A83C()
{
    lbl_803BE6E4 = 1;
    if (lbl_802CF928[lbl_803BE6E4]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A86C()
{
    lbl_803BE6E4 = 2;
    if (lbl_802CF928[lbl_803BE6E4]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A89C()
{
    lbl_803BE6E4 = 3;
    if (lbl_802CF928[lbl_803BE6E4]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A8CC()  // plays without saving
{
    lbl_803BFB90 = lbl_803BFBC8;
}

void fn_8007A8D8()
{
    lbl_803BFB90 = lbl_803BFBEC;
}

void fn_8007A8E4()
{
    lbl_803BFB90 = lbl_803BFBF0;
}

void fn_8007A8F0()  // back to the main page
{
    lbl_803BFB90 = lbl_803BFB94;
}

void fn_8007A8FC()  // makes the save file
{
    fn_800C59A4();
    int done;
    if (!fn_800C5AC0(0, &done)) {
        lbl_803BFB90 = lbl_803BFBF4;
    } else if (done) {
        lbl_803BFB90 = lbl_803BFB9C;
    } else {
        lbl_803BFB88 = getTaskManager()->mFrame;
        lbl_803BFB90 = lbl_803BFB98;
    }
}

void fn_8007A968()
{
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A974()
{
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A980()  // formats the card (saving)
{
    fn_800C6E84(0);
    int done;
    if (!fn_800C6CD4(&done)) {
        lbl_803BFB90 = lbl_803BFBFC;
    } else if (!done) {
        lbl_803BFB90 = lbl_803BFC04;
    } else {
        lbl_803BFB90 = lbl_803BFB98;
        fn_80071B9C(1);
    }
}

void fn_8007A9E8()  // formats the card (loading)
{
    fn_800C6E84(0);
    int done;
    if (!fn_800C6CD4(&done)) {
        lbl_803BFB90 = lbl_803BFBF8;
    } else if (!done) {
        lbl_803BFB90 = lbl_803BFC00;
    } else {
        lbl_803BFB90 = lbl_803BFBA0;
    }
}

void fn_8007AA40()
{
    fn_800C6EA4();
    lbl_803BFB90 = lbl_803BFB94;
}

void fn_8007AA68()  // easy (saving)
{
    fn_80084BFC();
    g_pMissionTracker->fn_80093C14(0, lbl_803BE6E4);
    fn_800C6BAC(1, lbl_803BE6E4);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = (int)&start;
}

void fn_8007AB08()  // normal (saving)
{
    fn_80084BFC();
    g_pMissionTracker->fn_80093C14(1, lbl_803BE6E4);
    fn_800C6BAC(1, lbl_803BE6E4);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = (int)&start;
}

void fn_8007ABA8()  // hard (saving)
{
    fn_80084BFC();
    g_pMissionTracker->fn_80093C14(2, lbl_803BE6E4);
    fn_800C6BAC(1, lbl_803BE6E4);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = (int)&start;
}

void fn_8007AC48()  // easy (no save)
{
    fn_80084BFC();
    g_pMissionTracker->fn_80093C14(0, lbl_803BE6E4);
    fn_800C6BAC(0, lbl_803BE6E4);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = (int)&start;
}

void fn_8007ACE8()  // normal (no save)
{
    fn_80084BFC();
    g_pMissionTracker->fn_80093C14(1, lbl_803BE6E4);
    fn_800C6BAC(0, lbl_803BE6E4);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = (int)&start;
}

void fn_8007AD88()  // hard (no save)
{
    fn_80084BFC();
    g_pMissionTracker->fn_80093C14(2, lbl_803BE6E4);
    fn_800C6BAC(0, lbl_803BE6E4);
    static LevelRequest start;
    start.mLevel.set("levels/village/intro");
    g_sim->requests->mLevelRequest = (int)&start;
}

int fn_8007AE28(Class_800710F4* page)  // saving
{
    int status;
    int r = fn_800C6C20(&status);
    fn_800C6ED8(r);
    int done = 0;
    int next = lbl_803BFB90;
    switch (r) {
    case 2:
        done = 1;
        break;
    case 4:
    case 0xF:
        next = lbl_803BFBE8;
        break;
    case 10:
        next = lbl_803BFBDC;
        break;
    case 3:
        next = lbl_803BFBA8;
        break;
    case 0xE:
        break;
    default:
        fn_800C6ED8(r);
        next = lbl_803BFBE8;
        done = 0;
        break;
    }
    lbl_803BFB90 = next;
    return done;
}

int fn_8007AEDC(Class_800710F4* page)  // formatting (loading)
{
    int done;
    if (!fn_800C6CD4(&done)) {
        lbl_803BFB90 = lbl_803BFBF8;
        return 0;
    }
    return done;
}

int fn_8007AF1C(Class_800710F4* page)  // formatting (saving)
{
    int done;
    if (!fn_800C6CD4(&done)) {
        lbl_803BFB90 = lbl_803BFBFC;
        return 0;
    }
    if (done) {
        fn_80071B9C(1);
    }
    return 0;
}

void fn_8007AF70()
{
}

int fn_8007AF74(Class_800710F4* page)
{
    return 0;
}

void fn_80072294()  // reloads the textures
{
    lbl_803BFC18 = fn_800625BC("frontend/select_violet.tif", 0);
    lbl_803BFC1C = fn_800625BC("frontend/back_blue.tif", 0);
    lbl_803BFC20 = fn_800625BC("frontend/offlomedhi.tif", 0);
    lbl_803BFC24 = fn_800625BC("frontend/offon.tif", 0);
    lbl_803BFC2C = fn_800625BC("frontend/arrow_bright.tif", 0);
    lbl_803BFC28 = fn_800625BC("frontend/arrow.tif", 0);
    g_font = (Font*)fn_800625E8("font/quagmiremedium32", 0);
    ELEM_ASSERT(1750, g_font);
    for (int i = 0; i < lbl_803BE6E0; i++) {
        lbl_802CC7C4[i].fn_8007A0C8();
    }
}

void fn_80072400()  // builds the pages
{
    // NON-MATCHING: the original calls
    // __14Class_800709CCPCcRC15Struct_80078F5CPFv_vPFP14Class_800709CCi_vi where ours inlines it;
    // ours calls fn_8006211C, fn_800625BC where the original inlines it; the original copies a
    // struct field by field where ours copies words; 1796 of 6338 instructions differ (ours has 185
    // more), starting before the call to __14Class_800FBE84PCc.
    if (lbl_803BE6FC) {
        return;
    }
    lbl_803BE6FC = 1;
    ConfigTable ui("uiSettings");
    lbl_803BE6C0 = (int)ui.getFloat("backAlonePosX", lbl_803BE6C0);
    lbl_803BE6C4 = (int)ui.getFloat("backAlonePosY", lbl_803BE6C4);
    lbl_803BE6D0 = (int)ui.getFloat("backRightPosX", lbl_803BE6D0);
    lbl_803BE6D4 = (int)ui.getFloat("backRightPosY", lbl_803BE6D4);
    lbl_803BE6C8 = (int)ui.getFloat("selectLeftPosX", lbl_803BE6C8);
    lbl_803BE6CC = (int)ui.getFloat("selectLeftPosY", lbl_803BE6CC);
    lbl_803BFB94 = fn_8007949C();
    lbl_803BFB9C = fn_8007949C();
    lbl_803BFBA0 = fn_8007949C();
    lbl_803BFBA4 = fn_8007949C();
    lbl_803BFBA8 = fn_8007949C();
    lbl_803BFBAC = fn_8007949C();
    lbl_803BFBB0 = fn_8007949C();
    lbl_803BFBB4 = fn_8007949C();
    lbl_803BFBB8 = fn_8007949C();
    lbl_803BFBBC = fn_8007949C();
    lbl_803BFBC0 = fn_8007949C();
    lbl_803BFBC4 = fn_8007949C();
    lbl_803BFBC8 = fn_8007949C();
    lbl_803BFBCC = fn_8007949C();
    lbl_803BFBD0 = fn_8007949C();
    lbl_803BFBD4 = fn_8007949C();
    lbl_803BFBD8 = fn_8007949C();
    lbl_803BFBDC = fn_8007949C();
    lbl_803BFBE0 = fn_8007949C();
    lbl_803BFBE8 = fn_8007949C();
    lbl_803BFBE4 = fn_8007949C();
    lbl_803BFBEC = fn_8007949C();
    lbl_803BFBF0 = fn_8007949C();
    lbl_803BFBF4 = fn_8007949C();
    lbl_803BFBFC = fn_8007949C();
    lbl_803BFBF8 = fn_8007949C();
    lbl_803BFC04 = fn_8007949C();
    lbl_803BFC00 = fn_8007949C();
    lbl_803BFB98 = fn_8007949C();
    lbl_803BFC08 = fn_8007949C();
    lbl_803BFC0C = fn_8007949C();
    lbl_803BFC10 = fn_8007949C();
    lbl_803BFC14 = fn_8007949C();
    lbl_803BFC18 = fn_800625BC("frontend/select_violet.tif", 0);
    lbl_803BFC1C = fn_800625BC("frontend/back_blue.tif", 0);
    lbl_803BFC20 = fn_800625BC("frontend/new/offlomedhi.tif", 0);
    lbl_803BFC24 = fn_800625BC("frontend/new/offlomedhi.tif", 0);
    lbl_803BFC2C = fn_800625BC("frontend/arrow_bright.tif", 0);
    lbl_803BFC28 = fn_800625BC("frontend/arrow.tif", 0);

    Class_800710F4* page;
    page = &lbl_802CC7C4[lbl_803BFB94];
    page->fn_8007113C(new Class_80079584("newgame", Struct_80078F5C(192.0f, 96.0f), fn_8007A2D8));
    page->fn_8007113C(new Class_80079584("loadgame", Struct_80078F5C(192.0f, 96.0f), fn_80071EF0));
    page->fn_8007113C(new Class_80079584("chronicles", Struct_80078F5C(192.0f, 96.0f), fn_80071D74));
    page->fn_8007113C(new Class_80079584("options", Struct_80078F5C(192.0f, 96.0f), fn_8007A2FC));
    page->fn_80079F58(-230.0f, 90.0f, -96.0f);
    page->fn_80079EE8(-1);
    page->unk0 = -1;

    page = &lbl_802CC7C4[lbl_803BFBA4];
    ConfigTable settings("settings");
    unsigned int music = 2;
    music = (int)settings.getFloat("defaultMusic", music);
    unsigned int sound = 3;
    sound = (int)settings.getFloat("defaultSound", sound);
    int rumble = 1;
    rumble = (int)settings.getFloat("defaultRumble", rumble);
    page->fn_8007113C(new Class_80079808("music", Struct_80078F5C(192.0f, 96.0f), music, fn_8007A308));
    page->fn_8007113C(new Class_80079808("sound", Struct_80078F5C(192.0f, 96.0f), sound, fn_80072194));
    page->fn_8007113C(new Class_800799F4("rumble", Struct_80078F5C(192.0f, 96.0f), rumble, fn_8007A3C4));
    page->fn_8007113C(new Class_80079584("default", Struct_80078F5C(192.0f, 96.0f), fn_800720B0));
    page->fn_800719AC(-250.0f, 120.0f, -200.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBA0];
    page->fn_8007A1F8("game_title");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 133.0f));
    page->fn_8007113C(new Class_800796B8("slot_1", Struct_80078F5C(168.0f, 84.0f), fn_8007A444, fn_8007A564, 0));
    page->fn_8007113C(new Class_800796B8("slot_2", Struct_80078F5C(168.0f, 84.0f), fn_8007A48C, fn_8007A564, 1));
    page->fn_8007113C(new Class_800796B8("slot_3", Struct_80078F5C(168.0f, 84.0f), fn_8007A4D4, fn_8007A564, 2));
    page->fn_8007113C(new Class_800796B8("slot_4", Struct_80078F5C(168.0f, 84.0f), fn_8007A51C, fn_8007A564, 3));
    page->fn_800719AC(-255.0f, 21.0f, -150.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFB9C];
    page->fn_8007A1F8("game_title");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 133.0f));
    page->fn_8007113C(new Class_800796B8("slot_1", Struct_80078F5C(168.0f, 84.0f), fn_8007A808, fn_8007A634, 0));
    page->fn_8007113C(new Class_800796B8("slot_2", Struct_80078F5C(168.0f, 84.0f), fn_8007A83C, fn_8007A634, 1));
    page->fn_8007113C(new Class_800796B8("slot_3", Struct_80078F5C(168.0f, 84.0f), fn_8007A86C, fn_8007A634, 2));
    page->fn_8007113C(new Class_800796B8("slot_4", Struct_80078F5C(168.0f, 84.0f), fn_8007A89C, fn_8007A634, 3));
    page->fn_800719AC(-255.0f, 21.0f, -150.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBA8];
    page->fn_8007A1F8("no_space");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 55.0f));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -140.0f, -200.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBAC];
    page->fn_8007A1F8("new_game_query");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 110.0f));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A8FC));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -60.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBB0];
    page->fn_8007A1F8("no_cards");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 120.0f));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBB4];
    page->fn_8007A1F8("format_card");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 110.0f));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("format", Struct_80078F5C(192.0f, 96.0f), fn_8007A980));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -40.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBB8];
    page->fn_8007A1F8("format_card");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 110.0f));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("format", Struct_80078F5C(192.0f, 96.0f), fn_8007A9E8));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -40.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBBC];
    page->fn_8007A1F8("bad_savegame");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 105.0f));
    page->fn_8007113C(new Class_80079584("ok", Struct_80078F5C(192.0f, 96.0f), fn_8007AA40));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBC4];
    page->fn_8007A1F8("select_difficulty");
    page->fn_8007A2C4(Struct_80078F5C(-134.0f, 150.0f));
    page->fn_8007113C(new Class_80079584("easy", Struct_80078F5C(192.0f, 96.0f), fn_8007AA68));
    page->fn_8007113C(new Class_80079584("normal", Struct_80078F5C(192.0f, 96.0f), fn_8007AB08));
    page->fn_8007113C(new Class_80079584("hard", Struct_80078F5C(192.0f, 96.0f), fn_8007ABA8));
    page->fn_800719AC(-230.0f, 40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBC8];
    page->fn_8007A1F8("select_difficulty");
    page->fn_8007A2C4(Struct_80078F5C(-134.0f, 150.0f));
    page->fn_8007113C(new Class_80079584("easy", Struct_80078F5C(192.0f, 96.0f), fn_8007AC48));
    page->fn_8007113C(new Class_80079584("normal", Struct_80078F5C(192.0f, 96.0f), fn_8007ACE8));
    page->fn_8007113C(new Class_80079584("hard", Struct_80078F5C(192.0f, 96.0f), fn_8007AD88));
    page->fn_800719AC(-230.0f, 40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBCC];
    page->fn_8007A1F8("overwrite_query");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 120.0f));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A974));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB9C;

    page = &lbl_802CC7C4[lbl_803BFBD0];
    page->fn_8007A1F8("cant_load_empty_slot");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 120.0f));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A968));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBC0];
    page->fn_8007A1F8("strange_device");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 105.0f));
    page->fn_8007113C(new Class_80079584("ok", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBD8];
    page->fn_8007A1F8("wrong_language");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 105.0f));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("format", Struct_80078F5C(192.0f, 96.0f), fn_8007A8E4));
    page->fn_800719AC(-230.0f, -50.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBD4];
    page->fn_8007A1F8("wrong_language");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 105.0f));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("format", Struct_80078F5C(192.0f, 96.0f), fn_8007A8D8));
    page->fn_800719AC(-230.0f, -50.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBDC];
    page->fn_8007A1F8("broken_card");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 105.0f));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -70.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBE8];
    page->fn_8007A1F8("failed_making_savefile");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 120.0f));
    page->fn_8007113C(new Class_80079584("ok", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBE4];
    page->fn_8007A1F8("failed_loading_savefile");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 120.0f));
    page->fn_8007113C(new Class_80079584("ok", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBE0];
    page->fn_8007A1F8("corrupt_file");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 120.0f));
    page->fn_8007113C(new Class_80079584("ok", Struct_80078F5C(192.0f, 96.0f), fn_8007AA40));
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBEC];
    page->fn_8007A1F8("will_delete_query");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 90.0f));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A9E8));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBF0];
    page->fn_8007A1F8("will_delete_query");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 90.0f));
    page->fn_8007113C(new Class_80079584("yes", Struct_80078F5C(192.0f, 96.0f), fn_8007A980));
    page->fn_8007113C(new Class_80079584("no", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBF4];
    page->fn_8007A1F8("failed_making_savefile");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 90.0f));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFB98];
    page->fn_8007A1F8("saving_wait");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 30.0f));
    page->unk0 = lbl_803BFB9C;
    page->unk4 = fn_8007AE28;
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_load_00", 15, 5);
        p->unk4 = Struct_80078F5C(-20.0f, -145.0f);
        page->fn_8007113C(p);
    }

    page = &lbl_802CC7C4[lbl_803BFC00];
    page->fn_8007A1F8("formatting_wait");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 30.0f));
    page->unk0 = lbl_803BFB94;
    page->unk4 = fn_8007AEDC;
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_load_00", 15, 5);
        p->unk4 = Struct_80078F5C(-20.0f, -140.0f);
        page->fn_8007113C(p);
    }

    page = &lbl_802CC7C4[lbl_803BFC04];
    page->fn_8007A1F8("formatting_wait");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 30.0f));
    page->unk0 = lbl_803BFB94;
    page->unk4 = fn_8007AF1C;
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_load_00", 15, 5);
        p->unk4 = Struct_80078F5C(-20.0f, -140.0f);
        page->fn_8007113C(p);
    }

    page = &lbl_802CC7C4[lbl_803BFBF8];
    page->fn_8007A1F8("failed_formatting_card");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 90.0f));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBFC];
    page->fn_8007A1F8("failed_formatting_card");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 90.0f));
    page->fn_8007113C(new Class_80079584("retry", Struct_80078F5C(192.0f, 96.0f), fn_8007A8F0));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(192.0f, 96.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFC08];
    page->fn_8007A1F8("autosave_instructions");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 70.0f));
    page->fn_8007113C(new Class_80079584("ok", Struct_80078F5C(192.0f, 96.0f), fn_8007A968));
    page->fn_800719AC(-230.0f, -115.0f, -160.0f);
    page->fn_80079EE8(-1);
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_save_00", 15, 5);
        p->unk4 = Struct_80078F5C(90.0f, -120.0f);
        page->fn_80071294(p);
    }
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFC0C];
    page->fn_8007A1F8("unlockable_chronicles");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 160.0f));
    page->fn_8007113C(new Class_800709CC("unlockable_1", Struct_80078F5C(160.0f, 80.0f), fn_8007A760, fn_8007A704, 0));
    page->fn_8007113C(new Class_800709CC("unlockable_2", Struct_80078F5C(160.0f, 80.0f), fn_8007A798, fn_8007A704, 1));
    page->fn_8007113C(new Class_800709CC("unlockable_3", Struct_80078F5C(160.0f, 80.0f), fn_8007A7D0, fn_8007A704, 2));
    page->fn_800719AC(-230.0f, 50.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFC10];
    page->fn_8007A1F8("xbox_dashboard");
    page->fn_8007A2C4(Struct_80078F5C(0.0f, 70.0f));
    page->fn_8007113C(new Class_80079584("no_save", Struct_80078F5C(160.0f, 80.0f), fn_8007A8CC));
    page->fn_800719AC(-230.0f, -115.0f, -160.0f);
    page->fn_80079EE8(-1);
    lbl_803BFB90 = lbl_803BFB94;
    page->unk0 = lbl_803BFC14;
    (lbl_802CC7C4[lbl_803BFC14]).unk4 = fn_8007AF74;
}

void fn_80078424()  // draws the safe areas
{
    // NON-MATCHING: 30 of 142 instructions differ, starting before the call to setImmediateMaterial.
    if (lbl_803BFFC0.getValue()) {
        Size2D s = getScreenSize();
        float h = s.mHeight * 0.5;
        float hi = h * 0.8f;
        float w = s.mWidth * 0.5;
        float wi = w * 0.8f;
        setImmediateMaterial(Vec4(1.0f, 0.0f, 0.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-w, -h, w + w, h - hi);
        addRect(-w, hi, w + w, h - hi);
        addRect(-w, -hi, w - wi, hi + hi);
        addRect(wi, -hi, w - wi, hi + hi);
    }
    if (lbl_803BFFBC.getValue()) {
        Size2D s = getScreenSize();
        float h = s.mHeight * 0.5;
        float hi = h * 0.9f;
        float w = s.mWidth * 0.5;
        float wi = w * 0.9f;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 0.5f), 0, 0.0f, 0xC0000, 0);
        addRect(-w, -h, w + w, h - hi);
        addRect(-w, hi, w + w, h - hi);
        addRect(-w, -hi, w - wi, hi + hi);
        addRect(wi, -hi, w - wi, hi + hi);
    }
}

void fn_8007AF7C()  // draws the menu
{
    fn_80078424();
    lbl_803BFB8C = (float)lbl_803BE6D8 / ((float)lbl_803BE6DC * 0.5f);
    if (1.0f < lbl_803BFB8C) {
        lbl_803BFB8C = 2.0f - lbl_803BFB8C;
    }
    lbl_803BE6D8 = (lbl_803BE6D8 + 1) % lbl_803BE6DC;
    lbl_802CC7C4[lbl_803BFB90].fn_800716B4();
}

void Class_800710F4::fn_8007865C()
{
    if (--unk128 < 0) {
        unk128 = 0;
    } else {
        fn_80079434("frontend/change");
    }
    fn_80079EE8(-1);
}

void Class_800710F4::fn_80078740()
{
    unsigned int n = unk108.size();
    if (++unk128 >= n) {
        unk128 = n - 1;
    } else {
        fn_80079434("frontend/change");
    }
    fn_80079EE8(-1);
}

void Class_800710F4::fn_8007B044()
{
    if (unk128 < unk108.size()) {
        unk108[unk128]->fn_80092EDC();
        fn_80079434("frontend/select");
    }
}

void Class_800710F4::fn_8007B0D8()
{
    if (unk128 >= unk108.size()) {
        return;
    }
    if (unk0 < 0) {
        return;
    }
    lbl_803BFB90 = unk0;
}

void Class_800710F4::fn_8007B108()
{
    if (unk128 < unk108.size()) {
        unk108[unk128]->fn_80092ED4();
    }
}

void Class_800710F4::fn_8007B160()
{
    if (unk128 < unk108.size()) {
        unk108[unk128]->fn_80092ED8();
    }
}

int fn_80078834()  // moves through the menu with the pad
{
    // NON-MATCHING: the original calls Class_800710F4::fn_8007865C where ours inlines it; ours
    // calls fn_8000E4A4, playSoundOnce where the original inlines it; the original's stack frame is
    // 0x8 bytes smaller; an if/else is laid out the other way round; 132 of 284 instructions differ
    // (ours has 40 more), starting before the call to getPad.
    float t = 0.05f;
    int moved = 0;
    PadState* pad = getPad(lbl_803BFF44);
    Class_800710F4* page = &lbl_802CC7C4[lbl_803BFB90];
    std::vector<Class_80098D7C*>::iterator it;
    for (it = page->unk108.begin(); it != page->unk108.end(); it++) {
        (*it)->fn_80062104();
    }
    for (it = page->unk118.begin(); it != page->unk118.end(); it++) {
        (*it)->fn_80062104();
    }
    if (page->unk4 ? page->unk4(page) : 0) {
        lbl_803BFB90 = page->unk0;
    }
    if (page->unk4) {
        return moved;
    }
    if (fn_80078834_inline(pad, 0)) {
        page->fn_8007B044();
    } else if (fn_80078834_inline(pad, 1)) {
        page->fn_8007B0D8();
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
                    page->fn_8007B108();
                } else if (s.mX > t) {
                    pushed[i] = 1;
                    page->fn_8007B160();
                } else if (s.mY < -t) {
                    pushed[i] = 1;
                    page->fn_80078740();
                } else if (s.mY > t) {
                    pushed[i] = 1;
                    page->fn_8007865C();
                } else {
                    continue;
                }
                moved = 1;
            }
        }
        return moved;
    }
    return 1;
}

void fn_80078C04()  // back to the main page
{
    // NON-MATCHING: 29 of 86 instructions differ (ours has 5 more).
    int i = lbl_803BFB94;
    lbl_803BFB90 = i;
    lbl_802CC7C4[i].fn_80079FF4();
    lbl_802CC7C4[i].fn_80079EE8(-1);
}

inline void fn_8007B264(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x28, fmt, ap);
    va_end(ap);
    buf[0x27] = 0;
}

#include "elem/unk_static48.h"

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource

inline void* fn_8000E4A4(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

inline void* fn_800625E8(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

#include "elem/unk_static88.h"
