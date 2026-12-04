#line 2 "c:/ad/jack/src/jackmain/poweruptype.cpp"
// The file name is made up (the original's isn't known).
// The powerup types: read from the Lua table powerup.type ("icon", "icon3d", "duration", "effect",
// "behavior"), each type's behaviour found by name among the registered ones. The names are made
// up, and the unmatched functions keep their address names.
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
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/poweruptype.h"

extern "C" int strcasecmp(const char* a, const char* b);

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

std::vector<PowerupType*> g_powerupTypes;  // the types

// 0x800BF8FC
// The behaviours by name
std::map<std::string, Struct_800BFB80_Fn>& getPowerupBehaviors()
{
    static std::map<std::string, Struct_800BFB80_Fn> table;
    return table;
}

// 0x800BF988
void registerPowerupBehavior(const char* name, Struct_800BFB80_Fn struct_800BFB80_Fn)
{
    getPowerupBehaviors()[name] = struct_800BFB80_Fn;
}

// 0x800BFB80
PowerupType::PowerupType() : mName(0), mIcon(0), mIcon3d(0), mEffect(0), mDuration(0), mBehavior(0)
{
    g_powerupTypes.push_back(this);
}

// 0x800BFD00
void readPowerupTypes()
{
    lua_State* L = g_luaState;
    lua_pushstring(L, "powerup");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "type");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        PowerupType* powerupType = new PowerupType;
        powerupType->mName = name;
        ConfigTable cfg("powerup.type");
        cfg.descend(name);
        powerupType->mIcon = cfg.getString("icon", 0);
        powerupType->mIcon3d = cfg.getString("icon3d", 0);
        powerupType->mDuration = cfg.getInt("duration", 0);
        powerupType->mEffect = cfg.getString("effect", 0);
        const char* buf = cfg.getString("behavior", "default");
        powerupType->mBehavior = getPowerupBehaviors()[buf];
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

// 0x800C1258
PowerupType* findPowerupType(const char* name)
{
    if (!name) {
        return 0;
    }
    for (std::vector<PowerupType*>::iterator i = g_powerupTypes.begin(); i != g_powerupTypes.end(); ++i) {
        if (!strcasecmp((*i)->mName, name)) {
            return *i;
        }
    }
    return 0;
}

// 0x800C12D8
int getPowerupTypeCount()
{
    return g_powerupTypes.size();
}

// 0x800C12F4
PowerupType* getPowerupType(int i)
{
    return g_powerupTypes[i];
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BECB8 = 0;
int lbl_803BECBC = 0;
int lbl_803BECC0 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
