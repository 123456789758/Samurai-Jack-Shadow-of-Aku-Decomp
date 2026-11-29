#line 2 "c:/ad/jack/src/jackmain/cardmenu.cpp"
// The memory card menu: the "no card" / "card changed" page, its items (a dark and a bright
// texture by name, the selected one pulsing) and its update. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80194800.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8009247C.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture
void* fn_800625E8(const char* name, Class_8013EA5C* a);  // a font
void fn_8015DA50(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a textured rectangle
void fn_8015E3B8();  // draws the batch
void fn_80169674();
extern int lbl_803BFF44;     // the player's pad
extern void* lbl_803BFC18;   // the selection's texture

int lbl_803BE530 = 0;    // frames
int lbl_803BE534 = 0x1E;  // the selection's pulse period, in frames
int lbl_803BE538 = 0;    // pages to reload
void* g_font = 0;
int lbl_803BE540 = 0;
int lbl_803BE544 = 0;
int lbl_803BE548 = 0;
int lbl_803BFAC0;    // what was chosen: 1 retry/yes, 2 no
float lbl_803BFAC4;  // the selection's pulse
int lbl_803BFAC8;    // the page shown
int lbl_803BFACC;    // the card page
int lbl_802CACE8[3];  // a stick was pushed

inline void fn_8006211C(char* buf, const char* fmt, ...);

// An item: a dark and a bright texture by name
class Class_800621D0 : public Class_80098D7C {
public:
    Class_800621D0(const char* name, Struct_80078F5C size, void (*fn)(int), int arg);
    virtual void fn_800616B8();
    virtual void fn_80092ED4() {}
    virtual void fn_80092ED8() {}
    virtual void fn_80092EE4();
    virtual void fn_80092EDC();

    void (*unk10)(int);  // called when it is chosen
    void* unk14;  // dark
    void* unk18;  // bright
    char unk1C[0x100];
    char unk11C[0x100];
    int unk21C;   // the callback's argument
    float unk220;  // size
    float unk224;
};

inline void fn_8006211C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline Class_800621D0::Class_800621D0(const char* name, Struct_80078F5C size, void (*fn)(int), int arg)
{
    // NON-MATCHING: register allocation differs near the call to fn_8006211C.
    unk1C[0] = 0;
    unk11C[0] = 0;
    unk10 = fn;
    unk21C = arg;
    unk220 = size.unk0;
    unk224 = size.unk4;
    fn_8006211C(unk1C, "loading/cardmenu/%s_dark.tif", name);
    fn_8006211C(unk11C, "loading/cardmenu/%s_bright.tif", name);
    unk14 = fn_800625BC(unk1C, 0);
    unk18 = fn_800625BC(unk11C, 0);
}

inline void Class_800621D0::fn_80092EE4()
{
    unk14 = fn_800625BC(unk1C, 0);
    unk18 = fn_800625BC(unk11C, 0);
}

inline void Class_800621D0::fn_80092EDC()
{
    if (unk10) {
        unk10(unk21C);
    }
}

void fn_80062314(int a)  // "no"
{
    lbl_803BFAC0 = 2;
}

void fn_80062320(int a)  // "retry" / "yes"
{
    lbl_803BFAC0 = 1;
}

void Class_800621D0::fn_800616B8()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to fn_8015DA50.
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        fn_8015DA50(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        fn_8015E284(at.unk0, at.unk4, unk220, unk224);
        fn_8015DA50(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFAC4), unk18, 0.0f, 0xC0000, 0);
        fn_8015E284(at.unk0, at.unk4, unk220, unk224);
    } else {
        fn_8015DA50(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        fn_8015E284(unk4.unk0, unk4.unk4, unk220, unk224);
    }
}

// The memory card menu
class Class_8006232C : public Class_80092EF0 {
public:
    Class_8006232C();
    void fn_800617D4(int changed);  // opens the card page
    int fn_80061BE8();   // moves through it with the pad
    void fn_80062364();  // reloads its textures
    void fn_80062428();  // closes it
    void fn_80062468();  // draws it
    void fn_80062578();  // shows the card page

    int m_bAlreadyInitted;
    Class_8009301C* unk1728;  // the card page
};

void Class_8006232C::fn_800617D4(int changed)
{
    // NON-MATCHING: 15 of 261 instructions differ, starting before the call to
    // Class_80092EF0::fn_80092FAC.
    if (m_bAlreadyInitted) {
        return;
    }
    m_bAlreadyInitted = 1;
    lbl_803BFAC0 = 0;
    lbl_803BFACC = fn_80092F44();
    lbl_803BFC18 = fn_800625BC("loading/cardmenu/select_violet.tif", 0);
    g_font = fn_800625E8("font/quagmiremedium32", 0);
    unk1728 = fn_80092FAC(lbl_803BFACC);
    if (changed) {
        unk1728->fn_80093390("card_changed");
        unk1728->fn_800924E4(new Class_800621D0("yes", Struct_80078F5C(192.0f, 96.0f), fn_80062320, 0));
        unk1728->fn_800924E4(new Class_800621D0("no", Struct_80078F5C(192.0f, 96.0f), fn_80062314, 0));
    } else {
        unk1728->fn_80093390("no_card");
        unk1728->fn_800924E4(new Class_800621D0("no_save", Struct_80078F5C(192.0f, 96.0f), fn_80062314, 0));
        unk1728->fn_800924E4(new Class_800621D0("retry", Struct_80078F5C(192.0f, 96.0f), fn_80062320, 0));
    }
    unk1728->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    unk1728->fn_80093218(-120.0f, 0.0f, -120.0f);
    unk1728->fn_800932B4();
    unk1728->fn_800930DC(-1);
    unk1728->unk4 = -1;
    lbl_803BFAC8 = lbl_803BFACC;
}

// Whether a button went down this frame
static inline int fn_80061BE8_inline(Class_80199134* pad, int i)
{
    if (pad->fn_80199134_inline3(i) && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

int Class_8006232C::fn_80061BE8()
{
    // NON-MATCHING: 44 of 131 instructions differ, starting before the call to fn_801967A8.
    int moved = 0;
    float t = 0.05f;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    Class_8009301C* page = fn_80092FAC(lbl_803BFAC8);
    if (fn_80061BE8_inline(pad, 0)) {
        moved = 1;
        fn_80099880(page);
    } else if (fn_80061BE8_inline(pad, 1)) {
        moved = 1;
        fn_800998D0(page);
    } else {
        for (int i = 0; i < 3; i++) {
            if (lbl_802CACE8[i]) {
                if (pad->unk0[i].unk0 >= -t && pad->unk0[i].unk0 <= t && pad->unk0[i].unk4 >= -t && pad->unk0[i].unk4 <= t) {
                lbl_802CACE8[i] = 0;
            }
            } else {
                if (pad->unk0[i].unk0 < -t) {
                    lbl_802CACE8[i] = 1;
                    fn_800998FC(page);
                } else if (pad->unk0[i].unk0 > t) {
                    lbl_802CACE8[i] = 1;
                    fn_80099940(page);
                } else if (pad->unk0[i].unk4 < -t) {
                    lbl_802CACE8[i] = 1;
                    fn_800999E4(page);
                } else if (pad->unk0[i].unk4 > t) {
                    lbl_802CACE8[i] = 1;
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

Class_8006232C::Class_8006232C()
{
    m_bAlreadyInitted = 0;
}

void Class_8006232C::fn_80062364()
{
    lbl_803BFC18 = fn_800625BC("loading/cardmenu/select_violet.tif", 0);
    g_font = fn_800625E8("font/quagmiremedium32", 0);
#line 150
    ELEM_ASSERT(g_font);
    for (int i = 0; i < lbl_803BE538; i++) {
        fn_80092FAC(i)->fn_80093328();
    }
}

void Class_8006232C::fn_80062428()
{
    m_bAlreadyInitted = 0;
    fn_8015E3B8();
    fn_80169674();
    fn_80092FBC();
}

void Class_8006232C::fn_80062468()
{
#line 213
    ELEM_ASSERT(m_bAlreadyInitted);
    lbl_803BFAC4 = (float)lbl_803BE530 / ((float)lbl_803BE534 * 0.5f);
    if (1.0f < lbl_803BFAC4) {
        lbl_803BFAC4 = 2.0f - lbl_803BFAC4;
    }
    lbl_803BE530 = (lbl_803BE530 + 1) % lbl_803BE534;
    fn_80092FAC(lbl_803BFAC8)->fn_80092894();
}

void Class_8006232C::fn_80062578()
{
    lbl_803BFAC8 = lbl_803BFACC;
    unk1728->fn_800932B4();
    unk1728->fn_800930DC(-1);
}

void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

void* fn_800625E8(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'font', a);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
