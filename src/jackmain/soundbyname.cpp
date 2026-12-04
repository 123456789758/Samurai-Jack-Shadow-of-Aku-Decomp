#line 2 "c:/ad/jack/src/jackmain/soundbyname.cpp"
// The file name is made up (the original's isn't known).
// Sounds by name: loads one and plays it. The names are made up, and the unmatched functions keep
// their address names.
#include "elem/macros.h"
#include <new>
#include "elem/bent/vecmath.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

class ResourceSet;
class SoundBus;
struct SoundData;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
int playSoundOnce(const SoundData* d, unsigned long flags, SoundBus* c, const Vec& p);
void playSoundData(const SoundData* d);
void* findSound(const char* name, ResourceSet* a);

// 0x8006CA6C
void playSoundByName(const char* name)  // plays a sound
{
    const SoundData* sound = (const SoundData*)findSound(name, 0);
    if (sound) {
        playSoundData(sound);
    }
}

// 0x8006CA9C
void playSoundData(const SoundData* sound)
{
    playSoundOnce(sound, 1, 0, Vec(0.0f, 0.0f, 0.0f));
}

// 0x8006CAE0
void* findSound(const char* name, ResourceSet* files)  // a sound
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), files);
}
