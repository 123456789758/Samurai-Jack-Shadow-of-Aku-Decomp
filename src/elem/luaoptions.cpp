#line 2 "c:/ad/jack/src/elem/luaoptions.cpp"
// The file name is made up (the original's isn't known).
// The Lua global "options": its fields are the debug settings (elem/bent/settings.cpp). The
// names are made up.
#include <new>
#include "elem/mud/elua.h"
#include "elem/settings.h"


// 0x8015A460
static int getOption(lua_State* L)
{
    Setting* setting = findSetting(lua_tostring(L, 2));
    if (setting) {
        lua_pushnumber(L, (float)setting->mValue);
        return 1;
    }
    return 0;
}

// 0x8015A4D8
static int setOption(lua_State* L)
{
    const char* name = lua_tostring(L, 2);
    float value = lua_tonumber(L, 3);
    Setting* setting = findSetting(name);
    if (setting) {
        setting->setValue((int)value);
        return 0;
    }
    return luaL_error(L, "attempt to set unknown debug option '%s'", name);
}

// 0x8015A394
void registerOptions(lua_State* L)
{
    lua_settop(L, 0);
    lua_pushstring(L, "options");
    lua_newuserdata(L, 0);
    lua_newtable(L);
    lua_pushstring(L, "__index");
    lua_pushcfunction(L, getOption);
    lua_settable(L, -3);
    lua_pushstring(L, "__newindex");
    lua_pushcfunction(L, setOption);
    lua_settable(L, -3);
    lua_setmetatable(L, -2);
    lua_settable(L, LUA_GLOBALSINDEX);
}
