#line 2 "c:/ad/jack/src/elem/mud/unk_8010A5D0.cpp"
// The debug menus: items that hold items (a tree, shown as lines), pages that draw a tree in a
// window and move a selection through it with the pad, and the stack of open pages. Items are
// reference counted; a page keeps a weak pointer to its selection. All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <vector>
#include <algorithm>
#include <math.h>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/unk_8010A5D0.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

extern "C" int strcasecmp(const char* a, const char* b);

struct Struct_80078F5C {
    char unk0[0x20];
};

Struct_80078F5C fn_80078F5C(Class_800FFE88* font, const float* pos, const char* s, float scale);  // draws text
Class_800FFE88* fn_8014BDB0();  // the debug font
void fn_8015DA50(const Vec4& color, void* b, float a, int c, int d);
void fn_8015E284(float x, float y, float w, float h);  // a filled rectangle
void fn_8015E4B4(const float* a, const float* b);      // a line
void fn_8015E3B8();

// The pad buttons the pages read
int lbl_803BF018 = 7;  // choose
int lbl_803BF01C = 7;
int lbl_803BF020 = 4;  // back
int lbl_803BF024 = 1;
int lbl_803BF028 = 5;  // page up
int lbl_803BF02C = 6;  // page down

// Sorts items by name. NON-MATCHING: the sort templates differ, and so do the implicit
// destructors of the item and page classes.
struct Struct_8010E068 {
    bool operator()(const Class_80107B24_Ref<Class_8010DED8>& a, const Class_80107B24_Ref<Class_8010DED8>& b) const
    {
        return strcasecmp(a->unk20.unk0, b->unk20.unk0) < 0;
    }
};

// Whether a button was just pressed (it is marked as seen)
static inline bool fn_8010B454_inline(Class_80199134* pad, int b)
{
    if (pad->fn_80199134_inline3(b) && !pad->unk64[b]) {
        pad->unk64[b] = 1;
        return true;
    }
    return false;
}

Class_8010DED8* Class_8010DED8::fn_8010DA10() const
{
    return unkC;
}

Class_8010AC9C* Class_8010DED8::fn_8010DA18()
{
    return 0;
}

int Class_8010DED8::fn_8010DA20() const
{
    return unk10.size();
}

Class_8010DED8* Class_8010DED8::fn_8010DA34(int i) const
{
    return unk10[i].unk0;
}

Class_8010DED8& Class_8010DED8::fn_8010DA44(const Struct_8010DA44& name)
{
    *(Struct_8010DA44*)unk20.unk0 = name;
    return *this;
}

char* Class_8010DED8::fn_8010DA98()
{
    return unk20.unk0;
}

void Class_8010DED8::fn_8010DAA0(int c)
{
    unk84 = c;
}

void Class_8010DED8::fn_8010DAA8(int c)
{
    unk88 = c;
}

Class_8010DED8* Class_8010DED8::fn_8010DAB0(Func_8010DED8 f, int data)
{
    unk8C = f;
    unk90 = data;
    return this;
}

int Class_8010DED8::fn_8010DAC0()
{
    return 1;
}

void Class_8010DED8::fn_8010DAC8()
{
}

int Class_8010DED8::fn_8010DACC() const
{
    return unk94;
}

void Class_8010DED8::fn_8010DAD4()
{
    unk94 = fn_v07(1);
}

int Class_8010DED8::fn_8010DB1C()
{
    unk94 = fn_v07(0);
    return unk94 ^ 1;
}

int Class_8010DED8::fn_8010DB68()
{
    if (unk94) {
        unk94 = fn_v07(0);
        return unk94 ^ 1;
    }
    unk94 = fn_v07(1);
    return unk94;
}

int Class_8010DED8::fn_v07(int open)
{
    return 0;
}

Class_8010DED8* fn_8010DBEC(int c)
{
    Class_8010DED8* it = new Class_8010DED8;
    it->unk84 = c;
    return it;
}

Class_8010DED8* fn_8010DC24(int c, int fixed)
{
    Class_8010DED8* it = new Class_8010DED8;
    it->unk84 = c;
    it->unk88 = fixed;
    return it;
}

Class_8010DED8* fn_8010DC68(int c, Func_8010DED8 f, int data)
{
    Class_8010DED8* it = new Class_8010DED8;
    it->unk84 = c;
    it->unk8C = f;
    it->unk90 = data;
    return it;
}

Class_8010DED8* fn_8010DCB4(int c, int fixed, Func_8010DED8 f, int data)
{
    Class_8010DED8* it = new Class_8010DED8;
    it->unk84 = c;
    it->unk88 = fixed;
    it->unk8C = f;
    it->unk90 = data;
    return it;
}

Class_8010DED8::Class_8010DED8() : unkC(0)
{
    unk84 = 2;
    unk88 = -1;
    unk8C = 0;
    unk90 = 0;
    unk94 = 0;
}

Class_8010DED8::Class_8010DED8(const char* name) : unkC(0), unk20(name)
{
    unk84 = 2;
    unk88 = -1;
    unk8C = 0;
    unk90 = 0;
    unk94 = 0;
}

Class_8010DED8::Class_8010DED8(char* name) : unkC(0), unk20(name)
{
    unk84 = 2;
    unk88 = -1;
    unk8C = 0;
    unk90 = 0;
    unk94 = 0;
}

void Class_8010DED8::fn_8010E068()
{
    std::sort(unk10.begin(), unk10.end(), Struct_8010E068());
}

void Class_8010DED8::fn_8010E09C(int first, int last)
{
    std::sort(unk10.begin() + first, unk10.begin() + last, Struct_8010E068());
}

int Class_8010DED8::fn_8010E0DC()
{
    int n = 0;
    for (Class_8010DED8* p = this; p; p = p->fn_8010E120()) {
        n++;
    }
    return n;
}

Class_8010DED8* Class_8010DED8::fn_8010E120()
{
    if (unk10.begin() != unk10.end()) {
        return unk10.begin()->unk0;
    }
    if (unkC) {
        return unkC->fn_8010E1A8(this);
    }
    return 0;
}

Class_8010DED8* Class_8010DED8::fn_8010E170()
{
    if (!unkC) {
        return 0;
    }
    return unkC->fn_8010E21C(this);
}

Class_8010DED8* Class_8010DED8::fn_8010E1A8(Class_8010DED8* item)
{
    Class_80107B24_Ref<Class_8010DED8>* it = std::find(unk10.begin(), unk10.end(), item);
    if (++it != unk10.end()) {
        return it->unk0;
    }
    if (unkC) {
        return unkC->fn_8010E1A8(this);
    }
    return 0;
}

Class_8010DED8* Class_8010DED8::fn_8010E21C(Class_8010DED8* item)
{
    Class_80107B24_Ref<Class_8010DED8>* it = std::find(unk10.begin(), unk10.end(), item);
    if (it != unk10.begin()) {
        return it[-1].unk0->fn_8010E274();
    }
    return this;
}

Class_8010DED8* Class_8010DED8::fn_8010E274()
{
    if (unk10.empty()) {
        return this;
    }
    return unk10.back().unk0->fn_8010E274();
}

int Class_8010DED8::fn_8010E28C()
{
    int n = 0;
    for (Class_8010DED8* p = fn_8010E170(); p; p = p->fn_8010E170()) {
        n++;
    }
    return n;
}

void Class_8010DED8::fn_8010E2F4()
{
    if (unk8C) {
        ((void (*)(Class_8010DED8*, int))unk8C)(this, unk90);
    }
}

void Class_8010DED8::fn_8010E328(int a)
{
    if (a) {
        unk84 = 3;
        return;
    }
    if (unk88 != -1) {
        unk84 = unk88;
        return;
    }
    if (!unkC) {
        unk84 = 0;
        return;
    }
    if (unk10.size() != 0) {
        unk84 = 1;
        return;
    }
    unk84 = 2;
}

void Class_8010DED8::fn_8010E378()
{
    fn_8010DAC8();
    for (Class_80107B24_Ref<Class_8010DED8>* p = unk10.begin(); p != unk10.end(); p++) {
        p->unk0->fn_8010E378();
    }
}

void fn_8010E3FC(Class_8010DED8* item)
{
    if (item->unk94) {
        item->unk94 = item->fn_v07(0);
    } else {
        item->unk94 = item->fn_v07(1);
    }
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->fn_8010BD28(item->fn_8010E274());
}

Class_8010AC9C* Class_8010DED8::fn_8010E484()
{
    for (Class_8010DED8* p = this; p; p = p->unkC) {
        Class_8010AC9C* page = p->fn_8010DA18();
        if (page) {
            return page;
        }
    }
    return 0;
}

Class_8010AC9C* Class_8010DED8::fn_8010E4E0()
{
    for (Class_8010DED8* p = this; p; p = p->unkC) {
        Class_8010AC9C* page = p->fn_8010DA18();
        if (page && page->unk170) {
            return page;
        }
    }
    return 0;
}

void Class_8010AC9C::fn_8010E548(const char* title)
{
    fn_8010AA38(title);
}

void Class_8010AC9C::fn_8010E56C(Func_8010E56C f, int data)
{
    unk168 = f;
    unk16C = data;
}

void Class_8010AC9C::fn_8010E578()
{
    unk168 = 0;
    unk16C = 0;
}

void Class_8010C294::fn_8010E588()
{
    Class_8010AC9C* top = unk0.begin() == unk0.end() ? 0 : unk0.end()[-1].unk0;
    top->unk170 = 0;
    unk0.pop_back();
}

// The functions that are too large to be inlined

void Class_8010DED8::fn_8010A5D0()
{
    unk10.erase(unk10.begin(), unk10.end());
}

void Class_8010DED8::fn_8010A660(Class_8010DED8* item)
{
    item->unkC = this;
    unk10.push_back(Class_80107B24_Ref<Class_8010DED8>(item));
}

Class_8010DED8* Class_8010DED8::fn_8010A908(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    char buf[100];
    buf[0] = 0;
    vsnprintf(buf, sizeof(buf), fmt, args);
    Class_8010DED8* it = new Class_8010DED8(buf);
    fn_8010A660(it);
    return it;
}

Class_8010DED8* Class_8010DED8::fn_8010AA38(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(unk20.unk0, sizeof(unk20), fmt, args);
    return this;
}

int Class_8010DED8::fn_8010AAE8(const float* pos, const Struct_8010AC9C_Style* style, int skip, int n)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 69 of 110 instructions differ
    // (ours has 1 more), starting before the call to fn_801002D4.
    float p[2];
    p[0] = pos[0];
    p[1] = pos[1];
    float lh = (float)style->unk88->unk4;
    if (skip < 1) {
        fn_801002D4(style->unk88, &style->unk0[unk84]);
        fn_80078F5C(style->unk88, p, unk20.unk0, 1.0f);
        fn_8015E3B8();
        p[1] -= lh;
    }
    int k = 1;
    p[0] += style->unk94 * style->unk88->fn_80100324(' ').unk18;
    for (Class_80107B24_Ref<Class_8010DED8>* it = unk10.begin(); it != unk10.end() && k < n; it++) {
        int s = skip - k;
        int m = it->unk0->fn_8010AAE8(p, style, s, n - k);
        int hidden;
        if (s >= 1) {
            hidden = m;
            if (m > s) {
                hidden = s;
            }
        } else {
            hidden = 0;
        }
        k += m;
        p[1] -= (float)(m - hidden) * lh;
    }
    return k;
}

Class_8010AC9C::Class_8010AC9C() : unk134(10), unk138(0.0f), unk13C(0), unk144(0), unk148(0), unk15C(0),
                                   unk160(0), unk164(0), unk168(0), unk16C(0), unk170(0)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 150 instructions differ
    // (ours has 8 fewer), starting before the call to Class_8010DED8::fn_8010AA38.
    fn_8010AA38("No title");
    unk98.unk94 = 3.0f;
    unk98.unk98 = 0.0f;
    Vec4* c = unk98.unk0;
    c[0].unk0 = 0.27f;
    c[0].unk4 = 0.3f;
    c[0].unk8 = 0.94f;
    c[0].unkC = 1.0f;
    c[1].unk0 = 0.13f;
    c[1].unk4 = 0.85f;
    c[1].unk8 = 0.33f;
    c[1].unkC = 1.0f;
    c[2].unk0 = 0.84f;
    c[2].unk4 = 0.46f;
    c[2].unk8 = 0.15f;
    c[2].unkC = 1.0f;
    c[3].unk4 = c[3].unk0 = 0.84f;
    c[3].unk8 = 0.16f;
    c[3].unkC = 1.0f;
    c[4].unk0 = 0.0f;
    c[4].unk4 = 0.0f;
    c[4].unk8 = 0.0f;
    c[4].unkC = 0.75f;
    c[5].unk0 = 1.0f;
    c[5].unk8 = 0.0f;
    c[5].unk4 = 0.0f;
    c[6].unk0 = c[5].unkC = 1.0f;
    c[6].unk8 = c[6].unk4 = 0.3f;
    c[6].unkC = 1.0f;
    c[7].unk0 = 0.63f;
    c[7].unk4 = 0.47f;
    c[7].unk8 = 0.92f;
    c[7].unkC = 1.0f;
    unk84 = 0;
    __typeof__(unk98)& r = unk98;
    r.unk80 = 5.0f;
    r.unk84 = 5.0f;
    r.unk88 = 0;
    r.unk8C = 2.0f;
    r.unk90 = 2.0f;
}

void Class_8010AC9C::fn_8010AEF4()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 143 of 344 instructions
    // differ, starting before the call to fn_8014BA38.
    fn_8014BA38(0, Struct_8014BD20(1.0f, 1.0f));
    Struct_8014BD20 size = fn_8014BD20();
    Struct_8014BD20 box(size.unk0 * 0.95f, size.unk4 * 0.5f);
    Class_800FFE88* font = fn_8014BDB0();
    unk98.unk88 = font;
    if (!font) {
        return;
    }
    float lh = (float)font->unk4;
    int lines = (int)(box.unk4 / lh);
    int total = fn_8010E0DC();
    if (lines > total) {
        lines = total;
    }
    if (lines < 2) {
        lines = 2;
    }
    box.unk4 = (float)lines * lh;
    Struct_8014BD20 pos((float)(int)floor(box.unk0 * -0.5f + 0.5), (float)(int)floor(box.unk4 * 0.5f + 0.5));
    Struct_8014BD20 margin(unk98.unk80, unk98.unk84);
    float x0 = pos.unk0 - margin.unk0;
    float bw = box.unk0 + (margin.unk0 + margin.unk0);
    float y0 = (pos.unk4 - box.unk4) - margin.unk4;
    float bh = box.unk4 + (margin.unk4 + margin.unk4);
    fn_8015DA50(unk98.unk0[4], 0, 0.0f, 0, 0);
    fn_8015E284(x0, y0, bw, bh);
    float x1 = x0 + bw;
    float y1 = y0 + bh;
    fn_8015DA50(unk98.unk0[5], 0, 0.0f, 0, 0);
    float a[2];
    float b[2];
    a[0] = x0;
    a[1] = y0;
    b[0] = x1;
    b[1] = y0;
    fn_8015E4B4(a, b);
    a[0] = x1;
    a[1] = y0;
    b[0] = x1;
    b[1] = y1;
    fn_8015E4B4(a, b);
    a[0] = x1;
    a[1] = y1;
    b[0] = x0;
    b[1] = y1;
    fn_8015E4B4(a, b);
    a[1] = y1;
    b[0] = x0;
    b[1] = y0;
    a[0] = x0;
    fn_8015E4B4(a, b);
    fn_8015E3B8();

    // Scroll so that the items asked for are shown, then the selection
    for (Class_80107B24_Ref<Class_8010DED8>* it = unk14C.begin(); it != unk14C.end(); it++) {
        int d = it->unk0->fn_8010E28C();
        if (d < unk148) {
            unk148 = d;
        } else if (d > unk148 + lines - 2) {
            unk148 = d - lines + 2;
        }
    }
    unk14C.erase(unk14C.begin(), unk14C.end());
    if (unk13C.fn_801960B8_inline2()) {
        unsigned int d = unk144;
        if (d < unk148) {
            unk148 = d;
        } else {
            if (d > (unk148 + lines - 2)) {
            unk148 = d - lines + 2;
        }
        }
    }
    int last = total - lines + 1;
    if (unk148 > last) {
        unk148 = last;
    }
    if (unk148 < 1) {
        unk148 = 1;
    }

    // The title, then the lines
    float p[4];
    p[0] = pos.unk0 - 0.0f;
    p[2] = 0.0f;
    p[3] = (float)*(int*)((char*)unk98.unk88 + 8);
    p[1] = pos.unk4 - p[3];
    fn_8010AAE8(p, &unk98, 0, 1);
    p[0] = pos.unk0 - 0.0f;
    p[2] = 0.0f;
    p[3] = lh + (float)*(int*)((char*)unk98.unk88 + 8);
    p[1] = pos.unk4 - p[3];
    fn_8010AAE8(p, &unk98, unk148, unk148 + lines - 1);
    unk15C = lines - 2;
}

void Class_8010AC9C::fn_8010B454(float dt)
{
    // NON-MATCHING: ours has an extra `mr r11, r9`; the original has `subi r0, r9, 0x8` where ours
    // has `subi r0, r11, 0x8` near the call to Class_8010AC9C::fn_8010B9C8.
    Class_80199134* pad = fn_801967A8(0);
    int choose = 0;
    if (fn_8010B454_inline(pad, lbl_803BF018) || fn_8010B454_inline(pad, lbl_803BF01C)) {
        choose = 1;
    }
    int back = 0;
    if (fn_8010B454_inline(pad, lbl_803BF020) || fn_8010B454_inline(pad, lbl_803BF024)) {
        back = 1;
    }
    bool down = pad->unk18[lbl_803BF02C] > 0.0f;
    bool up = pad->unk18[lbl_803BF028] > 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
    for (int i = 0; i < 3; i++) {
        dx += pad->unk0[i].unk0;
        dy += (*(pad->unk0 + i)).unk4;
    }
    switch (unk134) {
    case 0:
        if (unk168) {
            unk134 = 9;
        } else if (choose) {
            unk134 = 5;
        } else if (back) {
            unk134 = 6;
        } else if (dy > 0.1f) {
            unk138 = -0.2833333f;
            fn_8010B9C8(-1);
            unk134 = 2;
        } else if (dy < -0.1f) {
            unk138 = -0.2833333f;
            fn_8010B9C8(1);
            unk134 = 2;
        } else if (down) {
            unk138 = -0.2833333f;
            fn_8010B9C8(unk15C);
            unk134 = 3;
        } else if (up) {
            unk138 = -0.2833333f;
            fn_8010B9C8(-unk15C);
            unk134 = 4;
        }
        break;
    case 1:
        if (!choose && !back && !down && !up && fabsf(dy) < 0.1f) {
            unk134 = 0;
        }
        break;
    case 5:
        if (!choose) {
            unk134 = 7;
        }
        break;
    case 6:
        if (!back) {
            unk134 = 8;
        }
        break;
    case 3:
        if (down) {
            unk138 += dt;
            if (unk138 >= 0.05f) {
                fn_8010B9C8(unk15C);
                unk138 = 0.0f;
            }
        } else {
            unk134 = 0;
        }
        break;
    case 4:
        if (!up) {
            unk134 = 0;
        } else {
            unk138 += dt;
            if (unk138 >= 0.05f) {
                fn_8010B9C8(-unk15C);
                unk138 = 0.0f;
            }
        }
        break;
    case 2:
        if (fabsf(dy) <= 0.1f) {
            unk134 = 0;
        } else {
            unk138 += dt;
            if (unk138 >= 0.05f) {
                fn_8010B9C8(dy < 0.0f ? 1 : -1);
                unk138 = 0.0f;
            }
        }
        break;
    case 7:
        if (unk13C.fn_801960B8_inline2()) {
            unk13C.fn_801960B8_inline2()->fn_8010E2F4();
            fn_8010B9C8(0);
        }
        unk134 = 1;
        break;
    case 8:
        if (unk160) {
            ((void (*)(Class_8010AC9C*, int))unk160)(this, unk164);
            fn_8010B9C8(0);
        }
        unk134 = 1;
        break;
    case 9:
        if (unk168) {
            Struct_8010B454_Pad s;
            s.unk0 = dt;
            s.unk4 = dx;
            s.unk8 = dy;
            s.unkC = choose;
            s.unk10 = back;
            s.unk14 = up;
            s.unk18 = down;
            unk168(&s, unk16C);
            return;
        }
        unk134 = 1;
        break;
    case 10:
        fn_8010B9C8(0);
        unk134 = 1;
        break;
    }
}

void Class_8010AC9C::fn_8010B9C8(int n)
{
    // NON-MATCHING: an if/else is laid out the other way round; 62 of 222 instructions differ (ours
    // has 6 more), starting before the call to Class_8010DED8::fn_8010E21C.
    Class_8010DED8* sel = unk13C.fn_801960B8_inline2() ? unk13C.fn_801960B8_inline2() : this;
    Class_8010DED8* p;
    for (p = sel; p; p = p->fn_8010E170()) {
        if (p->fn_8010DAC0()) {
            break;
        }
    }
    if (!p) {
        for (p = this; p && !p->fn_8010DAC0(); p = p->fn_8010E120()) {
        }
    }
    sel = p;
    if (sel) {
        Class_8010DED8* q = sel;
        while (n > 0) {
            q = q->fn_8010E120();
            if (!q) {
                break;
            }
            if (q->fn_8010DAC0()) {
                n--;
                sel = q;
            }
        }
        if (q) {
            while (n < 0) {
                q = q->fn_8010E170();
                if (!q) {
                    break;
                }
                if (q->fn_8010DAC0()) {
                    n++;
                    sel = q;
                }
            }
        }
    }
    if (sel && sel != unk13C.fn_801960B8_inline2()) {
        if (unk13C.fn_801960B8_inline2()) {
            unk13C.fn_801960B8_inline2()->fn_8010E328(0);
        }
        sel->fn_8010E328(1);
        unk13C = sel;
        unk144 = unk13C.fn_801960B8_inline2()->fn_8010E28C();
    }
    if (n < 0 && unk148 > 1) {
        n += unk148;
        if (n < 1) {
            n = 1;
        }
        unk148 = n;
    }
}

void Class_8010AC9C::fn_8010BD28(Class_8010DED8* item)
{
    unk14C.push_back(Class_80107B24_Ref<Class_8010DED8>(item));
}

void Class_8010C294::fn_8010BFCC(Class_80107B24_Ref<Class_8010AC9C> page)
{
    if (page->unk170) {
        page->unk170->fn_8010C294(page);
    }
    unk0.push_back(page);
    page->unk170 = this;
}

void Class_8010C294::fn_8010C294(Class_80107B24_Ref<Class_8010AC9C> page)
{
    unk0.erase(std::remove(unk0.begin(), unk0.end(), page), unk0.end());
    page->unk170 = 0;
}

void Class_8010C294::fn_8010C430(float dt)
{
    Class_80107B24_Ref<Class_8010AC9C> top(unk0.begin() == unk0.end() ? 0 : unk0.end()[-1].unk0);
    if (top.unk0) {
        top->fn_8010B454(dt);
    }
}

void Class_8010C294::fn_8010C4DC()
{
    Class_80107B24_Ref<Class_8010AC9C> top(unk0.begin() == unk0.end() ? 0 : unk0.end()[-1].unk0);
    if (top.unk0) {
        top->fn_8010AEF4();
    }
}

// Draws text one glyph at a time
Struct_80100058_UV fn_8010D648(Class_800FFE88* font, const float* pos, const char* s, float scale) return r
{
    // NON-MATCHING: the three vectors' stores are scheduled in another order and the registers are
    // allocated differently.
    Vec p(pos[0], pos[1], 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (; *s; s++) {
        const Struct_80100058& g = font->fn_80100324(*s);
        fn_80100058(g, p, up, right);
        p.unk0 += scale * g.unk18;
    }
    r.unk0 = p.unk0;
    r.unk4 = p.unk4;
}

#include "elem/unk_static88.h"
