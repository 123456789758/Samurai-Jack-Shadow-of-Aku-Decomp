#line 2 "c:/ad/jack/src/elem/luagamestate.cpp"
// The file name is made up (the original's isn't known).
// The Lua global "gamestate": reading or writing one of its fields reads or writes the shared
// variable of that name. The names are made up.
#include <new>
#include "elem/mud/elua.h"
#include "elem/mud/sharedvar.h"

// 0x8015A2F8
static int getGameStateField(lua_State* L)
{
    lua_pushnumber(L, SharedVarHandle(lua_tostring(L, 2)).get());
    return 1;
}

// 0x8015A348
static int setGameStateField(lua_State* L)
{
    const char* name = lua_tostring(L, 2);
    SharedVarHandle::setNamed(name, lua_tonumber(L, 3));
    return 0;
}

// 0x8015A22C
void registerGameState(lua_State* L)
{
    lua_settop(L, 0);
    lua_pushstring(L, "gamestate");
    lua_newuserdata(L, 0);
    lua_newtable(L);
    lua_pushstring(L, "__index");
    lua_pushcfunction(L, getGameStateField);
    lua_settable(L, -3);
    lua_pushstring(L, "__newindex");
    lua_pushcfunction(L, setGameStateField);
    lua_settable(L, -3);
    lua_setmetatable(L, -2);
    lua_settable(L, LUA_GLOBALSINDEX);
}
