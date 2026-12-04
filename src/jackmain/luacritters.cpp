#line 2 "c:/ad/jack/src/jackmain/luacritters.cpp"
// The file name is made up (the original's isn't known).
// The scripts' character functions: find_critter, find_player, make_critter, delete_critter,
// warp_critter, tell_critter. Characters are passed to scripts by id. The names are made up, and
// the unmatched functions keep their address names.
// NON-MATCHING: 2 of 11 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include "elem/bent/vecmath.h"
#include "elem/mud/elua.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/transform.h"
#include "elem/mud/inplacevector.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "elem/unk_basicstring.h"

CellList fn_80107BB0(Node* n);  // its cells
Quat getFollowedRotation(FollowerNode* n);  // a locator's rotation
LevelCell* fn_80143410(Sim* sim, const CellId* id);  // a cell by id

// What tell_critter sends
struct TellCritterMessage {
    TellCritterMessage(const char* s) {
        unk0 = 0x27;
        unk4 = 0;
        unk8 = s;}
    /* 0x00 */ int unk0;  // 0x27: a script message
    /* 0x04 */ int unk4;
    /* 0x08 */ const char* unk8;
};

// 0x80091388
// delete_critter(id)
static int luaDeleteCritter(lua_State* L)
{
    if (!lua_isnumber(L, 1)) {
        return luaL_error(L, "deleteCritter requires a critter id");
    }
    Critter* critter = Critter::findById((int)lua_tonumber(L, 1));
    if (critter) {
        critter->fn_v22(0);
    }
    return 0;
}

// 0x8009141C
// find_critter(owner, [i]): the id of a character placed by owner
static int luaFindCritter(lua_State* L)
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
    Critter* critter = Critter::findByOwner(name, i);
    if (critter) {
        lua_pushnumber(L, (float)critter->mCritterId);
        return 1;
    }
    return 0;
}

// 0x800914F0
// find_player(): the player's id
static int luaFindPlayer(lua_State* L)
{
    Critter* critter = (Critter*)g_sim->playerCritter;
    if (critter) {
        lua_pushnumber(L, (float)critter->mCritterId);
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
    Species* p = loadSpecies(species);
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
    CritterDesc d;
    d.mSpecies = p;
    {
        CellList cells = fn_80107BB0(l);
        CellId id;
        if (cells.mData == cells.mEnd) {
            id = g_noCell;
        } else {
            id = cells.mData[0];
        }
        d.mCell = fn_80143410(g_sim, &id);
    }
    const Mat& m = l->getFollowedMatrix();
    const float* at = &l->mAttributes[1];
    Vec pos;
    Vec local(at[0], at[1], at[2]);
    transformPoint(m, local, pos);
    d.mPosition = pos;
    d.mRotation = getFollowedRotation(l);
    d.unk38 = 0;
    d.unk40 = 0;
    d.unk44 = 0;
    Critter* c = d.make(0);
    if (c) {
        lua_pushnumber(L, (float)c->mCritterId);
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
    Critter* c = Critter::findById(i);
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

// 0x80091554
// tell_critter(id, message)
static int luaTellCritter(lua_State* L)
{
    if (!lua_isnumber(L, 1)) {
        return luaL_error(L, "tellCritter: first arg must be critter id");
    }
    if (!lua_isstring(L, 2)) {
        return luaL_error(L, "tellCritter: second arg must be string");
    }
    int i = (int)lua_tonumber(L, 1);
    const char* str = lua_tostring(L, 2);
    Critter* critter = Critter::findById(i);
    if (critter) {
        TellCritterMessage msg(str);
        critter->handleMessage(&msg);
    }
    return 0;
}

// 0x80090F64
void registerCritterFunctions()
{
    lua_register(g_luaState, "find_critter", luaFindCritter);
    lua_register(g_luaState, "find_player", luaFindPlayer);
    lua_register(g_luaState, "make_critter", fn_80090AA4);
    lua_register(g_luaState, "delete_critter", luaDeleteCritter);
    lua_register(g_luaState, "warp_critter", fn_80090D78);
    lua_register(g_luaState, "tell_critter", luaTellCritter);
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
