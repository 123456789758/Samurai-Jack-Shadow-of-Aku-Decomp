#line 2 "c:/ad/jack/src/elem/twig/Resource.cpp"
// Resource types: each type (a four-character code) is registered once with its version and
// alignment, kept in a hash map by code and in a list sorted by code. The fields are named in the
// assertion texts ("inconsistent resource spec" names the struct); the other names are made up.
#include <new>
#include <vector>
#include <algorithm>
#include <hash_map>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

// A resource type
struct ResourceSpec {
    ResourceSpec(unsigned long code, int ver, int align)
    {
        version = ver;
        alignment = align;
        typecode = code;
    }

    /* 0x0 */ unsigned long typecode;  // real (assert)
    /* 0x4 */ int version;  // real (assert)
    /* 0x8 */ int alignment;  // real (assert)
};

typedef std::hash_map<unsigned long, ResourceSpec*> SpecMap;

static SpecMap* s_specsByCode;  // by code
static std::vector<ResourceSpec*>* s_sortedSpecs;  // sorted by code

// Frees the types at exit. Defined before the functions: its iterator's _M_skip_to_next is
// instantiated before the sort's. NON-MATCHING (file): the original instantiates the map's
// clear() first of all the templates (before resize), ours at the end.
static struct SpecsCleanup {
    ~SpecsCleanup()
    {
        delete s_sortedSpecs;
        for (SpecMap::iterator it = s_specsByCode->begin(); it != s_specsByCode->end(); ++it) {
            delete (*it).second;
        }
        delete s_specsByCode;
    }

    char unk0[0];  // no storage (the pointers are the file's first .sbss words)
} s_specsCleanup;

static bool typecodeLess(const ResourceSpec* first, const ResourceSpec* second);

// A type by code, which must exist (no return after the error: the value stays in r3 for the
// path that skips it, and nothing calls this)
// 0x80172468
ResourceSpec* getResourceSpec(unsigned long typecode)
{
    ResourceSpec* spec = (*s_specsByCode)[typecode];
    if (spec) {
        return spec;
    }
    fatalError("unknown resource typecode: %.4s", &typecode);
}

// 0x80172548
// A type by code
ResourceSpec* findResourceSpec(unsigned long typecode)
{
    return (*s_specsByCode)[typecode];
}

// 0x8017260C
void registerResourceSpec(unsigned long typecode, int version, int alignment)
{
    if (!s_specsByCode) {
        s_specsByCode = new SpecMap(20);
        s_sortedSpecs = new std::vector<ResourceSpec*>;
        s_sortedSpecs->reserve(20);
    }
    ResourceSpec* old = (*s_specsByCode)[typecode];
    if (old) {
        ELEM_ASSERT(88, old->typecode==typecode);
        ELEM_ASSERT_MSG(89, old->version==version, "inconsistent resource spec");
        ELEM_ASSERT_MSG(90, old->alignment==alignment, "inconsistent resource spec");
    } else {
        ResourceSpec* spec = new ResourceSpec(typecode, version, alignment);
        (*s_specsByCode)[typecode] = spec;
        s_sortedSpecs->push_back(spec);
        std::sort(s_sortedSpecs->begin(), s_sortedSpecs->end(), typecodeLess);
    }
}


// 0x80173E20
// A type by its place in the sorted list
ResourceSpec* getResourceSpecAt(int index)
{
    if (index >= 0 && (unsigned int)index < s_sortedSpecs->size()) {
        return (*s_sortedSpecs)[index];
    }
    return 0;
}

// 0x80173E58
static bool typecodeLess(const ResourceSpec* first, const ResourceSpec* second)
{
    return first->typecode < second->typecode;
}

#include "elem/unk_static88.h"
