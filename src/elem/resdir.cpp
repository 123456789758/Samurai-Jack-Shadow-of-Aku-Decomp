#line 2 "c:/ad/jack/src/elem/resdir.cpp"
// The file name is made up (the original's isn't known).
// Lookups in resource directories ('minf'): by name (linear or binary search) and by type. Offsets
// in the directories are self-relative; 1 means none. The names are made up. The functions read
// the headers through casts of the data: the address arithmetic's grouping is the original's.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('m', 'i', 'n', 'f'), 1, 8);

// What a self-relative offset points to
static inline const char* relative(const int* off)
{
    return (const char*)off + *off;
}

// 1 is the null offset
static inline const char* relativeOrNull(const int* off)
{
    return *off == 1 ? 0 : relative(off);
}

// A directory's header (after its first word)
struct RelativeTable {
    const int* begin() const { return (const int*)((const char*)&mOffset + mOffset); }
    const int& operator[](int i) const { return begin()[i]; }

    /* 0x0 */ int mCount;
    /* 0x4 */ int mOffset;  // the table (self-relative)
};

// 0x80170590
// A directory of offsets to entries that start with their name's offset
void* findInDirectory(char* data, const char* name)
{
    int count = *(int*)(data + 4);
    for (int i = 0; i < count; i++) {
        const RelativeTable* header = (const RelativeTable*)(data + 4);
        const int* table = header->begin();
        const int* entry = (const int*)((const char*)&table[i] + table[i]);
        if (strcmp(name, relative(entry)) == 0) {
            return (void*)relativeOrNull(&(*header)[i]);
        }
    }
    return 0;
}

// 0x80170688
void* findInDirectoryById(char* data, int id)
{
    int count = *(int*)(data + 4);
    for (int i = 0; i < count; i++) {
        int* table = (int*)(data + (*(int*)(data + 8) + 8));
        int off = table[i];
        char* entry = (char*)&table[i] + off;
        if (*(int*)(entry + 8) == id) {
            if (off == 1) {
                return 0;
            }
            return entry;
        }
    }
    return 0;
}

// An entry of the sorted directories
struct ListEntry {
    /* 0x0 */ int mName;  // self-relative
    /* 0x4 */ int unk4;
    /* 0x8 */ int mType;
};

// 0x801706EC
// A sorted array of entries
void* findSorted(int* data, const char* name)
{
    const RelativeTable* header = (const RelativeTable*)data;
    int lo = 0;
    int hi = header->mCount;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        const ListEntry* entries = (const ListEntry*)header->begin();
        int order = strcmp(name, (const char*)&entries[mid] + entries[mid].mName);
        if (order == 0) {
            return (void*)&((const ListEntry*)header->begin())[mid];
        }
        if (order > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return 0;
}

// 0x80170788
// The same, 8 bytes into a list
void* findInList(char* data, const char* name)
{
    int lo = 0;
    int hi = *(int*)(data + 8);
    while (lo < hi) {
        const RelativeTable* header = (const RelativeTable*)(data + 8);
        int mid = (lo + hi) >> 1;
        const ListEntry* entries = (const ListEntry*)header->begin();
        int order = strcmp(name, (const char*)&entries[mid] + entries[mid].mName);
        if (order == 0) {
            return (void*)&((const ListEntry*)header->begin())[mid];
        }
        if (order > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return 0;
}

// 0x80170828
// The next entry of a type after from (or the first)
void* findNextOfType(char* data, int type, char* from)
{
    const ListEntry* entry = (const ListEntry*)from;
    if (!entry) {
        entry = (const ListEntry*)((const RelativeTable*)(data + 8))->begin();
    } else {
        entry++;
    }
    const ListEntry* end =
        (const ListEntry*)((const RelativeTable*)(data + 8))->begin() +
        *(int*)(data + 8);
    for (; entry != end; entry++) {
        if (entry->mType == type) {
            return (void*)entry;
        }
    }
    return 0;
}
