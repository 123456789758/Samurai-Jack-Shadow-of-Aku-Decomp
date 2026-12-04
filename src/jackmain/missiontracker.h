#ifndef JACKMAIN_MISSIONTRACKER_H
#define JACKMAIN_MISSIONTRACKER_H
// The file name is made up (the original's isn't known).
// The missions and the player's progress (jackmain/missiontracker.cpp): the villagers and relics of
// every level, the shrines' levels and prices, the swords, the pickups seen, and the copy kept in a
// save slot. m_whichRealm is named by its assert. The names are made up, and the unmatched
// functions keep their address names.

#include "elem/fixedstring.h"

#define PD_MAX_PICKUP_TYPES 23  // named by an assert

struct SaveSlot;  // a save slot

// A level's villagers and relics
struct LevelMissions {
    LevelMissions();
    void forgetFound();  // forgets what was found

    /* 0x00 */ char mName[0x50];
    /* 0x50 */ int mRelicsFound;
    /* 0x54 */ int mVillagersRescued;
    /* 0x58 */ int mRelics;
    /* 0x5C */ int mVillagers;
};

class MissionTracker {
public:
    float fn_80093A94_inline() const { return m_healthBoost[m_healthLevel]; }  // the health boost
    float fn_80093A94_inline3() const { return m_powerBoost[m_powerLevel]; }  // the power boost
    float fn_80093A94_inline2() const { return m_zenBoost[m_zenLevel]; }  // the zen boost
    MissionTracker();
    ~MissionTracker();
    void addRescued(int n);  // n more villagers rescued
    void newGame(int difficulty, int slot);
    void fn_80093D94();  // reads the villagers per level
    void fn_80093EEC();  // reads the relics' powerups and the shrines' prices
    void fn_80094238();  // reads the relics per level
    void fn_80094390();  // reads the missions' names
    void readSwordPowerups();
    static int sameLevel(const char* a, const char* b);
    static int getRealm(const char* level);  // its realm
    static int getMission(const char* level);
    static int sameRealm(const char* a, const char* b);  // the same realm
    void enterLevel(const char* level);
    void fn_80094D4C(const SaveSlot* s);  // loads
    void fn_80094F98(SaveSlot* s);  // saves
    int fn_800951B0(int realm, int mission, int* villagers, int* maxVillagers, int* relics, int* maxRelics);
    void setHealthLevel(int level);
    void setPowerLevel(int level);
    void setZenLevel(int level);
    int getRealmSwordLevel();  // the realm's sword's level
    void setMission(int mission);
    static const char* movieLevel(const char* level);  // the level a movie stands for
    int addLevel(const char* level);  // a level's index, added if it is new
    int findLevel(const char* level);  // a level's index (-1: none)
    float getFlamePower();  // the swords' powers
    float getCrystalPower();
    float getIcePower();
    float getElecPower();
    void pickupSeen(unsigned int index, int show);  // a pickup was seen
    void printDebug();  // debug
    void fn_80095DE4();  // formats the debug lines
    const char* getDebugLine(int i);  // -1: the header
    int getPercentComplete();
    int getMissionCount(unsigned int realm);  // its missions
    const char* getNextMissionName(unsigned int realm, unsigned int mission);
    int setLevelProgress(const char* level, int villagers, int relics);
    void setMovieSeen(int movie, int seen);

    /* 0x000 */ int m_missionsDone[4][5];  // the missions done, by realm
    /* 0x0050 */ int m_whichRealm;
    /* 0x054 */ unsigned int m_mission;  // the mission
    /* 0x058 */ int m_rescuedHere;  // villagers rescued here
    /* 0x05C */ int m_rescuedInLevel;  // in the other parts of this level
    /* 0x060 */ int m_rescuedElsewhere;  // elsewhere
    /* 0x064 */ int m_rescuedInRealm;  // in this realm
    /* 0x068 */ int m_villagersHere;  // villagers here
    /* 0x06C */ int m_villagersTotal;  // villagers everywhere
    /* 0x070 */ int m_relicsFoundHere;  // relics found here
    /* 0x074 */ int m_relicsFoundInLevel;  // in the other parts of this level
    /* 0x078 */ int m_relicsFoundElsewhere;  // elsewhere
    /* 0x07C */ int m_relicsHere;  // relics here
    /* 0x080 */ int m_relicsTotal;  // relics everywhere
    /* 0x084 */ int m_essenceSpent;  // essence spent
    /* 0x088 */ int m_healthLevel;  // health level
    /* 0x08C */ int m_powerLevel;  // power level
    /* 0x090 */ int m_zenLevel;  // zen level
    /* 0x094 */ float m_healthBoost[4];  // healthBoost0-3
    /* 0x0A4 */ float m_powerBoost[4];  // powerBoost0-3
    /* 0x0B4 */ float m_zenBoost[4];  // zenBoost0-3
    /* 0x0C4 */ float m_zenCost[4];  // zenCost0-3
    /* 0x0D4 */ float m_flameLevels[2];  // flame levels 1-2
    /* 0x0DC */ float m_crystalLevels[2];  // crystal levels 1-2
    /* 0x0E4 */ float m_iceLevels[2];  // ice levels 1-2
    /* 0x0EC */ float m_elecLevels[2];  // elec levels 1-2
    /* 0x0F4 */ int m_healthPrices[4];  // the health levels' prices
    /* 0x104 */ int m_powerPrices[4];  // the power levels'
    /* 0x114 */ int m_zenPrices[4];  // the zen levels'
    /* 0x124 */ int m_swordLevels[5];  // the swords' levels, by element (0: perma zen)
    /* 0x138 */ int m_moviesSeen[3];  // the movies seen
    /* 0x144 */ LevelMissions m_levels[75];  // the levels
    /* 0x1D64 */ FixedString<0x50> m_currentLevel;  // the current level
    /* 0x1DB4 */ int m_pickupsSeen[PD_MAX_PICKUP_TYPES];  // the pickups seen
    /* 0x1E10 */ char m_debugLines[75][0xA0];  // the debug lines
    /* 0x4CF0 */ int mMission;
    /* 0x4CF4 */ int m_permaZen;  // perma zen
};

extern MissionTracker* g_pMissionTracker;  // jackmain/game.cpp

#endif
