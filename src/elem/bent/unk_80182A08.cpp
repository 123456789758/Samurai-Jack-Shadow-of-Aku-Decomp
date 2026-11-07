#line 2 "c:/ad/jack/src/elem/bent/unk_80182A08.cpp"
// A list of labels at 3D positions (text, color, position). All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <vector>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/bent/unk_80182A08.h"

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
