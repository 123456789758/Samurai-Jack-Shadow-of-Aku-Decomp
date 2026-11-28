#ifndef ELEM_BENT_UNK_80193B24_H
#define ELEM_BENT_UNK_80193B24_H
// The lookup2 string hash and the functors of the hash maps keyed by C strings. They are one type
// in every file: elem/mud/unk_800FEB80.cpp's map calls the template copies of
// jackmain/unk_800855A8.cpp (the first ones). All names are placeholders (see CLAUDE.md).
#include <string.h>

unsigned long fn_80193B24(const unsigned char* s, unsigned long n, unsigned long seed);  // lookup2 hash

struct Struct_800855A8_Hash {
    unsigned long operator()(const char* s) const { return fn_80193B24((const unsigned char*)s, strlen(s), 0); }
};

struct Struct_800855A8_Eq {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) == 0; }
};

#endif
