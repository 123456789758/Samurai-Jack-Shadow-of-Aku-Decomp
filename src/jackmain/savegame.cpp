#line 2 "c:/ad/jack/src/jackmain/savegame.cpp"
// The save game: four slots in one memory card file ("SAMJACK"), the checkpoints, the node
// graphs' saved state per level, and the card checks the menus use. All names are placeholders
// (see CLAUDE.md).
// NON-MATCHING: first draft (also: the .sdata2 table after "SAMJACK" and the unreferenced
// "basic_string" after the 48 zero bytes are missing)
#include <new>
#include <set>
#include <vector>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/resourcemanager.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/JackArmor.h"
#include "jackmain/missiontracker.h"
#include "jackmain/savegame.h"

extern "C" long long OSGetTime(void);

// The memory card (elem/mud/gamecube/memcard.cpp)
namespace mc {
enum Slot { SLOT_A, SLOT_B };
}

// A file name
struct Struct_8014CA14_Name {
    Struct_8014CA14_Name() { unk0[0] = 0; }
    Struct_8014CA14_Name(const Struct_8014CA14_Name& o)
    {
        if (o.unk0) {
            fn_80191BC0(unk0, o.unk0, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[0x20];
};

struct Struct_8014D0E8_Tex;

// The pictures of a save
struct Struct_8014F944 {
    Struct_8014F944()
    {
        unk4 = 0;
        unk28 = 1;
        unk0 = 0;
        for (int i = 7; i >= 0; i--) {
            unk8[i] = 0;
        }
    }

    const Struct_8014D0E8_Tex* unk0;  // banner
    const Struct_8014D0E8_Tex* unk4;  // icon
    int unk8[8];
    int unk28;
};

// What a save is
struct Struct_8014F978 {
    Struct_8014F978()
    {
        unk20.unk0[0] = 0;
        unk0.unk0[0] = 0;
        unk40 = 0;
        unk44 = 0;
        unk48 = 0;
        unk4C = 0;
    }

    Struct_8014CA14_Name unk0;   // game name
    Struct_8014CA14_Name unk20;  // comment
    const void* unk40;  // data
    unsigned long unk44;  // its size
    const void* unk48;  // more data
    unsigned long unk4C;  // its size
    Struct_8014F944 unk50;
};

void fn_8014E1A8(mc::Slot slot, int n, const Struct_8014F978* saves, int* out);  // whether they fit
void fn_8014E2F4(mc::Slot slot, const char* pattern, std::vector<Struct_8014CA14_Name>* out);  // lists files
void fn_8014E744(mc::Slot slot, const char* filename, const Struct_8014F978* save);  // writes
void fn_8014E910(mc::Slot slot, const char* filename, void* buf, unsigned long size, int second);  // reads
void fn_8014EA94(mc::Slot slot, const char* filename);  // deletes
void fn_8014F5B8(mc::Slot slot, int* out);  // the card's state
void fn_8014F6AC(mc::Slot slot);
int fn_8014F8B8(float* progress);  // the operation's progress
int fn_8014F8D0();  // waits for the operation

// MD5 (elem/bent)
struct Struct_8018AC40 {
    char unk0[0x58];
};
void fn_8018B9A4(Struct_8018AC40* c);
void fn_8018AC40(Struct_8018AC40* c, const void* p, unsigned long n);
void fn_8018AE10(Struct_8018AC40* c, unsigned char* digest);

void fn_8013CFF4(Set_8035C6C0& out);  // the files that are loaded
void* fn_800625BC(const char* name, Class_8013EA5C* a);  // a texture by name
void fn_80084BFC();  // a new set of missions (jackmain/game.cpp)
void fn_80084DF4();  // waits for the files to load (jackmain/game.cpp)
extern unsigned short lbl_803C0364;  // no cell

class Class_8008A768 {
public:
    void fn_8008B764();
};
extern Class_8008A768* lbl_803BEB90;  // the sword

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

// A request to go somewhere (the sim's unkDC->unk10, as in jackmain/game.cpp)
struct Struct_802CF974 {
    Struct_802CF974()
    {
        unk208[0] = 0;
        unk0[0] = 0;
        unk104[0] = 0;
    }

    char unk0[0x104];  // a movie or what to do
    char unk104[0x104];  // the level
    char unk208[0x104];  // the start spot
};

// A start position (the sim's unkDC->unk8)
struct Struct_802D3D78 {
    Struct_802D3D78() { unk1C = -1; }

    Struct_802D3D78& operator=(const Struct_800C6E18_Start& o)
    {
        unk0 = o.unk0;
        unkC = o.unkC;
        unk1C = o.unk1C;
        return *this;
    }

    Vec unk0;
    Quat unkC;
    short unk1C;
};

// The save's identity
struct Struct_802D40A4 {
    unsigned char unk0[0x10];
};

// A save file on a card
struct Struct_802D40D4 {
    mc::Slot unk0;
    Struct_8014CA14_Name unk4;
};

// What is written: a header and the slots
struct Struct_802D4118 {
    char unk0[0x10];
    Struct_800C6E18 unk10[4];
};

static const char lbl_803C1860[] = "SAMJACK";  // the file name

Struct_802D40A4 lbl_802D40A4;
std::vector<mc::Slot> lbl_802D40B4;  // the cards
std::vector<mc::Slot> lbl_802D40C4;  // the broken ones
std::vector<Struct_802D40D4> lbl_802D40D4;  // the saves on them
std::vector<mc::Slot> lbl_802D40E4;  // the ones with room
Struct_802D40D4 lbl_802D40F4;  // the save
Struct_802D4118 lbl_802D4118;
Struct_802D4118 lbl_80315B28;  // what was read
Struct_802D40A4 lbl_80357538;

int lbl_803BED10 = 0;  // a slot was chosen
int lbl_803BED14 = 0;  // the card is busy

static inline void fn_800C35D8_inline(char* dst, const char* src, unsigned long n)  // copies a name
{
    if (src) {
        fn_80191BC0(dst, src, n);
    } else {
        dst[0] = 0;
    }
}

Struct_800C6E18::Struct_800C6E18()
{
    // NON-MATCHING: first draft
    unk158[0] = 0;
    unk108[0] = 0;
    for (int i = 0; i < 75; i++) {
        unk1B4[i][0] = 0;
    }
    unk30 = 50;
    unk38 = 25;
    unk3C = -1;
    unk40 = 3;
    unk0 = 0;
    unk1AC = 0;
    unk1B0 = 0;
    unk24 = -1;
    unk28 = -1;
    unk2C = 0;
    unk34 = 0;
    unk44 = 0;
    unk48 = 0;
    unk1067C = 0;
}

int fn_800C34C4()
{
    // NON-MATCHING: first draft
    int state;
    fn_8014F5B8(mc::SLOT_A, &state);
    if (fn_8014F8D0() == 11) {
        std::vector<Struct_8014CA14_Name> names;
        fn_8014E2F4(mc::SLOT_A, "SJACK???", &names);
        if (fn_8014F8D0() == 11) {
            return 1;
        }
    }
    return 0;
}

int fn_800C35D8(int slot)
{
    // NON-MATCHING: first draft
    fn_80084BFC();
    static Struct_802CF974 req;
    req.unk0[0] = 0;
    req.unk208[0] = 0;
    if (slot == -1 || !lbl_802D4118.unk10[slot].unk0) {
        fn_800C35D8_inline(req.unk104, lbl_803C020C->unkC, 0x104);
        lbl_803C020C->unkDC->unk10 = (int)&req;
        lbl_803C020C->fn_80143240("startspot");
        return 1;
    }
    Struct_800C6E18* s = &lbl_802D4118.unk10[slot];
    lbl_803BED10 = 1;
    g_pMissionTracker->fn_80094D4C(s);
    for (int i = 0; i < 75 && strlen(lbl_802D4118.unk10[slot].unk1B4[i]); i++) {
        g_pMissionTracker->fn_800960D0(lbl_802D4118.unk10[slot].unk1B4[i], lbl_802D4118.unk10[slot].unk10542[i],
                                       lbl_802D4118.unk10[slot].unk105D8[i]);
    }
    if (lbl_802D4118.unk10[slot].unk1A8) {
        const char* spot = lbl_802D4118.unk10[slot].unk158;
        lbl_803C020C->fn_80143240(spot);
        fn_800C35D8_inline(req.unk208, spot, 0x104);
    } else {
        static Struct_802D3D78 start;
        start = lbl_802D4118.unk10[slot].unk4;
        lbl_803C020C->unkDC->unk8 = (int)&start;
    }
    fn_800C35D8_inline(req.unk104, lbl_802D4118.unk10[slot].unk108, 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&req;
    return 1;
}

// A question to the player (0x11: its health, 0x13: its honor)
struct Struct_800C3878_Msg {
    Struct_800C3878_Msg(int type, int* out, void* out2)
    {
        unk0 = type;
        unk4 = 0;
        unk8 = 0;
        unkC = out;
        unk10 = out2;
    }

    int unk0;
    int unk4;
    int unk8;
    int* unkC;
    void* unk10;
};

int fn_800C3878(int slot, const char* spot)
{
    // NON-MATCHING: first draft
    if (lbl_803BEB90) {
        lbl_803BEB90->fn_8008B764();
    }
    if (lbl_803BEB98) {
        lbl_803BEB98->fn_800889CC(0);
    }
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B668();
    ((Class_800683D4*)lbl_803C020C->playerCritter)->unk230 = 0.0f;
    Struct_800C6E18* s = fn_800C6E18(slot);
    if (g_pMissionTracker->unk4CF4) {
        ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8006B784();
    }
    int a;
    char a2[4];
    Struct_800C3878_Msg m(0x11, &a, a2);
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m);
    s->unk2C = a;
    int b;
    char b2[8];
    Struct_800C3878_Msg m2(0x13, &b, b2);
    ((Class_800683D4*)lbl_803C020C->playerCritter)->fn_8014A464(&m2);
    s->unk34 = b;
    lbl_803C020C->fn_80143240(spot);
    static Struct_802CF974 req;
    req.unk0[0] = 0;
    fn_800C35D8_inline(req.unk208, spot, 0x104);
    fn_800C35D8_inline(req.unk104, lbl_803C020C->unkC, 0x104);
    lbl_803C020C->unkDC->unk10 = (int)&req;
    return 1;
}

int fn_800C3A54(int slot, const char* spot, const char* level)
{
    // NON-MATCHING: first draft
    if (strcmp(level, "levels/frontend_level")) {
#line 273
        ELEM_ASSERT(slot>=0);
        if (!lbl_803BED10) {
            slot = 0;
        }
        lbl_802D4118.unk10[slot].unk0 = 1;
        fn_800C35D8_inline(lbl_802D4118.unk10[slot].unk158, spot, 0x50);
        lbl_802D4118.unk10[slot].unk104 = 0x50;
        fn_800C35D8_inline(lbl_802D4118.unk10[slot].unk108, level, 0x50);
        lbl_802D4118.unk10[slot].unk1A8 = 1;
        lbl_802D4118.unk10[slot].unk1066E = g_pMissionTracker->fn_80095E78();
    }
    return 1;
}

int fn_800C6A1C()
{
    // NON-MATCHING: first draft
    int state;
    fn_8014F5B8(mc::SLOT_A, &state);
    return fn_8014F8D0() == 11;
}

int fn_800C6A54(int slot, const char* spot, const char* level, int check, int* done)
{
    // NON-MATCHING: first draft
    if (!lbl_803BED10) {
        slot = 0;
        lbl_803BED10 = 1;
    }
#line 316
    ELEM_ASSERT(slot>=0);
    fn_800C3A54(slot, spot, level);
    if (check) {
        int same;
        int r = fn_800C5EAC(0, &same);
        if (r) {
            return r;
        }
        if (!same) {
            return 12;
        }
    }
    return fn_800C5AC0(0, done) ? 0 : 15;
}

int fn_800C6B40(int slot)
{
    // NON-MATCHING: first draft
    lbl_802D4118.unk10[slot].unk0 = 0;
    memset(&lbl_802D4118.unk10[slot], 0, sizeof(Struct_800C6E18));
    lbl_802D4118.unk10[slot].unk1066E = -1;
    return 1;
}

void fn_800C6BAC(int a, int slot)
{
    // NON-MATCHING: first draft
    lbl_803BED10 = a;
    if (a) {
#line 386
        ELEM_ASSERT(slot>=0);
    }
}

int fn_800C3BB0(Struct_800C6E18* s, const char* level, Class_8011127C* graph, const Struct_80133F68* res)
{
    // NON-MATCHING: first draft
    int i;
    for (i = 0; i < 75 && strcasecmp(level, s->unk1B4[i]); i++) {
        if (!strlen(s->unk1B4[i])) {
            i = -1;
            break;
        }
    }
    if (i == 75) {
        i = -1;
    }
    if (i == -1) {
        return 0;
    }
    Struct_8010EB24 state;
    state.unk0 = s->unk1924 + s->unk10384[i];
    state.unk4 = state.unk0 + (s->unk10384[i + 1] - s->unk10384[i]);
    Class_80107BB0_Vec4 cells;
    if (lbl_803C0364 != 0xFFFF) {
        new (cells.unk8++) unsigned short(lbl_803C0364);
    }
    const int* def = (const int*)((const char*)res + 4);
    int graphLoaded = graph->init((const Struct_8011127C_Def*)((const char*)def + *def), &state, cells, 0,
                                  (Class_80111804*)lbl_803C020C->unkB8);
#line 500
    ELEM_ASSERT(graphLoaded);
    return 1;
}

int fn_800C3D94(Struct_800C6E18* s, const char* level, Class_8011127C* graph)
{
    // NON-MATCHING: first draft
    std::vector<char> data;
    graph->fn_8010F48C(data);
    int i;
    for (i = 0; i < 75; i++) {
        if (!strcasecmp(level, s->unk1B4[i])) {
            break;
        }
        if (!strlen(s->unk1B4[i])) {
            fn_800C35D8_inline(s->unk1B4[i], level, 0x50);
            break;
        }
    }
    if (i == 75) {
        i = -1;
    }
    if (!strlen(s->unk1B4[i])) {
        fn_800C35D8_inline(s->unk1B4[i], level, 0x50);
    }
    if (!s->unk10384[i + 1]) {
        int nextOffset = s->unk10384[i] + data.size();
#line 521
        ELEM_ASSERT(nextOffset<=60000);
        s->unk10384[i + 1] = nextOffset;
    }
    memcpy(s->unk1924 + s->unk10384[i], data.empty() ? 0 : &data[0], data.size());
    return 1;
}

int fn_800C3FA0(int a)
{
    // NON-MATCHING: first draft
    lbl_802D40B4.clear();
    for (int i = 0; i < 1; i++) {
        int state;
        fn_8014F5B8((mc::Slot)i, &state);
        if (fn_8014F8D0() != 11) {
            return 4;
        }
        if (state == 3) {
            lbl_802D40B4.push_back((mc::Slot)i);
        } else if (state == 2) {
            return 6;
        }
    }
    if (lbl_802D40B4.size() == 0) {
        return 4;
    }
    lbl_802D40C4.clear();
    lbl_802D40D4.clear();
    for (unsigned int i = 0; i < lbl_802D40B4.size(); i++) {
        std::vector<Struct_8014CA14_Name> names;
        fn_8014E2F4(lbl_802D40B4[i], lbl_803C1860, &names);
        int r = fn_8014F8D0();
        fn_800C6ED4();
        switch (r) {
        case 4:
            return 7;
        case 2:
            return 10;
        case 3:
            lbl_802D40C4.push_back(lbl_802D40B4[i]);
            break;
        case 8:
            return 11;
        case 12:
            return 15;
        default:
            for (unsigned int j = 0; j < names.size(); j++) {
                Struct_802D40D4 f;
                f.unk0 = lbl_802D40B4[i];
                f.unk4 = names[j];
                lbl_802D40D4.push_back(f);
            }
            break;
        }
    }
    if (lbl_802D40C4.size()) {
        return 5;
    }
    if (lbl_802D40D4.size() == 0) {
        lbl_802D40E4.clear();
        for (unsigned int i = 0; i < lbl_802D40B4.size(); i++) {
            Struct_8014F978 save;
            save.unk44 = 0x41A10;
            int fits;
            fn_8014E1A8(lbl_802D40B4[i], 1, &save, &fits);
            int r = fn_8014F8D0();
            if (r == 3) {
                lbl_802D40C4.push_back(lbl_802D40B4[i]);
            } else if (r == 11 && fits == 1) {
                lbl_802D40E4.push_back(lbl_802D40B4[i]);
            }
        }
        if (lbl_802D40E4.size()) {
            return 1;
        }
        if (lbl_802D40C4.size() == 0) {
            return 3;
        }
        return 5;
    }
    if (!a) {
        return 0;
    }
    lbl_802D40F4 = lbl_802D40D4[0];
    fn_8014E910(lbl_802D40F4.unk0, lbl_802D40F4.unk4.unk0, &lbl_802D4118, 0x41A10, 0);
    if (fn_8014F8D0() == 11) {
        fn_8014E910(lbl_802D40F4.unk0, lbl_802D40F4.unk4.unk0, &lbl_80357538, 2, 1);
        if (fn_8014F8D0() == 11) {
            return 0;
        }
    }
    fn_800C6ED4();
    return 9;
}

int fn_800C4E6C(void* buf)
{
    // NON-MATCHING: first draft
    lbl_802D40B4.clear();
    for (int i = 0; i < 1; i++) {
        int state;
        fn_8014F5B8((mc::Slot)i, &state);
        if (fn_8014F8D0() != 11) {
            return 4;
        }
        if (state == 3) {
            lbl_802D40B4.push_back((mc::Slot)i);
        } else if (state == 2) {
            return 6;
        }
    }
    if (lbl_802D40B4.size() == 0) {
        return 4;
    }
    lbl_802D40C4.clear();
    lbl_802D40D4.clear();
    for (unsigned int i = 0; i < lbl_802D40B4.size(); i++) {
        std::vector<Struct_8014CA14_Name> names;
        fn_8014E2F4(lbl_802D40B4[i], lbl_803C1860, &names);
        switch (fn_8014F8D0()) {
        case 4:
            return 7;
        case 2:
            return 10;
        case 3:
            lbl_802D40C4.push_back(lbl_802D40B4[i]);
            break;
        case 8:
            return 11;
        case 12:
            return 15;
        default:
            for (unsigned int j = 0; j < names.size(); j++) {
                Struct_802D40D4 f;
                f.unk0 = lbl_802D40B4[i];
                f.unk4 = names[j];
                lbl_802D40D4.push_back(f);
            }
            break;
        }
    }
    if (lbl_802D40C4.size()) {
        return 5;
    }
    int n = lbl_802D40D4.size();
    if (n) {
        lbl_802D40F4 = lbl_802D40D4[0];
        fn_8014E910(lbl_802D40F4.unk0, lbl_802D40F4.unk4.unk0, buf, 0x41A10, 0);
        if (fn_8014F8D0() == 11) {
            fn_8014E910(lbl_802D40F4.unk0, lbl_802D40F4.unk4.unk0, &lbl_80357538, 2, 1);
            if (fn_8014F8D0() == 11) {
                return 0;
            }
            return 9;
        }
        return 9;
    }
    Struct_8014F978 save;
    save.unk44 = 0x41A10;
    int fits = n;
    fn_8014E1A8(mc::SLOT_A, 1, &save, &fits);
    switch (fn_8014F8D0()) {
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
    }
    if (!fits) {
        return 3;
    }
    return 1;
}

int fn_800C6C20(int* done)
{
    // NON-MATCHING: first draft
    lbl_803BED14 = 1;
    int r = fn_8014F8B8(0);
    if (r == 0) {
        *done = 0;
        return 14;
    }
    int ret;
    if (r == 11) {
        ret = 2;
    } else if (r == 1) {
        ret = 4;
    } else if (r == 2) {
        ret = 10;
    } else if (r == 6) {
        ret = 3;
    } else {
        lbl_803BED14 = 0;
        fn_800C6ED4();
        return 15;
    }
    lbl_803BED14 = 0;
    *done = 1;
    return ret;
}

int fn_800C6CD4(int* done)
{
    // NON-MATCHING: first draft
    lbl_803BED14 = 1;
    int r = fn_8014F8B8(0);
    if (r == 0) {
        *done = 0;
        return 1;
    }
    if (r == 11) {
        lbl_803BED14 = 0;
        *done = 1;
        return 1;
    }
    lbl_803BED14 = 0;
    return 0;
}

int fn_800C6D48(Struct_800C6E18* s, const char* level, int add)
{
    // NON-MATCHING: first draft
    int i;
    for (i = 0; i < 75 && strcasecmp(level, s->unk1B4[i]); i++) {
        if (!strlen(s->unk1B4[i])) {
            if (!add) {
                return -1;
            }
            fn_800C35D8_inline(s->unk1B4[i], level, 0x50);
            return i;
        }
    }
    if (i == 75) {
        return -1;
    }
    return i;
}

Struct_800C6E18* fn_800C6E18(int slot)
{
    // NON-MATCHING: first draft
    return &lbl_802D4118.unk10[slot];
}

int fn_800C6E34()
{
    // NON-MATCHING: first draft
    return fn_800C4E6C(&lbl_802D4118);
}

int fn_800C6E5C()
{
    // NON-MATCHING: first draft
    return fn_800C4E6C(&lbl_80315B28);
}

void fn_800C6E84(int a)
{
    // NON-MATCHING: first draft
    fn_8014F6AC((mc::Slot)a);
}

void fn_800C6EA4()
{
    // NON-MATCHING: first draft
    fn_8014EA94(mc::SLOT_A, lbl_803C1860);
    fn_8014F8D0();
    fn_800C6ED4();
}

void fn_800C6ED4()
{
}

void fn_800C6ED8()
{
}

void fn_800C59A4()
{
    // NON-MATCHING: first draft
    Struct_802D40D4 f;
    f.unk0 = mc::SLOT_A;
    fn_80191BC0(f.unk4.unk0, "SAMJACK", sizeof(f.unk4.unk0));
    lbl_802D40F4 = f;
    for (int i = 0; i < 4; i++) {
        fn_800C6B40(i);
    }
}

int fn_800C5AC0(int slot, int* done)
{
    // NON-MATCHING: first draft
    Struct_8014F978 save;
    fn_80191BC0(save.unk0.unk0, "Samurai Jack", sizeof(save.unk0.unk0));
    fn_80191BC0(save.unk20.unk0, "Save Game", sizeof(save.unk20.unk0));
    save.unk40 = &lbl_802D4118;
    save.unk44 = 0x41A10;
    save.unk48 = &lbl_802D40A4;
    save.unk4C = 2;
    Struct_8018AC40 md5;
    fn_8018B9A4(&md5);
    long long t = OSGetTime();
    fn_8018AC40(&md5, &t, 8);
    fn_8018AE10(&md5, lbl_802D40A4.unk0);
    lbl_80357538 = lbl_802D40A4;
    {
        Set_8035C6C0 loaded;
        fn_8013CFF4(loaded);
        Set_8035C6C0 keep;
        for (Set_8035C6C0::iterator it = loaded.begin(); it != loaded.end(); ++it) {
            Class_8013E05C_Name n((*it).unk0);
            if ((strncmp("characters", n.unk0, 10) || !strcmp("characters/jack3.res", n.unk0) ||
                 !strcmp("characters/frontend_jack.res", n.unk0) || !strcmp("characters/menu_chicken.res", n.unk0)) &&
                (strncmp("levels", n.unk0, 6) || !strcmp("levels/frontend_level.res", n.unk0))) {
                keep.insert(n);
            }
        }
        keep.insert(Class_8013E05C_Name("front/memcard.res"));
        fn_8013CCDC(keep, 0);
        fn_80084DF4();
    }
    save.unk50.unk0 = (const Struct_8014D0E8_Tex*)fn_800625BC("memcard/gcbanner.tif", 0);
    save.unk50.unk4 = (const Struct_8014D0E8_Tex*)fn_800625BC("memcard/gc_icon_0000.tif", 0);
    fn_8014E744((mc::Slot)slot, lbl_803C1860, &save);
    int r = fn_8014F8B8(0);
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

int fn_800C5EAC(int slot, int* same)
{
    // NON-MATCHING: first draft
    int state;
    fn_8014F5B8((mc::Slot)slot, &state);
    if (fn_8014F8D0() == 11) {
        if (state != 3) {
            *same = 0;
            return 4;
        }
        Struct_802D40A4 id;
        fn_8014E910((mc::Slot)slot, lbl_803C1860, &id, 2, 1);
        switch (fn_8014F8D0()) {
        case 1:
            *same = 0;
            return 4;
        case 2:
        case 3:
        case 4:
        case 5:
        case 8:
        case 9:
            *same = 0;
            return 12;
        case 11:
            *same = !memcmp(&id, &lbl_80357538, 2);
            return 0;
        }
    }
    return 15;
}

inline void* fn_800625BC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'surf', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BED18 = 0;
int lbl_803BED1C = 0;
int lbl_803BED20 = 0;

#include "elem/unk_static48.h"
