#line 2 "c:/ad/jack/src/elem/mud/unk_801097B0.cpp"
// The Lua functions play_sound and set_ducking_parameters, and a 'wave' resource lookup.
#include "elem/macros.h"
#include <new>
#include "elem/mud/elua.h"
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

class ResourceSet;
struct SoundData;  // a sound
class Class_800F04A4;

SoundData* fn_8006CAE0(const char* name, ResourceSet* a);  // a 'sdta' resource
int playSoundOnce(const SoundData* d, unsigned long flags, Class_800F04A4* c, const Vec& p);  // plays it
void setDuckingParameters(float attenuation, float activateRate, float deactivateRate);
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource

static int luaPlaySound(lua_State* L);
static int luaSetDuckingParameters(lua_State* L);

// 0x8010980C
void registerSoundFunctions(lua_State* L)
{
    lua_register(L, "play_sound", luaPlaySound);
    lua_register(L, "set_ducking_parameters", luaSetDuckingParameters);
}

// 0x80109890
// play_sound(name)
static int luaPlaySound(lua_State* L)
{
    const char* name = lua_tostring(L, 1);
    if (name) {
        SoundData* sound = fn_8006CAE0(name, 0);
        if (sound) {
            playSoundOnce(sound, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    return 0;
}

// 0x801098F8
// set_ducking_parameters(a, b, c)
static int luaSetDuckingParameters(lua_State* L)
{
    float first = lua_tonumber(L, 1);
    float second = lua_tonumber(L, 2);
    setDuckingParameters(first, second, lua_tonumber(L, 3));
    return 0;
}

// 0x8010996C
void* findWave(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), fileSet);
}
