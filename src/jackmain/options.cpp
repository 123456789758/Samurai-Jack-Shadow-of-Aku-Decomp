#line 2 "c:/ad/jack/src/jackmain/options.cpp"
// The options: the sound, music and rumble levels, with their volumes from the "settings" table.
// All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/twig/restype.h"
#include "jackmain/options.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

void setMusicBalance(float a, float b);  // the music volumes (elem/unk_80145348.cpp)

const char* lbl_803BE9C4 = "t:\\options.sav";

Class_80096D80::Class_80096D80()
{
    unkC.fn_800F0654(fn_800F03EC(0));
    unk18.fn_800F0654(fn_800F03EC(1));
    unk24.fn_800F0654(fn_800F03EC(3));
}

void fn_80096E18(float v, Class_80096D80* o)  // sets the sound volume
{
    o->unk0 = v;
    float db = log10f(v) * 20.0f;
    o->unkC.fn_800F06C8(db);
    o->unk18.fn_800F06C8(db);
    o->unk24.fn_800F06C8(db);
}

void fn_80096E84(float v, Class_80096D80* o)  // sets the music volume
{
    o->unk4 = v;
    setMusicBalance(log10f(v) * 20.0f, log10f(v) * 20.0f);
}

void fn_8009686C(Class_80096D80* o)
{
    ConfigTable t("settings");
    float music[4];
    float sound[4];
    float rumble[2];
    music[0] = 0.0f;
    music[1] = t.getFloat("musicLow", 0.3f);
    music[2] = t.getFloat("musicMed", 0.6f);
    music[3] = t.getFloat("musicHi", 1.0f);
    sound[0] = 0.0f;
    sound[1] = t.getFloat("soundLow", 0.3f);
    sound[2] = t.getFloat("soundMed", 0.6f);
    sound[3] = t.getFloat("soundHi", 1.0f);
    rumble[0] = 0.0f;
    rumble[1] = t.getFloat("rumbleHi", 1.0f);
    int musicLevel = t.getInt("defaultMusic", 2);
    int soundLevel = t.getInt("defaultSound", 3);
    int rumbleLevel = t.getInt("defaultRumble", 1);
    ELEM_ASSERT(86, musicLevel>=0);
    ELEM_ASSERT(87, musicLevel<4);
    ELEM_ASSERT(88, soundLevel>=0);
    ELEM_ASSERT(89, soundLevel<4);
    ELEM_ASSERT(90, rumbleLevel>=0);
    ELEM_ASSERT(91, rumbleLevel<2);
    float s = sound[soundLevel];
    float m = music[musicLevel];
    float r = rumble[rumbleLevel];
    fn_80096E18(s, o);
    fn_80096E84(m, o);
    o->unk8 = r;
}

Class_80096D80 lbl_802D0F00;

void fn_80096EE4()
{
}
