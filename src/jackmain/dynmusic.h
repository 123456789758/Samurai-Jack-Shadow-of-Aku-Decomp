#ifndef JACKMAIN_DYNMUSIC_H
#define JACKMAIN_DYNMUSIC_H
// The dynamic music (jackmain/dynmusic.cpp; jackmain/game.cpp has the instance). The m_ names are
// from asserts; all other names are placeholders (see CLAUDE.md).
#include <vector>
#include <map>
#include "elem/bent/unk_80191A1C.h"

// A track's name
struct Struct_8006CB38_Name {
    void fn_8006CB38_inline(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, 0x50);
        } else {
            unk0[0] = 0;
        }
    }
    Struct_8006CB38_Name() { unk0[0] = 0; }
    Struct_8006CB38_Name(const char* s) { fn_8006CB38_inline(s); }
    Struct_8006CB38_Name(const Struct_8006CB38_Name& o) { fn_8006CB38_inline(o.unk0); }

    char unk0[0x50];
};

// A level's music
struct Struct_8006EB8C {
    Struct_8006CB38_Name unk0;
    std::vector<Struct_8006CB38_Name> adventureTracks;
    std::vector<Struct_8006CB38_Name> conflictTracks;
    std::map<int, Struct_8006CB38_Name> unk70;  // the special tracks, by number
};

// The states: 0 none, 1 no music, 2 quiet, 3 adventure, 4 adventure fading out, 5 adventure (a
// new track), 6 conflict, 7 conflict fading out, 8 special, 10 special fading out, 11 paused
class Class_8006EAC4 {
public:
    Class_8006EAC4();
    void fn_8006CB38(const char* level);  // loads a level's music
    int fn_8006D2C4();  // the state it should be in
    void fn_8006D3A4(int state);  // picks a track for a state
    void fn_8006D9DC();  // update
    void fn_8006E99C();
    bool fn_8006EA68();  // in combat
    void fn_8006EA80();  // restarts the track
    void fn_8006EAB8();  // combat started

    int unk0;    // how long combat lasts, in frames
    float unk4;  // how long the conflict music fades out
    float unk8;  // how long the adventure music fades in
    float unkC;  // how long it fades out
    int unk10;   // paused
    Struct_8006EB8C m_levelData;
    int unk94;  // state
    int m_trackNum;
    Struct_8006CB38_Name unk9C;  // the track playing
    int unkEC;  // frames since combat
    int unkF0;  // frames since the track started
};

#endif
