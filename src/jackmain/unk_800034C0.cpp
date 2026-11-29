#line 2 "c:/ad/jack/src/jackmain/unk_800034C0.cpp"
// The player's interaction task: when the button is pressed it picks the closest object in front
// of the player (within 30 degrees, 1.5 units) whose flags allow it, and then sends it button
// (type 0) or stick (type 1) messages through the object's contact function while the player
// holds on. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/unk_80149CAC.h"
#include "elem/unk_801960B8_list.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_800034C0.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);

extern int lbl_803BFF44;  // the player's pad
float fn_80188960(const Vec4& plane, const Class_80039DD0& box);  // which side of the plane the box is on
unsigned long fn_8014949C(Class_8017D3F8* tree, const Vec& p, float r, Class_8017D3F8_Vec& out);

static inline const Class_80039DD0& fn_800034C0_inline(const Class_80149CAC* o)  // its bounds
{
    return *(const Class_80039DD0*)o;
}


Class_800034C0::Class_800034C0(Class_80142760* sim)
    : Class_80191558(sim->scheduler, 1), unk18(0), unk1C(1), unk20(sim), unk24(0), unk28(0)
{
    unk30 = 0.0f;
    unk34 = 0.0f;
    unk38 = 0.0f;
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

int Class_800034C0::fn_80003578(const Class_80039DD0& box, float* out)
{
    // NON-MATCHING: the original keeps a 16-byte slot at 0x18, above `pos`, alive (the quaternion is
    // at 0x28, the axes at 0x38-0x58) and saves three more GPRs
    Class_80149CAC* player = unk24;
    Vec pos = player->unk7C;
    float d = fn_80194800_inline6(((box.unk0 + box.unkC) * 0.5f - pos).fn_80194800_inline2()) - fn_80194800_inline6((box.unkC - box.unk0).fn_80194800_inline2()) * 0.5f;
    if (d > 1.5f) {
        return 0;
    }
    Quat q = player->fn_8014A354();
    Vec x = q.fn_8018EF1C();
    Vec y = q.fn_8018EF6C();
    Vec z = q.fn_8018EECC();
    float s = sinf(0.5235988f);
    float co = cosf(0.5235988f);
    Vec n = x * s - z * co;
    if (fn_80188960(Vec4(n, -fn_vecops_inline(n, (z * 0.33f) + pos)), box) < 0.0f) {
        return 0;
    }
    n = x * s + z * co;
    if (fn_80188960(Vec4(n, -fn_vecops_inline(n, pos - z * 0.33f)), box) < 0.0f) {
        return 0;
    }
    n = x * s - y * co;
    if (fn_80188960(Vec4(n, -fn_vecops_inline(n, pos + y * 0.33f)), box) < 0.0f) {
        return 0;
    }
    n = x * s + y * co;
    if (fn_80188960(Vec4(n, -fn_vecops_inline(n, pos - y * 0.33f)), box) < 0.0f) {
        return 0;
    }
    if (out) {
        if (d < 0.0f) {
            *out = 0.0f;
        } else {
            *out = d;
        }
    }
    return 1;
}

int Class_800034C0::fn_80003B8C()
{
    // NON-MATCHING: 36 of 172 instructions differ (ours has 1 more), starting before the call to
    // fn_8018EF1C.
    Vec pos = unk24->unk7C;
    Vec fwd = unk24->fn_8014A354().fn_8018EF1C();
    Class_8017D3F8_Vec found(0);
    fn_8014949C((Class_8017D3F8*)unk20->things, pos + fwd * 1.5f, 1.5f, found);
    unk28 = 0;
    float best = 3.4028235e38f;
    for (Class_8017DEF8** it = found.fn_80191A44_inline2(); it != found.fn_80191A44_inline2() + found.fn_80191A44_inline(); it++) {
        Class_80149CAC* o = (Class_80149CAC*)*it;
        float d;
        if (o != unk24 && (o->unk8C & 3) && fn_80003578(fn_800034C0_inline(o), &d) && d < best) {
            unk28 = o;
            best = d;
        }
    }
    return unk28.fn_801960B8_inline2() != 0;
}

void Class_800034C0::fn_80004BB4(Class_80149CAC* player)
{
    unk24 = player;
}

void Class_800034C0::fn_80004BBC(int on)
{
    unk1C = on;
}

void Class_800034C0::fn_80004BC4()
{
    unk18 = 1;
}

void Class_800034C0::fn_80004BD0(float button)
{
    Struct_800034C0_Msg0 m(unk24, button, (unk30 != 0.0f) != (button != 0.0f));
    unk28.fn_801960B8_inline2()->fn_8014A464(&m);
}

void Class_800034C0::fn_80004C60(float x, float y, int c)
{
    Struct_800034C0_Msg1 m(unk24, x, y, c);
    unk28.fn_801960B8_inline2()->fn_8014A464(&m);
}

void Class_800034C0::fn_80004CCC(const Vec* p)
{
    if (p) {
        static Struct_802CABC0 lbl_802CABC0;
        lbl_802CABC0.unk0 = *p;
        lbl_802CABC0.unkC = 0;
        unk20->unkDC->unk14 = (int)&lbl_802CABC0;
    } else {
        unk20->unkDC->unk14 = 0;
    }
}

void Class_800034C0::fn_801916B8()
{
    // NON-MATCHING: register allocation, and which copies of the target's unlink GCC merged (each
    // failure path is written out with its own `unk28 = 0` and `break`, as in the original)
    if (unk1C) {
        Class_80199134* pad = fn_801967A8(lbl_803BFF44);
        int down = 0.0f < pad->unk18[0];  // materialized in the original
        float button = down && !pad->unk64[0];
        float y = pad->unk0[0].unk4;
        float x = pad->unk0[0].unk0;
        if (unk20->unkDC->unk0) {
            y = button = x = 0.0f;
        }
        bool picked = false;
        Class_80149CAC* t;
        switch (unk18) {
        case 0:
            if (button != 0.0f) {
                if (!fn_80003B8C()) {
                    unk18 = 1;
                    break;
                }
                picked = true;
                t = unk28.fn_801960B8_inline2();
                if (t->unk8C & 2) {
                    const Class_80039DD0& b = fn_800034C0_inline(t);
                    Vec c = (b.unk0 + b.unkC) * 0.5f;
                    fn_80004C60(x, y, 1);
                    fn_80004CCC(&c);
                    unk18 = 3;
                } else if (t->unk8C & 1) {
                    fn_80004BD0(button);
                    unk18 = 2;
                    static Struct_802CABC0 lbl_802CABD0;
                    const Class_80039DD0& b = fn_800034C0_inline(unk28.fn_801960B8_inline2());
                    lbl_802CABD0.unk0 = (b.unk0 + b.unkC) * 0.5f;
                    lbl_802CABD0.unkC = 1;
                    unk20->unkDC->unk14 = (int)&lbl_802CABD0;
                } else {
                    unk18 = 1;
                    unk28 = 0;
                }
            }
            break;
        case 1:
            if (button == 0.0f) {
                unk18 = 0;
            }
            break;
        case 2:
            if (button == 0.0f) {
                if (unk28.fn_801960B8_inline2()) {
                    fn_80004BD0(0.0f);
                }
                unk28 = 0;
                unk18 = 0;
                break;
            }
            t = unk28.fn_801960B8_inline2();
            if (!(t->unk8C & 1)) {
                unk28 = 0;
                unk18 = 1;
                break;
            }
            if (!fn_80003578(fn_800034C0_inline(t), 0)) {
                fn_80004BD0(0.0f);
                unk28 = 0;
                unk18 = 1;
                break;
            }
            if (unk30 != button) {
                fn_80004BD0(button);
            }
            break;
        case 3:
            t = unk28.fn_801960B8_inline2();
            if (!(t->unk8C & 2)) {
                fn_80004CCC(0);
                unk28 = 0;
                unk18 = 1;
                break;
            }
            if (!fn_80003578(fn_800034C0_inline(t), 0)) {
                fn_80004C60(0.0f, 0.0f, 0);
                fn_80004CCC(0);
                unk28 = 0;
                unk18 = 1;
                break;
            }
            if (unk34 != x || unk38 != y) {
                fn_80004C60(x, y, 1);
            }
            if (button == 0.0) {
                unk18 = 4;
            }
            break;
        case 4:
            if (button != 0.0f) {
                fn_80004C60(0.0f, 0.0f, 0);
                unk28 = 0;
                unk18 = 5;
                break;
            }
            t = unk28.fn_801960B8_inline2();
            if (!(t->unk8C & 2)) {
                fn_80004CCC(0);
                unk28 = 0;
                unk18 = 0;
                break;
            }
            if (!fn_80003578(fn_800034C0_inline(t), 0)) {
                fn_80004C60(0.0f, 0.0f, 0);
                fn_80004CCC(0);
                unk28 = 0;
                unk18 = 0;
                break;
            }
            if (unk34 != x || unk38 != y) {
                fn_80004C60(x, y, 1);
            }
            break;
        case 5:
            if (button == 0.0f) {
                fn_80004CCC(0);
                unk18 = 0;
            }
            break;
        }
        if (picked && unk30 == 0.0f && button != 0.0f) {
            pad->unk64[0] = 0.0f < pad->unk18[0];
        }
        unk30 = button;
        unk34 = x;
        unk38 = y;
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

#include "elem/unk_static88.h"
