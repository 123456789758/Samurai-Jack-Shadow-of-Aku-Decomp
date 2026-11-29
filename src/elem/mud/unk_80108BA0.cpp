#line 2 "c:/ad/jack/src/elem/mud/unk_80108BA0.cpp"
// The engine's Lua state: creation, the doresource and dprint functions, and running script
// resources ('lua!'). All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/elua.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"
extern "C" {
#include "lua/lualib.h"
}

ELEM_RESTYPE('lua!', 0, 4);

lua_State* lbl_803C00A4;


class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void fn_8015A22C(lua_State* L);
void fn_8015A394(lua_State* L);
void fn_8010980C(lua_State* L);

int fn_80108DB0(lua_State* L);
static unsigned long* fn_80108F78(const char* name, Class_8013EA5C* a);

void fn_80108BE8()
{
    lua_State* L = lua_open();
    lbl_803C00A4 = L;
    luaopen_base(L);
    luaopen_string(L);
    luaopen_table(L);
    luaopen_math(L);
    luaopen_debug(L);
    fn_80108DB0(L);
    lua_pushstring(L, "registry");
    lua_pushvalue(L, LUA_REGISTRYINDEX);
    lua_settable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "platform");
    lua_pushstring(L, "gamecube");
    lua_settable(L, LUA_GLOBALSINDEX);
    lua_settop(L, 0);
}

// Runs a script resource
int fn_80108CA4(lua_State* L, const char* name)
{
    unsigned long* b = fn_80108F78(name, 0);
    if (!b) {
        return 2;
    }
    int status = luaL_loadbuffer(L, b[1] + 4 + (const char*)b, b[0], name);
    if (status == 0) {
        int base = lua_gettop(L);
        lua_pushliteral(L, "_TRACEBACK");
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_insert(L, base);
        status = lua_pcall(L, 0, LUA_MULTRET, base);
        lua_remove(L, base);
    }
    if (status != 0) {
        fn_801969F4("   ... error: %s
", lua_tostring(L, -1));
    }
    lua_setgcthreshold(L, 0);
    lua_settop(L, 0);
    return 0;
}

static int fn_80108E50(lua_State* L);
static int fn_80108F20(lua_State* L);

int fn_80108DB0(lua_State* L)
{
    lua_register(L, "doresource", fn_80108E50);
    lua_register(L, "dprint", fn_80108F20);
    fn_8015A22C(L);
    fn_8015A394(L);
    fn_8010980C(L);
    return 0;
}

static int fn_80108E50(lua_State* L)
{
    const char* name = luaL_optstring(L, 1, 0);
    if (!name) {
        return luaL_error(L, "doresource() requires a resource name");
    }
    unsigned long* b = fn_80108F78(name, 0);
    if (!b) {
        return luaL_error(L, "script resource '%s' not found", name);
    }
    if (luaL_loadbuffer(L, b[1] + 4 + (const char*)b, b[0], name) != 0) {
        lua_error(L);
    }
    lua_call(L, 0, LUA_MULTRET);
    return lua_gettop(L) - 1;
}

// Debug print (compiled out; the arguments are still converted)
static int fn_80108F20(lua_State* L)
{
    int n = lua_gettop(L);
    for (int i = 1; i <= n; i++) {
        lua_tostring(L, i);
    }
    return 0;
}

static unsigned long* fn_80108F78(const char* name, Class_8013EA5C* a)
{
    return (unsigned long*)fn_8013C9B0(name, 'lua!', a);
}

#include "elem/unk_static88.h"
