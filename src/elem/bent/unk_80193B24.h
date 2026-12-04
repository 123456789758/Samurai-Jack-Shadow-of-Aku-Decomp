#ifndef ELEM_BENT_UNK_80193B24_H
#define ELEM_BENT_UNK_80193B24_H
// The lookup2 string hash and the functors of the hash maps keyed by C strings. They are one type
// in every file: elem/mud/unk_800FEB80.cpp's map calls the template copies of
// jackmain/unk_800855A8.cpp (the first ones).
#include <string.h>

unsigned long hashLookup2(const unsigned char* key, unsigned long length, unsigned long seed);

struct CStringHash {
    unsigned long operator()(const char* str) const { return hashLookup2((const unsigned char*)str, strlen(str), 0); }
};

struct CStringEqual {
    bool operator()(const char* left, const char* right) const { return strcmp(left, right) == 0; }
};

#endif
