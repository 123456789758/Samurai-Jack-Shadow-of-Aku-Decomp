#ifndef ELEM_SOUND_H
#define ELEM_SOUND_H
// The file name is made up (the original's isn't known).
// Sounds (elem/sound.cpp): a sound that is asked to play gets a channel from the channel
// code (elem/mud/gamecube/soundchan.cpp) while it is audible, and its settings are passed on to
// the channel once per frame. The names are made up.
#include "elem/bent/vecmath.h"

struct SoundData;
class SoundBus;

// The envelope: fade in, attack, sustain level, fade out
struct SoundEnvelope {
    SoundEnvelope() {}
    SoundEnvelope(const SoundEnvelope& other)
        : mFadeIn(other.mFadeIn), mAttack(other.mAttack), mSustain(other.mSustain), mFadeOut(other.mFadeOut)
    {
    }
    void set(float fadeIn, float attack, float sustain, float fadeOut);

    /* 0x00 */ float mFadeIn;
    /* 0x04 */ float mAttack;
    /* 0x08 */ float mSustain;
    /* 0x0C */ float mFadeOut;
};

// A sound. Every virtual function is inline, so each file that needs the vtable has a copy.
class Sound {
public:
    /* 0x00 vtable */
    // 0x801452A8 (the first copy)
    virtual ~Sound() {}
    virtual void setEnvelope(float fadeIn, float attack, float sustain, float fadeOut) = 0;
    virtual SoundEnvelope getEnvelope() = 0;
    virtual void setVolume(float decibels) = 0;
    virtual float getVolume() = 0;
    virtual void setPitch(float pitch) = 0;
    virtual void setPan(float pan) = 0;
    virtual void setFalloffStart(float distance) = 0;  // the distance it starts to fade at
    virtual void setFalloffEnd(float distance) = 0;  // the distance it is gone at
    virtual void setFadeInTime(float time) = 0;  // when it comes in range
    virtual void setFadeOutTime(float time) = 0;  // when it goes out of range
    virtual void setPosition(const Vec& pos) = 0;
    virtual void setVelocity(const Vec& velocity) = 0;
    virtual void play() = 0;
    virtual void playAfter(float delay) = 0;  // in seconds
    virtual void stop() = 0;
    virtual int isPlaying() = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
    virtual int isPaused() = 0;
    virtual int isLooped() = 0;
    virtual int is3D() = 0;
    virtual void releaseWhenDone() = 0;  // it is freed once it stops
};

// flags: bits 0-3 the volume control, 0x10 looped, 0x20 3D
Sound* createSound(const SoundData* data, unsigned long flags, SoundBus* bus);
Sound* playSoundAt(const SoundData* data, unsigned long flags, SoundBus* bus, const Vec& pos);
int playSoundOnce(const SoundData* data, unsigned long flags, SoundBus* bus, const Vec& pos);
void stopAllSounds();
void pauseAllSounds();
void resumeAllSounds();
int isPlayingFrom(const void* start, unsigned long size);  // whether a sound plays data in that range
void setMasterVolume(float volume);
void setControlVolume(unsigned long control, float volume);
float getControlVolume(unsigned long control);
void checkNotPlayingFrom(const void* start, unsigned long size);  // a fatal error if one is

#endif
