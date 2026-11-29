#line 2 "c:/ad/jack/src/jackmain/species.cpp"
// The species (Struct_800683D4_Params in jackmain/unk_80065CA8.h): the Lua table "species" read
// into a list at startup, with each species' hit points and damage per difficulty, its attacks
// ("species.<name>.attackInfo<n>"), and, when a level uses it, its model, animations and their
// sounds. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 7 of 42 functions still differ (each has a note). Also, the unit's .rodata has an
// unreferenced "basic_string" and a copy of STLport's prime list after the 48 zero bytes.
#include <new>
#include <list>
#include <vector>
#include <hash_map>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/configtable.h"
#include "elem/mud/elua.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/missiontracker.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

// An animation's name and the group of animations that continue each other (-1: none)
struct Struct_80229B04 {
    const char* unk0;
    int unk4;
};
extern const Struct_80229B04 lbl_80229B04[0xEF];  // jackmain/unk_80065CA8.cpp

typedef std::hash_multimap<int, const Struct_801500D4_Data*> Map_800D2498;

// A species' animation sounds (no user constructor: the synthesized one is out of line)
class Class_800D3E00 : public Map_800D2498 {
};

void fn_8013CFF4(Set_8035C6C0& out);  // the files loaded (elem/mud/resourcemanager.cpp)
void fn_80084DF4();  // waits for the files to load (jackmain/game.cpp)
Struct_800683D4_Params* fn_8006C2DC(const char* name);  // a species, loaded (jackmain/unk_8006C170.cpp)
unsigned long fn_801941C0(unsigned long n);  // a random number below n
inline void* fn_8005AB8C(const char* name, Class_8013EA5C* a);  // an animation (defined at the end)
inline void* fn_8006CAE0(const char* name, Class_8013EA5C* a);  // a sound
inline void* fn_800BF22C(const char* name, Class_8013EA5C* a);  // a model
inline void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture
void fn_800D2498(Struct_800683D4_Params* p, int anim, const char* name);

int s_cleaningUpSpecies = 0;
std::list<Struct_800683D4_Params*> lbl_803BFF74;  // all species

static inline void fn_800D28E0_inline(char* dst, const char* s)  // a name field
{
    if (s) {
        fn_80191BC0(dst, s, 0x50);
    } else {
        dst[0] = 0;
    }
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

void fn_800D3F48()  // deletes the species
{
    s_cleaningUpSpecies = 1;
    for (std::list<Struct_800683D4_Params*>::iterator it = lbl_803BFF74.begin(); it != lbl_803BFF74.end(); ++it) {
        delete *it;
    }
}

void fn_800D3FC4(Struct_800683D4_Params* p, float a, float b, float c, float d)  // its detail distances
{
    p->unk240[0] = a;
    p->unk240[1] = b;
    p->unk240[2] = c;
    p->unk240[3] = d;
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

void* fn_800D408C(Struct_800683D4_Params* p, const char* name)  // an animation by name
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has `addi r5, r29, 0x50` where
    // ours has `addi r4, r4, [.rodata]+0x6c@l` near the call to fn_8004E8B8.
    if (!name || !*name) {
        return 0;
    }
    void* a = fn_8005AB8C(name, 0);
    if (!a) {
        char buf[0x104];
        char* b = buf;
        b[0] = 0;
        fn_8004E8B8(b, "characters/%s/%s", p->unk50, name);
        a = fn_8005AB8C(b, 0);
    }
    return a;
}

void* fn_800D4114(Struct_800683D4_Params* p, const char* name)  // a sound by name
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has `addi r5, r29, 0xa0` where
    // ours has `addi r4, r4, [.rodata]+0x80@l` near the call to fn_8004E8B8.
    if (!name || !*name) {
        return 0;
    }
    void* s = fn_8006CAE0(name, 0);
    if (!s) {
        char buf[0x104];
        char* b = buf;
        b[0] = 0;
        fn_8004E8B8(b, "%s/%s", p->unkA0, name);
        s = fn_8006CAE0(b, 0);
    }
    return s;
}

void fn_800D419C(Struct_800683D4_Params* p, int anim, const char* name)  // sets an animation
{
    // NON-MATCHING: the original has `mr r6, r31` where ours has `mr r3, r30`; ours has an extra
    // `mr r6, r31` near the call to fn_8004E8B8.
    fn_800D2498(p, anim, name);
    p->unk254[anim] = (int)fn_800D408C(p, name);
}

int fn_800D423C(Struct_800683D4_Params* p, const char* name)  // an animation's number
{
    // NON-MATCHING: the format call's argument-order tie (as in fn_800D408C), and the first
    // lookup's result stays in r3 in the original
    if (name && *name) {
        void* a = fn_800D408C(p, name);
        if (!a) {
            return -1;
        }
        for (int i = 0; i < 0xEF; i++) {
            if (p->unk254[i] == (int)a) {
                return i;
            }
        }
    }
    return -1;
}

int fn_800D4300(int a, int b)  // whether the second animation continues the first
{
    if (a == -1) {
        return 0;
    }
    if (b == -1) {
        return 0;
    }
    int ga = lbl_80229B04[a].unk4;
    if (ga == -1) {
        return 0;
    }
    int gb = lbl_80229B04[b].unk4;
    if (gb == -1) {
        return 0;
    }
    return ga == gb;
}

int fn_800D435C(Struct_800683D4_Params* p)  // its damage
{
    if (g_pMissionTracker) {
        switch (g_pMissionTracker->unk4CF0) {
        case 0:
            return p->unk1B0;
        case 1:
            return p->unk1AC;
        }
    }
    return p->unk1A8;
}

Struct_800D4398* fn_800D4398(Struct_800683D4_Params* p, const char* name)  // an attack by name
{
    for (unsigned long i = 0; i < p->unk230.size(); i++) {
        if (!strcmp(name, p->unk230[i].unk0)) {
            return &p->unk230[i];
        }
    }
    return 0;
}

int fn_800D4448(Struct_800683D4_Params* p)  // its health
{
    if (g_pMissionTracker) {
        switch (g_pMissionTracker->unk4CF0) {
        case 0:
            return p->unk1A0;
        case 1:
            return p->unk19C;
        }
    }
    return p->unk1A4;
}

void fn_800D13C8()  // reads the species
{
    Class_800FBE84 diff("difficulty");
    float hpNormal = diff.fn_800FC214("default_HP_Normal_perc", 0.0f);
    float dmNormal = diff.fn_800FC214("default_DM_Normal_perc", 0.0f);
    float hpEasy = diff.fn_800FC214("default_HP_Easy_perc", 0.0f);
    float dmEasy = diff.fn_800FC214("default_DM_Easy_perc", 0.0f);
    float hpHard = diff.fn_800FC214("default_HP_Hard_perc", 0.0f);
    float dmHard = diff.fn_800FC214("default_DM_Hard_perc", 0.0f);
    lua_State* L = lbl_803C00A4;
    lua_pushstring(L, "species");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        Struct_800683D4_Params* p = new Struct_800683D4_Params(name);
        Class_800FBE84 t("species");
        t.fn_800FBD6C(name);
        fn_800D28E0_inline(p->unk50, t.fn_800FC2A4("resourceName", name));
        fn_800D28E0_inline(p->unkA0, t.fn_800FC2A4("soundDir", 0));
        p->unkF0 = t.fn_800FC140("useSkeletonCollision", 0);
        p->unkF4 = t.fn_800FC214("baseCollisionRadius", 0.0f);
        p->unkF8 = t.fn_800FC214("collisionAspectRatio", 1.0f);
        p->unkFC = t.fn_800FC214("anchorZ", 0.0f);
        p->unk100 = t.fn_800FC214("defaultScale", 1.0f);
        p->unk104 = t.fn_800FC214("boundRadius", 1.0f);
        p->unk108 = t.fn_800FC214("farClip", 0.0f);
        p->unk10C = t.fn_800FC214("awakeDistance", 0.0f);
        p->unk110 = t.fn_800FC214("walkSpeed", 1.0f);
        p->unk118 = t.fn_800FC214("runSpeed", 5.0f);
        p->unk114 = t.fn_800FC214("walkAnimSpeed", 1.0f);
        p->unk11C = t.fn_800FC214("runAnimSpeed", 5.0f);
        p->unk120 = t.fn_800FC214("turnSpeed", 360.0f);
        p->unk124 = t.fn_800FBE84_inline("showFeatures", 0x41);
        p->unk128 = t.fn_800FC140("alwaysGlued", 0);
        p->unk12C = t.fn_800FC214("attackRadius", 3.0f);
        p->unk130 = t.fn_800FC214("shadowSize", 0.0f);
        p->unk134 = t.fn_800FC214("clipPlaneOffset", 0.0f);
        fn_800D28E0_inline(p->unk138, t.fn_800FC2A4("shadowTextureName", 0));
        p->unk188 = t.fn_800FC214("soundMinDist", 5.0f);
        p->unk18C = t.fn_800FC214("soundMaxDist", 20.0f);
        p->unk190 = t.fn_800FC214("ambientCutoffDistance", 0.0f);
        p->unk1E4[0] = t.fn_800FC2A4("weapon", "");
        if (!strcmp((const char*)p->unk1E4[0], "")) {
            p->unk1E4[0] = t.fn_800FC2A4("weapon1", "");
        }
        p->unk1E4[1] = t.fn_800FC2A4("weapon2", "");
        p->unk1E4[2] = t.fn_800FC2A4("weapon3", "");
        p->unk1E4[3] = t.fn_800FC2A4("weapon4", "");
        p->unk1E4[4] = t.fn_800FC2A4("weapon5", "");
        p->unk1F8[0] = t.fn_800FBE84_inline("chargeLength", 0);
        if (!p->unk1F8[0]) {
            p->unk1F8[0] = t.fn_800FBE84_inline("chargeLength1", 0);
        }
        p->unk1F8[1] = t.fn_800FBE84_inline("chargeLength2", 0);
        p->unk1F8[2] = t.fn_800FBE84_inline("chargeLength3", 0);
        p->unk1F8[3] = t.fn_800FBE84_inline("chargeLength4", 0);
        p->unk1F8[4] = t.fn_800FBE84_inline("chargeLength5", 0);
        p->unk1E0 = t.fn_800FC2A4("childSpecies", 0);
        p->unk210 = t.fn_800FC2A4("pickupType", "honor_coin");
        p->unk214 = t.fn_800FBE84_inline("pickupCount", 7);
        p->unk218 = t.fn_800FC2A4("defaultScript", 0);
        if (!p->unk218) {
            p->unk218 = p->unk0;
        }
        p->unk21C = t.fn_800FC2A4("specialAI", 0);
        p->unk240[0] = t.fn_800FBE84_inline2("lodThreshold0", 0);
        p->unk240[1] = t.fn_800FBE84_inline2("lodThreshold1", 0);
        p->unk240[2] = t.fn_800FBE84_inline2("lodThreshold2", 0);
        p->unk240[3] = t.fn_800FBE84_inline2("lodThreshold3", 0);
        p->unk194 = t.fn_800FC214("knockback", 0.3f);
        p->unk198 = t.fn_800FBE84_inline("hitPoints", 1);
        p->unk1A8 = t.fn_800FBE84_inline("damage", 1);
        p->unk19C = t.fn_800FBE84_inline("hitPoints_Normal", (int)(p->unk198 * hpNormal));
        p->unk1A0 = t.fn_800FBE84_inline("hitPoints_Easy", (int)(p->unk198 * hpEasy));
        p->unk1AC = t.fn_800FBE84_inline("damage_Normal", (int)(p->unk1A8 * dmNormal));
        p->unk1B0 = t.fn_800FBE84_inline("damage_Easy", (int)(p->unk1A8 * dmEasy));
        p->unk1A4 = t.fn_800FBE84_inline("hitPoints_Hard", (int)(p->unk198 * hpHard));
        p->unk1A8 = t.fn_800FBE84_inline("damage_Hard", (int)(p->unk1A8 * dmHard));
        p->unk1B8 = t.fn_800FC140("canGuard", 0);
        p->unk1B4 = t.fn_800FC140("friendly", 0);
        p->unk1BC = t.fn_800FBE84_inline("maxHonor", 100);
        p->unk1C0 = t.fn_800FC214("deflectionMultiplier", 10.0f);
        p->unk1D8 = t.fn_800FBE84_inline2("fallDamageBegin", 1);
        p->unk1DC = t.fn_800FC214("fallDamageEnd", 10.0f);
        p->unk1D0 = t.fn_800FBE84_inline("fallMinDamagePoints", 0);
        p->unk1D4 = t.fn_800FBE84_inline("fallMaxDamagePoints", 5);
        p->unk20D = t.fn_800FBE84_inline("immune", 0);
        p->unk20C = t.fn_800FBE84_inline("vulnerable", 0);
        p->unk1C4 = t.fn_800FC140("cinematicDeath", 0);
        p->unk1C8 = t.fn_800FC140("cameraLOSFade", 0);
        p->unk1CC = t.fn_800FC140("useJackScheduler", 0);
        p->unk228 = t.fn_800FBE84_inline2("reticleOffsetScale", 1);
        p->unk220 = t.fn_800FC2A4("augEffect", "");
        p->unk224 = t.fn_800FC2A4("trailEffect", "");
        p->unk22C = t.fn_800FC140("canDeflect", 0);
        if (!p->unkA0[0]) {
            fn_8006523C(p->unkA0, "characters/%s/sounds", p->unk50);
        }
        int i = 0;
        for (;;) {
            char key[0x80];
            sprintf(key, "species.%s.attackInfo%d", name, i);
            Class_800FBE84 a;
            if (!a.fn_800FC0D4(key)) {
                break;
            }
            Struct_800D4398 info;
            info.unk0 = a.fn_800FC2A4("animName", "");
            info.unk4 = a.fn_800FBE84_inline("damage", 0);
            info.unkC = a.fn_800FC140("unblockable", 0);
            info.unk8 = a.fn_800FC140("knockdown", 0);
            info.unk10 = a.fn_800FC140("rumble", 0);
            info.unk14 = a.fn_800FC140("trackPlayer", 0);
            p->unk230.push_back(info);
            i++;
        }
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

Struct_800683D4_Params* fn_800D23EC(const char* name)  // a species by name
{
    if (!strcmp(name, "zombie_new_1")) {
        name = "zombie_new_2";
    }
    std::list<Struct_800683D4_Params*>::iterator it;
    for (it = lbl_803BFF74.begin(); it != lbl_803BFF74.end(); ++it) {
        Struct_800683D4_Params* p = *it;
        if (!strcmp(p->unk0, name)) {
            return p;
        }
    }
    return 0;
}

void fn_800D2498(Struct_800683D4_Params* p, int anim, const char* name)  // finds an animation's sounds
{
    if (!name || !*name) {
        return;
    }
    Class_8013E05C_Name buf;
    for (int i = 0; i <= 19; i++) {
        if (i == 0) {
            fn_8004E8B8(buf.unk0, "%s/%s", p->unkA0, name);
        } else {
            fn_8004E8B8(buf.unk0, "%s/%s_%c", p->unkA0, name, i + 0x60);
        }
        char* b = buf.unk0;
        const Struct_801500D4_Data* s = (const Struct_801500D4_Data*)fn_8006CAE0(b, 0);
        if (s) {
            p->unk618->insert(std::make_pair(anim, s));
        }
    }
}

const Struct_801500D4_Data* fn_800D2588(const Struct_800683D4_Params* p, int anim)  // an animation's sound
{
    // NON-MATCHING: 10 of 60 instructions differ, starting before the call to equal_range.
    unsigned long n = p->unk618->count((int)anim);
    if (!n) {
        return 0;
    }
    std::pair<Map_800D2498::iterator, Map_800D2498::iterator> r = p->unk618->equal_range((int)anim);
    int k = fn_801941C0(n);
    while (k--) {
        ++r.first;
    }
    return (*r.first).second;
}

void fn_800D2678(Struct_800683D4_Params* p)  // loads its model and animations
{
    // NON-MATCHING: largely different code; the original calls fn_800D2498 where ours inlines it;
    // ours calls fn_8004E8B8, fn_8006CAE0, insert_equal_noresize where the original inlines it; the
    // original's stack frame is 0x20 bytes smaller; 116 of 205 instructions differ (ours has 51
    // more), starting before the call to fn_8004E8B8.
    Class_8013E05C_Name path;
    fn_8004E8B8(path.unk0, "characters/%s", p->unk50);
    void* model = fn_800BF22C(path.unk0, 0);
    if (!model) {
        Class_8013E05C_Name res;
        fn_8004E8B8(res.unk0, "%s.res", path.unk0);
        {
            Set_8035C6C0 files;
            fn_8013CFF4(files);
            files.insert(res.unk0);
            fn_8013CCDC(files, 0);
            fn_80084DF4();
        }
        model = fn_800BF22C(path.unk0, 0);
    }
    if (model != p->unk250) {
        p->unk250 = model;
        p->unk618->clear();
        for (int i = 0; i <= 0xEE; i++) {
            const char* name = lbl_80229B04[i].unk0;
            fn_800D2498(p, i, name);
            p->unk254[i] = (int)fn_800D408C(p, name);
        }
        p->unk610 = fn_800625BC(p->unk138, 0);
    }
    if (p->unk1E0 && strlen(p->unk1E0)) {
        char res[0x104];
        res[0] = 0;
        fn_8004E8B8(res, "%s.res", p->unk1E0);
        fn_8006C2DC(p->unk1E0);
    }
}

Struct_800683D4_Params::Struct_800683D4_Params(const char* name)
{
    // NON-MATCHING: 48 of 126 instructions differ, starting before the call to fn_80191BC0.
    fn_800D28E0_inline(unk0, name);
    fn_800D28E0_inline(unk50, name);
    unkA0[0] = 0;
    unkF0 = 0;
    unk124 = 1;
    unk138[0] = 0;
    unk198 = 1;
    unk19C = 1;
    unk114 = 1.0f;
    unk11C = 5.0f;
    unk120 = 360.0f;
    unk12C = 3.0f;
    unk188 = 15.0f;
    unk18C = 100.0f;
    unk194 = 0.3f;
    unkF8 = 1.0f;
    unk100 = 1.0f;
    unk110 = 1.0f;
    unk118 = 5.0f;
    unkF4 = 0.0f;
    unkFC = 0.0f;
    unk104 = 0.0f;
    unk108 = 0.0f;
    unk10C = 0.0f;
    unk130 = 0.0f;
    unk134 = 0.0f;
    unk190 = 0.0f;
    unk1A0 = 1;
    unk1B0 = 1;
    unk1A8 = 1;
    unk1AC = 1;
    unk218 = 0;
    unk21C = 0;
    unk614 = 0;
    unk1B4 = 0;
    unk618 = new Class_800D3E00;
    int i;
    for (i = 3; i >= 0; i--) {
        unk240[i] = 0.0f;
    }
    for (i = 4; i >= 0; i--) {
        unk1E4[i] = 0;
    }
    for (i = 0xEE; i >= 0; i--) {
        unk254[i] = 0;
    }
    lbl_803BFF74.push_back(this);
}

Struct_800683D4_Params::~Struct_800683D4_Params()
{
#line 485
    ELEM_ASSERT(s_cleaningUpSpecies || (!"Species going away! Don't do this"));
}

inline void* fn_8005AB8C(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'banm', a);
}

inline void* fn_8006CAE0(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

inline void* fn_800BF22C(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'body', a);
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE14 = 0;
int lbl_803BEE18 = 0;
int lbl_803BEE1C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
