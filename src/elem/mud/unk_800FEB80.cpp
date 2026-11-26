#line 2 "c:/ad/jack/src/elem/mud/unk_800FEB80.cpp"
// Named categories (collision groups): a hash map from names to bits, and parsing a list of names.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <hash_map>
#include "elem/bent/unk_80191A1C.h"

unsigned long fn_80193B24(const unsigned char* s, unsigned long n, unsigned long seed);  // lookup2 hash

struct Struct_800FEB80_Hash {
    unsigned long operator()(const char* s) const { return fn_80193B24((const unsigned char*)s, strlen(s), 0); }
};

struct Struct_800FEB80_Eq {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) == 0; }
};

typedef std::hash_map<const char*, unsigned long, Struct_800FEB80_Hash, Struct_800FEB80_Eq> Map_800FEB80;

static Map_800FEB80 lbl_8035A41C;

void fn_800FEB80(const char* name, unsigned long bits)
{
    // NON-MATCHING: first draft
    lbl_8035A41C[name] = bits;
}

void fn_800FEC74()
{
    // NON-MATCHING: first draft
    lbl_8035A41C["player"] = 0x1000000;
    lbl_8035A41C["camera"] = 0x2000000;
    lbl_8035A41C["thing"] = 0x4000000;
    lbl_8035A41C["obstacle"] = 0x20000000;
    lbl_8035A41C["none"] = 0;
    lbl_8035A41C["all"] = 0x7FFFFFFF;
}

// The bits of a list of names separated by spaces (0x80000000 for an unknown name)
unsigned long fn_800FF15C(const char* s)
{
    // NON-MATCHING: first draft
    if (!s) {
        return 0;
    }
    unsigned long bits = 0;
    for (;;) {
        while (*s == ' ') {
            s++;
        }
        unsigned long n = strcspn(s, " ");
        if (n == 0) {
            break;
        }
        char name[0x104];
        fn_80191BC0(name, s, n + 1 < sizeof(name) ? n + 1 : sizeof(name));
        s += n;
        Map_800FEB80::iterator it = lbl_8035A41C.find(name);
        if (it == lbl_8035A41C.end()) {
            bits |= 0x80000000;
        } else {
            bits |= (*it).second;
        }
    }
    return bits;
}
