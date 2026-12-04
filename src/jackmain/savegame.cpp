#line 2 "c:/ad/jack/src/jackmain/savegame.cpp"
// The save game: four slots in one memory card file ("SAMJACK"), the checkpoints, the node graphs'
// saved state per level, and the card checks the menus use. The names are made up, and the
// unmatched functions keep their address names.
// NON-MATCHING: 9 of 38 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <set>
#include <vector>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"
#include "elem/bent/md5.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/resourcemanager.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/levelrequest.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegame.h"
#include "elem/unk_basicstring.h"

extern "C" long long OSGetTime(void);

#include "elem/mud/gamecube/memcard.h"

void getPermanentFiles(FileNameSet& out);  // the files that are loaded
void* findTexture(const char* name, ResourceSet* a);  // a texture by name
void newMissions();  // a new set of missions (jackmain/game.cpp)
void waitForFiles();  // waits for the files to load (jackmain/game.cpp)

class Sword {
public:
    void sheathe();
};
extern Sword* g_sword;

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

// A request to go somewhere (the sim's unkDC->unk10, as in jackmain/game.cpp)
struct GotoRequest {
    /* 0x000 */ FixedString<0x104> mMovie;  // a movie or what to do
    /* 0x104 */ FixedString<0x104> mLevel;
    /* 0x208 */ FixedString<0x104> mStartSpot;
};

// A start position (the sim's unkDC->unk8)
struct StartPosition {
    StartPosition() { unk1C = -1; }

    StartPosition& operator=(const StartPoint& o)
    {
        unk0 = o.unk0;
        unkC = o.unkC;
        unk1C = o.mCell;
        return *this;
    }

    /* 0x00 */ Vec unk0;
    /* 0x0C */ Quat unkC;
    /* 0x1C */ short unk1C;
};

// The save's identity
struct SaveIdentity {
    /* 0x00 */ unsigned char unk0[0x10];
};

// A save file on a card
struct SaveFile {
    SaveFile() {}
    SaveFile(mc::Slot s) { unk0 = s; }
    /* 0x00 */ mc::Slot unk0;
    /* 0x04 */ CardFileName unk4;
};

// What is written: a header and the slots
struct SaveData {
    /* 0x00 */ char unk0[0x10];
    /* 0x10 */ SaveSlot unk10[4];
};

// the file name. extern: emitted where it is defined, so it comes before elem/unk_static88.h's
// block in .sdata2 as in the original (a static one is emitted at the end of the file, after it)
extern const char g_saveFileName[] = "SAMJACK";

SaveIdentity g_saveIdentity;
std::vector<mc::Slot> g_cards;
std::vector<mc::Slot> g_brokenCards;  // the broken ones
std::vector<SaveFile> g_saveFiles;  // the saves on them
std::vector<mc::Slot> g_cardsWithRoom;  // the ones with room
SaveFile g_saveFile;  // the save
SaveData g_saveData;
SaveData g_readSaveData;  // what was read
SaveIdentity g_readIdentity;

int g_slotWasChosen = 0;
int g_cardBusy = 0;  // the card is busy

// 0x800C3444
SaveSlot::SaveSlot()
{
    unk30 = 50;
    unk38 = 25;
    mInUse = 0;
    unk1AC = 0;
    unk1B0 = 0;
    mHealth = -1;
    mHonor = -1;
    mArmor = -1;
    unk40 = 3;
    unk2C = 0;
    unk34 = 0;
    unk44 = 0;
    mMission = 0;
    mPermaZen = 0;
}

int fn_800C34C4()
{
    int state;
    probeCard(mc::SLOT_A, &state);
    if (waitForOperation() != 11) {
        return 0;
    }
    std::vector<CardFileName> names;
    findFiles(mc::SLOT_A, "SJACK???", &names);
    if (waitForOperation() != 11) {
        return 0;
    }
    return 1;
}

int fn_800C35D8(int slot)
{
    // NON-MATCHING: 47 of 168 instructions differ (ours has 2 fewer), starting before the call to
    // MissionTracker::setLevelProgress.
    newMissions();
    static GotoRequest req;
    req.mMovie.mText[0] = 0;
    req.mStartSpot.mText[0] = 0;
    if (slot == -1 || !g_saveData.unk10[slot].mInUse) {
        req.mLevel = g_sim->name;
        g_sim->requests->mLevelRequest = (int)&req;
        g_sim->activateNode("startspot");
        return 1;
    }
    SaveSlot* s = &g_saveData.unk10[slot];
    g_slotWasChosen = 1;
    g_pMissionTracker->fn_80094D4C(s);
    for (int i = 0; i < 75 && strlen(g_saveData.unk10[slot].mLevels[i].mText); i++) {
        g_pMissionTracker->setLevelProgress(g_saveData.unk10[slot].mLevels[i].mText, g_saveData.unk10[slot].mVillagersRescued[i],
                                       g_saveData.unk10[slot].mRelicsFound[i]);
    }
    if (g_saveData.unk10[slot].mHasStartSpot) {
        const char* spot = g_saveData.unk10[slot].mStartSpot.mText;
        g_sim->activateNode(spot);
        req.mStartSpot = spot;
    } else {
        static StartPosition start;
        start = g_saveData.unk10[slot].unk4;
        g_sim->requests->mPlayerStart = (int)&start;
    }
    req.mLevel = g_saveData.unk10[slot].mLevel.mText;
    g_sim->requests->mLevelRequest = (int)&req;
    return 1;
}

// A question to the player (0x11: its health, 0x13: its honor)
struct PlayerQuestion {
    PlayerQuestion(int type, int* out, void* out2)
    {
        unk0 = type;
        unk4 = 0;
        unk8 = 0;
        unkC = out;
        unk10 = out2;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int* unkC;
    /* 0x10 */ void* unk10;
};

// 0x800C3878
int reloadGame(int slot, const char* spot)
{
    // The start spot is set written out (its address is added after the null test), the level
    // through the name buffer's setter
    if (g_sword) {
        g_sword->sheathe();
    }
    if (g_jackArmor) {
        g_jackArmor->fn_800889CC(0);
    }
    ((Critter*)g_sim->playerCritter)->resetHealth();
    ((Critter*)g_sim->playerCritter)->mHonor = 0.0f;
    SaveSlot* slot2 = getSaveSlot(slot);
    if (g_pMissionTracker->m_permaZen) {
        ((Critter*)g_sim->playerCritter)->resetHonor();
    }
    int arg;
    char a2[4];
    PlayerQuestion playerQuestion(0x11, &arg, a2);
    ((Critter*)g_sim->playerCritter)->handleMessage(&playerQuestion);
    slot2->unk2C = arg;
    int valueB;
    char b2[4];
    PlayerQuestion m2(0x13, &valueB, b2);
    ((Critter*)g_sim->playerCritter)->handleMessage(&m2);
    slot2->unk34 = valueB;
    g_sim->activateNode(spot);
    static LevelRequest req;
    req.mCutScene.mText[0] = 0;
    if (spot) {
        strlcpy(req.mStartSpot.mText, spot, sizeof(req.mStartSpot.mText));
    } else {
        req.mStartSpot.mText[0] = 0;
    }
    req.mLevel.set(g_sim->name);
    g_sim->requests->mLevelRequest = (int)&req;
    return 1;
}

// 0x800C3A54
int checkpoint(int slot, const char* spot, const char* level)
{
    if (strcmp(level, "levels/frontend_level")) {
        ELEM_ASSERT(273, slot>=0);
        if (!g_slotWasChosen) {
            slot = 0;
        }
        g_saveData.unk10[slot].mInUse = 1;
        g_saveData.unk10[slot].mStartSpot = spot;
        g_saveData.unk10[slot].unk104 = 0x50;
        g_saveData.unk10[slot].mLevel = level;
        g_saveData.unk10[slot].mHasStartSpot = 1;
        g_saveData.unk10[slot].mPercentComplete = g_pMissionTracker->getPercentComplete();
    }
    return 1;
}

// 0x800C6A1C
int isCardIn()
{
    int state;
    probeCard(mc::SLOT_A, &state);
    return waitForOperation() == 11;
}

// 0x800C6A54
int saveGame(int slot, const char* spot, const char* level, int check, int* done)
{
    if (!g_slotWasChosen) {
        slot = 0;
        g_slotWasChosen = 1;
    }
    ELEM_ASSERT(316, slot>=0);
    checkpoint(slot, spot, level);
    if (check) {
        int same;
        int result = isThisSave(0, &same);
        if (result) {
            return result;
        }
        if (!same) {
            return 12;
        }
    }
    return fn_800C5AC0(0, done) ? 0 : 15;
}

// 0x800C6B40
int clearSlot(int slot)
{
    g_saveData.unk10[slot].mInUse = 0;
    memset(&g_saveData.unk10[slot], 0, sizeof(SaveSlot));
    g_saveData.unk10[slot].mPercentComplete = -1;
    return 1;
}

// 0x800C6BAC
void startSlotLevel(int arg, int slot)
{
    g_slotWasChosen = arg;
    if (arg) {
        ELEM_ASSERT(386, slot>=0);
    }
}

static inline int fn_800C3BB0_inline(const SaveSlot* s, const char* level)  // a level's index
{
    int i;
    for (i = 0; i < 75 && strcasecmp(level, s->mLevels[i].mText); i++) {
        if (!strlen(s->mLevels[i].mText)) {
            return -1;
        }
    }
    if (i == 75) {
        return -1;
    }
    return i;
}

int fn_800C3BB0(SaveSlot* s, const char* level, NodeGraph* graph, const RenderLevelDef* res)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 58 of 121 instructions differ
    // (ours has 3 fewer), starting before the call to strlen.
    int i = fn_800C3BB0_inline(s, level);
    if (i == -1) {
        return 0;
    }
    ReadCursor state;
    state.mPos = s->mGraphStates + s->mGraphStateStarts[i];
    state.mEnd = state.mPos + (s->mGraphStateStarts[i + 1] - s->mGraphStateStarts[i]);
    int graphLoaded;
    {
        CellList cells;
        CellId id;
        id = g_noCell;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        const int* def = (const int*)((const char*)res + 4);
        graphLoaded = graph->init((const NodeGraphDef*)((const char*)def + *def), &state, cells, 0,
                                  (NodeAllocator*)g_sim->unkB8);
    }
    ELEM_ASSERT(500, graphLoaded);
    return 1;
}

int fn_800C3D94(SaveSlot* s, const char* level, NodeGraph* graph)
{
    // NON-MATCHING: an if/else is laid out the other way round; 62 of 131 instructions differ (ours
    // has 5 fewer), starting before the call to NodeGraph::fn_8010F48C.
    std::vector<char> data;
    graph->fn_8010F48C(data);
    int i;
    for (i = 0; i < 75; i++) {
        if (!strcasecmp(level, s->mLevels[i].mText)) {
            break;
        }
        if (!strlen(s->mLevels[i].mText)) {
            s->mLevels[i] = level;
            break;
        }
    }
    if (i == 75) {
        i = -1;
    }
    if (!strlen(s->mLevels[i].mText)) {
        s->mLevels[i] = level;
    }
    if (!s->mGraphStateStarts[i + 1]) {
        int nextOffset = s->mGraphStateStarts[i] + data.size();
        ELEM_ASSERT(521, nextOffset<=60000);
        s->mGraphStateStarts[i + 1] = nextOffset;
    }
    memcpy(s->mGraphStates + s->mGraphStateStarts[i], data.empty() ? 0 : &data[0], data.size());
    return 1;
}

int fn_800C3FA0(int a)
{
    // NON-MATCHING: an if/else is laid out the other way round; 234 of 947 instructions differ
    // (ours has 2 fewer), starting before the call to probeCard.
    g_cards.clear();
    for (int i = 0; i < 1; i++) {
        int state;
        probeCard((mc::Slot)i, &state);
        if (waitForOperation() != 11) {
            return 4;
        }
        if (state == 3) {
            g_cards.push_back((mc::Slot)i);
        } else if (state == 2) {
            return 6;
        }
    }
    if (g_cards.size() == 0) {
        return 4;
    }
    g_brokenCards.clear();
    g_saveFiles.clear();
    for (unsigned int i = 0; i < g_cards.size(); i++) {
        std::vector<CardFileName> names;
        findFiles(g_cards[i], g_saveFileName, &names);
        int r = waitForOperation();
        fn_800C6ED4();
        switch (r) {
        case 3:
            g_brokenCards.push_back(g_cards[i]);
            continue;
        case 4:
            return 7;
        case 2:
            return 10;
        case 8:
            return 11;
        case 12:
            return 15;
        case 11:
        default:
            for (unsigned int j = 0; j < names.size(); j++) {
                SaveFile f;
                f.unk0 = g_cards[i];
                f.unk4 = names[j];
                g_saveFiles.push_back(f);
            }
            break;
        }
    }
    if (g_brokenCards.size()) {
        return 5;
    }
    if (g_saveFiles.size()) {
        if (!a) {
            return 0;
        }
        g_saveFile = g_saveFiles[0];
        readSave(g_saveFile.unk0, g_saveFile.unk4.mText, &g_saveData, 0x41A10, 0);
        if (waitForOperation() == 11) {
            readSave(g_saveFile.unk0, g_saveFile.unk4.mText, &g_readIdentity, 2, 1);
            if (waitForOperation() == 11) {
                return 0;
            }
        }
        fn_800C6ED4();
        return 9;
    }
    g_cardsWithRoom.clear();
    for (unsigned int i = 0; g_cards.size() > i; i++) {
        SaveDesc save;
        save.mDataSize = 0x41A10;
        int fits;
        checkRoom(g_cards[i], 1, &save, &fits);
        int r = waitForOperation();
        if (r == 3) {
            g_brokenCards.push_back(g_cards[i]);
        } else if (r == 11 && fits == 1) {
            g_cardsWithRoom.push_back(g_cards[i]);
        }
    }
    if (g_cardsWithRoom.size()) {
        return 1;
    }
    if (g_brokenCards.size() != 0) {
        return 5;
    }
    return 3;
}

int fn_800C4E6C(void* buf)
{
    // NON-MATCHING: an if/else is laid out the other way round; 207 of 718 instructions differ
    // (ours has 4 fewer), starting before the call to probeCard.
    g_cards.clear();
    for (int i = 0; i < 1; i++) {
        int state;
        probeCard((mc::Slot)i, &state);
        if (waitForOperation() != 11) {
            return 4;
        }
        if (state == 3) {
            g_cards.push_back((mc::Slot)i);
        } else if (state == 2) {
            return 6;
        }
    }
    if (g_cards.size() == 0) {
        return 4;
    }
    g_brokenCards.clear();
    g_saveFiles.clear();
    for (unsigned int i = 0; g_cards.size() > i; i++) {
        std::vector<CardFileName> names;
        findFiles(g_cards[i], g_saveFileName, &names);
        switch (waitForOperation()) {
        case 3:
            g_brokenCards.push_back(g_cards[i]);
            continue;
        case 4:
            return 7;
        case 2:
            return 10;
        case 8:
            return 11;
        case 12:
            return 15;
        case 11:
        default:
            for (unsigned int j = 0; j < names.size(); j++) {
                SaveFile f;
                f.unk0 = g_cards[i];
                f.unk4 = names[j];
                g_saveFiles.push_back(f);
            }
            break;
        }
    }
    if (g_brokenCards.size()) {
        return 5;
    }
    int n = g_saveFiles.size();
    if (n) {
        g_saveFile = g_saveFiles[0];
        readSave(g_saveFile.unk0, g_saveFile.unk4.mText, buf, 0x41A10, 0);
        if (waitForOperation() == 11) {
            readSave(g_saveFile.unk0, g_saveFile.unk4.mText, &g_readIdentity, 2, 1);
            if (waitForOperation() == 11) {
                return 0;
            }
            return 9;
        }
        return 9;
    }
    SaveDesc save;
    save.mDataSize = 0x41A10;
    int fits = n;
    checkRoom(mc::SLOT_A, 1, &save, &fits);
    switch (waitForOperation()) {
    case 4:
        return 7;
    case 2:
        return 10;
    case 3:
        return 5;
    case 8:
        return 11;
    case 12:
        return 15;
    case 11:
        break;
    }
    if (fits) {
        return 1;
    }
    return 3;
}

// 0x800C6C20
int getSaveProgress(int* done)
{
    g_cardBusy = 1;
    int result = getOperationResult(0);
    if (result == 0) {
        *done = 0;
        return 14;
    }
    if (result == 11) {
        g_cardBusy = 0;
        *done = 1;
        return 2;
    }
    if (result == 1) {
        g_cardBusy = 0;
        *done = 1;
        return 4;
    }
    if (result == 2) {
        g_cardBusy = 0;
        *done = 1;
        return 10;
    }
    if (result == 6) {
        g_cardBusy = 0;
        *done = 1;
        return 3;
    }
    g_cardBusy = 0;
    fn_800C6ED4();
    return 15;
}

// 0x800C6CD4
int getLoadProgress(int* done)
{
    g_cardBusy = 1;
    int result = getOperationResult(0);
    if (result == 0) {
        *done = 0;
        return 1;
    }
    if (result == 11) {
        g_cardBusy = 0;
        *done = 1;
        return 1;
    }
    g_cardBusy = 0;
    return 0;
}

int fn_800C6D48(SaveSlot* s, const char* level, int add)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 29 of 52 instructions differ
    // (ours has 5 fewer), starting before the call to strlen.
    int i;
    for (i = 0; i < 75 && strcasecmp(level, s->mLevels[i].mText); i++) {
        if (!strlen(s->mLevels[i].mText)) {
            if (add) {
                s->mLevels[i] = level;
                return i;
            }
            return -1;
        }
    }
    if (i == 75) {
        return -1;
    }
    return i;
}

// 0x800C6E18
SaveSlot* getSaveSlot(int slot)
{
    return &g_saveData.unk10[slot];
}

// 0x800C6E34
int checkCardsForLoading()  // real (assert)
{
    return fn_800C4E6C(&g_saveData);
}

// 0x800C6E5C
int checkReadCards()
{
    return fn_800C4E6C(&g_readSaveData);
}

// 0x800C6E84
void formatCardSlot(int arg)
{
    formatCard((mc::Slot)arg);
}

// 0x800C6EA4
void deleteGameSave()
{
    deleteSave(mc::SLOT_A, g_saveFileName);
    fn_800C6ED4();
    waitForOperation();
}

// 0x800C6ED4
void fn_800C6ED4()
{
}

// 0x800C6ED8
void fn_800C6ED8(int status)
{
}

// 0x800C59A4
void resetSave()
{
    SaveFile saveFile(mc::SLOT_A);
    saveFile.unk4.set("SAMJACK");
    g_saveFile = saveFile;
    for (int i = 0; i < 4; i++) {
        clearSlot(i);
    }
}

int fn_800C5AC0(int slot, int* done)
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes smaller; 100 of 256 instructions
    // differ (ours has 5 more), starting before the call to __15Struct_8014F978.
    SaveDesc save;
    save.mGameName.set("Samurai Jack");
    save.mComment.set("Save Game");
    save.mData = &g_saveData;
    save.mDataSize = 0x41A10;
    save.mExtraData = &g_saveIdentity;
    save.mExtraSize = 2;
    MD5Context md5;
    md5Init(&md5);
    long long t = OSGetTime();
    fn_8018AC40(&md5, &t, 8);
    fn_8018AE10(&md5, g_saveIdentity.unk0);
    g_readIdentity = g_saveIdentity;
    {
        FileNameSet loaded;
        getPermanentFiles(loaded);
        FileNameSet keep;
        FileNameSet::iterator it;
        for (it = loaded.begin(); it != loaded.end(); ++it) {
            FileName n((*it).mText);
            if ((strncmp("characters", n.mText, 10) || !strcmp("characters/jack3.res", n.mText) ||
                 !strcmp("characters/frontend_jack.res", n.mText) || !strcmp("characters/menu_chicken.res", n.mText)) &&
                (strncmp("levels", n.mText, 6) || !strcmp("levels/frontend_level.res", n.mText))) {
                keep.insert(n);
            }
        }
        keep.insert(FileName("front/memcard.res"));
        setPermanentFiles(keep, 0);
        waitForFiles();
    }
    save.mPictures.mBanner = (const SaveTexture*)findTexture("memcard/gcbanner.tif", 0);
    save.mPictures.mIcon = (const SaveTexture*)findTexture("memcard/gc_icon_0000.tif", 0);
    writeSave((mc::Slot)slot, g_saveFileName, &save);
    int r = getOperationResult(0);
    if (r == 11) {
        *done = 1;
        return 1;
    }
    if (r == 0) {
        *done = 0;
        return 1;
    }
    return 0;
}

// 0x800C5EAC
int isThisSave(int slot, int* same)
{
    int state;
    probeCard((mc::Slot)slot, &state);
    if (waitForOperation() == 11) {
        if (state != 3) {
            *same = 0;
            return 4;
        }
        SaveIdentity id;
        readSave((mc::Slot)slot, g_saveFileName, &id, 2, 1);
        switch (waitForOperation()) {
        case 11:
            // empty loops over the two id bytes: compiled-out debug prints of both ids
            for (int i = 0; i < 2; i++) {
            }
            for (int i = 0; i < 2; i++) {
            }
            *same = !memcmp(&id, &g_readIdentity, 2);
            return 0;
        case 1:
            *same = 0;
            return 4;
        case 2:
        case 3:
        case 4:
        case 5:
            *same = 0;
            return 12;
        case 8:
        case 9:
            *same = 0;
            return 12;
        case 0:
        case 6:
        case 7:
        case 12:
            break;
        }
    }
    return 15;
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED18 = 0;
int lbl_803BED1C = 0;
int lbl_803BED20 = 0;

#include "elem/unk_static48.h"
#include "elem/unk_static88.h"
