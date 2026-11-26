#line 2 "c:/ad/jack/src/elem/mud/shared.cpp"
// Named shared float variables: a registry (a hash map from names to variables), listeners that
// are told about changes, and saving and loading all of them. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <hash_map>
#include "elem/mud/shared.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/bent/debug.h"

unsigned long fn_80193B24(const unsigned char* s, unsigned long n, unsigned long seed);  // lookup2 hash

// A name (the key)
class Class_80142460_Name {
public:
    enum { BUFFER_SIZE = 80 };
    Class_80142460_Name() { unk0[0] = 0; }
    Class_80142460_Name(const char* s)
    {
        if (!s) {
            unk0[0] = 0;
        } else {
            fn_80191BC0(unk0, s, BUFFER_SIZE);
        }
    }

    char unk0[BUFFER_SIZE];
};

struct Struct_80142460_Hash {
    unsigned long operator()(const Class_80142460_Name& n) const { return fn_80193B24((const unsigned char*)n.unk0, strlen(n.unk0), 0); }
};

struct Struct_80142460_Eq {
    bool operator()(const Class_80142460_Name& a, const Class_80142460_Name& b) const
    {
        return 0 == strcmp(a.unk0, b.unk0);
    }
};

typedef std::hash_map<Class_80142460_Name, Class_80140FD8*, Struct_80142460_Hash, Struct_80142460_Eq> Map_80142460;

static inline Map_80142460& fn_80141108_inline()
{
    static Map_80142460 lbl_8035C6E8;
    return lbl_8035C6E8;
}

// A listener: told when the variable changes, and when it's let go
class Class_80140F24 {
public:
    virtual void fn_v01() = 0;  // changed
    virtual void fn_v02() = 0;  // released
};

static const int lbl_803C26E0 = 1;  // the save format version

// The name of a variable
const char* fn_80140E00(const Class_80140FD8* v)
{
    // NON-MATCHING: first draft
    Map_80142460& m = fn_80141108_inline();
    for (Map_80142460::iterator it = m.begin(); m.end() != it; ++it) {
        if ((*it).second == v) {
            return (*it).first.unk0;
        }
    }
    return "<unknown>";
}

void fn_80140F24(Class_80140FD8* v, Class_80140F24* l)
{
    // NON-MATCHING: first draft
    Struct_80140FD8_Link* head = v->unk8;
    Struct_80140FD8_Link* p = head->unk0;
    while (p != head) {
        Struct_80140FD8_Link* next = p->unk0;
        if (l == p->unk8) {
            p->unk4->unk0 = p->unk0;
            p->unk0->unk4 = p->unk4;
            std::__node_alloc<false, 0>::deallocate(p, sizeof(*p));
        }
        p = next;
    }
}

void Class_80140FD8::fn_80140FD8()
{
    // NON-MATCHING: first draft
    Struct_80140FD8_Link* p = unk8->unk0;
    while (p != unk8) {
        Struct_80140FD8_Link* next = p->unk0;
        ((Class_80140F24*)p->unk8)->fn_v01();
        p = next;
    }
}

void fn_80141064(Class_80140FD8* v)
{
    // NON-MATCHING: first draft
    while (v->unk8->unk0 != v->unk8) {
        Struct_80140FD8_Link* p = v->unk8->unk0;
        Class_80140F24* l = (Class_80140F24*)p->unk8;
        p->unk4->unk0 = p->unk0;
        p->unk0->unk4 = p->unk4;
        std::__node_alloc<false, 0>::deallocate(p, sizeof(*p));
        l->fn_v02();
    }
}

Class_80140FD8* fn_80141108(const char* name)
{
    // NON-MATCHING: first draft
    Class_80142460_Name key(name);
    Class_80140FD8*& v = fn_80141108_inline()[key];
    if (v == 0) {
        v = new Class_80140FD8;
        v->unk0 = 0.0f;
        v->unk8 = 0;
        Struct_80140FD8_Link* head = (Struct_80140FD8_Link*)std::__node_alloc<false, 0>::allocate(sizeof(Struct_80140FD8_Link));
        v->unk8 = head->unk4 = head->unk0 = head;
    }
    return v;
}

void fn_801412A4(FILE* f)
{
    // NON-MATCHING: first draft
    Map_80142460& m = fn_80141108_inline();
    fwrite(&lbl_803C26E0, 4, 1, f);
    Map_80142460::iterator it;
    for (it = m.begin(); it != m.end(); ++it) {
        unsigned long len = strlen((*it).first.unk0);
        fwrite(&len, 4, 1, f);
        fwrite((*it).first.unk0, 1, strlen((*it).first.unk0), f);
        fwrite((*it).second, 4, 1, f);
    }
    int end = -1;
    fwrite(&end, 4, 1, f);
}

void fn_8014144C(FILE* f)
{
    // NON-MATCHING: first draft
    Map_80142460& m = fn_80141108_inline();
    Map_80142460::iterator it;
    for (it = m.begin(); it != m.end(); ++it) {
        (*it).second->unk0 = 0.0f;
    }
    int version;
    fread(&version, 4, 1, f);
    if (version == 1) {
        Class_80142460_Name name;
        int len;
        while (fread(&len, 4, 1, f)) {
#line 150
            ELEM_ASSERT(len < name.BUFFER_SIZE);
            if (len < 0) {
                break;
            }
            fread(name.unk0, 1, len, f);
            name.unk0[len] = 0;
            float v;
            fread(&v, 4, 1, f);
            fn_80141108(name.unk0)->unk0 = v;
        }
    }
    for (it = m.begin(); m.end() != it; ++it) {
        (*it).second->fn_80140FD8();
    }
}

void fn_80141728()
{
    // NON-MATCHING: first draft
    Map_80142460& m = fn_80141108_inline();
    Map_80142460::iterator it;
    for (it = m.begin(); it != m.end(); ++it) {
        Class_80140FD8* v = (*it).second;
        fn_80141064(v);
        if (v) {
            std::__node_alloc<false, 0>::deallocate(v->unk8, sizeof(Struct_80140FD8_Link));
            delete v;
        }
    }
    m.clear();
}

// A scratch array of strings
struct Struct_80141880 {
    Class_80191A44 unk0;
    unsigned long unkC;  // count
};

void fn_80141880(Struct_80141880& out)
{
    // NON-MATCHING: first draft
    Map_80142460& m = fn_80141108_inline();
    out.unk0.fn_80191AE0(0);
    out.unkC = 0;
    for (Map_80142460::iterator it = m.begin(); it != m.end(); ++it) {
        unsigned long n = out.unkC + 1;
        unsigned long got = out.unk0.fn_80191AE0(n * 4) >> 2;
        for (unsigned long i = out.unkC; n > i; i++) {
            (const char**)((const char**)out.unk0.unk4)[i] = (*it).first.unk0;
        }
        if (n < got) {
            out.unkC = n;
        } else {
            out.unkC = got;
        }
    }
}

void fn_801425D4(Class_80140FD8* v, Class_80140F24* l)  // adds a listener
{
    Struct_80140FD8_Link* head = v->unk8;
    Struct_80140FD8_Link* p = (Struct_80140FD8_Link*)std::__node_alloc<false, 0>::allocate(sizeof(*p));
    p->unk8 = l;
    p->unk0 = head;
    p->unk4 = head->unk4;
    head->unk4->unk0 = p;
    head->unk4 = p;
}

const char* fn_80142638(const Class_80140FD8* v)
{
    return fn_80140E00(v);
}
