#line 2 "c:/ad/jack/src/elem/mud/configtable.cpp"
// A Lua table held by a registry reference (the globals, a table on the stack, or one reached by
// a dotted path), and its values by key or by index, with defaults. Built at -O2 (its small
// functions are in source order). It has no <new>, so no "bad_alloc" either, and it uses Lua
// 4's reference macros (lua_ref, lua_getref, lua_unref). All names are placeholders (see
// CLAUDE.md).
#include "elem/mud/elua.h"
#include "elem/bent/debug.h"

// The assert's text is the expanded condition
#define CONFIGTABLE_ASSERT(cond) ELEM_ASSERT(cond)

class Class_800FBE84 {
public:
    Class_800FBE84();  // the globals
    Class_800FBE84(lua_State* L, int stkid);  // the table at stkid, which is the top
    Class_800FBE84(const char* path);  // a table in the globals
    Class_800FBE84(const Class_800FBE84& t, const char* path);  // a table in t
    ~Class_800FBE84();
    int fn_800FBD6C(const char* path);  // goes down a dotted path of tables
    void fn_800FC078();  // the globals
    int fn_800FC0D4(const char* path);  // a table in the globals
    int fn_800FC140(const char* key, int def);
    float fn_800FC214(const char* key, float def);
    const char* fn_800FC2A4(const char* key, const char* def);
    int fn_800FC338();
    int fn_800FC3C4(int i);  // 0 none, 1 string, 2 number, 3 boolean, 4 table
    int fn_800FC48C(int i, int def);
    float fn_800FC51C(int i, float def);
    const char* fn_800FC5A4(int i, const char* def);

    int unk0;  // registry reference
};

int Class_800FBE84::fn_800FBD6C(const char* path)
{
    int ok = 1;
    int top = lua_gettop(lbl_803C00A4);
    while (*path) {
        int n = 0;
        while (path[n] != 0 && path[n] != '.') {
            n++;
        }
        lua_getref(lbl_803C00A4, unk0);
        lua_pushlstring(lbl_803C00A4, path, n);
        lua_gettable(lbl_803C00A4, -2);
        if (lua_istable(lbl_803C00A4, -1)) {
            if (unk0) {
                lua_unref(lbl_803C00A4, unk0);
            }
            unk0 = lua_ref(lbl_803C00A4, 1);
            lua_settop(lbl_803C00A4, -2);
        } else {
            ok = 0;
            break;
        }
        path += n;
        if (*path == '.') {
            path++;
        }
    }
    lua_settop(lbl_803C00A4, top);
    return ok;
}

Class_800FBE84::Class_800FBE84() : unk0(0)
{
    fn_800FC078();
}

Class_800FBE84::Class_800FBE84(lua_State* L, int stkid) : unk0(0)
{
#line 35
    CONFIGTABLE_ASSERT(lua_istable(L, stkid));
    unk0 = lua_ref(L, stkid);
}

Class_800FBE84::Class_800FBE84(const char* path) : unk0(0)
{
    fn_800FC0D4(path);
}

Class_800FBE84::Class_800FBE84(const Class_800FBE84& t, const char* path) : unk0(0)
{
    lua_getref(lbl_803C00A4, t.unk0);
    unk0 = lua_ref(lbl_803C00A4, 1);
    if (path) {
        fn_800FBD6C(path);
    }
}

Class_800FBE84::~Class_800FBE84()
{
    if (unk0) {
        lua_unref(lbl_803C00A4, unk0);
    }
}

void Class_800FBE84::fn_800FC078()
{
    if (unk0) {
        lua_unref(lbl_803C00A4, unk0);
    }
    lua_pushvalue(lbl_803C00A4, LUA_GLOBALSINDEX);
    unk0 = lua_ref(lbl_803C00A4, 1);
}

int Class_800FBE84::fn_800FC0D4(const char* path)
{
    if (unk0) {
        lua_unref(lbl_803C00A4, unk0);
    }
    lua_pushvalue(lbl_803C00A4, LUA_GLOBALSINDEX);
    unk0 = lua_ref(lbl_803C00A4, 1);
    return fn_800FBD6C(path);
}

int Class_800FBE84::fn_800FC140(const char* key, int def)
{
    lua_getref(lbl_803C00A4, unk0);
    lua_pushstring(lbl_803C00A4, key);
    lua_gettable(lbl_803C00A4, -2);
    if (lua_type(lbl_803C00A4, -1) == LUA_TBOOLEAN) {
        def = lua_toboolean(lbl_803C00A4, -1) != 0;
    } else if (lua_isnumber(lbl_803C00A4, -1)) {
        def = lua_tonumber(lbl_803C00A4, -1) != 0.0f;
    }
    lua_settop(lbl_803C00A4, -3);
    return def;
}

float Class_800FBE84::fn_800FC214(const char* key, float def)
{
    lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, unk0);
    lua_pushstring(lbl_803C00A4, key);
    lua_gettable(lbl_803C00A4, -2);
    if (lua_isnumber(lbl_803C00A4, -1)) {
        def = lua_tonumber(lbl_803C00A4, -1);
    }
    lua_settop(lbl_803C00A4, -3);
    return def;
}

const char* Class_800FBE84::fn_800FC2A4(const char* key, const char* def)
{
    lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, unk0);
    lua_pushstring(lbl_803C00A4, key);
    lua_gettable(lbl_803C00A4, -2);
    const char* s;
    if (lua_isstring(lbl_803C00A4, -1)) {
        s = lua_tostring(lbl_803C00A4, -1);
    } else {
        s = def;
    }
    lua_settop(lbl_803C00A4, -3);
    return s;
}

int Class_800FBE84::fn_800FC338()
{
    lua_State* L = lbl_803C00A4;
    int n = 0;
    int top = lua_gettop(L);
    lua_rawgeti(L, LUA_REGISTRYINDEX, unk0);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        lua_settop(L, -2);
        n++;
    }
    lua_settop(L, top);
    return n;
}

int Class_800FBE84::fn_800FC3C4(int i)
{
    int type = 0;
    lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, unk0);
    lua_rawgeti(lbl_803C00A4, -1, i + 1);
    if (lua_isnumber(lbl_803C00A4, -1)) {
        type = 2;
    } else if (lua_isstring(lbl_803C00A4, -1)) {
        type = 1;
    } else if (lua_type(lbl_803C00A4, -1) == LUA_TBOOLEAN) {
        type = 3;
    } else if (lua_type(lbl_803C00A4, -1) == LUA_TTABLE) {
        type = 4;
    }
    lua_settop(lbl_803C00A4, -3);
    return type;
}

int Class_800FBE84::fn_800FC48C(int i, int def)
{
    lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, unk0);
    lua_rawgeti(lbl_803C00A4, -1, i + 1);
    if (lua_type(lbl_803C00A4, -1) == LUA_TBOOLEAN) {
        def = lua_toboolean(lbl_803C00A4, -1) != 0;
    }
    lua_settop(lbl_803C00A4, -2);  // the table stays on the stack
    return def;
}

float Class_800FBE84::fn_800FC51C(int i, float def)
{
    lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, unk0);
    lua_rawgeti(lbl_803C00A4, -1, i + 1);
    if (lua_isnumber(lbl_803C00A4, -1)) {
        def = lua_tonumber(lbl_803C00A4, -1);
    }
    lua_settop(lbl_803C00A4, -3);
    return def;
}

const char* Class_800FBE84::fn_800FC5A4(int i, const char* def)
{
    lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, unk0);
    lua_rawgeti(lbl_803C00A4, -1, i + 1);
    const char* s;
    if (lua_isstring(lbl_803C00A4, -1)) {
        s = lua_tostring(lbl_803C00A4, -1);
    } else {
        s = def;
    }
    lua_settop(lbl_803C00A4, -2);  // the table stays on the stack
    return s;
}
