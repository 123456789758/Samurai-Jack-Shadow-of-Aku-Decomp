#line 2 "c:/ad/jack/src/elem/unk_8015A22C.cpp"
// The Lua global "gamestate": reading or writing one of its fields reads or writes the shared
// variable of that name. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/elua.h"
#include "elem/mud/unk_801053E8.h"

static int fn_8015A2F8(lua_State* L)
{
    // NON-MATCHING: the original recomputes the handle's address (addi r3, r1, 0x8) for both
    // calls; ours keeps it in a saved register (a named local and inline getters give the same)
    lua_pushnumber(L, Class_801053E8(lua_tostring(L, 2)).fn_80105530());
    return 1;
}

static int fn_8015A348(lua_State* L)
{
    const char* name = lua_tostring(L, 2);
    Class_801053E8::fn_801054EC(name, lua_tonumber(L, 3));
    return 0;
}

void fn_8015A22C(lua_State* L)
{
    lua_settop(L, 0);
    lua_pushstring(L, "gamestate");
    lua_newuserdata(L, 0);
    lua_newtable(L);
    lua_pushstring(L, "__index");
    lua_pushcfunction(L, fn_8015A2F8);
    lua_settable(L, -3);
    lua_pushstring(L, "__newindex");
    lua_pushcfunction(L, fn_8015A348);
    lua_settable(L, -3);
    lua_setmetatable(L, -2);
    lua_settable(L, LUA_GLOBALSINDEX);
}
