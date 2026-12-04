#line 2 "c:/ad/jack/src/elem/mud/gamecube/soundchan.cpp"
// Sound channels on the GameCube: a pool of 64 AX voices with articulators (panning or 3D, volume,
// a volume envelope for fades, pitch), the listener for 3D sounds, a timer task that updates the
// playing channels, and a debug display of them. SoundData, released and the settings' names are
// real, as are the SDK's (AX); the other names are made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/memdebug.h"
void* operator new[](size_t size, const char* file, int line);  // elem/bent: the debug heap
#include "elem/bent/circular.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/staged.h"
#include "elem/bent/vecmath.h"
#include "elem/mud/text3d.h"
#include "elem/bent/quat.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "elem/screen.h"
#include "elem/mud/font.h"

// The AX voice and articulation library (declared here: the SDK headers are MWCC-only)
struct AXVPB {
    /* 0x000 */ char unk0[0x14];
    /* 0x014 */ void* userContext;
    /* 0x018 */ char unk18[0x12E];
    /* 0x146 */ unsigned short state;  // the parameter block's: 0 stopped, 1 running
    /* 0x148 */ char unk148[0x6A];
    /* 0x1B2 */ unsigned short currentAddressHi;  // the parameter block's (read as one word with Lo)
    /* 0x1B4 */ unsigned short currentAddressLo;
};

struct AXPBADDR {
    /* 0x00 */ unsigned short loopFlag;
    /* 0x02 */ unsigned short format;
    /* 0x04 */ unsigned long loopAddress;
    /* 0x08 */ unsigned long endAddress;
    /* 0x0C */ unsigned long currentAddress;
};

struct AXPBSRC {
    /* 0x00 */ unsigned short ratioHi;
    /* 0x02 */ unsigned short ratioLo;
    /* 0x04 */ unsigned short currentAddressFrac;
    /* 0x06 */ unsigned short last_samples[4];
};

extern "C" {
void AIInit(unsigned char* stack);
void AXInit();
void MIXInit();
void AXARTInit();
unsigned long OSGetSoundMode();
void AXRegisterCallback(void (*cb)());
void MIXSetSoundMode(unsigned long mode);
void AXARTSet3DDistanceScale(float scale);
AXVPB* AXAcquireVoice(unsigned long priority, void (*cb)(void*), unsigned long user);
void AXFreeVoice(AXVPB* v);
#include "elem/unk_lock.h"  // (the original declares the interrupt functions here)
void AXSetVoiceAddr(AXVPB* v, AXPBADDR* addr);
void AXSetVoiceAdpcm(AXVPB* v, const void* adpcm);
void AXSetVoiceSrc(AXVPB* v, AXPBSRC* src);
void AXSetVoiceAdpcmLoop(AXVPB* v, const void* loop);
void AXSetVoiceState(AXVPB* v, unsigned short state);
void AXSetVoiceCurrentAddr(AXVPB* v, unsigned long addr);
void AXARTInitSound(void* sound, AXVPB* v, unsigned long rate);
void AXARTInitArtPanning(void* art);
void AXARTInitArt3D(void* art);
void AXARTInitArtVolume(void* art);
void AXARTInitArtVolumeEnv(void* art);
void AXARTInitArtPitch(void* art);
void AXARTAddArticulator(void* sound, void* art);
void AXARTAddSound(void* sound);
void AXARTRemoveSound(void* sound);
void AXARTServiceSounds();
void MIXUpdateSettings();
float fmodf(float x, float y);
float logf(float x);
float powf(float x, float y);
float log10f(float x);
}

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

// Sound data (a 'sdta' resource)
struct SoundData {
    /* 0x00 */ int mName;  // self-relative
    /* 0x04 */ unsigned char mFormat;  // 0 ADPCM, 1 PCM16, 2 PCM8
    /* 0x05 */ unsigned char mChannels;
    /* 0x06 */ unsigned char mLooped;
    /* 0x08 */ unsigned long mSampleRate;
    /* 0x0C */ unsigned long mStart;  // in samples, from the channel's offset
    /* 0x10 */ unsigned long mLoopStart;
    /* 0x14 */ unsigned long mLoopEnd;
    /* 0x18 */ unsigned long mEnd;
    /* 0x1C */ char mAdpcm[0x5C];  // per channel: ADPCM parameters (0x28) and loop context (6)
    /* 0x78 */ unsigned long mChannelOffsets[2];  // in ARAM
};

#include "game/soundbus.h"  // the bus it plays on

// A block of ARAM (elem/aram.cpp has the struct)
struct AramBlock {
    /* 0x00 */ char unk0[0x14];
    /* 0x14 */ unsigned long mAddress;  // its ARAM address
};

AramBlock* allocAram(unsigned long size);
void copyToAramAndWait(unsigned long address, const void* src, unsigned long size);
void updateMusicVolume();
class PlayingSound;
PlayingSound* makeStereoSound(PlayingSound* left, PlayingSound* right);  // elem/stereosound.cpp

// A sound channel
class PlayingSound {
public:
    // 0x801525B8
    virtual ~PlayingSound() {}
    virtual void setEnvelope(float in, float attack, float sustain, float out) = 0;  // in seconds; sustain in dB
    virtual void play() = 0;
    virtual void fadeOut() = 0;
    virtual void stop() = 0;
    virtual int isPlaying() = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
    virtual int isPaused() = 0;
    virtual void setVolume(float decibels) = 0;
    virtual void setPan(float pan) = 0;  // -1 to 1
    virtual void setChannelVolumes(float left, float right) = 0;  // dB: a volume and a pan
    virtual void setPitch(float value) = 0;
    virtual void setPosition(const Vec& pos) = 0;
    virtual void setFalloffStart(float distance) = 0;  // the distance it starts to fade at
    virtual void setFalloffEnd(float distance) = 0;  // the distance it is gone at
    virtual void release() = 0;  // it goes back to the pool when it stops
};

class SoundChannel : public PlayingSound, public CircularLink<SoundChannel> {
public:
    // 0x80151A6C
    SoundChannel()
    {
        data = 0;
        spatial = 0;
        looped = 0;
        startAddr = 0;
        loopStartAddr = 0;
        loopEndAddr = 0;
        endAddr = 0;
        voice = 0;
        playing = 0;
        released = 1;
        voiceLost = 0;
    }
    // 0x801519F8
    virtual ~SoundChannel() {}
    virtual void setEnvelope(float in, float attack, float sustain, float out);
    virtual void play();
    virtual void fadeOut();
    virtual void stop();
    virtual int isPlaying();
    virtual void pause();
    virtual void resume();
    virtual int isPaused();
    virtual void setVolume(float decibels);
    virtual void setPan(float pan);
    virtual void setChannelVolumes(float left, float right);
    virtual void setPitch(float value);
    virtual void setPosition(const Vec& pos);
    virtual void setFalloffStart(float distance);
    virtual void setFalloffEnd(float distance);
    virtual void release();

    int init(const SoundData* sound, int channel, SoundBus* soundBus, int loop, int is3D);
    void newArticulator();  // the 3D articulator
    void update();
    void startAttack();  // envelope: attack
    const SoundData* getData() const;
    void freeVoice();  // frees the voice
    void updateVolume();  // volume
    void updatePitch();  // pitch
    void startFadeIn();  // envelope: fade in
    void startSustain();  // envelope: sustain

    /* 0x00 vtable */
    /* 0x04 CircularLink */
    /* 0x0C */ const SoundData* data;
    /* 0x10 */ SoundBus* bus;
    /* 0x14 */ int spatial;  // 3D
    /* 0x18 */ int looped;
    /* 0x1C */ unsigned long startAddr;  // in the voice's address units
    /* 0x20 */ unsigned long loopStartAddr;
    /* 0x24 */ unsigned long loopEndAddr;
    /* 0x28 */ unsigned long endAddr;
    /* 0x2C */ AXVPB* voice;
    /* 0x30 */ int playing;
    /* 0x34 */ int paused;
    /* 0x38 */ int released;  // real (assert)
    /* 0x3C */ int voiceLost;  // AX took the voice
    /* 0x40 */ float volume;  // dB
    /* 0x44 */ float pitch;
    /* 0x48 */ int positionChanged;
    /* 0x4C */ Vec position;
    /* 0x58 */ float falloffStart;
    /* 0x5C */ float falloffEnd;
    /* 0x60 */ float fadeInTime;  // the envelope (setEnvelope writes the four in a row)
    /* 0x64 */ float attackTime;
    /* 0x68 */ float sustainLevel;
    /* 0x6C */ float fadeOutTime;
    /* 0x70 */ int envelopePhase;  // 0 fade in, 1 attack, 2 sustain, 3 fade out
    /* 0x74 */ char axSound[0x14];  // AXART_SOUND
    /* 0x88 */ union {
        struct {
            /* 0x00 */ char art[0x8];
            /* 0x08 */ unsigned char pan;
            /* 0x09 */ unsigned char span;
        } pan;  // AXART_PANNING
        struct {
            /* 0x00 */ char art[0x8];
            /* 0x08 */ float hAngle;
            /* 0x0C */ float vAngle;
            /* 0x10 */ float dist;  // here the attenuation, from the falloff
            /* 0x14 */ float closingSpeed;
            /* 0x18 */ int update;
        } art3d;  // AXART_3D
    } art;
    /* 0xA4 */ char unkA4[0x10];
    /* 0xB4 */ char volumeArt[0x8];  // AXART_VOLUME
    /* 0xBC */ int attenuation;
    /* 0xC0 */ char envelopeArt[0x8];  // the volume envelope's articulator
    /* 0xC8 */ int envelopeDelta;  // per audio frame
    /* 0xCC */ int envelopeTarget;
    /* 0xD0 */ int envelopeLevel;
    /* 0xD4 */ char pitchArt[0x8];  // AXART_PITCH
    /* 0xDC */ int cents;
};

// The timer task that updates the channels, and that stops them when their memory goes away
class SoundUpdater : public Task, public StageListener {
public:
    SoundUpdater();
    virtual ~SoundUpdater();
    virtual void update();
    virtual int canBeReady(StagedObject* obj);
    virtual void onReady(StagedObject* obj);
};

static CircularPool<SoundChannel> s_freeChannels(64);
Vec g_listenerPosition;
Quat g_listenerRotation;  // its orientation
Vec g_listenerVelocity;  // its velocity
SoundUpdater* g_soundUpdater = 0;
AramBlock* g_silence = 0;
int g_playingCount = 0;  // the number of playing channels
int g_listenerMoved = 0;
const char* g_falloffStyleNames[2] = {"linear", "log"};
const char* g_falloffFinalNames[7] = {"-20dB", "-25dB", "-30dB", "-35dB", "-40dB", "-45dB", "-50dB"};
float g_falloffFinalDb[7] = {-20.0f, -25.0f, -30.0f, -35.0f, -40.0f, -45.0f, -50.0f};
static CircularNode s_playingChannels;
// The 3D falloff curve and the volume it ends at (real setting names)
static SettingHandle s_falloffStyle("3d falloff style", 0, 0, 2, g_falloffStyleNames, 0);
static SettingHandle s_falloffFinal("3d falloff final", 4, 0, 7, g_falloffFinalNames, 0);
static int s_mono;

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

void voiceDropped(void* v);

// 0x80151994
SoundUpdater::~SoundUpdater()
{
}

// 0x80151A54
inline const SoundData* SoundChannel::getData() const
{
    return data;
}

// 0x80151A5C
inline int SoundChannel::isPlaying()
{
    return playing;
}

// 0x80151A64
inline int SoundChannel::isPaused()
{
    return paused;
}

// 0x80151ACC
// AX: the voice was taken
void voiceDropped(void* axVoice)
{
    SoundChannel* channel = (SoundChannel*)((AXVPB*)axVoice)->userContext;
    channel->voiceLost = 1;
    channel->voice = 0;
    channel->playing = 0;
    AXARTRemoveSound(channel->axSound);
}

// 0x80151B08
inline void SoundChannel::freeVoice()
{
    if (voice) {
        InterruptLock lock;
        AXFreeVoice(voice);
        voice = 0;
        AXARTRemoveSound(axSound);
    }
}

// 0x80151B64
inline void SoundChannel::updateVolume()
{
    int value = (int)floor((volume + bus->getTotalVolume()) * 655360.0f + 0.5);
    int clamped;
    if (value > -0x3C00000) {
        clamped = 0;
        if (clamped > value) {
            clamped = value;
        }
    } else {
        clamped = -0x3C00000;
    }
    attenuation = clamped;
}

// 0x80151BEC
inline void SoundChannel::updatePitch()
{
    cents = (int)floor((pitch + bus->getTotalPitch()) * 78643200.0f + 0.5);
}

// 0x80151C50
inline void SoundChannel::setEnvelope(float in, float attack, float sustain, float out)
{
    fadeInTime = in;
    float* envelope = &fadeInTime;
    envelope[1] = attack;
    envelope[2] = sustain;
    envelope[3] = out;
}

// 0x801500D4
int SoundChannel::init(const SoundData* sound, int channel, SoundBus* soundBus, int loop, int is3D)
{
    ELEM_ASSERT(246, released);
    data = sound;
    bus = soundBus;
    spatial = is3D;
    looped = loop;
    released = 0;
    voiceLost = 0;
    playing = 0;
    positionChanged = 1;
    Vec& origin = position;
    origin.mX = 0.0f;
    origin.mY = 0.0f;
    origin.mZ = 0.0f;
    falloffStart = 1.0f;
    falloffEnd = 100.0f;
    float* envelope = &fadeInTime;
    envelope[0] = 0.0f;
    envelope[1] = 0.0f;
    envelope[2] = 0.0f;
    envelope[3] = 0.0f;
    unsigned long pos = data->mChannelOffsets[channel];
    unsigned long off;
    unsigned short format;
    unsigned long zero;
    switch (data->mFormat) {
    case 0:
        off = pos << 1;
        format = 0;
        zero = (g_silence->mAddress << 1) + 2;
        break;
    case 1:
        off = pos >> 1;
        format = 10;
        zero = g_silence->mAddress >> 1;
        break;
    case 2:
        off = pos;
        format = 0x19;
        zero = g_silence->mAddress;
        break;
    default:
        fatalError("Bogus format for SoundData at 0x%08x", data);
    }
    InterruptLock lock;
    voice = AXAcquireVoice(looped ? 0x10 : 8, voiceDropped, (unsigned long)this);
    if (!voice) {
        released = 1;
        return 0;
    }
    startAddr = off + data->mStart;
    endAddr = off + data->mEnd;
    if (data->mLooped) {
        loopStartAddr = off + data->mLoopStart;
        loopEndAddr = off + data->mLoopEnd;
    } else {
        loopStartAddr = startAddr;
        loopEndAddr = endAddr;
    }
    unsigned long ratio = ((unsigned long)data->mSampleRate << 8) / 125;
    AXPBADDR addr;
    addr.format = format;
    addr.loopFlag = (unsigned short)looped;
    if (looped) {
        addr.loopAddress = loopStartAddr;
        addr.endAddress = loopEndAddr;
    } else {
        addr.loopAddress = zero;
        addr.endAddress = endAddr;
    }
    addr.currentAddress = startAddr;
    AXSetVoiceAddr(voice, &addr);
    if (!data->mFormat) {
        AXSetVoiceAdpcm(voice, data->mAdpcm + channel * 0x2E);
    }
    AXPBSRC src;
    memset(&src, 0, sizeof(src));
    *(unsigned long*)&src.ratioHi = ratio;
    AXSetVoiceSrc(voice, &src);
    if (!data->mFormat) {
        AXSetVoiceAdpcmLoop(voice, data->mAdpcm + channel * 0x2E + 0x28);
    }
    AXARTInitSound(axSound, voice, data->mSampleRate);
    if (spatial) {
        AXARTInitArt3D(&art);
        art.art3d.update = 1;
        art.art3d.hAngle = 0.0f;
        art.art3d.vAngle = 0.0f;
        art.art3d.dist = 0.0f;
        art.art3d.closingSpeed = 0.0f;
        AXARTAddArticulator(axSound, &art);
    } else {
        AXARTInitArtPanning(&art);
        art.pan.pan = 0x40;
        art.pan.span = 0x7F;
        AXARTAddArticulator(axSound, &art);
    }
    AXARTInitArtVolume(volumeArt);
    attenuation = -0x3880000;
    AXARTAddArticulator(axSound, volumeArt);
    AXARTInitArtVolumeEnv(envelopeArt);
    envelopeTarget = 0;
    envelopeDelta = 0;
    AXARTAddArticulator(axSound, envelopeArt);
    AXARTInitArtPitch(pitchArt);
    cents = 0;
    AXARTAddArticulator(axSound, pitchArt);
    AXARTAddSound(axSound);
    return 1;
}

float getHeading(const Quat& rotation);
float getHeading(const Vec& direction);

static inline Vec operator-(const Vec& left, const Vec& right)
{
    return Vec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

// 0x801504C8
void SoundChannel::newArticulator()
{
    if (!spatial || (!g_listenerMoved && !positionChanged)) {
        return;
    }
    Vec delta = position - g_listenerPosition;
    float angle = wrapValue(getHeading(g_listenerRotation) - getHeading(delta), -3.1415927f, 3.1415927f);
    art.art3d.hAngle = angle;
    art.art3d.vAngle = 0.0f;
    float dist = fastSqrt(delta.lengthSquared());
    float final = g_falloffFinalDb[s_falloffFinal.getValue()];
    float decibels = 0.0f;
    if (dist >= falloffEnd) {
        decibels = final;
    } else if (dist > falloffStart) {
        switch (s_falloffStyle.getValue()) {
        case 0:
            decibels = (dist - falloffStart) / (falloffEnd - falloffStart) * (final - 0.0f) + 0.0f;
            break;
        case 1:
            decibels = (logf(dist / falloffStart) / logf(falloffEnd / falloffStart)) * final;
            break;
        }
    }
    // NON-MATCHING: the original's clamp is the cror/bso form (see CLAUDE.md, float clamps)
    float att = decibels / -6.0f;
    if (att < 0.01f) {
        att = 0.01f;
    }
    art.art3d.dist = att;
    art.art3d.closingSpeed = 0.0f;
    art.art3d.update = 1;
    positionChanged = 0;
}

// 0x801506D8
void SoundChannel::update()
{
    if (playing) {
        if (!paused) {
            if (!voice->state) {
                playing = 0;
                AXSetVoiceCurrentAddr(voice, startAddr);
                bus->soundStopped();
            } else {
                newArticulator();
                int value = (int)floor((volume + bus->getTotalVolume()) * 655360.0f + 0.5);
                int clamped;
                if (value > -0x3C00000) {
                    clamped = 0;
                    if (clamped > value) {
                        clamped = value;
                    }
                } else {
                    clamped = -0x3C00000;
                }
                attenuation = clamped;
                cents = (int)floor((pitch + bus->getTotalPitch()) * 78643200.0f + 0.5);
                switch (envelopePhase) {
                case 0:
                    if (envelopeLevel == envelopeTarget) {
                        startAttack();
                    }
                    break;
                case 1:
                    if (envelopeLevel == envelopeTarget) {
                        startSustain();
                    }
                    break;
                case 2:
                    break;
                case 3:
                    if (envelopeLevel == envelopeTarget) {
                        AXSetVoiceState(voice, 0);
                        playing = 0;
                        bus->soundStopped();
                    }
                    break;
                }
            }
        }
        if (playing) {
            return;
        }
    }
    if (released) {
        freeVoice();
        s_freeChannels.release(this);
        g_playingCount--;
    }
}

// 0x801508EC
void SoundChannel::play()
{
    ELEM_ASSERT(545, !released);
    if (voiceLost || playing) {
        return;
    }
    InterruptLock lock;
    startFadeIn();
    newArticulator();
    updateVolume();
    updatePitch();
    playing = 1;
    if (!paused) {
        AXSetVoiceState(voice, 1);
        bus->soundStarted();
    }
}

// 0x80150A58
void SoundChannel::startAttack()
{
    int frames = (int)floor(attackTime * 1000.0f / 5.0f + 0.5);
    if (frames < 0) {
        frames = 0;
    }
    int target = (int)floor(sustainLevel * 655360.0f + 0.5);
    if (frames) {
        envelopePhase = 1;
        envelopeLevel = 0;
        envelopeTarget = target;
        envelopeDelta = target / frames;
    } else {
        startSustain();
    }
}

// 0x80150B20
void SoundChannel::fadeOut()
{
    ELEM_ASSERT(602, !released);
    InterruptLock lock;
    if (voiceLost || !playing) {
        return;
    }
    if (paused) {
        playing = 0;
        return;
    }
    int frames = (int)floor(fadeOutTime * 1000.0f / 5.0f + 0.5);
    if (frames < 0) {
        frames = 0;
    }
    if (frames) {
        envelopeTarget = -0x1F40000;
        envelopePhase = 3;
        envelopeDelta = (-0x1F40000 - envelopeLevel) / frames;
    } else {
        AXSetVoiceState(voice, 0);
        playing = 0;
        bus->soundStopped();
    }
}

// 0x80150C58
void SoundChannel::setChannelVolumes(float left, float right)
{
    if (s_mono) {
        setPan(0.0f);
        setVolume((left + right) * 0.5f);
    } else {
        float ratio = powf(10.0f, left - right);
        float pan = (1.0f - ratio) / (ratio + 1.0f);
        float gain = fastSqrt((1.0f - pan) * 0.5f);
        float decibels = left - log10f(gain) * 20.0f;
        setPan(pan);
        setVolume(decibels);
    }
}

// 0x80150DA0
// A channel to play one of a sound's channels on, or 0
SoundChannel* acquireChannel(const SoundData* sound, int channel, SoundBus* soundBus, int loop, int is3D)
{
    SoundChannel* result = 0;
    if (!s_freeChannels.empty()) {
        result = s_freeChannels.acquire();
        if (result->init(sound, channel, soundBus, loop, is3D)) {
            InterruptLock lock;
            moveToBack(&s_playingChannels, result);
            g_playingCount++;
        } else {
            result->freeVoice();
            s_freeChannels.release(result);
            result = 0;
        }
    }
    return result;
}

void audioFrame();

// 0x80150EC8
void initSound()
{
    AIInit(0);
    AXInit();
    MIXInit();
    AXARTInit();
    g_silence = allocAram(0x100);
    if (OSGetSoundMode() == 0) {
        s_mono = 1;
    } else {
        s_mono = 0;
    }
    void* buf = memAllocAligned(0x20, 0x100);
    memset(buf, 0, 0x100);
    copyToAramAndWait(g_silence->mAddress, buf, 0x100);
    memFreeAligned(buf);
    AXRegisterCallback(audioFrame);
    MIXSetSoundMode(1);
    AXARTSet3DDistanceScale(1.0f);
    SoundUpdater* task = new SoundUpdater;
    g_soundUpdater = task;
    TaskManager* mgr = task->mManager;
    task->mFrame = mgr->mFrame;
    if (mgr->mRunningPriority < 0) {
        task->linkBefore(mgr->mFrameLists + (task->mFrame & 63));
    } else {
        task->linkBefore(mgr->mPriorityLists + task->mPriority);
    }
}

// 0x80150FEC
int SoundUpdater::canBeReady(StagedObject* obj)
{
    int ready = 1;
    CircularIterator it(0);
    for (it = CircularIterator(s_playingChannels.next); it != CircularIterator(&s_playingChannels); ++it) {
        if (static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->isPlaying()) {
            const SoundData* data = static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->data;
            const char* address = (const char*)data;
            char* start = (char*)obj->mData;
            if (address >= start && address < start + obj->mSize) {
                ready = 0;
                static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->stop();
            }
        }
    }
    return ready;
}

// 0x801510C4
void SoundUpdater::onReady(StagedObject* obj)
{
    CircularIterator it(0);
    for (it = CircularIterator(s_playingChannels.next); it != CircularIterator(&s_playingChannels); ++it) {
        if (static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->isPlaying()) {
            const SoundData* data = static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->data;
            const char* address = (const char*)data;
            char* start = (char*)obj->mData;
            if (address >= start && address < start + obj->mSize) {
                fatalError("sound \"%s\" is still playing but the memory for it is going away.\n",
                            (const char*)&data->mName + data->mName);
            }
        }
    }
}

// 0x8015118C
void SoundUpdater::update()
{
    InterruptLock lock;
    for (CircularIterator it(s_playingChannels.next); it != CircularIterator(&s_playingChannels);) {
        SoundChannel* channel = static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner();
        ++it;
        channel->update();
    }
    g_listenerMoved = 0;
    scheduleNextFrame(this);
}

// The debug display (elem/mud: drawing and fonts)
class Font;

Font* getDefaultFont();
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);
void addRect(float left, float top, float width, float height);
void addLine2D(const float* point0, const float* point1);
void flushImmediate();
extern Vec4 g_whiteF;  // white

// 0x80151240
void drawSoundDebug()
{
    // NON-MATCHING: rewritten from the original's structure
    begin2D(0x21, Size2D(1.0f, 1.0f));
    Font* font = getDefaultFont();
    float width = 200.0f;
    int count = 0;
    if (s_playingChannels.empty()) {
        count = 1;
        width = font->getTextWidth("no active sounds");
    } else {
        for (CircularIterator it(s_playingChannels.next); it != CircularIterator(&s_playingChannels); ++it) {
            const SoundData* data = static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->data;
            const char* bytes = (const char*)data;
            float textWidth = font->getTextWidth((const char*)&data->mName + data->mName);
            if (textWidth > width) {
                width = textWidth;
            }
            count++;
        }
    }
    setImmediateMaterial(Vec4(0.0f, 0.0f, 0.0f, 0.67f), 0, 0.0f, 0, 0);
    float height = (float)((font->mHeight + font->mLineGap + 5) * count);
    addRect(-5.0f, -height, width + 10.0f, height);
    selectFont(font, &g_whiteF);
    Vec start(0.0f, (float)-font->mBaseline, 0.0f);
    TextCursor cursor(font, start);
    if (s_playingChannels.empty()) {
        drawText3D(cursor, "no active sounds");
    } else {
        for (CircularIterator it(s_playingChannels.next); it != CircularIterator(&s_playingChannels); ++it) {
            const SoundData* data = static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner()->data;
            const char* bytes = (const char*)data;
            drawText3D(cursor, (const char*)&data->mName + data->mName);
            newLines(cursor, 1);
            cursor.mLineStart = cursor.mPosition = Vec(cursor.mPosition) - Vec(0.0f, 2.0f, 0.0f);
        }
    }
    setImmediateMaterial(g_whiteF, 0, 0.0f, 0, 0);
    float posY = (float)-font->mHeight;
    float from[2];
    float to[2];
    for (CircularIterator it(s_playingChannels.next); it != CircularIterator(&s_playingChannels); ++it) {
        SoundChannel* channel = static_cast<CircularLink<SoundChannel>*>(it.mNode)->owner();
        float played = (float)(*(const unsigned long*)&channel->voice->currentAddressHi - channel->startAddr) /
                  (float)(channel->endAddr - channel->startAddr);
        from[0] = 0.0f;
        from[1] = posY - 3.0f;
        to[0] = 200.0f;
        to[1] = posY - 3.0f;
        addLine2D(from, to);
        from[0] = 0.0f;
        from[1] = posY;
        to[0] = 0.0f;
        to[1] = posY - 5.0f;
        addLine2D(from, to);
        from[0] = played * 200.0f;
        from[1] = posY;
        to[0] = played * 200.0f;
        to[1] = posY - 5.0f;
        addLine2D(from, to);
        from[1] = posY;
        to[0] = 200.0f;
        to[1] = posY - 5.0f;
        from[0] = 200.0f;
        addLine2D(from, to);
        posY -= (float)(font->mHeight + font->mLineGap + 5);
    }
    flushImmediate();
}

// 0x80151C68
inline void SoundChannel::startFadeIn()
{
    int frames = (int)floor(fadeInTime * 1000.0f / 5.0f + 0.5);
    if (frames < 0) {
        frames = 0;
    }
    if (frames) {
        envelopePhase = 0;
        envelopeLevel = -0x1F40000;
        envelopeDelta = 0x1F40000 / frames;
        envelopeTarget = 0;
    } else {
        startAttack();
    }
}

// 0x80151D08
inline void SoundChannel::startSustain()
{
    int level = (int)floor(sustainLevel * 655360.0f + 0.5);
    envelopeLevel = level;
    envelopeTarget = level;
    envelopePhase = 2;
    envelopeDelta = 0;
}

// 0x80151D74
inline void SoundChannel::stop()
{
    InterruptLock lock;
    if (voiceLost || !playing) {
        return;
    }
    if (paused) {
            playing = 0;
            paused = 0;
        } else {
            AXSetVoiceState(voice, 0);
            playing = 0;
            bus->soundStopped();
        }
}

// 0x80151DFC
inline void SoundChannel::pause()
{
    InterruptLock lock;
    if (!paused) {
        paused = 1;
        if (playing) {
            AXSetVoiceState(voice, 0);
            bus->soundStopped();
        }
    }
}

// 0x80151E68
inline void SoundChannel::resume()
{
    InterruptLock lock;
    if (paused) {
        paused = 0;
        if (playing) {
            unsigned long address = *(const unsigned long*)&voice->currentAddressHi;
            if (address >= startAddr && address <= endAddr) {
                AXSetVoiceState(voice, 1);
            }
            bus->soundStarted();
        }
    }
}

// 0x80151EF0
inline void SoundChannel::setVolume(float decibels)
{
    ELEM_ASSERT(677, !released);
    if (!voiceLost) {
        volume = decibels;
    }
}

// 0x80151F7C
inline void SoundChannel::setPan(float pan)
{
    ELEM_ASSERT(687, !released);
    if (!voiceLost && !spatial && !s_mono) {
        int value = (int)floor(pan * 64.0f + 0.5) + 0x40;
        int clamped;
        if (value > 0) {
            clamped = 0x7F;
            if (clamped > value) {
                clamped = value;
            }
        } else {
            clamped = 0;
        }
        art.pan.pan = clamped;
    }
}

// 0x80152068
inline void SoundChannel::setPitch(float value)
{
    ELEM_ASSERT(759, !released);
    if (!voiceLost) {
        pitch = value;
    }
}

// 0x801520F4
inline void SoundChannel::setPosition(const Vec& pos)
{
    ELEM_ASSERT(769, !released);
    position = pos;
    positionChanged = 1;
}

// 0x8015218C
inline void SoundChannel::setFalloffStart(float distance)
{
    ELEM_ASSERT(777, !released);
    falloffStart = distance;
    positionChanged = 1;
}

// 0x80152214
inline void SoundChannel::setFalloffEnd(float distance)
{
    ELEM_ASSERT(785, !released);
    falloffEnd = distance;
    positionChanged = 1;
}

// 0x8015229C
inline void SoundChannel::release()
{
    ELEM_ASSERT(793, !released);
    released = 1;
}

int isSoundReady();

// 0x80152314
// Plays a sound: a channel, or a stereo pair for a stereo sound
PlayingSound* playSound(const SoundData* sound, SoundBus* soundBus, int loop, int is3D)
{
    if (!isSoundReady()) {
        return 0;
    }
    if (!(is3D || sound->mChannels < 2)) {
        PlayingSound* left = acquireChannel(sound, 0, soundBus, loop, 0);
        PlayingSound* right = acquireChannel(sound, 1, soundBus, loop, 0);
        if (left) {
            if (right) {
                PlayingSound* pair = makeStereoSound(left, right);
                if (!pair) {
                    left->release();
                    right->release();
                }
                return pair;
            }
            left->release();
        }
        if (right) {
            right->release();
        }
        return 0;
    }
    return acquireChannel(sound, 0, soundBus, loop, is3D);
}

// 0x80152458
// AX: every audio frame
void audioFrame()
{
    AXARTServiceSounds();
    MIXUpdateSettings();
    updateMusicVolume();
}

// 0x80152480
int isSoundReady()
{
    return g_soundUpdater != 0;
}

// 0x80152498
// The listener
void setListener(const Vec& position, const Quat& rotation, const Vec& velocity)
{
    g_listenerPosition = position;
    g_listenerMoved = 1;
    g_listenerRotation.mX = rotation.mX;
    g_listenerRotation.mY = rotation.mY;
    g_listenerRotation.mZ = rotation.mZ;
    g_listenerRotation.mW = rotation.mW;
    g_listenerVelocity = velocity;
}

// 0x8015250C
const Vec& getListenerPosition()
{
    return g_listenerPosition;
}

// 0x80152518
const Quat& getListenerRotation()
{
    return g_listenerRotation;
}

// 0x80152524
const Vec& getListenerVelocity()
{
    return g_listenerVelocity;
}

// 0x80152530
void getPlayingCount(int* count)
{
    *count = g_playingCount;
}

// 0x8015253C
SoundUpdater::SoundUpdater() : Task(getTaskManager(), 0x12)
{
    addGlobalStageListener(this);
}

// 0x801525B0
AramBlock* getSilence()
{
    return g_silence;
}

#include "elem/unk_bittables.h"
