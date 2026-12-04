#line 2 "c:/ad/jack/src/elem/sound.cpp"
// The file name is made up (the original's isn't known).
// Sound instances (elem/sound.h): createSound takes one off the free list for a sound and
// its bus, and a timer task updates the playing ones every frame: a sound gets a channel while it
// is audible, and its settings changed since the last frame are passed on to the channel. A
// listener on movable memory stops the sounds whose data is about to move. Also the five volume
// controls. The names are made up.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/sound.h"
#include "elem/bent/circular.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/staged.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

extern "C" long long OSGetTime();

// Sound data (a 'sdta' resource, elem/mud/gamecube/soundchan.cpp)
struct SoundData {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned char mFormat;
    /* 0x05 */ unsigned char mChannels;
};

// A sound channel (elem/mud/gamecube/soundchan.cpp)
class PlayingSound {
public:
    virtual ~PlayingSound() {}
    virtual void setEnvelope(float fadeIn, float attack, float sustain, float fadeOut) = 0;
    virtual void play() = 0;
    virtual void fadeOut() = 0;
    virtual void stop() = 0;
    virtual int isPlaying() = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
    virtual int isPaused() = 0;
    virtual void setVolume(float decibels) = 0;
    virtual void setPan(float pan) = 0;
    virtual void setChannelVolumes(float left, float right) = 0;
    virtual void setPitch(float pitch) = 0;
    virtual void setPosition(const Vec& pos) = 0;
    virtual void setFalloffStart(float distance) = 0;  // the distance it starts to fade at
    virtual void setFalloffEnd(float distance) = 0;  // the distance it is gone at
    virtual void release() = 0;
};

PlayingSound* playSound(const SoundData* data, SoundBus* bus, int loop, int is3D);
int isSoundReady();  // sound is on
const Vec& getListenerPosition();

#include "game/soundbus.h"  // the sound buses and their volume controls

// A stopwatch (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { mStart = OSGetTime(); }
    float elapsed();  // seconds since it was started

    /* 0x00 */ long long mStart;
};

static inline float clampValue(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

// A sound instance. Its settings are passed on to its channel in the next update, those changed
// since the last one only.
class SoundInstance : public CircularNode, public Sound {
public:
    // 0x80144908: the implicit destructor

    // 0x80144954
    virtual int is3D() { return (mFlags >> 15) & 1; }
    // 0x80144960
    virtual int isLooped() { return (mFlags >> 17) & 1; }
    // 0x8014496C
    virtual void setEnvelope(float fadeIn, float attack, float sustain, float fadeOut)
    {
        mEnvelope.set(fadeIn, attack, sustain, fadeOut);
        mFlags |= 1;
    }
    // 0x801449A8
    virtual SoundEnvelope getEnvelope()
    {
        return mEnvelope;
    }
    // 0x801449D4
    virtual void setVolume(float decibels)
    {
        mVolume = clampValue(decibels, -100.0f, 0.0f);
        mFlags |= 2;
    }
    // 0x80144A10
    virtual float getVolume() { return mVolume; }
    // 0x80144A18
    virtual void setPitch(float pitch)
    {
        mPitch = pitch;
        mFlags |= 4;
    }
    // 0x80144A2C
    virtual void setPan(float pan)
    {
        mPan = clampValue(pan, -1.0f, 1.0f);
        mFlags |= 0x10;
    }
    // 0x80144A68
    virtual void setFalloffStart(float distance)
    {
        // NON-MATCHING: the original tests distance >= 0 (cror, bso) and keeps it in f1 (see
        // CLAUDE.md, bso)
        if (distance < 0.0f) {
            distance = 0.0f;
        }
        mFalloffStart = distance;
        mFlags |= 0x20;
    }
    // 0x80144A94
    virtual void setFalloffEnd(float distance)
    {
        // NON-MATCHING: the original tests distance >= 0 (cror, bso) and keeps it in f1 (see
        // CLAUDE.md, bso)
        if (distance < 0.0f) {
            distance = 0.0f;
        }
        mFalloffEnd = distance;
        mFlags |= 0x40;
    }
    // 0x80144AC0
    virtual void setFadeInTime(float time) { mFadeInTime = time; }
    // 0x80144AC8
    virtual void setFadeOutTime(float time) { mFadeOutTime = time; }
    // 0x80144AD0
    virtual void setPosition(const Vec& pos)
    {
        mPosition = pos;
        mFlags |= 0x80;
    }
    // 0x80144AFC
    virtual void setVelocity(const Vec& velocity)
    {
        mVelocity = velocity;
        mFlags |= 0x100;
    }
    // 0x80144B28
    virtual void play()
    {
        mDelay = -1.0f;
        mFlags = (mFlags | 0x1000) & ~0x2000;
    }
    // 0x80144B48
    virtual void playAfter(float delay)
    {
        mDelay = delay;
        mFlags &= ~0x3000;
    }
    // 0x80144B5C
    virtual void stop()
    {
        mDelay = -1.0f;
        mFlags = (mFlags | 0x2000) & ~0x1000;
    }
    // 0x80144B7C
    virtual int isPlaying()
    {
        if (mFlags & 0x2000) {
            return 0;
        }
        return mDelay != -1.0f || (mFlags & 0x11000) != 0;
    }
    // 0x80144BC0
    virtual void pause() { mFlags |= 0x100000; }
    // 0x80144BD0
    virtual void resume() { mFlags &= ~0x100000; }
    // 0x80144BE0
    virtual int isPaused() { return (mFlags >> 20) & 1; }
    // 0x80144BEC
    virtual void releaseWhenDone() { mFlags |= 0x40000; }

    void update(float timeStep);
    void updateFade(float timeStep);  // fades in or out with the distance
    int init(const SoundData* data, SoundBus* bus, int loop, int is3D);
    int isInRange();
    void releaseChannel();

    /* 0x00 CircularNode */
    /* 0x08 Sound */
    /* 0x0C */ const SoundData* mData;
    /* 0x10 */ SoundBus* mBus;
    // 0x1 envelope, 0x2 volume, 0x4 pitch, 0x10 pan, 0x20/0x40 distances, 0x80 position,
    // 0x100 velocity changed; 0x1000 to start, 0x2000 to stop, 0x8000 3D, 0x10000 started,
    // 0x20000 looped, 0x40000 released when it ends, 0x100000 paused
    /* 0x14 */ unsigned long mFlags;
    /* 0x18 */ float mDelay;  // the time until it starts, or -1
    /* 0x1C */ SoundEnvelope mEnvelope;
    /* 0x2C */ float mVolume;  // in dB
    /* 0x30 */ float mPitch;
    /* 0x34 */ float mPan;
    /* 0x38 */ Vec mPosition;
    /* 0x44 */ Vec mVelocity;
    /* 0x50 */ float mFalloffStart;  // the distance it starts to fade at
    /* 0x54 */ float mFalloffEnd;  // the distance it is gone at
    /* 0x58 */ float mFadeInTime;  // when it comes in range
    /* 0x5C */ float mFadeOutTime;  // when it goes out of range
    /* 0x60 */ float mFade;  // 0 to 1
    /* 0x64 */ PlayingSound* mChannel;  // while it is audible
};

// The sound instances: the playing ones and the free ones
class SoundPool {
public:
    ~SoundPool();
    SoundInstance* allocate(const SoundData* data, SoundBus* bus, int loop, int is3D);
    void release(SoundInstance* sound);

    /* 0x00 */ ListHead mPlaying;
    /* 0x08 */ ListHead mFree;
    /* 0x10 */ int mCount3D;  // playing
    /* 0x14 */ int mCount2D;
};

// Updates the sounds every frame
class SoundInstanceUpdater : public Task {
public:
    // 0x80144BFC: the implicit destructor

    SoundInstanceUpdater();
    virtual void update();

    /* 0x00 Task */
    /* 0x18 */ Stopwatch mClock;
    /* 0x20 */ float mLastTime;  // of the last update
};

// Keeps movable memory from moving while a sound plays from it
class SoundMemoryListener : public StageListener {
public:
    virtual int canBeReady(StagedObject* obj);
    // 0x80144C74
    virtual ~SoundMemoryListener()
    {
    }
};

// The volume controls: the master volume and four others
class VolumeControls {
public:
    VolumeControls();

    /* 0x00 */ VolumeControl mMaster;
    /* 0x0C */ VolumeControl mControls[4];
};

SoundPool g_soundPool;
SoundInstanceUpdater g_soundInstanceUpdater;
SoundMemoryListener g_soundMemoryListener;
VolumeControls g_volumeControls;
const SoundData* g_startedSounds[20];  // this frame's
int g_startedSoundCount = 0;

// Takes one off a list
static inline SoundInstance* popFront(CircularNode* list)
{
    CircularNode* node = list->next;
    if (node->empty()) {
        return 0;
    }
    unlinkNode(node);
    return static_cast<SoundInstance*>(node);
}

// 0x80144C1C
SoundInstanceUpdater::SoundInstanceUpdater() : Task(getTaskManager(), 0x11) {}

// 0x80144CC0
VolumeControls::VolumeControls()
{
    mMaster.setBus(getMasterBus());
    for (int i = 0; i < ARRAY_SIZE(mControls); i++) {
        mControls[i].setBus(getSoundBus(i));
    }
}

// 0x80144D54
void setMasterVolume(float volume)
{
    g_volumeControls.mMaster.setVolume(volume);
}

// 0x80144D7C
void setControlVolume(unsigned long control, float volume)
{
    if (control <= 3) {
        g_volumeControls.mControls[control].setVolume(volume);
    }
}

// 0x80144DB4
float getControlVolume(unsigned long control)
{
    float volume;
    if (control <= 3) {
        volume = g_volumeControls.mControls[control].getVolume();
    } else {
        volume = 0.0f;
    }
    return volume;
}

// 0x80144DF8
void checkNotPlayingFrom(const void* start, unsigned long size)
{
    if (isPlayingFrom(start, size)) {
        fatalError("That is bad.");
    }
}

// 0x80144E30
void getSoundCounts(int* counts)
{
    SoundPool& pool = g_soundPool;
    int* count3D = counts;
    int* count2D = counts + 1;
    if (count3D) {
        *count3D = pool.mCount3D;
    }
    if (count2D) {
        *count2D = pool.mCount2D;
    }
}

// 0x80144E60
SoundInstance* SoundPool::allocate(const SoundData* data, SoundBus* bus, int loop, int is3D)
{
    SoundInstance* sound = popFront(&mFree);
    if (!sound) {
        sound = new SoundInstance;
    }
    if (sound->init(data, bus, loop, is3D)) {
        moveToBack(&mPlaying, sound);
        if (is3D) {
            mCount3D++;
        } else {
            mCount2D++;
        }
        return sound;
    }
    moveToBack(&mFree, sound);
    return 0;
}

// 0x80144F48
void SoundPool::release(SoundInstance* sound)
{
    if (sound->is3D()) {
        mCount3D--;
    } else {
        mCount2D--;
    }
    moveToBack(&mFree, sound);
}

// 0x801435C8
void SoundInstanceUpdater::update()
{
    float time = mClock.elapsed();
    float timeStep = time - mLastTime;
    mLastTime = time;
    g_startedSoundCount = 0;
    ListIterator it;
    ListIterator next(0);
    for (it = g_soundPool.mPlaying.begin(); it != g_soundPool.mPlaying.end();) {
        next = it;
        ++next;
        static_cast<SoundInstance&>(*it).update(timeStep);
        it = next;
    }
    if (g_soundPool.mPlaying.begin() == g_soundPool.mPlaying.end()) {
        unlinkNode(&g_soundMemoryListener);
    } else {
        mFrame = mManager->mFrame + 1;
        linkBefore(&mManager->mFrameLists[mFrame & 63]);
    }
}

// 0x801436D0
void stopAllSounds()
{
    ListIterator it;
    for (it = g_soundPool.mPlaying.begin(); it != g_soundPool.mPlaying.end(); ++it) {
        if (static_cast<SoundInstance&>(*it).isPlaying()) {
            static_cast<SoundInstance&>(*it).stop();
        }
    }
}

// 0x80143778
void pauseAllSounds()
{
    ListIterator it;
    for (it = g_soundPool.mPlaying.begin(); it != g_soundPool.mPlaying.end(); ++it) {
        static_cast<SoundInstance&>(*it).pause();
    }
}

// 0x801437F8
void resumeAllSounds()
{
    ListIterator it;
    for (it = g_soundPool.mPlaying.begin(); it != g_soundPool.mPlaying.end(); ++it) {
        static_cast<SoundInstance&>(*it).resume();
    }
}

// 0x80143878
int isPlayingFrom(const void* start, unsigned long size)
{
    const char* end = (const char*)start + size;
    ListIterator it;
    for (it = g_soundPool.mPlaying.begin(); it != g_soundPool.mPlaying.end(); ++it) {
        const void* data = static_cast<SoundInstance&>(*it).mData;
        if (data >= start && data < end) {
            return 1;
        }
    }
    return 0;
}

// 0x801438F0
int SoundMemoryListener::canBeReady(StagedObject* obj)
{
    int ready = 1;
    ListIterator it;
    for (it = g_soundPool.mPlaying.begin(); it != g_soundPool.mPlaying.end(); ++it) {
        const char* data = (const char*)static_cast<SoundInstance&>(*it).mData;
        if (data >= (const char*)obj->getData() &&
            data < (const char*)obj->getData() + obj->getSize()) {
            if (static_cast<SoundInstance&>(*it).isPlaying()) {
                ready = 0;
                SoundEnvelope envelope = static_cast<SoundInstance&>(*it).getEnvelope();
                static_cast<SoundInstance&>(*it).setEnvelope(envelope.mFadeIn, envelope.mAttack, envelope.mSustain, 0.0f);
                static_cast<SoundInstance&>(*it).stop();
            }
        }
    }
    return ready;
}

// 0x80143A28
SoundPool::~SoundPool()
{
    ListIterator it;
    for (it = mPlaying.begin(); it != mPlaying.end(); ++it) {
    }
    for (it = mFree.begin(); it != mFree.end(); ++it) {
    }
    SoundInstance* sound;
    while ((sound = popFront(&mFree)) != 0) {
        delete sound;
    }
    while ((sound = popFront(&mPlaying)) != 0) {
        delete sound;
    }
}

// 0x80143BA0
void SoundInstance::update(float timeStep)
{
    if (mFlags & 0x2000) {
        mFlags &= ~0x12000;
    }
    if (mDelay >= 0.0f && !isPaused()) {
        mDelay -= timeStep;
        if (mDelay <= 0.0f) {
            mDelay = -1.0f;
            mFlags |= 0x1000;
        }
    }
    if (mFlags & 0x1000) {
        if (!(mFlags & 0x10000)) {
            mFade = isInRange() ? 1.0f : 0.0f;
            if (mFade != 0.0f && !(mFlags & 0x20000)) {
                // a sound that doesn't loop starts at most twice in a frame
                int count = 0;
                for (int i = 0; i < g_startedSoundCount; i++) {
                    if (g_startedSounds[i] == mData) {
                        count++;
                    }
                }
                if (count > 1) {
                    mFlags &= ~0x1000;
                    return;
                }
            }
            if (g_startedSoundCount < ARRAY_SIZE(g_startedSounds)) {
                g_startedSounds[g_startedSoundCount++] = mData;
                mFlags = (mFlags | 0x10000) & ~0x1000;
            }
        } else {
            mFlags &= ~0x1000;
        }
    }
    if (isPaused()) {
        if (mChannel && !mChannel->isPaused()) {
            mChannel->pause();
        }
        return;
    }
    if (mFlags & 0x10000) {
        if (mVolume > -100.0f && (mFade > 0.0f || isInRange())) {
            if (mChannel) {
                if (!mChannel->isPlaying()) {
                    if (!(mFlags & 0x20000)) {
                        releaseChannel();
                        mFlags &= ~0x10000;
                        goto done;
                    }
                    goto start;
                }
                if (is3D()) {
                    updateFade(timeStep);
                }
                if (mFlags & 0x1F7) {
                    if (mFlags & 0x1) {
                        mChannel->setEnvelope(mEnvelope.mFadeIn, mEnvelope.mAttack, mEnvelope.mSustain, mEnvelope.mFadeOut);
                    }
                    if (mFlags & 0x10) {
                        mChannel->setPan(mPan);
                    }
                    if (mFlags & 0x20) {
                        mChannel->setFalloffStart(mFalloffStart);
                    }
                    if (mFlags & 0x40) {
                        mChannel->setFalloffEnd(mFalloffEnd);
                    }
                    if (mFlags & 0x80) {
                        mChannel->setPosition(mPosition);
                    }
                    if (mFlags & 0x2) {
                        if (mFade != 1.0f) {
                            mChannel->setVolume(log10f(mFade) * 20.0f + mVolume);
                        } else {
                            mChannel->setVolume(mVolume);
                        }
                    }
                    if (mFlags & 0x4) {
                        mChannel->setPitch(mPitch);
                    }
                }
                if (mChannel->isPaused()) {
                    mChannel->resume();
                }
            } else {
                mChannel = playSound(mData, mBus, isLooped(), is3D());
                if (!mChannel) {
                    mFlags &= ~0x10000;
                    return;
                }
            start:
                mChannel->setEnvelope(mEnvelope.mFadeIn, mEnvelope.mAttack, mEnvelope.mSustain, mEnvelope.mFadeOut);
                if (mFade != 1.0f) {
                    mChannel->setVolume(log10f(mFade) * 20.0f + mVolume);
                } else {
                    mChannel->setVolume(mVolume);
                }
                mChannel->setPitch(mPitch);
                if (is3D()) {
                    mChannel->setFalloffStart(mFalloffStart);
                    mChannel->setFalloffEnd(mFalloffEnd);
                    mChannel->setPosition(mPosition);
                } else {
                    mChannel->setPan(mPan);
                }
                if (mChannel->isPaused()) {
                    mChannel->resume();
                }
                mChannel->play();
                if (!mChannel->isPlaying()) {
                    releaseChannel();
                    mFlags &= ~0x10000;
                }
            }
        } else {
            if (mChannel) {
                mChannel->fadeOut();
                if (mChannel->isPaused()) {
                    mChannel->resume();
                }
                releaseChannel();
            }
            if (!isLooped()) {
                mFlags &= ~0x10000;
            }
        }
    done:
        mFlags &= ~0x1F7;
    } else {
        if (mChannel) {
            if (mChannel->isPaused()) {
                mChannel->resume();
            }
            mChannel->fadeOut();
            releaseChannel();
        }
        unsigned long flags = mFlags;
        mFlags = flags & ~0x1F7;
        if (flags & 0x40000) {
            mData = 0;
            g_soundPool.release(this);
        }
    }
}

// 0x80144430
void SoundInstance::updateFade(float timeStep)
{
    int audible;
    if (is3D()) {
        const Vec& listener = getListenerPosition();
        const Vec& pos = mPosition;
        float deltaX = pos.mX - listener.mX;
        float deltaY = pos.mY - listener.mY;
        float deltaZ = pos.mZ - listener.mZ;
        audible = (deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ) < (mFalloffEnd * mFalloffEnd);
    } else {
        audible = 1;
    }
    if (audible) {
        if (mFade < 1.0f) {
            if (mFadeInTime <= 0.01f) {
                mFade = 1.0f;
            } else {
                mFade += 1.0f / mFadeInTime * timeStep;
                if (mFade >= 1.0f) {
                    mFade = 1.0f;
                }
            }
            mFlags |= 2;
        }
    } else {
        if (mFade > 0.0f) {
            if (mFadeOutTime <= 0.01f) {
                mFade = 0.0f;
            } else {
                mFade -= 1.0f / mFadeOutTime * timeStep;
                if (mFade <= 0.0f) {
                    mFade = 0.0f;
                }
            }
            mFlags |= 2;
        }
    }
}

// 0x8014458C
Sound* createSound(const SoundData* data, unsigned long flags, SoundBus* bus)
{
    if (!isSoundReady()) {
        return 0;
    }
    if (!bus) {
        bus = getSoundBus(flags & 0xF);
    }
    int is3D = (flags >> 5) & 1;
    int loop = (flags >> 4) & 1;
    if (is3D && data->mChannels != 1) {
        return 0;
    }
    if (g_soundPool.mPlaying.begin() == g_soundPool.mPlaying.end()) {
        g_soundInstanceUpdater.start();
        addGlobalStageListener(&g_soundMemoryListener);
    }
    return g_soundPool.allocate(data, bus, loop, is3D);
}

// 0x80144FC0
int SoundInstance::init(const SoundData* data, SoundBus* bus, int loop, int is3D)
{
    mData = data;
    mBus = bus;
    unsigned long flags = 0;
    if (is3D) {
        flags |= 0x8000;
    }
    if (loop) {
        flags |= 0x20000;
    }
    mFlags = flags;
    mDelay = -1.0f;
    SoundEnvelope& envelope = mEnvelope;
    envelope.mFadeIn = 0.0f;
    envelope.mAttack = 0.0f;
    envelope.mSustain = 0.0f;
    envelope.mFadeOut = 0.0f;
    mVolume = 0.0f;
    mPan = 0.0f;
    Vec& pos = mPosition;
    pos.mX = 0.0f;
    pos.mY = 0.0f;
    pos.mZ = 0.0f;
    __typeof__(mVelocity)& velocity = mVelocity;
    velocity.mX = 0.0f;
    velocity.mY = 0.0f;
    velocity.mZ = 0.0f;
    mFalloffStart = 15.0f;
    mFalloffEnd = 100.0f;
    mFadeInTime = 0.25f;
    mFadeOutTime = 1.0f;
    mFade = 1.0f;
    mChannel = 0;
    mPitch = 0.0f;
    return 1;
}

// 0x80145084
int SoundInstance::isInRange()
{
    if (is3D()) {
        const Vec& listener = getListenerPosition();
        const Vec& pos = mPosition;
        float deltaX = pos.mX - listener.mX;
        float deltaY = pos.mY - listener.mY;
        float deltaZ = pos.mZ - listener.mZ;
        return (deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ) < (mFalloffEnd * mFalloffEnd);
    }
    return 1;
}

// 0x80145124
void SoundInstance::releaseChannel()
{
    mChannel->release();
    mChannel = 0;
}

// 0x80145170
Sound* playSoundAt(const SoundData* data, unsigned long flags, SoundBus* bus, const Vec& pos)
{
    Sound* sound = createSound(data, flags, bus);
    if (sound) {
        if (sound->is3D()) {
            sound->setPosition(pos);
        }
        sound->play();
    }
    return sound;
}

// 0x801451FC
int playSoundOnce(const SoundData* data, unsigned long flags, SoundBus* bus, const Vec& pos)
{
    Sound* sound = createSound(data, flags, bus);
    if (sound) {
        if (sound->is3D()) {
            sound->setPosition(pos);
        }
        sound->play();
        sound->releaseWhenDone();
        return 1;
    }
    return 0;
}

// 0x801452DC
void SoundEnvelope::set(float fadeIn, float attack, float sustain, float fadeOut)
{
    mFadeIn = fadeIn;
    mAttack = attack;
    mSustain = sustain;
    mFadeOut = fadeOut;
}

#include "elem/unk_static88.h"
