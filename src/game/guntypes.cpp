#line 2 "c:/ad/jack/src/game/guntypes.cpp"
// The file name is made up (the original's isn't known).
// The gun types (game/gun.h): the Lua table "weapon.type", and the gun behaviours by name.
// The names are made up, and the unmatched functions keep their address names.
// NON-MATCHING: 1 of 22 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <map>
#include <string>
#include <vector>
#include <string.h>
#include "elem/mud/configtable.h"
#include "elem/mud/elua.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "game/gun.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

extern "C" int strcasecmp(const char* a, const char* b);
extern lua_State* g_luaState;

typedef Gun* (*Func_800E9940)(GunType* p, Critter* c);

std::vector<GunType*> g_gunTypes;  // the types

// 0x800E98B4
// The behaviours by name
std::map<std::string, Func_800E9940>& getGunFactories()
{
    static std::map<std::string, Func_800E9940> table;
    return table;
}

// 0x800E9940
void registerGunFactory(const char* name, Func_800E9940 fn)
{
    getGunFactories()[name] = fn;
}

// 0x800E9B38
GunType::GunType() : unk58(0), mRange(0.0f), mName(0), mIconTexture(0), mBody(0), mAmmo(0), mWallHit(0), mGroundHit(0), mTargetHit(0), mDeflectHit(0), mMuzzle(0), mCharge(0), mCarouselIndex(0), mSpeed(0.0f), mFlightTime(0.0f), mDamage(0), mRefireDelay(0), mGravity(0), mUnblockable(0), mStun(0)
{
    
    g_gunTypes.push_back(this);
}

// 0x800E9CF8
void deleteGunTypes()
{
    for (unsigned int i = 0; i < g_gunTypes.size(); i++) {
        delete g_gunTypes[i];
    }
    g_gunTypes.clear();
}

void fn_800E9D84()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 122 of 330 instructions differ
    // (ours has 7 fewer), starting before the call to lua_pushstring.
    lua_State* L = g_luaState;
    lua_pushstring(L, "weapon");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "type");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        GunType* p = new GunType;
        p->mName = name;
        ConfigTable t("weapon.type");
        t.descend(name);
        p->mIconTexture = t.getString("iconTexture", 0);
        p->mCarouselIndex = (int)t.getFloat("carouselIndex", 0);
        p->mBody = t.getString("body", 0);
        p->mAmmo = t.getString("ammo", 0);
        p->mWallHit = t.getString("wallhit", 0);
        p->mGroundHit = t.getString("groundhit", 0);
        p->mTargetHit = t.getString("targethit", 0);
        p->mDeflectHit = t.getString("deflecthit", "fx/fx_deflect");
        p->mNature = t.getString("nature", "");
        p->mDamage = (int)t.getFloat("damage", 0);
        p->mMuzzle = t.getString("muzzle", 0);
        p->mCharge = t.getString("charge", 0);
        p->mSpeed = t.getFloat("speed", 20.0f);
        p->mGravity = t.getBool("gravity", 0);
        p->mRange = t.getFloat("range", 25.0f);
        p->mRefireDelay = (int)t.getFloat("refireDelay", 30.0);
        p->mRadius = t.getFloat("radius", 0);
        p->mKnockback = t.getFloat("knockback", 0);
        p->mUnblockable = t.getBool("unblockable", 0);
        p->mStun = t.getBool("stun", 0);
        p->unk58 = getGunFactories()[t.getString("behavior", "default")];
        if (p->mGravity) {
            p->mFlightTime = p->mRange / p->mSpeed * 25.0f;
        }
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

// 0x800EB4BC
GunType* findGunType(const char* name)
{
    if (!name) {
        return 0;
    }
    for (std::vector<GunType*>::iterator it = g_gunTypes.begin(); it != g_gunTypes.end(); ++it) {
        if (!strcasecmp((*it)->mName, name)) {
            return *it;
        }
    }
    return 0;
}

// 0x800EB53C
int getGunTypeCount()
{
    return g_gunTypes.size();
}

// 0x800EB558
GunType* getGunType(int i)
{
    return g_gunTypes[i];
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
