#ifndef ELEM_MUD_RESOURCEMANAGER_H
#define ELEM_MUD_RESOURCEMANAGER_H
// The resource manager's file name sets (elem/mud/resourcemanager.cpp). All names are placeholders
// (see CLAUDE.md).
#include <string.h>
#include <set>
#include "elem/bent/unk_80191A1C.h"

class Class_8013EA5C;

// A file name
class Class_8013E05C_Name {
public:
    Class_8013E05C_Name() { unk0[0] = 0; }
    Class_8013E05C_Name(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }
    Class_8013E05C_Name(const Class_8013E05C_Name& o)
    {
        if (o.unk0) {
            fn_80191BC0(unk0, o.unk0, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }
    Class_8013E05C_Name& operator+=(const char* s)
    {
        if (s) {
            fn_80191B14(unk0, s, sizeof(unk0));
        }
        return *this;
    }

    char unk0[0x104];
};

struct Struct_8013E05C_Less : public std::binary_function<Class_8013E05C_Name, Class_8013E05C_Name, bool> {
    bool operator()(const Class_8013E05C_Name& a, const Class_8013E05C_Name& b) const
    {
        return strcmp(a.unk0, b.unk0) < 0;
    }
};

typedef std::set<Class_8013E05C_Name, Struct_8013E05C_Less> Set_8035C6C0;

void* fn_8013C9B0(const char* name, unsigned long type, Class_8013EA5C* s);  // finds a resource
void fn_8013CCDC(const Set_8035C6C0& names, int wait);  // makes these files the permanent set
int fn_8013D0B8(Class_8013EA5C* s);  // whether files are still loading
void fn_8013C060();  // packs the default pool

#endif
