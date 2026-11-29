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
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/debug.h"

unsigned long fn_80193B24(const unsigned char* s, unsigned long n, unsigned long seed);  // lookup2 hash

// A name (the key)
class Class_80142460_Name {
public:
    enum { BUFFER_SIZE = 80 };
    Class_80142460_Name() { (*(unk0 + 0)) = 0; }
    Class_80142460_Name(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, BUFFER_SIZE);
        } else {
            unk0[0] = 0;
        }
    }
    Class_80142460_Name(const Class_80142460_Name& o)
    {
        const char* s = o.unk0;
        if (!(!s)) {
            fn_80191BC0(unk0, s, BUFFER_SIZE);
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[BUFFER_SIZE];
};

struct Struct_80142460_Hash {
    unsigned long operator()(const Class_80142460_Name& n) const { return fn_80193B24((const unsigned char*)n.unk0, strlen(n.unk0), 0); }
};

struct Struct_80142460_Eq : std::binary_function<Class_80142460_Name, Class_80142460_Name, bool> {
    bool operator()(const Class_80142460_Name& a, const Class_80142460_Name& b) const
    {
        return 0 == strcmp(a.unk0, b.unk0);
    }
};

typedef std::hash_map<Class_80142460_Name, Class_80140FD8*, Struct_80142460_Hash, Struct_80142460_Eq> Map_80142460;

void fn_80141728();

// The registry: its implicit constructor is too big to inline (out of line after the deferred
// functions), and its destructor releases every variable
class Class_80142540 : public Map_80142460 {
public:
    ~Class_80142540() { fn_80141728(); }
};

static inline Map_80142460& fn_80141108_inline()
{
    static Class_80142540 lbl_8035C6E8;
    return lbl_8035C6E8;
}

// A listener: told when the variable changes, and when it's let go
class Class_80140F24 {
public:
    virtual void fn_v01() = 0;  // changed
    virtual void fn_v02() = 0;  // released
};

inline Class_80140FD8::Class_80140FD8() : unk0(0.0f) {}

// the save format version, and an unreferenced zero word after it
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const int lbl_803C26E0 = 1;
extern const int lbl_803C26E4 = 0;

// The name of a variable
const char* fn_80140E00(const Class_80140FD8* v)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 23 of 73 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80142540.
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
    // NON-MATCHING: 13 of 46 instructions differ (ours has 1 more), starting before the call to
    // _M_deallocate.
    v->unk4.remove(l);
}

void Class_80140FD8::fn_80140FD8()
{
    std::list<Class_80140F24*>::iterator it = unk4.begin();
    while (it != unk4.end()) {
        Class_80140F24* l = *it++;
        l->fn_v01();
    }
}

void fn_80141064(Class_80140FD8* v)
{
    while (!v->unk4.empty()) {
        Class_80140F24* l = v->unk4.front();
        v->unk4.pop_front();
        l->fn_v02();
    }
}

Class_80140FD8* fn_80141108(const char* name)
{
    Class_80140FD8*& v = fn_80141108_inline()[Class_80142460_Name(name)];
    if (v == 0) {
        v = new Class_80140FD8;
    }
    return v;
}

void fn_801412A4(FILE* f)
{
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
    // NON-MATCHING: the original calls Class_80140FD8::fn_80140FD8 where ours inlines it; 33 of 208
    // instructions differ (ours has 25 more), starting before the call to
    // Class_80140FD8::fn_80140FD8.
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
    Map_80142460& m = fn_80141108_inline();
    Map_80142460::iterator it;
    for (it = m.begin(); it != m.end(); ++it) {
        Class_80140FD8* v = (*it).second;
        fn_80141064(v);
        delete v;
    }
    m.clear();
}

void fn_80141880(Class_80191A44_Vec<const char*>& out)  // lists the names
{
    Map_80142460& m = fn_80141108_inline();
    out.fn_80191A44_inline5();
    for (Map_80142460::iterator it = m.begin(); it != m.end(); ++it) {
        out.fn_80191A44_inline6((*it).first.unk0);
    }
}

void fn_801425D4(Class_80140FD8* v, Class_80140F24* l)  // adds a listener
{
    v->unk4.push_front(l);
}

const char* fn_80142638(const Class_80140FD8* v)
{
    return fn_80140E00(v);
}

#include "elem/unk_static88.h"
