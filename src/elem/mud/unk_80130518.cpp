#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/unk_80130518.cpp"
// The particle system: its components emit and update the particles, and a renderer draws them.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include "elem/mud/unk_80130518.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

void fn_8016A9DC(const Mat& m, int a);
extern Vec lbl_8037F094;  // the camera's position

float lbl_803BF0A8 = 3.33f;
float lbl_803BF0AC = 0.5f;
int lbl_803BF0B0 = 1000;
int lbl_803BF0B4 = 60;
int lbl_803BF0B8 = 0;
int lbl_803BF0BC = 0;
int lbl_803BF0C0 = 0;
int lbl_803BF0C4 = 0;
int lbl_803BF0C8 = 0;
int lbl_803BF0CC = 0;
int lbl_803BF0D0 = 0;

// Orders components by priority
struct Struct_801321EC_Less {
    bool operator()(Class_801201F0* a, Class_801201F0* b) const { return a->fn_v08() < b->fn_v08(); }
};

void Class_80131D94::fn_80130518(int n, Struct_80130518*& begin, Struct_80130518*& end)
{
    // NON-MATCHING: 49 of 99 instructions differ (ours has 3 fewer), starting before the call to
    // __14Class_80131EE4Ul.
    int max = unk14;
    int size = unkC - unk8;
    int want = size + n;
    if (want > max) {
        want = max;
    }
    int cap = unk10 - unk8;
    if (want > cap) {
        int grow = n * 4;
        if (grow < 16) {
            grow = 16;
        }
        grow += size;
        cap *= 2;
        if (cap < grow) {
            cap = grow;
        }
        if (cap > max) {
            cap = max;
        }
        Class_80131EE4& pool = fn_80131D28_inline();
        lbl_803BF0B8 -= unk10 - unk8;
        pool.fn_801306A4(this, cap);
        lbl_803BF0B8 += unk10 - unk8;
        cap = unk10 - unk8;
        want = (unkC - unk8) + n;
        if (want > cap) {
            want = cap;
        }
    }
    begin = unkC;
    unkC = unk8 + want;
    end = unkC;
    if (want > unk18) {
        unk18 = want;
    }
}

void Class_80131EE4::fn_801306A4(Class_80131D94* h, int n)
{
    // NON-MATCHING: 34 of 215 instructions differ (ours has 3 fewer), starting before the call to
    // memmove.
    unsigned int cap = h->unk10 - h->unk8;
    if (n > cap) {
        Class_80182020_It where(0);
        Struct_80130518* at = 0;
        int room = 0;
        if (h->next != h) {
            Class_80182020_It it(h->next);
            int r = (it == Class_80182020_It(&unk8) ? unk4 : static_cast<Class_80131D94*>(it.unk0)->unk8) - h->unk8;
            if (r >= n) {
                h->unk10 = h->unk8 + n;
                return;
            }
            if (r > cap) {
                h->unk10 = h->unk8 + r;
                cap = r;
            }
            it = Class_80182020_It(h->prev);
            if (it == Class_80182020_It(&unk8)) {
                r = h->unk10 - unk0;
            } else {
                r = h->unk10 - static_cast<Class_80131D94*>(it.unk0)->unk10;
            }
            if (r >= n) {
                int d = n - cap;
                memmove(h->unk8 - d, h->unk8, (h->unkC - h->unk8) * sizeof(Struct_80130518));
                h->unk8 -= d;
                h->unkC -= d;
                return;
            }
            at = h->unk10 - r;
            room = r;
            where = Class_80182020_It(h->next);
        }
        Struct_80130518* hi = unk4;
        for (Class_80182020_It it(unk8.prev); it != Class_80182020_It(&unk8); --it) {
            Class_80131D94* o = static_cast<Class_80131D94*>(it.unk0);
            int r = hi - o->unk10;
            if (r > room) {
                room = r;
                at = o->unk10;
                where = Class_80182020_It(o->next);
                if (room >= n) {
                    // leave the range before room to grow to its maximum
                    int m = hi - (o->unk8 + o->unk14);
                    if (m < n) {
                        m = n;
                    }
                    at += room - m;
                    room = m;
                    break;
                }
            }
            hi = o->unk8;
        }
        if (room < n) {
            int r = hi - unk0;
            if (r > room) {
                at = unk0;
                room = r;
                where = Class_80182020_It(unk8.next);
            }
        }
        if (room > cap) {
            int size = h->unkC - h->unk8;
            memmove(at, h->unk8, size * sizeof(Struct_80130518));
            h->unkC = at + size;
            h->unk8 = at;
            int r = room;
            if (r > n) {
                r = n;
            }
            h->unk10 = at + r;
            fn_801821CC(where.unk0, h);
        }
    } else if (n < cap) {
        if (n == 0) {
            fn_80182258(h);
            h->unk8 = 0;
            h->unkC = 0;
            h->unk10 = 0;
            return;
        }
        Struct_80130518* b = h->unk8;
        int size = h->unkC - b;
        int s = n;
        if (n > size) {
            s = size;
        }
        h->unkC = b + s;
        h->unk10 = b + n;
    }
}

void Class_80131EE4::fn_80130A00()
{
    // NON-MATCHING: the original walks an iterator in memory (a materialized test), but that form
    // scores 0% (ours moves the divisor constant and the call's arguments into the loop test)
    Class_80182020* it = unk8.next;
    while (it != &unk8) {
        Class_80131D94* h = static_cast<Class_80131D94*>(it);
        it = it->next;
        int size = h->unkC - h->unk8;
        int max = h->unk18 + (h->unk18 >> 1);
        if ((h->unk10 - h->unk8) > max) {
            lbl_803BF0B8 -= h->unk10 - h->unk8;
            fn_801306A4(h, max);
            lbl_803BF0B8 += h->unk10 - h->unk8;
        }
        h->unk18 = size;
    }
}

void Class_80131EE4::fn_80130ADC()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 16 of 111 instructions differ
    // (ours has 3 fewer), starting before the call to fn_801821CC.
    Class_80182020_It last(&unk8);
    --last;
    if (!(last != Class_80182020_It(&unk8))) {
        return;
    }
    Struct_80130518* dest = unk0;
    if (static_cast<Class_80131D94*>(last.unk0)->unk10 - dest < (unk4 - dest) >> 1) {
            return;
        }
    int moved = 0;
    for (Class_80182020_It it(unk8.next); it != Class_80182020_It(&unk8); ++it) {
            if (static_cast<Class_80131D94*>(it.unk0)->unk8 != dest) {
                Class_80182020_It l(&unk8);
                --l;
                if (l != it &&
                    static_cast<Class_80131D94*>(l.unk0)->unk10 - static_cast<Class_80131D94*>(l.unk0)->unk8 <=
                        static_cast<Class_80131D94*>(it.unk0)->unk8 - dest) {
                    // the last range fits into the gap
                    fn_801821CC(it.unk0, l.unk0);
                    it = l;
                }
                int size = static_cast<Class_80131D94*>(it.unk0)->unkC - static_cast<Class_80131D94*>(it.unk0)->unk8;
                moved += size;
                memmove(dest, static_cast<Class_80131D94*>(it.unk0)->unk8, size * sizeof(Struct_80130518));
                int d = static_cast<Class_80131D94*>(it.unk0)->unk8 - dest;
                static_cast<Class_80131D94*>(it.unk0)->unk8 = dest;
                static_cast<Class_80131D94*>(it.unk0)->unkC -= d;
                static_cast<Class_80131D94*>(it.unk0)->unk10 -= d;
                if (moved >= lbl_803BF0B0) {
                    return;
                }
            }
            dest = static_cast<Class_80131D94*>(it.unk0)->unk10;
        }
}

Class_801320B0::~Class_801320B0()
{
    // NON-MATCHING: the base destructor's copy isn't emitted.
    if (unkB4) {
        delete[] unkB4;
    }
}

void Class_801320B0::fn_80130DB4()
{
    if (unkD4 && unkD0 <= lbl_803BF0B4) {
        int i;
        for (i = 0; i < unkB8; i++) {
            Class_801201F0* c = unkB4[i];
            if (c->unk94) {
                c->fn_v04(&unk98, this);
            }
        }
        for (i = 0; i < unkB8; i++) {
            Class_801201F0* c = unkB4[i];
            if (c->unk94) {
                c->fn_v02(&unk98, this);
            }
        }
        if (unkD0 < 2 && unkC0) {
            if (unkC0->fn_v04()) {
                const Class_80131D94& p = unk98;
                unkC0->fn_v02(p.unk8, p.unkC);
            }
        }
        unkF0 = 0;
    }
    unkCC = unk94->unk0;
    unkD0++;
}

static inline Vec fn_80130F34_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

static inline Vec fn_80130F34_inline2(float r)  // the same in each axis, by value
{
    return Vec(r, r, r);
}

// Grows it by d on each side (by value, as unk_80155148.cpp's)
static inline void fn_80130F34_inline3(Class_80039DD0& b, Vec d)
{
    b.unk0 -= d;
    b.unkC += d;
}

void Class_801320B0::fn_80130F34(Class_80039DD0& out)
{
    // NON-MATCHING: 23 of 148 instructions differ (ours has 3 fewer), starting before the call to
    // Class_80039DD0::fn_8017EA60.
    if (!unkF0) {
        unkD8.fn_80039DD0();
        float s = 0.0f;
        Class_80131D94& v = unk98;
        Struct_80130518* e = v.unkC;
        for (Struct_80130518* p = v.unk8; p != e; p++) {
            if (p->unk24 > s) {
                s = p->unk24;
            }
            unkD8.fn_8017EA60(p->unk0);
        }
        unkF0 = 1;
        if (unkC0 && !unkD8.fn_80039DD0_inline()) {
            float r = unkC0->fn_v05() * s * 0.5f;
            fn_80130F34_inline3(unkD8, fn_80130F34_inline2(r));
        }
        unkD8.fn_8017EBC0(fn_801204C4(), unkD8);
    }
    out = unkD8;
    for (int i = 0; i < unkB8; i++) {
        Class_801201F0* c = unkB4[i];
        if (c->fn_v06()) {
            Vec q = fn_80130F34_inline(c->fn_801204C4(), c->fn_80120394());
            out.fn_8017EA60(q);
        }
    }
}

Class_801320B0::Class_801320B0(Struct_801320B0_Clock* clock)
    : unkB4(0), unkB8(0), unkBC(0), unkC0(0), unkC4(0), unkD0(0), unkD4(1)
{
    unk94 = clock;
    unkC8 = unkCC = clock->unk0;
}

int Class_801320B0::fn_8013214C(int max, int ncomponents)
{
    if (ncomponents) {
        unkB4 = new Class_801201F0*[ncomponents];
        if (!unkB4) {
            return 0;
        }
        unkBC = ncomponents;
        unkB8 = 0;
    }
    unk98.fn_80131EC0(max);
    return 1;
}

void Class_801320B0::fn_801321D0(Class_801201F0* c)
{
    unkB4[unkB8++] = c;
}

void Class_801320B0::fn_801321EC()
{
    std::sort(unkB4, unkB4 + unkB8, Struct_801321EC_Less());
}

void Class_801320B0::fn_80132228(const Vec& p, const Vec& v)
{
    Struct_80130518* begin;
    Struct_80130518* end;
    unk98.fn_80130518(1, begin, end);
    if (begin != end) {
        Struct_80130518* q = begin;
        q->unk0 = p;
        q->unk10 = v;
        q->unk20 = 0.0f;
        q->unk24 = 1.0f;
    }
}

void Class_801320B0::fn_801322C4(Class_801320B0_Renderer* r)
{
    unkC0 = r;
}

void Class_801320B0::fn_801322CC()
{
    if (unkD4 && unkD0 <= lbl_803BF0B4) {
        for (int i = 0; i < unkB8; i++) {
            Class_801201F0* c = unkB4[i];
            if (c->unk94) {
                c->fn_v03(&unk98, this);
            }
        }
        unkF0 = 0;
    }
    unkC8 = unk94->unk0;
}

void Class_801320B0::fn_80132380()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 15 of 48 instructions differ
    // (ours has 2 fewer), starting before the call to Class_8011FDF4::fn_801204C4.
    unkD0 = 0;
    if (unkD4 && unkC0 && unkC0->unk0) {
        fn_8016A9DC(fn_801204C4(), 0);
        const Vec& eye = unkD8.fn_8017EE70(lbl_8037F094);
        unkC4 = unkC0->fn_v01(fn_80132484(), unkF4, unk98.unk8, unk98.unkC, eye);
    }
}

float Class_801320B0::fn_80132440()
{
    return (float)(unk94->unk0 - unkC8) * unk94->unk18;
}

float Class_801320B0::fn_80132484()
{
    return (float)(unk94->unk0 - unkCC) * unk94->unk18;
}
