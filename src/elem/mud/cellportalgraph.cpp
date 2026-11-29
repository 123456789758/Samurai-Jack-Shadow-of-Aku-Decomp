#line 2 "c:/ad/jack/src/elem/mud/cellportalgraph.cpp"
// The level's cells and the portals between them: each frame the view frustum is clipped through
// the portals from the eye's cell, and what each cell's frustum sees goes into the renderer's
// lists. Antiportals hide what is behind them, far portals are drawn as fog. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include <algorithm>
void* operator new[](unsigned int size, const char* file, int line);  // elem/bent: the debug heap
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/debug.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/unk_801641F0.h"
#include "elem/unk_8015EC1C.h"
#include "elem/unk_80183234.h"
#include "elem/unk_80149CAC.h"
#include "elem/unk_80149624.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

extern "C" long long OSGetTime();
void fn_8016A9DC(void* m, int a);  // sets the model matrix
const Struct_8018227C_Planes* fn_8016ACF8();  // the view frustum

// A vertex for fn_80166620
struct Struct_80166620_Vert {
    Struct_80166620_Vert() {}

    Vec unk0;  // position
    float unkC[3];
    unsigned long unk18;  // color
    float unk1C[4];
};

void fn_80166620(int n, const unsigned short* idx, int nv, const Struct_80166620_Vert* v, int a, int prim,
                 int b);  // draws triangles

// What a single shadow is cast on: a sim object with a renderable at 0x90 (its class has five
// virtuals of its own after the sim object's)
struct Struct_800FA500_Flags {
    Struct_800FA500_Flags(const Struct_800FA500_Flags& o) : unk0(o.unk0) {}

    unsigned long unk0;
};

class Class_800FA500 : public Class_80149CAC, public Class_80133938 {
public:
    virtual void fn_v22();
    virtual void fn_v23();
    virtual void fn_v24();
    virtual void fn_v25();
    virtual Struct_800FA500_Flags fn_v26() const;
};

// The segment of a raycast, and its result
struct Struct_800FA500_Seg {
    Struct_800FA500_Seg(const Vec& from, const Vec& to, float r)
        : unk0(0), unk4(1.0f), unk8(r), unkC(r), unk10(1.0f), unk14(1.0f), unk18(0x8000),
          unk1C((const Class_8018D264_Vec&)from), unk28((const Class_8018D264_Vec&)to), unk34(from), unk40(to)
    {
    }

    int unk0;
    float unk4;
    float unk8;  // radius
    float unkC;
    float unk10;
    float unk14;
    int unk18;  // mask
    Class_8018D264_Vec unk1C;
    Class_8018D264_Vec unk28;
    Vec unk34;
    Vec unk40;
};

struct Struct_800FA500_Sim {
    char unk0[0xC0];
    void* unkC0;  // the things
};

extern Struct_800FA500_Sim* lbl_803C020C;
unsigned long fn_8014928C(Class_8017D3F8* tree, const Class_80039DD0& box, Class_8017D3F8_Vec& out);  // what is in the box (elem/unk_8014928C.cpp)

extern Class_80183234 lbl_803C006C;  // render/shadows/render shadows
extern Class_80183234 lbl_803C01AC;  // render/shadows/direction X
extern Class_80183234 lbl_803C01B0;
extern Class_80183234 lbl_803C01B4;
extern Class_80183234 lbl_803C01B8;  // render/shadows/single max distance
extern const Struct_800FB684_Color lbl_80389154;  // white (elem/bent/unk_8018246C.cpp)

Class_80183234 lbl_803C0020("render/critters", 1, 0, 2, 0);
Class_80183234 lbl_803C0024("render/world geometry", 1, 0, 2, 0);
Class_80183234 lbl_803C0028("render/particles", 1, 0, 2, 0);
Class_80183234 lbl_803C002C("render/use antiportals", 1, 0, 2, 0);
Class_80183234 lbl_803C0030("render/portals", 0, 0, 2, 0);
Class_80183234 lbl_803C0034("render/shadows/single shadow", 0, 0, 2, 0);
int lbl_803C0038;  // the frame
int lbl_803C003C;
int lbl_803C0040;
float lbl_803BEF78 = 0.1f;  // how close to a portal's plane the eye looks through both sides
int lbl_803BEF7C = 0;
int lbl_803BEF80 = 0;
int lbl_803BEF84 = 0;
int lbl_803BEF88 = 0;
int lbl_803BEF8C = 0;
int lbl_803BEF90 = 0;

static inline Vec fn_800F68DC_inline(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline float fn_800F68DC_inline2(const Vec& a, const Vec& b)  // squared distance
{
    return fn_800F68DC_inline(a, b).fn_80194800_inline2();
}

static inline float fn_800F68DC_inline3(const Struct_8018D264& pl, const Vec& p)  // distance to a plane
{
    Vec n = pl.unk0;
    return (n.unk8 * p.unk8) + (n.unk0 * p.unk0 + n.unk4 * p.unk4) + pl.unkC;
}

static inline void fn_800F68DC_inline4(Struct_8018D264& out, const Vec& a, const Vec& b, const Vec& c)
{
    fn_8018D3E4(out, (const Class_8018D264_Vec&)a, (const Class_8018D264_Vec&)b, (const Class_8018D264_Vec&)c);
}

static inline Struct_800F70E0_Entry* fn_800F68DC_inline5(Class_80182020* n)  // the entry of a list node
{
    return static_cast<Class_80182020_Node<Struct_800F70E0_Entry>*>(n)->fn_80182020_inline2();
}

static inline void fn_800F9558_inline(Class_80139D7C* s)  // takes the shadow off what it falls on
{
    for (std::vector<Class_80133938*>::iterator it = s->unk1A8.begin(); it != s->unk1A8.end(); ++it) {
        (*it)->fn_80132D34(s);
    }
    s->unk1A8.clear();
}

inline Struct_80132914_Zone::Struct_80132914_Zone() : unk8(0), unkC(0)
{
    unkD4 = -1;
    unkC8 = 0;
    unkCC = 0;
    unkD8 = 0;
}

void Class_800FB5C8::fn_800F68DC(const Struct_800F68DC* rec, Struct_80132914_Zone* cells)
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; an if/else
    // is laid out the other way round; 74 of 390 instructions differ (ours has 8 fewer), starting
    // before the call to memcpy.
    unk98.unk0 = rec->unk4;
    memcpy(unk98.unk4, (const char*)&rec->unk8 + rec->unk8, rec->unk4 * sizeof(Vec));
    fn_800F68DC_inline4(unk98.unkC4, unk98.unk4[0], unk98.unk4[1], unk98.unk4[2]);
    unk178 = rec->unkC << 4;
    if (unk178 & 0x80) {
        unk170 = 0;
        unk16C = 0;
        if (rec->unk0 != 0xFFFF) {
            cells[rec->unk0].unk24.push_back(this);
        }
        if (rec->unk2 != 0xFFFF) {
            cells[rec->unk2].unk24.push_back(this);
        }
    } else {
        unk16C = &cells[rec->unk0];
        unk170 = &cells[rec->unk2];
        cells[rec->unk0].unk14.push_back(this);
        cells[rec->unk2].unk14.push_back(this);
    }
    unk17C = *(const Struct_800FB684_Color*)rec->unk10;
    unk190 = rec->unk20;
    unk18C = rec->unk24;
    unk38 = 0;
}

Class_800FB764::~Class_800FB764()
{
    delete unk14;
    delete[] unk28;
    delete[] unk24;
    for (unsigned int i = 0; i < unk2C.size(); i++) {
        delete unk2C[i];
    }
}

Struct_80132914_Zone::~Struct_80132914_Zone()
{
}

void Struct_80132914_Zone::fn_800FB70C(Class_800FB764* graph, const Struct_800FB70C* rec)
{
    unk10 = graph;
    unkCC = rec->unk4 & 1;
    unkD0 = rec->unk8;
    unkD8 = (const char*)rec + rec->unk0;
}

void Class_800FB764::initializeGraph(const Struct_80133F68* level, int n)
{
    // NON-MATCHING: 33 of 210 instructions differ (ours has 2 fewer), starting before the call to
    // Class_800FB5C8::fn_800F68DC.
#line 151
    ELEM_SCOPE();
    unk14 = new Class_80182020_Free<Struct_800F70E0_Entry>(n);
    unk1C = level->unk20;
    unk20 = level->unk18;
    if (unk1C) {
        unk24 = new Class_800FB5C8[unk1C];
    }
    if (unk20) {
        unk28 = new Struct_80132914_Zone[unk20];
    }
    for (int i = 0; i < unk1C; i++) {
        unk24[i].fn_800F68DC((const Struct_800F68DC*)((const char*)&level->unk24 + level->unk24) + i, unk28);
    }
    for (int i = 0; i < unk20; i++) {
        unk28[i].fn_800FB70C(this, (const Struct_800FB70C*)((const char*)&level->unk1C + level->unk1C) + i);
    }
}

void Class_800FB764::fn_800F7428(const Struct_80133F68* level)
{
    // NON-MATCHING: 47 of 121 instructions differ (ours has 1 fewer), starting before the call to
    // fn_8015F9A0.
    for (int i = 0; i < unk20; i++) {
        const Struct_800FB70C* rec = (const Struct_800FB70C*)((const char*)&level->unk1C + level->unk1C) + i;
        for (int j = 0; j < rec->unk3C; j++) {
            const unsigned short* ids = (const unsigned short*)((const char*)&rec->unk40 + rec->unk40);
            unk28[i].unkB8.push_back(fn_8015F9A0(ids[j]));
        }
    }
}

Class_800FB764::Class_800FB764()
    : unk0(0.0f, 0.0f, 0.0f), unkC(0), unk10(0), unk14(0), unk18(0), unk1C(0), unk20(0), unk24(0), unk28(0)
{
}

void Class_800FB764::fn_800FB7C0(Class_80133938* object, const Struct_800FB90C* cell)
{
    Struct_800FB90C id = *cell;
    if (id.fn_800FB868_inline()) {
#line 206
        ELEM_ASSERT(object);
        fn_800FB8C4(id.unk0)->fn_800F9224(object);
    }
}

void Class_800FB764::fn_800FB868(Class_80133938* r, const Struct_800FB90C* cell)
{
    if (cell->fn_800FB868_inline()) {
        fn_800FB8C4(cell->unk0)->fn_800F945C(r);
    }
}

Struct_80132914_Zone* Class_800FB764::fn_800FB8C4(int id)
{
    if (id == 0xFFFF) {
        return 0;
    }
    if (id < unk20) {
        return &unk28[id];
    }
    id -= unk20;
    return unk2C[id];
}

// Not emitted; its find comes before the cell graph's own, after the first vector's allocator
// (which of the pointer types it was isn't known)
static inline bool fn_800FB024_inline(Class_80139D7C* s, Class_80133938* r)
{
    return std::find(s->unk1A8.begin(), s->unk1A8.end(), r) != s->unk1A8.end();
}

Struct_800FB90C Class_800FB764::fn_800FB90C(Struct_80132914_Zone* cell)
{
    Struct_800FB90C id;
    if (cell) {
        if (unk28 <= cell && cell < unk28 + unk20) {
            id.unk0 = cell - unk28;
            return id;
        }
        std::vector<Struct_80132914_Zone*>::iterator it = std::find(unk2C.begin(), unk2C.end(), cell);
        if (it != unk2C.end()) {
            id.fn_800FB868_inline2((it - unk2C.begin()) + unk20);
            return id;
        }
    }
    id.unk0 = 0xFFFF;
    return id;
}

int Struct_80132914_Zone::fn_800FB9C0(const Class_80039DD0& box)
{
    for (unsigned int i = 0; i < unk34.size(); i++) {
        if (fn_80182360(&unk34[i], (const Struct_8018227C_Box*)&box)) {
            return 1;
        }
    }
    return 0;
}

void Class_800FB764::fn_800F760C(Struct_80132914_Zone* cell, const Struct_8018227C_Planes* frustum)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes smaller; an if/else is laid out the other
    // way round; 224 of 583 instructions differ (ours has 4 fewer), starting before the call to
    // fn_8016ACF8.
    Struct_8018227C_Planes view(*fn_8016ACF8());
    OSGetTime();
    cell->unkC = cell->unk0.next;
    Class_80133938* r = fn_800F68DC_inline5(cell->unkC)->unk60;
    while (r) {
        if (r->unk0 != unk18) {
            r->fn_801337D0();
            Vec c = r->unk7C_r.fn_8017EE70(unk0);
            float d = fn_80194800_inline6(fn_800F68DC_inline2(c, unk0));
            if (d == 0.0f) {
                Vec m((r->unk7C_r.unk0.unk0 + r->unk7C_r.unkC.unk0) * 0.5f, (r->unk7C_r.unk0.unk4 + r->unk7C_r.unkC.unk4) * 0.5f,
                      (r->unk7C_r.unk0.unk8 + r->unk7C_r.unkC.unk8) * 0.5f);
                d = fn_80194800_inline6(fn_800F68DC_inline2(m, unk0));
            }
            float range = r->fn_8013384C();
            float a;
            if (d > range) {
                a = r->fn_801337C8() - 0.033333335f;
                if (a < 0.0f) {
                    a = 0.0f;
                }
                if (a == 0.0f) {
                    r->unk0 = unk18;
                    goto next;
                }
            } else {
                if (d < range * 0.5f) {
                    a = 1.0f;
                } else {
                    a = r->fn_801337C8() + 0.033333335f;
                    if (a > 1.0f) {
                        a = 1.0f;
                    }
                }
            }
            r->fn_801337A8(a);
            {
                int type = r->fn_801338CC();
                if ((type == 0 && !lbl_803C0024.fn_80183234_inline()) ||
                    (type == 1 && !lbl_803C0020.fn_80183234_inline()) ||
                    (type == 2 && !lbl_803C0028.fn_80183234_inline())) {
                    goto next;
                }
            }
            if (!fn_8018227C(frustum, (const Struct_8018227C_Box*)r->fn_80133844())) {
                goto next;
            }
            if (lbl_803C002C.fn_80183234_inline() && cell->fn_800FB9C0(*r->fn_80133844())) {
                goto next;
            }
            r->fn_80132DD8(&cell);
            r->unk0 = unk18;
            r->fn_80133760(view.unk100 == 0 || fn_80182360(&view, (const Struct_8018227C_Box*)r->fn_80133844()) != 1);
            {
                Struct_80133D28 e;
                e.unk0 = r;
                e.unk4 = r->fn_801338E0();
                e.unk8 = d;
                e.unkC = r->unk7C_r.fn_80180974(unk0);
                e.unk8 += r->fn_801338D4();
                if (r->fn_80133870() & 2) {
                    r->fn_801338E8((const float*)&e);
                }
                e.unk4 = r->fn_801338E0();
                unsigned long f = r->fn_80133870();
                if (f & 1) {
                    unkC->push_back(e);
                }
                if (f & 4) {
                    unk10->push_back(e);
                }
            }
        }
    next:
        cell->unkC = cell->unkC->next;
        r = cell->unkC != &cell->unk0 ? fn_800F68DC_inline5(cell->unkC)->unk60 : 0;
    }
}

void Class_800FB764::fn_800FBA6C(Struct_80132914_Zone* cell, const Struct_8018227C_Planes* frustum)
{
    if (!cell->unkC8) {
        cell->fn_800F99D4(unk18);
        cell->unkC8 = 1;
        for (int i = 0; i < cell->unk14.end() - cell->unk14.begin(); i++) {
            fn_800F7F28(cell, cell->unk14[i], frustum);
        }
        fn_800F760C(cell, frustum);
        cell->unkC8 = 0;
    }
}

void Class_800FB764::fn_800F7F28(Struct_80132914_Zone* cell, Class_800FB5C8* p, const Struct_8018227C_Planes* frustum)
{
    // NON-MATCHING: 28 of 78 instructions differ, starting before the call to
    // Class_800FB764::fn_800F8060.
    if (!p->fn_800FB628() && p->fn_800FB664()) {
        p->fn_800FB6AC(1);
        float d = fn_800F68DC_inline3(p->unk98.unkC4, unk0);
        if (fabsf(d) < lbl_803BEF78) {
            fn_800F8060(cell, p, frustum, 1);
            fn_800F8060(cell, p, frustum, 0);
        } else if (p->unk16C == cell) {
            if (d >= 0.0f) {
                fn_800F8060(cell, p, frustum, 1);
            }
        } else if (d <= 0.0f) {
            fn_800F8060(cell, p, frustum, 0);
        }
        p->fn_800FB6AC(0);
    }
}

void Class_800FB764::fn_800F8060(Struct_80132914_Zone* cell, Class_800FB5C8* p, const Struct_8018227C_Planes* frustum,
                                 int side)
{
    Struct_8018227C_Planes f;
    if (fn_800F8230(p, frustum, &f, side)) {
        p->unk174 = fn_80194800_inline6(fn_80187F40(unk0, p->unk98.unk4[0], p->unk98.unk4[1], p->unk98.unk4[2], 0));
        unsigned long fog;
        if (side) {
            fog = p->fn_800FB64C();
        } else {
            fog = p->fn_800FB658();
        }
        if (!fog || p->unk174 < p->unk18C) {
            fn_800FBA6C(side ? p->unk170 : p->unk16C, &f);
            if (!fog && !lbl_803C0030.fn_80183234_inline()) {
                goto done;
            }
        }
        fn_800F8804(p);
    }
done:;
}

float Struct_800FBB30::fn_800FBB30(const Vec& p, float min) const
{
    float d = fn_80194800_inline6(fn_80187F40(p, unk4[0], unk4[1], unk4[2], 0));
    if (d < min) {
        return d;
    }
    for (int i = 2; i < unk0 - 1; i++) {
        float e = fn_80194800_inline6(fn_80187F40(p, unk4[0], unk4[i], unk4[i + 1], 0));
        if (e < min) {
            return e;
        }
        if (e < d) {
            d = e;
        }
    }
    return d;
}

int Class_800FB764::fn_800F8230(Class_800FB5C8* p, const Struct_8018227C_Planes* in, Struct_8018227C_Planes* out, int side)
{
    // NON-MATCHING: 54 of 232 instructions differ (ours has 1 fewer), starting before the call to
    // fn_80187F40.
    Struct_800FBB30 poly = p->unk98;
    if (fabsf(fn_800F68DC_inline3(p->unk98.unkC4, unk0)) < 1.0f && poly.fn_800FBB30(unk0, 1.0f) < 1.0f) {
        *out = *in;
        return 1;
    }
    for (int i = 0; i < in->unk100; i++) {
        fn_800F85D0(in->unk0[i], &poly, &poly);
        if (poly.unk0 < 3) {
            return 0;
        }
    }
    out->unk100 = 0;
    out->fn_800F8230_inline(in->unk0[0]);
    out->fn_800F8230_inline(in->unk0[1]);
    for (int i = 0; i < poly.unk0; i++) {
        int j = i + 1;
        if (j >= poly.unk0) {
            j = 0;
        }
        int a;
        int b;
        if (side) {
            a = j;
            b = i;
        } else {
            a = i;
            b = j;
        }
        Struct_8018D264 pl;
        fn_800F68DC_inline4(pl, unk0, poly.unk4[a], poly.unk4[b]);
        out->fn_800F8230_inline(pl);
    }
    return 1;
}

void Class_800FB764::fn_800F85D0(const Struct_8018D264& plane, const Struct_800FBB30* in, Struct_800FBB30* out)
{
    // NON-MATCHING: 57 of 141 instructions differ, starting before the call to fn_8018D318.
    Struct_800FBB30 r;
    r.unk0 = 0;
    int j = in->unk0 - 1;
    float dj = fn_800F68DC_inline3(plane, in->unk4[j]);
    for (int i = 0; i < in->unk0; j = i, i++) {
        float di = fn_800F68DC_inline3(plane, in->unk4[i]);
        if (dj > -0.001f) {
            r.unk4[r.unk0++] = in->unk4[j];
        }
        if ((dj < -0.001f && di > 0.001f) || (dj > 0.001f && di < -0.001f)) {
            Class_8018D264_Vec v = fn_8018D318(plane, (const Class_8018D264_Vec&)in->unk4[j],
                                               (const Class_8018D264_Vec&)in->unk4[i]);
            r.unk4[r.unk0++] = *(Vec*)&v;
        }
        dj = di;
    }
    *out = r;
}

void Class_800FB764::fn_800F8804(Class_800FB5C8* p)
{
    // NON-MATCHING: the corner loads come out in another order (register allocation)
    if (p->unk0 != unk18) {
        p->unk0 = unk18;
        Struct_80133D28 e;
        e.unk0 = p;
        e.unk4 = 0;
        const Vec& lo = p->unk7C_r.fn_80039DD0_inline2();
        const Vec& hi = p->unk7C_r.fn_80039DD0_inline3();
        Vec c((lo.unk0 + hi.unk0) * 0.5f, (lo.unk4 + hi.unk4) * 0.5f, (lo.unk8 + hi.unk8) * 0.5f);
        e.unk8 = fn_80194800_inline6(fn_800F68DC_inline2(c, unk0));
        unk10->push_back(e);
    }
}

void Class_800FB764::fn_800F8AD4(Class_80133938* r, float d)
{
    Struct_80133D28 e;
    e.unk4 = r->fn_801338E0();
    e.unk8 = d;
    e.unkC = d;
    e.unk0 = r;
    unk10->push_back(e);
}

static inline float fn_80133920_inline(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

void Class_800FB5C8::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: 52 of 169 instructions differ (ours has 1 fewer), starting before the call to
    // fn_8016A9DC.
    if (unk17C == lbl_80389154) {
        return;
    }
    float a = 0.3f;
    if (!(unk178 & 0x10)) {
        float t = unk174 - unk190;
        if (t <= 0.0f) {
            return;
        }
        a = fn_80133920_inline(t / (unk18C - unk190), 0.0f, 1.0f);
    }
    fn_8016A9DC(&lbl_8038AE7C, 0);
    Class_801641F0 tev;
    unsigned short idx[16];
    Struct_80166620_Vert v[16];
    for (int i = 15; i >= 0; i--) {
        (idx[i]) = i;
    }
    const Struct_800FB684_Color* col = fn_800FB684();
    Vec4 c(col->unk0, col->unk4, col->unk8, a);
    for (int i = 0; i < unk98.unk0; i++) {
        v[i].unk0 = unk98.unk4[i];
        v[i].unk18 = 0xFFFFFFFF;
    }
    tev.fn_801608F4();
    tev.fn_801643E0(c);
    tev.unk0 = 4;
    tev.fn_801641F0_inline(0, 0.0f);
    tev.unkC_f.b12 = 0;
    tev.unkC_f.b16 = 0;
    tev.unkC_f.b17 = 0;
    tev.unkC_f.b18 = 0;
    tev.unkC_f.b19 = 0;
    tev.unkC_f.b16 = 1;
    tev.unkC_f.b4 = 0;
    tev.unkC_f.b5 = 0;
    tev.unkC_f.b6 = 0;
    tev.unkC_f.b7 = 0;
    tev.unkC_f.b5 = 1;
    tev.unkC_f.b8 = 1;
    if (a < 1.0f) {
        tev.unkC_f.b0 = 0;
    } else {
        tev.unkC_f.b0 = 1;
    }
    int i = 0;
    tev.unk104 = i;
    (*(tev.unk10C + i)).unk0 = 3;
    tev.unk10C[i].unk4 = 0x17;
    tev.unk10C[i].unk8 = 4;
    tev.unk18C[i].unk0 = 3;
    tev.unk18C[i].unk4 = 0x17;
    tev.unk18C[i].unk8 = 4;
    tev.unk64[i].unkC = 0.0f;
    tev.fn_801614FC(0);
    fn_80166620(unk98.unk0, idx, unk98.unk0, v, 0, 6, 1);
}

static inline Vec fn_800F8FC0_inline(const Vec& a, const Vec& b)  // sum
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec fn_800F8FC0_inline2(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - b.unk0 * a.unk4);
}

static inline float fn_800F8FC0_inline3(const Vec& a, const Vec& b)  // dot product
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

int Class_800FB5C8::fn_800F8FC0(const Vec& a, const Vec& b, Struct_80132914_Zone** cell, Vec* hit, float* t)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 62 of 153 instructions
    // differ.
    float tmin = -1.0f;
    if (!t) {
        t = &tmin;
    }
    float da = fn_800F68DC_inline3(unk98.unkC4, a);
    float db = fn_800F68DC_inline3(unk98.unkC4, b);
    if (!(da < 0.0f) != (db < 0.0f)) {
        return 0;
    }
    float s = da / (da - db);
    if (s <= *t) {
        return 0;
    }
    Vec p = fn_800F8FC0_inline(a, fn_800F68DC_inline(b, a) * s);
    const Vec& n = unk98.unkC4.unk0;
    int count = unk98.unk0;
    const Vec* pts = unk98.unk4;
    int i;
    int j = count - 1;
    for (i = 0; i < count; i++) {
        const Vec& v = pts[i];
        Vec c = fn_800F8FC0_inline2(fn_800F68DC_inline(v, pts[j]), n);
        if (fn_800F8FC0_inline3(fn_800F68DC_inline(p, v), c) > 0.0f) {
            break;
        }
        j = i;
    }
    if (i == count) {
        if (cell) {
            *cell = da < 0.0f ? unk16C : unk170;
        }
        if (hit) {
            *hit = p;
        }
        *t = s;
        return 1;
    }
    return 0;
}

Struct_80132914_Zone* Struct_80132914_Zone::fn_800FBC50(const Vec& from, const Vec& to)
{
    Struct_80132914_Zone* cell = this;
    float t = -1.0f;
    int i;
    int n;
    do {
        n = cell->unk14.end() - cell->unk14.begin();
        for (i = 0; i < n; i++) {
            Class_800FB5C8* p = cell->unk14[i];
            Struct_80132914_Zone* next = 0;
            float s = t;
            if (p->fn_800F8FC0(from, to, &next, 0, &s) && next != cell) {
                cell = next;
                t = s;
                break;
            }
        }
    } while (i != n);
    return cell;
}

// The first free entry, or 0
static inline Struct_800F70E0_Entry* fn_800F9224_inline(Class_80182020_Free<Struct_800F70E0_Entry>* pool)
{
    if (pool->empty()) {
        return 0;
    }
    return static_cast<Struct_800F70E0_Entry*>(static_cast<Class_80182020_Node<Struct_800F70E0_Entry>*>(pool->next));
}

void Struct_80132914_Zone::fn_800F9224(Class_80133938* addItem)
{
#line 946
    ELEM_ASSERT(addItem);
    Class_80182020_Free<Struct_800F70E0_Entry>* pool = unk10->unk14;
    Struct_800F70E0_Entry* e = fn_800F9224_inline(pool);
    if (e) {
        e->unk60 = addItem;
        fn_80182200(&unk0, e);
        if (addItem->fn_80133738()) {
            unk44.push_back((Class_80139D7C*)addItem->fn_80133738());
        }
        e->fn_8017DEF8(*addItem->fn_v19());
        unk58.fn_8017D268(e);
        unk8++;
    }
}

void Struct_80132914_Zone::fn_800F945C(Class_80133938* r)
{
#line 974
    ELEM_ASSERT(r);
    for (Class_80182020_It it(unk0.next); it != Class_80182020_It(&unk0); ++it) {
        if (fn_800F68DC_inline5(it.unk0)->unk60 == r) {
            if (r->fn_80133738()) {
                fn_800F9558((Class_80139D7C*)r->fn_80133738());
            }
            unk58.fn_8017E354(fn_800F68DC_inline5(it.unk0));
            fn_80182200(unk10->unk14, fn_800F68DC_inline5(it.unk0));
            unk8--;
            return;
        }
    }
}

void Struct_80132914_Zone::fn_800F9558(Class_80139D7C* s)
{
    std::vector<Class_80139D7C*>::iterator it = std::find(unk44.begin(), unk44.end(), s);
    if (it != unk44.end()) {
        unk44.erase(it);
    }
    fn_800F9558_inline(s);
}

void Class_800FB764::fn_800F9608(int frame, const Vec* eye, const Struct_8018227C_Planes* frustum,
                                 Struct_80132914_Zone* cell, Vec_80133D28* opaque, Vec_80133D28* transparent)
{
    unk18 = frame;
    lbl_803C0038 = frame;
    unk0 = *eye;
    opaque->clear();
    transparent->clear();
    unkC = opaque;
    unk10 = transparent;
    Struct_8018227C_Planes f(*frustum);
    if (cell) {
        fn_800FBA6C(cell, &f);
    }
}

Struct_800FB90C Class_800FB764::fn_800F97A4()
{
    Struct_80132914_Zone* z = new Struct_80132914_Zone;
    z->unk10 = this;
    unk2C.push_back(z);
    Struct_800FB90C id;
    id.fn_800FB868_inline2(unk20 + (unk2C.end() - unk2C.begin()) - 1);
    return id;
}

// Finds what s falls on in box
static inline void fn_800F99D4_inline(Struct_80132914_Zone* z, Class_80139D7C* s, const Class_80039DD0& box)
{
    Class_80191A44_Vec<Struct_800F70E0_Entry*> es(0);
    Class_8017D3F8_Vec& leaves = (Class_8017D3F8_Vec&)es;
    es.fn_80191A44_inline5();
    for (unsigned long i = 0; i < es.fn_80191A44_inline(); i++) {
        leaves.fn_80191A44_inline2()[i] = (*(es.fn_80191A44_inline2() + i));
    }
    z->unk58.fn_8017D8E0(box, leaves);
    for (unsigned long i = 0; i < leaves.fn_80191A44_inline(); i++) {
        es.fn_80191A44_inline2()[i] = static_cast<Struct_800F70E0_Entry*>(leaves.fn_80191A44_inline2()[i]);
    }
    fn_800F9558_inline(s);
    for (unsigned long i = 0; i < es.fn_80191A44_inline(); i++) {
        Class_80133938* r = es.fn_80191A44_inline2()[i]->unk60;
        if (r->fn_80133930() && (!s->unk1A4 || (r != s->unk1A4 && !s->unk1A4->fn_80133868(r))) != 0) {
            r->fn_80133A0C(s);
            s->unk1A8.push_back(r);
        }
    }
}

void Struct_80132914_Zone::fn_800F99D4(int frame)
{
    // NON-MATCHING: ours calls fn_8018D3E4 where the original inlines it; 123 of 718 instructions
    // differ (ours has 3 more), starting before the call to fn_8018D3E4.
    if (unkD4 == frame) {
        return;
    }
    unkD4 = frame;
    unk34.clear();
    for (unsigned int i = 0; i < unk24.size(); i++) {
        Struct_8018227C_Planes f;
        Class_800FB5C8* p = unk24[i];
        const Struct_800FBB30& poly = p->unk98;
        float d = fn_800F68DC_inline3(poly.unkC4, unk10->unk0);
        if (fabsf(d) < 0.1f) {
            continue;
        }
        bool flip = true;
        if (d < 0.0f) {
            flip = false;
        }
        f.fn_800F8230_inline2();
        if (flip) {
            f.fn_800F8230_inline(Struct_8018D264(-poly.unkC4.unk0, -poly.unkC4.unkC));
        } else {
            f.fn_800F8230_inline(poly.unkC4);
        }
        for (int j = 0; j < poly.unk0; j++) {
            int k = j + 1;
            if (k >= poly.unk0) {
                k = 0;
            }
            Struct_8018D264 e;
            if (!flip) {
                fn_8018D3E4(e, (const Class_8018D264_Vec&)unk10->unk0, (const Class_8018D264_Vec&)poly.unk4[j], (const Class_8018D264_Vec&)poly.unk4[k]);
            } else {
                fn_8018D3E4(e, (const Class_8018D264_Vec&)unk10->unk0, (const Class_8018D264_Vec&)poly.unk4[k], (const Class_8018D264_Vec&)poly.unk4[j]);
            }
            f.fn_800F8230_inline(e);
        }
        unk34.push_back(f);
    }
    for (Class_80182020_It it(unk0.next); it != Class_80182020_It(&unk0); ++it) {
        if (fn_800F68DC_inline5(it.unk0)->unk60->fn_80133878()) {
            fn_800F68DC_inline5(it.unk0)->fn_8017DEF8(*fn_800F68DC_inline5(it.unk0)->unk60->fn_v19());
            Struct_80132914_Zone* z = this;
            fn_800F68DC_inline5(it.unk0)->unk60->fn_80132914(&z);
        }
    }
    for (unsigned int i = 0; i < unk44.size(); i++) {
        Class_80139D7C* s = unk44[i];
        float dist;
        int vis = s->fn_8013935C(unk10->unk0, dist);
        if (!lbl_803C006C.fn_80183234_inline()) {
            vis = 0;
        }
        if (vis && s->fn_8013A254(frame)) {
            if (lbl_803C0034.fn_80183234_inline()) {
                fn_800FA500(s);
            } else if (s->renderQuad()) {
                fn_800F9558_inline(s);
                unk10->fn_800F8AD4(s, dist);
            } else {
                int changed = s->unkA4;
                s->unkA4 = 0;
                if (changed) {
                    fn_800F99D4_inline(this, s, s->unkAC);
                }
            }
        } else {
            fn_800F9558_inline(s);
        }
    }
}

static inline unsigned long fn_800FA500_inline3(const Class_800FA500* o)  // flag 0x20
{
    return o->fn_v26().unk0 & 0x20;
}

static inline Vec fn_800FA500_inline(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec fn_800FA500_inline2(const Vec& a, const Vec& b, float t)  // from a to b
{
    return fn_800FA500_inline(a, fn_800F68DC_inline(b, a) * t);
}

void Struct_80132914_Zone::fn_800FA500(Class_80139D7C* s)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; 222 of 580 instructions differ (ours has 3 fewer),
    // starting before the call to Class_80133938::fn_80132D34.
    int changed = s->unkA4;
    s->unkA4 = 0;
    if (!changed) {
        return;
    }
    fn_800F9558_inline(s);
    Class_800FA500* caster = static_cast<Class_800FA500*>(s->unk1A4);
    Vec from = caster->fn_8014A2F0();
    Vec dir((float)lbl_803C01AC.fn_80183234_inline(), (float)lbl_803C01B0.fn_80183234_inline(),
            (float)lbl_803C01B4.fn_80183234_inline());
    float l = dir.fn_80194800_inline2();
    if (l != 0.0f) {
        dir *= fn_80194800_inline(l);
    }
    float range = (float)lbl_803C01B8.fn_80183234_inline();
    Vec to = fn_800F68DC_inline(from, dir * range);
    float r = caster->fn_8014A3BC();
    Struct_80149624_Hit hit;
    Class_80039DD0 box;
    box.fn_8017EA60(from);
    box.fn_8017EA60(to);
    box.fn_80039DD0_inline4(Vec(r, r, r));
    Class_8017D3F8_Vec objs(0);
    fn_8014928C((Class_8017D3F8*)lbl_803C020C->unkC0, box, objs);
    Struct_800FA500_Seg seg(from, to, r);
    float best = 1.0f;
    bool found = false;
    hit.unk3C = 0;
    for (unsigned long i = 0; i < objs.fn_80191A44_inline(); i++) {
        Class_800FA500* o = (Class_800FA500*)objs[i];
        if (o != caster && !o->fn_8014A2D8() && (!o->fn_8014A3C8() || !fn_800FA500_inline3(o)) &&
            o->fn_8014A8A4(&seg, &hit) && hit.unk18 <= best) {
            found = true;
            best = hit.unk18;
            hit.unk3C = (Class_80149CAC*)o;
        }
    }
    if (found) {
        Vec p = fn_800F68DC_inline(fn_800FA500_inline2(from, to, best), Vec(0.0f, 0.0f, r));
        Class_80039DD0 b;
        b.fn_8017EA60(p);
        b.fn_80039DD0_inline4(Vec(r, r, r));
        fn_800F99D4_inline(this, s, b);
    }
}

#include "elem/unk_static88.h"
