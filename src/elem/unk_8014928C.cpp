#line 2 "c:/ad/jack/src/elem/unk_8014928C.cpp"
// Simulated objects: a leaf of the sim's bounding box tree with a timer task, a position and the
// cell it is in, and default virtual functions for the collision queries. Also the queries over
// the tree (box, sphere, sweep, contacts), the sim's tree and a renderable object. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <algorithm>
#include "elem/unk_80149CAC.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_80132524.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

extern "C" void PSMTX44Identity(float m[4][4]);
Struct_800FB90C fn_801433D4(Class_80142760* sim, Struct_80132914_Zone* zone);  // a cell's id
extern Struct_800FB90C lbl_803C0364;  // no cell

// What fn_8014A904 gives
struct Struct_8014A904 {
    Vec unk0;   // position
    Quat unkC;  // rotation
    int unk1C;
    int unk20;
};

// A sweep (for fn_8014A8A4)
struct Struct_80149624 {
    Class_80149CAC* unk0;  // what moves
    float unk4;
    float unk8;  // radius
    float unkC;  // height
    float unk10;
    float unk14;
    unsigned long unk18;  // mask
    Vec unk1C;  // from
    Vec unk28;  // to
    Vec unk34;  // from, scaled
    Vec unk40;  // to, scaled
};

// A hit
struct Struct_80149624_Hit {
    char unk0[0x18];
    float unk18;  // when
    char unk1C[0x20];
    Class_80149CAC* unk3C;  // what was hit
    char unk40[0xC];
};

// A contact
struct Struct_80149A1C {
    unsigned long unk0;  // flags
    Vec unk4;  // push
    int unk10;
};

struct Struct_80149A1C_Hit {
    char unk0[0x18];
    float unk18;  // depth
    char unk1C[0x4];
    Struct_80149A1C unk20;
};

struct Struct_80149A1C_Event {
    int unk0;
    Class_80149CAC* unk4;
    Vec unk8;
    Struct_80149A1C* unk14;
};

// The sim's tree
class Class_8014A46C : public Class_8017D3F8 {
public:
    Class_8014A46C() : unk60(10000.0f), unk64(1000.0f) {}
    void fn_8014A9A0(float a, float b)
    {
        unk64 = b;
        unk60 = a * a;
    }

    float unk60;
    float unk64;
};

// A simulated object that is drawn (its renderable at 0x90)
class Class_8014A6C8 : public Class_80149CAC, public Class_80133938 {
public:
    virtual ~Class_8014A6C8();
    virtual void fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell);
    virtual const Class_80039DD0* fn_v19() { return (const Class_80039DD0*)Struct_80149CAC::unk0; }
};

unsigned long fn_8014928C(Class_8017D3F8* tree, const Class_80039DD0& box, Class_8017D3F8_Vec& out)
{
    // NON-MATCHING: first draft
    out.fn_80191A44_inline5();
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    tree->fn_8017D8E0(box, out);
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    return out.fn_80191A44_inline();
}

unsigned long fn_80149394(Class_8017D3F8* tree, const Class_8017FBE4& q, Class_8017D3F8_Vec& out)
{
    // NON-MATCHING: first draft
    out.fn_80191A44_inline5();
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    tree->fn_8017D9C0(q, out);
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    return out.fn_80191A44_inline();
}

unsigned long fn_8014949C(float r, Class_8017D3F8* tree, const Vec& p, Class_8017D3F8_Vec& out)
{
    // NON-MATCHING: first draft
    Class_80039DD0 box(Vec(p.unk0 - r, p.unk4 - r, p.unk8 - r), Vec(p.unk0 + r, p.unk4 + r, p.unk8 + r));
    out.fn_80191A44_inline5();
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    tree->fn_8017D8E0(box, out);
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    return out.fn_80191A44_inline();
}

static int fn_80149EE0(float r, float h, Class_8017D3F8* tree, const Vec& from, const Vec& to)
{
    return 0;
}

int fn_80149624(float t, float r, float h, Class_8017D3F8* tree, Class_80149CAC* self, const Vec& from,
                const Vec& to, unsigned long mask, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: first draft
    Class_8017D3F8_Vec found(0);
    Class_80039DD0 box;
    float m[4][4];
    PSMTX44Identity(m);
    if (!fn_80149EE0(r, h, tree, from, to)) {
        box.fn_8017EA60(from);
        box.fn_8017EA60(to);
        box.unk0.unk0 -= r;
        box.unk0.unk4 -= r;
        box.unk0.unk8 -= h;
        box.unkC.unk0 += r;
        box.unkC.unk4 += r;
        box.unkC.unk8 += h;
        fn_8014928C(tree, box, found);
    } else {
        Class_8017FBE4 q;
        q.fn_8017F14C(from, to, r, h);
        *(Class_8017FBE4*)m = q;
        fn_80149394(tree, *(Class_8017FBE4*)m, found);
    }
    if (!found.fn_80191A44_inline()) {
        return 0;
    }
    Struct_80149624 s;
    s.unk0 = self;
    s.unk4 = t;
    s.unk8 = r;
    s.unkC = h;
    if (r == 0.0f || h == 0.0f) {
        s.unk14 = 1.0f;
        s.unk10 = 1.0f;
    } else {
        s.unk14 = r / h;
        s.unk10 = h / r;
    }
    s.unk18 = mask;
    s.unk1C = from;
    s.unk28 = to;
    s.unk34 = Vec(from.unk0, from.unk4, from.unk8 * s.unk14);
    s.unk40 = Vec(to.unk0, to.unk4, to.unk8 * s.unk14);
    int ret = 0;
    float best = 1.0f;
    for (unsigned long i = 0; i < found.fn_80191A44_inline(); i++) {
        Class_80149CAC* o = (Class_80149CAC*)found.fn_80191A44_inline2()[i];
        Struct_80149624_Hit h2;
        if (o != self && o->fn_8014A8A4(&s, &h2) && h2.unk18 <= best) {
            *hit = h2;
            ret = 1;
            best = h2.unk18;
            hit->unk3C = o;
        }
    }
    return ret;
}

void fn_80149A1C(Class_8017D3F8* tree, const Vec& p, Class_80149CAC* self, Struct_80149A1C* out, float* depth,
                 int notify)
{
    // NON-MATCHING: first draft
    out->unk10 = 0;
    out->unk0 = 0x8000;
    out->unk4 = Vec(0.0f, 0.0f, 0.0f);
    float d = -50.0f;
    Class_8017D3F8_Vec found(0);
    Class_80039DD0 box(p, p);
    fn_8014928C(tree, box, found);
    for (unsigned long i = 0; i < found.fn_80191A44_inline(); i++) {
        Class_80149CAC* o = (Class_80149CAC*)found.fn_80191A44_inline2()[i];
        if (o != self) {
            Struct_80149A1C_Hit h;
            h.unk20.unk4 = Vec(0.0f, 0.0f, 0.0f);
            h.unk20.unk0 = 0x8000;
            h.unk20.unk10 = 0;
            if (o->fn_8014A8B4((int)self, (void*)&p, 0x20, &h)) {
                if (notify) {
                    Struct_80149A1C_Event e;
                    e.unk8 = p;
                    e.unk0 = 2;
                    e.unk4 = self;
                    e.unk14 = &h.unk20;
                    o->fn_8014A464(&e);
                }
                out->unk0 |= h.unk20.unk0;
                out->unk4.unk0 += h.unk20.unk4.unk0;
                out->unk4.unk4 += h.unk20.unk4.unk4;
                out->unk4.unk8 += h.unk20.unk4.unk8;
                if (h.unk20.unk10) {
                    out->unk10 = h.unk20.unk10;
                }
                if ((h.unk20.unk0 & 0x100) && d < h.unk18) {
                    d = h.unk18;
                }
            }
        }
    }
    if (depth) {
        *depth = d;
    }
}

Class_80149CAC::Class_80149CAC() : Class_80191558(lbl_803C020C->scheduler, 0)
{
    // NON-MATCHING: first draft
    unk78 = 0;
    unk7C = Vec(0.0f, 0.0f, 0.0f);
    unk88 = 0x4000000;
    unk8C = 0;
    ((Class_8017D3F8*)lbl_803C020C->things)->fn_8017D268((Class_8017DEF8*)this);
}

void Class_80149CAC::fn_80149D58()
{
    // NON-MATCHING: first draft
    std::vector<void*>& v = lbl_803C020C->unkE8;
    void* p = this;
    if (std::find(v.begin(), v.end(), p) == v.end()) {
        v.push_back(this);
    }
}

void Class_80149CAC::fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell)
{
}

unsigned long fn_8014A2D0(Class_80149CAC* o)
{
    return o->unk88;
}

int Class_80149CAC::fn_8014A2D8()
{
    return 0;
}

const Vec& fn_8014A2E0(Class_80149CAC* o)
{
    return o->unk7C;
}

Struct_80132914_Zone* fn_8014A2E8(Class_80149CAC* o)
{
    return o->unk78;
}

Vec Class_80149CAC::fn_8014A2F0() const
{
    // NON-MATCHING: first draft
    const Class_80039DD0& b = *(const Class_80039DD0*)this;
    return Vec((b.unk0.unk0 + b.unkC.unk0) * 0.5f, (b.unk0.unk4 + b.unkC.unk4) * 0.5f,
               (b.unk0.unk8 + b.unkC.unk8) * 0.5f);
}

Quat Class_80149CAC::fn_8014A354() const
{
    return Quat(0.0f, 0.0f, 0.0f, 1.0f);
}

Vec Class_80149CAC::fn_8014A37C() const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

Vec Class_80149CAC::fn_8014A398(const Vec& p) const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

int Class_80149CAC::fn_8014A3B4()
{
    return 0;
}

float Class_80149CAC::fn_8014A3BC()
{
    return 0.0f;
}

int Class_80149CAC::fn_8014A3C8()
{
    return 0;
}

void Class_80149CAC::fn_801916B8()
{
}

int Class_80149CAC::fn_8014A3D4()
{
    return 0;
}

unsigned long fn_8014A3DC(Class_80149CAC* o, unsigned long flags)
{
    flags &= ~o->unk88;
    o->fn_8014A8FC(o->unk88 | flags);
    return flags;
}

void fn_8014A414(Class_80149CAC* o, unsigned long flags)
{
    o->fn_8014A8FC(o->unk88 & ~flags);
}

void fn_8014A43C(Class_80149CAC* o, unsigned short flags)
{
    o->unk8C |= flags;
}

void fn_8014A44C(Class_80149CAC* o, unsigned short flags)
{
    o->unk8C &= ~flags;
}

unsigned short fn_8014A45C(Class_80149CAC* o)
{
    return o->unk8C;
}

void Class_80149CAC::fn_8014A464(const void* e)
{
}

Class_80149CAC::~Class_80149CAC()
{
    // NON-MATCHING: first draft
    fn_80191644(0);
    if (((Class_8017DEF8*)this)->unk24) {
        ((Class_8017D3F8*)lbl_803C020C->things)->fn_8017E354((Class_8017DEF8*)this);
    }
    fn_8014A67C(0);
}

void fn_8014A548(Class_80149CAC* o, Struct_80132914_Zone* cell, const Vec& from, const Vec& to)
{
    // NON-MATCHING: first draft
    Struct_80132914_Zone* z;
    if (!cell) {
        z = 0;
    } else {
        z = cell->fn_800FBC50(from, to);
    }
    o->fn_8014A67C(z);
    o->unk7C = to;
}

void fn_8014A5B8(Class_80149CAC* o, const Vec& to)
{
    // NON-MATCHING: first draft
    Struct_80132914_Zone* z;
    if (!o->unk78) {
        z = 0;
    } else {
        z = o->unk78->fn_800FBC50(o->unk7C, to);
    }
    o->fn_8014A67C(z);
    o->unk7C = to;
}

void fn_8014A62C(Class_80149CAC* o, const Vec& p, Struct_80132914_Zone* cell)
{
    o->fn_8014A67C(cell);
    o->unk7C = p;
}

void Class_80149CAC::fn_8014A67C(Struct_80132914_Zone* cell)
{
    Struct_80132914_Zone* old = unk78;
    if (old != cell) {
        unk78 = cell;
        fn_8014A2CC(old, cell);
    }
}

void Class_8014A6C8::fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell)
{
    // NON-MATCHING: first draft
    Class_800FB764* graph = (Class_800FB764*)lbl_803C020C->renderer->unk60;
    if (old) {
        Struct_800FB90C id = fn_801433D4(lbl_803C020C, old);
        graph->fn_800FB868(this, &id);
    }
    if (cell) {
        Struct_800FB90C id = fn_801433D4(lbl_803C020C, cell);
        graph->fn_800FB7C0(this, &id);
    }
}

Class_8014A6C8::~Class_8014A6C8()
{
    // NON-MATCHING: first draft
    fn_8014A67C(0);
}

Struct_800FB90C fn_8014A850(Class_80149CAC* o)
{
    // NON-MATCHING: first draft
    Struct_800FB90C id;
    if (!o->unk78) {
        id = lbl_803C0364;
    } else {
        id = fn_801433D4(lbl_803C020C, o->unk78);
    }
    return id;
}

int Class_80149CAC::fn_8014A8A4(const void* seg, void* hit)
{
    return 0;
}

int Class_80149CAC::fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out)
{
    return 0;
}

int Class_80149CAC::fn_8014A8B4(int a, void* b, int c, void* d)
{
    return 0;
}

Vec Class_80149CAC::fn_8014A8BC(const Vec& p) const
{
    return p;
}

Vec Class_80149CAC::fn_8014A8DC(const Vec& p) const
{
    return p;
}

void Class_80149CAC::fn_8014A8FC(unsigned long flags)
{
    unk88 = flags;
}

void Class_80149CAC::fn_8014A904(Struct_8014A904* out)
{
    // NON-MATCHING: first draft
    out->unk0 = unk7C;
    out->unkC = fn_8014A354();
    out->unk1C = 0;
    out->unk20 = 0;
}

void fn_8014A99C()
{
}

#include "elem/unk_static48.h"
