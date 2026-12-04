#line 2 "c:/ad/jack/src/game/soundbus.cpp"
// The file name is made up (the original's isn't known).
// The sound buses (game/soundbus.h): a master bus with four under it, made when first asked
// for, and the volume controls that add their offsets to a bus. No <new> (no "bad_alloc"). The
// names are made up, and the unmatched functions keep their address names.
// NON-MATCHING: 3 of 18 functions still differ (each has a note).
#include "game/soundbus.h"

SoundBus* g_soundBuses[5];  // the master bus, then the four under it

// Makes the buses when they're first asked for
static inline SoundBus** fn_800F0344_inline()
{
    if (!g_soundBuses[0]) {
        SoundBus* b = new SoundBus[5];
        g_soundBuses[0] = b;
        // NON-MATCHING: our first loop pass replaces `i` by a pointer compare (biv elimination);
        // the original keeps it and reverses it in the second pass (`li r30, 4` ... `subic.`).
        for (int i = 1; i < 5; i++) {
            g_soundBuses[i] = b + i;
            g_soundBuses[i]->setParent(g_soundBuses[0]);
        }
    }
    return g_soundBuses;
}

SoundBus* fn_800F0344()
{
    return fn_800F0344_inline()[0];
}

SoundBus* fn_800F03EC(int bus)
{
    SoundBus** subs = fn_800F0344_inline() + 1;
    return subs[bus];
}

SoundBus::SoundBus(SoundBus* parent)
{
    // NON-MATCHING: sched1 moves the return copy `r3 = this` up between the stores (it has a
    // dependent, the final use), so `this` can't share r3 and gets r9 (`mr r9, r3`). The
    // original keeps the copy last and stores through r3; no order of these four stores does.
    mPlaying = 0;
    mPitch = mVolume = 0.0f;
    mParent = parent;
}

// 0x800F04C4
void SoundBus::setParent(SoundBus* parent)
{
    for (SoundBus* soundBus = mParent; soundBus; soundBus = soundBus->mParent) {
        soundBus->mPlaying -= mPlaying;
    }
    mParent = parent;
    for (SoundBus* soundBus = parent; soundBus; soundBus = soundBus->mParent) {
        soundBus->mPlaying += mPlaying;
    }
}

// 0x800F0518
float SoundBus::getTotalVolume()
{
    float value = 0.0f;
    for (SoundBus* soundBus = this; soundBus; soundBus = soundBus->mParent) {
        value += soundBus->mVolume;
    }
    return value;
}

// 0x800F0540
float SoundBus::getTotalPitch()
{
    float value = 0.0f;
    for (SoundBus* soundBus = this; soundBus; soundBus = soundBus->mParent) {
        value += soundBus->mPitch;
    }
    return value;
}

// 0x800F0568
void SoundBus::addVolume(float value)
{
    mVolume += value;
}

// 0x800F0578
void SoundBus::addPitch(float value)
{
    mPitch += value;
}

// 0x800F0588
void SoundBus::soundStarted()
{
    for (SoundBus* soundBus = this; soundBus; soundBus = soundBus->mParent) {
        soundBus->mPlaying++;
    }
}

// 0x800F05AC
void SoundBus::soundStopped()
{
    for (SoundBus* soundBus = this; soundBus; soundBus = soundBus->mParent) {
        soundBus->mPlaying--;
    }
}

// 0x800F05D0
int SoundBus::getPlaying()
{
    return mPlaying;
}

// 0x800F05D8
VolumeControl::VolumeControl(SoundBus* bus)
{
    mBus = bus;
    mPitch = mVolume = 0.0f;
}

// 0x800F05F4
VolumeControl::~VolumeControl()
{
    if (mBus) {
        mBus->addVolume(-mVolume);
        mBus->addPitch(-mPitch);
    }
}

// 0x800F0654
void VolumeControl::setBus(SoundBus* bus)
{
    if (mBus == bus) {
        return;
    }
    if (mBus) {
        mBus->addVolume(-mVolume);
        mBus->addPitch(-mPitch);
    }
    mBus = bus;
    if (bus) {
        mBus->addVolume(mVolume);
        mBus->addPitch(mPitch);
    }
}

// A value clamped to a range
static inline float fn_800F06C8_inline(float v, float lo, float hi)
{
    float r;
    if (v > lo) {
        if (v < hi) {
            r = v;
        } else {
            r = hi;
        }
    } else {
        r = lo;
    }
    return r;
}

// 0x800F06C8
void VolumeControl::setVolume(float value)
{
    float cosine = fn_800F06C8_inline(value, -1000.0f, 1000.0f);
    if (cosine != mVolume) {
        if (mBus) {
            mBus->addVolume(cosine - mVolume);
        }
        mVolume = cosine;
    }
}

// 0x800F0728
float VolumeControl::getVolume()
{
    return mVolume;
}

// 0x800F0730
void VolumeControl::setPitch(float value)
{
    if (value != mPitch) {
        if (mBus) {
            mBus->addPitch(value - mPitch);
        }
        mPitch = value;
    }
}

// 0x800F0760
float VolumeControl::getPitch()
{
    return mPitch;
}

#include "elem/unk_static88.h"
