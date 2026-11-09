#line 2 "c:/ad/jack/src/elem/unk_8015A394.cpp"
// The Lua global "options": its fields are the debug settings (elem/bent/unk_801831B8.cpp). All
// names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/elua.h"

// A setting (elem/bent/unk_801831B8.cpp)
class Class_80184180 {
public:
    void fn_801841AC(int v);  // sets it

    const char* unk0;  // name
    int unk4;  // value
};

Class_80184180* fn_801839F8(const char* name);  // finds one

static int fn_8015A460(lua_State* L)
{
    // NON-MATCHING: first draft
    Class_80184180* s = fn_801839F8(lua_tostring(L, 2));
    if (!s) {
        return 0;
    }
    lua_pushnumber(L, (float)s->unk4);
    return 1;
}

static int fn_8015A4D8(lua_State* L)
{
    const char* name = lua_tostring(L, 2);
    float v = lua_tonumber(L, 3);
    Class_80184180* s = fn_801839F8(name);
    if (s) {
        s->fn_801841AC((int)v);
        return 0;
    }
    return luaL_error(L, "attempt to set unknown debug option '%s'", name);
}

void fn_8015A394(lua_State* L)
{
    lua_settop(L, 0);
    lua_pushstring(L, "options");
    lua_newuserdata(L, 0);
    lua_newtable(L);
    lua_pushstring(L, "__index");
    lua_pushcfunction(L, fn_8015A460);
    lua_settable(L, -3);
    lua_pushstring(L, "__newindex");
    lua_pushcfunction(L, fn_8015A4D8);
    lua_settable(L, -3);
    lua_setmetatable(L, -2);
    lua_settable(L, LUA_GLOBALSINDEX);
}
