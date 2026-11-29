#line 2 "c:/ad/jack/src/jackmain/unk_80090AA4.cpp"
// The scripts' character functions: find_critter, find_player, make_critter, delete_critter,
// warp_critter, tell_critter. Characters are passed to scripts by id. All names are placeholders
// (see CLAUDE.md).
// NON-MATCHING: 2 of 11 functions still differ (each has a note).
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/mud/elua.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "elem/unk_basicstring.h"

Class_80107BB0_Vec4 fn_80107BB0(Class_80110DEC* n);  // its cells
Quat fn_80107F2C(Class_800FD498* n);  // a locator's rotation
Struct_80132914_Zone* fn_80143410(Class_80142760* sim, const Struct_800FB90C* id);  // a cell by id

// What tell_critter sends
struct Struct_80091554_Msg {
    Struct_80091554_Msg(const char* s) {
        unk0 = 0x27;
        unk4 = 0;
        unk8 = s;}
    int unk0;  // 0x27: a script message
    int unk4;
    const char* unk8;
};

// delete_critter(id)
static int fn_80091388(lua_State* L)
{
    if (!lua_isnumber(L, 1)) {
        return luaL_error(L, "deleteCritter requires a critter id");
    }
    Class_800683D4* c = Class_800683D4::fn_80067064((int)lua_tonumber(L, 1));
    if (c) {
        c->fn_v22(0);
    }
    return 0;
}

// find_critter(owner, [i]): the id of a character placed by owner
static int fn_8009141C(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TSTRING);
    const char* name = lua_tostring(L, 1);
    int i;
    if (lua_type(L, 2) <= 0) {
        i = -1;
    } else {
        luaL_checktype(L, 2, LUA_TNUMBER);
        i = (int)lua_tonumber(L, 2);
    }
    Class_800683D4* c = Class_800683D4::fn_80067120(name, i);
    if (c) {
        lua_pushnumber(L, (float)c->unk188);
        return 1;
    }
    return 0;
}

// find_player(): the player's id
static int fn_800914F0(lua_State* L)
{
    Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
    if (p) {
        lua_pushnumber(L, (float)p->unk188);
        return 1;
    }
    return 0;
}

// make_critter(species, locator): makes a character at a locator and returns its id
static int fn_80090AA4(lua_State* L)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 53 of 181 instructions differ
    // (ours has 4 fewer), starting before the call to lua_tostring.
    const char* species = lua_tostring(L, 1);
    const char* loc = lua_tostring(L, 2);
    if (!species) {
        return luaL_error(L, "invalid species - name must be a string");
    }
    Struct_800683D4_Params* p = fn_8006C2DC(species);
    if (!p) {
        return luaL_error(L, "invalid species '%s'", species);
    }
    if (!loc) {
        return luaL_error(L, "invalid locator - name must be a string");
    }
    Class_80110DEC* n = (Class_80110DEC*)lbl_803C020C->levelGraph->fn_801114BC(loc);
    if (!n) {
        return luaL_error(L, "locator '%s' not found", loc);
    }
    Class_800FD498* l = (Class_800FD498*)n->fn_801109D4();
    if (!l) {
        return luaL_error(L, "node '%s' is not a locator", 0);
    }
    Struct_8006C170 d;
    d.unk8 = p;
    {
        Class_80107BB0_Vec4 cells = fn_80107BB0(l);
        Struct_800FB90C id;
        if (cells.unk0 == cells.unk8) {
            id = lbl_803C0364;
        } else {
            id = cells.unk0[0];
        }
        d.unk10 = fn_80143410(lbl_803C020C, &id);
    }
    const Mat& m = l->fn_800FD588();
    const float* at = &l->unk8[1];
    Vec pos;
    Vec local(at[0], at[1], at[2]);
    fn_80195C18(m, local, pos);
    d.unk14 = pos;
    d.unk20 = fn_80107F2C(l);
    d.unk38 = 0;
    d.unk40 = 0;
    d.unk44 = 0;
    Class_800683D4* c = d.fn_8006C204(0);
    if (c) {
        lua_pushnumber(L, (float)c->unk188);
        return 1;
    }
    return 0;
}

// warp_critter(id, locator)
static int fn_80090D78(lua_State* L)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 58 of 123 instructions differ
    // (ours has 4 fewer), starting before the call to luaL_checktype.
    luaL_checktype(L, 1, LUA_TNUMBER);
    luaL_checktype(L, 2, LUA_TSTRING);
    int i = (int)lua_tonumber(L, 1);
    const char* loc = lua_tostring(L, 2);
    Class_800683D4* c = Class_800683D4::fn_80067064(i);
    if (c) {
        Class_80110DEC* n = (Class_80110DEC*)lbl_803C020C->levelGraph->fn_801114BC(loc);
        if (!n) {
            luaL_argerror(L, 2, "locator does not exist");
        }
        Class_800FD498* l = (Class_800FD498*)n->fn_801109D4();
        if (!l) {
            luaL_argerror(L, 2, "node is not a locator");
        }
        Struct_80132914_Zone* cell;
        {
            Class_80107BB0_Vec4 cells = fn_80107BB0(l);
            Struct_800FB90C id = cells.unk8 == cells.unk0 ? lbl_803C0364 : cells.unk0[0];
            cell = fn_80143410(lbl_803C020C, &id);
        }
        const Mat& m = l->fn_800FD588();
        const float* at = &l->unk8[1];
        Vec pos;
        Vec local(at[0], at[1], at[2]);
        fn_80195C18(m, local, pos);
        Quat q = fn_80107F2C(l);
        c->fn_800684C4(pos, q, cell);
    }
    return 0;
}

// tell_critter(id, message)
static int fn_80091554(lua_State* L)
{
    if (!lua_isnumber(L, 1)) {
        return luaL_error(L, "tellCritter: first arg must be critter id");
    }
    if (!lua_isstring(L, 2)) {
        return luaL_error(L, "tellCritter: second arg must be string");
    }
    int i = (int)lua_tonumber(L, 1);
    const char* s = lua_tostring(L, 2);
    Class_800683D4* c = Class_800683D4::fn_80067064(i);
    if (c) {
        Struct_80091554_Msg m(s);
        c->fn_8014A464(&m);
    }
    return 0;
}

void fn_80090F64()
{
    lua_register(lbl_803C00A4, "find_critter", fn_8009141C);
    lua_register(lbl_803C00A4, "find_player", fn_800914F0);
    lua_register(lbl_803C00A4, "make_critter", fn_80090AA4);
    lua_register(lbl_803C00A4, "delete_critter", fn_80091388);
    lua_register(lbl_803C00A4, "warp_critter", fn_80090D78);
    lua_register(lbl_803C00A4, "tell_critter", fn_80091554);
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE92C = 0;
int lbl_803BE930 = 0;
int lbl_803BE934 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
