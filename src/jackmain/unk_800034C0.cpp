#line 2 "c:/ad/jack/src/jackmain/unk_800034C0.cpp"
// The player's interaction task: when the button is pressed it picks the closest object in front
// of the player (within 30 degrees, 1.5 units) whose flags allow it, and then sends it button
// (type 0) or stick (type 1) messages through the object's contact function while the player
// holds on. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/unk_80149CAC.h"
#include "elem/unk_801960B8_list.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_800034C0.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

extern int lbl_803BFF44;  // the player's pad
float boxPlaneSide(const Vec4& plane, const AABox& box);  // which side of the plane the box is on
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);

static inline const AABox& fn_800034C0_inline(const Thing* o)  // its bounds
{
    return *(const AABox*)o;
}


Class_800034C0::Class_800034C0(Sim* sim)
    : Task(sim->scheduler, 1), unk18(0), unk1C(1), unk20(sim), unk24(0), unk28(0)
{
    unk30 = 0.0f;
    unk34 = 0.0f;
    unk38 = 0.0f;
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

int Class_800034C0::fn_80003578(const AABox& box, float* out)
{
    // NON-MATCHING: the original keeps a 16-byte slot at 0x18, above `pos`, alive (the quaternion is
    // at 0x28, the axes at 0x38-0x58) and saves three more GPRs
    Thing* player = unk24;
    Vec pos = player->mPosition;
    float d = fastSqrt(((box.mMin + box.mMax) * 0.5f - pos).lengthSquared()) - fastSqrt((box.mMax - box.mMin).lengthSquared()) * 0.5f;
    if (d > 1.5f) {
        return 0;
    }
    Quat q = player->getRotation();
    Vec x = q.getYAxis();
    Vec y = q.getZAxis();
    Vec z = q.getXAxis();
    float s = sinf(0.5235988f);
    float co = cosf(0.5235988f);
    Vec n = x * s - z * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, (z * 0.33f) + pos)), box) < 0.0f) {
        return 0;
    }
    n = x * s + z * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, pos - z * 0.33f)), box) < 0.0f) {
        return 0;
    }
    n = x * s - y * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, pos + y * 0.33f)), box) < 0.0f) {
        return 0;
    }
    n = x * s + y * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, pos - y * 0.33f)), box) < 0.0f) {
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
    // getYAxis.
    Vec pos = unk24->mPosition;
    Vec fwd = unk24->getRotation().getYAxis();
    BoxTreeLeafVector found(0);
    fn_8014949C((BoxTree*)unk20->things, pos + fwd * 1.5f, 1.5f, found);
    unk28 = 0;
    float best = 3.4028235e38f;
    for (BoxTreeLeaf** it = found.begin(); it != found.begin() + found.size(); it++) {
        Thing* o = (Thing*)*it;
        float d;
        if (o != unk24 && (o->mFlags2 & 3) && fn_80003578(fn_800034C0_inline(o), &d) && d < best) {
            unk28 = o;
            best = d;
        }
    }
    return unk28.get() != 0;
}

void Class_800034C0::fn_80004BB4(Thing* player)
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
    unk28.get()->handleMessage(&m);
}

void Class_800034C0::fn_80004C60(float x, float y, int c)
{
    Struct_800034C0_Msg1 m(unk24, x, y, c);
    unk28.get()->handleMessage(&m);
}

void Class_800034C0::fn_80004CCC(const Vec* p)
{
    if (p) {
        static Struct_802CABC0 lbl_802CABC0;
        lbl_802CABC0.unk0 = *p;
        lbl_802CABC0.unkC = 0;
        unk20->requests->unk14 = (int)&lbl_802CABC0;
    } else {
        unk20->requests->unk14 = 0;
    }
}

void Class_800034C0::update()
{
    // NON-MATCHING: register allocation, and which copies of the target's unlink GCC merged (each
    // failure path is written out with its own `unk28 = 0` and `break`, as in the original)
    if (unk1C) {
        PadState* pad = getPad(lbl_803BFF44);
        int down = 0.0f < pad->mButtons[0];  // materialized in the original
        float button = down && !pad->mLocked[0];
        float y = pad->mAxes[0].mY;
        float x = pad->mAxes[0].mX;
        if (unk20->requests->unk0) {
            y = button = x = 0.0f;
        }
        bool picked = false;
        Thing* t;
        switch (unk18) {
        case 0:
            if (button != 0.0f) {
                if (!fn_80003B8C()) {
                    unk18 = 1;
                    break;
                }
                picked = true;
                t = unk28.get();
                if (t->mFlags2 & 2) {
                    const AABox& b = fn_800034C0_inline(t);
                    Vec c = (b.mMin + b.mMax) * 0.5f;
                    fn_80004C60(x, y, 1);
                    fn_80004CCC(&c);
                    unk18 = 3;
                } else if (t->mFlags2 & 1) {
                    fn_80004BD0(button);
                    unk18 = 2;
                    static Struct_802CABC0 lbl_802CABD0;
                    const AABox& b = fn_800034C0_inline(unk28.get());
                    lbl_802CABD0.unk0 = (b.mMin + b.mMax) * 0.5f;
                    lbl_802CABD0.unkC = 1;
                    unk20->requests->unk14 = (int)&lbl_802CABD0;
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
                if (unk28.get()) {
                    fn_80004BD0(0.0f);
                }
                unk28 = 0;
                unk18 = 0;
                break;
            }
            t = unk28.get();
            if (!(t->mFlags2 & 1)) {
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
            t = unk28.get();
            if (!(t->mFlags2 & 2)) {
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
            t = unk28.get();
            if (!(t->mFlags2 & 2)) {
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
            pad->mLocked[0] = 0.0f < pad->mButtons[0];
        }
        unk30 = button;
        unk34 = x;
        unk38 = y;
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

#include "elem/unk_static88.h"
