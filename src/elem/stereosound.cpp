#line 2 "c:/ad/jack/src/elem/stereosound.cpp"
// The file name is made up (the original's isn't known).
// A stereo sound: a pair of sound channels panned hard left and right, driven together; its pan
// moves their volumes. The names are made up.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/vecmath.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

// A sound channel (elem/mud/gamecube/soundchan.cpp)
class PlayingSound {
public:
    virtual ~PlayingSound() {}
    virtual void setEnvelope(float fadeIn, float attack, float sustain, float fadeOut) = 0;
    virtual void play() = 0;  // starts
    virtual void fadeOut() = 0;  // fades out
    virtual void stop() = 0;
    virtual int isPlaying() = 0;
    virtual void pause() = 0;  // pauses
    virtual void resume() = 0;  // resumes
    virtual int isPaused() = 0;
    virtual void setVolume(float decibels) = 0;
    virtual void setPan(float pan) = 0;
    virtual void setChannelVolumes(float left, float right) = 0;
    virtual void setPitch(float pitch) = 0;
    virtual void setPosition(const Vec& pos) = 0;
    virtual void setFalloffStart(float distance) = 0;  // the distance it starts to fade at
    virtual void setFalloffEnd(float distance) = 0;  // the distance it is gone at
    virtual void release() = 0;  // releases it
};

class StereoSound : public PlayingSound {
public:
    // 0x8015A64C: the implicit destructor

    StereoSound(PlayingSound* left, PlayingSound* right);
    // 0x8015A704
    virtual void setEnvelope(float fadeIn, float attack, float sustain, float fadeOut)
    {
        mLeft->setEnvelope(fadeIn, attack, sustain, fadeOut);
        mRight->setEnvelope(fadeIn, attack, sustain, fadeOut);
    }
    // 0x8015A7A4
    virtual void play()
    {
        mLeft->play();
        mRight->play();
    }
    // 0x8015A804
    virtual void fadeOut()
    {
        mLeft->fadeOut();
        mRight->fadeOut();
    }
    // 0x8015A864
    virtual void stop()
    {
        mLeft->stop();
        mRight->stop();
    }
    // 0x8015A8C4
    virtual int isPlaying()
    {
        int result = 0;
        if (mLeft->isPlaying() || mRight->isPlaying()) {
            result = 1;
        }
        return result;
    }
    // 0x8015A940
    virtual void pause()
    {
        mLeft->pause();
        mRight->pause();
    }
    // 0x8015A9A0
    virtual void resume()
    {
        mLeft->resume();
        mRight->resume();
    }
    // 0x8015AA00
    virtual int isPaused() { return mLeft->isPaused(); }
    // 0x8015AA38
    virtual void setVolume(float decibels)
    {
        mVolume = decibels;
        applyVolumes();
    }
    // 0x8015AA5C
    virtual void setPan(float pan)
    {
        mLeftOffset = log10f(fastSqrt((1.0f - pan) * 0.5f)) * 20.0f;
        mRightOffset = log10f(fastSqrt((pan + 1.0f) * 0.5f)) * 20.0f;
        applyVolumes();
    }
    // 0x8015AB30
    virtual void setChannelVolumes(float left, float right)
    {
        // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
        // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x564`
        // where ours has `bge fn_80150C58__14Class_8015A680ff+0x20` near the call to
        // StereoSound::applyVolumes.
        float loudest = left;
        if (left < right) {
            loudest = right;
        }
        mLeftOffset = left - loudest;
        mVolume = loudest;
        mRightOffset = right - loudest;
        applyVolumes();
    }
    // 0x8015ABF8
    virtual void setPitch(float pitch)
    {
        mLeft->setPitch(pitch);
        mRight->setPitch(pitch);
    }
    // 0x8015AC68
    virtual void setPosition(const Vec& pos)
    {
        fatalError("Stereo sounds can't be 3d positioned.");
    }
    // 0x8015AC84
    virtual void setFalloffStart(float distance)
    {
        fatalError("Stereo sounds can't be 3d positioned.");
    }
    // 0x8015ACA0
    virtual void setFalloffEnd(float distance)
    {
        fatalError("Stereo sounds can't be 3d positioned.");
    }
    // 0x8015ACBC
    virtual void release()
    {
        mLeft->release();
        mRight->release();
        delete this;
    }
    void applyVolumes();  // passes the volumes on

    /* 0x00 vtable */
    /* 0x04 */ PlayingSound* mLeft;
    /* 0x08 */ PlayingSound* mRight;
    /* 0x0C */ float mVolume;  // in dB
    /* 0x10 */ float mLeftOffset;  // the left one's volume, relative to it (the pan)
    /* 0x14 */ float mRightOffset;
};

// 0x8015AB80
void StereoSound::applyVolumes()
{
    mLeft->setVolume(mVolume + mLeftOffset);
    mRight->setVolume(mVolume + mRightOffset);
}

// 0x8015A680
StereoSound::StereoSound(PlayingSound* left, PlayingSound* right) : mLeft(left), mRight(right)
{
    left->setPan(-1.0f);
    right->setPan(1.0f);
}

// 0x8015AD40
PlayingSound* makeStereoSound(PlayingSound* left, PlayingSound* right)
{
    return new StereoSound(left, right);
}
