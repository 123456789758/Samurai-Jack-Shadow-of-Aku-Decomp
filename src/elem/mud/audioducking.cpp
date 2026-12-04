#line 2 "c:/ad/jack/src/elem/mud/audioducking.cpp"
// Audio ducking: while something is playing, two volume controls are moved towards the
// attenuation (one of them inverted) at the activate rate, and back at the deactivate rate.
// attenuation, activateRate and deactivateRate are real (asserts).
#include <new>
#include "elem/bent/taskmanager.h"
#include "elem/bent/debug.h"

extern "C" long long OSGetTime();

#include "game/soundbus.h"  // the sound buses and their volume controls

// A time stamp (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { mStart = OSGetTime(); }
    float elapsed();  // seconds since it was set
    void reset() { mStart = OSGetTime(); }

    /* 0x00 */ long long mStart;
};

class AudioDucker : public Task {
public:
    // 0x80153A78: the implicit destructor
    // 0x80153AC8
    AudioDucker()
        : Task(getTaskManager(), 5), mAttenuation(0.0f), mActivateRate(-200.0f), mDeactivateRate(20.0f), mBus(getSoundBus(1)),
          mVolume(getMasterBus()), mInvertedVolume(mBus)
    {
    }
    virtual void update();
    // 0x80153B70
    void setParameters(float attenuation, float activateRate, float deactivateRate)
    {
        mActivateRate = activateRate;
        mDeactivateRate = deactivateRate;
        mAttenuation = attenuation;
        if (attenuation != 0.0f && !isScheduled()) {
            start();
            mLastUpdate.reset();
        }
    }

    // (0x14 vtable, from Task)
    /* 0x18 */ float mAttenuation;  // in decibels, 0 or less
    /* 0x1C */ float mActivateRate;  // per second, negative
    /* 0x20 */ float mDeactivateRate;  // per second, positive
    /* 0x24 */ SoundBus* mBus;  // ducks while it plays
    /* 0x28 */ VolumeControl mVolume;
    /* 0x34 */ VolumeControl mInvertedVolume;  // on mBus itself
    /* 0x40 */ Stopwatch mLastUpdate;
};

static AudioDucker s_ducker;

// 0x801536A0
void AudioDucker::update()
{
    // NON-MATCHING: the original tests n >= target (n <= target) and jumps over one shared
    // n = target (cross-jumped); a goto to `v = n` after a single clamp gives that (98.7%), the
    // early-return min/max inlines don't
    float target = mBus->getPlaying() ? mAttenuation : 0.0f;
    float volume = mVolume.getVolume();
    float timeStep = mLastUpdate.elapsed();
    mLastUpdate.reset();
    if (volume != target) {
        if (target < volume) {
            float next = mActivateRate * timeStep + volume;
            if (next < target) {
                next = target;
            }
            volume = next;
        } else {
            float next = mDeactivateRate * timeStep + volume;
            if (next > target) {
                next = target;
            }
            volume = next;
        }
        mVolume.setVolume(volume);
        mInvertedVolume.setVolume(-volume);
    }
    if (volume != target || mAttenuation != 0.0f) {
        mFrame = mManager->mFrame + 1;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
}

// 0x801537D8 (Lua's set_ducking_parameters, elem/mud/luasound.cpp)
void setDuckingParameters(float attenuation, float activateRate, float deactivateRate)
{
    ELEM_ASSERT(85, attenuation <= 0.0f);
    ELEM_ASSERT(86, activateRate < 0.0f);
    ELEM_ASSERT(87, deactivateRate > 0.0f);
    s_ducker.setParameters(attenuation, activateRate, deactivateRate);
}

#include "elem/unk_static48.h"
