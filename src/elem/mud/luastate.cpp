#line 2 "c:/ad/jack/src/elem/mud/luastate.cpp"
// The file name is made up (the original's isn't known).
// The engine's Lua state: creation, the doresource and dprint functions, and running script
// resources ('lua!').
#include "elem/macros.h"
#include <new>
#include "elem/mud/elua.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"
extern "C" {
#include "lua/lualib.h"
}

ELEM_RESTYPE(FOURCC('l', 'u', 'a', '!'), 0, 4);

lua_State* g_luaState;

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void registerGameState(lua_State* L);
void registerOptions(lua_State* L);
void registerSoundFunctions(lua_State* L);

int registerEngineFunctions(lua_State* L);
static unsigned long* findScript(const char* name, ResourceSet* set);

// 0x80108BE8
void createLuaState()
{
    lua_State* L = lua_open();
    g_luaState = L;
    luaopen_base(L);
    luaopen_string(L);
    luaopen_table(L);
    luaopen_math(L);
    luaopen_debug(L);
    registerEngineFunctions(L);
    lua_pushstring(L, "registry");
    lua_pushvalue(L, LUA_REGISTRYINDEX);
    lua_settable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "platform");
    lua_pushstring(L, "gamecube");
    lua_settable(L, LUA_GLOBALSINDEX);
    lua_settop(L, 0);
}

// 0x80108CA4
// Runs a script resource (its size, its offset, then the text)
int runScript(lua_State* L, const char* name)
{
    unsigned long* script = findScript(name, 0);
    if (!script) {
        return 2;
    }
    int status = luaL_loadbuffer(L, script[1] + 4 + (const char*)script, script[0], name);
    if (status == 0) {
        int base = lua_gettop(L);
        lua_pushliteral(L, "_TRACEBACK");
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_insert(L, base);
        status = lua_pcall(L, 0, LUA_MULTRET, base);
        lua_remove(L, base);
    }
    if (status != 0) {
        fatalError("   ... error: %s\n", lua_tostring(L, -1));
    }
    lua_setgcthreshold(L, 0);
    lua_settop(L, 0);
    return 0;
}

static int luaDoResource(lua_State* L);
static int luaDprint(lua_State* L);

// 0x80108DB0
// Registers the engine's Lua functions
int registerEngineFunctions(lua_State* L)
{
    lua_register(L, "doresource", luaDoResource);
    lua_register(L, "dprint", luaDprint);
    registerGameState(L);
    registerOptions(L);
    registerSoundFunctions(L);
    return 0;
}

// 0x80108E50
// doresource(name): runs a script resource and returns its results
static int luaDoResource(lua_State* L)
{
    const char* name = luaL_optstring(L, 1, 0);
    if (!name) {
        return luaL_error(L, "doresource() requires a resource name");
    }
    unsigned long* script = findScript(name, 0);
    if (!script) {
        return luaL_error(L, "script resource '%s' not found", name);
    }
    if (luaL_loadbuffer(L, script[1] + 4 + (const char*)script, script[0], name) != 0) {
        lua_error(L);
    }
    lua_call(L, 0, LUA_MULTRET);
    return lua_gettop(L) - 1;
}

// 0x80108F20
// dprint(...): a debug print (compiled out; the arguments are still converted)
static int luaDprint(lua_State* L)
{
    int count = lua_gettop(L);
    for (int i = 1; i <= count; i++) {
        lua_tostring(L, i);
    }
    return 0;
}

// 0x80108F78
static unsigned long* findScript(const char* name, ResourceSet* fileSet)
{
    return (unsigned long*)findResource(name, FOURCC('l', 'u', 'a', '!'), fileSet);
}

#include "elem/unk_static88.h"
