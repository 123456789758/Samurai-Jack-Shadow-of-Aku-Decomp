#ifndef JACKMAIN_DYNMUSIC_H
#define JACKMAIN_DYNMUSIC_H
// The file name is made up (the original's isn't known).
// The dynamic music (jackmain/dynmusic.cpp; jackmain/game.cpp has the instance). The m_ names are
// from asserts; all other names are placeholders (see CLAUDE.md).
#include <vector>
#include <map>
#include "elem/bent/scratch.h"

// A track's name
struct TrackName {
    void fn_8006CB38_inline(const char* s)
    {
        if (s) {
            strlcpy(unk0, s, 0x50);
        } else {
            unk0[0] = 0;
        }
    }
    TrackName() { unk0[0] = 0; }
    TrackName(const char* s) { fn_8006CB38_inline(s); }
    TrackName(const TrackName& o) { fn_8006CB38_inline(o.unk0); }

    /* 0x00 */ char unk0[0x50];
};

// A level's music
struct LevelMusic {
    // 0x80083A94: the implicit destructor
    // 0x8006EB8C: the implicit constructor
    /* 0x00 */ TrackName unk0;
    /* 0x50 */ std::vector<TrackName> adventureTracks;
    /* 0x60 */ std::vector<TrackName> conflictTracks;
    /* 0x70 */ std::map<int, TrackName> specialTracks;  // by number
};

// The states: 0 none, 1 no music, 2 quiet, 3 adventure, 4 adventure fading out, 5 adventure (a
// new track), 6 conflict, 7 conflict fading out, 8 special, 10 special fading out, 11 paused
class DynamicMusic {
public:
    DynamicMusic();
    void fn_8006CB38(const char* level);  // loads a level's music
    int targetState();  // the state it should be in
    void pickTrack(int state);  // picks a track for a state
    void update();
    void forceAdventure();
    bool inCombat();
    void restartTrack();
    void combatStarted();

    /* 0x00 */ int m_combatFrames;    // how long combat lasts, in frames
    /* 0x04 */ float m_conflictFadeOut;  // how long the conflict music fades out
    /* 0x08 */ float m_adventureFadeIn;  // how long the adventure music fades in
    /* 0x0C */ float m_fadeOut;  // how long it fades out
    /* 0x10 */ int m_paused;   // paused
    /* 0x14 */ LevelMusic m_levelData;
    /* 0x94 */ int m_state;  // state
    /* 0x98 */ int m_trackNum;
    /* 0x9C */ TrackName m_track;  // the track playing
    /* 0xEC */ int m_framesSinceCombat;  // frames since combat
    /* 0xF0 */ int m_trackFrames;  // frames since the track started
};

#endif
