#line 2 "c:/ad/jack/src/jackmain/unk_8006CA10.cpp"
// Sounds by name: loads one and plays it. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

class Class_8013EA5C;
class Class_800F04A4;
struct Struct_801500D4_Data;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
int fn_801451FC(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c, const Vec& p);
void fn_8006CA9C(const Struct_801500D4_Data* d);
void* fn_8006CAE0(const char* name, Class_8013EA5C* a);

void fn_8006CA6C(const char* name)  // plays a sound
{
    const Struct_801500D4_Data* d = (const Struct_801500D4_Data*)fn_8006CAE0(name, 0);
    if (d) {
        fn_8006CA9C(d);
    }
}

void fn_8006CA9C(const Struct_801500D4_Data* d)
{
    fn_801451FC(d, 1, 0, Vec(0.0f, 0.0f, 0.0f));
}

void* fn_8006CAE0(const char* name, Class_8013EA5C* a)  // a sound
{
    return fn_8013C9B0(name, 'wave', a);
}
