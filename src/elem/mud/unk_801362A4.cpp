#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/unk_801362A4.cpp"
// The level's sectors and their shared shaders. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include "elem/mud/unk_801362A4.h"
#include "elem/unk_80183234.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/unk_800F9224.h"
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

extern "C" void PSMTX44Identity(float m[4][4]);
void fn_8016A9DC(const Mat& m, int a);
void fn_800F945C(Struct_80132914_Zone* z, Class_80133938* r);  // removes it
void* fn_80140264(const std::map<const void*, void*>& remap, const void* p);

class Class_801049C8 {  // a shader
public:
    Class_801049C8();
    ~Class_801049C8() {}
    void fn_80103ECC(const Struct_80137210* p, int a);  // draws p
    void fn_8010406C(const Struct_80137210* p, int a);

    char unk0[0x100];
    int* unk100;
    char unk104[0x8];
    int unk10C;
    char unk110[0x8];
    Class_80107BB0_Vec<void*, 10> unk118;
    char unk144[0x470 - 0x144];
};

void fn_801041B8(Class_801049C8* s, unsigned long mesh, Class_80133938* r);
void fn_80104A64(Class_801049C8* s, float a);
void fn_80104A80(Class_801049C8* s, float a);
int fn_80104F20(Class_801049C8* s);
void fn_80103608(Class_801049C8* s, const Vec4& c);

extern unsigned long lbl_803C0038;  // the frame
extern int lbl_803C0190;  // the item has the previous one's material
Class_80183234 lbl_803C01A0("renderer/reuse shaders", 1, 0, 2, 0);
inline Class_801362A4::Class_801362A4() {}

Class_801362A4 lbl_8035AE94;

inline Struct_801362A4::Struct_801362A4()
{
    memset(this, 0, sizeof(*this));
}

inline Struct_801362A4::Struct_801362A4(const Struct_801362A4& o)
{
    memset(this, 0, sizeof(*this));
    memcpy(this, &o, sizeof(*this));
    unk0 = o.unk0;
}

// A relative pointer (1 is none)
static inline const void* fn_801362A4_rel(const int* p)
{
    return (const char*)p + *p;
}

static inline const void* fn_801362A4_inline(const int* p)
{
    return *p == 1 ? 0 : fn_801362A4_rel(p);
}

bool Struct_801362A4::fn_801362A4(const Struct_801362A4& o) const
{
    if (unk54 != o.unk54) {
        return false;
    }
    if (unk30 != o.unk30) {
        return false;
    }
    for (int i = 0; i < unk30; i++) {
        if (unk34[i] != o.unk34[i]) {
            return false;
        }
    }
    bool same;
    if (unk0.fn_80107BB0_inline4() != o.unk0.fn_80107BB0_inline4()) {
        same = false;
    } else {
        same = std::equal((Class_80139D7C* const*)unk0.unk0, (Class_80139D7C* const*)unk0.unk8, (Class_80139D7C* const*)o.unk0.unk0);
    }
    if (!same) {
        return false;
    }
    if (unk4C != o.unk4C) {
        return false;
    }
    if (unk48 != o.unk48) {
        return false;
    }
    return unk50 == o.unk50;
}

Struct_801362A4* Class_801362A4::fn_801363AC(const Struct_801362A4& k)
{
    unk10 = unk0.find(k.unk54);
    if (unk10 != unk0.end()) {
        while (unk10 != unk0.end() && (*unk10).first == k.unk54) {
            if ((*unk10).second->fn_801362A4(k)) {
                return (*unk10).second;
            }
            ++unk10;
        }
    }
    return 0;
}

Struct_801362A4* Class_801362A4::fn_801364D4(const Struct_801362A4& k)
{
    Struct_801362A4* n = new Struct_801362A4(k);
    n->unk64 = new Class_801049C8;
    n->unk5C = 0;
    n->unk58 = 0;
    n->unk60 = 1;
    unk0.insert(Map_801362A4::value_type(k.unk54, n));
    return n;
}

Struct_801362A4::~Struct_801362A4()
{
    if (unk64) {
        delete unk64;
        unk64 = 0;
    }
}

// Lets go of a shader
static inline void fn_801368F4_inline(Struct_801362A4* k)
{
    if (!k) {
        return;
    }
    Class_801362A4& c = lbl_8035AE94;
    if (--k->unk60 != 0) {
        return;
    }
    c.unk10 = c.unk0.find(k->unk54);
    if (c.unk10 != c.unk0.end()) {
        while (c.unk10 != c.unk0.end() && (*c.unk10).first == k->unk54) {
            if ((*c.unk10).second->fn_801362A4(*k)) {
                delete k;
                c.unk0.erase(c.unk10);
                break;
            }
            ++c.unk10;
        }
    }
}

// A sector's data: its kind, bounds, zones and detail levels (self-relative arrays)
struct Struct_801366E4_Arr {
    int unk0;  // count
    int unk4;  // offset
    const void* fn_801366E4_inline() const { return (const char*)&unk4 + unk4; }
};
struct Struct_801366E4_Rec {  // a detail level: its data (self-relative) and distance
    int unk0;
    float unk4;
};
struct Struct_801366E4 {
    int unk0;
    Class_80039DD0 unk4;
    Struct_801366E4_Arr unk1C;  // zone ids
    char unk24[0x18];
    Struct_801366E4_Arr unk3C;  // detail levels
};

void Class_8013830C::fn_801366E4(const void* data, Class_80133C4C* r, int zones)
{
    // NON-MATCHING: 10 of 132 instructions differ, starting before the call to
    // Class_800FB764::fn_800FB8C4.
    const Struct_801366E4* d = (const Struct_801366E4*)data;
    unk104 = 0;
    unk74_r = 1.0f;
    PSMTX44Identity(unk98.unk0);
    unkF4 = unkF0 = 1.0f;
    unkD8 = d->unk4;
    unk100 = 0;
    unk78_r = 2;
    unkFC = d->unk0;
    unkF8 = 0.0f;
    unk38 = 0;
    unk108 = 0;
    if (zones) {
        for (int i = 0; i < d->unk1C.unk0; i++) {
            const unsigned short* idx = (const unsigned short*)d->unk1C.fn_801366E4_inline();
            Struct_80132914_Zone* z = (*(Class_800FB764**)((char*)r + 0x60))->fn_800FB8C4(idx[i]);  // the renderer's scene
            z->fn_800F9224(this);
            unk110.fn_80107BB0_inline6(z);
        }
    }
    int n = d->unk3C.unk0;
    if (n > 4) {
        n = 4;
    }
    for (int i = 0; i < n; i++) {
        const Struct_801366E4_Rec& rc = ((const Struct_801366E4_Rec*)d->unk3C.fn_801366E4_inline())[i];
        const int* rec = (const int*)((const char*)&rc + rc.unk0);
        Struct_80136D00_Level l;
        l.unk0 = rec;
        l.unk4 = fn_801362A4_inline(rec + 1);
        l.unk8 = ((const Struct_801366E4_Rec*)d->unk3C.fn_801366E4_inline())[i].unk4;
        unk138.fn_80107BB0_inline6(l);
    }
}

Class_8013830C::~Class_8013830C()
{
    fn_80136B88(0, 0);
    fn_801368F4_inline(unk108);
}

void Class_8013830C::fn_80136B88(Struct_80132914_Zone** zones, int n)
{
    // NON-MATCHING: the original calls Struct_80132914_Zone::fn_800F945C where ours inlines it;
    // ours calls fn_800F945C where the original inlines it; the original's stack frame is 0x8 bytes
    // larger; 47 of 94 instructions differ (ours has 5 fewer), starting before the call to
    // Struct_80132914_Zone::fn_800F945C.
    if (n > 7) {
        n = 7;
    }
    if ((int)unk110.fn_80107BB0_inline4() == n) {
        int i = 0;
        if (n == 0) {
            return;
        }
        for (;;) {
            if (unk110.unk0[i] != zones[i]) {
                break;
            }
            i++;
            if (i == n) {
                return;
            }
        }
    }
    while (unk110.unk0 != unk110.unk8) {
        fn_800F945C(unk110.unk8[-1], this);
        if (unk110.unk0 != unk110.unk8) {
            unk110.fn_80107BB0_inline3(unk110.unk8 - 1, unk110.unk8);
        }
    }
    for (int i = 0; i < n; i++) {
        Struct_80132914_Zone* z = *zones++;
        if (z) {
            z->fn_800F9224(this);
            unk110.fn_80107BB0_inline2(z);
        }
    }
}

void Class_8013830C::fn_801338E8(const float* view)
{
    // NON-MATCHING: the original calls Class_801049C8::fn_801041B8, Class_801049C8::fn_80104A64,
    // Class_801049C8::fn_80104A80 where ours inlines it; ours calls fn_801041B8, fn_80104A64,
    // fn_80104A80 where the original inlines it; the original's stack frame is 0x8 bytes smaller;
    // 88 of 324 instructions differ, starting before the call to memset.
    unk78_r &= ~0x200D;
    if (unkF0 * unkF4 <= 0.0f) {
        unk174 = 0;
        return;
    }
    int i = 0;
    unk174 = 0;
    int n = unk138.fn_80107BB0_inline4();
    // A goto loop: the original's loop isn't one to the loop optimizer (n - 1 is recomputed
    // inside it, i * 12 isn't strength-reduced); every for/while form gets both
    goto test;
next:
    i++;
test:
    if (!(view[2] <= unk138.begin()[i].unk8) && i < n - 1) {
        goto next;
    }
    if (i == n - 1 && view[2] > unk138.begin()[i].unk8 + 15.0f) {
        return;
    }
    Struct_80136D00_Level* l = &unk138.begin()[i];
    unk174 = (const char*)l->unk0;
    if (unk174 && ((const int*)unk174)[4] == 0) {
        unk174 = 0;
        return;
    }
    Struct_801362A4 k;
    k.unk0 = unk8;
    k.unk30 = fn_801338A8();
    for (int j = 0; j < k.unk30; j++) {
        k.unk34[j] = fn_801338A0()[j];
    }
    k.unk48 = unk74_r;
    k.unk4C = unkF0;
    k.unk50 = unkF4;
    k.unk54 = (unsigned long)l->unk4;
    if (!unk108 || !unk108->fn_801362A4(k)) {
        Struct_801362A4* f = lbl_8035AE94.fn_801363AC(k);
        if (unk108 != f) {
            fn_801368F4_inline(unk108);
            if (f) {
                f->unk60++;
            }
        }
        if (!f) {
            f = lbl_8035AE94.fn_801364D4(k);
        }
        unk108 = f;
    }
    if (unk108->unk58 != lbl_803C0038) {
        unk108->unk58 = lbl_803C0038;
        fn_801041B8(unk108->unk64, k.unk54, this);
        fn_80104A64(unk108->unk64, unkF0);
        fn_80104A80(unk108->unk64, unkF4 * unk74_r);
    }
    if (unkF4 < 1.0f || fn_80104F20(unk108->unk64)) {
        unk78_r |= 0x2006;
    } else {
        unk78_r |= 0xB;
    }
    const int* r = (const int*)unk174;
    __typeof__(unk178)& ref = unk178;
    ref.unk0 = 2;
    ref.unk4 = r[2];
    ref.unk8 = r[4];
    ref.unk2 = 5;
    ref.unkC = r[5];
    ref.unk10 = (const char*)&r[3] + r[3];
    ref.unk14 = fn_801362A4_inline(r + 6);
    ref.unk1C = unk174 + 0x24;
    bool b = false;
    int* p = unk108->unk64->unk100;
    if (p && *p) {
        b = true;
    }
    if (!b) {
        unk78_r &= ~2;
    }
}

// A self-relative array: its number, then where it is
struct Struct_801338EC_Arr {
    const char* fn_801338EC_inline() const { return (const char*)&unk4 + unk4; }

    int unk0;
    int unk4;
};

void Class_8013830C::fn_801338EC(int what, const void* arg)
{
    if (unk174) {
        fn_8016A9DC(unk98, 0);
        unk178.unk18 = &unk98;
        unk178.unk1C = unk174 + 0x24;
        if (what == 0x800) {
            fn_80103608(unk108->unk64, Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            const int* r = (const int*)unk174;
            Struct_80137210 p;
            p.unk0 = 2;
            const Struct_801338EC_Arr& a = *(const Struct_801338EC_Arr*)(r + 2);
            p.unk4 = a.unk0;
            p.unk8 = r[4];
            p.unkC = r[5];
            p.unk2 = 5;
            p.unk10 = a.fn_801338EC_inline();
            p.unk14 = fn_801362A4_inline(r + 6);
            p.unk1C = unk174 + 0x24;
            unk108->unk64->fn_80103ECC(&p, 0);
            unk108->unk64->unk10C = 0;
        } else {
            if (!lbl_803C01A0.fn_80183234_inline() || unk108->unk5C != lbl_803C0038 || !lbl_803C0190) {
                unk108->unk64->fn_80103ECC(&unk178, 1);
                unk108->unk5C = lbl_803C0038;
            } else {
                unk108->unk64->fn_8010406C(&unk178, 1);
            }
        }
    }
}

void Class_8013830C::fn_80138284(const std::map<const void*, void*>& remap)
{
    int n = unk138.fn_80107BB0_inline4();
    for (int i = 0; i < n; i++) {
        unk138[i].unk4 = fn_80140264(remap, fn_801362A4_inline((const int*)unk138[i].unk0 + 1));
    }
}

Class_8013830C::Class_8013830C()
{
    unkF0 = unkF4 = unkF8 = 0.0f;
    unkFC = 0;
    unk100 = 0;
    unk104 = 0;
    unk170 = 0.0f;
    unk108 = 0;
    unk174 = 0;
    memset(&unk178, 0, sizeof(unk178));
}

void Class_8013830C::fn_80133924(int what, void* arg)
{
    if (what != 0x800) {
        fn_8016A9DC(unk98, 0);
        int s = 0;
        if (unk78_r & 0x1000000) {
            s = 1;
        }
        ((Class_801049C8*)arg)->fn_80103ECC(&unk178, s);
    }
}

int Class_8013830C::fn_80133858(Struct_80132914_Zone**& zones)
{
    if (unk110.fn_80107BB0_inline4() >= 2) {
        zones = unk110.unk0;
        return unk110.fn_80107BB0_inline4();
    }
    return 1;
}

void Class_8013830C::fn_80133860(float f)
{
    if (unkF0 != f) {
        unkF0 = f;
        unk78_r |= 2;
    }
}

void Class_8013830C::fn_80133864(float f)
{
    if (unkF4 != f) {
        unkF4 = f;
        unk78_r |= 2;
    }
}

#include "elem/unk_static48.h"
