#line 2 "c:/ad/jack/src/elem/unk_80174594.cpp"
// The spatial index of a terrain: walks of the node tree for a point, a box and an oriented box,
// and the bounds of the whole. The node tests give one bit per child it touches; with the node's
// leaf flags that decides which children are collected and which are walked. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <stl/_algobase.h>
#include "elem/unk_80174594.h"

typedef Class_80191A44_Vec<int> Class_80174594_Vec;

static void fn_80174594(const Struct_80174594* t, const short* p, unsigned int i, Class_80174594_Vec& out)
{
    // NON-MATCHING: 36 of 186 instructions differ, starting before the call to fn_8018079C.
    for (;;) {
        int stop = 0;
        const Struct_80174594_Node* n = &t->unk8[i];
        int first = 0;
        int second = 0;
        switch ((unsigned int)(n->unk1C | n->fn_8018079C(p))) {
        case 3:
            i = n->unk1A;
            fn_80174594(t, p, n->unk18, out);
            continue;
        case 1:
        case 9:
            i = n->unk18;
            continue;
        case 2:
        case 6:
            i = n->unk1A;
            continue;
        case 5:
        case 13:
            stop = 1;
            first = 1;
            break;
        case 7:
            first = 1;
            i = n->unk1A;
            break;
        case 10:
            second = 1;
            stop = 1;
            break;
        case 14:
            second = 1;
            stop = 1;
            break;
        case 11:
            second = 1;
            i = n->unk18;
            break;
        case 15:
            first = 1;
            second = 1;
            stop = 1;
            break;
        default:
            return;
        }
        if (first) {
            out.fn_80191A44_inline6(n->unk18);
        }
        if (second) {
            out.fn_80191A44_inline6(n->unk1A);
        }
        if (stop) {
            return;
        }
    }
}

static void fn_8017487C(const Struct_80174594* t, const Class_8017E668& b, unsigned int i, Class_80174594_Vec& out)
{
    // NON-MATCHING: 52 of 198 instructions differ (ours has 5 fewer), starting before the call to
    // fn_80180854.
    for (;;) {
        int stop = 0;
        const Struct_80174594_Node* n = &t->unk8[i];
        int first = 0;
        int second = 0;
        switch ((unsigned int)(n->unk1C | n->fn_80180854(b))) {
        case 1:
        case 9:
        case 0x11:
            i = n->unk18;
            continue;
        case 2:
        case 6:
            i = n->unk1A;
            continue;
        case 3:
            i = n->unk1A;
            fn_8017487C(t, b, n->unk18, out);
            continue;
        case 7:
            first = 1;
            i = n->unk1A;
            break;
        case 5:
        case 0xD:
        case 0x15:
            stop = 1;
            first = 1;
            break;
        case 0xA:
        case 0xE:
            second = 1;
            stop = 1;
            break;
        case 0xB:
            second = 1;
            i = n->unk18;
            break;
        case 0xF:
            second = 1;
            stop = 1;
            first = 1;
            break;
        default:
            return;
        }
        if (first) {
            out.fn_80191A44_inline6(n->unk18);
        }
        if (second) {
            out.fn_80191A44_inline6(n->unk1A);
        }
        if (stop) {
            return;
        }
    }
}

// The chunks that contain a point
unsigned long fn_80174B94(const Struct_80174594* t, const short* p, Class_80174594_Vec& out)
{
    out.fn_80191A44_inline5();
    if (!t->unk0) {
        return 0;
    }
    fn_80174594(t, p, 0, out);
    return out.unkC;
}

// The chunks that overlap a box
unsigned long fn_80174C70(const Struct_80174594* t, const Class_8017E668& b, Class_80174594_Vec& out)
{
    out.fn_80191A44_inline5();
    if (!t->unk0) {
        return 0;
    }
    fn_8017487C(t, b, 0, out);
    return out.unkC;
}

// Sets a box's corners
static inline void fn_80174D4C_inline(Class_80039DD0& b, const Vec& lo, const Vec& hi)
{
    b.unk0 = lo;
    b.unkC = hi;
}

void fn_80174D4C(const Struct_80174594* t, Class_80039DD0& out)
{
    // NON-MATCHING: 56 of 126 instructions differ (ours has 6 more).
    if (t->unk0) {
        const Struct_80174594_Node& n = t->unk8[0];
        fn_80174D4C_inline(out, Vec((n.unk6[0] < n.unk0[0] ? n.unk6[0] : n.unk0[0]), (n.unk6[1] < n.unk0[1] ? n.unk6[1] : n.unk0[1]),
                                 (n.unk6[2] < n.unk0[2] ? n.unk6[2] : n.unk0[2])),
                           Vec((n.unkC[0] < n.unk12[0] ? n.unk12[0] : n.unkC[0]), (n.unkC[1] < n.unk12[1] ? n.unk12[1] : n.unkC[1]),
                                 (n.unkC[2] < n.unk12[2] ? n.unk12[2] : n.unkC[2])));
    } else {
        out.fn_80039DD0();
    }
}

static void fn_80174F2C(const Struct_80174594* t, const Class_8017FBE4& b, const Struct_80174594_Node* n,
                        Class_80174594_Vec& out)
{
    // NON-MATCHING: 8 of 137 instructions differ, starting before the call to fn_80174F2C.
    int m = b.fn_80180214(*n);
    if (m & 1) {
        if (n->unk1C & 4) {
            out.fn_80191A44_inline6(n->unk18);
        } else {
            fn_80174F2C(t, b, &t->unk8[n->unk18], out);
        }
    }
    if (m & 2) {
        if (n->unk1C & 8) {
            out.fn_80191A44_inline6(n->unk1A);
        } else {
            fn_80174F2C(t, b, &t->unk8[n->unk1A], out);
        }
    }
}

void fn_80175150(Struct_80174594* t, int n)
{
    t->unk0 = n;
}

Struct_80174594_Node* fn_80175158(Struct_80174594* t)
{
    return t->unk8;
}

// The chunks that an oriented box overlaps
unsigned long fn_80175160(const Struct_80174594* t, const Class_8017FBE4& b, Class_80174594_Vec& out)
{
    fn_80174F2C(t, b, t->unk8, out);
    return out.unkC;
}
