#line 2 "c:/ad/jack/src/elem/streamedmusic.cpp"
// The file name is made up (the original's isn't known).
// Streamed music: tracks ('musc' entries of "streams.res") are queued by name, read in pieces
// into a buffer and copied from there into the stream's ring buffer in ARAM
// (elem/mud/gamecube/streaming-lowlevel.cpp), with a fade in and out. A timer task runs the
// update every frame. streaming::queueLength and the streamer's names from the debug text are
// real; the other names are made up.
#include "elem/macros.h"
#include <new>
#include <string>
#include <string.h>
#include <math.h>
void* operator new[](size_t size, const char* file, int line);
#include "elem/bent/circular.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/staged.h"
#include "elem/fixedstring.h"
#include "elem/bent/gamecube/disk.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('m', 'u', 's', 'c'), 2, 8);
ELEM_RESTYPE(FOURCC('m', 'd', 'a', 't'), 2, 0x1000);
ELEM_RESTYPE(FOURCC('i', 'n', 'd', 'x'), 4, 8);

extern "C" long long OSGetTime();
extern "C" int roundUp(int value, int align);
void stringAppendf(std::string& str, const char* fmt, ...);

class SoundBus;
class PackablePoolBase;
struct AXPBADPCM;
#include "game/soundbus.h"  // the sound buses

// A resource file (elem/mud/ResourceFile.cpp)
class ResourceFile {
public:
    virtual ~ResourceFile();
    virtual int getState();  // 0 loading, 1 failed, 2 loaded
    virtual const char* getName();
    virtual char* getData();
    virtual void* getBlock();
    virtual void readStreamed(int offset, void* buf, unsigned long size, void* callback);
    virtual void getUsage(void* out);
    virtual void release();
};

ResourceFile* loadResourceFile(const char* name, unsigned long flags, int wait, PackablePoolBase* pool);

// An entry of a resource file's index
struct IndexEntry {
    /* 0x00 */ int mName;  // self-relative
    /* 0x04 */ unsigned long mType;
    /* 0x08 */ int mData;  // self-relative
};

// elem/curves.cpp: finds a name in a resource file's index
struct ResourceIndex;
void* findIndexEntry(const ResourceIndex* index, const char* name);

// The low-level stream (elem/mud/gamecube/streaming-lowlevel.cpp)
int openMusicStream(int a, int b, unsigned long rate, const AXPBADPCM* adpcm);
void setMusicVolume(float left, float right);
int getMusicState();
int getMusicPositions(unsigned long* play, unsigned long* end);
int acquireStreamVoices();
void startMusicVoices();
void resetStreamChannels();
unsigned long getMusicBufferSize();  // the ring buffer's size
void stopMusicVoices();
void closeMusicStream();
int uploadMusic(void* pos, void* src, unsigned long size);  // copies to ARAM
int uploadSilence(void* pos, unsigned long size);
int pollUpload();  // whether the copy is done

// A stopwatch (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { mStart = OSGetTime(); }
    float elapsed();  // seconds since it was started

    /* 0x00 */ long long mStart;
};

// A track's sample format (the ADPCM parameters)
struct TrackFormat {
    /* 0x00 */ char unk0[0x5C];
};

// A 'musc' entry
struct TrackHeader {
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short unk2;
    /* 0x04 */ unsigned long sampleRate;
    /* 0x08 */ int size;
    /* 0x0C */ int offset;  // in the file
    /* 0x10 */ TrackFormat format;
};

// A queued track
struct StreamTrack : public CircularNode {
    /* 0x000 CircularNode */
    /* 0x008 */ FixedString<0x104> name;
    /* 0x10C */ TrackHeader* header;
    /* 0x110 */ int skipped;  // stopped before it was read
    /* 0x114 */ int stopped;
    /* 0x118 */ int play;  // fade it in once it is buffered
    /* 0x11C */ int endPos;  // where it ends in the ring buffer, or -1
};

// Runs the update every frame
class StreamUpdater : public Task {
public:
    // 0x80146E6C: the implicit destructor

    StreamUpdater();
    virtual void update();
};

// 0x80146E8C
StreamUpdater::StreamUpdater() : Task(getTaskManager(), 0x14) {}

// The streamer. The debug text (getStreamingInfo) names openFile, fade and readyToPlay; the other
// names are made up in the same style.
class Streamer {
public:
    // 0x80146B78: the implicit destructor

    Streamer() : trackPool(16)
    {
        bus = getSoundBus(2);
        rightVolume = 0.0f;
        suspended = 0;
        file = 0;
        playing = 0;
        trackCount = 0;
        openFile = 0;
        readOffset = 0;
        readLeft = 0;
        readPending = 0;
        bufferedBytes = 0;
        copiedBytes = 0;
        readyToPlay = 0;
        unk50 = 0;
        sampleRate = 0;
        fmtCompat = 0;
        uploadPending = 0;
        stopPending = 0;
        uploadSize = 0;
        bufSize = 0;
        lastPlay = 0;
        play = 0;
        end = 0;
        cleared = 0;
        fadeInTime = 0.0f;
        fade = 0.0f;
        fadeTarget = 0.0f;
        fadeTime = 0.0f;
        leftLevel = 0.0f;
        rightLevel = 0.0f;
        leftVolume = 0.0f;
    }

    /* 0x000 */ SoundBus* bus;
    /* 0x004 */ ResourceFile* file;  // "streams.res"
    /* 0x008 */ CircularPool<StreamTrack> trackPool;
    /* 0x018 */ int playing;  // new tracks fade in once buffered
    /* 0x01C */ int trackCount;  // in use
    /* 0x020 */ ListHead queued;
    /* 0x028 */ StreamTrack* openFile;  // real (debug text): the one being read
    /* 0x02C */ int readOffset;
    /* 0x030 */ int readLeft;
    /* 0x034 */ int readPending;
    /* 0x038 */ int bufferedBytes;  // in the read buffer
    /* 0x03C */ int copiedBytes;  // of those, copied to ARAM
    /* 0x040 */ int readyToPlay;  // real (debug text)
    /* 0x044 */ ListHead buffered;  // the tracks in the ring buffer
    /* 0x04C */ int mStreamFormat;  // the open track's header fields
    /* 0x050 */ int unk50;
    /* 0x054 */ unsigned long sampleRate;
    /* 0x058 */ TrackFormat format;
    /* 0x0B4 */ int fmtCompat;  // the read track's format is the stream's (debug text)
    /* 0x0B8 */ int uploadPending;  // a copy to ARAM
    /* 0x0BC */ int stopPending;  // the read track stopped during a copy
    /* 0x0C0 */ int uploadSize;
    /* 0x0C4 */ unsigned long bufSize;  // the ring buffer's (debug text)
    /* 0x0C8 */ int lastPlay;  // the play position last frame
    /* 0x0CC */ int play;  // ring buffer positions (debug text): played up to here
    /* 0x0D0 */ int end;  // written up to here
    /* 0x0D4 */ int cleared;  // cleared up to here
    /* 0x0D8 */ float fadeInTime;
    /* 0x0DC */ float fade;  // real (debug text)
    /* 0x0E0 */ float fadeTarget;
    /* 0x0E4 */ float fadeTime;
    /* 0x0E8 */ Stopwatch fadeClock;
    /* 0x0F0 */ int suspended;  // the voices are stopped
    /* 0x0F4 */ float leftLevel;  // added to the bus volume (dB)
    /* 0x0F8 */ float rightLevel;
    /* 0x0FC */ float leftVolume;  // last set
    /* 0x100 */ float rightVolume;
    /* 0x104 */ StreamUpdater updater;
};

class StreamReadCallback;
extern StreamReadCallback s_readCallback;

// The streamed reads' callback
class StreamReadCallback : public DiskCallback {
public:
    virtual void onDone(int result);
};

Streamer s_streamer;
char s_readBuffer[0x10000] __attribute__((aligned(32)));
StreamReadCallback s_readCallback;

// Takes the first one off a list
static inline StreamTrack* popFront(CircularNode* list)
{
    CircularNode* const node = list->next;
    if (node->empty()) {
        return 0;
    }
    unlinkNode(node);
    return static_cast<StreamTrack*>(node);
}

// Whether value is in (lo, hi] on the ring
static inline bool inRingRange(int low, int high, int value)
{
    const int between = (low < value) != (high < value);
    if (high < low) {
        return !between;
    }
    return between;
}

// value mod size, for a negative value too
static inline int ringMod(int value, unsigned long size)
{
    if (value < 0) {
        unsigned long back = value + 1;
        unsigned long rest = (size - back) % size + 1;
        return size - rest;
    }

    return (unsigned long)value % size;
}

// The smaller of two counts (an inline: the original keeps a second, redundant branch on the
// same compare in uploadBuffered)
static inline int minCount(int count, int limit)
{
    if (count > limit) {
        count = limit;
    }
    return count;
}

static inline float clampValue(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x80145348
void openNextTrack()
{
    // NON-MATCHING: 10 of 109 instructions differ (ours has 1 more), starting before the call to
    // unlinkNode.
    if (s_streamer.openFile) {
        return;
    }
    if (!s_streamer.readyToPlay && !s_streamer.queued.empty()) {
        while (static_cast<StreamTrack*>(s_streamer.queued.next)->stopped) {
            StreamTrack* track = popFront(&s_streamer.queued);
            if (s_streamer.buffered.empty()) {
                s_streamer.trackPool.release(track);
                s_streamer.trackCount--;
            } else {
                track->skipped = 1;
                moveToBack(&s_streamer.buffered, track);
            }
            if (s_streamer.queued.empty()) {
                break;
            }
        }
    }
    if (!s_streamer.queued.empty()) {
        StreamTrack* track = popFront(&s_streamer.queued);
        s_streamer.openFile = track;
        s_streamer.readOffset = track->header->offset;
        s_streamer.readLeft = track->header->size;
        if (s_streamer.bufSize) {
            TrackHeader* header = track->header;
            if (header->unk0 == s_streamer.mStreamFormat && header->unk2 == s_streamer.unk50 && header->sampleRate == s_streamer.sampleRate && memcmp(&header->format, &s_streamer.format, sizeof(TrackFormat)) == 0) {
                s_streamer.fmtCompat = 1;
            } else {
                s_streamer.fmtCompat = 0;
            }
        }
    }
}

// 0x801454F8
void startRead()
{
    if (!s_streamer.openFile || s_streamer.readPending) {
        return;
    }
    if (s_streamer.copiedBytes < s_streamer.bufferedBytes || !s_streamer.readLeft) {
        return;
    }
    int size = roundUp(s_streamer.readLeft, 0x800);
    if (size > 0x10000) {
        size = 0x10000;
    }
    s_streamer.file->readStreamed(s_streamer.readOffset, s_readBuffer, size, &s_readCallback);
    s_streamer.readPending = 1;
}

// 0x801455AC
void applyMusicVolume()
{
    float base = s_streamer.bus->getTotalVolume();
    float decibels;
    if (s_streamer.fade != 0.0f) {
        decibels = log10f(s_streamer.fade) * 20.0f + base;
    } else {
        decibels = base + -100.0f;
    }
    float left = clampValue(s_streamer.leftLevel + decibels, -100.0f, 0.0f);
    float right = clampValue(s_streamer.rightLevel + decibels, -100.0f, 0.0f);
    if (left != s_streamer.leftVolume || right != s_streamer.rightVolume) {
        setMusicVolume(left, right);
        s_streamer.leftVolume = left;
        s_streamer.rightVolume = right;
    }
}

// 0x801456D8
void openStream()
{
    if (!s_streamer.bufSize && s_streamer.openFile) {
        TrackHeader* trackHeader = s_streamer.openFile->header;
        if (!openMusicStream(trackHeader->unk0, trackHeader->unk2, trackHeader->sampleRate, (const AXPBADPCM*)&trackHeader->format)) {
            StreamTrack* track = s_streamer.openFile;
            s_streamer.openFile = 0;
            s_streamer.bufferedBytes = 0;
            s_streamer.copiedBytes = 0;
            s_streamer.readLeft = 0;
            s_streamer.trackPool.release(track);
            s_streamer.trackCount--;
        } else {
            s_streamer.bufSize = getMusicBufferSize();
            s_streamer.lastPlay = 0;
            s_streamer.play = 0;
            s_streamer.end = 0;
            s_streamer.cleared = 0;
            s_streamer.mStreamFormat = s_streamer.openFile->header->unk0;
            s_streamer.unk50 = s_streamer.openFile->header->unk2;
            s_streamer.sampleRate = s_streamer.openFile->header->sampleRate;
            s_streamer.format = s_streamer.openFile->header->format;
            s_streamer.fmtCompat = 1;
            s_streamer.openFile->endPos = -1;
            moveToBack(&s_streamer.buffered, s_streamer.openFile);
        }
    }
}

// 0x80145848
void getVoiceState(int* active, int* busy)
{
    // NON-MATCHING: the original reads the list head's next through the symbol in the loop
    // (`lwz r4, s_streamer+0x44@l(r27)`, the high parts hoisted); ours through the base register
    // (as in elem/materials.cpp's deleteTextureObjects)
    switch (getMusicState()) {
    case 0:
    case 1:
        *active = 0;
        *busy = 0;
        break;
    case 3:
        if (!s_streamer.buffered.empty()) {
            do {
                if (static_cast<StreamTrack*>(s_streamer.buffered.next)->endPos == -1) {
                    break;
                }
                s_streamer.trackPool.release(static_cast<StreamTrack*>(s_streamer.buffered.next));
                s_streamer.trackCount--;
            } while (!s_streamer.buffered.empty());
        }
        s_streamer.play = 0;

        s_streamer.end = 0;
        s_streamer.cleared = 0;
        if (acquireStreamVoices()) {
            *active = 0;
            *busy = 0;
        } else {
            *active = 0;
            *busy = 1;
        }
        break;
    case 2:
        *active = 1;
        *busy = 0;
        break;
    }
}

// 0x8014594C
void updatePlayPosition()
{
    // NON-MATCHING: 19 of 67 instructions differ (ours has 4 fewer).
    unsigned long play;
    unsigned long end;
    if (getMusicPositions(&play, &end)) {
        int old = s_streamer.play;
        s_streamer.play = play;
        s_streamer.lastPlay = old;
        if (inRingRange(old, end, s_streamer.end)) {
            s_streamer.end = end;
        }
        if (inRingRange(s_streamer.lastPlay, end, s_streamer.cleared)) {
            s_streamer.cleared = end;
        }
    }
}

// 0x80145A58
void releasePlayedTracks()
{
    // NON-MATCHING: 15 of 95 instructions differ (ours has 1 fewer), starting before the call to
    // moveToBack.
    if (!s_streamer.readyToPlay && s_streamer.openFile && s_streamer.openFile->stopped) {
        if (s_streamer.readPending) {
            return;
        }
        if (s_streamer.openFile->empty()) {
            moveToBack(&s_streamer.buffered, s_streamer.openFile);
        }
        if (s_streamer.uploadPending) {
            s_streamer.stopPending = 1;
        } else {
            s_streamer.openFile = 0;
            s_streamer.bufferedBytes = 0;
            s_streamer.copiedBytes = 0;
            s_streamer.readLeft = 0;
            s_streamer.stopPending = 0;
        }
    }
    while (!s_streamer.buffered.empty()) {
        StreamTrack* track = static_cast<StreamTrack*>(s_streamer.buffered.next);
        if (track == s_streamer.openFile) {
            break;
        }

        int end = track->endPos;
        if (!track->skipped && (!track->stopped || s_streamer.readyToPlay)) {
            if (end == -1) {
                return;
            }
            if (!inRingRange(s_streamer.lastPlay, s_streamer.play, end)) {
                return;
            }
        }
        s_streamer.trackPool.release(track);
        s_streamer.trackCount--;
    }
}

// 0x80145BD4
void finishUpload()
{
    // NON-MATCHING: the original has `cmpwi r0, 0x0` where ours has `xori r0, r0, 0x1`; the
    // original has an extra `li r0, 0x1`.
    if (!s_streamer.uploadPending) {
        return;
    }
    if (!pollUpload()) {
        return;
    }
    s_streamer.uploadPending = 0;
    if (!s_streamer.uploadSize) {
        return;
    }
    s_streamer.copiedBytes += s_streamer.uploadSize;
    int newEnd = ringMod(s_streamer.end + s_streamer.uploadSize, s_streamer.bufSize);
    if (inRingRange(s_streamer.end - 1, newEnd, s_streamer.cleared)) {
        s_streamer.cleared = newEnd;
    }
    s_streamer.end = newEnd;
}

// 0x80145CE0
void uploadBuffered()
{
    if (s_streamer.readPending || s_streamer.uploadPending || s_streamer.stopPending) {
        return;
    }
    int count = s_streamer.bufferedBytes - s_streamer.copiedBytes;
    if (count == 0) {
        if (s_streamer.openFile && !s_streamer.readLeft) {
            s_streamer.openFile->endPos = s_streamer.end;
            s_streamer.openFile = 0;
            s_streamer.bufferedBytes = 0;
            s_streamer.copiedBytes = 0;
            s_streamer.readLeft = 0;
        }
    } else if (s_streamer.fmtCompat) {
        int free = ringMod(s_streamer.play - s_streamer.end - 1, s_streamer.bufSize) - 0xFFF;
        if (free > 0) {
            int used = ringMod(s_streamer.end - s_streamer.play, s_streamer.bufSize);
            int size = minCount(count, free);
            if (count <= free || used < 0x2000 || size > 0x1FFF) {
                if (s_streamer.openFile->empty()) {
                    s_streamer.openFile->endPos = -1;
                    moveToBack(&s_streamer.buffered, s_streamer.openFile);
                }
                int written = uploadMusic((void*)s_streamer.end, &s_readBuffer[s_streamer.copiedBytes], size);
                if (written < 1) {
                    s_streamer.bufferedBytes = 0;
                    s_streamer.copiedBytes = 0;
                    s_streamer.readLeft = 0;
                } else {
                    s_streamer.uploadPending = 1;
                    s_streamer.uploadSize = written;
                }
            }
        }
    }
}

// 0x80145EA4
void clearAhead()
{
    if (s_streamer.uploadPending) {
        return;
    }
    if (ringMod(s_streamer.cleared - s_streamer.play, s_streamer.bufSize) < 0x2000) {
        int size = ringMod(s_streamer.play - s_streamer.cleared - 1, s_streamer.bufSize) - 0xFFF;
        int written = uploadSilence((void*)s_streamer.cleared, size);
        if (written > 0) {
            s_streamer.uploadPending = 1;
            s_streamer.uploadSize = 0;
            s_streamer.cleared = ringMod(s_streamer.cleared + written, s_streamer.bufSize);
        }
    }
}

// 0x80145FDC
void updateMusicFade()
{
    if (s_streamer.fade != s_streamer.fadeTarget) {
        float step = copysignf(s_streamer.fadeTime != 0.0f ? s_streamer.fadeClock.elapsed() / s_streamer.fadeTime : 1.0f, s_streamer.fadeTarget - s_streamer.fade);
        s_streamer.fadeClock.mStart = OSGetTime();
        s_streamer.fade = clampValue(s_streamer.fade + step, 0.0f, 1.0f);
    }
}

// 0x801460B0
void checkFadedOut()
{
    if (s_streamer.fadeTarget != 0.0f) {
        return;
    }
    if (s_streamer.fade == 0.0f) {
        s_streamer.readyToPlay = 0;
        return;
    }
    StreamTrack* track;
    if (!s_streamer.buffered.empty()) {
        track = static_cast<StreamTrack*>(s_streamer.buffered.next);
    } else if (s_streamer.openFile) {
        track = s_streamer.openFile;
    } else if (!s_streamer.queued.empty()) {
        track = static_cast<StreamTrack*>(s_streamer.queued.next);
    } else {
        track = 0;
    }
    if (track && track->stopped) {
        return;
    }
    s_streamer.readyToPlay = 0;
    s_streamer.fade = 0.0f;
}

// 0x80146154
void updateStreaming()
{
    openNextTrack();
    startRead();
    openStream();
    int active = 0;
    int busy = 0;
    getVoiceState(&active, &busy);
    if (active) {
        updatePlayPosition();
    }
    releasePlayedTracks();
    finishUpload();
    if (!busy) {
        uploadBuffered();
    }
    if (!s_streamer.readyToPlay && !s_streamer.buffered.empty() && !static_cast<StreamTrack*>(s_streamer.buffered.next)->stopped &&
        static_cast<StreamTrack*>(s_streamer.buffered.next)->play) {
        s_streamer.fadeTime = s_streamer.fadeInTime;
        s_streamer.fadeClock.mStart = OSGetTime();
        s_streamer.readyToPlay = 1;
        s_streamer.fadeTarget = 1.0f;
    }
    if (active) {
        clearAhead();
        updateMusicFade();
        applyMusicVolume();
        if (s_streamer.buffered.empty() || s_streamer.suspended) {
            stopMusicVoices();
        }
    } else {
        if (s_streamer.readyToPlay) {
            if (!s_streamer.bufSize) {
                goto end;
            }
            if (s_streamer.end != s_streamer.play && !s_streamer.buffered.empty() && !s_streamer.suspended) {
                clearAhead();
                applyMusicVolume();
                startMusicVoices();
            }
        }
        if (s_streamer.bufSize && s_streamer.buffered.empty()) {
            closeMusicStream();
            s_streamer.bufSize = 0;
        }
    }
end:
    checkFadedOut();
}

// 0x801462F4
void initStreaming()
{
    s_streamer.file = loadResourceFile("streams.res", 2, 1, 0);
    if (s_streamer.file->getState() != 2) {
        s_streamer.file->release();
        s_streamer.file = 0;
    } else {
        resetStreamChannels();
        s_streamer.updater.start();
    }
}

// 0x801463C0
int startStream(const char* name)
{
    // NON-MATCHING: 21 of 74 instructions differ, starting before the call to findIndexEntry.
    if (!s_streamer.file) {
        return 0;
    }
    char* dir = s_streamer.file->getData();
    if (!dir) {
        return 0;
    }
    IndexEntry* entry = (IndexEntry*)findIndexEntry((const ResourceIndex*)dir, name);
    if (!entry || entry->mType != FOURCC('m', 'u', 's', 'c') || s_streamer.trackPool.empty()) {
        return 0;
    }
    StreamTrack* track = s_streamer.trackPool.acquire();
    track->name = name;
    track->stopped = 0;
    int* data = &entry->mData;
    track->header = (TrackHeader*)((char*)data + *data);
    track->skipped = 0;
    track->play = s_streamer.playing;
    moveToBack(&s_streamer.queued, track);
    s_streamer.trackCount++;
    return 1;
}

// 0x801464E8
void playMusic(float fadeIn)
{
    s_streamer.fadeInTime = fadeIn;
    s_streamer.playing = 1;
    ListIterator it;
    for (it = s_streamer.queued.begin(); it != s_streamer.queued.end(); ++it) {
        static_cast<StreamTrack&>(*it).play = 1;
    }
    if (s_streamer.openFile && !s_streamer.openFile->stopped) {
        s_streamer.openFile->play = 1;
    }
    for (it = s_streamer.buffered.begin(); it != s_streamer.buffered.end(); ++it) {
        static_cast<StreamTrack&>(*it).play = 1;
    }
}

// 0x801465C0
void stopMusic(float fadeOut)
{
    s_streamer.playing = 0;
    s_streamer.fadeTime = fadeOut;
    if (s_streamer.fadeTarget != 0.0f) {
        s_streamer.fadeClock.mStart = OSGetTime();
        s_streamer.fadeTarget = 0.0f;
    }
    ListIterator it;
    for (it = s_streamer.queued.begin(); it != s_streamer.queued.end(); ++it) {
        static_cast<StreamTrack&>(*it).stopped = 1;
    }
    if (s_streamer.openFile) {
        s_streamer.openFile->stopped = 1;
    }
    for (it = s_streamer.buffered.begin(); it != s_streamer.buffered.end(); ++it) {
        static_cast<StreamTrack&>(*it).stopped = 1;
    }
}

// 0x801466D0
std::string getStreamingInfo()
{
    int pending = 0;
    ListIterator it;
    for (it = s_streamer.queued.begin(); it != s_streamer.queued.end(); ++it) {
        pending++;
    }
    int buffered = 0;
    for (it = s_streamer.buffered.begin(); it != s_streamer.buffered.end(); ++it) {
        buffered++;
    }
    std::string str;
    stringAppendf(str, "pending=%d, s.openFile%s0, fmtCompat=%s, buffered=%d\n", pending, s_streamer.openFile ? "!=" : "==",
                s_streamer.fmtCompat ? "true" : "false", buffered);
    stringAppendf(str, "s.fade=%.2f, s.readyToPlay=%s\n", s_streamer.fade, s_streamer.readyToPlay ? "true" : "false");
    stringAppendf(str, "bufsize=0x%08x, play=0x%08x, end=0x%08x, cleared=0x%08x", s_streamer.bufSize, s_streamer.play, s_streamer.end,
                s_streamer.cleared);
    return str;
}

// 0x80146ED8
void StreamReadCallback::onDone(int result)
{
    if (result < 1) {
        s_streamer.readLeft = 0;
        s_streamer.copiedBytes = 0;
        s_streamer.bufferedBytes = 0;
    } else {
        int left = s_streamer.readLeft;
        int size = left;
        if (size > result) {
            size = result;
        }
        s_streamer.readLeft = left - size;
        s_streamer.readOffset += size;
        s_streamer.copiedBytes = 0;
        s_streamer.bufferedBytes = size;
    }
    s_streamer.readPending = 0;
}

// 0x80146F48
void setMusicBus(SoundBus* bus)
{
    s_streamer.bus = bus;
}

// 0x80146F54
void setMusicBalance(float left, float right)
{
    s_streamer.leftLevel = left;
    s_streamer.rightLevel = right;
}

// 0x80146F68
int isMusicPlaying()
{
    return s_streamer.playing;
}

// 0x80146F74
void suspendMusic()
{
    s_streamer.suspended = 1;
}

// 0x80146F84
void resumeMusic()
{
    s_streamer.suspended = 0;
}

// 0x80146F94
int isMusicSuspended()
{
    return s_streamer.suspended;
}

namespace streaming {
// 0x80146FA0
int queueLength()  // real (an assert in jackmain/dynmusic.cpp)
{
    return s_streamer.trackCount;
}
}

// 0x80146FAC
void StreamUpdater::update()
{
    updateStreaming();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x80147010
// This file's copy of the round-up (calls go to elem/mud/ResourceFile.cpp's roundUp)
extern "C" int fn_80147010(int value, int align)
{
    return (value + align - 1) & -align;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
