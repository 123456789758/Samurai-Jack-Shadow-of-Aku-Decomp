#ifndef JACKMAIN_MISSIONTRACKER_H
#define JACKMAIN_MISSIONTRACKER_H
// The missions and the player's progress (jackmain/missiontracker.cpp): the villagers and relics
// of every level, the shrines' levels and prices, the swords, the pickups seen, and the copy kept
// in a save slot. m_whichRealm is named by its assert. All names are placeholders (see CLAUDE.md).

#include "elem/unk_8008D2AC.h"

#define PD_MAX_PICKUP_TYPES 23  // named by an assert

struct Struct_800C6E18;  // a save slot

// A level's villagers and relics
struct Struct_800961F4 {
    Struct_800961F4();
    void fn_80096218();  // forgets what was found

    char unk0[0x50];  // its name
    int unk50;  // relics found
    int unk54;  // villagers rescued
    int unk58;  // relics
    int unk5C;  // villagers
};

class Class_80093A94 {
public:
    float fn_80093A94_inline() const { return unk94[unk88]; }  // the health boost
    float fn_80093A94_inline3() const { return unkA4[unk8C]; }  // the power boost
    float fn_80093A94_inline2() const { return unkB4[unk90]; }  // the zen boost
    Class_80093A94();
    ~Class_80093A94();
    void fn_800938B8(int n);  // n more villagers rescued
    void fn_80093C14(int difficulty, int slot);  // a new game
    void fn_80093D94();  // reads the villagers per level
    void fn_80093EEC();  // reads the relics' powerups and the shrines' prices
    void fn_80094238();  // reads the relics per level
    void fn_80094390();  // reads the missions' names
    void fn_80094478();  // reads the swords' powerups
    static int fn_80094580(const char* a, const char* b);  // the same level
    static int fn_8009472C(const char* level);  // its realm
    static int fn_80094894(const char* level);  // its mission
    static int fn_800949D4(const char* a, const char* b);  // the same realm
    void fn_80094B7C(const char* level);  // enters a level
    void fn_80094D4C(const Struct_800C6E18* s);  // loads
    void fn_80094F98(Struct_800C6E18* s);  // saves
    int fn_800951B0(int realm, int mission, int* villagers, int* maxVillagers, int* relics, int* maxRelics);
    void fn_80095754(int level);  // the health level
    void fn_800957A0(int level);  // the power level
    void fn_800957EC(int level);  // the zen level
    int fn_80095838();  // the realm's sword's level
    void fn_8009586C(int mission);
    static const char* fn_80095A04(const char* level);  // the level a movie stands for
    int fn_80095AD0(const char* level);  // a level's index, added if it is new
    int fn_80095B74(const char* level);  // a level's index (-1: none)
    float fn_80095BD4();  // the swords' powers
    float fn_80095C00();
    float fn_80095C2C();
    float fn_80095C58();
    void fn_80095C84(unsigned int index, int show);  // a pickup was seen
    void fn_80095DB8();  // debug
    void fn_80095DE4();  // formats the debug lines
    const char* fn_80095E50(int i);  // a debug line (-1: the header)
    int fn_80095E78();  // percent complete
    int fn_80095EAC(unsigned int realm);  // its missions
    const char* fn_80095F28(unsigned int realm, unsigned int mission);  // the next mission's name
    int fn_800960D0(const char* level, int villagers, int relics);
    void fn_80096164(int movie, int seen);

    int unk0[4][5];  // the missions done, by realm
    int m_whichRealm;
    unsigned int unk54;  // the mission
    int unk58;  // villagers rescued here
    int unk5C;  // in the other parts of this level
    int unk60;  // elsewhere
    int unk64;  // in this realm
    int unk68;  // villagers here
    int unk6C;  // villagers everywhere
    int unk70;  // relics found here
    int unk74;  // in the other parts of this level
    int unk78;  // elsewhere
    int unk7C;  // relics here
    int unk80;  // relics everywhere
    int unk84;  // essence spent
    int unk88;  // health level
    int unk8C;  // power level
    int unk90;  // zen level
    float unk94[4];  // healthBoost0-3
    float unkA4[4];  // powerBoost0-3
    float unkB4[4];  // zenBoost0-3
    float unkC4[4];  // zenCost0-3
    float unkD4[2];  // flame levels 1-2
    float unkDC[2];  // crystal levels 1-2
    float unkE4[2];  // ice levels 1-2
    float unkEC[2];  // elec levels 1-2
    int unkF4[4];  // the health levels' prices
    int unk104[4];  // the power levels'
    int unk114[4];  // the zen levels'
    int unk124[5];  // the swords' levels, by element (0: perma zen)
    int unk138[3];  // the movies seen
    Struct_800961F4 unk144[75];  // the levels
    Class_8008D2AC<0x50> unk1D64;  // the current level
    int unk1DB4[PD_MAX_PICKUP_TYPES];  // the pickups seen
    char unk1E10[75][0xA0];  // the debug lines
    int unk4CF0;  // the mission
    int unk4CF4;  // perma zen
};

extern Class_80093A94* g_pMissionTracker;  // jackmain/game.cpp

#endif
