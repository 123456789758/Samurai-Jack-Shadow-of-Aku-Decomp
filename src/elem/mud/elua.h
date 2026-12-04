#ifndef ELEM_MUD_ELUA_H
#define ELEM_MUD_ELUA_H
// The file name is made up (the original's isn't known).
// The engine's Lua state (Lua 5.0 with float numbers, see src/lua/luauser.h). The names are made
// up, and the unmatched functions keep their address names.
#include "lua/luauser.h"
extern "C" {
#include "lua/lua.h"
#include "lua/lauxlib.h"
}

extern lua_State* g_luaState;

#endif
