#line 2 "c:/ad/jack/src/jackmain/options.cpp"
// The options: the sound, music and rumble levels, with their volumes from the "settings" table.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/twig/restype.h"
#include "jackmain/options.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

void fn_80146F54(float a, float b);  // the music volumes (elem/unk_80145348.cpp)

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
    fn_80146F54(log10f(v) * 20.0f, log10f(v) * 20.0f);
}

void fn_8009686C(Class_80096D80* o)
{
    Class_800FBE84 t("settings");
    float music[4];
    float sound[4];
    float rumble[2];
    music[0] = 0.0f;
    music[1] = t.fn_800FC214("musicLow", 0.3f);
    music[2] = t.fn_800FC214("musicMed", 0.6f);
    music[3] = t.fn_800FC214("musicHi", 1.0f);
    sound[0] = 0.0f;
    sound[1] = t.fn_800FC214("soundLow", 0.3f);
    sound[2] = t.fn_800FC214("soundMed", 0.6f);
    sound[3] = t.fn_800FC214("soundHi", 1.0f);
    rumble[0] = 0.0f;
    rumble[1] = t.fn_800FC214("rumbleHi", 1.0f);
    int musicLevel = t.fn_800FBE84_inline("defaultMusic", 2);
    int soundLevel = t.fn_800FBE84_inline("defaultSound", 3);
    int rumbleLevel = t.fn_800FBE84_inline("defaultRumble", 1);
#line 86
    ELEM_ASSERT(musicLevel>=0);
    ELEM_ASSERT(musicLevel<4);
    ELEM_ASSERT(soundLevel>=0);
    ELEM_ASSERT(soundLevel<4);
    ELEM_ASSERT(rumbleLevel>=0);
    ELEM_ASSERT(rumbleLevel<2);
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
