#line 2 "c:/ad/jack/src/elem/mud/nodemenu.cpp"
// The node graph debug menus: a page per node (its type, attributes, inputs and outputs, plus
// pages that other files register per node type), the list of a graph's nodes as a tree of their
// transforms, and the list of the loaded dynamic (effect) graphs. The names that are known come
// from asserts; all others are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <hash_map>
#include <string.h>
#include "elem/mud/unk_8010A5D0.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/effectGraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/unk_8008D2AC.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

// A node type (twig): the base type first
struct Struct_80111B78 {
    Struct_80111B78* unk0;
};

// What getDebugGraph returns: the source file and the nodes in source order
struct Struct_8011175C {
    int unk0;  // the source file (self-relative)
    int unk4;  // number of nodes
    int unk8;  // their indices (u16s, self-relative)
};

// A link between two nodes' attributes
struct Struct_80111DB8_Link {
    char unk0[0x4];
    int unk4;  // the curve (self-relative, 1 for none)
    char unk8[0x4];
    signed char unkC;  // the source attribute, or -1
    signed char unkD;  // the destination attribute, or -1
    short unkE;
    short unk10;  // the source node
    short unk12;  // the destination node
    int unk14;  // the next input (self-relative, 1 for none)
};

// A cell (elem/mud/cellportalgraph.cpp)
struct Struct_800FB8C4 {
    char unk0[0xD8];
    char unkD8[0x4];  // name
};

// A menu item's name
struct Struct_80111DB8_Name {
    Struct_80111DB8_Name(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[0x64];
};

// A node type (elem/unk_801708C0.cpp)
class Class_80170984 {
public:
    const char* fn_80171CFC() const;  // its name
};
Struct_800FB8C4* fn_800FB8C4(void* graph, unsigned short id);  // a cell by its id
void fn_80116BB8();  // registers the node types' pages (elem/mud/unk_80114CD4.cpp)

static inline const char* fn_80111DB8_rel(const void* p)
{
    return (const char*)p + *(const int*)p;
}

static inline const char* fn_80111DB8_rel1(const void* p)
{
    return *(const int*)p == 1 ? 0 : fn_80111DB8_rel(p);
}

// A node's page. NON-MATCHING: the implicit destructors of the page and item classes and the
// page base's copy differ in scheduling.
class Class_80111DB8 : public Class_8010AC9C {
public:
    Class_80111DB8(Class_8011127C* g, Class_80110DEC* node);
    void fn_80111B78(Struct_80111B78* type);  // adds the pages of a type and its bases
    void fn_80111F54();  // attributes
    void fn_801121DC();  // inputs
    void fn_80112348();  // outputs
    Class_8011127C* fn_80114644();

    Class_801960B8_Ref<Class_8011127C> graph;
    Class_80110DEC* unk180;  // the node
};

typedef void (*Func_80111DB8)(Class_80111DB8* page);

// An item that opens a node's page
class Class_8011470C : public Class_8010DED8 {
public:
    Class_8011470C(const Struct_80111DB8_Name& name, Class_80110DEC* node, Class_8011127C* g);

    Class_80110DEC* unk98;
    Class_801960B8_Ref<Class_8011127C> unk9C;  // the graph
};

// An item that lists a graph's nodes
class Class_801147F4 : public Class_8010DED8 {
public:
    Class_801147F4(Class_8011127C* g, const char* name);
    virtual int fn_v07(int open);
    void fn_80112508();  // sets the name
    int fn_801125F4();   // adds the nodes

    Class_801960B8_Ref<Class_8011127C> unk98;  // the graph
    Struct_80111DB8_Name unkA0;
};

// The list of dynamic graphs
class Class_801148FC : public Class_8010DED8 {
public:
    Class_801148FC();
    virtual int fn_v07(int open);
};

struct Struct_80111AC4_Eq {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) == 0; }
};

typedef std::hash_map<const char*, Func_80111DB8, std::hash<const char*>, Struct_80111AC4_Eq> Map_80111AC4;

// Closes the page
static void fn_80114578(Class_8010DED8* item)
{
    Class_8010AC9C* root = item->fn_8010E4E0();
    root->unk170->fn_8010C294(Class_80107B24_Ref<Class_8010AC9C>(root));
}

// Opens a node's page
void fn_801145BC(Class_8010DED8* item, Class_80110DEC* n)
{
    Class_80111DB8* page = (Class_80111DB8*)item->fn_8010E484();
    item->fn_8010E4E0()->unk170->fn_8010BFCC(
        Class_80107B24_Ref<Class_8010AC9C>(new Class_80111DB8(page->fn_80114644(), n)));
}

Class_8011127C* Class_80111DB8::fn_80114644()
{
    return graph.fn_801960B8_inline2();
}

static void fn_8011465C(Class_8010DED8* it)
{
    Class_8011470C* item = (Class_8011470C*)it;
    if (!item->unk9C.fn_801960B8_inline2()) {
        item->fn_8010AA38("NodeGraph has vanished");
    } else {
        item->fn_8010E4E0()->unk170->fn_8010BFCC(Class_80107B24_Ref<Class_8010AC9C>(
            new Class_80111DB8(item->unk9C.fn_801960B8_inline2(), item->unk98)));
    }
}

Class_8011470C::Class_8011470C(const Struct_80111DB8_Name& name, Class_80110DEC* node, Class_8011127C* g)
    : unk98(node), unk9C(g)
{
    *(Struct_80111DB8_Name*)unk20.unk0 = name;
    unk8C = fn_8011465C;
    unk90 = 0;
}

Class_801147F4::Class_801147F4(Class_8011127C* g, const char* name) : unk98(g), unkA0(name)
{
    unk90 = 0;
    unk8C = fn_8010E3FC;
    fn_80112508();
}

int Class_801147F4::fn_v07(int open)
{
    if (open) {
        open = fn_801125F4();
    } else {
        fn_8010A5D0();
    }
    fn_80112508();
    return open;
}

Class_801148FC::Class_801148FC()
{
    fn_8010AA38("Dynamic NodeGraph debug...");
    unk90 = 0;
    unk8C = fn_8010E3FC;
}

// The pages of the node types, by type name
static Map_80111AC4& fn_80111AC4()
{
    static Map_80111AC4 pages(100);
    return pages;
}

void Class_80111DB8::fn_80111B78(Struct_80111B78* type)
{
    if (type) {
        fn_80111B78(type->unk0);
        Func_80111DB8& f = fn_80111AC4()[((const Class_80170984*)type)->fn_80171CFC()];
        if (f) {
            f(this);
        }
    }
}

void fn_80111CAC(const char* type, Func_80111DB8 page)
{
    fn_80111AC4()[type] = page;
}

Class_80111DB8::Class_80111DB8(Class_8011127C* g, Class_80110DEC* node) : graph(g), unk180(node)
{
#line 120
    ELEM_ASSERT(graph->getDebugGraph() != 0);
    static int lbl_803BF050 = 0;
    if (!lbl_803BF050) {
        fn_80116BB8();
        lbl_803BF050 = 1;
    }
    fn_8010E548(unk180->fn_80110E50());
    unk164 = 0;
    unk160 = fn_80114578;
    Class_8010DED8* it = fn_8010A908("Node type: %s", ((const Class_80170984*)unk180->unk10)->fn_80171CFC());
    it->unk88 = it->unk84 = 1;
    Class_8010DED8* it2 = fn_8010A908("Node index: %d", (unsigned short)unk180->unk4);
    it2->unk88 = it2->unk84 = 1;
    fn_80111B78((Struct_80111B78*)unk180->unk10);
    fn_80111F54();
    fn_801121DC();
    fn_80112348();
}

void Class_80111DB8::fn_80111F54()
{
    // NON-MATCHING: 96 of 162 instructions differ (ours has 8 fewer), starting before the call to
    // numAttributes.
    Class_80110DEC* n = unk180;
    int na = n->numAttributes();
    const char* sa = fn_80111DB8_rel1((const char*)n->unk14 + 0xC);  // the string attributes
    const int* pairs = sa ? (const int*)fn_80111DB8_rel1(sa + 4) : 0;
    unsigned ns = sa ? *(const unsigned short*)(sa + 10) : 0;
    int w = 0;
    int i;
    for (i = 0; i < na; i++) {
        int len = strlen(unk180->fn_801111F0(i));
        if (w < len) {
            w = len;
        }
    }
    unsigned j;
    for (j = 0; j < ns; j++) {
        int len = strlen(fn_80111DB8_rel(pairs + j * 2));
        if (w < len) {
            w = len;
        }
    }

    Class_8010DED8* m = new Class_8010DED8;
    m->unk88 = m->unk84 = 1;
    if (na != 0) {
        m->fn_8010AA38("Attributes:");
        for (i = 0; i < na; i++) {
            m->fn_8010A908("%-*s : %f", w, unk180->fn_801111F0(i), unk180->unk8[i]);
        }
    } else {
        m->fn_8010AA38("Attributes: <none>");
    }
    fn_8010A660(m);

    m = new Class_8010DED8;
    m->unk88 = m->unk84 = 1;
    if (ns != 0) {
        m->fn_8010AA38("String Attributes:");
        for (j = 0; j < ns; j++) {
            m->fn_8010A908("%-*s : %s", w, fn_80111DB8_rel(pairs + j * 2), fn_80111DB8_rel(pairs + j * 2 + 1));
        }
    } else {
        m->fn_8010AA38("String Attributes: <none>");
    }
    fn_8010A660(m);
}

void Class_80111DB8::fn_801121DC()
{
    // NON-MATCHING: an if/else is laid out the other way round; 43 of 91 instructions differ,
    // starting before the call to __builtin_new.
    Class_8010DED8* m = new Class_8010DED8;
    m->unk88 = m->unk84 = 1;
    const char* t = (const char*)unk180->unk14;
    if (*(const int*)(t + 0x18) == 1) {
        m->fn_8010AA38("Inputs: <none>");
    } else {
        m->fn_8010AA38("Inputs:");
        for (const Struct_80111DB8_Link* l = (const Struct_80111DB8_Link*)fn_80111DB8_rel1(t + 0x18); l;
             l = (const Struct_80111DB8_Link*)fn_80111DB8_rel1(&l->unk14)) {
            Class_80110DEC* src = graph.fn_801960B8_inline2()->fn_80111374(l->unk10);
            Class_8010DED8* it = m->fn_8010A908("%s.%s -> %s", src->fn_80110E50(),
                                                l->unkC == -1 ? "[special]" : src->fn_801111F0(l->unkC),
                                                l->unkD == -1 ? "[special]" : unk180->fn_801111F0(l->unkD));
            it->unk90 = (int)src;
            it->unk8C = (Func_8010DED8)fn_801145BC;
        }
    }
    fn_8010A660(m);
}

void Class_80111DB8::fn_80112348()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 62 of 116 instructions differ (ours has 4 more), starting before the call to
    // __builtin_new.
    Class_8010DED8* m = new Class_8010DED8;
    m->unk88 = m->unk84 = 1;
    const char* t = (const char*)unk180->unk14;
    unsigned n = *(const unsigned short*)(t + 0x16);
    if (n == 0) {
        m->fn_8010AA38("Outputs: <none>");
    } else {
        m->fn_8010AA38("Outputs:");
        for (unsigned i = 0; n > i; i++) {
            const Struct_80111DB8_Link* l = (const Struct_80111DB8_Link*)fn_80111DB8_rel1(t + 0x10) + i;
            Class_80110DEC* dst = graph.fn_801960B8_inline2()->fn_80111374(l->unk12);
            const char* a = l->unkC == -1 ? "[special]" : unk180->fn_801111F0(l->unkC);
            Class_80110DEC* d = graph.fn_801960B8_inline2()->fn_80111384(l->unk12);
            const char* dn = d ? d->fn_80110E50() : "NULL";
            const char* b = l->unkD == -1 ? "[special]" : dst->fn_801111F0(l->unkD);
            Class_8010DED8* it = m->fn_8010A908("%s -> %s.%s  %s", a, dn, b,
                                                fn_80111DB8_rel1(&l->unk4) ? "(curve)" : "(direct)");
            it->unk90 = (int)dst;
            it->unk8C = (Func_8010DED8)fn_801145BC;
        }
    }
    fn_8010A660(m);
}

void Class_801147F4::fn_80112508()
{
    // NON-MATCHING: the original has `subic. r3, r3, 0x1e` where ours has `subic. r0, r3, 0x1e`;
    // the original has `li r3, 0x0` where ours has `li r0, 0x0` near the call to fn_80111360.
    const char* src;
    if (unk98.fn_801960B8_inline2()) {
        const Struct_8011175C* dbg = unk98.fn_801960B8_inline2()->getDebugGraph();
        if (dbg) {
            const char* s = fn_80111DB8_rel(&dbg->unk0);
            int k = strlen(s) - 30;
            if (k < 0) {
                k = 0;
            }
            src = s + k;
        } else {
            src = "unknown source";
        }
    } else {
        src = "deleted graph";
    }
    fn_8010AA38("%s [%s] %d nodes", unkA0.unk0, src,
                !unk98.fn_801960B8_inline2() ? -1 : unk98.fn_801960B8_inline2()->fn_80111360());
}

int Class_801147F4::fn_801125F4()
{
    // NON-MATCHING: 163 of 892 instructions differ (ours has 6 more), starting before the call to
    // fn_80191BC0.
    if (!unk98.fn_801960B8_inline2()) {
        return 0;
    }
    Class_80156C58* fx = (Class_80156C58*)unk98.fn_801960B8_inline2()->fn_80110CDC();
    if (fx) {
        Class_8008D2AC<0x104> cells("<unknown>");
        if (lbl_803C020C && lbl_803C020C->renderer) {
            Class_80107BB0_Vec4 ids(fx->unk58);
            if (ids.unk0 == ids.unk8) {
                cells = "<none>";
            } else {
                cells = "";
                for (unsigned i = 0; i < ids.fn_80107BB0_inline4(); i++) {
                    Struct_800FB8C4* c =
                        (Struct_800FB8C4*)((Class_800FB764*)lbl_803C020C->renderer->unk60)->fn_800FB8C4(ids[i].unk0);
                    if (c) {
                        cells += c->unkD8;
                        cells += " ";
                    } else {
                        cells += " <0>";
                    }
                }
            }
        }
        Class_8010DED8* it = new Class_8010DED8;
        it->fn_8010AA38("Dynamic cells: %s", cells.unk0);
        it->unk88 = it->unk84 = 7;
        fn_8010A660(it);
    }

    int n = unk98.fn_801960B8_inline2()->fn_80111360();
    if (n == 0) {
        Class_8010DED8* it = new Class_8010DED8;
        it->fn_8010AA38("Node graph is empty");
        fn_8010A660(it);
    } else {
        const Struct_8011175C* dbg = unk98.fn_801960B8_inline2()->getDebugGraph();
        if (dbg) {
            // The nodes in source order, as a tree of the transforms they follow
            std::vector<Class_8010DED8*> menus;
            menus.push_back(this);
            std::vector<Class_80110DEC*> nodeStack;
            nodeStack.push_back(0);
            int i;
            for (i = 0; (int)(dbg->unk4) > i; i++) {
                short id = ((const unsigned short*)fn_80111DB8_rel(&dbg->unk8))[i];
                Class_800FD498* node =
                    (Class_800FD498*)unk98.fn_801960B8_inline2()->fn_80111374(id)->fn_801109CC();
#line 362
                ELEM_ASSERT(node);
                Class_80110DEC* parent = node->unk1C ? (Class_80110DEC*)node->unk1C->fn_800FD490() : 0;
                while (nodeStack.back() != parent) {
                    menus.back()->fn_8010E068();
                    menus.back()->fn_8010E328(0);
                    menus.pop_back();
                    nodeStack.pop_back();
#line 371
                    ELEM_ASSERT(!nodeStack.empty());
                }
                Class_80110DEC* d = unk98.fn_801960B8_inline2()->fn_80111384(id);
                Class_8011470C* item =
                    new Class_8011470C(d ? d->fn_80110E50() : "NULL", node, unk98.fn_801960B8_inline2());
                menus.back()->fn_8010A660(item);
                menus.push_back(item);
                nodeStack.push_back(node);
            }
            while (nodeStack.back() != 0) {
                menus.back()->fn_8010E068();
                menus.back()->fn_8010E328(0);
                menus.pop_back();
                nodeStack.pop_back();
#line 385
                ELEM_ASSERT(!nodeStack.empty());
            }

            // The nodes that aren't in the tree
            for (i = 0; i < n; i++) {
                Class_80110DEC* node = unk98.fn_801960B8_inline2()->fn_80111374(i);
                if (!node->fn_801109CC()) {
                    Class_80110DEC* d = unk98.fn_801960B8_inline2()->fn_80111384(i);
                    fn_8010A660(new Class_8011470C(d ? d->fn_80110E50() : "NULL", node,
                                                   unk98.fn_801960B8_inline2()));
                }
            }
            fn_8010E09C(unk98.fn_801960B8_inline2()->fn_80110CDC() != 0, unk10.size());
        } else {
            fn_8010A908("Debug info not present");
        }
    }
    return 1;
}

int Class_801148FC::fn_v07(int open)
{
    // NON-MATCHING: 28 of 103 instructions differ, starting before the call to
    // Class_8010DED8::fn_8010AA38.
    if (open) {
        int n = lbl_803C020C->fxGraphs.size();
        fn_8010AA38("Select a dynamic nodegraph: %d total", n);
        if (n == 0) {
            fn_8010A908("No dynamic nodegraphs loaded");
        } else {
            for (int i = 0; i < n;) {
                Class_80156C58* g = lbl_803C020C->fxGraphs[i++];
                Class_8008D2AC<100> name;
                name.fn_8008D2AC("%d: Graph 0x%p", i, g);
                fn_8010A660(new Class_801147F4(g, name.unk0));
            }
        }
    } else {
        fn_8010A5D0();
        fn_8010AA38("Dynamic NodeGraph debug...");
    }
    return open;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
