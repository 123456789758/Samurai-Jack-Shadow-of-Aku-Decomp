#line 2 "c:/ad/jack/src/elem/mud/unk_801097B0.cpp"
// The Lua functions play_sound and set_ducking_parameters, and a 'wave' resource lookup. All
// names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/elua.h"
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

class Class_8013EA5C;
struct Struct_801500D4_Data;  // a sound
class Class_800F04A4;

Struct_801500D4_Data* fn_8006CAE0(const char* name, Class_8013EA5C* a);  // a 'sdta' resource
int fn_801451FC(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c, const Vec& p);  // plays it
void fn_801537D8(float a, float b, float c);
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource

static int fn_80109890(lua_State* L);
static int fn_801098F8(lua_State* L);

void fn_8010980C(lua_State* L)
{
    lua_register(L, "play_sound", fn_80109890);
    lua_register(L, "set_ducking_parameters", fn_801098F8);
}

static int fn_80109890(lua_State* L)
{
    const char* name = lua_tostring(L, 1);
    if (name) {
        Struct_801500D4_Data* sound = fn_8006CAE0(name, 0);
        if (sound) {
            fn_801451FC(sound, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    return 0;
}

static int fn_801098F8(lua_State* L)
{
    float a = lua_tonumber(L, 1);
    float b = lua_tonumber(L, 2);
    fn_801537D8(a, b, lua_tonumber(L, 3));
    return 0;
}

void* fn_8010996C(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}
