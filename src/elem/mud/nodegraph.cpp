#pragma implementation "nodegraph.h"
#line 2 "c:/ad/jack/src/elem/mud/nodegraph.cpp"
// The node graph: the registry of node types, creating a graph's nodes from its resource, saving
// and loading their state, and the update that runs the dirty nodes and pushes their outputs
// along the links (through curves). Also the base node's defaults and accessors. The names that
// are known come from asserts and profiler scopes; all others are placeholders (see CLAUDE.md).
#include <new>
#include <map>
#include <vector>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include "elem/bent/debug.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

// What a node's init gets
struct Struct_80110F74 {
    Struct_80110F74(int a, std::map<int, int>* m, const Class_80107BB0_Vec4& cells, Class_80111804* alloc)
        : unk0(a), unk4(m), unk8(cells), unk14(alloc)
    {
    }

    int unk0;
    std::map<int, int>* unk4;  // the graph's (only in the first pass)
    Class_80107BB0_Vec4 unk8;  // the cells
    Class_80111804* unk14;
};

// A link from a node's attribute to another's (in the resource)
struct Struct_8010F93C_Link {
    float unk0;  // scale before the curve
    int unk4;    // the curve (self-relative, 1 for none)
    float unk8;  // scale after it
    unsigned char unkC;  // the source attribute, or 0xFF
    unsigned char unkD;  // the destination attribute
    short unkE;
    unsigned short unk10;  // the source node
    unsigned short unk12;  // the destination node
    int unk14;  // the next input (self-relative, 1 for none)
};

// An attribute of a node type (twig)
struct Struct_80171D04 {
    int unk0;
    const char* unk4;  // name
    unsigned long unk8;  // flags: 0x100 saved
};

// The registry's key
struct Struct_8010E6A4_Key {
    Struct_8010E6A4_Key(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }
    Struct_8010E6A4_Key(const Struct_8010E6A4_Key& o)
    {
        if (o.unk0) {
            fn_80191BC0(unk0, o.unk0, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[0x104];
};

inline bool operator<(const Struct_8010E6A4_Key& a, const Struct_8010E6A4_Key& b)
{
    return 0 > strcmp(a.unk0, b.unk0);
}

typedef Class_80110DEC* (*Func_8010E6A4)(const Struct_80110DEC_Type* def, Class_80111804* alloc);

// A registered node type
struct Struct_8010E6A4 {
    void* unk0;  // its type (twig)
    Func_8010E6A4 unk4;  // creates a node
};

void* fn_801708C0(const char* name);  // a type by name
// A node type (elem/unk_801708C0.cpp)
class Class_80170984 {
public:
    const Struct_80171D04* fn_80171D04(int attr) const;  // an attribute
};
float fn_8016EB18(const void* curve, float x, int* hint);  // evaluates a curve

static std::map<Struct_8010E6A4_Key, Struct_8010E6A4> lbl_8035AA5C;
static int lbl_803BF03C = 500;  // the most graphs there can be
static int lbl_803BF040 = 0;    // number of graphs

static inline const char* fn_8010E6A4_rel(const void* p)
{
    return (*(const int*)p) + ((const char*)p);
}

// A self-relative pointer that can be null (1). Going through the plain accessor keeps both arms
// of the test: the arm is two insns (the inline's result, then the copy), which jump.c's
// conditional-set rewrite doesn't take.
static inline const char* fn_8010E6A4_rel1(const void* p)
{
    return *(const int*)p == 1 ? 0 : fn_8010E6A4_rel(p);
}

// Reads from a cursor
static inline void fn_8010E6A4_read(Struct_8010EB24& in, void* dst, unsigned long size)
{
    unsigned long n = size;
    if (n > (unsigned long)(in.unk4 - in.unk0)) {
        n = in.unk4 - in.unk0;
    }
    char* d = (char*)dst;
    const char* e = in.unk0 + n;
    while (in.unk0 < e) {
        *d++ = *in.unk0++;
    }
}

template <class T>
T* fn_80111804(Class_80111804* a, int n)
{
    return (T*)a->fn_v01(n * sizeof(T));
}

template <class T>
void fn_801118E4(Class_80111804* a, T* p)
{
    if (p) {
        p->~T();
        a->fn_v03(p);
    }
}

// Registers a node type
void fn_8010E6A4(const char* name, Func_8010E6A4 create)
{
    Struct_8010E6A4 e;
    e.unk0 = fn_801708C0(name);
    e.unk4 = create;
    lbl_8035AA5C[Struct_8010E6A4_Key(name)] = e;
}

Class_80110DEC* createNode(const Struct_80110DEC_Type* def, Class_8011127C* graph)
{
#line 182
    ELEM_SCOPE();
    std::map<Struct_8010E6A4_Key, Struct_8010E6A4>::iterator it =
        lbl_8035AA5C.find(Struct_8010E6A4_Key(fn_8010E6A4_rel(&def->unk0)));
    if (it == lbl_8035AA5C.end()) {
        return 0;
    }
    Struct_8010E6A4& e = (*it).second;
    Class_80110DEC* n = e.unk4(def, graph->unk44);
    if (!n) {
        return 0;
    }
    n->unk10 = e.unk0;
    n->unk14 = (Struct_80110DEC_Type*)def;
    n->unk0 = graph;
    return n;
}

void Class_80110DEC::fn_8010E930(std::vector<char>& out)
{
    const char* sa = fn_8010E6A4_rel1(&unk14->unkC);
    unsigned named = sa ? *(const unsigned short*)(sa + 8) : 0;
    int n = unk14->unk14;
    int first = n - named;
    for (int i = 0; i < n; i++) {
        if (i >= first || (((const Class_80170984*)unk10)->fn_80171D04(i)->unk8 & 0x100)) {
            out.insert(out.end(), (char*)&unk8[i], (char*)(&unk8[i] + 1));
        }
    }
}

int Class_80110DEC::fn_8010EB24(Struct_8010EB24& in)
{
    const char* sa = fn_8010E6A4_rel1(&unk14->unkC);
    unsigned named = sa ? *(const unsigned short*)(8 + sa) : 0;
    int n = unk14->unk14;
    int first = n - named;
    for (int i = 0; i < n; i++) {
        if (i >= first || (((const Class_80170984*)unk10)->fn_80171D04(i)->unk8 & 0x100)) {
            float v = 0.0f;
            fn_8010E6A4_read(in, &v, sizeof(v));
            fn_80110D9C(i, v);
        }
    }
    return 1;
}

const char* Class_80110DEC::fn_8010EC44(const char* name)
{
    // NON-MATCHING: register allocation differs near the call to strcmp.
    const char* sa = fn_8010E6A4_rel1(&unk14->unkC);
    if (sa) {
        const int* pairs = (const int*)fn_8010E6A4_rel1(sa + 4);
        int lo = 0;
        int hi = *(const unsigned short*)(sa + 10);
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            int c = strcmp(name, fn_8010E6A4_rel(pairs + mid * 2));
            if (c == 0) {
                return fn_8010E6A4_rel(pairs + mid * 2 + 1);
            }
            if (c < 0) {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        }
    }
    return 0;
}

Class_8011127C::~Class_8011127C()
{
    lbl_803BF040--;
    fn_8010F35C();
}

int Class_8011127C::init(const Struct_8011127C_Def* def, Struct_8010EB24* state, const Class_80107BB0_Vec4& cells,
                         int a, Class_80111804* alloc)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 165 of 359 instructions differ
    // (ours has 7 fewer), starting before the call to __14Class_80181E2CPCciT1.
#line 338
    ELEM_SCOPE();
    if (lbl_803BF040 > lbl_803BF03C) {
        return 0;
    }
    unk30 = def;
    unk44 = alloc;
    int n = def->unk0;
    unk1C = fn_80111804<Class_80110DEC*>(alloc, n);
    if (!unk1C) {
        return 0;
    }
    int words = (n + 31) >> 5;
    unk20 = unk1C;
    unk3C = fn_80111804<unsigned long>(unk44, words);
    if (!unk3C) {
        return 0;
    }
    memset(unk3C, 0xFF, words << 2);
    const int* types = (const int*)fn_8010E6A4_rel(&unk30->unk4);
    int total = 0;
    int i;
    for (i = 0; i < n; i++) {
        total += ((const Struct_80110DEC_Type*)fn_8010E6A4_rel(types + i))->unk14;
    }
    unk40 = fn_80111804<float>(unk44, total);
    if (!unk40) {
        return 0;
    }
    int k = 0;
    for (i = 0; i < n; i++) {
        const Struct_80110DEC_Type* t =
            (const Struct_80110DEC_Type*)fn_8010E6A4_rel((const int*)fn_8010E6A4_rel(&unk30->unk4) + i);
        Class_80110DEC* node = createNode(t, this);
        if (!node) {
            return 0;
        }
        node->unk4 = i;
        node->unk8 = unk40 + k;
        node->fn_80110EA8((const float*)fn_8010E6A4_rel1(&node->unk14->unk8), node->unk14->unk14);
        *unk20++ = node;
        k += t->unk14;
    }
    if (state) {
        fn_8010F7CC(*state);
    }
    unk28 = unk30->unk14;
    if (unk28) {
        unk2C = fn_80111804<Struct_8011127C_Name>(unk44, unk28);
        if (!unk2C) {
            return 0;
        }
        memset(unk2C, 0, unk28 << 3);
        for (i = 0; i < unk28; i++) {
            const int* e = (const int*)fn_8010E6A4_rel(&unk30->unk18) + i * 2;
            unk2C[i].unk0 = fn_8010E6A4_rel(e + 1);
            if (!unk2C[i].unk0) {
                return 0;
            }
            unk2C[i].unk4 = unk1C[e[0]];
        }
    }
    Struct_80110F74 ctx(a, &unk48, cells, unk44);
    for (i = 0; i < n; i++) {
        if (!unk1C[i]->fn_80110F74(&ctx)) {
            return 0;
        }
    }
    ctx.unk4 = 0;
    for (i = 0; i < n; i++) {
        if (!unk1C[i]->fn_80110F7C(&ctx)) {
            return 0;
        }
    }
    unk34 = 0;
    if (fn_80191558_inline()) {
        fn_801913F8();
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    unk24 |= 8;
    return 1;
}

void Class_8011127C::fn_8010F35C()
{
    unk24 = 0;
    int n = fn_80111360();
    for (int i = 0; i < n; i++) {
        fn_801118E4(unk44, unk1C[i]);
    }
    if (unk40) {
        unk44->fn_v03(unk40);
        unk40 = 0;
    }
    if (unk1C) {
        unk44->fn_v03(unk1C);
        unk1C = 0;
        unk20 = 0;
    }
    if (unk3C) {
        unk44->fn_v03(unk3C);
        unk3C = 0;
    }
    if (unk2C) {
        unk44->fn_v03(unk2C);
        unk2C = 0;
    }
    unk28 = 0;
}

void Class_8011127C::fn_8010F48C(std::vector<char>& out)
{
    // NON-MATCHING: 11 of 208 instructions differ (ours has 1 fewer).
    int v = 2;
    out.insert(out.end(), (const char*)&v, (const char*)(&v + 1));
    int n = unk30->unkC;
    out.insert(out.end(), (const char*)&n, (const char*)(&n + 1));
    for (int i = 0; i < n; i++) {
        unk1C[((const int*)fn_8010E6A4_rel(&unk30->unk10))[i]]->fn_8010E930(out);
    }
}

// The saved nodes' indices: a count and their self-relative offset
struct Struct_8010F7CC_Ids {
    const int* fn_8010F7CC_inline() const { return (const int*)((const char*)&unk4 + unk4); }
    const int& operator[](int i) const { return fn_8010F7CC_inline()[i]; }

    int unk0;
    int unk4;
};

int Class_8011127C::fn_8010F7CC(Struct_8010EB24& in)
{
    int v = 0;
    fn_8010E6A4_read(in, &v, sizeof(v));
    if (2 != v) {
        return 0;
    }
    int n = 0;
    fn_8010E6A4_read(in, &n, sizeof(n));
    int count = n;
    if (count != ((const Struct_8010F7CC_Ids*)&unk30->unkC)->unk0) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        if (!unk1C[(*(const Struct_8010F7CC_Ids*)&unk30->unkC)[i]]->fn_8010EB24(in)) {
            return 0;
        }
    }
    return 1;
}

void Class_8011127C::updateNodegraph()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 92 of 161 instructions differ
    // (ours has 1 fewer), starting before the call to __14Class_80181E2CPCciT1.
#line 513
    ELEM_SCOPE();
    if (!(unk24 & 8) || unk34) {
        return;
    }
    unk34 = 1;
    unsigned long bits = 0;
    int n = fn_80111360();
    int i = 0;
    while (n > i) {
        if (!(i & 31)) {
            bits = unk3C[i >> 5];
            unk3C[i >> 5] = 0;
        }
        if (!bits) {
            i = (i & ~31) + 32;
            continue;
        }
        const unsigned int j = i++;
        unsigned long b = bits & 1;
        bits >>= 1;
        Class_80110DEC* node;
        if (b && (node = unk1C[j])->unkC) {
            unsigned long flags = node->unkC;
            node->unkC = 0;
            node->fn_v06(flags);
            const Struct_80110DEC_Type* t = node->unk14;
            int count = t->unk16;
            for (int k = 0; k < count; k++) {
                const Struct_8010F93C_Link* l = (const Struct_8010F93C_Link*)fn_8010E6A4_rel1(&t->unk10) + k;
                Class_80110DEC* dst = unk1C[l->unk12];
                if (l->unkC != 0xFF) {
                    float v = node->unk8[l->unkC] * l->unk0;
                    const void* curve = fn_8010E6A4_rel1(&l->unk4);
                    if (curve) {
                        int hint = -1;
                        v = fn_8016EB18(curve, v, &hint);
                    }
                    unsigned d = l->unkD;
                    v *= l->unk8;
                    if (dst->unk8[d] != v) {
                        dst->unk8[d] = v;
                        dst->fn_80110D58(d < 30 ? 1 << d : 0x80000000);
                    }
                } else {
                    dst->fn_80110D58(0x80000000);
                }
            }
            unsigned s = (j & 31) + 1;
            if (s < 32) {
                unsigned long more = unk3C[j >> 5] >> s;
                bits |= more;
                unk3C[j >> 5] ^= more << s;
            }
        }
    }
}

void Class_8011127C::fn_8010FBC0(unsigned long flags)
{
    unk24 &= ~flags;
    if (flags & 2) {
        fn_80191558_inline2(this);
    }
}

// The small functions, emitted after the static initializer (after the header's inlines)

Class_80110DEC::Class_80110DEC() : unk0(0), unk8(0), unkC(0xFFFFFFFF), unk10(0), unk14(0)
{
}

Class_80110DEC::~Class_80110DEC()
{
}

const char* Class_80110DEC::fn_80110E50()
{
    return fn_8010E6A4_rel(&unk14->unk4);
}

void Class_80110DEC::fn_80110E60()
{
    fn_80110EA8((const float*)fn_8010E6A4_rel1(&unk14->unk8), unk14->unk14);
}

void Class_80110DEC::fn_80110EA8(const float* values, int nValues)
{
#line 100
    ELEM_ASSERT_MSG(nValues==numAttributes(), "Attribute count mismatch.");
    memcpy(unk8, values, nValues * sizeof(float));
}

float* Class_80110DEC::fn_80110F38(int* n)
{
    if (n) {
        *n = numAttributes();
    }
    return unk8;
}

int Class_80110DEC::fn_80110F74(Struct_80110F74* ctx)
{
    return 1;
}

int Class_80110DEC::fn_80110F7C(Struct_80110F74* ctx)
{
    return 1;
}

// Whether a float is finite (its exponent isn't all ones)
static inline int fn_80110F84_inline(float f)
{
    return (*(int*)&f & 0x7F800000) - 0x7F800000 < 0;
}

int Class_80110DEC::fn_80110F84(int attr, float v)
{
    int ok = 0;
    if (attr >= 0 && attr < numAttributes() && fn_80110F84_inline(v)) {
        ok = 1;
    }
    if (!ok && attr >= 0) {
        numAttributes();  // in a debug message
    }
    return ok;
}

void Class_80110DEC::fn_80111008(int attr, float v)
{
    if (unk8[attr] == v) {
        return;
    }
    unk8[attr] = v;
    if ((unsigned)attr < 30) {
        fn_80110D58(1 << attr);
    } else {
        fn_80110D58(0x80000000);
    }
}

int Class_80110DEC::fn_801110B4(unsigned char attr)
{
    const Struct_80110DEC_Type* t = unk14;
    int n = t->unk16;
    for (int k = 0; k < n; k++) {
        if (((const Struct_8010F93C_Link*)fn_8010E6A4_rel1(&t->unk10))[k].unkC == attr) {
            return 1;
        }
    }
    return 0;
}

int Class_80110DEC::numAttributes() const
{
    return unk14->unk14;
}

int Class_80110DEC::fn_80111124(const char* name)
{
    const char* sa = fn_8010E6A4_rel1(&unk14->unkC);
    if (sa) {
        const int* names = (const int*)fn_8010E6A4_rel1(sa);
        for (int i = 0; i < (*(const unsigned short*)(sa + 8)); i++) {
            if (!strcmp(name, fn_8010E6A4_rel(names + i))) {
                return unk14->unk14 - *(const unsigned short*)(sa + 8) + i;
            }
        }
    }
    return -1;
}

const char* Class_80110DEC::fn_801111F0(int attr)
{
    const Struct_80110DEC_Type* t = unk14;
    int n = t->unk14;
    const char* sa = fn_8010E6A4_rel1(&t->unkC);
    int k;
    if (!(!sa || (k = attr + *(const unsigned short*)(sa + 8) - n) < 0)) {
        return fn_8010E6A4_rel((const int*)fn_8010E6A4_rel1(sa) + k);
    }
    return ((const Class_80170984*)unk10)->fn_80171D04(attr)->unk4;
}

Class_8011127C::Class_8011127C(Class_80192DE8* mgr, int priority)
    : Class_80191558(mgr, priority), unk1C(0), unk20(0), unk24(0), unk28(0), unk2C(0), unk30(0), unk34(0),
      unk3C(0), unk40(0), unk44(0)
{
    lbl_803BF040++;
}

void Class_8011127C::fn_801916B8()
{
    updateNodegraph();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

int Class_8011127C::fn_80111360() const
{
    return unk20 - unk1C;
}

Class_80110DEC* Class_8011127C::fn_80111374(int id)
{
    return unk1C[id];
}

Class_80110DEC* Class_8011127C::fn_80111384(int id)
{
    return unk1C[id];
}

void Class_8011127C::fn_80111394(const void* arg)
{
    int n = unk20 - unk1C;
    for (int i = 0; i < n; i++) {
        unk1C[i]->fn_801109C0(arg);
    }
}

const char* Class_8011127C::fn_80111410()
{
    const Struct_8011175C* dbg = getDebugGraph();
    return dbg ? fn_8010E6A4_rel(dbg) : "<unknown>";
}

Class_80110DEC* Class_8011127C::fn_8011144C(const char* name)
{
    Class_80110DEC** e = unk20;
    for (Class_80110DEC** p = unk1C; p != e; p++) {
        if (!strcmp((*p)->fn_80110E50(), name)) {
            return *p;
        }
    }
    return 0;
}

int Class_8011127C::fn_801114BC(const char* name)
{
    // One variable holds the node, then its value: the original returns the null node itself
    // (the lookup's 0) when there is none
    int r = (int)fn_8011144C(name);
    if (r) {
        r = ((Class_80110DEC*)r)->fn_801109C4();
    }
    return r;
}

Class_80110DEC* Class_8011127C::fn_80111554(const char* name)
{
    int n = unk20 - unk1C;
    for (int i = 0; i < n; i++) {
        Class_80110DEC* node = unk1C[i];
        if (strstr(node->fn_80110E50(), name)) {
            return node;
        }
    }
    return 0;
}

void Class_8011127C::fn_801115E0(unsigned long flags)
{
    unk24 |= flags;
    if ((flags & 2) && fn_80191558_inline()) {
        fn_801913F8();
    }
}

Class_80110DEC* Class_8011127C::fn_80111634(const char* name)
{
    for (int i = 0; i < unk28; i++) {
        if (!strcmp(name, unk2C[i].unk0)) {
            return unk2C[i].unk4;
        }
    }
    return 0;
}

Class_8011BA24* Class_8011127C::fn_801116B4(const char* name)
{
    for (Class_80110DEC** p = unk1C; p != unk20; p++) {
        Class_8011BA24* x = (*p)->fn_801109DC();
        if (x && (*p)->unk14->unk52 && !strcmp((*p)->fn_80110E50(), name)) {
            return x;
        }
    }
    return 0;
}

const Struct_8011175C* Class_8011127C::getDebugGraph()
{
    return (const Struct_8011175C*)fn_8010E6A4_rel1(&unk30->unk1C);
}

#include "elem/unk_static88.h"
