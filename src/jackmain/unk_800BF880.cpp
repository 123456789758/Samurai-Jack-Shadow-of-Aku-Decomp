#line 2 "c:/ad/jack/src/jackmain/unk_800BF880.cpp"
// The powerup types: read from the Lua table powerup.type ("icon", "icon3d", "duration", "effect",
// "behavior"), each type's behaviour found by name among the registered ones. All names are
// placeholders (see CLAUDE.md).
// NON-MATCHING: every function matches, but the map's _M_erase is instantiated after the deferred
// functions (the original: right after __node_alloc's pair; CLAUDE.md, STLport template order)
#include "elem/macros.h"
#include <new>
#include <map>
#include <string>
#include <vector>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/configtable.h"
#include "elem/mud/elua.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_800BF880.h"

extern "C" int strcasecmp(const char* a, const char* b);

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

std::vector<Struct_800BFB80*> lbl_802D3A5C;  // the types

// The behaviours by name
std::map<std::string, Struct_800BFB80_Fn>& fn_800BF8FC()
{
    static std::map<std::string, Struct_800BFB80_Fn> m;
    return m;
}

void fn_800BF988(const char* name, Struct_800BFB80_Fn f)
{
    fn_800BF8FC()[name] = f;
}

Struct_800BFB80::Struct_800BFB80() : unk0(0), unk4(0), unk8(0), unkC(0), unk10(0), unk14(0)
{
    lbl_802D3A5C.push_back(this);
}

void fn_800BFD00()
{
    lua_State* L = g_luaState;
    lua_pushstring(L, "powerup");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "type");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        Struct_800BFB80* t = new Struct_800BFB80;
        t->unk0 = name;
        ConfigTable cfg("powerup.type");
        cfg.descend(name);
        t->unk4 = cfg.getString("icon", 0);
        t->unk8 = cfg.getString("icon3d", 0);
        t->unk10 = cfg.getInt("duration", 0);
        t->unkC = cfg.getString("effect", 0);
        const char* b = cfg.getString("behavior", "default");
        t->unk14 = fn_800BF8FC()[b];
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

Struct_800BFB80* fn_800C1258(const char* name)
{
    if (!name) {
        return 0;
    }
    for (std::vector<Struct_800BFB80*>::iterator i = lbl_802D3A5C.begin(); i != lbl_802D3A5C.end(); ++i) {
        if (!strcasecmp((*i)->unk0, name)) {
            return *i;
        }
    }
    return 0;
}

int fn_800C12D8()
{
    return lbl_802D3A5C.size();
}

Struct_800BFB80* fn_800C12F4(int i)
{
    return lbl_802D3A5C[i];
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BECB8 = 0;
int lbl_803BECBC = 0;
int lbl_803BECC0 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
