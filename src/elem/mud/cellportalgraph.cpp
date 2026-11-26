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
#include "elem/unk_80183234.h"
#include "elem/unk_80149CAC.h"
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
Struct_80132764_Light* fn_8015F9A0(unsigned short id);  // a light by its id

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
        : unk0(0), unk4(1.0f), unk8(r), unkC(r), unk10(1.0f), unk14(1.0f), unk18(0x8000), unk1C(from),
          unk28(to), unk34(from), unk40(to)
    {
    }

    int unk0;
    float unk4;
    float unk8;  // radius
    float unkC;
    float unk10;
    float unk14;
    int unk18;  // mask
    Vec unk1C;
    Vec unk28;
    Vec unk34;
    Vec unk40;
};

struct Struct_800FA500_Hit {
    Struct_800FA500_Hit() : unk20(0x8000), unk24(0.0f, 0.0f, 0.0f), unk30(0), unk3C(0), unk40(0.0f, 0.0f, 0.0f) {}

    char unk0[0x18];
    float unk18;  // where along the segment
    int unk1C;
    int unk20;
    Vec unk24;
    int unk30;
    char unk34[0x8];
    Class_800FA500* unk3C;  // what it hits
    Vec unk40;
};

struct Struct_800FA500_Sim {
    char unk0[0xC0];
    void* unkC0;  // the things
};

extern Struct_800FA500_Sim* lbl_803C020C;
void fn_8014928C(void* things, const Class_80039DD0& box, Class_80191A44_Vec<Class_800FA500*>& out);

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
    unkD8[0] = 0;
}

void Class_800FB5C8::fn_800F68DC(const Struct_800F68DC* rec, Struct_80132914_Zone* cells)
{
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
    unk10 = graph;
    unkCC = rec->unk4 & 1;
    unkD0 = rec->unk8;
    const char* name = (const char*)rec + rec->unk0;
    if (name) {
        fn_80191BC0(unkD8, name, sizeof(unkD8));
    } else {
        unkD8[0] = 0;
    }
}

void Class_800FB764::initializeGraph(const Struct_80133F68* level, int n)
{
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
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

Struct_80132914_Zone* Class_800FB764::fn_800FB8C4(unsigned short id)
{
    // NON-MATCHING: first draft
    if (id == 0xFFFF) {
        return 0;
    }
    if (id < unk20) {
        return &unk28[id];
    }
    return unk2C[id - unk20];
}

// Not emitted; its find comes before the cell graph's own, after the first vector's allocator
// (which of the pointer types it was isn't known)
static inline bool fn_800FB024_inline(Class_80139D7C* s, Class_80133938* r)
{
    return std::find(s->unk1A8.begin(), s->unk1A8.end(), r) != s->unk1A8.end();
}

Struct_800FB90C Class_800FB764::fn_800FB90C(Struct_80132914_Zone* cell)
{
    // NON-MATCHING: first draft
    Struct_800FB90C id;
    if (cell) {
        if (unk28 <= cell && cell < unk28 + unk20) {
            id.unk0 = cell - unk28;
            return id;
        }
        std::vector<Struct_80132914_Zone*>::iterator it = std::find(unk2C.begin(), unk2C.end(), cell);
        if (it != unk2C.end()) {
            id.unk0 = (it - unk2C.begin()) + unk20;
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
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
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
                return;
            }
        }
        fn_800F8804(p);
    }
}

float Struct_800FBB30::fn_800FBB30(const Vec& p, float min) const
{
    // NON-MATCHING: first draft
    float d = fn_80194800_inline6(fn_80187F40(p, unk4[0], unk4[1], unk4[2], 0));
    if (d >= min) {
        for (int i = 2; i < unk0 - 1; i++) {
            float e = fn_80194800_inline6(fn_80187F40(p, unk4[0], unk4[i], unk4[i + 1], 0));
            if (e < min) {
                return e;
            }
            if (e < d) {
                d = e;
            }
        }
    }
    return d;
}

int Class_800FB764::fn_800F8230(Class_800FB5C8* p, const Struct_8018227C_Planes* in, Struct_8018227C_Planes* out, int side)
{
    // NON-MATCHING: first draft
    Struct_800FBB30 poly = p->unk98;
    if (fabsf(fn_800F68DC_inline3(poly.unkC4, unk0)) < 1.0f && poly.fn_800FBB30(unk0, 1.0f) < 1.0f) {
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
    int n = poly.unk0;
    for (unsigned int i = 0; i < n; i++) {
        int j = i + 1;
        if (j >= poly.unk0) {
            j = 0;
        }
        int a = i;
        int b = j;
        if (side) {
            a = j;
            b = i;
        }
        Struct_8018D264 pl;
        fn_800F68DC_inline4(pl, unk0, poly.unk4[a], poly.unk4[b]);
        out->fn_800F8230_inline(pl);
    }
    return 1;
}

void Class_800FB764::fn_800F85D0(const Struct_8018D264& plane, const Struct_800FBB30* in, Struct_800FBB30* out)
{
    // NON-MATCHING: first draft
    Struct_800FBB30 r;
    int n = 0;
    int j = in->unk0 - 1;
    float dj = fn_800F68DC_inline3(plane, in->unk4[j]);
    int count = in->unk0;
    for (int i = 0; i < count; j = i, i++) {
        float di = fn_800F68DC_inline3(plane, in->unk4[i]);
        if (dj > -0.001f) {
            r.unk4[n++] = in->unk4[j];
        }
        if ((dj < -0.001f && di > 0.001f) || (dj > 0.001f && di < -0.001f)) {
            Class_8018D264_Vec v = fn_8018D318(plane, (const Class_8018D264_Vec&)in->unk4[j],
                                               (const Class_8018D264_Vec&)in->unk4[i]);
            r.unk4[n++] = *(Vec*)&v;
        }
        dj = di;
    }
    r.unk0 = n;
    *out = r;
}

void Class_800FB764::fn_800F8804(Class_800FB5C8* p)
{
    // NON-MATCHING: first draft
    if (p->unk0 != unk18) {
        p->unk0 = unk18;
        Struct_80133D28 e;
        Vec c((p->unk7C_r.unk0.unk0 + p->unk7C_r.unkC.unk0) * 0.5f, (p->unk7C_r.unk0.unk4 + p->unk7C_r.unkC.unk4) * 0.5f,
              (p->unk7C_r.unk0.unk8 + p->unk7C_r.unkC.unk8) * 0.5f);
        e.unk0 = p;
        e.unk4 = 0;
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

void Class_800FB5C8::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: first draft
    if (unk17C == lbl_80389154) {
        return;
    }
    float a = 0.3f;
    if (!(unk178 & 0x10)) {
        float t = unk174 - unk190;
        if (t <= 0.0f) {
            return;
        }
        t = t / (unk18C - unk190);
        a = 0.0f;
        if (t > 0.0f) {
            a = 1.0f;
            if (t < 1.0f) {
                a = t;
            }
        }
    }
    fn_8016A9DC(&lbl_8038AE7C, 0);
    Class_801641F0 tev;
    Struct_80166620_Vert v[16];
    unsigned short idx[16];
    for (int i = 15; i >= 0; i--) {
        (*(idx + i)) = i;
    }
    Vec4 c(unk17C.unk0, unk17C.unk4, unk17C.unk8, a);
    for (int i = 0; i < unk98.unk0; i++) {
        v[i].unk0 = unk98.unk4[i];
        v[i].unk18 = 0xFFFFFFFF;
    }
    tev.fn_801608F4();
    tev.fn_801643E0(c);
    tev.unk0 = 4;
    tev.unk4 = 0;
    tev.unk8 = 0.0f;
    if (!(a >= 1.0f)) {
        tev.unkC = (tev.unkC & 0xFFF0EF0E) | 0x10120;
    } else {
        tev.unkC = (tev.unkC & 0xFFF0EF0F) | 0x10121;
    }
    tev.unk104 = 0;
    tev.unk10C[0].unk0 = 3;
    tev.unk10C[0].unk4 = 0x17;
    tev.unk10C[0].unk8 = 4;
    tev.unk18C[0].unk0 = 3;
    tev.unk18C[0].unk4 = 0x17;
    tev.unk18C[0].unk8 = 4;
    tev.unk64[0].unkC = 0.0f;
    tev.fn_801614FC(0);
    fn_80166620(unk98.unk0, idx, unk98.unk0, v, 0, 6, 1);
}

int Class_800FB5C8::fn_800F8FC0(const Vec& a, const Vec& b, Struct_80132914_Zone** cell, Vec* hit, float* t)
{
    // NON-MATCHING: first draft
    float tmin = -1.0f;
    if (!t) {
        t = &tmin;
    }
    const Vec& n = unk98.unkC4.unk0;
    float da = (n.unk8 * a.unk8) + (n.unk0 * a.unk0 + n.unk4 * a.unk4) + unk98.unkC4.unkC;
    float db = (b.unk4 * n.unk4) + (n.unk0 * b.unk0) + n.unk8 * b.unk8 + unk98.unkC4.unkC;
    if ((db < 0.0f) == (da >= 0.0f)) {
        float s = da / (da - db);
        if (s > *t) {
            Vec p(a.unk0 + (b.unk0 - a.unk0) * s, a.unk4 + (b.unk4 - a.unk4) * s, a.unk8 + (b.unk8 - a.unk8) * s);
            int count = unk98.unk0;
            int i;
            int j = count - 1;
            for (i = 0; i < count; j = i, i++) {
                const Vec& v = unk98.unk4[i];
                const Vec& u = unk98.unk4[j];
                float ex = v.unk0 - u.unk0;
                float ey = v.unk4 - u.unk4;
                float ez = v.unk8 - u.unk8;
                if (((p.unk4 - v.unk4) * (ez * n.unk0 - ex * n.unk8)) + ((ex * n.unk4 - ey * n.unk0) * (p.unk8 - v.unk8) + (ey * n.unk8 - ez * n.unk4) * (p.unk0 - v.unk0)) >
                    0.0f) {
                    break;
                }
            }
            if (i == count) {
                if (cell) {
                    *cell = !(da >= 0.0f) ? unk16C : unk170;
                }
                if (hit) {
                    *hit = p;
                }
                *t = s;
                return 1;
            }
        }
    }
    return 0;
}

Struct_80132914_Zone* Struct_80132914_Zone::fn_800FBC50(const Vec& from, const Vec& to)
{
    // NON-MATCHING: first draft
    Struct_80132914_Zone* cell = this;
    float t = -1.0f;
    int i;
    int n;
    do {
        n = cell->unk14.end() - cell->unk14.begin();
        for (i = 0; i < n; i++) {
            Struct_80132914_Zone* next = 0;
            float s = t;
            if (cell->unk14[i]->fn_800F8FC0(from, to, &next, 0, &s) && next != cell) {
                cell = next;
                t = s;
                break;
            }
        }
    } while (i != n);
    return cell;
}

void Struct_80132914_Zone::fn_800F9224(Class_80133938* addItem)
{
    // NON-MATCHING: first draft
#line 946
    ELEM_ASSERT(addItem);
    Class_80182020_Free<Struct_800F70E0_Entry>* pool = unk10->unk14;
    Struct_800F70E0_Entry* e;
    if (pool->empty()) {
        e = 0;
    } else {
        e = static_cast<Struct_800F70E0_Entry*>(static_cast<Class_80182020_Node<Struct_800F70E0_Entry>*>(pool->next));
    }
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
    // NON-MATCHING: first draft
#line 974
    ELEM_ASSERT(r);
    Class_80182020* n;
    for (n = unk0.next;; n = n->next) {
        if (n == &unk0) {
            return;
        }
        if (fn_800F68DC_inline5(n)->unk60 == r) {
            break;
        }
    }
    if (r->fn_80133738()) {
        fn_800F9558((Class_80139D7C*)r->fn_80133738());
    }
    Struct_800F70E0_Entry* e = fn_800F68DC_inline5(n);
    unk58.fn_8017E354(e);
    fn_80182200(unk10->unk14, e);
    unk8--;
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
    // NON-MATCHING: first draft
    Struct_80132914_Zone* z = new Struct_80132914_Zone;
    z->unk10 = this;
    unk2C.push_back(z);
    Struct_800FB90C id;
    id.unk0 = unk20 + (unk2C.end() - unk2C.begin()) - 1;
    return id;
}

// Finds what s falls on in box
static inline void fn_800F99D4_inline(Struct_80132914_Zone* z, Class_80139D7C* s, const Class_80039DD0& box)
{
    Class_8017D3F8_Vec leaves(0);
    leaves.fn_80191A44_inline5();
    z->unk58.fn_8017D8E0(box, leaves);
    Struct_800F70E0_Entry** es = (Struct_800F70E0_Entry**)leaves.fn_80191A44_inline2();
    for (unsigned long i = 0; i < leaves.fn_80191A44_inline(); i++) {
        (*(es + i)) = static_cast<Struct_800F70E0_Entry*>(leaves.fn_80191A44_inline2()[i]);
    }
    fn_800F9558_inline(s);
    for (unsigned long i = 0; i < leaves.fn_80191A44_inline(); i++) {
        Class_80133938* r = es[i]->unk60;
        if (r->fn_80133930() && (!s->unk1A4 || (r != s->unk1A4 && !s->unk1A4->fn_80133868(r))) != 0) {
            r->fn_80133A0C(s);
            s->unk1A8.push_back(r);
        }
    }
}

void Struct_80132914_Zone::fn_800F99D4(int frame)
{
    // NON-MATCHING: first draft
    if (unkD4 == frame) {
        return;
    }
    unkD4 = frame;
    unk34.clear();
    const Vec& eye = unk10->unk0;
    for (unsigned int i = 0; unk24.size() > i; i++) {
        Struct_8018227C_Planes f;
        Class_800FB5C8* p = unk24[i];
        const Struct_800FBB30& poly = p->unk98;
        Struct_8018D264 pl = poly.unkC4;
        float d = fn_800F68DC_inline3(pl, eye);
        if (fabsf(d) >= 0.1f) {
            bool front = d < 0.0f;
            if (front) {
                f.unk0[0] = pl;
            } else {
                f.unk0[0].unk0 = -pl.unk0;
                f.unk0[0].unkC = -pl.unkC;
            }
            f.unk100 = 1;
            for (unsigned int j = 0; j < poly.unk0; j++) {
                int k = j + 1;
                if (k >= poly.unk0) {
                    k = 0;
                }
                Struct_8018D264 e;
                if (front) {
                    fn_800F68DC_inline4(e, eye, poly.unk4[j], poly.unk4[k]);
                } else {
                    fn_800F68DC_inline4(e, eye, poly.unk4[k], poly.unk4[j]);
                }
                f.fn_800F8230_inline(e);
            }
            unk34.push_back(f);
        }
    }
    for (Class_80182020* n = unk0.next; n != &unk0; n = n->next) {
        Struct_800F70E0_Entry* e = fn_800F68DC_inline5(n);
        Class_80133938* r = e->unk60;
        if (r->fn_80133878()) {
            e->fn_8017DEF8(*r->fn_v19());
            Struct_80132914_Zone* z = this;
            r->fn_80132914(&z);
        }
    }
    for (unsigned int i = 0; i < unk44.size(); i++) {
        Class_80139D7C* s = unk44[i];
        float dist;
        int vis = s->fn_8013935C(unk10->unk0, dist);
        if (!lbl_803C006C.fn_80183234_inline()) {
            vis = 0;
        }
        if (!vis || !s->fn_8013A254(frame)) {
            fn_800F9558_inline(s);
        } else if (lbl_803C0034.fn_80183234_inline()) {
            fn_800FA500(s);
        } else {
            if (!s->renderQuad()) {
                int changed = s->unkA4;
                s->unkA4 = 0;
                if (changed) {
                    fn_800F99D4_inline(this, s, s->unkAC);
                }
            } else {
                fn_800F9558_inline(s);
                unk10->fn_800F8AD4(s, dist);
            }
        }
    }
}

void Struct_80132914_Zone::fn_800FA500(Class_80139D7C* s)
{
    // NON-MATCHING: first draft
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
    Vec to(from.unk0 - dir.unk0 * range, from.unk4 - dir.unk4 * range, from.unk8 - dir.unk8 * range);
    float r = caster->fn_8014A3BC();
    Struct_800FA500_Hit hit;
    Class_80039DD0 box;
    box.fn_8017EA60(from);
    box.fn_8017EA60(to);
    box.unk0.unk0 -= r;
    box.unk0.unk4 -= r;
    box.unk0.unk8 -= r;
    box.unkC.unk0 += r;
    box.unkC.unk4 += r;
    box.unkC.unk8 += r;
    Class_80191A44_Vec<Class_800FA500*> objs(0);
    fn_8014928C(lbl_803C020C->unkC0, box, objs);
    Struct_800FA500_Seg seg(from, to, r);
    hit.unk3C = 0;
    float best = 1.0f;
    bool found = false;
    for (unsigned long i = 0; i < objs.fn_80191A44_inline(); i++) {
        Class_800FA500* o = objs.fn_80191A44_inline2()[i];
        if (o != caster && !o->fn_8014A2D8() && (!o->fn_8014A3C8() || !(o->fn_v26().unk0 & 0x20)) &&
            o->fn_8014A8A4(&seg, &hit) && hit.unk18 <= best) {
            found = true;
            best = hit.unk18;
            hit.unk3C = o;
        }
    }
    if (found) {
        Vec p(from.unk0 + (to.unk0 - from.unk0) * best, from.unk4 + (to.unk4 - from.unk4) * best,
              from.unk8 + (to.unk8 - from.unk8) * best);
        Class_80039DD0 b;
        b.fn_8017EA60(Vec(p.unk0 - 0.0, p.unk4 - 0.0f, p.unk8 - r));
        b.unk0.unk0 -= r;
        b.unk0.unk4 -= r;
        b.unk0.unk8 -= r;
        b.unkC.unk0 += r;
        b.unkC.unk4 += r;
        b.unkC.unk8 += r;
        fn_800F99D4_inline(this, s, b);
    }
}
