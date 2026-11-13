#line 2 "c:/ad/jack/src/jackmain/frontend.cpp"
// The front end: the title menu's pages (new game, load and save slots, options, the memory card
// messages, the unlockable movies), their items and the code that moves through them. All names
// are placeholders (see CLAUDE.md).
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
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"
#include "elem/unk_80183234.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8009247C.h"
#include "jackmain/options.h"
#include "jackmain/savegame.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

namespace mc {
enum Slot { SLOT_A, SLOT_B };
}

class Class_8013EA5C;
class Class_800F04A4;
struct Struct_801500D4_Data;
void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture (jackmain/cardmenu.cpp)
void* fn_800625E8(const char* name, Class_8013EA5C* a);  // a font
void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource
int fn_801451FC(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c, const Vec& p);  // plays it
void fn_8015DA50(float a, const Vec4& color, void* tex, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a textured rectangle
void fn_8015E3B8();  // draws the batch
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
void fn_8014F78C(mc::Slot slot, int* out);  // a card's free blocks
int fn_8014F8D0();

void fn_80084BFC();
void fn_80093C14(void* tracker, int difficulty, int slot);
void fn_800E5238(const char* name);  // plays a movie


extern int lbl_803BFF44;    // the player's pad
extern void* g_pMissionTracker;  // the mission tracker
extern Class_80183234 lbl_803BFFC0;  // shows the title safe area
extern Class_80183234 lbl_803BFFBC;  // shows the action safe area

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
Class_800FFE88* g_font = 0;  // jackmain/unk_8009247C.cpp uses it too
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

Class_80183234 lbl_803BFB84("draw frontend titles", 1, 0, 2, 0);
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

// An item: a texture and a bright one by name, and what choosing it does
class Class_80079584 : public Class_80098D7C {
public:
    Class_80079584(const char* name, const Struct_80078F5C& size, void (*fn)())
    {
        unk10 = fn;
        unk11C[0] = 0;
        unk1C[0] = 0;
        unk21C = size;
        fn_8006211C(unk1C, "frontend/%s.tif", name);
        fn_8006211C(unk11C, "frontend/%s_bright.tif", name);
        unk14 = fn_800625BC(unk1C, 0);
        unk18 = fn_800625BC(unk11C, 0);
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
        unk14 = fn_800625BC(unk1C, 0);
        unk18 = fn_800625BC(unk11C, 0);
    }
    virtual int fn_8006210C() { return 1; }

    void (*unk10)();  // called when it is chosen
    void* unk14;  // dark
    void* unk18;  // bright
    char unk1C[0x100];
    char unk11C[0x100];
    Struct_80078F5C unk21C;  // size
};

void Class_80079584::fn_800616B8()
{
    // NON-MATCHING: first draft
    if (!unk0) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk21C.unk0, unk21C.unk4);
    } else {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk21C.unk0, unk21C.unk4);
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk18, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk21C.unk0, unk21C.unk4);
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
        unk22C[0] = 0;
    }
    virtual void fn_800616B8();
    virtual void fn_80062104() { unk224(this, unk228); }

    void (*unk224)(Class_800796B8* item, int arg);  // fills in the text
    int unk228;
    char unk22C[0x28];  // the text
};

void Class_800796B8::fn_800616B8()
{
    // NON-MATCHING: first draft
#line 268
    ELEM_ASSERT(g_font);
    fn_801002D4(g_font, &Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    float off[2] = {2.0f, 32.0f};
    Struct_80078F5C at;
    at.unk0 = unk4 + off[0] + unk21C.unk0;
    at.unk4 = unk8 + off[1];
    fn_80078F5C(1.0f, g_font, at, (const char*)unk22C);
    float a = lbl_803BFB8C;
    if (!unk0) {
        a = 1.0f;
    }
#line 287
    ELEM_ASSERT(g_font);
    fn_801002D4(g_font, &Vec4(1.0f, 1.0f, 0.0f, a));
    float off2[2] = {0.0f, 34.0f};
    at.unk0 = unk4 + off2[0] + unk21C.unk0;
    at.unk4 = unk8 + off2[1];
    fn_80078F5C(1.0f, g_font, at, (const char*)unk22C);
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
        unk14 = fn_800625BC(unk1C, 0);
        unk18 = fn_800625BC(unk11C, 0);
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
    // NON-MATCHING: first draft
    unk224 = update;
    unk228 = arg;
    unk338[0] = 0;
    unk238[0] = 0;
    fn_8006211C(unk238, "frontend/%s_grey.tif", name);
    fn_8006211C(unk338, "frontend/%s_bright_grey.tif", name);
    unk230 = fn_800625BC(unk238, 0);
    unk234 = fn_800625BC(unk338, 0);
}

void Class_800709CC::fn_800616B8()
{
    // NON-MATCHING: first draft
    if (unk22C) {
        Class_80079584::fn_800616B8();
        return;
    }
    if (!unk0) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk230, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk21C.unk0, unk21C.unk4);
    } else {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk230, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk21C.unk0, unk21C.unk4);
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk234, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk21C.unk0, unk21C.unk4);
    }
}

// A setting with four values (off, low, medium, high), changed with left and right
class Class_80079808 : public Class_80098D7C {
public:
    Class_80079808(const char* name, const Struct_80078F5C& size, int value, void (*fn)(int))
    {
        unk1C = size;
        unk28 = value;
        unk24 = value;
        unk12C[0] = 0;
        unk2C[0] = 0;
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
    // NON-MATCHING: first draft
    if (!unk0) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk1C.unk0, unk1C.unk4);
    } else {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk1C.unk0, unk1C.unk4);
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk18, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk1C.unk0, unk1C.unk4);
    }
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC20, 0xC0000, 0);
    fn_8015E284(unk4, unk8 - lbl_803BE6F4, unk1C.unk0, unk1C.unk4);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC28, 0xC0000, 0);
    fn_8015E284(unk4 + lbl_802621A0[unk24], unk8 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    if (unk0) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), lbl_803BFC2C, 0xC0000, 0);
        fn_8015E284(unk4 + lbl_802621A0[unk24], unk8 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    }
}

// A setting that is off or on
class Class_800799F4 : public Class_80098D7C {
public:
    Class_800799F4(const char* name, const Struct_80078F5C& size, int value, void (*fn)(int))
    {
        unk1C = size;
        unk28 = value;
        unk24 = value;
        unk12C[0] = 0;
        unk2C[0] = 0;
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
    // NON-MATCHING: first draft
    if (!unk0) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk1C.unk0, unk1C.unk4);
    } else {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk1C.unk0, unk1C.unk4);
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), unk18, 0xC0000, 0);
        fn_8015E284(unk4, unk8, unk1C.unk0, unk1C.unk4);
    }
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC24, 0xC0000, 0);
    fn_8015E284(unk4, unk8 - lbl_803BE6F4, unk1C.unk0, unk1C.unk4);
    fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC28, 0xC0000, 0);
    fn_8015E284(unk4 + lbl_803BE6EC[unk24], unk8 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    if (unk0) {
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, lbl_803BFB8C), lbl_803BFC2C, 0xC0000, 0);
        fn_8015E284(unk4 + lbl_803BE6EC[unk24], unk8 - lbl_803BE6F4 + lbl_803BE6F8, 24.0f, 24.0f);
    }
}

// An animation: numbered textures shown one after the other (the "please wait" Jack)
class Class_80079BE0 : public Class_80098D7C {
public:
    Class_80079BE0(const char* name, int frames, int rate)
    {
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
    virtual void fn_800616B8()
    {
        if (unkBC) {
            fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), unkBC, 0xC0000, 0);
            fn_8015E284(unk4, unk8, 64.0f, 64.0f);
        }
    }
    virtual void fn_80062104();

    int unk10;  // textures
    int unk14;  // frames shown
    int unk18;  // frames per texture
    char unk1C[0x50];  // the name
    char unk6C[0x50];
    void* unkBC;  // the texture shown
};

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    // NON-MATCHING: first draft
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

inline void Class_80079BE0::fn_80062104()
{
    fn_8006523C(unk6C, "%s%02d.tif", unk1C, unk14 / unk18);
    unkBC = fn_800625BC(unk6C, 0);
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
    char unk8[0x100];  // title
    std::vector<Class_80098D7C*> unk108;  // items
    std::vector<Class_80098D7C*> unk118;  // things that are only drawn
    int unk128;  // selected
    Struct_80078F5C unk12C;  // where the title goes
};

Class_800710F4 lbl_802CC7C4[41];

// Whether a button went down this frame
static inline int fn_80078834_inline(Class_80199134* pad, int i)
{
    if (pad->unk18[i] > 0.0f && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

void fn_80079434(const char* name)  // plays a sound
{
    void* s = fn_8000E4A4(name, 0);
    if (s) {
        fn_801451FC((const Struct_801500D4_Data*)s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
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
    // NON-MATCHING: first draft
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

Class_800710F4::Class_800710F4()
{
    // NON-MATCHING: first draft
    unk4 = 0;
    unk8[0] = 0;
}

void Class_800710F4::fn_8007113C(Class_80098D7C* item)
{
    // NON-MATCHING: first draft
    unk108.push_back(item);
}

void Class_800710F4::fn_80071294(Class_80098D7C* thing)
{
    // NON-MATCHING: first draft
    unk118.push_back(thing);
}

void Class_800710F4::fn_800713EC()
{
    // NON-MATCHING: first draft
    if (!lbl_803BFB84.fn_80183234_inline()) {
        return;
    }
    int lines = 0;
    for (const char* p = unk8; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    float y = (float)lines * 48.0f * 0.5f;
    const char* s = unk8;
    while (s) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        int numChars = e - s;
#line 768
        ELEM_ASSERT(numChars>0);
        char* line = new char[numChars + 1];
        strncpy(line, s, numChars);
        line[numChars] = 0;
        float w = g_font->fn_801003C8(line);
        fn_801002D4(g_font, &Vec4(0.0f, 0.0f, 0.0f, 1.0f));
        Struct_80078F5C at;
        at.unk0 = -w * 0.5f + unk12C.unk0 + 2.0f;
        at.unk4 = y + unk12C.unk4 + -2.0f;
        fn_80078F5C(1.0f, g_font, at, line);
        fn_801002D4(g_font, &Vec4(1.0f, 1.0f, 0.0f, 1.0f));
        at.unk0 = -w * 0.5f + unk12C.unk0;
        at.unk4 = y + unk12C.unk4;
        fn_80078F5C(1.0f, g_font, at, line);
        delete[] line;
        y -= 48.0f;
        s = *e ? e + 1 : 0;
    }
    fn_8015E3B8();
}

void Class_800710F4::fn_800716B4()
{
    // NON-MATCHING: first draft
    std::vector<Class_80098D7C*>::iterator it;
    for (it = unk108.begin(); it != unk108.end(); it++) {
        (*it)->fn_800616B8();
    }
    for (it = unk118.begin(); it != unk118.end(); it++) {
        (*it)->fn_800616B8();
    }
    if (strlen(unk8)) {
        fn_800713EC();
    }
    if (!unk4) {
        if (unk0 < 0 || unk0 == lbl_803BFC14) {
            if (unk108[unk128]->fn_8006210C()) {
                fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0xC0000, 0);
                fn_8015E284(lbl_803BE6C0, lbl_803BE6C4, 128.0f, 64.0f);
            }
        } else {
            fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC1C, 0xC0000, 0);
            fn_8015E284(lbl_803BE6D0, lbl_803BE6D4, 128.0f, 64.0f);
            if (unk108[unk128]->fn_8006210C()) {
                fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_803BFC18, 0xC0000, 0);
                fn_8015E284(lbl_803BE6C8, lbl_803BE6CC, 128.0f, 64.0f);
            }
        }
    }
    fn_8015E3B8();
}

void Class_800710F4::fn_800719AC(float x, float y0, float y1)
{
    // NON-MATCHING: first draft
    unsigned int n = unk108.size();
    if (n == 1) {
        float y = (y0 + y1) * 0.5f;
        unk108[0]->unk4 = x;
        unk108[0]->unk8 = y;
        return;
    }
    float d = (float)(n - 1);
    for (int i = 0; i < unk108.size(); i++) {
        unk108[i]->unk4 = x;
        unk108[i]->unk8 = (y1 - y0) / d * (float)i + y0;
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
        unk108[i]->unk4 = x;
        unk108[i]->unk8 = dy * (float)i + y;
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
    Class_800FBE84 cfg("frontend");
    char buf[0x50];
    buf[0] = 0;
    const char* s = cfg.fn_800FC2A4(key, key);
    if (s) {
        fn_80191BC0(unk8, s, 0x100);
    } else {
        unk8[0] = 0;
    }
    fn_8006523C(buf, "gc_%s", key);
    fn_8006211C(unk8, cfg.fn_800FC2A4(buf, unk8), arg);
}

void Class_800710F4::fn_8007A1F8(const char* key)
{
    Class_800FBE84 cfg("frontend");
    char buf[0x50];
    buf[0] = 0;
    const char* s = cfg.fn_800FC2A4(key, key);
    if (s) {
        fn_80191BC0(unk8, s, 0x100);
    } else {
        unk8[0] = 0;
    }
    fn_8006523C(buf, "gc_%s", key);
    s = cfg.fn_800FC2A4(buf, unk8);
    if (s) {
        fn_80191BC0(unk8, s, 0x100);
    } else {
        unk8[0] = 0;
    }
}

void Class_800710F4::fn_8007A2C4(const Struct_80078F5C& pos)
{
    unk12C = pos;
}

void fn_80071AB0()  // fills in the free blocks needed
{
    // NON-MATCHING: first draft
    int free;
    fn_8014F78C(mc::SLOT_A, &free);
    fn_8014F8D0();
    lbl_802CC7C4[lbl_803BFC10].fn_8007A130("xbox_dashboard", 0x17 - free);
}

void fn_8007A8FC();

void fn_80071B9C(int retry)  // new game: checks the cards for saving
{
    // NON-MATCHING: first draft
    int r = fn_800C3FA0(1);
    fn_800C6ED8();
    switch (r) {
    case 5:
        lbl_803BFB90 = lbl_803BFBB4;
        return;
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
    case 9:
        lbl_803BFB90 = lbl_803BFBBC;
        return;
    case 6:
        lbl_803BFB90 = lbl_803BFBC0;
        return;
    case 7:
        lbl_803BFB90 = lbl_803BFBD4;
        return;
    case 0xB:
        lbl_803BFB90 = lbl_803BFBE0;
        return;
    case 10:
        lbl_803BFB90 = lbl_803BFBDC;
        return;
    case 0xF:
        lbl_803BFB90 = lbl_803BFBE8;
        return;
    }
#line 1085
    ELEM_ASSERT(!"Weird status back from checkCardsForSaving");
}

void fn_80071D74()  // chronicles: which movies are unlocked
{
    // NON-MATCHING: first draft
    int r = fn_800C6E34();
    fn_800C6ED8();
    switch (r) {
    case 0:
    case 2:
        for (int i = 0; i < 3; i++) {
            lbl_802CF938[i] = 0;
            for (int j = 0; j < 4; j++) {
                lbl_802CF938[i] = lbl_802CF938[i] || fn_800C6E18(j)->unk10670[i];
            }
        }
        lbl_803BFB90 = lbl_803BFC0C;
        return;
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
        lbl_803BFB90 = lbl_803BFC0C;
        return;
    case 0xF:
        lbl_803BFB90 = lbl_803BFC0C;
        return;
    }
#line 1144
    ELEM_ASSERT(!"Weird status back from checkCardsForLoading");
    lbl_803BFB90 = lbl_803BFC0C;
}

void fn_80071EF0()  // load game: checks the cards for loading
{
    // NON-MATCHING: first draft
    int r = fn_800C6E34();
    fn_800C6ED8();
    switch (r) {
    case 5:
        lbl_803BFB90 = lbl_803BFBB8;
        return;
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
    case 9:
        lbl_803BFB90 = lbl_803BFBBC;
        return;
    case 6:
        lbl_803BFB90 = lbl_803BFBC0;
        return;
    case 7:
        lbl_803BFB90 = lbl_803BFBD4;
        return;
    case 0xB:
        lbl_803BFB90 = lbl_803BFBE0;
        return;
    case 10:
        lbl_803BFB90 = lbl_803BFBDC;
        return;
    case 0xF:
        lbl_803BFB90 = lbl_803BFBE4;
        return;
    }
#line 1228
    ELEM_ASSERT(!"Weird status back from checkCardsForLoading");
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
    Class_800FBE84 cfg("settings");
    float v[4];
    v[0] = 0.0f;
    v[1] = cfg.fn_800FC214("musicLow", 0.3f);
    v[2] = cfg.fn_800FC214("musicMed", 0.6f);
    v[3] = cfg.fn_800FC214("musicHi", 1.0f);
    fn_80096E84(v[value], &lbl_802D0F00);
}

void fn_800720B0()  // "default": resets the options
{
    // NON-MATCHING: first draft
    lbl_802CC7C4[lbl_803BFBA4].fn_80079FF4();
}

void fn_80072194(int value)  // the sound volume
{
    // NON-MATCHING: first draft
    Class_800FBE84 cfg("settings");
    float v[4];
    v[0] = 0.0f;
    v[1] = cfg.fn_800FC214("soundLow", 0.3f);
    v[2] = cfg.fn_800FC214("soundMed", 0.6f);
    v[3] = cfg.fn_800FC214("soundHi", 1.0f);
    fn_80096E18(v[value], &lbl_802D0F00);
    if (value) {
        fn_80079434("frontend/soundtest");
    }
}

void fn_8007A3C4(int value)  // rumble
{
    Class_800FBE84 cfg("settings");
    float v[2];
    v[0] = 0.0f;
    v[1] = cfg.fn_800FC214("rumbleHi", 1.0f);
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
    Class_800FBE84 cfg("frontend");
    if (!lbl_802CF928[slot]) {
        const char* s = cfg.fn_800FC2A4("progress_unused", "Unused");
        if (s) {
            fn_80191BC0(item->unk22C, s, 0x28);
        } else {
            item->unk22C[0] = 0;
        }
    } else {
        fn_8007B264(item->unk22C, cfg.fn_800FC2A4("progress_complete", "%d%% Complete"), lbl_802CF918[slot]);
    }
}

void fn_8007A634(Class_800796B8* item, int slot)  // a save slot's progress
{
    Class_800FBE84 cfg("frontend");
    if (!lbl_802CF928[slot]) {
        const char* s = cfg.fn_800FC2A4("progress_unused", "Unused");
        if (s) {
            fn_80191BC0(item->unk22C, s, 0x28);
        } else {
            item->unk22C[0] = 0;
        }
    } else {
        fn_8007B264(item->unk22C, cfg.fn_800FC2A4("progress_complete", "%d%% Complete"), lbl_802CF918[slot]);
    }
}

void fn_8007A704(Class_800709CC* item, int i)  // whether a movie is unlocked
{
    Class_800FBE84 cfg("frontend");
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
    lbl_803BE6E4 = 0;
    if (lbl_802CF928[0]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A83C()
{
    lbl_803BE6E4 = 1;
    if (lbl_802CF928[1]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A86C()
{
    lbl_803BE6E4 = 2;
    if (lbl_802CF928[2]) {
        lbl_803BFB90 = lbl_803BFBCC;
        return;
    }
    lbl_803BFB90 = lbl_803BFBC4;
}

void fn_8007A89C()
{
    lbl_803BE6E4 = 3;
    if (lbl_802CF928[3]) {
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
    } else if (!done) {
        lbl_803BFB88 = fn_80192DE8()->unk0;
        lbl_803BFB90 = lbl_803BFB98;
    } else {
        lbl_803BFB90 = lbl_803BFB9C;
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
    } else if (done) {
        lbl_803BFB90 = lbl_803BFBA0;
    } else {
        lbl_803BFB90 = lbl_803BFC00;
    }
}

void fn_8007AA40()
{
    fn_800C6EA4();
    lbl_803BFB90 = lbl_803BFB94;
}

// Which level to start
struct Struct_8007AA68 {
    Struct_8007AA68()
    {
        unk208[0] = 0;
        unk0[0] = 0;
        unk104[0] = 0;
    }

    char unk0[0x104];
    char unk104[0x104];  // the level
    char unk208[0x104];
};

void fn_8007AA68()  // easy (saving)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    fn_80093C14(g_pMissionTracker, 0, lbl_803BE6E4);
    fn_800C6BAC(1, lbl_803BE6E4);
    static Struct_8007AA68 start;
    fn_80191BC0(start.unk104, "levels/village/intro", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&start;
}

void fn_8007AB08()  // normal (saving)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    fn_80093C14(g_pMissionTracker, 1, lbl_803BE6E4);
    fn_800C6BAC(1, lbl_803BE6E4);
    static Struct_8007AA68 start;
    fn_80191BC0(start.unk104, "levels/village/intro", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&start;
}

void fn_8007ABA8()  // hard (saving)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    fn_80093C14(g_pMissionTracker, 2, lbl_803BE6E4);
    fn_800C6BAC(1, lbl_803BE6E4);
    static Struct_8007AA68 start;
    fn_80191BC0(start.unk104, "levels/village/intro", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&start;
}

void fn_8007AC48()  // easy (no save)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    fn_80093C14(g_pMissionTracker, 0, lbl_803BE6E4);
    fn_800C6BAC(0, lbl_803BE6E4);
    static Struct_8007AA68 start;
    fn_80191BC0(start.unk104, "levels/village/intro", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&start;
}

void fn_8007ACE8()  // normal (no save)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    fn_80093C14(g_pMissionTracker, 1, lbl_803BE6E4);
    fn_800C6BAC(0, lbl_803BE6E4);
    static Struct_8007AA68 start;
    fn_80191BC0(start.unk104, "levels/village/intro", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&start;
}

void fn_8007AD88()  // hard (no save)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    fn_80093C14(g_pMissionTracker, 2, lbl_803BE6E4);
    fn_800C6BAC(0, lbl_803BE6E4);
    static Struct_8007AA68 start;
    fn_80191BC0(start.unk104, "levels/village/intro", 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&start;
}

int fn_8007AE28(Class_800710F4* page)  // saving
{
    // NON-MATCHING: first draft
    char status[0xC];
    int r = fn_800C6C20((int*)status);
    fn_800C6ED8();
    switch (r) {
    case 4:
        lbl_803BFB90 = lbl_803BFBE8;
        return 0;
    case 2:
        return 1;
    case 3:
        lbl_803BFB90 = lbl_803BFBA8;
        return 0;
    case 0xE:
        return 0;
    case 10:
        lbl_803BFB90 = lbl_803BFBDC;
        return 0;
    case 0xF:
        lbl_803BFB90 = lbl_803BFBE8;
        return 0;
    }
    fn_800C6ED8();
    lbl_803BFB90 = lbl_803BFBE8;
    return 0;
}

int fn_8007AEDC(Class_800710F4* page)  // formatting (loading)
{
    int done;
    if (fn_800C6CD4(&done)) {
        return done;
    }
    lbl_803BFB90 = lbl_803BFBF8;
    return 0;
}

int fn_8007AF1C(Class_800710F4* page)  // formatting (saving)
{
    int done;
    if (!fn_800C6CD4(&done)) {
        lbl_803BFB90 = lbl_803BFBFC;
    } else if (done) {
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
    // NON-MATCHING: first draft
    lbl_803BFC18 = fn_800625BC("frontend/select_violet.tif", 0);
    lbl_803BFC1C = fn_800625BC("frontend/back_blue.tif", 0);
    lbl_803BFC20 = fn_800625BC("frontend/offlomedhi.tif", 0);
    lbl_803BFC24 = fn_800625BC("frontend/offon.tif", 0);
    lbl_803BFC2C = fn_800625BC("frontend/arrow_bright.tif", 0);
    lbl_803BFC28 = fn_800625BC("frontend/arrow.tif", 0);
    g_font = (Class_800FFE88*)fn_800625E8("font/quagmiremedium32", 0);
#line 1750
    ELEM_ASSERT(g_font);
    for (int i = 0; i < lbl_803BE6E0; i++) {
        lbl_802CC7C4[i].fn_8007A0C8();
    }
}

void fn_80072400()  // builds the pages
{
    // NON-MATCHING: first draft
    if (lbl_803BE6FC) {
        return;
    }
    lbl_803BE6FC = 1;
    Class_800FBE84 ui("uiSettings");
    lbl_803BE6C0 = (int)ui.fn_800FC214("backAlonePosX", lbl_803BE6C0);
    lbl_803BE6C4 = (int)ui.fn_800FC214("backAlonePosY", lbl_803BE6C4);
    lbl_803BE6D0 = (int)ui.fn_800FC214("backRightPosX", lbl_803BE6D0);
    lbl_803BE6D4 = (int)ui.fn_800FC214("backRightPosY", lbl_803BE6D4);
    lbl_803BE6C8 = (int)ui.fn_800FC214("selectLeftPosX", lbl_803BE6C8);
    lbl_803BE6CC = (int)ui.fn_800FC214("selectLeftPosY", lbl_803BE6CC);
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
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("newgame", size, fn_8007A2D8));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("loadgame", size, fn_80071EF0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("chronicles", size, fn_80071D74));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("options", size, fn_8007A2FC));
    }
    page->fn_80079F58(-230.0f, 90.0f, -96.0f);
    page->fn_80079EE8(-1);
    page->unk0 = -1;

    page = &lbl_802CC7C4[lbl_803BFBA4];
    Class_800FBE84 settings("settings");
    int music = 2;
    music = (int)settings.fn_800FC214("defaultMusic", music);
    int sound = 3;
    sound = (int)settings.fn_800FC214("defaultSound", sound);
    int rumble = 1;
    rumble = (int)settings.fn_800FC214("defaultRumble", rumble);
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079808("music", size, music, fn_8007A308));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079808("sound", size, sound, fn_80072194));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_800799F4("rumble", size, rumble, fn_8007A3C4));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("default", size, fn_800720B0));
    }
    page->fn_800719AC(-250.0f, 120.0f, -200.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBA0];
    page->fn_8007A1F8("game_title");
    {
        Struct_80078F5C pos = {0.0f, 133.0f};
        page->fn_8007A2C4(pos);
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_1", size, fn_8007A444, fn_8007A564, 0));
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_2", size, fn_8007A48C, fn_8007A564, 1));
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_3", size, fn_8007A4D4, fn_8007A564, 2));
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_4", size, fn_8007A51C, fn_8007A564, 3));
    }
    page->fn_800719AC(-255.0f, 21.0f, -150.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFB9C];
    page->fn_8007A1F8("game_title");
    {
        Struct_80078F5C pos = {0.0f, 133.0f};
        page->fn_8007A2C4(pos);
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_1", size, fn_8007A808, fn_8007A634, 0));
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_2", size, fn_8007A83C, fn_8007A634, 1));
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_3", size, fn_8007A86C, fn_8007A634, 2));
    }
    {
        float w = 84.0f;
        Struct_80078F5C size = {w + w, w};
        page->fn_8007113C(new Class_800796B8("slot_4", size, fn_8007A89C, fn_8007A634, 3));
    }
    page->fn_800719AC(-255.0f, 21.0f, -150.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBA8];
    page->fn_8007A1F8("no_space");
    {
        Struct_80078F5C pos = {0.0f, 55.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A8CC));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -140.0f, -200.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBAC];
    page->fn_8007A1F8("new_game_query");
    {
        Struct_80078F5C pos = {0.0f, 110.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A8FC));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -60.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBB0];
    page->fn_8007A1F8("no_cards");
    {
        Struct_80078F5C pos = {0.0f, 120.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A8CC));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBB4];
    page->fn_8007A1F8("format_card");
    {
        Struct_80078F5C pos = {0.0f, 110.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("format", size, fn_8007A980));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -40.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBB8];
    page->fn_8007A1F8("format_card");
    {
        Struct_80078F5C pos = {0.0f, 110.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("format", size, fn_8007A9E8));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -40.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBBC];
    page->fn_8007A1F8("bad_savegame");
    {
        Struct_80078F5C pos = {0.0f, 105.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("ok", size, fn_8007AA40));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBC4];
    page->fn_8007A1F8("select_difficulty");
    {
        Struct_80078F5C pos = {-134.0f, 150.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("easy", size, fn_8007AA68));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("normal", size, fn_8007AB08));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("hard", size, fn_8007ABA8));
    }
    page->fn_800719AC(-230.0f, 40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBC8];
    page->fn_8007A1F8("select_difficulty");
    {
        Struct_80078F5C pos = {-134.0f, 150.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("easy", size, fn_8007AC48));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("normal", size, fn_8007ACE8));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("hard", size, fn_8007AD88));
    }
    page->fn_800719AC(-230.0f, 40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBCC];
    page->fn_8007A1F8("overwrite_query");
    {
        Struct_80078F5C pos = {0.0f, 120.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A974));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB9C;

    page = &lbl_802CC7C4[lbl_803BFBD0];
    page->fn_8007A1F8("cant_load_empty_slot");
    {
        Struct_80078F5C pos = {0.0f, 120.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A968));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBC0];
    page->fn_8007A1F8("strange_device");
    {
        Struct_80078F5C pos = {0.0f, 105.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("ok", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBD8];
    page->fn_8007A1F8("wrong_language");
    {
        Struct_80078F5C pos = {0.0f, 105.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("format", size, fn_8007A8E4));
    }
    page->fn_800719AC(-230.0f, -50.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBD4];
    page->fn_8007A1F8("wrong_language");
    {
        Struct_80078F5C pos = {0.0f, 105.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("format", size, fn_8007A8D8));
    }
    page->fn_800719AC(-230.0f, -50.0f, -180.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBDC];
    page->fn_8007A1F8("broken_card");
    {
        Struct_80078F5C pos = {0.0f, 105.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -70.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBE8];
    page->fn_8007A1F8("failed_making_savefile");
    {
        Struct_80078F5C pos = {0.0f, 120.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("ok", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBE4];
    page->fn_8007A1F8("failed_loading_savefile");
    {
        Struct_80078F5C pos = {0.0f, 120.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("ok", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBE0];
    page->fn_8007A1F8("corrupt_file");
    {
        Struct_80078F5C pos = {0.0f, 120.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("ok", size, fn_8007AA40));
    }
    page->fn_800719AC(-230.0f, -40.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBEC];
    page->fn_8007A1F8("will_delete_query");
    {
        Struct_80078F5C pos = {0.0f, 90.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A9E8));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBF0];
    page->fn_8007A1F8("will_delete_query");
    {
        Struct_80078F5C pos = {0.0f, 90.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("yes", size, fn_8007A980));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no", size, fn_8007A8F0));
    }
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFBA0;

    page = &lbl_802CC7C4[lbl_803BFBF4];
    page->fn_8007A1F8("failed_making_savefile");
    {
        Struct_80078F5C pos = {0.0f, 90.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFB98];
    page->fn_8007A1F8("saving_wait");
    {
        Struct_80078F5C pos = {0.0f, 30.0f};
        page->fn_8007A2C4(pos);
    }
    page->unk0 = lbl_803BFB9C;
    page->unk4 = fn_8007AE28;
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_load_00", 15, 5);
        float at[2] = {-20.0f, -145.0f};
        p->unk4 = at[0];
        p->unk8 = at[1];
        page->fn_8007113C(p);
    }

    page = &lbl_802CC7C4[lbl_803BFC00];
    page->fn_8007A1F8("formatting_wait");
    {
        Struct_80078F5C pos = {0.0f, 30.0f};
        page->fn_8007A2C4(pos);
    }
    page->unk0 = lbl_803BFB94;
    page->unk4 = fn_8007AEDC;
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_load_00", 15, 5);
        float at[2] = {-20.0f, -140.0f};
        p->unk4 = at[0];
        p->unk8 = at[1];
        page->fn_8007113C(p);
    }

    page = &lbl_802CC7C4[lbl_803BFC04];
    page->fn_8007A1F8("formatting_wait");
    {
        Struct_80078F5C pos = {0.0f, 30.0f};
        page->fn_8007A2C4(pos);
    }
    page->unk0 = lbl_803BFB94;
    page->unk4 = fn_8007AF1C;
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_load_00", 15, 5);
        float at[2] = {-20.0f, -140.0f};
        p->unk4 = at[0];
        p->unk8 = at[1];
        page->fn_8007113C(p);
    }

    page = &lbl_802CC7C4[lbl_803BFBF8];
    page->fn_8007A1F8("failed_formatting_card");
    {
        Struct_80078F5C pos = {0.0f, 90.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFBFC];
    page->fn_8007A1F8("failed_formatting_card");
    {
        Struct_80078F5C pos = {0.0f, 90.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("retry", size, fn_8007A8F0));
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -75.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFC08];
    page->fn_8007A1F8("autosave_instructions");
    {
        Struct_80078F5C pos = {0.0f, 70.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {192.0f, 96.0f};
        page->fn_8007113C(new Class_80079584("ok", size, fn_8007A968));
    }
    page->fn_800719AC(-230.0f, -115.0f, -160.0f);
    page->fn_80079EE8(-1);
    {
        Class_80079BE0* p = new Class_80079BE0("frontend/progress/jack_save_00", 15, 5);
        float at[2] = {90.0f, -120.0f};
        p->unk4 = at[0];
        p->unk8 = at[1];
        page->fn_80071294(p);
    }
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFC0C];
    page->fn_8007A1F8("unlockable_chronicles");
    {
        Struct_80078F5C pos = {0.0f, 160.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {160.0f, 80.0f};
        page->fn_8007113C(new Class_800709CC("unlockable_1", size, fn_8007A760, fn_8007A704, 0));
    }
    {
        Struct_80078F5C size = {160.0f, 80.0f};
        page->fn_8007113C(new Class_800709CC("unlockable_2", size, fn_8007A798, fn_8007A704, 1));
    }
    {
        Struct_80078F5C size = {160.0f, 80.0f};
        page->fn_8007113C(new Class_800709CC("unlockable_3", size, fn_8007A7D0, fn_8007A704, 2));
    }
    page->fn_800719AC(-230.0f, 50.0f, -160.0f);
    page->fn_80079EE8(-1);
    page->unk0 = lbl_803BFB94;

    page = &lbl_802CC7C4[lbl_803BFC10];
    page->fn_8007A1F8("xbox_dashboard");
    {
        Struct_80078F5C pos = {0.0f, 70.0f};
        page->fn_8007A2C4(pos);
    }
    {
        Struct_80078F5C size = {160.0f, 80.0f};
        page->fn_8007113C(new Class_80079584("no_save", size, fn_8007A8CC));
    }
    page->fn_800719AC(-230.0f, -115.0f, -160.0f);
    page->fn_80079EE8(-1);
    lbl_803BFB90 = lbl_803BFB94;
    page->unk0 = lbl_803BFC14;
    lbl_802CC7C4[lbl_803BFC14].unk4 = fn_8007AF74;
}

void fn_80078424()  // draws the safe areas
{
    // NON-MATCHING: first draft
    if (lbl_803BFFC0.fn_80183234_inline()) {
        Struct_8014BD20 s = fn_8014BD20();
        float h = s.unk4 * 0.5;
        float hi = h * 0.8f;
        float w = s.unk0 * 0.5;
        float wi = w * 0.8f;
        fn_8015DA50(0.0f, Vec4(1.0f, 0.0f, 0.0f, 0.5f), 0, 0xC0000, 0);
        fn_8015E284(-w, -h, w + w, h - hi);
        fn_8015E284(-w, hi, w + w, h - hi);
        fn_8015E284(-w, -hi, w - wi, hi + hi);
        fn_8015E284(wi, -hi, w - wi, hi + hi);
    }
    if (lbl_803BFFBC.fn_80183234_inline()) {
        Struct_8014BD20 s = fn_8014BD20();
        float h = s.unk4 * 0.5;
        float hi = h * 0.9f;
        float w = s.unk0 * 0.5;
        float wi = w * 0.9f;
        fn_8015DA50(0.0f, Vec4(1.0f, 1.0f, 1.0f, 0.5f), 0, 0xC0000, 0);
        fn_8015E284(-w, -h, w + w, h - hi);
        fn_8015E284(-w, hi, w + w, h - hi);
        fn_8015E284(-w, -hi, w - wi, hi + hi);
        fn_8015E284(wi, -hi, w - wi, hi + hi);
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
    // NON-MATCHING: first draft
    if (--unk128 < 0) {
        unk128 = 0;
    } else {
        fn_80079434("frontend/change");
    }
    fn_80079EE8(-1);
}

void Class_800710F4::fn_80078740()
{
    // NON-MATCHING: first draft
    unsigned int n = unk108.size();
    if (++unk128 < n) {
        fn_80079434("frontend/change");
    } else {
        unk128 = n - 1;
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
    // NON-MATCHING: first draft
    float t = 0.05f;
    int moved = 0;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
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
            Class_801991F8& s = pad->unk0[i];
            if (!pushed[i]) {
                if (s.unk0 < -t) {
                    pushed[i] = 1;
                    page->fn_8007B108();
                } else if (s.unk0 > t) {
                    pushed[i] = 1;
                    page->fn_8007B160();
                } else if (s.unk4 < -t) {
                    pushed[i] = 1;
                    page->fn_80078740();
                } else if (s.unk4 > t) {
                    pushed[i] = 1;
                    page->fn_8007865C();
                } else {
                    continue;
                }
                moved = 1;
            } else if (-t <= s.unk0 && s.unk0 <= t && -t <= s.unk4 && s.unk4 <= t) {
                pushed[i] = 0;
            }
        }
        return moved;
    }
    return 1;
}

void fn_80078C04()  // back to the main page
{
    // NON-MATCHING: first draft
    int i = lbl_803BFB94;
    lbl_803BFB90 = i;
    lbl_802CC7C4[i].fn_80079FF4();
    lbl_802CC7C4[i].fn_80079EE8(-1);
}

inline void fn_8007B264(char* buf, const char* fmt, ...)
{
    // NON-MATCHING: first draft
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x28, fmt, ap);
    va_end(ap);
    buf[0x27] = 0;
}

#include "elem/unk_static48.h"
