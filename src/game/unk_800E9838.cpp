#line 2 "c:/ad/jack/src/game/unk_800E9838.cpp"
// The gun types (game/unk_800E7FA8.h): the Lua table "weapon.type", and the gun behaviours by
// name. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 1 of 22 functions still differ (each has a note).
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
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "game/unk_800E7FA8.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

extern "C" int strcasecmp(const char* a, const char* b);
extern lua_State* lbl_803C00A4;  // the Lua state

typedef Class_800E8328* (*Func_800E9940)(Struct_800E8328_Params* p, Class_800683D4* c);

std::vector<Struct_800E8328_Params*> lbl_8035A3DC;  // the types

// The behaviours by name
std::map<std::string, Func_800E9940>& fn_800E98B4()
{
    static std::map<std::string, Func_800E9940> m;
    return m;
}

void fn_800E9940(const char* name, Func_800E9940 fn)
{
    fn_800E98B4()[name] = fn;
}

Struct_800E8328_Params::Struct_800E8328_Params() : unk58(0), unk38(0.0f), unk0(0), unk4(0), unk8(0), unkC(0), unk10(0), unk14(0), unk18(0), unk1C(0), unk20(0), unk24(0), unk2C(0), unk30(0.0f), unk34(0.0f), unk44(0), unk48(0), unk4C(0), unk50(0), unk54(0)
{
    
    lbl_8035A3DC.push_back(this);
}

void fn_800E9CF8()
{
    for (unsigned int i = 0; i < lbl_8035A3DC.size(); i++) {
        delete lbl_8035A3DC[i];
    }
    lbl_8035A3DC.clear();
}

void fn_800E9D84()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 122 of 330 instructions differ
    // (ours has 7 fewer), starting before the call to lua_pushstring.
    lua_State* L = lbl_803C00A4;
    lua_pushstring(L, "weapon");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "type");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        Struct_800E8328_Params* p = new Struct_800E8328_Params;
        p->unk0 = name;
        Class_800FBE84 t("weapon.type");
        t.fn_800FBD6C(name);
        p->unk4 = t.fn_800FC2A4("iconTexture", 0);
        p->unk2C = (int)t.fn_800FC214("carouselIndex", 0);
        p->unk8 = t.fn_800FC2A4("body", 0);
        p->unkC = t.fn_800FC2A4("ammo", 0);
        p->unk10 = t.fn_800FC2A4("wallhit", 0);
        p->unk14 = t.fn_800FC2A4("groundhit", 0);
        p->unk18 = t.fn_800FC2A4("targethit", 0);
        p->unk1C = t.fn_800FC2A4("deflecthit", "fx/fx_deflect");
        p->unk28 = t.fn_800FC2A4("nature", "");
        p->unk44 = (int)t.fn_800FC214("damage", 0);
        p->unk20 = t.fn_800FC2A4("muzzle", 0);
        p->unk24 = t.fn_800FC2A4("charge", 0);
        p->unk30 = t.fn_800FC214("speed", 20.0f);
        p->unk4C = t.fn_800FC140("gravity", 0);
        p->unk38 = t.fn_800FC214("range", 25.0f);
        p->unk48 = (int)t.fn_800FC214("refireDelay", 30.0);
        p->unk3C = t.fn_800FC214("radius", 0);
        p->unk40 = t.fn_800FC214("knockback", 0);
        p->unk50 = t.fn_800FC140("unblockable", 0);
        p->unk54 = t.fn_800FC140("stun", 0);
        p->unk58 = fn_800E98B4()[t.fn_800FC2A4("behavior", "default")];
        if (p->unk4C) {
            p->unk34 = p->unk38 / p->unk30 * 25.0f;
        }
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

Struct_800E8328_Params* fn_800EB4BC(const char* name)
{
    if (!name) {
        return 0;
    }
    for (std::vector<Struct_800E8328_Params*>::iterator it = lbl_8035A3DC.begin(); it != lbl_8035A3DC.end(); ++it) {
        if (!strcasecmp((*it)->unk0, name)) {
            return *it;
        }
    }
    return 0;
}

int fn_800EB53C()
{
    return lbl_8035A3DC.size();
}

Struct_800E8328_Params* fn_800EB558(int i)
{
    return lbl_8035A3DC[i];
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
