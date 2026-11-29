#line 2 "c:/ad/jack/src/jackmain/unk_800D63C0.cpp"
// The help text overlays (jackmain/unk_800D63C0.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 9 of 42 functions still differ (each has a note).
#include <new>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include "elem/bent/unk_801960B8.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/configtable.h"
#include "elem/mud/resourcemanager.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/unk_801435C8.h"
#include "elem/unk_80149CAC.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_800D63C0.h"
#include "elem/unk_8014B978.h"
#include "elem/unk_atof.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

Class_800FFE88* fn_8014BDB0();  // the default font
void fn_8015DA50(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void fn_8015E284(float x, float y, float w, float h);  // a rectangle
void fn_8015E3B8();  // draws the batch
int fn_801463C0(const char* name);  // starts a stream (elem/unk_80145348.cpp)
void fn_801464E8(float t);
void fn_801465C0(float t);  // stops the stream
void fn_8006CA9C(const Struct_801500D4_Data* d);  // plays a sound (jackmain/unk_8006CA10.cpp)
extern int lbl_803BFF44;  // the player's pad
extern const Vec4 lbl_80389154;  // white
inline void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture (defined at the end)
inline void* fn_800625E8(const char* name, Class_8013EA5C* a);  // a font
inline void* fn_8006CAE0(const char* name, Class_8013EA5C* a);  // a sound

const char* lbl_803BEE4C = "fx/sounds/interface/typing";
const char* lbl_803BEE50 = "helptext.english";

// Draws a string with a font, returning where it ends
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Class_800FFE88* font, const Struct_80078F5C& at, T s) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Struct_80100058& g = font->fn_80100324(*q);
        fn_80100058(g, p, up, right);
        p.unk0 = scale * g.unk18 + p.unk0;
    }
    r.unk0 = p.unk0;
    r.unk4 = p.unk4;
}

// The same for the characters from s to e
template <class T>
Struct_80078F5C fn_80078F5C(float scale, Class_800FFE88* font, const Struct_80078F5C& at, T s, T e) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; q != e; q++) {
        const Struct_80100058& g = font->fn_80100324(*q);
        fn_80100058(g, p, up, right);
        p.unk0 = scale * g.unk18 + p.unk0;
    }
    r.unk0 = p.unk0;
    r.unk4 = p.unk4;
}

// A message to the player (13: an overlay stopped, 14: a blocking one started)
struct Struct_800D63C0_Msg {
    Struct_800D63C0_Msg(const int& type) {
        unk0 = type;
        unk4 = 0;}

    int unk0;
    int unk4;
};

static inline void fn_800D63C0_inline(int type)  // tells the player
{
    if (lbl_803C020C != 0) {
        Class_80149CAC* p = (Class_80149CAC*)lbl_803C020C->playerCritter;
        if (p) {
            p->fn_8014A464(&Struct_800D63C0_Msg(type));
        }
    }
}

// Whether a button went down this frame
static inline int fn_800D7FE8_inline(Class_80199134* pad, int i)
{
    if (pad->fn_80199134_inline3(i) && !pad->unk64[i]) {
        pad->unk64[i] = 1;
        return 1;
    }
    return 0;
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

int Class_800D63C0::fn_800DFB54()
{
    if (!unkA8.size()) {
        return 1;
    }
    Struct_800D63C0_Page* p = unkB8 + 1;
    if (p == unkA8.end()) {
        return 1;
    }
    unkB8 = p;
    return 0;
}

int Class_800D63C0::fn_800DFBA0()
{
    if (!unk30.size()) {
        return 1;
    }
    void** p = unk40 + 1;
    if (p == unk30.end()) {
        return 1;
    }
    unk40 = p;
    return 0;
}

Class_800D63C0::Class_800D63C0()
    : unk4(0), unk10(0), unk14(1), unk1C(0), unk20(-1), unk24(0), unk28(0), unk6C(0), unk70(0),
      unk98(0.0f), unkA0(0), unkBC(0)
{
}

Class_800D63C0::~Class_800D63C0()
{
    fn_800D6558();
}

void Class_800D63C0::fn_800D6558()
{
    unk30.clear();
    unk58.clear();
    unkA8.clear();
    if (unk54) {
        fn_801465C0(0.25f);
    }
    if (unk6C && unk6C->fn_80144B7C()) {
        unk6C->fn_80144B5C();
        unk6C->fn_80144BEC();
    }
    fn_800D63C0_inline(13);
}

void Class_800D63C0::fn_800D6688(const char* image, Class_800FBE84& t)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 97 of 260 instructions differ,
    // starting before the call to fn_8004E8B8.
    char buf[0x104];
    buf[0] = 0;
    unk30.clear();
    int i = 0;
    while (1) {
        fn_8004E8B8(buf, "%s%02d.tif", image, i);
        void* tex = fn_800625BC(buf, 0);
        if (tex) {
            unk30.push_back(tex);
            i++;
        } else {
            break;
        }
    }
    if (i == 0) {
        void* tex = fn_800625BC(image, 0);
        if (tex) {
            unk30.push_back(tex);
        }
    }
    unk40 = unk30.begin();
    Struct_8014BD20 screen = fn_8014BD20();
    t.fn_800FBD6C("imagePos");
    float l = t.fn_800FC214("left", 0.1f);
    float r = t.fn_800FC214("right", 0.9f);
    float top = t.fn_800FC214("top", 0.5f);
    float b = t.fn_800FC214("bottom", 0.9f);
    float x = screen.unk0 * (l - 0.5f);
    float y = screen.unk4 * (0.5f - b);
    unk44 = Struct_80078F5C(x, y);
    unk4C = Struct_80078F5C((r - 0.5f) * screen.unk0 - x, screen.unk4 * (0.5f - top) - y);
}

void Class_800D63C0::fn_800D6A98(std::string& text, Class_800FBE84& t, const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 169 of 411 instructions differ (ours has 12 fewer), starting before the call
    // to Class_800FBE84::fn_800FC2A4.
    unk84 = (Class_800FFE88*)fn_800625E8(t.fn_800FC2A4("font", "interface/courier new14"), 0);
    if (!unk84) {
        unk84 = fn_8014BDB0();
    }
    unk98 = t.fn_800FC214("teletypeRate", 25.0f);
    unk9C = t.fn_800FBE84_inline("tabStop", 20);
    Struct_8014BD20 screen = fn_8014BD20();
    t.fn_800FBD6C("textPos");
    float l = t.fn_800FC214("left", 0.1f);
    float r = t.fn_800FC214("right", 0.9f);
    float top = t.fn_800FC214("top", 0.5f);
    float b = t.fn_800FC214("bottom", 0.9f);
    unk74 = (l - 0.5f) * screen.unk0;
    unk78 = screen.unk4 * (0.5f - top);
    unk7C = (r - 0.5f) * screen.unk0;
    unk80 = screen.unk4 * (0.5f - b);
    t.fn_800FC0D4(lbl_803BEE50);
    t.fn_800FBD6C(name);
    t.fn_800FBD6C("textColor");
    float a = t.fn_800FC214("alpha", 1.0f);
    float cr = t.fn_800FC214("red", 0.0f);
    float cg = t.fn_800FC214("green", 0.0f);
    float cb = t.fn_800FC214("blue", 0.0f);
    Struct_800D63C0_Color& ref = unk88;
    ref.unk0 = cr;
    ref.unk4 = cg;
    ref.unk8 = cb;
    ref.unkC = a;
    unkA8.clear();
    for (;;) {
        int p = text.find("<page>", 0);
        if (p < 0) {
            fn_800D879C(text);
            unkB8 = unkA8.begin();
            return;
        }
        std::string page(text, 0, p);
        fn_800D879C(page);
        text = std::string(text, p + 6);
    }
}

void Class_800D63C0::fn_800D7104(const char* audio, Class_800FBE84& t, const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 77 of 321 instructions differ
    // (ours has 4 fewer), starting before the call to Class_800FBE84::fn_800FC0D4.
    t.fn_800FC0D4(lbl_803BEE50);
    t.fn_800FBD6C(name);
    if (!audio) {
        audio = "";
    }
    std::string a(t.fn_800FC2A4("audio", audio));
    unk58.clear();
    unk6C = 0;
    t.fn_800FBD6C("musicVolume");
    if (a.begin() == a.end()) {
        return;
    }
    unk54 = t.fn_800FC140("streamingAudio", 0);
    if (unk54) {
        fn_801463C0(a.c_str());
        fn_801464E8(0.0f);
        return;
    }
    const Struct_801500D4_Data* s = (const Struct_801500D4_Data*)fn_8006CAE0(a.c_str(), 0);
    if (s) {
        fn_8006CA9C(s);
        return;
    }
    char buf[0x104];
    buf[0] = 0;
    int i;
    if (unk20 == -1) {
        for (i = unk1C;; i++) {
            fn_8004E8B8(buf, "%s%03d", a.c_str(), i);
            const Struct_801500D4_Data* c = (const Struct_801500D4_Data*)fn_8006CAE0(buf, 0);
            if (!c) {
                break;
            }
            unk58.push_back(c);
        }
    } else {
        for (i = unk1C; i < unk1C + unk20; i++) {
            fn_8004E8B8(buf, "%s%03d", a.c_str(), i);
            const Struct_801500D4_Data* c = (const Struct_801500D4_Data*)fn_8006CAE0(buf, 0);
            if (!c && i == unk1C) {
                return;
            }
            unk58.push_back(c);
        }
    }
    if (unk58.size()) {
        unk68 = unk58.begin();
        unk6C = fn_8014458C(*unk58.begin(), 1, 0);
        if (unk6C) {
            unk6C->fn_80144B28();
            unk6C->fn_80144BEC();
        }
    }
}

int Class_800D63C0::fn_800D7608(const char* name)
{
    unk10 = 0;
    unkA0 = 0;
    Class_800FBE84 t(lbl_803BEE50);
    if (!t.fn_800FBD6C(name)) {
        return 0;
    }
    unk18 = name;
    unk4 = t.fn_800FC140("canDisable", 0);
    unk8 = t.fn_800FC140("blocking", 1);
    unkC = t.fn_800FC140("hideGui", 1);
    unk14 = t.fn_800FC140("allowClickThrough", 1);
    unkA4 = t.fn_800FC214("endOfPagePause", 0.0f);
    unk1C = t.fn_800FBE84_inline("sequenceStart", 0);
    unk20 = t.fn_800FBE84_inline("sequenceLength", -1);
    unk24 = 0;
    const char* image = t.fn_800FC2A4("image", 0);
    if (image) {
        fn_800D6688(image, t);
    }
    t.fn_800FC0D4(lbl_803BEE50);
    t.fn_800FBD6C(name);
    std::string text;
    text = t.fn_800FC2A4("gamecube_text", "");
    if (!text.size()) {
        text = t.fn_800FC2A4("text", "");
    }
    if (text.size()) {
        fn_800D6A98(text, t, name);
    }
    fn_800D7104(image, t, name);
    if (unk8) {
        fn_800D63C0_inline(14);
    }
    return 1;
}

int Class_800D63C0::fn_800D7CF0()
{
    if (!unk58.size() || unk68 == unk58.end()) {
        return 1;
    }
    if (unk6C && unk6C->fn_80144B7C()) {
        unk6C->fn_80144B5C();
    }
    unk68++;
    if (unk68 == unk58.end()) {
        return 1;
    }
    if (!(!*unk68)) {
        unk6C = fn_8014458C(*unk68, 1, 0);
        if (unk6C) {
            unk6C->fn_80144B28();
            unk6C->fn_80144BEC();
        }
    } else {
        unk6C = 0;
    }
    return 0;
}

void Class_800D63C0::fn_800D7E08()
{
    // NON-MATCHING: 8 of 121 instructions differ (ours has 1 more), starting before the call to
    // fn_8006CAE0.
    float t = unk10;
    for (Struct_800D63C0_Line* l = unkB8->unk0.begin(); l != unkB8->unk0.end(); l++) {
        if (l->unk24 == 0.0f) {
            l->unk34 = l->unk0.size();
        } else {
            int shown = l->unk34;
            float left = t - l->unk30 * 60.0f;
            float need = (float)l->unk0.size() / (l->unk24 * (1.0f / 60.0f));
            if (need <= left) {
                l->unk34 = l->unk0.size();
                t = left - need;
            } else {
                if (left <= 0.0f) {
                    l->unk34 = 0;
                    return;
                }
                l->unk34 = (int)(left * (1.0f / 60.0f) * l->unk24);
                t = 0.0f;
            }
            if (l->unk34 > shown) {
                const Struct_801500D4_Data* d = (const Struct_801500D4_Data*)fn_8006CAE0(lbl_803BEE4C, 0);
                if (d) {
                    Class_801452A8* s = fn_8014458C(d, 1, 0);
                    if (s) {
                        s->fn_801449D4(-25.0f);
                        s->fn_80144B28();
                        s->fn_80144BEC();
                    }
                }
            }
        }
    }
}

int Class_800D63C0::fn_800D7FE8()
{
    // NON-MATCHING: 14 of 235 instructions differ (ours has 2 more), starting before the call to
    // fn_801967A8.
    if (unkA0) {
        unkA0--;
    } else {
        unk10++;
    }
    unk70 = unk6C && !unk6C->fn_80144B7C() ? 0 : 1;
    int pressed = 0;
    Class_80199134* pad = fn_801967A8(lbl_803BFF44);
    if (fn_800D7FE8_inline(pad, 0)) {
        pressed = 1;
        unk2C = 1;
        pad->unk64[0] = pad->unk18[0] > 0.0f;
    } else if (unkBC) {
        if (fn_800D7FE8_inline(pad, 1)) {
            unk2C = 0;
            pressed = 1;
            pad->unk64[1] = pad->fn_80199134_inline3(1);
        }
    }
    if (unk10 >= unkB8->unk24 && !unk70 && !unkBC && pressed) {
        unk24++;
        int last = unk20 != -1 && unk24 >= unk20;
        int pages = last || fn_800DFB54();
        int images = last || fn_800DFBA0();
        int audio = last || fn_800D7CF0();
        if (pages && images && audio) {
            if (!unk4) {
                unk28 = 1;
                return unk8;
            }
        } else {
            unk10 = 0;
            unkA0 = 0;
        }
    } else {
        if (unk8 && unk14 && pressed) {
            unk70 = 0;
            if (unkBC) {
                unk28 = 1;
                unk10 = unkB8->unk24;
                unkBC = 0;
            } else {
                int t;
                if (!unkA8.size()) {
                    t = (int)(unkA4 * 60.0f);
                } else {
                    t = unkB8->unk20;
                    if (unk10 >= t) {
                        unk10 = unkB8->unk24;
                        fn_800D7E08();
                        return unk8;
                    }
                }
                unk10 = t;
            }
        }
    }
    fn_800D7E08();
    return unk8;
}

void Class_800D63C0::fn_800D838C()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 104 of 260 instructions differ (ours has 7 fewer), starting before the call
    // to fn_8015DA50.
    if (unk30.size()) {
        fn_8015DA50(lbl_80389154, *unk40, unk10 * 5.0f * (1.0f / 60.0f), 0, 0);
        fn_8015E284(unk44.unk0, unk44.unk4, unk4C.unk0, unk4C.unk4);
        fn_8015E3B8();
    }
    Class_800FFE88* font = 0;
    Struct_80078F5C at;
    at.unk0 = unk74;
    at.unk4 = unk78;
    Struct_800D63C0_Color c;
    c.unk0 = 0.0f;
    c.unk4 = 0.0f;
    c.unk8 = 0.0f;
    c.unkC = 0.0f;
    if (unkB8->unk0.size()) {
        for (Struct_800D63C0_Line* it = unkB8->unk0.begin(); it != unkB8->unk0.end(); it++) {
            Struct_800D63C0_Line l(*it);
            if (l.unk10 != font || l.unk14.unk0 != c.unk0 || l.unk14.unk4 != c.unk4 ||
                l.unk14.unk8 != c.unk8 || l.unk14.unkC != c.unkC) {
                c = l.unk14;
                fn_801002D4(l.unk10, &c);
                font = l.unk10;
            }
            if (l.unk28) {
                at.unk0 = unk74 + l.unk28;
            }
            if (l.unk0.size() > (unsigned long)l.unk34) {
                at = fn_80078F5C(1.0f, font, at, l.unk0.begin(), l.unk0.begin() + l.unk34);
                break;
            }
            at = fn_80078F5C(1.0f, font, at, l.unk0.c_str());
            if (l.unk2C) {
                at.unk0 = unk74;
                at.unk4 -= l.unk2C * font->unk4;
            }
        }
    }
    if (unkB8->unk10.size()) {
        void* tex = 0;
        for (Struct_800D63C0_Icon* i = unkB8->unk10.begin(); i != unkB8->unk10.end(); i++) {
            if (i->unk14 <= unk10) {
                if (i->unk0 != tex) {
                    Vec4 w(1.0f, 1.0f, 1.0f, 1.0f);
                    fn_8015DA50(w, i->unk0, 0.0f, 0xC0000, 0);
                    tex = i->unk0;
                }
                fn_8015E284(i->unk4, i->unk8, i->unkC, i->unk10);
            }
        }
    }
    fn_8015E3B8();
}

// Ends the current line at a tag: the text before it becomes a line
static inline void fn_800D879C_inline(Struct_800D63C0_Page& page, Struct_800D63C0_Line& cur, float& x, int lt, int gt)
{
    if (!(lt == 0)) {
        std::string save(cur.unk0);
        cur.unk0.erase(lt);
        page.unk0.push_back(cur);
        if (cur.unk24 > 0.01f) {
            page.unk20 += (int)(cur.unk0.size() / (cur.unk24 * (1.0f / 60.0f)));
        }
        cur.unk30 = 0.0f;
        cur.unk2C = 0;
        cur.unk28 = 0;
        cur.unk38 = 0;
        x += cur.unk10->fn_801003C8(cur.unk0.c_str());
        cur.unk0 = save;
        cur.unk0.erase(0, gt + 1);
    } else {
        cur.unk0.erase(0, gt + 1);
    }
}

// A tag's argument without the spaces around it
static inline void fn_800D879C_inline2(std::string& s)
{
    while (' ' == s[0]) {
        s.erase(0, 1);
    }
    while (s[s.size() - 1] == ' ') {
        s.erase(s.size() - 1);
    }
}

void Class_800D63C0::fn_800D879C(std::string& text)
{
    // NON-MATCHING: the frame is 0x48 bytes smaller. The original's tag branches put their
    // strings 8 bytes higher (from 0x88; its width test's temporary keeps 0x30 for the whole `if`,
    // as if the `substr` were in the condition, which scores lower here), so its slots for the
    // 4-byte reference temporaries start at 0xE8 (ours 0xB4). It also writes the color into an
    // unused local Vec4 and the icon's texture straight into the icon.
    Struct_800D63C0_Page page;
    page.unk0.clear();
    page.unk10.clear();
    page.unk24 = 0;
    page.unk20 = 0;
    Struct_800D63C0_Line cur;
    cur.unk0 = text;
    cur.unk10 = unk84;
    cur.unk24 = unk98;
    cur.unk14 = unk88;
    int width = (int)(unk7C - unk74);
    cur.unk28 = 0;
    cur.unk30 = 0.0f;
    cur.unk2C = 0;
    cur.unk34 = 0;
    int done = 0;
    int tab = unk9C;
    float x = 0.0f;
    float y = unk78;
    while (!done) {
        int lt = cur.unk0.find('<', 0);
        if (lt >= 0) {
            if (x + cur.unk10->fn_801003C8(std::string(cur.unk0, 0, lt).c_str()) < (float)width) {
                int gt = cur.unk0.find(">", lt);
                if (gt == -1) {
                    gt = cur.unk0.size();
                }
                if (cur.unk0.compare(lt, 6, "<pause") == 0) {
                    float t = atof(std::string(cur.unk0, lt + 6, gt - (lt + 6)).c_str());
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    cur.unk30 += t;
                    page.unk20 += (int)(t * 60.0);
                } else if (cur.unk0.compare(lt, 4, "<br>") == 0) {
                    std::string save(cur.unk0);
                    cur.unk0.erase(lt);
                    x = 0.0f;
                    cur.unk2C++;
                    y -= cur.unk10->unk4;
                    page.unk0.push_back(cur);
                    if (cur.unk24 > 0.01f) {
                        page.unk20 += (int)(cur.unk0.size() / (cur.unk24 * (1.0f / 60.0f)));
                    }
                    cur.unk30 = 0.0f;
                    cur.unk2C = 0;
                    cur.unk28 = 0;
                    cur.unk38 = 0;
                    cur.unk0 = save;
                    cur.unk0.erase(0, gt + 1);
                } else if (cur.unk0.compare(lt, 7, "<settab") == 0) {
                    tab = atoi(std::string(cur.unk0, lt + 7, gt - (lt + 7)).c_str());
                    unk9C = tab;
                    cur.unk0.erase(lt, gt - lt + 1);
                } else if (cur.unk0.compare(lt, 5, "<tab>") == 0) {
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    if (cur.unk28) {
                        x = ceilf(x / (float)tab) * (float)tab;
                    } else {
                        x = ceilf((x + 1.0f) / (float)tab) * (float)tab;
                    }
                    cur.unk28 += (int)x;
                } else if (cur.unk0.compare(lt, 5, "<font") == 0) {
                    std::string name = std::string(cur.unk0, lt + 5, gt - (lt + 5));
                    fn_800D879C_inline2(name);
                    Class_800FFE88* f = (Class_800FFE88*)fn_800625E8(name.c_str(), 0);
                    if (f) {
                        unk84 = f;
                        fn_800D879C_inline(page, cur, x, lt, gt);
                        cur.unk10 = f;
                    } else {
                        cur.unk0.erase(lt, gt - lt + 1);
                    }
                } else if (cur.unk0.compare(lt, 6, "<color") == 0) {
                    std::string name = std::string(cur.unk0, lt + 6, gt - (lt + 6));
                    fn_800D879C_inline2(name);
                    Class_800FBE84 c("TextColors");
                    c.fn_800FBD6C(name.c_str());
                    float a = c.fn_800FC214("alpha", 1.0f);
                    float r = c.fn_800FC214("red", 0.0f);
                    float g = c.fn_800FC214("green", 0.0f);
                    float b = c.fn_800FC214("blue", 0.0f);
                    unk88.unk0 = r;
                    unk88.unk4 = g;
                    unk88.unk8 = b;
                    unk88.unkC = a;
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    cur.unk14 = unk88;
                } else if (cur.unk0.compare(lt, 5, "<rate") == 0) {
                    unk98 = atoi(std::string(cur.unk0, lt + 5, gt - (lt + 5)).c_str());
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    cur.unk24 = unk98;
                } else if (cur.unk0.compare(lt, 5, "<icon") == 0) {
                    std::string name = std::string(cur.unk0, lt + 5, gt - (lt + 5));
                    fn_800D879C_inline2(name);
                    Class_800FBE84 c("Icons");
                    c.fn_800FBD6C(name.c_str());
                    int w = (int)c.fn_800FC214("w", 0.0f);
                    int h = (int)c.fn_800FC214("h", 0.0f);
                    const char* tn = c.fn_800FC2A4("texturename", 0);
                    void* tex;
                    if (!(!tn || !(tex = fn_800625BC(tn, 0)))) {
                        Struct_800D63C0_Icon icon;
                        fn_800D879C_inline(page, cur, x, lt, gt);
                        icon.unk14 = page.unk20;
                        icon.unk0 = tex;
                        icon.unk4 = x + unk74;
                        icon.unk8 = y;
                        icon.unkC = w;
                        icon.unk10 = h;
                        page.unk10.push_back(icon);
                        x += w;
                        cur.unk28 = (int)x;
                        if (h < cur.unk38) {
                            h = cur.unk38;
                        }
                        cur.unk38 = h;
                    } else {
                        cur.unk0.erase(lt, gt - lt + 1);
                    }
                } else {
                    cur.unk0.erase(lt, gt - lt + 1);
                }
                continue;
            }
        }
        {
            std::string rest(cur.unk0);
            int sp = 0;
            int wrapped = 0;
            while (cur.unk0.end() != cur.unk0.begin()) {
                if (x + cur.unk10->fn_801003C8(cur.unk0.c_str()) <= (float)width) {
                    break;
                }
                wrapped = 1;
                sp = cur.unk0.rfind(' ');
                if (sp > -1) {
                    cur.unk0.erase(sp);
                } else {
                    cur.unk0.erase(0, std::string::npos);
                }
            }
            x = 0.0f;
            cur.unk2C++;
            y -= cur.unk10->unk4;
            page.unk0.push_back(cur);
            if (cur.unk24 > 0.01f) {
                page.unk20 += (int)(cur.unk0.size() / (cur.unk24 * (1.0f / 60.0f)));
            }
            cur.unk30 = 0.0f;
            cur.unk2C = 0;
            cur.unk28 = 0;
            cur.unk38 = 0;
            if (wrapped) {
                cur.unk0 = rest;
                if (sp >= 0) {
                    cur.unk0.erase(0, sp + 1);
                }
            } else {
                done = 1;
            }
        }
    }
    page.unk24 = (int)(unkA4 * 60.0f + page.unk20);
    unkA8.push_back(page);
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

inline void* fn_800625E8(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'font', a);
}

inline void* fn_8006CAE0(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE54 = 0;
int lbl_803BEE58 = 0;
int lbl_803BEE5C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
