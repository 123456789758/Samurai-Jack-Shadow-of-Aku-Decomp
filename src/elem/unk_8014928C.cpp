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
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_80149624.h"
#include "jackmain/vecops.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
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


// A contact
struct Struct_80149A1C {
    Struct_80149A1C() : unk0(0x8000), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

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
    Struct_80149A1C_Event(int type, Class_80149CAC* by, const Vec& at, Struct_80149A1C* hit)
        : unk0(type), unk4(by), unk8(at), unk14(hit)
    {
    }

    int unk0;
    Class_80149CAC* unk4;
    Vec unk8;
    Struct_80149A1C* unk14;
};

// The sim's tree
class Class_8014A46C : public Class_8017D3F8 {
public:
    Class_8014A46C() {
        unk60 = 10000.0f;
        unk64 = 1000.0f;}
    void fn_8014A9A0(float a, float b)
    {
        unk64 = b;
        unk60 = a * a;
    }

    float unk60;
    float unk64;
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
    for (unsigned long i = 0; out.fn_80191A44_inline() > i; i++) {
    }
    tree->fn_8017D8E0(box, out);
    for (unsigned long i = 0; i < out.fn_80191A44_inline(); i++) {
    }
    return out.fn_80191A44_inline();
}

int fn_80149EE0(float r, float h, Class_8017D3F8* tree, const Vec& from, const Vec& to);  // a capsule query (always 0)

int fn_80149624(float t, float r, float h, Class_8017D3F8* tree, Class_80149CAC* self, const Vec& from,
                const Vec& to, unsigned long mask, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: first draft
    Class_8017D3F8_Vec found(0);
    Class_80039DD0 box;
    Class_8017FBE4 cap;
    PSMTX44Identity(cap.unk0.unk0);
    Struct_80149624 s;
    Struct_80149624_Hit h2;
    int kind = fn_80149EE0(r, h, tree, from, to);
    if (!kind) {
        box.fn_8017EA60(from);
        box.fn_8017EA60(to);
        box.fn_80039DD0_inline4(Vec(r, r, h));
        fn_8014928C(tree, box, found);
        h2.unk34 = kind;  // what the query used: the box
        h2.unk38 = (int)&box;
    } else {
        Class_8017FBE4 q;
        q.fn_8017F14C(from, to, r, h);
        cap = q;
        fn_80149394(tree, cap, found);
        h2.unk34 = 1;  // or the capsule
        h2.unk38 = (int)&cap;
    }
    if (!found.fn_80191A44_inline()) {
        return 0;
    }
    s.unk0 = self;
    s.unk4 = t;
    s.unk1C = from;
    s.unk28 = to;
    s.unk8 = r;
    s.unkC = h;
    if (r != 0.0f && h != 0.0f) {
        s.unk10 = h / r;
        s.unk14 = r / h;
    } else {
        s.unk10 = 1.0f;
        s.unk14 = 1.0f;
    }
    float best = 1.0f;
    s.unk18 = mask;
    s.unk34.unk0 = from.unk0;
    s.unk34.unk4 = from.unk4;
    s.unk34.unk8 = from.unk8 * s.unk14;
    s.unk40.unk0 = to.unk0;
    s.unk40.unk4 = to.unk4;
    s.unk40.unk8 = to.unk8 * s.unk14;
    int ret = 0;
    for (unsigned long i = 0; i < found.fn_80191A44_inline(); i++) {
        Class_80149CAC* o = (Class_80149CAC*)found.fn_80191A44_inline2()[i];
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
    *out = Struct_80149A1C();
    float d = -50.0f;
    Class_8017D3F8_Vec found(0);
    Class_80039DD0 box(p, p);
    fn_8014928C(tree, box, found);
    for (unsigned long i = 0; i < found.fn_80191A44_inline(); i++) {
        Class_80149CAC* o = (Class_80149CAC*)found.fn_80191A44_inline2()[i];
        if (o != self) {
            Struct_80149A1C_Hit h;
            if (o->fn_8014A8B4((int)self, (void*)&p, 0x20, &h)) {
                if (notify) {
                    o->fn_8014A464(&Struct_80149A1C_Event(2, self, p, &h.unk20));
                }
                out->unk0 |= h.unk20.unk0;
                out->unk4 += h.unk20.unk4;
                if (h.unk20.unk10) {
                    out->unk10 = h.unk20.unk10;
                }
                if ((h.unk20.unk0 & 0x100) && h.unk18 > d) {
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
    unk7C.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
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

// Whether the sweep should query the tree with a capsule instead of a box: never. The original
// stays in place among the large functions (its body must have been larger before optimization)
int fn_80149EE0(float r, float h, Class_8017D3F8* tree, const Vec& from, const Vec& to)
{
    // NON-MATCHING: ours is deferred to the end of the file
    Vec unused;  // the original's frame has room for one (0x10 bytes, never touched)
    return 0;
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
    return Vec((b.unkC.unk0 + b.unk0.unk0) * 0.5f, (b.unkC.unk4 + b.unk0.unk4) * 0.5f,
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

int Class_80149CAC::fn_8014A3D4(void* out)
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
    Struct_80132914_Zone* z;
    if (cell) {
        z = cell->fn_800FBC50(from, to);
    } else {
        z = 0;
    }
    o->fn_8014A67C(z);
    o->unk7C = to;
}

void fn_8014A5B8(Class_80149CAC* o, const Vec& to)
{
    // NON-MATCHING: first draft
    Struct_80132914_Zone* z;
    if (o->unk78) {
        z = o->unk78->fn_800FBC50(o->unk7C, to);
    } else {
        z = 0;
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
    if (o->unk78) {
        id = fn_801433D4(lbl_803C020C, o->unk78);
    } else {
        id = lbl_803C0364;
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
    out->unk20 = 0;
    out->unk1C = 0;
}

void fn_8014A99C(Class_8014A46C* l)  // updates it (jackmain/game.cpp passes the things; empty here)
{
}

#include "elem/unk_static48.h"
