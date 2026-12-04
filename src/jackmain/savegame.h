#ifndef JACKMAIN_SAVEGAME_H
#define JACKMAIN_SAVEGAME_H
// The file name is made up (the original's isn't known).
// The save game (jackmain/savegame.cpp): four slots in one memory card file. The names are made up,
// and the unmatched functions keep their address names.
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include "elem/fixedstring.h"

class NodeGraph;
struct RenderLevelDef;

// Where the player starts
struct StartPoint {
    /* 0x00 */ Vec unk0;
    /* 0x0C */ Quat unkC;
    /* 0x1C */ short mCell;
};

// A save slot
struct SaveSlot {
    SaveSlot();

    /* 0x000 */ int mInUse;
    /* 0x004 */ StartPoint unk4;
    /* 0x024 */ int mHealth;
    /* 0x028 */ int mHonor;
    /* 0x02C */ int unk2C;
    /* 0x030 */ int unk30;
    /* 0x034 */ int unk34;
    /* 0x038 */ int unk38;
    /* 0x03C */ int mArmor;
    /* 0x040 */ int unk40;
    /* 0x044 */ int unk44;
    /* 0x048 */ int mMission;
    /* 0x04C */ signed char mSwordLevels[5];  // the swords' levels
    /* 0x051 */ signed char mHealthLevel;
    /* 0x052 */ signed char mPowerLevel;
    /* 0x053 */ signed char mZenLevel;
    /* 0x054 */ int mEssenceSpent;
    /* 0x058 */ int mMissionsDone[4][5];
    /* 0x0A8 */ int unkA8[23];  // PD_MAX_PICKUP_TYPES
    /* 0x104 */ int unk104;
    /* 0x108 */ FixedString<0x50> mLevel;
    /* 0x158 */ FixedString<0x50> mStartSpot;
    /* 0x1A8 */ int mHasStartSpot;
    /* 0x1AC */ int unk1AC;
    /* 0x1B0 */ int unk1B0;
    /* 0x1B4 */ FixedString<0x50> mLevels[75];
    /* 0x1924 */ char mGraphStates[60000];  // their node graphs' state
    /* 0x10384 */ int mGraphStateStarts[76];  // where each level's starts in mGraphStates
    /* 0x104B4 */ unsigned char mBoolCount;  // how many persistant bools
    /* 0x104B5 */ unsigned char mFloatCount;  // floats
    /* 0x104B6 */ unsigned char mByteCount;  // bytes
    /* 0x104B7 */ char unk104B7;
    /* 0x104B8 */ int unk104B8[30];
    /* 0x10530 */ float unk10530[3];
    /* 0x1053C */ unsigned char unk1053C[5];
    /* 0x10542 */ short mVillagersRescued[75];
    /* 0x105D8 */ short mRelicsFound[75];
    /* 0x1066E */ signed char mPercentComplete;  // -1: empty
    /* 0x1066F */ char unk1066F;
    /* 0x10670 */ int mMoviesSeen[3];
    /* 0x1067C */ int mPermaZen;
};

int fn_800C34C4();  // whether the card has other saves
int fn_800C35D8(int slot);  // loads a slot
int reloadGame(int slot, const char* spot);  // loads the game again
int checkpoint(int slot, const char* spot, const char* level);
int fn_800C3BB0(SaveSlot* s, const char* level, NodeGraph* graph, const RenderLevelDef* res);
int fn_800C3D94(SaveSlot* s, const char* level, NodeGraph* graph);
int fn_800C3FA0(int a);  // checks the cards for saving (frontend.cpp's assert calls it checkCardsForSaving)
int fn_800C4E6C(void* buf);  // checks the cards for loading
void resetSave();
int fn_800C5AC0(int slot, int* done);  // writes the save
int isThisSave(int slot, int* same);  // whether the save on the card is this one
int isCardIn();
int saveGame(int slot, const char* spot, const char* level, int check, int* done);  // saves
int clearSlot(int slot);
void startSlotLevel(int a, int slot);
int getSaveProgress(int* done);
int getLoadProgress(int* done);
int fn_800C6D48(SaveSlot* s, const char* level, int add);  // a level's index there
SaveSlot* getSaveSlot(int slot);
int checkCardsForLoading();
int checkReadCards();
void formatCardSlot(int a);
void deleteGameSave();  // deletes the save
void fn_800C6ED4();
void fn_800C6ED8(int status);

#endif
