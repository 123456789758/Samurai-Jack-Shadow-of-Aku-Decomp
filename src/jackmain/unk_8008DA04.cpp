#line 2 "c:/ad/jack/src/jackmain/unk_8008DA04.cpp"
// The lock-on reticle: a task that looks for a target around its character (the nearest one, the
// one closest to where it faces, or a mix of both) and keeps the reticle effect on it, sized to
// stay the same on screen. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: the unit's .rodata has an unreferenced "basic_string" after the 48 zero bytes,
// and its .sbss 0x24 unreferenced bytes after the static float (803BFD4C-803BFD70).
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8008DA04.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
extern "C" float tanf(float x);
void fn_801952B0(Mat& m, const Vec& t);  // a translation
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
unsigned long fn_8014949C(float r, Class_8017D3F8* tree, const Vec& p, Class_8017D3F8_Vec& out);
float fn_80194440(float* x, float target, float dt, float speed);  // moves x towards target
int fn_800D4448(Struct_800683D4_Params* p);  // its health (jackmain/species.cpp)
extern unsigned short lbl_803C0364;  // a cell id

// The sim object's bounds (only the heights are used here)
struct Struct_8008DA04_Box {
    char unk0[0x8];
    float unk8;  // bottom
    char unkC[0x8];
    float unk14;  // top
};


void Class_8008DA04::fn_8008F2B4()
{
    unk30.fn_801960B8_inline4();
    unk38.fn_801960B8_inline4();
    unk40.fn_801960B8_inline4();
}

void Class_8008DA04::fn_8008F3DC(int mode)
{
    if (unk58 != mode) {
        unk58 = mode;
        fn_8008F2B4();
    }
}

void Class_8008DA04::fn_8008F514(float r)
{
    if (unk5C != r) {
        unk5C = r;
        fn_8008F2B4();
    }
}

void Class_8008DA04::fn_8008F64C(float yaw, float pitch)
{
    if (unk24 != yaw || unk20 != pitch) {
        unk24 = yaw;
        unk20 = pitch;
        fn_8008F2B4();
    }
}

void Class_8008DA04::fn_8008F794(int frames)
{
    unk64 = frames;
}

void Class_8008DA04::fn_8008F79C(const Quat& q)
{
    unk78 = q;
}

Class_800683D4* Class_8008DA04::fn_8008F7C4()
{
    return unk40.operator->();
}

void Class_8008DA04::fn_8008F7DC(const Vec& v)
{
    unk6C = v;
}

Vec Class_8008DA04::fn_8008F7FC()
{
    return unk6C;
}

Vec Class_8008DA04::fn_8008F820()
{
    return unk88;
}

void Class_8008DA04::fn_8008F844()
{
    unk68 = 0;
}

void Class_8008DA04::fn_8008F850()
{
    unk68 = 1;
}

Class_8008DA04::Class_8008DA04(Class_800683D4* c)
    : Class_80191558(c->Class_80191558::unk8, 8), unk20(0.3926991f), unk24(1.5707964f), unk28(c),
      unk54(0), unk58(0), unk5C(30.0f), unk60(0), unk64(30), unk68(0), unk88(0.0f, 0.0f, 0.0f)
{
    // NON-MATCHING: first draft
    fn_8008F8F8();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

Class_8008DA04::~Class_8008DA04()
{
    // NON-MATCHING: first draft
    fn_8008F904();
}

void Class_8008DA04::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    if (unk40.operator->()) {
        Struct_800FB90C id = fn_8014A850(unk40.operator->());
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        out = cells;
    } else {
        Class_80107BB0_Vec4 cells;
        if (lbl_803C0364 != 0xFFFF) {
            new (cells.unk8++) unsigned short(lbl_803C0364);
        }
        out = cells;
    }
}

// The target's damage (0 to 1, smoothed while it stays the same target) and how bad it is (0-2)
void Class_8008DA04::fn_800FDAF0(float* v)
{
    // NON-MATCHING: first draft
    static Class_801960B8_Ref<Class_800683D4> last;
    static float damage;
    if (unk40.operator->()) {
        float d = 1.0f - (float)unk40->unk22C / (float)fn_800D4448(unk40->unk134);
        if (unk40.operator->() == last.operator->()) {
            fn_80194440(&damage, d, unk8->unk18, 8.0f);
        } else {
            damage = d;
        }
        v[0] = damage;
        v[1] = damage > 0.666666f ? 2.0f : (damage > 0.333333f ? 1.0f : 0.0f);
        last.fn_801960B8_inline3(unk40.operator->());
    }
}

int Class_8008DA04::fn_8008F898()
{
    if (unk60++ > unk64) {
        unk60 = 0;
        return 1;
    }
    return 0;
}

int Class_8008DA04::fn_8008F8D0()
{
    if (unk40.operator->()) {
        return 1;
    }
    return 0;
}

void Class_8008DA04::fn_801916B8()
{
    // NON-MATCHING: first draft
    if (!fn_8008F8D0() || fn_8008F898()) {
        fn_8008F2B4();
        fn_8008EA30();
    }
    fn_8008E2C0();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

void Class_8008DA04::fn_8008E2C0()
{
    // NON-MATCHING: first draft
    if (unk48.fn_800FE5E0() || !unk40.operator->()) {
        return;
    }
    int bone = unk40->fn_800FDAD4("m_reticle");
    Struct_800FDADC b;
    unk40->fn_800FDADC(bone, &b);
    Mat m;
    unk40->fn_800FDAEC(m);
    Vec p;
    if (bone) {
        PSMTX44Concat(&b.unk0, &m, &m);
        Vec o(0.0f, 0.0f, 0.0f);
        Vec r;
        fn_80195C18(m, o, r);
        p = r;
    } else {
        Class_800F0F28* a = unk40->unk138;
        Vec sum(0.0f, 0.0f, 0.0f);
        int n = a->fn_800F5360();
        for (int i = 0; i < n; i++) {
            sum = sum + *(const Vec*)a->unk48[i].unk40.unk0[3];
        }
        float k = 1.0f / (float)n;
        sum.unk8 *= k;
        sum.unk0 *= k;
        sum.unk4 *= k;
        p = unk40->fn_8014A8DC(sum);
    }
    Vec d = unk88 - p;
    if (d.fn_80194800_inline2() >= 25.0f) {
        unk88 = p;
    } else {
        fn_80194440(&unk88.unk0, p.unk0, unk8->unk18, 16.0f);
        fn_80194440(&unk88.unk4, p.unk4, unk8->unk18, 16.0f);
        fn_80194440(&unk88.unk8, p.unk8, unk8->unk18, 16.0f);
    }

    // Its size: the same on screen at any distance
    Vec c = ((Class_800F5AE0*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - unk88;
    float fov = ((Class_800F5AE0*)lbl_803C020C->cameraStack->fn_800F681C())->fn_800F5BF0();
    float dist = fn_80194800_inline6(c.fn_80194800_inline2());
    float s = tanf(fov * 0.5f * 0.017453292f) * (dist * 1.3333334f);
    if (!(0.0f < s)) {
        s = 0.0f;
    } else if (!(s < 1000.0f)) {
        s = 1000.0f;
    }
    float scale = s * 0.1f;

    Struct_8008DA04_Box* box = (Struct_8008DA04_Box*)(Struct_80149CAC*)unk40.operator->();
    float h = unk40->unk134->unk228;
    Vec off(0.0f * h, 0.0f * h, (box->unk14 - box->unk8) * 0.5f * h);
    fn_801952B0(m, unk88 + off);
    if (unk68) {
        scale = 0.0f;
    }
    m.unk0[2][2] = scale;
    m.unk0[0][0] = scale;
    m.unk0[1][1] = scale;
    unk48.fn_800FE454(m);
}

void Class_8008DA04::fn_8008E890(Class_800683D4* t)
{
    // NON-MATCHING: first draft
    unk40.fn_801960B8_inline3(t);
    if (unk40.operator->() && unk48.fn_800FE5E0()) {
        Struct_800FB90C id = fn_8014A850(unk40.operator->());
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk48.fn_800FE2E8("interface/fx_reticle_2", &cells, 0, this, 0, -1);
    }
}

void Class_8008DA04::fn_8008EA30()
{
    // NON-MATCHING: first draft
    float heading = fn_800FCC7C(Quat(unk78));
    Vec p = unk28->unk7C;
    Class_8017D3F8_Vec found(0);
    int n = fn_8014949C(unk5C, (Class_8017D3F8*)lbl_803C020C->things, p, found);
    float nearest = 3.4028235e38f;
    float closest = 3.4028235e38f;
    for (int i = 0; i < n; i++) {
        Class_80149CAC* o = (Class_80149CAC*)found.fn_80191A44_inline2()[i];
        Class_800683D4* t = (Class_800683D4*)o->fn_8014A2D8();
        if (!t || t == unk28.operator->() || t->unk134->unk1B4 || t->unk22C <= 0 ||
            (t->unk88 & 0x1000)) {
            continue;
        }
        Vec d = t->unk7C - p;
        float r = fmodf(heading - fn_800FCC50(d) - -3.1415927f, 3.1415927f - -3.1415927f);
        if (r < 0.0f) {
            r += 3.1415927f - -3.1415927f;
        }
        float yaw = r + -3.1415927f;
        r = fmodf(fn_800FCD0C(unk78) - fn_800FCCB4(d) - -3.1415927f, 3.1415927f - -3.1415927f);
        if (r < 0.0f) {
            r += 3.1415927f - -3.1415927f;
        }
        float pitch = r + -3.1415927f;

        // On screen?
        Class_800F5AE0* cam = (Class_800F5AE0*)lbl_803C020C->cameraStack->fn_800F681C();
        Vec e = t->unk7C - cam->unk7C;
        Quat q = ((Class_800F5AE0*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A354();
        r = fmodf(fn_800FCC7C(q) - fn_800FCC50(e) - -3.1415927f, 3.1415927f - -3.1415927f);
        if (r < 0.0f) {
            r += 3.1415927f - -3.1415927f;
        }
        float view = r + -3.1415927f;
        float fov = ((Class_800F5AE0*)lbl_803C020C->cameraStack->fn_800F681C())->fn_800F5BF0();
        if (fn_80194800_inline5(view) <= fov * 0.5f * 0.017453292f &&
            fn_80194800_inline5(pitch) <= unk20 && fn_80194800_inline5(yaw) <= unk24) {
            float dist = d.fn_80194800_inline2();
            if (dist < nearest && t->unk224 != 0.0f) {
                unk30.fn_801960B8_inline3(t);
                nearest = dist;
            }
            if (yaw < closest && t->unk224 != 0.0f) {
                unk38.fn_801960B8_inline3(t);
                closest = yaw;
            }
        }
    }
    switch (unk58) {
    case 0:
        fn_8008E890(unk30.operator->());
        break;
    case 1:
        fn_8008E890(unk38.operator->());
        break;
    case 2:
        if (nearest / unk5C <= closest / unk24) {
            fn_8008E890(unk38.operator->());
        } else {
            fn_8008E890(unk30.operator->());
        }
        break;
    }
}

void Class_8008DA04::fn_8008F8F8()
{
    unk54 = 1;
}

void Class_8008DA04::fn_8008F904()
{
    unk54 = 0;
    if (!unk48.fn_800FE5E0()) {
        unk48.fn_800FE3B8(0);
        unk48.fn_800FDDC8();
    }
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE8D0 = 0;
int lbl_803BE8D4 = 0;
int lbl_803BE8D8 = 0;

#include "elem/unk_static48.h"
