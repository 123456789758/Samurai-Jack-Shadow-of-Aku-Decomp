#ifndef ELEM_BENT_UNK_80182A08_H
#define ELEM_BENT_UNK_80182A08_H
// A list of labels at 3D positions (elem/bent/unk_80182A08.cpp). All names are placeholders (see
// CLAUDE.md).
#include <vector>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80191A1C.h"

class Class_80182A08_Color {
public:
    Class_80182A08_Color(float r, float g, float b, float a)
    {
        unk0 = r;
        unk4 = g;
        unk8 = b;
        unkC = a;
    }
    Class_80182A08_Color(const Class_80182A08_Color& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
        unkC = o.unkC;
    }

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

class Class_80182A08_String {
public:
    Class_80182A08_String(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, 80);
        } else {
            unk0[0] = 0;
        }
    }
    Class_80182A08_String(const Class_80182A08_String& o)
    {
        if (o.unk0) {
            fn_80191BC0(unk0, o.unk0, 80);
        } else {
            unk0[0] = 0;
        }
    }

    ~Class_80182A08_String() {}

    char unk0[80];
};

class Class_80182A08_Entry {
public:
    Class_80182A08_Entry(Class_80194800_Vec p, Class_80182A08_Color c, const char* name)
        : unk0(p), unkC(c), unk1C(name)
    {
    }

    Class_80194800_Vec unk0;
    Class_80182A08_Color unkC;
    Class_80182A08_String unk1C;
};

void fn_80182A08(std::vector<Class_80182A08_Entry>& list, const Class_80194800_Vec& p, const char* name,
                 const Class_80182A08_Color& c, const Class_80194800_Mat& m);
std::vector<Class_80182A08_Entry>& fn_8018310C();

#endif
