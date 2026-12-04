#line 2 "c:/ad/jack/src/jackmain/savegamemenu.cpp"
// The save menu: the "save?" questions and the memory card problems (no card, no space, format,
// broken or corrupt card, ...), one page each, with the same picture items as the card menu
// (jackmain/cardmenu.cpp). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 4 of 36 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_80078F5C.h"
#include "jackmain/unk_8009247C.h"
#include "jackmain/savegame.h"
#include "jackmain/savegamemenu.h"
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void* fn_800625BC(const char* name, ResourceSet* a);  // a texture
void* fn_800625E8(const char* name, ResourceSet* a);  // a font
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch
void fn_80169674();
void fn_80169414();
void setClearColor(const Vec4& color, int a);
void fn_8016569C(int a);  // ends the frame
extern Vec4 g_blackF;  // the background color
void fn_80084FEC(const char* level, const char* spot);  // goes there (jackmain/game.cpp)
void fn_800CB1C0(const char* msg);  // shows a message (jackmain/unk_800C9BB4.cpp)
extern int lbl_803BFF44;     // the player's pad
extern void* lbl_803BFC18;   // the selection's texture (jackmain/cardmenu.cpp)
extern int lbl_803BFAC0;     // what was chosen (jackmain/cardmenu.cpp)
extern int lbl_803BE6E4;     // the slot chosen
extern int lbl_803BED10;     // a slot was chosen (jackmain/savegame.cpp)
extern int lbl_803BFB88;     // the frame of the last save

// A picture that plays a numbered sequence of textures (jackmain/unk_8009247C.cpp)
class Class_80093538 : public Class_80098D7C {
public:
    Class_80093538(const char* name, int frames, int rate);
    virtual void fn_800616B8();
    virtual void fn_80062104();

    int unk10;
    int unk14;
    int unk18;
    char unk1C[0x50];
    char unk6C[0x50];
    void* unkBC;
};

// A request to go somewhere (the sim's unkDC->unk10, as in jackmain/game.cpp)
struct Struct_802CF974 {
    char unk0[0x104];  // a movie or what to do
    char unk104[0x104];  // the level
    char unk208[0x104];  // the start spot
};

int lbl_803BED44 = 0;  // frames
int lbl_803BED48 = 0x1E;  // the selection's pulse period, in frames
static void* g_font = 0;
float lbl_803BFF1C;  // the selection's pulse
int lbl_803BFF20;  // the first page

Class_800C9990 lbl_80357554;
Class_8009301C lbl_80358C90[20];

inline void fn_8006211C(char* buf, const char* fmt, ...);

// An item: a dark and a bright texture by name
class Class_800C95BC : public Class_80098D7C {
public:
    Class_800C95BC(const char* name, const Struct_80078F5C& size, void (*fn)(Class_800C9990*), Class_800C9990* arg);
    virtual void fn_800616B8();
    virtual void fn_80092ED4() {}
    virtual void fn_80092ED8() {}
    virtual void fn_80092EE4();
    virtual void fn_80092EDC();

    void (*unk10)(Class_800C9990*);  // called when it is chosen
    void* unk14;  // dark
    void* unk18;  // bright
    char unk1C[0x100];
    char unk11C[0x100];
    Class_800C9990* unk21C;  // the callback's argument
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

inline Class_800C95BC::Class_800C95BC(const char* name, const Struct_80078F5C& size, void (*fn)(Class_800C9990*),
                                      Class_800C9990* arg)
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

inline void Class_800C95BC::fn_80092EE4()
{
    unk14 = fn_800625BC(unk1C, 0);
    unk18 = fn_800625BC(unk11C, 0);
}

inline void Class_800C95BC::fn_80092EDC()
{
    if (unk10) {
        unk10(unk21C);
    }
}

void Class_800C95BC::fn_800616B8()
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has an extra `mr r3, r30` near the
    // call to setImmediateMaterial.
    if (unk0) {
        const Struct_80078F5C& at = unk4;
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk220, unk224);
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, lbl_803BFF1C), unk18, 0.0f, 0xC0000, 0);
        addRect(at.unk0, at.unk4, unk220, unk224);
    } else {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), unk14, 0.0f, 0xC0000, 0);
        addRect(unk4.unk0, unk4.unk4, unk220, unk224);
    }
}

void Class_800C9990::fn_800C7154(int check)
{
    if (fn_800C6E5C() == 9) {
        unk172C = 13;
        return;
    }
    int r = fn_800C3FA0(0);
    Struct_802CF974* req = (Struct_802CF974*)g_sim->requests->mLevelRequest;
    const char* spot;
    const char* level;
    if (req) {
        spot = req->unk208;
        level = req->unk104;
    } else {
        spot = 0;
        level = "levels/village/village_1";
    }
    switch (r) {
    case 0: {
        int done;
        if (fn_800C6A54(lbl_803BE6E4, spot, level, check, &done) == 12) {
            unk172C = 18;
            return;
        }
        lbl_803BFB88 = getTaskManager()->mFrame;
        unk172C = 3;
        return;
    }
    case 1:
    case 2: {
        int done;
        fn_800C6A54(lbl_803BE6E4, spot, level, 0, &done);
        lbl_803BFB88 = getTaskManager()->mFrame;
        unk172C = 3;
        return;
    }
    case 3:
        unk172C = 6;
        return;
    case 4:
        unk172C = 7;
        return;
    case 5:
        unk172C = 8;
        return;
    case 9:
        unk172C = 9;
        return;
    case 6:
        unk172C = 10;
        return;
    case 7:
        unk172C = 11;
        return;
    case 10:
        unk172C = 12;
        return;
    case 11:
        unk172C = 13;
        return;
    case 15:
        unk172C = 14;
        return;
    }
    ELEM_ASSERT(296, !"Weird status back from checkCardsForSaving");
}

void Class_800C9990::fn_800C9700(int page)
{
    unk172C = page;
}

void fn_800C9708(Class_800C9990* m)  // "no"
{
    m->unk172C = 2;
}

void fn_800C9714(Class_800C9990* m)  // the card was changed: save anyway
{
    m->fn_800C7154(0);
}

void fn_800C9738(Class_800C9990* m)  // "yes"
{
    m->fn_800C7154(1);
}

void fn_800C975C(Class_800C9990* m)  // back
{
    if (m->unk1724) {
        m->unk172C = 1;
    } else {
        m->unk172C = 0;
    }
}

void fn_800C9774(Class_800C9990* m)
{
    m->unk172C = 2;
}

void fn_800C9780(Class_800C9990* m)  // formats the card
{
    fn_800C6E84(0);
    int done;
    if (!fn_800C6CD4(&done)) {
        m->unk172C = 15;
    }
    if (done) {
        lbl_803BE6E4 = 0;
        lbl_803BED10 = 1;
        m->fn_800C7154(1);
    } else {
        m->unk172C = 16;
    }
}

void fn_800C97FC(Class_800C9990* m)  // "ok": deletes the bad save
{
    fn_800C6EA4();
    if (m->unk1724) {
        m->unk172C = 1;
    } else {
        m->unk172C = 0;
    }
}

int fn_800C983C(Class_8009301C* page)  // while saving
{
    Class_800C9990& menu = lbl_80357554;
    int done;
    int r = fn_800C6C20(&done);
    fn_800C6ED8(r);
    int result = 0;
    int next = menu.unk172C;
    switch (r) {
    case 2:
        result = 1;
        break;
    case 4:
    case 15:
        next = 14;
        break;
    case 10:
        next = 12;
        break;
    case 3:
        next = 6;
        break;
    case 14:
        break;
    default:
        fn_800C6ED8(r);
        next = 14;
        result = 0;
        break;
    }
    menu.unk172C = next;
    return result;
}

int fn_800C98F8(Class_8009301C* page)  // while formatting
{
    Class_800C9990& menu = lbl_80357554;
    int done;
    if (!fn_800C6CD4(&done)) {
        menu.unk172C = 15;
        return 0;
    }
    if (done) {
        lbl_803BE6E4 = 0;
        lbl_803BED10 = 1;
        for (int i = 0; i < 4; i++) {
            fn_800C6B40(i);
        }
        menu.fn_800C7154(1);
    }
    return 0;
}

int fn_800C9988(Class_8009301C* page)
{
    return 0;
}

Class_800C9990::Class_800C9990() : m_bAlreadyInitted(0), unk1728(0)
{
    
}

void Class_800C9990::fn_800C99CC()
{
    lbl_803BFC18 = fn_800625BC("loading/cardmenu/select_violet.tif", 0);
    g_font = fn_800625E8("font/quagmiremedium32", 0);
    ELEM_ASSERT(489, g_font);
    for (int i = 0; i < unk1730; i++) {
        fn_80092FAC(i)->fn_80093328();
    }
}

void Class_800C9990::fn_800C9A90()
{
    flushImmediate();
    fn_80169674();
    Struct_802CF974* req = (Struct_802CF974*)g_sim->requests->mLevelRequest;
    if (req) {
        g_sim->requests->mLevelRequest = 0;
        fn_80084FEC(req->unk104, req->unk208);
    }
}

void Class_800C9990::fn_800C7334(int fromMenu)
{
    // NON-MATCHING: 763 of 1638 instructions differ (ours has 6 fewer), starting before the call to
    // fn_800625BC.
    unk172C = 0;
    unk1724 = fromMenu;
    if (fromMenu) {
        unk172C = 1;
    }
    if (m_bAlreadyInitted) {
        fn_800C99CC();
    }
    Struct_802CF974* req = (Struct_802CF974*)g_sim->requests->mLevelRequest;
    const char* cur;
    const char* level;
    if (req) {
        level = req->unk104;
        cur = g_sim->name;
    } else {
        cur = "boss_battle_hub";
        level = "frontend_menu";
    }
    bool hub = false;
    int n = strlen(level);
    if (n > 3) {
        hub = !strcmp(level + n - 3, "hub");
    }
    n = strlen(cur);
    if (n > 3 && !strcmp(cur + n - 3, "hub")) {
        hub = !hub;
    }
    if (!strcmp(cur, "levels/frontend_level")) {
        hub = false;
    }
    if (!hub) {
        unk172C = 2;
        return;
    }
    if (m_bAlreadyInitted) {
        return;
    }
    m_bAlreadyInitted = 1;
    lbl_803BFAC0 = 0;
    lbl_803BFF20 = fn_80092F44();
    lbl_803BFC18 = fn_800625BC("loading/cardmenu/select_violet.tif", 0);
    g_font = fn_800625E8("font/quagmiremedium32", 0);
    Class_8009301C* page = fn_80092FAC(1);
    page->fn_80093390("chronicle_save_query");
    page->fn_800924E4(new Class_800C95BC("yes", Struct_80078F5C(192.0f, 96.0f), fn_800C9738, this));
    page->fn_800924E4(new Class_800C95BC("no", Struct_80078F5C(192.0f, 96.0f), fn_800C9708, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 90.0f));
    page->fn_80093218(-100.0f, -80.0f, -60.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(0);
    page->fn_80093390("save_query");
    page->fn_800924E4(new Class_800C95BC("yes", Struct_80078F5C(192.0f, 96.0f), fn_800C9738, this));
    page->fn_800924E4(new Class_800C95BC("no", Struct_80078F5C(192.0f, 96.0f), fn_800C9708, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(3);
    page->fn_80093390("saving_wait");
    {
        Class_80093538* a = new Class_80093538("loading/jack_load_00", 15, 5);
        a->unk4 = Struct_80078F5C(-20.0f, -140.0f);
        page->fn_800924E4(a);
        page->fn_80093524(Struct_80078F5C(0.0f, 50.0f));
    }
    page->unk4 = 2;
    page->unk0 = fn_800C983C;
    page = fn_80092FAC(4);
    page->fn_80093390("new_game_query_probably_bad");
    page->fn_800924E4(new Class_800C95BC("yes", Struct_80078F5C(192.0f, 96.0f), fn_800C9738, this));
    page->fn_800924E4(new Class_800C95BC("no", Struct_80078F5C(192.0f, 96.0f), fn_800C9708, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(5);
    page->fn_80093390("xbox_dashboard");
    page->fn_800924E4(new Class_800C95BC("no_save", Struct_80078F5C(192.0f, 96.0f), fn_800C9708, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 60.0f));
    page->fn_80093218(-100.0f, -140.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk8 = 0;
    page->unk4 = 0x11;
    page = fn_80092FAC(0x12);
    page->fn_80093390("card_changed");
    page->fn_800924E4(new Class_800C95BC("yes", Struct_80078F5C(192.0f, 96.0f), fn_800C9714, this));
    page->fn_800924E4(new Class_800C95BC("no", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 50.0f));
    page->fn_80093218(-90.0f, -140.0f, -50.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    fn_80092FAC(0x11)->unk0 = fn_800C9988;
    page = fn_80092FAC(6);
    page->fn_80093390("no_space");
    page->fn_800924E4(new Class_800C95BC("yes", Struct_80078F5C(192.0f, 96.0f), fn_800C9774, this));
    page->fn_800924E4(new Class_800C95BC("no", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 50.0f));
    page->fn_80093218(-90.0f, -140.0f, -50.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(7);
    page->fn_80093390("no_cards");
    page->fn_800924E4(new Class_800C95BC("yes", Struct_80078F5C(192.0f, 96.0f), fn_800C9774, this));
    page->fn_800924E4(new Class_800C95BC("no", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(8);
    page->fn_80093390("format_card");
    page->fn_800924E4(new Class_800C95BC("retry", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_800924E4(new Class_800C95BC("format", Struct_80078F5C(192.0f, 96.0f), fn_800C9780, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(9);
    page->fn_80093390("bad_savegame");
    page->fn_800924E4(new Class_800C95BC("ok", Struct_80078F5C(192.0f, 96.0f), fn_800C97FC, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(10);
    page->fn_80093390("strange_device");
    page->fn_800924E4(new Class_800C95BC("retry", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_800924E4(new Class_800C95BC("no_save", Struct_80078F5C(192.0f, 96.0f), fn_800C9708, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(11);
    page->fn_80093390("wrong_language");
    page->fn_800924E4(new Class_800C95BC("retry", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_800924E4(new Class_800C95BC("format", Struct_80078F5C(192.0f, 96.0f), fn_800C9780, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(12);
    page->fn_80093390("broken_card");
    page->fn_800924E4(new Class_800C95BC("no_save", Struct_80078F5C(192.0f, 96.0f), fn_800C9708, this));
    page->fn_800924E4(new Class_800C95BC("retry", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(13);
    page->fn_80093390("corrupt_file");
    page->fn_800924E4(new Class_800C95BC("ok", Struct_80078F5C(192.0f, 96.0f), fn_800C97FC, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(14);
    page->fn_80093390("failed_making_savefile");
    page->fn_800924E4(new Class_800C95BC("ok", Struct_80078F5C(192.0f, 96.0f), fn_800C97FC, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(15);
    page->fn_80093390("failed_formatting_card");
    page->fn_800924E4(new Class_800C95BC("ok", Struct_80078F5C(192.0f, 96.0f), fn_800C975C, this));
    page->fn_80093524(Struct_80078F5C(0.0f, 130.0f));
    page->fn_80093218(-120.0f, 0.0f, -120.0f);
    page->fn_800932B4();
    page->fn_800930DC(-1);
    page->unk4 = -1;
    page = fn_80092FAC(16);
    page->fn_80093390("formatting_wait");
    {
        Class_80093538* a = new Class_80093538("loading/jack_load_00", 15, 5);
        a->unk4 = Struct_80078F5C(-20.0f, -140.0f);
        page->fn_800924E4(a);
        page->fn_80093524(Struct_80078F5C(0.0f, 50.0f));
    }
    page->unk4 = 2;
    page->unk0 = fn_800C98F8;
    unk1730 = 19;
}

void Class_800C9990::fn_800C8CCC()
{
    ELEM_ASSERT(933, m_bAlreadyInitted);
    if (unk1728) {
        fn_800CB1C0("pulled_controller");
        return;
    }
    fn_80169414();
    setClearColor(g_blackF, 3);
    lbl_803BFF1C = (float)lbl_803BED44 / ((float)lbl_803BED48 * 0.5f);
    if (1.0f < lbl_803BFF1C) {
        lbl_803BFF1C = 2.0f - lbl_803BFF1C;
    }
    lbl_803BED44 = (lbl_803BED44 + 1) % lbl_803BED48;
    if (unk172C != 2) {
        fn_80092FAC(unk172C)->fn_80092894();
    }
    flushImmediate();
    fn_8016569C(1);
}

// Whether a button went down this frame
static inline int fn_800C8E20_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

int Class_800C9990::fn_800C8E20()
{
    // NON-MATCHING: 37 of 175 instructions differ, starting before the call to getPad.
    static int pushed[3];
    if (unk172C == 2) {
        return 1;
    }
    float t = 0.05f;
    PadState* pad = getPad(lbl_803BFF44);
    if (!pad->mConnected) {
        unk1728 = 1;
    }
    if (unk1728) {
        for (int i = 0; i < 4; i++) {
            if (fn_800C8E20_inline(getPad(i), 7)) {
                lbl_803BFF44 = i;
                unk1728 = 0;
            }
        }
    }
    Class_8009301C* page = fn_80092FAC(unk172C);
    if (fn_800C8E20_inline(pad, 0)) {
        fn_80099880(page);
    } else if (fn_800C8E20_inline(pad, 1)) {
        fn_800998D0(page);
    } else {
        for (int i = 0; i < 3; i++) {
            if (pushed[i]) {
                if (pad->mAxes[i].mX >= -t && pad->mAxes[i].mX <= t && pad->mAxes[i].mY >= -t && pad->mAxes[i].mY <= t) {
                pushed[i] = 0;
            }
            } else {
                if (pad->mAxes[i].mX < -t) {
                    pushed[i] = 1;
                    fn_800998FC(page);
                } else if (pad->mAxes[i].mX > t) {
                    pushed[i] = 1;
                    fn_80099940(page);
                } else if (pad->mAxes[i].mY < -t) {
                    pushed[i] = 1;
                    fn_800999E4(page);
                } else if (pad->mAxes[i].mY > t) {
                    pushed[i] = 1;
                    fn_80099984(page);
                }
            }
        }
    }
    if (page->fn_80093054()) {
        unk172C = page->unk4;
    }
    return 0;
}

inline void* fn_800625BC(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

inline void* fn_800625E8(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED50 = 0;
int lbl_803BED54 = 0;
int lbl_803BED58 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
