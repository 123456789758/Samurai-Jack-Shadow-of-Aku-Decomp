#line 2 "c:/ad/jack/src/jackmain/missiontracker.cpp"
// The missions and the player's progress. The names are made up.
// NON-MATCHING: the unit has a copy of a map<string, 4-byte value>'s _M_erase (80095550, first copy
// fn_8004C604) and the __node_alloc pair and _M_deallocate that come with it, from a header not
// identified yet; and an unreferenced "basic_string" in .rodata.
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"
#include "elem/mud/elua.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/configtable.h"
#include "elem/mud/sharedvar.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegame.h"
#include "jackmain/overlays.h"
#include "elem/unk_basicstring.h"

extern "C" int strcasecmp(const char* a, const char* b);

extern SettingHandle g_gameDifficulty;  // jackmain/game.cpp
extern SharedVarHandle g_rescuedVillagers;  // "rescued_villagers"
extern SharedVarHandle g_healthBoost;  // "health_boost"
extern SharedVarHandle g_powerBoost;  // "power_boost"
extern SharedVarHandle g_zenBoost;  // "zen_boost"

void readPersistentValues();  // jackmain/game.cpp

// A save slot (jackmain/savegame.cpp)

// What the player gets with a sword
struct SwordMessage {
    SwordMessage(int type, int arg, int sword) : mType(type), mArg(arg), mSword(sword) {}
    /* 0x00 */ int mType;
    /* 0x04 */ int mArg;
    /* 0x08 */ int mSword;  // the sword upgraded
};

inline void formatText(char* buf, const char* fmt, ...);
inline void formatText40(char* buf, const char* fmt, ...);
inline void formatText80(char* buf, const char* fmt, ...);

int g_realmSwords[4] = {1, 2, 4, 0};  // each realm's sword (0: perma zen)
const char* g_realmNames[4] = {"village", "grove", "cave", "city"};  // the realms
int lbl_8026D7C8[32] = {0};

// The missions' names, by realm
struct MissionNames {
    MissionNames() { unk0[0] = 0; }
    /* 0x00 */ char unk0[100];
};
extern MissionNames g_missionNames[4][5];
int g_realmMissionCounts[4];  // the missions in each realm

// 0x80095754
void MissionTracker::setHealthLevel(int level)
{
    m_healthLevel = level;
    g_healthBoost.set((float)level);
}

// 0x800957A0
void MissionTracker::setPowerLevel(int level)
{
    m_powerLevel = level;
    g_powerBoost.set((float)level);
}

// 0x800957EC
void MissionTracker::setZenLevel(int level)
{
    m_zenLevel = level;
    g_zenBoost.set((float)level);
}

// 0x80095838
int MissionTracker::getRealmSwordLevel()
{
    if (m_whichRealm >= 0 && m_whichRealm <= 3) {
        return m_swordLevels[g_realmSwords[m_whichRealm]];
    }
    return 0;
}

// 0x8009586C
void MissionTracker::setMission(int mission)
{
    mMission = mission;
}

// 0x80095874
MissionTracker::~MissionTracker()
{
}

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x100, fmt, args);
    va_end(args);
    buf[0xFF] = 0;
}

inline void formatText40(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x28, fmt, args);
    va_end(args);
    buf[0x27] = 0;
}


// 0x800938B8
void MissionTracker::addRescued(int count)
{
    m_rescuedHere += count;
    g_rescuedVillagers.set((float)m_rescuedHere);
    if (m_whichRealm >= 0 && m_whichRealm < 4) {
        int sword = g_realmSwords[m_whichRealm];
        int need = sword ? 30 : 60;
        int total = m_rescuedHere + m_rescuedInRealm;
        if (total >= need && total - count < need) {
            if (sword) {
                m_swordLevels[sword] = 2;
                ((Critter*)g_sim->playerCritter)->resetHonor();
                const char* names[3] = {"get_fire_sword_2", "get_crystal_sword_2", "get_electric_sword_2"};
                ELEM_ASSERT(77, m_whichRealm<3);
                getOverlays()->startOverlay(names[m_whichRealm]);
                SwordMessage msg(0x20, 0, sword);
                ((Critter*)g_sim->playerCritter)->handleMessage(&msg);
            } else {
                m_permaZen = 1;
                ((Critter*)g_sim->playerCritter)->resetHonor();
                getOverlays()->startOverlay("get_perma_zen");
            }
        }
    }
}

// 0x80093A94
MissionTracker::MissionTracker() : m_zenLevel(0), m_whichRealm(-1), m_rescuedHere(0), m_rescuedInLevel(0), m_rescuedElsewhere(0), m_villagersHere(0), m_villagersTotal(0), m_relicsFoundHere(0), m_relicsFoundInLevel(0), m_relicsFoundElsewhere(0), m_relicsHere(0), m_relicsTotal(0), m_essenceSpent(0), m_healthLevel(0), m_powerLevel(0)
{
    mMission = 0;
    m_permaZen = 0;
    readVillagers();
    readRelics();
    readRelicPowerups();
    readMissionNames();
    readSwordPowerups();
    for (int i = 0; i < 75; i++) {
        m_villagersTotal += m_levels[i].mVillagers;
        m_relicsTotal += m_levels[i].mRelics;
    }
    for (int i = 4; i >= 0; i--) {
        m_swordLevels[i] = 0;
    }
    for (int i = PD_MAX_PICKUP_TYPES - 1; i >= 0; i--) {
        m_pickupsSeen[i] = 0;
    }
    for (int result = 0; result < 4; result++) {
        for (int mode = 4; mode >= 0; mode--) {
            m_missionsDone[result][mode] = 0;
        }
    }
}

// 0x80093C14
void MissionTracker::newGame(int difficulty, int slot)
{
    m_rescuedHere = 0;
    m_rescuedInLevel = 0;
    m_rescuedElsewhere = 0;
    m_rescuedInRealm = 0;
    m_relicsFoundHere = 0;
    m_relicsFoundInLevel = 0;
    m_relicsFoundElsewhere = 0;
    m_moviesSeen[0] = 0;
    m_moviesSeen[1] = 0;
    m_moviesSeen[2] = 0;
    m_essenceSpent = 0;
    setHealthLevel(0);
    setZenLevel(0);
    setPowerLevel(0);
    mMission = difficulty;
    m_whichRealm = -1;
    for (int i = 4; i >= 0; i--) {
        m_swordLevels[i] = 0;
    }
    for (int i = PD_MAX_PICKUP_TYPES - 1; i >= 0; i--) {
        m_pickupsSeen[i] = 0;
    }
    for (int i = 0; i < 75; i++) {
        m_levels[i].forgetFound();
    }
    readPersistentValues();
    for (int result = 0; result < 4; result++) {
        for (int mode = 4; mode >= 0; mode--) {
            m_missionsDone[result][mode] = 0;
        }
    }
    SaveSlot* slot2 = getSaveSlot(slot);
    memset(slot2, 0, sizeof(SaveSlot));
    writeToSave(slot2);
}

// 0x80093D94
void MissionTracker::readVillagers()
{
    // NON-MATCHING: ours has an extra `addi r3, r1, 0x8`; the original has an extra `addi r4, r23,
    // lbl_8022F210@l` near the call to formatText.
    lua_State* L = g_luaState;
    char name[256];
    name[0] = 0;
    lua_pushstring(L, "maxvillagers");
    lua_gettable(L, LUA_GLOBALSINDEX);
    for (int realm = 0; realm < 4; realm++) {
        lua_pushstring(L, g_realmNames[realm]);
        lua_rawget(L, -2);
        lua_pushnil(L);
        while (lua_next(L, -2)) {
            const char* level = lua_tostring(L, -2);
            unsigned int count = (unsigned int)lua_tonumber(L, -1);
            formatText(name, "levels/%s/%s", g_realmNames[realm], level);
            m_levels[addLevel(name)].mVillagers = count;
            lua_settop(L, -2);
        }
        lua_settop(L, 1);
    }
    lua_settop(L, 0);
}

// 0x80093EEC
void MissionTracker::readRelicPowerups()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes larger; 113 of 211 instructions differ
    // (ours has 12 fewer), starting before the call to __14Class_800FBE84PCc.
    ConfigTable table("relicPowerups");
    m_healthBoost[0] = table.getFloat("healthBoost0", 0.0f);
    m_healthBoost[1] = table.getFloat("healthBoost1", 0.0f);
    m_healthBoost[2] = table.getFloat("healthBoost2", 0.0f);
    m_healthBoost[3] = table.getFloat("healthBoost3", 0.0f);
    m_powerBoost[0] = table.getFloat("powerBoost0", 0.0f);
    m_powerBoost[1] = table.getFloat("powerBoost1", 0.0f);
    m_powerBoost[2] = table.getFloat("powerBoost2", 0.0f);
    m_powerBoost[3] = table.getFloat("powerBoost3", 0.0f);
    m_zenBoost[0] = table.getFloat("zenBoost0", 0.0f);
    m_zenBoost[1] = table.getFloat("zenBoost1", 0.0f);
    m_zenBoost[2] = table.getFloat("zenBoost2", 0.0f);
    m_zenBoost[3] = table.getFloat("zenBoost3", 0.0f);
    m_zenCost[0] = table.getFloat("zenCost0", 0.0f);
    m_zenCost[1] = table.getFloat("zenCost1", 0.0f);
    m_zenCost[2] = table.getFloat("zenCost2", 0.0f);
    m_zenCost[3] = table.getFloat("zenCost3", 0.0f);
    // NON-MATCHING: the prices' default 0 goes through an int-to-float conversion in the original
    m_healthPrices[0] = 0;
    m_healthPrices[1] = (int)table.getFloat("healthLevel1", 0.0f);
    m_healthPrices[2] = (int)table.getFloat("healthLevel2", 0.0f);
    m_healthPrices[3] = (int)table.getFloat("healthLevel3", 0.0f);
    m_powerPrices[0] = 0;
    m_powerPrices[1] = (int)table.getFloat("powerLevel1", 0.0f);
    m_powerPrices[2] = (int)table.getFloat("powerLevel2", 0.0f);
    m_powerPrices[3] = (int)table.getFloat("powerLevel3", 0.0f);
    m_zenPrices[0] = 0;
    m_zenPrices[1] = (int)table.getFloat("zenLevel1", 0.0f);
    m_zenPrices[2] = (int)table.getFloat("zenLevel2", 0.0f);
    m_zenPrices[3] = (int)table.getFloat("zenLevel3", 0.0f);
}

// 0x80094238
void MissionTracker::readRelics()
{
    // NON-MATCHING: ours has an extra `addi r3, r1, 0x8`; the original has an extra `addi r4, r23,
    // lbl_8022F210@l` near the call to formatText.
    lua_State* L = g_luaState;
    char name[256];
    name[0] = 0;
    lua_pushstring(L, "maxrelics");
    lua_gettable(L, LUA_GLOBALSINDEX);
    for (int realm = 0; realm < 4; realm++) {
        lua_pushstring(L, g_realmNames[realm]);
        lua_rawget(L, -2);
        lua_pushnil(L);
        while (lua_next(L, -2)) {
            const char* level = lua_tostring(L, -2);
            unsigned int count = (unsigned int)lua_tonumber(L, -1);
            formatText(name, "levels/%s/%s", g_realmNames[realm], level);
            m_levels[addLevel(name)].mRelics = count;
            lua_settop(L, -2);
        }
        lua_settop(L, 1);
    }
    lua_settop(L, 0);
}

// 0x80094390
void MissionTracker::readMissionNames()
{
    ConfigTable table("missionnames");
    FixedString<0x100> name;  // unused
    for (int realm = 0; realm < 4; realm++) {
        for (int mission = 0; mission < 5; mission++) {
            FixedString<0x28> key;
            formatText40(key.mText, "%s_%d", g_realmNames[realm], mission);
            const char* text = table.getString(key.mText, 0);
            if (text) {
                g_realmMissionCounts[realm] = mission + 1;
                strlcpy((char*)g_missionNames + (realm * 500 + mission * 100), text, 100);
            }
        }
    }
}

// 0x80094478
void MissionTracker::readSwordPowerups()
{
    ConfigTable table("swordPowerups");
    m_flameLevels[0] = table.getFloat("flameLevel1", 1.0f);
    m_flameLevels[1] = table.getFloat("flameLevel2", 1.0f);
    m_crystalLevels[0] = table.getFloat("crystalLevel1", 1.0f);
    m_crystalLevels[1] = table.getFloat("crystalLevel2", 1.0f);
    m_iceLevels[0] = table.getFloat("iceLevel1", 1.0f);
    m_iceLevels[1] = table.getFloat("iceLevel2", 1.0f);
    m_elecLevels[0] = table.getFloat("elecLevel1", 1.0f);
    m_elecLevels[1] = table.getFloat("elecLevel2", 1.0f);
}

// 0x80095A04
const char* MissionTracker::movieLevel(const char* level)
{
    const char* movies[7][2] = {
        {"levels/movies/archeologist_intro", "levels/cave/cave_1b"},
        {"levels/movies/city_intro", "levels/city/city_1"},
        {"levels/movies/extor", "levels/city/city_3b"},
        {"levels/movies/meet_king", "levels/village/village_2a"},
        {"levels/movies/village_outro", "levels/village/village_boss"},
        {"levels/movies/tree_spirit", "levels/grove/grove_3c"},
        {"levels/movies/cave_outro", "levels/cave/cave_boss"},
    };
    for (int i = 0; i < 7; i++) {
        if (!strcmp(level, movies[i][0])) {
            return movies[i][1];
        }
    }
    return level;
}

// 0x80094580
int MissionTracker::sameLevel(const char* arg, const char* buf)
{
    arg = movieLevel(arg);
    buf = movieLevel(buf);
    int count = strlen(arg);
    if (isalpha(arg[count - 1])) {
        count--;
    }
    return strncmp(arg, buf, count) == 0;
}

// 0x8009472C
int MissionTracker::getRealm(const char* level)
{
    level = movieLevel(level);
    const char* prefix = "levels/";
    if (strlen(level) > strlen(prefix) && !strncmp(level, prefix, strlen(prefix))) {
        for (int result = 0; result < 4; result++) {
            if (!strncmp(level + strlen(prefix), g_realmNames[result], strlen(g_realmNames[result]))) {
                return result;
            }
        }
    }
    return -1;
}

// 0x80094894
int MissionTracker::getMission(const char* level)
{
    level = movieLevel(level);
    const char* upper = strchr(level, '_');
    if (!upper) {
        return -1;
    }
    if (strcasecmp(upper + 1, "boss")) {
        if ((unsigned int)(upper[1] - '1') < 5) {
            return upper[1] - '1';
        }
        return -1;
    }
    return g_realmMissionCounts[getRealm(level)] - 1;
}

// 0x800949D4
int MissionTracker::sameRealm(const char* arg, const char* buf)
{
    arg = movieLevel(arg);
    buf = movieLevel(buf);
    int same = 0;
    if (getRealm(arg) == getRealm(buf) && getRealm(arg) != -1) {
        same = 1;
    }
    return same;
}

// 0x80094B7C
void MissionTracker::enterLevel(const char* level)
{
    m_currentLevel = level;
    m_whichRealm = getRealm(level);
    m_mission = getMission(level);
    if (m_mission < 5) {
        m_missionsDone[m_whichRealm][m_mission] = 1;
    }
    m_rescuedHere = 0;
    m_relicsFoundHere = 0;
    m_rescuedInLevel = 0;
    m_rescuedElsewhere = 0;
    m_rescuedInRealm = 0;
    m_relicsFoundInLevel = 0;
    m_relicsFoundElsewhere = 0;
    m_villagersHere = 0;
    m_relicsHere = 0;
    for (int i = 0; i < 75 && strlen(m_levels[i].mName); i++) {
        if (!strcmp(m_levels[i].mName, level)) {
            m_rescuedHere = m_levels[i].mVillagersRescued;
            m_relicsFoundHere = m_levels[i].mRelicsFound;
            m_villagersHere += m_levels[i].mVillagers;
            m_relicsHere += m_levels[i].mRelics;
        } else {
            m_rescuedElsewhere += m_levels[i].mVillagersRescued;
            m_relicsFoundElsewhere += m_levels[i].mRelicsFound;
            if (sameLevel(m_currentLevel.mText, m_levels[i].mName)) {
                m_rescuedInLevel += m_levels[i].mVillagersRescued;
                m_relicsFoundInLevel += m_levels[i].mRelicsFound;
                m_villagersHere += m_levels[i].mVillagers;
                m_relicsHere += m_levels[i].mRelics;
            }
            if (sameRealm(m_currentLevel.mText, m_levels[i].mName)) {
                m_rescuedInRealm += m_levels[i].mVillagersRescued;
            }
        }
    }
}

// 0x80094D4C
void MissionTracker::loadFromSave(const SaveSlot* slot)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 42 of 147 instructions differ
    // (ours has 1 fewer), starting before the call to MissionTracker::findLevel.
    for (int i = 0; i < 75 && strlen(slot->mLevels[i].mText); i++) {
        int level = findLevel(slot->mLevels[i].mText);
        if (level >= 0) {
            m_levels[level].mVillagersRescued = slot->mVillagersRescued[i];
            m_levels[level].mRelicsFound = slot->mRelicsFound[i];
        }
    }
    int difficulty = slot->mMission;
    mMission = difficulty;
    g_gameDifficulty.mSetting->setValue(difficulty);
    m_healthLevel = slot->mHealthLevel;
    m_powerLevel = slot->mPowerLevel;
    m_zenLevel = slot->mZenLevel;
    m_essenceSpent = slot->mEssenceSpent;
    g_healthBoost.set((float)m_healthLevel);
    g_zenBoost.set((float)m_zenLevel);
    g_powerBoost.set((float)m_powerLevel);
    for (int i = 0; i < 5; i++) {
        m_swordLevels[i] = slot->mSwordLevels[i];
    }
    for (int realm = 0; realm < 4; realm++) {
        for (int mission = 0; mission < 5; mission++) {
            m_missionsDone[realm][mission] = slot->mMissionsDone[realm][mission];
        }
    }
    for (int i = 0; i < PD_MAX_PICKUP_TYPES; i++) {
        m_pickupsSeen[i] = slot->unkA8[i];
    }
    for (int i = 0; i < 3; i++) {
        m_moviesSeen[i] = slot->mMoviesSeen[i];
    }
    m_permaZen = slot->mPermaZen;
    int level = findLevel(m_currentLevel.mText);
    if (level >= 0) {
        m_rescuedHere = m_levels[level].mVillagersRescued;
        m_relicsFoundHere = m_levels[level].mRelicsFound;
    }
}

// 0x80094F98
void MissionTracker::writeToSave(SaveSlot* slot)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 59 of 134 instructions differ
    // (ours has 1 fewer), starting before the call to MissionTracker::findLevel.
    slot->mMission = mMission;
    int level = findLevel(m_currentLevel.mText);
    if (level < 0) {
        return;
    }
    m_levels[level].mVillagersRescued = m_rescuedHere;
    m_levels[level].mRelicsFound = m_relicsFoundHere;
    int saveIndex = findLevelIndex(slot, m_currentLevel.mText, 1);
    ELEM_ASSERT(641, saveIndex>=0);
    unsigned int i;
    for (i = 0; i < 75 && strlen(slot->mLevels[i].mText); i++) {
        int slotLevel = findLevel(slot->mLevels[i].mText);
        if (slotLevel >= 0) {
            slot->mVillagersRescued[i] = m_levels[slotLevel].mVillagersRescued;
            slot->mRelicsFound[i] = m_levels[slotLevel].mRelicsFound;
        }
    }
    for (i = 0; i < 5; i++) {
        slot->mSwordLevels[i] = m_swordLevels[i];
    }
    slot->mHealthLevel = m_healthLevel;
    slot->mPowerLevel = m_powerLevel;
    slot->mZenLevel = m_zenLevel;
    slot->mEssenceSpent = m_essenceSpent;
    slot->mPermaZen = m_permaZen;
    for (int realm = 0; realm < 4; realm++) {
        for (int mission = 0; mission < 5; mission++) {
            slot->mMissionsDone[realm][mission] = m_missionsDone[realm][mission];
        }
    }
    for (i = 0; i < PD_MAX_PICKUP_TYPES; i++) {
        slot->unkA8[i] = m_pickupsSeen[i];
    }
    for (i = 0; i < 3; i++) {
        slot->mMoviesSeen[i] = m_moviesSeen[i];
    }
}

// 0x800951B0
int MissionTracker::getLevelTotals(int realm, int mission, int* villagers, int* maxVillagers, int* relics,
                                int* maxRelics)
{
    // NON-MATCHING: deferred here, not in the original (the formatText80 copy moves too); the
    // original's stack frame is 0x8 bytes larger; 28 of 99 instructions differ (ours has 2 fewer).
    *maxRelics = 0;
    *relics = 0;
    *maxVillagers = 0;
    *villagers = 0;
    if (mission == g_realmMissionCounts[realm] - 1) {
        *maxRelics = -1;
        *relics = -1;
        *maxVillagers = -1;
        *villagers = -1;
        return 1;
    }
    FixedString<0x4C> name;
    formatText80(name.mText, "levels/%s/%s_%d", g_realmNames[realm], g_realmNames[realm], mission + 1);
    if (sameLevel(name.mText, m_currentLevel.mText)) {
        *villagers = m_rescuedHere + m_rescuedInLevel;
        *maxVillagers = m_villagersHere;
        *relics = m_relicsFoundHere + m_relicsFoundInLevel;
        *maxRelics = m_relicsHere;
    } else {
        for (int i = 0; i < 75 && strlen(m_levels[i].mName); i++) {
            if (sameLevel(name.mText, m_levels[i].mName)) {
                *villagers += m_levels[i].mVillagersRescued;
                *maxVillagers += m_levels[i].mVillagers;
                *relics += m_levels[i].mRelicsFound;
                *maxRelics += m_levels[i].mRelics;
            }
        }
    }
    return 1;
}

// 0x80095AD0
int MissionTracker::addLevel(const char* level)
{
    for (int i = 0; i < 75; i++) {
        char* str = m_levels[i].mName;
        if (!strcmp(str, level)) {
        found:
            return i;
        }
        if (!strlen(str)) {
            if (level) {
                strlcpy(str, level, 0x50);
            } else {
                *str = 0;
            }
            goto found;
        }
    }
    return -1;
}

// 0x80095B74
int MissionTracker::findLevel(const char* level)
{
    for (int i = 0; i < 75; i++) {
        if (!strcmp(m_levels[i].mName, level)) {
            return i;
        }
    }
    return -1;
}

// 0x80095BD4
float MissionTracker::getFlamePower()
{
    if (!m_swordLevels[1]) {
        return 1.0f;
    }
    return m_flameLevels[m_swordLevels[1] - 1];
}

// 0x80095C00
float MissionTracker::getCrystalPower()
{
    if (!m_swordLevels[2]) {
        return 1.0f;
    }
    return m_crystalLevels[m_swordLevels[2] - 1];
}

// 0x80095C2C
float MissionTracker::getIcePower()
{
    if (!m_swordLevels[3]) {
        return 1.0f;
    }
    return m_iceLevels[m_swordLevels[3] - 1];
}

// 0x80095C58
float MissionTracker::getElecPower()
{
    if (!m_swordLevels[4]) {
        return 1.0f;
    }
    return m_elecLevels[m_swordLevels[4] - 1];
}

// 0x80095C84
void MissionTracker::pickupSeen(unsigned int index, int show)
{
    const char* names[PD_MAX_PICKUP_TYPES] = {
        "first_relic", "first_honor_spark", "first_honor_coin", "first_health_squid",
        "first_health_sushi", "first_armor", "first_stars", "first_arrows", "first_key",
        "attack_scroll1", "attack_scroll2", "attack_scroll3", "attack_scroll4", "attack_scroll5",
        "attack_scroll6", "attack_scroll7", "attack_scroll8", "attack_scroll9", "attack_scroll10",
        "attack_scroll11", "attack_scroll12", "first_checkpoint", "first_map_tablet",
    };
    ELEM_ASSERT(780, index>=0&&index<PD_MAX_PICKUP_TYPES);
    if (!m_pickupsSeen[index]) {
        if (show) {
            getOverlays()->startOverlay(names[index]);
        }
        m_pickupsSeen[index] = 1;
    }
}

// 0x80095DB8
void MissionTracker::printDebug()
{
    formatDebugLines();
    for (int i = 0; i < 75; i++) {
    }
}

// 0x80095DE4
void MissionTracker::formatDebugLines()
{
    // NON-MATCHING: the original compares a signed counter (cmpwi) that loop.c didn't reverse;
    // an `int` here is reversed into a count-down (its address givs are all reduced in the first
    // loop pass, so the second sees a plain counter), and `unsigned` keeps the cmplwi.
    for (unsigned int i = 0; i < 75; i++) {
        LevelMissions& level = m_levels[i];
        sprintf(m_debugLines[i], "%36.36s%4d%4d%4d%4d", level.mName, level.mRelicsFound, level.mVillagersRescued, level.mRelics, level.mVillagers);
    }
}

// 0x80095E50
const char* MissionTracker::getDebugLine(int i)
{
    if (!(i >= 0)) {
        return "                        Mission Name  cR  cV  mR  mV";
    }
    return m_debugLines[i];
}

// 0x80095E78
int MissionTracker::getPercentComplete()
{
    return (m_rescuedHere + m_rescuedElsewhere + (m_relicsFoundHere + m_relicsFoundElsewhere)) * 100 / (m_villagersTotal + m_relicsTotal);
}

// 0x80095EAC
int MissionTracker::getMissionCount(unsigned int realm)
{
    ELEM_ASSERT(833, (realm>=0) && (realm<4));
    return g_realmMissionCounts[realm];
}

// 0x80095F28
const char* MissionTracker::getNextMissionName(unsigned int realm, unsigned int mission)
{
    ELEM_ASSERT(839, (realm>=0) && (realm<4));
    ELEM_ASSERT(840, (mission>=0) && (mission<5));
    if (mission == g_realmMissionCounts[realm] - 1) {
        mission = 0;
    } else {
        mission++;
    }
    // the name's offset is computed before the array's address is added
    return (const char*)g_missionNames + (realm * 500 + mission * 100);
}

inline void formatText80(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x50, fmt, args);
    va_end(args);
    buf[0x4F] = 0;
}

// 0x800960D0
int MissionTracker::setLevelProgress(const char* level, int villagers, int relics)
{
    int i = findLevel(level);
    if (i < 0) {
        return 0;
    }
    m_levels[i].mRelicsFound = relics;
    m_levels[i].mVillagersRescued = villagers;
    return 1;
}

// 0x80096164
void MissionTracker::setMovieSeen(int movie, int seen)
{
    m_moviesSeen[movie] = seen;
    for (int slot = 0; slot < 4; slot++) {
        SaveSlot* slot2 = getSaveSlot(slot);
        slot2->mMoviesSeen[movie] = (slot2->mMoviesSeen[movie] != 0) | (seen != 0);
    }
}

// 0x800961F4
LevelMissions::LevelMissions()
{
    mName[0] = 0;
    mRelicsFound = 0;
    mVillagersRescued = 0;
    mRelics = 0;
    mVillagers = 0;
}

// 0x80096218
void LevelMissions::forgetFound()
{
    mRelicsFound = 0;
    mVillagersRescued = 0;
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
MissionNames g_missionNames[4][5];
SharedVarHandle g_rescuedVillagers("rescued_villagers", 0.0f);
SharedVarHandle g_healthBoost("health_boost", 0.0f);
SharedVarHandle g_powerBoost("power_boost", 0.0f);
SharedVarHandle g_zenBoost("zen_boost", 0.0f);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE9AC = 0;
int lbl_803BE9B0 = 0;
int lbl_803BE9B4 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
