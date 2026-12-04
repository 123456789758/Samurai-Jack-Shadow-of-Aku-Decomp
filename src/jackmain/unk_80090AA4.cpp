#line 2 "c:/ad/jack/src/jackmain/unk_80090AA4.cpp"
// The scripts' character functions: find_critter, find_player, make_critter, delete_critter,
// warp_critter, tell_critter. Characters are passed to scripts by id. All names are placeholders
// (see CLAUDE.md).
// NON-MATCHING: 2 of 11 functions still differ (each has a note).
#include "elem/macros.h"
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

CellList fn_80107BB0(Node* n);  // its cells
Quat getFollowedRotation(FollowerNode* n);  // a locator's rotation
LevelCell* fn_80143410(Sim* sim, const CellId* id);  // a cell by id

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
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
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
    Node* n = (Node*)g_sim->levelGraph->findFollower(loc);
    if (!n) {
        return luaL_error(L, "locator '%s' not found", loc);
    }
    FollowerNode* l = (FollowerNode*)n->asLocator();
    if (!l) {
        return luaL_error(L, "node '%s' is not a locator", 0);
    }
    Struct_8006C170 d;
    d.unk8 = p;
    {
        CellList cells = fn_80107BB0(l);
        CellId id;
        if (cells.mData == cells.mEnd) {
            id = g_noCell;
        } else {
            id = cells.mData[0];
        }
        d.unk10 = fn_80143410(g_sim, &id);
    }
    const Mat& m = l->getFollowedMatrix();
    const float* at = &l->mAttributes[1];
    Vec pos;
    Vec local(at[0], at[1], at[2]);
    transformPoint(m, local, pos);
    d.unk14 = pos;
    d.unk20 = getFollowedRotation(l);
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
        Node* n = (Node*)g_sim->levelGraph->findFollower(loc);
        if (!n) {
            luaL_argerror(L, 2, "locator does not exist");
        }
        FollowerNode* l = (FollowerNode*)n->asLocator();
        if (!l) {
            luaL_argerror(L, 2, "node is not a locator");
        }
        LevelCell* cell;
        {
            CellList cells = fn_80107BB0(l);
            CellId id = cells.mEnd == cells.mData ? g_noCell : cells.mData[0];
            cell = fn_80143410(g_sim, &id);
        }
        const Mat& m = l->getFollowedMatrix();
        const float* at = &l->mAttributes[1];
        Vec pos;
        Vec local(at[0], at[1], at[2]);
        transformPoint(m, local, pos);
        Quat q = getFollowedRotation(l);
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
        c->handleMessage(&m);
    }
    return 0;
}

void fn_80090F64()
{
    lua_register(g_luaState, "find_critter", fn_8009141C);
    lua_register(g_luaState, "find_player", fn_800914F0);
    lua_register(g_luaState, "make_critter", fn_80090AA4);
    lua_register(g_luaState, "delete_critter", fn_80091388);
    lua_register(g_luaState, "warp_critter", fn_80090D78);
    lua_register(g_luaState, "tell_critter", fn_80091554);
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE92C = 0;
int lbl_803BE930 = 0;
int lbl_803BE934 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
