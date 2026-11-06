#line 2 "c:/ad/jack/src/elem/bent/unk_80182A08.cpp"
// A list of labels at 3D positions (text, color, position). All names are placeholders (see
// CLAUDE.md).
#include <new>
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

static inline Class_80194800_Vec operator*(const Class_80194800_Vec& p, const Class_80194800_Mat& m)
{
    Class_80194800_Vec r;
    fn_80195C18(m, p, r);
    return r;
}

void fn_80182A08(std::vector<Class_80182A08_Entry>& list, const Class_80194800_Vec& p, const char* name,
                 const Class_80182A08_Color& c, const Class_80194800_Mat& m)
{
    list.push_back(Class_80182A08_Entry(p * m, c, name));
}

Class_80182A08_Color lbl_80389214(1.0f, 1.0f, 1.0f, 1.0f);
Class_80194800_Mat lbl_80389224 = lbl_8038AE7C;

std::vector<Class_80182A08_Entry>& fn_8018310C()
{
    static std::vector<Class_80182A08_Entry> lbl_80389204;
    return lbl_80389204;
}
