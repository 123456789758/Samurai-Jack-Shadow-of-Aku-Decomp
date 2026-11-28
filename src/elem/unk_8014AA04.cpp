#line 2 "c:/ad/jack/src/elem/unk_8014AA04.cpp"
// A set of simulated objects that owns them. All names are placeholders (see CLAUDE.md).
#include <new>
#include <set>
#include "elem/unk_80149CAC.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);

class Class_8014AA04 {
public:
    void fn_8014AA04(Class_80149CAC* o);  // removes one
    void fn_8014B7DC(Class_80149CAC* o);  // adds one
    void fn_8014B83C();                   // deletes them all

    std::set<Class_80149CAC*> unk0;
};

// Defined first (deferred): its set templates come before the erase's.
void Class_8014AA04::fn_8014B7DC(Class_80149CAC* o)
{
    std::pair<std::set<Class_80149CAC*>::iterator, bool> r;  // unused
    r = unk0.insert(o);
}

void Class_8014AA04::fn_8014AA04(Class_80149CAC* o)
{
    unk0.erase(unk0.find(o));
}

void Class_8014AA04::fn_8014B83C()
{
    std::set<Class_80149CAC*>::iterator it = unk0.begin();
    while (it != unk0.end()) {
        Class_80149CAC* o = *it;
        ++it;
        if (o) {
            delete o;
        }
    }
}

#include "elem/unk_static48.h"
