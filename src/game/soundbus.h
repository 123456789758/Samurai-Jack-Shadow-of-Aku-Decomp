#ifndef GAME_SOUNDBUS_H
#define GAME_SOUNDBUS_H
// The file name is made up (the original's isn't known).
// The sound buses and their volume controls (game/soundbus.cpp). The names are made up, and the
// unmatched functions keep their address names.

// A bus: a volume and pitch offset that also applies to the buses under it
class SoundBus {
public:
    SoundBus(SoundBus* parent = 0);
    void setParent(SoundBus* parent);  // moves it under another bus
    float getTotalVolume();  // volume (dB), with its parents'
    float getTotalPitch();  // pitch (semitones), with its parents'
    void addVolume(float v);
    void addPitch(float v);
    void soundStarted();
    void soundStopped();
    int getPlaying();   // sounds playing on it and the buses under it

    /* 0x00 */ SoundBus* mParent;
    /* 0x04 */ float mVolume;  // in dB
    /* 0x08 */ float mPitch;
    /* 0x0C */ int mPlaying;    // sounds playing
};

SoundBus* fn_800F0344();         // the master bus
SoundBus* fn_800F03EC(int bus);  // one of the four under it

// A volume control: an offset it adds to a bus
class VolumeControl {
public:
    VolumeControl(SoundBus* bus = 0);
    ~VolumeControl();
    void setBus(SoundBus* bus);
    void setVolume(float v);  // in dB
    float getVolume();
    void setPitch(float v);
    float getPitch();

    /* 0x00 */ SoundBus* mBus;
    /* 0x04 */ float mVolume;  // in dB
    /* 0x08 */ float mPitch;
};

#endif
