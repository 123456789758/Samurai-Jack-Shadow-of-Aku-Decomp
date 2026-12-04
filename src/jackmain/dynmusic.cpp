#line 2 "c:/ad/jack/src/jackmain/dynmusic.cpp"
// The dynamic music: each level has adventure, conflict and special tracks (from the levelMusic
// table), and a state machine fades between them as the player gets into and out of combat. The
// m_ names are from asserts; all other names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <vector>
#include <map>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/mud/sharedvar.h"
#include "elem/twig/restype.h"
#include "jackmain/dynmusic.h"
#include "jackmain/options.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);

static inline int varAsInt(SharedVarHandle& v) { return (int)v.get(); }
int randomInt(int lo, int hi);  // a random number
void startStream(const char* name);  // plays a music stream (elem/streamedmusic.cpp)
void playMusic(float t);  // fades it in
void stopMusic(float t);  // fades it out
namespace streaming {
int queueLength();
}
inline void formatText80(char* buf, const char* fmt, ...);

int g_maxTracks = 10;  // how many tracks of each kind a level can have
int lbl_803BE65C = 0;
int lbl_803BE660 = 0;
int lbl_803BE664 = 0;
SharedVarHandle g_specialMusic("special_music", 0.0f);
SharedVarHandle g_musicLevel("music_level", 1.0f);
SharedVarHandle g_enableConflictInterrupt("enable_conflict_interrupt", 0.0f);

// 0x8006CB38
void DynamicMusic::startLevelMusic(const char* level)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 78 of 484 instructions differ
    // (ours has 1 more), starting before the call to __14Class_800FBE84PCc.
    ConfigTable table("levelMusic");
    m_state = 3;
    g_specialMusic.set(0.0f);
    m_combatFrames = table.getInt("combatDecayTime", 300);
    m_conflictFadeOut = table.getFloat("conflictFadeOutTime", 3.0f);
    m_adventureFadeIn = table.getFloat("adventureFadeInTime", 2.5f);
    m_fadeOut = table.getFloat("adventureFadeInTime", 0.5f);
    m_framesSinceCombat = m_combatFrames + 1;
    m_trackFrames = 100000;
    m_trackNum = 0;
    if (!table.descend(level)) {
        m_state = 1;
        return;
    }
    m_levelData.adventureTracks.clear();
    m_levelData.conflictTracks.clear();
    m_levelData.specialTracks.clear();
    for (int i = 0; i < g_maxTracks; i++) {
        TrackName key;
        formatText80(key.mText, "adventure_%d", i);
        const char* found = table.getString(key.mText, 0);
        if (found) {
            m_levelData.adventureTracks.push_back(TrackName(found));
        }
        TrackName combat;
        formatText80(combat.mText, "conflict_%d", i);
        found = table.getString(combat.mText, 0);
        if (found) {
            m_levelData.conflictTracks.push_back(TrackName(found));
        }
        TrackName peace;
        formatText80(peace.mText, "special_%d", i);
        found = table.getString(peace.mText, 0);
        if (found) {
            m_levelData.specialTracks[i] = TrackName(found);
        }
    }
}

// 0x8006D2C4
int DynamicMusic::targetState()
{
    if (m_paused) {
        return 11;
    }
    if (g_options.mMusicVolume < 0.1f) {
        return 0;
    }
    if (m_framesSinceCombat < m_combatFrames && g_enableConflictInterrupt.get() != 0.0f) {
        return 6;
    }
    if (varAsInt(g_musicLevel) == 2) {
        return 6;
    }
    if (varAsInt(g_specialMusic) != 0) {
        return 8;
    }
    if (varAsInt(g_musicLevel) == 1) {
        return 3;
    }
    return 2;
}

// 0x8006D3A4
void DynamicMusic::pickTrack(int state)
{
    switch (state) {
    case 11:
        m_trackNum = 0;
        m_track.playTrack("music/levels/menu/pause_menu");
        break;
    case 0:
    case 1:
    case 2:
    case 7:
        return;
    case 5: {
        unsigned long count = m_levelData.adventureTracks.size();
        if (count) {
            if ((unsigned long)m_trackNum >= count) {
                m_trackNum = 0;
            }
            if (state != m_state) {
                m_trackNum = randomInt(0, m_levelData.adventureTracks.size());
            }
            ELEM_ASSERT(184, m_trackNum>=0 && m_trackNum< m_levelData.adventureTracks.size());
            m_track = m_levelData.adventureTracks[m_trackNum];
        } else {
            m_trackNum = 0;
            m_track.playTrack("");
        }
        break;
    }
    case 3:
        if (m_trackNum < 0 || ((unsigned long)m_trackNum) >= m_levelData.adventureTracks.size()) {
            m_trackNum = 0;
            m_track.playTrack("");
        }
        if (m_levelData.adventureTracks.size()) {
            if (m_state != 3 && m_state != 5) {
                m_trackNum = randomInt(0, m_levelData.adventureTracks.size());
            }
            ELEM_ASSERT(208, m_trackNum>=0 && m_trackNum< m_levelData.adventureTracks.size());
            m_track = m_levelData.adventureTracks[m_trackNum];
        } else {
            m_trackNum = 0;
            m_track.playTrack("");
        }
        break;
    case 6: {
        unsigned long count = m_levelData.conflictTracks.size();
        if (count) {
            if ((unsigned long)m_trackNum >= count) {
                m_trackNum = 0;
            }
            if (state != m_state) {
                m_trackNum = randomInt(0, m_levelData.conflictTracks.size());
            }
            ELEM_ASSERT(225, m_trackNum>=0 && m_trackNum< m_levelData.conflictTracks.size());
            m_track = m_levelData.conflictTracks[m_trackNum];
        } else {
            m_trackNum = 0;
            m_track.playTrack("");
        }
        break;
    }
    case 8:
        m_trackNum = varAsInt(g_specialMusic);
        m_track = m_levelData.specialTracks[m_trackNum];
        break;
    default:
        ELEM_ASSERT(243, !"picking music fell through switch");
        break;
    }
}

// 0x8006D9DC
void DynamicMusic::update()
{
    m_framesSinceCombat++;
    m_trackFrames++;
    if (m_state != 2 && m_state != 0) {
        playMusic(0.0f);
    } else {
        stopMusic(0.25f);
    }
    int state = m_state;
    switch (m_state) {
    case 11:
        state = targetState();
        if (state != 11) {
            stopMusic(0.0f);
            m_state = state;
            return;
        }
        pickTrack(11);
        if (streaming::queueLength()) {
            return;
        }
        startStream(m_track.mText);
        m_trackFrames = 0;
        return;
    case 0:
        state = targetState();
        if (!state) {
            return;
        }
        pickTrack(state);
        startStream(m_track.mText);
        m_trackFrames = 0;
        m_state = state;
        return;
    case 1:
        return;
    case 2:
        ELEM_ASSERT(306, !streaming::queueLength());
        state = targetState();
        if (state == 2) {
            return;
        }
        pickTrack(state);
        startStream(m_track.mText);
        m_state = state;
        m_trackFrames = 0;
        return;
    case 3:
        state = targetState();
        if (state == 3) {
            pickTrack(3);
            startStream(m_track.mText);
            m_trackFrames = 0;
            return;
        }
        if (state == 2 || state == 0) {
            stopMusic(0.0f);
        } else {
            stopMusic(m_fadeOut);
        }
        m_state = 4;
        return;
    case 4:
        if (streaming::queueLength()) {
            return;
        }
        state = targetState();
        switch (state) {
        case 0:
        case 2:
            m_state = state;
            return;
        case 3:
        case 6:
        case 8:
        case 11:
            pickTrack(state);
            startStream(m_track.mText);
            m_state = state;
            m_trackFrames = 0;
            return;
        default:
            ELEM_ASSERT(360, !"fell through adventure fade out state machine");
            return;
        }
    case 6:
        state = targetState();
        if (state != 6) {
            if (state == 2 || state == 0) {
                stopMusic(0.0f);
            } else {
                stopMusic(m_conflictFadeOut);
            }
            m_state = 7;
            return;
        }
        if (streaming::queueLength()) {
            return;
        }
        startStream(m_track.mText);
        m_trackFrames = 0;
        return;
    case 7:
        if (streaming::queueLength()) {
            return;
        }
        state = targetState();
        pickTrack(state);
        startStream(m_track.mText);
        m_trackFrames = 0;
        m_state = state;
        return;
    case 8:
        state = targetState();
        if (state == 8) {
            return;
        }
        if (state == 2 || state == 0) {
            stopMusic(0.0f);
        } else {
            stopMusic(m_fadeOut);
        }
        m_state = 10;
        return;
    case 10:
        state = targetState();
        switch (state) {
        case 3:
        case 6:
        case 8:
        case 11:
            pickTrack(6);
            startStream(m_track.mText);
            m_state = state;
            m_trackFrames = 0;
            break;
        }
        return;
    default:
        ELEM_ASSERT(439, !"fell through Dynamic state machine");
        return;
    }
}

// 0x8006E99C
void DynamicMusic::forceAdventure()
{
    m_state = 3;
    m_framesSinceCombat = m_combatFrames + 1;
}

inline void formatText80(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x50, fmt, args);
    va_end(args);
    buf[0x4F] = 0;
}

// 0x8006EA68
bool DynamicMusic::inCombat()
{
    return m_framesSinceCombat < m_combatFrames;
}

// 0x8006EA80
void DynamicMusic::restartTrack()
{
    startStream(m_track.mText);
    m_trackFrames = 0;
}

// 0x8006EAB8
void DynamicMusic::combatStarted()
{
    m_framesSinceCombat = 0;
}

// 0x8006EAC4
DynamicMusic::DynamicMusic() : m_paused(0)
{
}

// 0x8006EB04
// An empty function nothing calls (the original has it here, global)
extern "C" void fn_8006EB04()
{
}

#include "elem/unk_static88.h"
