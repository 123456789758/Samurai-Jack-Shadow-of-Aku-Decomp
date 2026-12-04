#line 2 "c:/ad/jack/src/elem/mud/configtable.cpp"
// A Lua table held by a registry reference (the globals, a table on the stack, or one reached by
// a dotted path), and its values by key or by index, with defaults. Built at -O2 (its small
// functions are in source order). It has no <new>, so no "bad_alloc" either, and it uses Lua
// 4's reference macros (lua_ref, lua_getref, lua_unref).
#include "elem/mud/elua.h"
#include "elem/bent/debug.h"

// The assert's text is the expanded condition
#define CONFIGTABLE_ASSERT(line, cond) ELEM_ASSERT(line, cond)

class ConfigTable {
public:
    ConfigTable();  // the globals
    ConfigTable(lua_State* L, int stkid);  // the table at stkid, which is the top (stkid: real (assert))
    ConfigTable(const char* path);  // a table in the globals
    ConfigTable(const ConfigTable& parent, const char* path);  // a table in parent
    ~ConfigTable();
    int descend(const char* path);  // down a dotted path of tables; 0 if one is missing
    void setGlobals();
    int setGlobalTable(const char* path);
    int getBool(const char* key, int def);
    float getFloat(const char* key, float def);
    const char* getString(const char* key, const char* def);
    int getSize();  // the number of entries
    int getType(int index);  // 0 none, 1 string, 2 number, 3 boolean, 4 table
    int getBoolAt(int index, int def);
    float getFloatAt(int index, float def);
    const char* getStringAt(int index, const char* def);

    /* 0x00 */ int mRef;  // the table's registry reference
};

// 0x800FBD6C
int ConfigTable::descend(const char* path)
{
    int found = 1;
    int top = lua_gettop(g_luaState);
    while (*path) {
        int length = 0;
        while (path[length] != 0 && path[length] != '.') {
            length++;
        }
        lua_getref(g_luaState, mRef);
        lua_pushlstring(g_luaState, path, length);
        lua_gettable(g_luaState, -2);
        if (lua_istable(g_luaState, -1)) {
            if (mRef) {
                lua_unref(g_luaState, mRef);
            }
            mRef = lua_ref(g_luaState, 1);
            lua_settop(g_luaState, -2);
        } else {
            found = 0;
            break;
        }
        path += length;
        if (*path == '.') {
            path++;
        }
    }
    lua_settop(g_luaState, top);
    return found;
}

// 0x800FBE84
ConfigTable::ConfigTable() : mRef(0)
{
    setGlobals();
}

// 0x800FBEBC
ConfigTable::ConfigTable(lua_State* L, int stkid) : mRef(0)
{
    CONFIGTABLE_ASSERT(35, lua_istable(L, stkid));
    mRef = lua_ref(L, stkid);
}

// 0x800FBF80
ConfigTable::ConfigTable(const char* path) : mRef(0)
{
    setGlobalTable(path);
}

// 0x800FBFB8
ConfigTable::ConfigTable(const ConfigTable& parent, const char* path) : mRef(0)
{
    lua_getref(g_luaState, parent.mRef);
    mRef = lua_ref(g_luaState, 1);
    if (path) {
        descend(path);
    }
}

// 0x800FC024
ConfigTable::~ConfigTable()
{
    if (mRef) {
        lua_unref(g_luaState, mRef);
    }
}

// 0x800FC078
void ConfigTable::setGlobals()
{
    if (mRef) {
        lua_unref(g_luaState, mRef);
    }
    lua_pushvalue(g_luaState, LUA_GLOBALSINDEX);
    mRef = lua_ref(g_luaState, 1);
}

// 0x800FC0D4
int ConfigTable::setGlobalTable(const char* path)
{
    if (mRef) {
        lua_unref(g_luaState, mRef);
    }
    lua_pushvalue(g_luaState, LUA_GLOBALSINDEX);
    mRef = lua_ref(g_luaState, 1);
    return descend(path);
}

// 0x800FC140
int ConfigTable::getBool(const char* key, int def)
{
    lua_getref(g_luaState, mRef);
    lua_pushstring(g_luaState, key);
    lua_gettable(g_luaState, -2);
    if (lua_type(g_luaState, -1) == LUA_TBOOLEAN) {
        def = lua_toboolean(g_luaState, -1) != 0;
    } else if (lua_isnumber(g_luaState, -1)) {
        def = lua_tonumber(g_luaState, -1) != 0.0f;
    }
    lua_settop(g_luaState, -3);
    return def;
}

// 0x800FC214
float ConfigTable::getFloat(const char* key, float def)
{
    lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, mRef);
    lua_pushstring(g_luaState, key);
    lua_gettable(g_luaState, -2);
    if (lua_isnumber(g_luaState, -1)) {
        def = lua_tonumber(g_luaState, -1);
    }
    lua_settop(g_luaState, -3);
    return def;
}

// 0x800FC2A4
const char* ConfigTable::getString(const char* key, const char* def)
{
    lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, mRef);
    lua_pushstring(g_luaState, key);
    lua_gettable(g_luaState, -2);
    const char* value;
    if (lua_isstring(g_luaState, -1)) {
        value = lua_tostring(g_luaState, -1);
    } else {
        value = def;
    }
    lua_settop(g_luaState, -3);
    return value;
}

// 0x800FC338
int ConfigTable::getSize()
{
    lua_State* L = g_luaState;
    int count = 0;
    int top = lua_gettop(L);
    lua_rawgeti(L, LUA_REGISTRYINDEX, mRef);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        lua_settop(L, -2);
        count++;
    }
    lua_settop(L, top);
    return count;
}

// 0x800FC3C4
int ConfigTable::getType(int index)
{
    int type = 0;
    lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, mRef);
    lua_rawgeti(g_luaState, -1, index + 1);
    if (lua_isnumber(g_luaState, -1)) {
        type = 2;
    } else if (lua_isstring(g_luaState, -1)) {
        type = 1;
    } else if (lua_type(g_luaState, -1) == LUA_TBOOLEAN) {
        type = 3;
    } else if (lua_type(g_luaState, -1) == LUA_TTABLE) {
        type = 4;
    }
    lua_settop(g_luaState, -3);
    return type;
}

// 0x800FC48C
int ConfigTable::getBoolAt(int index, int def)
{
    lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, mRef);
    lua_rawgeti(g_luaState, -1, index + 1);
    if (lua_type(g_luaState, -1) == LUA_TBOOLEAN) {
        def = lua_toboolean(g_luaState, -1) != 0;
    }
    //! @bug: pops only the value: the table stays on the Lua stack
    lua_settop(g_luaState, -2);
    return def;
}

// 0x800FC51C
float ConfigTable::getFloatAt(int index, float def)
{
    lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, mRef);
    lua_rawgeti(g_luaState, -1, index + 1);
    if (lua_isnumber(g_luaState, -1)) {
        def = lua_tonumber(g_luaState, -1);
    }
    lua_settop(g_luaState, -3);
    return def;
}

// 0x800FC5A4
const char* ConfigTable::getStringAt(int index, const char* def)
{
    lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, mRef);
    lua_rawgeti(g_luaState, -1, index + 1);
    const char* value;
    if (lua_isstring(g_luaState, -1)) {
        value = lua_tostring(g_luaState, -1);
    } else {
        value = def;
    }
    //! @bug: pops only the value: the table stays on the Lua stack
    lua_settop(g_luaState, -2);
    return value;
}
