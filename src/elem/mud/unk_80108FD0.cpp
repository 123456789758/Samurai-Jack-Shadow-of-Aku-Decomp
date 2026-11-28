#line 2 "c:/ad/jack/src/elem/mud/unk_80108FD0.cpp"
// Lua access to nodes (userdata handles with __index/__newindex/__gc/__tostring) and the Lua
// script node. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/elua.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('lua!', 0, 4);

// A node type (elem/unk_801708C0.cpp)
class Class_80170984 {
public:
    int* fn_80171D68(const char* name) const;  // an attribute by name
};
void fn_80109AF4(Class_80192DE8* mgr, unsigned char priority, int ref);

// A node's Lua handle: it is in the graph's list until the graph goes away
class Class_80108FD0 : public Class_801960B8_Child {
public:
    Class_80108FD0()
    {
        unk0 = 0;
        unk4 = 0;
    }
    void fn_80108FD0_inline(Class_801960B8* list)
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
        if (list) {
            unk0 = list;
            unk4 = list->unk0;
            list->unk0 = this;
        } else {
            unk0 = 0;
            unk4 = 0;
        }
    }
    Class_8011127C* fn_80108FD0_inline2()
    {
        Class_801960B8* p = unk0;
        return static_cast<Class_8011127C*>(p);
    }

    int unk8;  // the node's index
};

static int lbl_803BF008 = LUA_NOREF;  // the handles' metatable

static int fn_80109624(lua_State* L);
static int fn_8010918C(lua_State* L);
static int fn_80109288(lua_State* L);
static int fn_801095C0(lua_State* L);

// Pushes a handle to the node
void fn_80108FD0(lua_State* L, Class_80110DEC* node)
{
    if (lbl_803BF008 == LUA_NOREF) {
        lua_newtable(L);
        lua_pushstring(L, "__tostring");
        lua_pushcfunction(L, fn_80109624);
        lua_settable(L, -3);
        lua_pushstring(L, "__index");
        lua_pushcfunction(L, fn_8010918C);
        lua_settable(L, -3);
        lua_pushstring(L, "__newindex");
        lua_pushcfunction(L, fn_80109288);
        lua_settable(L, -3);
        lua_pushstring(L, "__gc");
        lua_pushcfunction(L, fn_801095C0);
        lua_settable(L, -3);
        lbl_803BF008 = luaL_ref(L, LUA_REGISTRYINDEX);
    }
    Class_80108FD0* h = new (lua_newuserdata(L, sizeof(Class_80108FD0))) Class_80108FD0;
    h->fn_80108FD0_inline(node->unk0);
    h->unk8 = (unsigned short)node->unk4;
    lua_rawgeti(L, LUA_REGISTRYINDEX, lbl_803BF008);
    lua_setmetatable(L, -2);
}

// An attribute's index by name, or a property's
static inline int fn_8010918C_inline(Class_80110DEC* n, const char* key)
{
    int i = n->fn_80111124(key);
    if (i < 0) {
        int* p = ((const Class_80170984*)n->unk10)->fn_80171D68(key);
        if (p) {
            i = *p;
        }
    }
    return i;
}

static int fn_8010918C(lua_State* L)
{
    // NON-MATCHING: first draft
    const char* key = lua_tostring(L, 2);
    Class_80108FD0* h = (Class_80108FD0*)lua_touserdata(L, 1);
    if (!key || !h) {
        return 0;
    }
    if (!h->fn_80108FD0_inline2()) {
        return 0;
    }
    Class_80110DEC* n = h->fn_80108FD0_inline2()->fn_80111374(h->unk8);
    int i = fn_8010918C_inline(n, key);
    if (i >= 0) {
        lua_pushnumber(L, n->unk8[i]);
        return 1;
    }
    const char* s = n->fn_8010EC44(key);
    if (s) {
        lua_pushstring(L, s);
        return 1;
    }
    return 0;
}

static int fn_80109288(lua_State* L)
{
    // NON-MATCHING: file order: the code matches, but it is deferred here, not in the original
    Class_80108FD0* h = (Class_80108FD0*)lua_touserdata(L, 1);
    const char* key = lua_tostring(L, 2);
    float v = lua_tonumber(L, 3);
    if (key && h && h->fn_80108FD0_inline2()) {
        Class_80110DEC* n = h->fn_80108FD0_inline2()->fn_80111374(h->unk8);
        int i = fn_8010918C_inline(n, key);
        if (i < 0) {
            return 0;
        }
        n->fn_80111008(i, v);
    }
    return 0;
}

// A node that runs a Lua script
class Class_801096B4 : public Class_80110DEC {
public:
    Class_801096B4();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    int unk1C;  // the script's registry reference
    int unk20;  // started
};

// A self-relative offset (1 means none)
static inline void* fn_80109370_inline(int* p)
{
    if (1 == (*p)) {
        return 0;
    }
    return (char*)p + *p;
}

// Loads the script
int Class_801096B4::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: first draft
    lua_State* L = lbl_803C00A4;
    unsigned long* b = (unsigned long*)fn_80109370_inline((int*)((char*)unk14 + 0x1C));
    unsigned long size = b[0];
    if (luaL_loadbuffer(L, b[1] + 4 + (const char*)b, size, (const char*)(fn_80110E50())) == 0) {
        int base = lua_gettop(L);
        lua_pushliteral(L, "_TRACEBACK");
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_insert(L, base);
        int status = lua_pcall(L, 0, 1, base);
        lua_remove(L, base);
        lua_pushstring(L, "import_parent");
        lua_gettable(L, LUA_GLOBALSINDEX);
        lua_pushstring(L, unk0->fn_80111410());
        lua_pcall(L, 1, 1, 0);
        lua_setfenv(L, -2);
        if (status == 0) {
            unk1C = luaL_ref(L, LUA_REGISTRYINDEX);
        }
    }
    return 1;
}

static int fn_801095C0(lua_State* L)
{
    Class_80108FD0* h = (Class_80108FD0*)lua_touserdata(L, 1);
    if (h && h->unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)h->unk0;
        while (*link != h) {
            link = &(*link)->unk4;
        }
        *link = h->unk4;
    }
    return 0;
}

static int fn_80109624(lua_State* L)
{
    Class_80108FD0* h = (Class_80108FD0*)lua_touserdata(L, 1);
    if (h && h->fn_80108FD0_inline2()) {
        lua_pushstring(L, h->fn_80108FD0_inline2()->fn_80111374(h->unk8)->fn_80110E50());
    } else {
        lua_pushstring(L, "<deleted node>");
    }
    return 1;
}

Class_801096B4::Class_801096B4() : unk1C(LUA_NOREF), unk20(0)
{
}

void Class_801096B4::fn_v06(unsigned long flags)
{
    // NON-MATCHING: first draft
    if (unk8[0] != 0.0f && !unk20) {
        unk20 = 1;
        fn_80108FD0((lua_State*)(lbl_803C00A4), this);
        lua_pushstring(lbl_803C00A4, "bob_the_nodegraph");
        fn_80109AF4(unk0->unk8, unk0->unk10_b, unk1C);
    }
}

#include "elem/unk_static48.h"
