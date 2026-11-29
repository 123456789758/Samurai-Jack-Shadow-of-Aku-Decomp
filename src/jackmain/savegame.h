#ifndef JACKMAIN_SAVEGAME_H
#define JACKMAIN_SAVEGAME_H
// The save game (jackmain/savegame.cpp): four slots in one memory card file. All names are
// placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/unk_8008D2AC.h"

class Class_8011127C;
struct Struct_80133F68;

// Where the player starts
struct Struct_800C6E18_Start {
    Vec unk0;
    Quat unkC;
    short unk1C;  // the cell
};

// A save slot
struct Struct_800C6E18 {
    Struct_800C6E18();

    int unk0;  // in use
    Struct_800C6E18_Start unk4;
    int unk24;  // health
    int unk28;  // honor
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;  // the armor
    int unk40;
    int unk44;
    int unk48;  // the mission
    signed char unk4C[5];  // the swords' levels
    signed char unk51;  // health level
    signed char unk52;  // power level
    signed char unk53;  // zen level
    int unk54;  // essence spent
    int unk58[4][5];  // the missions done
    int unkA8[23];  // PD_MAX_PICKUP_TYPES
    int unk104;
    Class_8008D2AC<0x50> unk108;  // the level
    Class_8008D2AC<0x50> unk158;  // the start spot
    int unk1A8;  // has a start spot
    int unk1AC;
    int unk1B0;
    Class_8008D2AC<0x50> unk1B4[75];  // the levels
    char unk1924[60000];  // their node graphs' state
    int unk10384[76];  // where each level's starts in unk1924
    unsigned char unk104B4;  // how many persistant bools
    unsigned char unk104B5;  // floats
    unsigned char unk104B6;  // bytes
    char unk104B7;
    int unk104B8[30];
    float unk10530[3];
    unsigned char unk1053C[5];
    short unk10542[75];  // villagers rescued
    short unk105D8[75];  // relics found
    signed char unk1066E;  // percent complete (-1: empty)
    char unk1066F;
    int unk10670[3];  // the movies seen
    int unk1067C;  // perma zen
};

int fn_800C34C4();  // whether the card has other saves
int fn_800C35D8(int slot);  // loads a slot
int fn_800C3878(int slot, const char* spot);  // loads the game again
int fn_800C3A54(int slot, const char* spot, const char* level);  // a checkpoint
int fn_800C3BB0(Struct_800C6E18* s, const char* level, Class_8011127C* graph, const Struct_80133F68* res);
int fn_800C3D94(Struct_800C6E18* s, const char* level, Class_8011127C* graph);
int fn_800C3FA0(int a);  // checks the cards for saving
int fn_800C4E6C(void* buf);  // checks the cards for loading
void fn_800C59A4();
int fn_800C5AC0(int slot, int* done);  // writes the save
int fn_800C5EAC(int slot, int* same);  // whether the save on the card is this one
int fn_800C6A1C();  // a card is in
int fn_800C6A54(int slot, const char* spot, const char* level, int check, int* done);  // saves
int fn_800C6B40(int slot);  // clears a slot
void fn_800C6BAC(int a, int slot);
int fn_800C6C20(int* done);  // the save's progress
int fn_800C6CD4(int* done);  // the load's progress
int fn_800C6D48(Struct_800C6E18* s, const char* level, int add);  // a level's index there
Struct_800C6E18* fn_800C6E18(int slot);
int fn_800C6E34();  // checks the cards for loading
int fn_800C6E5C();
void fn_800C6E84(int a);
void fn_800C6EA4();  // deletes the save
void fn_800C6ED4();
void fn_800C6ED8(int status);

#endif
