#line 2 "c:/ad/jack/src/elem/bent/unk_8017CF2C.cpp"
// The bounding box tree: Morton codes, insertion, moving leaves and the queries. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <math.h>

#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_8017CF2C_inl.h"

// Spreads the 8 bits of the index to every third bit
static const unsigned long lbl_80242F50[256] = {
    0x00000000, 0x00000001, 0x00000008, 0x00000009, 0x00000040, 0x00000041, 0x00000048, 0x00000049,
    0x00000200, 0x00000201, 0x00000208, 0x00000209, 0x00000240, 0x00000241, 0x00000248, 0x00000249,
    0x00001000, 0x00001001, 0x00001008, 0x00001009, 0x00001040, 0x00001041, 0x00001048, 0x00001049,
    0x00001200, 0x00001201, 0x00001208, 0x00001209, 0x00001240, 0x00001241, 0x00001248, 0x00001249,
    0x00008000, 0x00008001, 0x00008008, 0x00008009, 0x00008040, 0x00008041, 0x00008048, 0x00008049,
    0x00008200, 0x00008201, 0x00008208, 0x00008209, 0x00008240, 0x00008241, 0x00008248, 0x00008249,
    0x00009000, 0x00009001, 0x00009008, 0x00009009, 0x00009040, 0x00009041, 0x00009048, 0x00009049,
    0x00009200, 0x00009201, 0x00009208, 0x00009209, 0x00009240, 0x00009241, 0x00009248, 0x00009249,
    0x00040000, 0x00040001, 0x00040008, 0x00040009, 0x00040040, 0x00040041, 0x00040048, 0x00040049,
    0x00040200, 0x00040201, 0x00040208, 0x00040209, 0x00040240, 0x00040241, 0x00040248, 0x00040249,
    0x00041000, 0x00041001, 0x00041008, 0x00041009, 0x00041040, 0x00041041, 0x00041048, 0x00041049,
    0x00041200, 0x00041201, 0x00041208, 0x00041209, 0x00041240, 0x00041241, 0x00041248, 0x00041249,
    0x00048000, 0x00048001, 0x00048008, 0x00048009, 0x00048040, 0x00048041, 0x00048048, 0x00048049,
    0x00048200, 0x00048201, 0x00048208, 0x00048209, 0x00048240, 0x00048241, 0x00048248, 0x00048249,
    0x00049000, 0x00049001, 0x00049008, 0x00049009, 0x00049040, 0x00049041, 0x00049048, 0x00049049,
    0x00049200, 0x00049201, 0x00049208, 0x00049209, 0x00049240, 0x00049241, 0x00049248, 0x00049249,
    0x00200000, 0x00200001, 0x00200008, 0x00200009, 0x00200040, 0x00200041, 0x00200048, 0x00200049,
    0x00200200, 0x00200201, 0x00200208, 0x00200209, 0x00200240, 0x00200241, 0x00200248, 0x00200249,
    0x00201000, 0x00201001, 0x00201008, 0x00201009, 0x00201040, 0x00201041, 0x00201048, 0x00201049,
    0x00201200, 0x00201201, 0x00201208, 0x00201209, 0x00201240, 0x00201241, 0x00201248, 0x00201249,
    0x00208000, 0x00208001, 0x00208008, 0x00208009, 0x00208040, 0x00208041, 0x00208048, 0x00208049,
    0x00208200, 0x00208201, 0x00208208, 0x00208209, 0x00208240, 0x00208241, 0x00208248, 0x00208249,
    0x00209000, 0x00209001, 0x00209008, 0x00209009, 0x00209040, 0x00209041, 0x00209048, 0x00209049,
    0x00209200, 0x00209201, 0x00209208, 0x00209209, 0x00209240, 0x00209241, 0x00209248, 0x00209249,
    0x00240000, 0x00240001, 0x00240008, 0x00240009, 0x00240040, 0x00240041, 0x00240048, 0x00240049,
    0x00240200, 0x00240201, 0x00240208, 0x00240209, 0x00240240, 0x00240241, 0x00240248, 0x00240249,
    0x00241000, 0x00241001, 0x00241008, 0x00241009, 0x00241040, 0x00241041, 0x00241048, 0x00241049,
    0x00241200, 0x00241201, 0x00241208, 0x00241209, 0x00241240, 0x00241241, 0x00241248, 0x00241249,
    0x00248000, 0x00248001, 0x00248008, 0x00248009, 0x00248040, 0x00248041, 0x00248048, 0x00248049,
    0x00248200, 0x00248201, 0x00248208, 0x00248209, 0x00248240, 0x00248241, 0x00248248, 0x00248249,
    0x00249000, 0x00249001, 0x00249008, 0x00249009, 0x00249040, 0x00249041, 0x00249048, 0x00249049,
    0x00249200, 0x00249201, 0x00249208, 0x00249209, 0x00249240, 0x00249241, 0x00249248, 0x00249249,
};

Vec fn_8017CF2C(long long key)
{
    long long mx = 0x4924924924924924LL;
    long long my = 0x2492492492492492LL;
    long long mz = 0x1249249249249249LL;
    long long kx = key & mx;
    long long ky = key & my;
    long long kz = key & mz;
    unsigned long bit = 0x80000000;
    unsigned long long m = 0x7000000000000000LL;
    int x = 0;
    int y = 0;
    int z = 0;
    for (; m != 0; m >>= 3) {
        if (kx & m) {
            x += bit;
        }
        if (ky & m) {
            y += bit;
        }
        if (kz & m) {
            z += bit;
        }
        bit >>= 1;
    }
    return Vec(x * (1.0f / 262144.0f), y * (1.0f / 262144.0f), z * (1.0f / 262144.0f));
}

static inline int fn_8017D084_inline5(const float& v)
{
    return (int)floor(v * 128.0f);
}

void Class_8017D084::fn_8017D084()
{
    const Vec& c = unk0.fn_80180A04();
    int x = fn_8017D084_inline5(c.unk0);
    int y = fn_8017D084_inline5(c.unk4);
    int z = fn_8017D084_inline5(c.unk8);
    // the bits of each axis, spread out to every third bit
    unsigned long long mx = (unsigned long long)lbl_80242F50[x & 0xFF] << 2 |
                            (unsigned long long)lbl_80242F50[(x >> 8) & 0xFF] << 26 |
                            (unsigned long long)lbl_80242F50[(x >> 16) & 0xFF] << 50;
    unsigned long long my = (unsigned long long)lbl_80242F50[y & 0xFF] << 1 |
                            (unsigned long long)lbl_80242F50[(y >> 8) & 0xFF] << 25 |
                            (unsigned long long)lbl_80242F50[(y >> 16) & 0xFF] << 49;
    unsigned long long mz = (unsigned long long)lbl_80242F50[z & 0xFF] |
                            (unsigned long long)lbl_80242F50[(z >> 8) & 0xFF] << 24 |
                            (unsigned long long)lbl_80242F50[(z >> 16) & 0xFF] << 48;
    unk18 = mx | my | mz | 0x8000000000000000LL;
}

// The distance between two keys: the higher the first differing bit, the farther
static inline unsigned long long fn_8017D268_inline(const Class_8017D084* a, const Class_8017D084* b)
{
    return (a->unk18 ^ b->unk18) & 0x7FFFFFFFFFFFFFFFLL;
}

void Class_8017D3F8::fn_8017D268(Class_8017DEF8* leaf)
{
    leaf->unk24 = this;
    if (leaf->unk0.fn_80039DD0_inline()) {
        leaf->unk20 = 0;
        return;
    }
    leaf->fn_8017D084();
    Class_8017D084* n = unk0;
    for (;;) {
        if (n->fn_8017D084_inline()) {
            fn_8017E258(n, leaf, &leaf->unk28);
            return;
        }
        Class_8017D084_Node* in = (Class_8017D084_Node*)n;
        const unsigned long long da = fn_8017D268_inline(leaf, in->unk28[0]);
        const unsigned long long db = fn_8017D268_inline(leaf, in->unk28[1]);
        if ((da & db) > (da ^ db)) {
            // As far from both children: joins here
            fn_8017E258(n, leaf, &leaf->unk28);
            return;
        }
        n = da > db ? in->unk28[1] : in->unk28[0];
    }
}

Class_8017D3F8::Class_8017D3F8()
{
    // NON-MATCHING: the code matches, but it is small enough to be inlinable (62 RTL insns, the limit
    // is 72), so it is deferred to the end of the file; the original's is not
    unk8.unk20 = 0;
    unk0 = &unk8;
    unk8.unk0.fn_80039DD0();
    unk8.unk18 = 0x8765432112345678LL;
}

void Class_8017D3F8::fn_8017D49C(const Class_80039DD0& q, Class_8017D3F8_Vec& out, Class_8017D084* n)
{
    while (!n->fn_8017D084_inline()) {
        Class_8017D084_Node* in = (Class_8017D084_Node*)n;
        Class_8017D084* b = in->unk28[1];
        Class_8017D084* a = in->unk28[0];
        if (q.fn_8017E8C0(b->fn_8017D084_inline4())) {
            if (q.fn_8017E8C0(a->fn_8017D084_inline4())) {
                fn_8017D49C(q, out, a);
            }
            n = b;
        } else {
            if (!q.fn_8017E8C0(a->fn_8017D084_inline4())) {
                return;
            }
            n = a;
        }
    }
    if (n != &unk8) {
        out.fn_80191A44_inline6(static_cast<Class_8017DEF8*>(n));
    }
}

void Class_8017D3F8::fn_8017D608(const Class_8017FBE4& q, Class_8017D3F8_Vec& out, Class_8017D084* n)
{
    while (!n->fn_8017D084_inline()) {
        Class_8017D084_Node* in = (Class_8017D084_Node*)n;
        Class_8017D084* b = in->unk28[1];
        Class_8017D084* a = in->unk28[0];
        if (q.fn_8017FBE4(b->fn_8017D084_inline4())) {
            if (q.fn_8017FBE4(a->fn_8017D084_inline4())) {
                fn_8017D608(q, out, a);
            }
            n = b;
        } else {
            if (!q.fn_8017FBE4(a->fn_8017D084_inline4())) {
                return;
            }
            n = a;
        }
    }
    if (n != &unk8) {
        out.fn_80191A44_inline6(static_cast<Class_8017DEF8*>(n));
    }
}

void Class_8017D3F8::fn_8017D774(const Struct_8018227C_Planes* q, Class_8017D3F8_Vec& out, Class_8017D084* n)
{
    while (!n->fn_8017D084_inline()) {
        Class_8017D084_Node* in = (Class_8017D084_Node*)n;
        Class_8017D084* b = in->unk28[1];
        Class_8017D084* a = in->unk28[0];
        if (fn_8018227C(q, (const Struct_8018227C_Box*)&b->fn_8017D084_inline4())) {
            if (fn_8018227C(q, (const Struct_8018227C_Box*)&a->fn_8017D084_inline4())) {
                fn_8017D774(q, out, a);
            }
            n = b;
        } else {
            if (!fn_8018227C(q, (const Struct_8018227C_Box*)&a->fn_8017D084_inline4())) {
                return;
            }
            n = a;
        }
    }
    if (n != &unk8) {
        out.fn_80191A44_inline6(static_cast<Class_8017DEF8*>(n));
    }
}

unsigned long Class_8017D3F8::fn_8017D8E0(const Class_80039DD0& q, Class_8017D3F8_Vec& out)
{
    out.fn_80191A44_inline5();
    if (q.fn_8017E8C0(fn_8017D3F8_inline()->fn_8017D084_inline4())) {
        fn_8017D49C(q, out, fn_8017D3F8_inline());
    }
    return out.fn_80191A44_inline();
}

unsigned long Class_8017D3F8::fn_8017D9C0(const Class_8017FBE4& q, Class_8017D3F8_Vec& out)
{
    out.fn_80191A44_inline5();
    if (q.fn_8017FBE4(fn_8017D3F8_inline()->fn_8017D084_inline4())) {
        fn_8017D608(q, out, fn_8017D3F8_inline());
    }
    return out.fn_80191A44_inline();
}

unsigned long Class_8017D3F8::fn_8017DAA0(const Struct_8018227C_Planes* q, Class_8017D3F8_Vec& out)
{
    out.fn_80191A44_inline5();
    if (fn_8018227C(q, (const Struct_8018227C_Box*)&fn_8017D3F8_inline()->fn_8017D084_inline4())) {
        fn_8017D774(q, out, fn_8017D3F8_inline());
    }
    return out.fn_80191A44_inline();
}

// The overlapping leaf pairs between two subtrees
void Class_8017D3F8::fn_8017DB80(Class_8017D3F8_Vec& out, Class_8017D084* a, Class_8017D084* b)
{
    if (!a->unk0.fn_8017E8C0(b->unk0)) {
        return;
    }
    if (a->fn_8017D084_inline()) {
        if (b->fn_8017D084_inline()) {
            out.fn_80191A44_inline6(static_cast<Class_8017DEF8*>(a));
            out.fn_80191A44_inline6(static_cast<Class_8017DEF8*>(b));
        } else {
            fn_8017DB80(out, a, ((Class_8017D084_Node*)b)->unk28[0]);
            fn_8017DB80(out, a, ((Class_8017D084_Node*)b)->unk28[1]);
        }
    } else if (b->fn_8017D084_inline()) {
        fn_8017DB80(out, ((Class_8017D084_Node*)a)->unk28[0], b);
        fn_8017DB80(out, ((Class_8017D084_Node*)a)->unk28[1], b);
    } else {
        fn_8017DB80(out, ((Class_8017D084_Node*)a)->unk28[0], ((Class_8017D084_Node*)b)->unk28[0]);
        fn_8017DB80(out, ((Class_8017D084_Node*)a)->unk28[0], ((Class_8017D084_Node*)b)->unk28[1]);
        fn_8017DB80(out, ((Class_8017D084_Node*)a)->unk28[1], ((Class_8017D084_Node*)b)->unk28[0]);
        fn_8017DB80(out, ((Class_8017D084_Node*)a)->unk28[1], ((Class_8017D084_Node*)b)->unk28[1]);
    }
}

// All overlapping leaf pairs
unsigned long Class_8017D3F8::fn_8017DE00(Class_8017D3F8_Vec& out)
{
    out.fn_80191A44_inline5();
    Class_8017D084* root = unk0;
    if (!root->fn_8017D084_inline()) {
        Class_8017D084_Node* in = (Class_8017D084_Node*)root;
        fn_8017E528(out, in->unk28[0]);
        fn_8017E528(out, in->unk28[1]);
        fn_8017DB80(out, in->unk28[0], in->unk28[1]);
    }
    return out.fn_80191A44_inline();
}

void Class_8017DEF8::fn_8017DEF8(const Class_80039DD0& box)
{
    if (unk0 == box) {
        return;
    }
    if (unk24 == 0) {
        unk0 = box;
        return;
    }
    if (!box.fn_80039DD0_inline() && !unk0.fn_80039DD0_inline()) {
        // Still around its key: only the bounds above it change
        Vec c = fn_8017CF2C(unk18);
        if (box.fn_8017E7B0(c)) {
            unk0 = box;
            unk24->fn_8017E484(unk20);
            return;
        }
    }
    Class_8017D3F8* tree = unk24;
    tree->fn_8017E354(this);
    unk0 = box;
    tree->fn_8017D268(this);
}
