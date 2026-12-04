#ifndef JACKMAIN_SAVEGAME_H
#define JACKMAIN_SAVEGAME_H
// The file name is made up (the original's isn't known).
// The save game (jackmain/savegame.cpp): four slots in one memory card file. The names are made up;
// the functions whose purpose is unknown keep their address names.
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include "elem/fixedstring.h"

class NodeGraph;
struct RenderLevelDef;

// Where the player starts
struct StartPoint {
    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Quat mRotation;
    /* 0x1C */ short mCell;
};

// A save slot
struct SaveSlot {
    SaveSlot();

    /* 0x000 */ int mInUse;
    /* 0x004 */ StartPoint mStart;
    /* 0x024 */ int mHealth;
    /* 0x028 */ int mHonor;
    /* 0x02C */ int mStars;
    /* 0x030 */ int mMaxStars;
    /* 0x034 */ int mArrows;
    /* 0x038 */ int mMaxArrows;
    /* 0x03C */ int mArmor;
    /* 0x040 */ int mArmorLevel;
    /* 0x044 */ int mArmorHits;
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
    /* 0x104B8 */ int mPersistentValues[30];
    /* 0x10530 */ float mFloatValues[3];
    /* 0x1053C */ unsigned char mByteValues[5];
    /* 0x10542 */ short mVillagersRescued[75];
    /* 0x105D8 */ short mRelicsFound[75];
    /* 0x1066E */ signed char mPercentComplete;  // -1: empty
    /* 0x1066F */ char unk1066F;
    /* 0x10670 */ int mMoviesSeen[3];
    /* 0x1067C */ int mPermaZen;
};

int hasOtherSaves();  // whether the card has other saves
int loadSlot(int slot);
int reloadGame(int slot, const char* spot);  // loads the game again
int checkpoint(int slot, const char* spot, const char* level);
int restoreLevelState(SaveSlot* s, const char* level, NodeGraph* graph, const RenderLevelDef* res);
int saveLevelState(SaveSlot* slot, const char* level, NodeGraph* graph);  // the level's node graph
int checkCardsForSaving(int arg);  // real (assert)
int checkCards(void* buf);  // checks the cards, reading the save into buf
void resetSave();
int writeSaveSlot(int slot, int* done);  // writes the save
int isThisSave(int slot, int* same);  // whether the save on the card is this one
int isCardIn();
int saveGame(int slot, const char* spot, const char* level, int check, int* done);  // saves
int clearSlot(int slot);
void startSlotLevel(int a, int slot);
int getSaveProgress(int* done);
int getLoadProgress(int* done);
int findLevelIndex(SaveSlot* slot, const char* level, int add);  // add: a new entry if it isn't there
SaveSlot* getSaveSlot(int slot);
int checkCardsForLoading();
int checkReadCards();
void formatCardSlot(int a);
void deleteGameSave();  // deletes the save
void fn_800C6ED4();
void fn_800C6ED8(int status);

#endif
