#ifndef JACKMAIN_UI_H
#define JACKMAIN_UI_H
// The HUD (jackmain/ui.cpp): the health and honor meters, the counters of stars, arrows, relics
// and villagers (they fade in when they change), keys, the armor and sword icons, the letterbox,
// the boss meters, the rescue/relic totals screen and the adventure tally. A task of the game's
// scheduler; the game keeps one in lbl_803BEE8C. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80194800.h"
#include "elem/unk_80183234.h"
#include "jackmain/missiontracker.h"
#include "jackmain/unk_80078F5C.h"

class Class_800FFE88;
class Class_80088214;
class Class_800E7D00;

// A boss's name (unk_800E0E98 sets the first character)
struct Struct_800E0E98_Name {
    Struct_800E0E98_Name() { unk0[0] = 0; }
    char unk0[0x50];
};

// A boss meter's value
struct Struct_800E0E98_Value {
    Struct_800E0E98_Value() {}
    float unk0;
};

// A counter: its value, the one before, and the frame it changed (when it starts fading in)
struct Struct_800E0E98_Count {
    void fn_800E690C_inline(int v)
    {
        unk0 = v;
        unk4 = v;
        unk8 = 0;
    }

    int unk0;
    int unk4;
    int unk8;
};

// A counter's text color
struct Struct_800E0E98_Text {
    Vec4 unk0;  // color
    float unk10;
};

class Class_800E0E98 : public Class_80191558 {
public:
    float fn_800E6838() { return unk18; }  // iconVelocity
    int fn_800E6840() { return unk1C; }  // iconSize
    void fn_800E6848() { unk2C8 = 1; }  // shows it
    void fn_800E6854() { unk2C8 = 0; }  // hides it
    int fn_800E6860() { return unk2C8; }
    void fn_800E6868() { unk2CC = 0; }  // hides the totals
    void fn_800E6874(int on) { unk2D4 = on; }  // the letterbox
    void fn_800E687C() { unk36C = 2; }
    void fn_800E6888() { unk36C = 1; }
    void fn_800E6894() { unk36C = 3; }
    void fn_800E68A0() { unk36C = 0; }
    void fn_800E68AC(int n) { g_pMissionTracker->unk70 += n; }  // n more relics
    int fn_800E68C0() { return g_pMissionTracker->unk70 + g_pMissionTracker->unk74; }
    void fn_800E68D4(int n) { g_pMissionTracker->fn_800938B8(n); }  // n more villagers
    int fn_800E68F8() { return g_pMissionTracker->unk58 + g_pMissionTracker->unk5C; }
    void fn_800E690C(int v) { unk31C.fn_800E690C_inline(v); }  // health
    void fn_800E6924(int v) { unk334.fn_800E690C_inline(v); }  // honor
    void fn_800E693C(int world) { unk364 = world; }
    void fn_800E6944(int v) { unk368 = v; }
    void fn_800E694C(int i, int v) { unk37C[i] = v; }
    void fn_800E695C(int v) { unk374 = v; }
    void fn_800E6964(int i, int v) { unk38C[i] = v; }
    void fn_800E6974(int v) { unk378 = v; }
    void fn_800E697C(int i, int v) { unk39C[i] = v; }

    Class_800E0E98();
    virtual ~Class_800E0E98();
    virtual void fn_801916B8();  // update
    void fn_800E1240();  // lays it out
    void fn_800E168C();  // reads the values shown
    void fn_800E1B30();  // loads the textures
    void fn_800E2088();  // draws the rescue and relic totals
    void fn_800E2304(void* tex, const float* at, const Vec4& color, int n, int max, float alpha);
    void fn_800E2544();  // draws the adventure tally
    void fn_800E2980(Vec4 color, Struct_80078F5C at, const char* s);  // centred, with a shadow
    void fn_800E2AD0(const char* name, int villagers, int maxVillagers, int relics, int maxRelics,
                     int done);
    void fn_800E2D44();  // draws the HUD
    void fn_800E3ACC(float cur, float max, float start, float scale, void* face, void* back, void* bar,
                     Struct_80078F5C at, Struct_80078F5C size);  // a meter
    void fn_800E3C30();  // shows the counters
    void fn_800E3CC0();  // shows them again
    void fn_800E4488();  // fades them out
    void fn_800E553C(const char* msg);  // a message
    void fn_800E56F8();  // makes the letterbox
    void fn_800E57E8();  // moves the letterbox
    void fn_800E5B04();  // starts the adventure tally
    void fn_800E5CA8();  // the tally's input
    void fn_800E5E3C(float v, const char* name);  // a boss meter
    void fn_800E5FFC(float v0, float v1, const char* name0, const char* name1);  // two
    void fn_800E6B1C(int a, const char* name);  // a spinning icon
    void fn_800E6C10(int a);
    void fn_800E6C14();
    void fn_800E6C18();  // shows the totals
    void fn_800E6D8C(int n);  // draws n keys
    void fn_800E6F00(int type);  // a full-screen picture
    void fn_800E6FA0();  // draws it
    void fn_800E7084();  // deletes the letterbox
    void fn_800E7110();  // ends the adventure tally
    void fn_800E7180();  // the tally's previous realm
    void fn_800E71A0();  // next realm
    void fn_800E71C4();  // previous mission
    void fn_800E71DC();  // next mission
    void fn_800E722C(float v, int bossNum);  // a boss meter's value
    void fn_800E7360(int bossNum, const char* name);  // its name

    float unk18;  // iconVelocity
    int unk1C;  // iconSize
    Class_80088214* unk20;  // the meters
    void* unk24[4];  // armor bars
    void* unk34[12];  // armor glows
    void* unk64[4];  // health faces
    void* unk74[4];  // health backs
    void* unk84[4];  // honor faces
    void* unk94[4];  // honor backs
    void* unkA4;  // villager icon
    void* unkA8;  // gnome icon
    void* unkAC;  // kid icon
    void* unkB0;  // star icon
    void* unkB4;  // arrow icon
    void* unkB8;  // relic icon
    void* unkBC;  // key icon
    void* unkC0;
    void* unkC4;
    void* unkC8;  // health bar
    void* unkCC;  // its back
    void* unkD0;  // honor bar
    void* unkD4;  // its back
    void* unkD8;  // honor glow
    void* unkDC;  // health glow
    void* unkE0[5];  // swords
    void* unkF4;  // full-screen pictures
    void* unkF8;
    void* unkFC;
    void* unk100;  // tally: background
    void* unk104[4];  // realms
    void* unk114;  // slide bar
    void* unk118;  // arrow
    void* unk11C;  // back
    void* unk120;  // boss meter: back
    void* unk124;  // face
    void* unk128;  // bar
    int unk12C;  // boss meters shown
    Struct_800E0E98_Name unk130[2];  // boss names
    Struct_800E0E98_Value unk1D0[2];  // boss meters
    Class_800FFE88* mStarFont;  // the font (named by an assert)
    Struct_800E0E98_Text unk1DC[3];
    float unk218;  // health and honor meters
    float unk21C;
    float unk220;
    float unk224;
    float unk228;  // armor
    float unk22C;
    float unk230;
    float unk234;
    float unk238;  // stars
    float unk23C;
    float unk240;  // arrows
    float unk244;
    float unk248;  // relics
    float unk24C;
    float unk250;  // villagers
    float unk254;
    float unk258;  // where they slide in from
    float unk25C;
    float unk260;
    float unk264;
    float unk268;
    float unk26C;
    float unk270;
    float unk274;
    float unk278;  // their text
    float unk27C;
    float unk280;  // keys
    float unk284;
    float unk288;  // sword
    float unk28C;
    float unk290;
    float unk294;
    float unk298;
    float unk29C;
    Struct_80078F5C unk2A0;  // boss meter
    Struct_80078F5C unk2A8;  // two boss meters
    Struct_80078F5C unk2B0;
    float unk2B8;  // scale
    float unk2BC;
    float unk2C0;
    float unk2C4;  // healthDangerLevel
    int unk2C8;  // shown
    int unk2CC;  // the totals shown
    int unk2D0;  // the tally shown
    int unk2D4;  // letterbox
    Class_800E7D00* unk2D8;  // letterbox
    Class_800E7D00* unk2DC;
    Struct_800E0E98_Count unk2E0;  // stars
    Struct_800E0E98_Count unk2EC;  // most stars
    Struct_800E0E98_Count unk2F8;  // arrows
    Struct_800E0E98_Count unk304;  // most arrows
    Struct_800E0E98_Count unk310;  // villagers
    Struct_800E0E98_Count unk31C;  // health
    Struct_800E0E98_Count unk328;  // relics
    Struct_800E0E98_Count unk334;  // honor
    Struct_800E0E98_Count unk340;  // sword
    int unk34C;  // keys
    int unk350;  // armor type
    int unk354;  // armor level
    int unk358;  // hits the armor can take
    float unk35C;  // health boost
    float unk360;  // honor boost
    int unk364;  // the world: 0 village, 1 grove, 2 city
    int unk368;
    int unk36C;
    int unk370;
    int unk374;  // health level
    int unk378;  // honor level
    int unk37C[4];
    int unk38C[4];
    int unk39C[4];
    int unk3AC;  // tally: realm
    int unk3B0;  // mission
    float unk3B4;  // the realm shown
    float unk3B8;  // rescueX
    float unk3BC;  // rescueY
    float unk3C0;  // relicX
    float unk3C4;  // relicY
};

extern Class_800E0E98* lbl_803BEE8C;  // the HUD
extern Class_80183234 lbl_803BFFB4;  // render/ui
extern Class_80183234 lbl_803BFFB8;  // debug/Big FPS
extern Class_80183234 lbl_803BFFBC;  // debug/TV Safe (action)
extern Class_80183234 lbl_803BFFC0;  // debug/TV Safe (title)
extern Class_80183234 lbl_803BFFC4;  // debug/TV Safe (xbox)

int fn_800E698C(int armorType);  // its bar
void fn_800E4F10();  // draws the TV safe areas
void fn_800E5238(const char* name);  // plays a movie

#endif
