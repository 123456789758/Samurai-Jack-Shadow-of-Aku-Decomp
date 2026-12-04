#ifndef JACKMAIN_OPTIONS_H
#define JACKMAIN_OPTIONS_H
// The file name is made up (the original's isn't known).
// The options (jackmain/options.cpp). The names are made up, and the unmatched functions keep their
// address names.
#include "game/soundbus.h"

class Options {
public:
    Options();

    /* 0x00 */ float mSoundVolume;
    /* 0x04 */ float mMusicVolume;
    /* 0x08 */ float mRumble;
    /* 0x0C */ VolumeControl mBusVolumes;  // the sound buses' volumes
    /* 0x18 */ VolumeControl unk18;
    /* 0x24 */ VolumeControl unk24;
};

extern Options g_options;

void readSettings(Options* o);  // the defaults from the "settings" table
void setSoundVolume(float v, Options* o);
void setMusicVolume(float v, Options* o);

#endif
