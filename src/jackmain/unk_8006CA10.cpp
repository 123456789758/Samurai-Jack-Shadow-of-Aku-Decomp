#line 2 "c:/ad/jack/src/jackmain/unk_8006CA10.cpp"
// Sounds by name: loads one and plays it. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

class ResourceSet;
class Class_800F04A4;
struct SoundData;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
int playSoundOnce(const SoundData* d, unsigned long flags, Class_800F04A4* c, const Vec& p);
void fn_8006CA9C(const SoundData* d);
void* fn_8006CAE0(const char* name, ResourceSet* a);

void fn_8006CA6C(const char* name)  // plays a sound
{
    const SoundData* d = (const SoundData*)fn_8006CAE0(name, 0);
    if (d) {
        fn_8006CA9C(d);
    }
}

void fn_8006CA9C(const SoundData* d)
{
    playSoundOnce(d, 1, 0, Vec(0.0f, 0.0f, 0.0f));
}

void* fn_8006CAE0(const char* name, ResourceSet* a)  // a sound
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}
