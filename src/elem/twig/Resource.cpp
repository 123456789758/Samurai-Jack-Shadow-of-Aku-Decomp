#line 2 "c:/ad/jack/src/elem/twig/Resource.cpp"
// Resource types: each type (a four-character code) is registered once with its version and
// alignment, kept in a hash map by code and in a list sorted by code. Placeholder names except
// where the assertion texts give the real ones (see CLAUDE.md).
#include <new>
#include <vector>
#include <algorithm>
#include <hash_map>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

// A resource type
struct Struct_8017260C {
    Struct_8017260C(unsigned long t, int v, int a)
    {
        version = v;
        alignment = a;
        typecode = t;
    }

    unsigned long typecode;
    int version;
    int alignment;
};

typedef std::hash_map<unsigned long, Struct_8017260C*> Map_8017260C;

static Map_8017260C* lbl_803C038C;  // by code
static std::vector<Struct_8017260C*>* lbl_803C0390;  // sorted by code

// Frees the types at exit. Defined before the functions: its iterator's _M_skip_to_next is
// instantiated before the sort's. NON-MATCHING (file): the original instantiates the map's
// clear() first of all the templates (before resize), ours at the end.
static struct Struct_80173CA8 {
    ~Struct_80173CA8()
    {
        delete lbl_803C0390;
        for (Map_8017260C::iterator it = lbl_803C038C->begin(); it != lbl_803C038C->end(); ++it) {
            delete (*it).second;
        }
        delete lbl_803C038C;
    }

    char unk0[0];  // no storage (the pointers are the file's first .sbss words)
} lbl_803C0394;

static bool fn_80173E58(const Struct_8017260C* a, const Struct_8017260C* b);

// A type by code, which must exist (no return after the error: the value stays in r3 for the
// path that skips it, and nothing calls this)
Struct_8017260C* fn_80172468(unsigned long typecode)
{
    Struct_8017260C* t = (*lbl_803C038C)[typecode];
    if (t) {
        return t;
    }
    fn_801969F4("unknown resource typecode: %.4s", &typecode);
}

// A type by code
Struct_8017260C* fn_80172548(unsigned long typecode)
{
    return (*lbl_803C038C)[typecode];
}

void fn_8017260C(unsigned long typecode, int version, int alignment)
{
    if (!lbl_803C038C) {
        lbl_803C038C = new Map_8017260C(20);
        lbl_803C0390 = new std::vector<Struct_8017260C*>;
        lbl_803C0390->reserve(20);
    }
    Struct_8017260C* old = (*lbl_803C038C)[typecode];
    if (old) {
#line 88
        ELEM_ASSERT(old->typecode==typecode);
        ELEM_ASSERT_MSG(old->version==version, "inconsistent resource spec");
        ELEM_ASSERT_MSG(old->alignment==alignment, "inconsistent resource spec");
    } else {
        Struct_8017260C* s = new Struct_8017260C(typecode, version, alignment);
        (*lbl_803C038C)[typecode] = s;
        lbl_803C0390->push_back(s);
        std::sort(lbl_803C0390->begin(), lbl_803C0390->end(), fn_80173E58);
    }
}


// A type by its place in the sorted list
Struct_8017260C* fn_80173E20(int i)
{
    if (i >= 0 && (unsigned int)i < lbl_803C0390->size()) {
        return (*lbl_803C0390)[i];
    }
    return 0;
}

static bool fn_80173E58(const Struct_8017260C* a, const Struct_8017260C* b)
{
    return a->typecode < b->typecode;
}

#include "elem/unk_static88.h"
