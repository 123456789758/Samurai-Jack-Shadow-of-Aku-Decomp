#line 2 "c:/ad/jack/src/elem/mud/unk_80114CD4.cpp"
// The node inspector's pages for some node types (dag, transform, platform, pSystem, levelSwitch,
// expression): lines of text and links to the nodes they refer to. The expression page
// disassembles the expression's code. All names are placeholders (see CLAUDE.md).
#include <new>
#include <map>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_80116DBC.h"
#include "elem/mud/unk_8010A5D0.h"
#include "elem/mud/unk_80130518.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/twig/restype.h"
#include "elem/unk_8008D2AC.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

// A node type (elem/unk_801708C0.cpp)
class Class_80170984 {
public:
    const char* fn_80171CFC() const;  // its name
};
const char* fn_801876A4(int op);      // an opcode's name
// A pSystem node (elem/mud/unk_80116DBC.cpp)
class Class_8011C9D8 {
public:
    Class_801320B0* fn_8011CA70();  // its particle system
};

// The inspector's page of a node (elem/mud/nodemenu.cpp)
class Class_80111DB8 : public Class_8010DED8 {
public:
    char unk98[0xE8];
    Class_80110DEC* unk180;  // the node
};

void fn_801145BC(Class_8010DED8* item, Class_80110DEC* n);  // opens a node's page
void fn_80111CAC(const char* type, void (*page)(Class_80111DB8* p));  // registers a page

// A program (elem/bent/unk_80187B50.cpp): a header, the constants, then the code
class Class_80187B50 {
public:
    unsigned char fn_80187B50() const;  // number of constants
    unsigned char fn_80187B58() const;  // number of variables
    unsigned char fn_80187B60() const;
    unsigned char fn_80187B68() const;
    const float* fn_80187B70() const;  // the constants
    const unsigned char* fn_80187B78() const;  // the code

    unsigned char unk0;
    unsigned char unk1;
    unsigned char unk2;
    unsigned char unk3;
};

// A link between two nodes' attributes
struct Struct_80114CD4_Link {
    char unk0[0xC];
    signed char unkC;  // the source attribute, or -1
    signed char unkD;  // the destination attribute, or -1
    short unkE;
    short unk10;  // the source node
    short unk12;  // the destination node
    int unk14;  // the next one (self-relative, 1 for none)
};

// A scratch vector that destroys its elements
template <class T>
class Class_80114CD4_Vec : public Class_80191A44_Vec<T> {
public:
    Class_80114CD4_Vec() : Class_80191A44_Vec<T>(0), unk10(0) {}
    void fn_80114CD4_inline8(int len) { unk10 = unk10 < len ? len : unk10; }  // widens to a name
    int unk10;  // the longest name
};

static inline const char* fn_80114CD4_rel(const void* p)
{
    return (const char*)p + *(const int*)p;
}

// A list of node ids: a count and the array (self-relative)
struct Struct_80115048_Ids {
    const int* fn_80115048_inline() const { return (const int*)((const char*)&unk4 + unk4); }

    int unk0;
    int unk4;
};

static inline const char* fn_80114CD4_rel1(const void* p)
{
    return *(const int*)p == 1 ? 0 : (const char*)p + *(const int*)p;
}

// Sets an item's colors
static inline void fn_80114CD4_inline7(Class_8010DED8* it, int c)
{
    it->unk84 = c;
    it->unk88 = c;
}

// A new submenu of a page
static inline Class_8010DED8* fn_80114CD4_inline(int c)
{
    Class_8010DED8* m = new Class_8010DED8;
    fn_80114CD4_inline7(m, c);
    return m;
}

// A line that links to a node
static inline void fn_80114CD4_inline2(Class_8010DED8* it, Class_80110DEC* n)
{
    it->unk90 = (int)n;
    it->unk8C = (Func_8010DED8)fn_801145BC;
}

// A submenu that lists nodes
static inline void fn_80114CD4_inline3(Class_80111DB8* page, const char* title,
                                       Class_80114CD4_Vec<Class_80110DEC*>& v)
{
    Class_8010DED8* m = fn_80114CD4_inline(1);
    if (!v.fn_80191A44_inline()) {
        m->fn_8010AA38("%s: <none>", title);
    } else {
        m->fn_8010AA38("%s:", title);
        Class_80110DEC** p = v.fn_80191A44_inline2();
        for (; p != v.fn_80191A44_inline2() + v.fn_80191A44_inline(); p++) {
            Class_8010DED8* it = m->fn_8010A908("%-*s [%s]", v.unk10, (*p)->fn_80110E50(),
                                                ((const Class_80170984*)(*p)->unk10)->fn_80171CFC());
            fn_80114CD4_inline2(it, *p);
        }
    }
    page->fn_8010A660(m);
}

// A heading line
static inline void fn_80114CD4_inline5(Class_8010DED8* it)
{
    fn_80114CD4_inline7(it, 1);
}

// A heading line with a string
static inline void fn_80114CD4_inline6(Class_80111DB8* page, const char* fmt, const char* s)
{
    Class_8010DED8* it = page->fn_8010A908(fmt, s);
    fn_80114CD4_inline5(it);
}

// How many digits n needs (up to 3)
static inline int fn_80114CD4_inline4(int n)
{
    return n < 10 ? 1 : (n < 100 ? 2 : 3);
}

void fn_80114CD4(Class_80111DB8* page)
{
    Class_800FD498* n = (Class_800FD498*)page->unk180;
    Class_8010DED8* m = fn_80114CD4_inline(1);
    Class_800FD1E0* t = n->unk1C;
    if (t) {
        Class_80110DEC* o = (Class_80110DEC*)t->fn_800FD490();
        Class_80110DEC* p = o ? (Class_80110DEC*)o->fn_801109DC() : 0;
        if (!p) {
            m->fn_8010AA38("Parent: <root>");
        } else {
            fn_80114CD4_inline2(m->fn_8010AA38("Parent: %s [%s]", p->fn_80110E50(), ((const Class_80170984*)p->unk10)->fn_80171CFC()), p);
        }
    } else {
        m->fn_8010AA38("Parent: <none>");
    }
    page->fn_8010A660(m);
}

void fn_80114DF0(Class_80111DB8* page)
{
    Class_8011BA24* n = (Class_8011BA24*)page->unk180;
    Class_80114CD4_Vec<Class_80110DEC*> v;
    for (Class_800FD498* c = n->Class_800FD1E0::unk40; c; c = c->unk20) {
        Class_80110DEC* e = c;
        int len = strlen(c->fn_80110E50());
        v.fn_80114CD4_inline8(len);
        v.fn_80191A44_inline6(e);
    }
    fn_80114CD4_inline3(page, "Children", v);
}

void fn_80115048(Class_80111DB8* page)
{
    Class_80110DEC* n = page->unk180;
    const char* t = (const char*)n->unk14;
    Class_801320B0* ps = ((Class_8011C9D8*)n)->fn_8011CA70();
    Class_8010DED8* it;
    if (ps) {
        Class_80131D94* r = &ps->unk98;
        it = page->fn_8010A908("Particles: %d active, %d alloc, %d max", r->unkC - r->unk8, r->unk10 - r->unk8,
                               r->unk14);
    } else {
        it = page->fn_8010A908("Particles: <missing system>");
    }
    fn_80114CD4_inline7(it, 1);
    Class_80110DEC* rn = *(const int*)(t + 0x2C) == -1 ? 0 : n->unk0->fn_80111374(*(const int*)(t + 0x2C));
    Class_8010DED8* m = fn_80114CD4_inline(1);
    if (rn) {
        fn_80114CD4_inline2(m->fn_8010AA38("Particle Renderer: %s [%s]", rn->fn_80110E50(), ((const Class_80170984*)rn->unk10)->fn_80171CFC()),
                            rn);
    } else {
        m->fn_8010AA38("Particle Renderer: <none>");
    }
    page->fn_8010A660(m);
    Class_80114CD4_Vec<Class_80110DEC*> v;
    for (const int* p = ((const Struct_80115048_Ids*)(t + 0x34))->fn_80115048_inline();
         p != ((const Struct_80115048_Ids*)(t + 0x34))->fn_80115048_inline() + *(const int*)(t + 0x34); p++) {
        Class_80110DEC* const c = n->unk0->fn_80111374(*p);
        int len = strlen(c->fn_80110E50());
        v.fn_80114CD4_inline8(len);
        v.fn_80191A44_inline6(c);
    }
    fn_80114CD4_inline3(page, "Particle Components", v);
}

void fn_80115410(Class_80111DB8* page)
{
    // NON-MATCHING: the code matches, but it is emitted with the small functions.
    Class_80119CA0* n = (Class_80119CA0*)page->unk180;  // a levelSwitch node
    fn_80114CD4_inline6(page, "Cut Scene: %s", n->fn_8011DB90() ? n->fn_8011DB90() : "<none>");
    fn_80114CD4_inline6(page, "To Level: %s", n->fn_8011DBB4() ? n->fn_8011DBB4() : "<none>");
    fn_80114CD4_inline6(page, "To Location: %s", n->fn_8011DBD8() ? n->fn_8011DBD8() : "<none>");
}

void fn_8011551C(Class_80111DB8* page)
{
    // NON-MATCHING: an if/else is laid out the other way round; 272 of 664 instructions differ
    // (ours has 1 fewer), starting before the call to Class_8010DED8::fn_8010A908.
    Class_80110DEC* n = page->unk180;
    const char* t = (const char*)n->unk14;
    const char* dbg = fn_80114CD4_rel1(t + 0x24);  // names and source, if there is debug info
    const Class_80187B50* prog = (const Class_80187B50*)((const Struct_80115048_Ids*)(t + 0x1C))->fn_80115048_inline();
    Class_8010DED8* it;
    int i;
    if (dbg) {
        it = page->fn_8010A908("MEL Expression:");
        fn_80114CD4_inline7(it, 1);
        for (i = 0; i < *(const int*)(dbg + 8); i++) {
            it->fn_8010A908("%s", fn_80114CD4_rel(((const Struct_80115048_Ids*)(dbg + 8))->fn_80115048_inline() + i));
        }
    }

    int nc = prog->fn_80187B50();
    it = page->fn_8010A908("Constants : %d", nc);
    fn_80114CD4_inline7(it, 1);
    const float* c = prog->fn_80187B70();
    int d = fn_80114CD4_inline4(nc);
    for (i = 0; i < nc; i++) {
        it->fn_8010A908("%-*d : %f", d, i, c[i]);
    }

    int nv = prog->fn_80187B58();
    it = page->fn_8010A908("Variables : %d", nv);
    fn_80114CD4_inline7(it, 1);
    const float* vars = *(const float**)((char*)n + 0x1C);
    if (dbg) {
        int w = 0;
        for (int i = 0; i < nv; i++) {
            int len = strlen(fn_80114CD4_rel(((const Struct_80115048_Ids*)dbg)->fn_80115048_inline() + i));
            w = w < len ? len : w;
        }
        for (i = 0; i < nv; i++) {
            it->fn_8010A908("%-*s : %f", w, fn_80114CD4_rel(((const Struct_80115048_Ids*)dbg)->fn_80115048_inline() + i),
                            vars[i]);
        }
    } else {
        d = fn_80114CD4_inline4(nv);
        for (i = 0; i < nv; i++) {
            it->fn_8010A908("$var%-*d : %f", d, i, vars[i]);
        }
    }

    const unsigned char* code = prog->fn_80187B78();
    int len = *(const int*)(t + 0x1C) - (int)((const char*)code - (const char*)prog);
    std::map<int, int> labels;
    for (int pc = 0; pc < len;) {
        int op = code[pc++];
        if (op < 2) {
        } else if (op <= 7) {
            pc++;
        } else if (op <= 10) {
            labels[pc + (signed char)code[pc]] = -1;
            pc++;
        }
    }
    i = 0;
    for (std::map<int, int>::iterator l = labels.begin(); l != labels.end(); ++l) {
        l->second = i++;
    }

    it = page->fn_8010A908("Code : %d bytes", len);
    fn_80114CD4_inline7(it, 1);
    for (int pc = 0; pc < len;) {
        std::map<int, int>::iterator l = labels.find(pc);
        if (l != labels.end()) {
            Class_8010DED8* li = it->fn_8010A908("_label_%d:", l->second);
            fn_80114CD4_inline7(li, 7);
        }
        unsigned char op = code[pc];
        int a = pc + 1;
        switch (op) {
        case 2: {
            unsigned char k = code[a];
            pc += 2;
            it->fn_8010A908("[%2d] %s %d (%f)", 2, fn_801876A4(2), k, c[k]);
            break;
        }
        case 3: {
            unsigned k = code[a];
            pc += 2;
            Class_8008D2AC<0x20> name;
            name.fn_8008D2AC("input[%d]", k);
            Class_8008D2AC<0x40> desc;
            for (const Struct_80114CD4_Link* lk = (const Struct_80114CD4_Link*)fn_80114CD4_rel1(t + 0x18); lk;
                 lk = (const Struct_80114CD4_Link*)fn_80114CD4_rel1(&lk->unk14)) {
                if (lk->unkD != -1 && !strcmp(name.unk0, n->fn_801111F0(lk->unkD))) {
                    Class_80110DEC* o = n->unk0->fn_80111374(lk->unk10);
                    desc.fn_8008D2AC("%s.%s", o->fn_80110E50(),
                                     lk->unkC == -1 ? "<special>" : o->fn_801111F0(lk->unkC));
                    break;
                }
            }
            it->fn_8010A908("[%2d] %s %d (%s)", op, fn_801876A4(3), k, desc.unk0[0] ? desc.unk0 : "<unknown>");
            break;
        }
        case 4:
        case 6: {
            unsigned k = code[a];
            pc += 2;
            Class_8008D2AC<0x40> desc;
            Class_8008D2AC<0x20> name;
            name.fn_8008D2AC("output[%d]", k);
            for (int j = 0; j < *(const unsigned short*)(t + 0x16); j++) {
                const Struct_80114CD4_Link* lk = (const Struct_80114CD4_Link*)fn_80114CD4_rel1(t + 0x10) + j;
                if (lk->unkC != -1 && !strcmp(name.unk0, n->fn_801111F0(lk->unkC))) {
                    Class_80110DEC* o = n->unk0->fn_80111374(lk->unk12);
                    desc.fn_8008D2AC("%s.%s", o->fn_80110E50(),
                                     lk->unkD == -1 ? "<special>" : o->fn_801111F0(lk->unkD));
                    break;
                }
            }
            it->fn_8010A908("[%2d] %s %d (%s)", op, fn_801876A4(op), k, desc.unk0[0] ? desc.unk0 : "<unknown>");
            break;
        }
        case 5:
        case 7: {
            unsigned k = code[a];
            pc += 2;
            if (dbg) {
                it->fn_8010A908("[%2d] %s %d (%s)", op, fn_801876A4(op), k,
                                fn_80114CD4_rel((const int*)fn_80114CD4_rel(dbg + 4) + k));
            } else {
                it->fn_8010A908("[%2d] %s %d ($var%d)", op, fn_801876A4(op), k, k);
            }
            break;
        }
        case 8:
        case 9:
        case 10: {
            pc += 2;
            int off = code[a];
            int target = a + off;
            it->fn_8010A908("[%2d] %s %d (_label_%d)", op, fn_801876A4(op), off, labels[target]);
            break;
        }
        default:
            pc = a;
            it->fn_8010A908("[%2d] %s", op, fn_801876A4(op));
            break;
        }
    }
}

// The platform node (elem/mud/platformnode.cpp): its surface name
class Class_80116D28 : public Class_80110DEC {
public:
    virtual const char* fn_80129C84();
};

static void fn_80116D28(Class_80111DB8* page)
{
    Class_80110DEC* n = page->unk180;
    Class_8010DED8* it = page->fn_8010A908("GroundType: %s", ((Class_80116D28*)n)->fn_80129C84());
    fn_80114CD4_inline7(it, 1);
}

void fn_80116BB8()
{
    fn_80111CAC("dag", fn_80114CD4);
    fn_80111CAC("transform", fn_80114DF0);
    fn_80111CAC("platform", fn_80116D28);
    fn_80111CAC("pSystem", fn_80115048);
    fn_80111CAC("levelSwitch", fn_80115410);
    fn_80111CAC("expression", fn_8011551C);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
