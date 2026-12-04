#line 2 "c:/ad/jack/src/jackmain/options.cpp"
// The options: the sound, music and rumble levels, with their volumes from the "settings" table.
// The names are made up; the functions whose purpose is unknown keep their address names.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/twig/restype.h"
#include "jackmain/options.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

void setMusicBalance(float a, float b);  // the music volumes (elem/streamedmusic.cpp)

const char* lbl_803BE9C4 = "t:\\options.sav";

// 0x80096D80
Options::Options()
{
    mBusVolumes.setBus(getSoundBus(0));
    unk18.setBus(getSoundBus(1));
    unk24.setBus(getSoundBus(3));
}

// 0x80096E18
void setSoundVolume(float value, Options* options)
{
    options->mSoundVolume = value;
    float decibels = log10f(value) * 20.0f;
    options->mBusVolumes.setVolume(decibels);
    options->unk18.setVolume(decibels);
    options->unk24.setVolume(decibels);
}

// 0x80096E84
void setMusicVolume(float value, Options* options)
{
    options->mMusicVolume = value;
    setMusicBalance(log10f(value) * 20.0f, log10f(value) * 20.0f);
}

// 0x8009686C
void readSettings(Options* options)
{
    ConfigTable table("settings");
    float music[4];
    float sound[4];
    float rumble[2];
    music[0] = 0.0f;
    music[1] = table.getFloat("musicLow", 0.3f);
    music[2] = table.getFloat("musicMed", 0.6f);
    music[3] = table.getFloat("musicHi", 1.0f);
    sound[0] = 0.0f;
    sound[1] = table.getFloat("soundLow", 0.3f);
    sound[2] = table.getFloat("soundMed", 0.6f);
    sound[3] = table.getFloat("soundHi", 1.0f);
    rumble[0] = 0.0f;
    rumble[1] = table.getFloat("rumbleHi", 1.0f);
    int musicLevel = table.getInt("defaultMusic", 2);
    int soundLevel = table.getInt("defaultSound", 3);
    int rumbleLevel = table.getInt("defaultRumble", 1);
    ELEM_ASSERT(86, musicLevel>=0);
    ELEM_ASSERT(87, musicLevel<4);
    ELEM_ASSERT(88, soundLevel>=0);
    ELEM_ASSERT(89, soundLevel<4);
    ELEM_ASSERT(90, rumbleLevel>=0);
    ELEM_ASSERT(91, rumbleLevel<2);
    float scale = sound[soundLevel];
    float mult = music[musicLevel];
    float radius = rumble[rumbleLevel];
    setSoundVolume(scale, options);
    setMusicVolume(mult, options);
    options->mRumble = radius;
}

Options g_options;

// 0x80096EE4
void fn_80096EE4()
{
}
