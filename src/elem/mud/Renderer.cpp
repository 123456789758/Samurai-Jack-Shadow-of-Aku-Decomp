#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/Renderer.cpp"
// The renderer. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include "elem/mud/Renderer.h"
#include "elem/mud/gameshader.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/twig/restype.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/unk_nodealloc.h"
#include <algorithm>

// The original has a copy of STLport's find over renderable pointers here that nothing calls: an
// unused inline instantiates it (which header had it, and its element type, are unknown)
static inline Class_80133938** fn_80134CA0_inline(Class_80133938** b, Class_80133938** e, Class_80133938* r)
{
    return std::find(b, e, r);
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

Class_80183234 lbl_803C0184("renderer/old style sorting", 1, 0, 2, 0);
Class_80183234 lbl_803C0188("render/sky cube", 1, 0, 2, 0);
Class_80183234 lbl_803C018C("render/force color clear", 0, 0, 2, 0);
int lbl_803C0190;  // the item has the previous one's material
extern Class_80183234 lbl_803C0300;
extern Vec lbl_8037F094;  // the camera's position
extern Mat lbl_8037F0F0;  // view
extern float lbl_803BEFB4;
void* lbl_803BF0D4;  // the shadow fade texture

void* fn_800625BC(const char* name, Class_8013EA5C* a);  // loads a texture
void* fn_800FB764(void* p);  // the scene's constructor
void fn_800F70E0(void* scene, const Struct_80133F68* level, void* a);
void* fn_800FB8C4(void* scene);  // the sky
void fn_800F9608(void* scene, unsigned long frame, const Vec* eye, const void* frustum, void* a,
                 Vec_80133D28* opaque, Vec_80133D28* transparent);
void fn_801691D8(const Vec4& color, int mode);  // clears the screen
void fn_80164910();  // fog off
void fn_80164A84(float start, float end, const Vec4& color);  // fog
void fn_80168E78();
void fn_8016AA54(const Mat& m);  // sets the view
void fn_80195D10(const Mat& m, const Vec& in, Vec4& out);

// The view frustum's planes
struct Struct_8016ACEC_Plane : public Vec4 {
    Struct_8016ACEC_Plane() {}
    ~Struct_8016ACEC_Plane() {}
};

struct Struct_8016ACEC {
    Struct_8016ACEC_Plane unk0[16];
    int unk100;
};

const Struct_8016ACEC* fn_8016ACEC();

struct Struct_800FB8C4 {
    struct Struct_800FB8C4_Sky {
        char unk0[0x8];
        int unk8;  // a cube
    }* unk0;
    char unk4[0x8];
    Struct_800FB8C4_Sky* unkC;
};

Class_80133C4C::Class_80133C4C()
    : unk0(100), unk4(0), unk8(0), unkC(0), unk10(0), unk14(0.0f, 0.0f, 0.0f), unk20(0.0f, 0.0f, 0.0f, 1.0f), unk60(0),
      unk64(0.0f, 0.0f, 0.0f), unk70(lbl_803C0364)
{
    unk38 = 0.0f;
}

void Class_80133C4C::fn_80133D28(unsigned long mask, Vec_80133D28& items)
{
    // Unrolled four times by hand. NON-MATCHING: 13 of 144 instructions differ.
    int prev = 0;
    int n = items.size();
    int rem = n % 4;
    n -= rem;
    for (int i = 0; i < n; i += 4) {
        {
            Struct_80133D28* it = &items[i];
            Class_80133938* r = it->unk0;
            if (r->unk78_r & mask) {
                lbl_803C0190 = it->unk4 == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->unk4;
        }
        {
            Struct_80133D28* it = &items[i + 1];
            Class_80133938* r = it->unk0;
            if (r->unk78_r & mask) {
                lbl_803C0190 = it->unk4 == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->unk4;
        }
        {
            Struct_80133D28* it = &items[i + 2];
            Class_80133938* r = it->unk0;
            if (r->unk78_r & mask) {
                lbl_803C0190 = it->unk4 == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->unk4;
        }
        {
            Struct_80133D28* it = &items[i + 3];
            Class_80133938* r = it->unk0;
            if (r->unk78_r & mask) {
                lbl_803C0190 = it->unk4 == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->unk4;
        }
    }
    for (int j = 0; j < rem; j++) {
        {
            Struct_80133D28* it = &items[n + j];
            Class_80133938* r = it->unk0;
            if (r->unk78_r & mask) {
                lbl_803C0190 = it->unk4 == prev;
                r->fn_801338EC(mask, it);
            }
            prev = it->unk4;
        }
    }
}

void Class_80133C4C::initializeRenderer(const Struct_80133F68* level, void* a)
{
    // NON-MATCHING: the original calls Class_800FB764::initializeGraph, __14Class_800FB764 where
    // ours inlines it; ours calls fn_800F70E0, fn_800FB764 where the original inlines it; the
    // original's stack frame is 0x8 bytes larger; an if/else is laid out the other way round; 80 of
    // 147 instructions differ (ours has 6 fewer), starting before the call to
    // __14Class_80181E2CPCciT1.
    ELEM_SCOPE();
    lbl_803BF0D4 = fn_800625BC("system/shadows/fadeout.tif", 0);
    unk60 = fn_800FB764(operator new(0x3C));
    int n = level->unk28;
    unk4 = n;
    unk8 = level->unk30;
    if (n != 0) {
        unk10 = new Class_8013830C[n];
    } else {
        unk10 = 0;
    }
    fn_800F70E0(unk60, level, a);
    for (int i = 0; i < unk4; i++) {
        unk10[i].fn_801366E4((const char*)&level->unk2C + level->unk2C + i * 0x44, this, 1);
    }
    unk70.fn_800FB868_inline2(level->unk16);
    float s = 1.0f / 100.0f;
    Vec c(level->unk8 * s, level->unkC * s, level->unk10 * s);
    unk64 = c;
    unkC = 0;
    if (!unk70.fn_800FB868_inline()) {
        return;
    }
    Struct_800FB8C4* sky = (Struct_800FB8C4*)((Class_800FB764*)unk60)->fn_800FB8C4(unk70.unk0);
    sky->unkC = sky->unk0;
    if (sky->unk0->unk8 == 0) {
            const float* rec = (const float*)((const char*)&level->unk1C + level->unk1C + unk70.unk0 * 0x44);
            unk20[0] = rec[6];
            unk20[1] = rec[7];
            unk20[2] = rec[8];
            unk20[3] = rec[9];
            unkC = 1;
        }
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

// The center of a renderable's bounds
static inline Vec fn_801341B4_inline(const Class_80133938* r)
{
    return (r->unk7C_r.unk0 + r->unk7C_r.unkC) * 0.5f;
}

void Class_80133C4C::fn_801341B4(Struct_80133D28* begin, Struct_80133D28* end)
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 151 of 223 instructions differ
    // (ours has 4 fewer), starting before the call to Class_80039DD0::fn_80039DD0.
    Class_80039DD0 box;
    const Vec& top = box.unkC;
    Struct_80133D28* p;
    for (p = begin; end != p; p++) {
        box = p->unk0->unk7C_r;
        Vec d(box.unkC.unk0 - box.unk0.unk0, box.unkC.unk4 - box.unk0.unk4, top.unk8 - box.unk0.unk8);
        if (d.unk8 < 2.0f && d.unk0 > 12.0f && d.unk4 > 12.0f) {
            break;
        }
    }
    if (end == p) {
        std::sort(begin, end, Struct_8013601C());
        return;
    }
    // a floor: what is on the eye's side of it goes first
    std::swap(*begin, *p);
    const bool above = unk14.unk8 < top.unk8;
    Struct_80133D28* lo = begin + 1;
    Struct_80133D28* hi = end;
    for (;;) {
        for (; lo != hi; lo++) {
            if (above == (fn_801341B4_inline(lo->unk0).unk8 < top.unk8)) {
                break;
            }
        }
        if (lo == hi) {
            break;
        }
        while (lo != hi) {
            Vec c = fn_801341B4_inline((hi - 1)->unk0);
            if (above != (c.unk8 < top.unk8)) {
                break;
            }
            hi--;
        }
        if (lo == hi) {
            break;
        }
        std::swap(*lo++, *--hi);
    }
    std::swap(*begin, *(lo - 1));
    fn_801341B4(begin, lo - 1);
    fn_801341B4(lo, end);
}

void Class_80133C4C::fn_80134530()
{
    int clear = unkC;
    if (lbl_803C018C.fn_80183234_inline() || lbl_803C0300.fn_80183234_inline()) {
        clear = 1;
    }
    fn_801691D8(unk20, clear ? 3 : 2);
    if (unk38 > 0.0f) {
        fn_80164A84(unk34, unk38, unk3C);
    } else {
        fn_80164910();
    }
    if (lbl_803C0188.fn_80183234_inline()) {
        fn_801348B0();
    }
    fn_801360A4(unk94);
    fn_80133D28(1, unk94);
    Class_801049C8::fn_80103B38();
    Class_801049C8::fn_80103A90();
    fn_80168E78();
    fn_8013604C(unkA4);
    fn_80133D28(0x1000, unkA4);
    fn_80133D28(4, unkA4);
    lbl_803BEFB4 = 0.0f;
}

void Class_80133C4C::fn_80134678(void* a)
{
    unk0++;
    unk14 = lbl_8037F094;
    unk94.clear();
    unkA4.clear();
    Struct_8016ACEC f(*fn_8016ACEC());
    fn_800F9608(unk60, unk0, &unk14, &f, a, &unk94, &unkA4);
}

void Class_80133C4C::fn_801347B4(void* a, const Vec* eye)
{
    Struct_8018227C_Planes f;
    ((Class_800FB764*)unk60)->fn_800F9608(unk0, eye, &f, (Struct_80132914_Zone*)a, &unk74, &unk84);
    fn_801360A4(unk74);
    fn_80133D28(1, unk74);
    Class_801049C8::fn_80103B38();
    Class_801049C8::fn_80103A90();
    fn_8013604C(unk84);
    fn_80133D28(4, unk84);
}

void Class_80133C4C::fn_801348B0()
{
    // NON-MATCHING: 39 of 119 instructions differ (ours has 6 fewer), starting before the call to
    // Class_800FB764::fn_800FB8C4.
    if (unk70.fn_800FB868_inline()) {
        Struct_800FB8C4* sky = (Struct_800FB8C4*)((Class_800FB764*)unk60)->fn_800FB8C4(unk70.unk0);
        sky->unkC = sky->unk0;
        if (sky->unk0->unk8 != 0) {
            Mat saved = lbl_8037F0F0;
            Mat m = saved;
            Vec4 o(0.0f, 0.0f, 0.0f, 0.0f);
            fn_80195D10(m, Vec(-unk64), o);
            fn_8016AA54(m);
            fn_801347B4(sky, &unk64);
            fn_8016AA54(saved);
        }
    }
}

#include "elem/unk_static48.h"
