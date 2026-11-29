#line 2 "c:/ad/jack/src/jackmain/dynmusic.cpp"
// The dynamic music: each level has adventure, conflict and special tracks (from the levelMusic
// table), and a state machine fades between them as the player gets into and out of combat. The
// m_ names are from asserts; all other names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <map>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/debug.h"
#include "elem/mud/configtable.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/twig/restype.h"
#include "jackmain/dynmusic.h"
#include "jackmain/options.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

static inline int fn_8006D2C4_int(Class_801053E8& v) { return (int)v.fn_80105530(); }
int fn_801941FC(int lo, int hi);  // a random number
void fn_801463C0(const char* name);  // plays a music stream (elem/unk_80145348.cpp)
void fn_801464E8(float t);  // fades it in
void fn_801465C0(float t);  // fades it out
namespace streaming {
int queueLength();
}
inline void fn_8006523C(char* buf, const char* fmt, ...);

int lbl_803BE658 = 10;  // how many tracks of each kind a level can have
int lbl_803BE65C = 0;
int lbl_803BE660 = 0;
int lbl_803BE664 = 0;
Class_801053E8 lbl_803BFB44("special_music", 0.0f);
Class_801053E8 lbl_803BFB48("music_level", 1.0f);
Class_801053E8 lbl_803BFB4C("enable_conflict_interrupt", 0.0f);

void Class_8006EAC4::fn_8006CB38(const char* level)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 78 of 484 instructions differ
    // (ours has 1 more), starting before the call to __14Class_800FBE84PCc.
    Class_800FBE84 t("levelMusic");
    unk94 = 3;
    lbl_803BFB44.fn_80105550(0.0f);
    unk0 = t.fn_800FBE84_inline("combatDecayTime", 300);
    unk4 = t.fn_800FC214("conflictFadeOutTime", 3.0f);
    unk8 = t.fn_800FC214("adventureFadeInTime", 2.5f);
    unkC = t.fn_800FC214("adventureFadeInTime", 0.5f);
    unkEC = unk0 + 1;
    unkF0 = 100000;
    m_trackNum = 0;
    if (!t.fn_800FBD6C(level)) {
        unk94 = 1;
        return;
    }
    m_levelData.adventureTracks.clear();
    m_levelData.conflictTracks.clear();
    m_levelData.unk70.clear();
    for (int i = 0; i < lbl_803BE658; i++) {
        Struct_8006CB38_Name a;
        fn_8006523C(a.unk0, "adventure_%d", i);
        const char* s = t.fn_800FC2A4(a.unk0, 0);
        if (s) {
            m_levelData.adventureTracks.push_back(Struct_8006CB38_Name(s));
        }
        Struct_8006CB38_Name c;
        fn_8006523C(c.unk0, "conflict_%d", i);
        s = t.fn_800FC2A4(c.unk0, 0);
        if (s) {
            m_levelData.conflictTracks.push_back(Struct_8006CB38_Name(s));
        }
        Struct_8006CB38_Name p;
        fn_8006523C(p.unk0, "special_%d", i);
        s = t.fn_800FC2A4(p.unk0, 0);
        if (s) {
            m_levelData.unk70[i] = Struct_8006CB38_Name(s);
        }
    }
}

int Class_8006EAC4::fn_8006D2C4()
{
    if (unk10) {
        return 11;
    }
    if (lbl_802D0F00.unk4 < 0.1f) {
        return 0;
    }
    if (unkEC < unk0 && lbl_803BFB4C.fn_80105530() != 0.0f) {
        return 6;
    }
    if (fn_8006D2C4_int(lbl_803BFB48) == 2) {
        return 6;
    }
    if (fn_8006D2C4_int(lbl_803BFB44) != 0) {
        return 8;
    }
    if (fn_8006D2C4_int(lbl_803BFB48) == 1) {
        return 3;
    }
    return 2;
}

void Class_8006EAC4::fn_8006D3A4(int state)
{
    switch (state) {
    case 11:
        m_trackNum = 0;
        unk9C.fn_8006CB38_inline("music/levels/menu/pause_menu");
        break;
    case 0:
    case 1:
    case 2:
    case 7:
        return;
    case 5: {
        unsigned long n = m_levelData.adventureTracks.size();
        if (n) {
            if ((unsigned long)m_trackNum >= n) {
                m_trackNum = 0;
            }
            if (state != unk94) {
                m_trackNum = fn_801941FC(0, m_levelData.adventureTracks.size());
            }
#line 184
            ELEM_ASSERT(m_trackNum>=0 && m_trackNum< m_levelData.adventureTracks.size());
            unk9C = m_levelData.adventureTracks[m_trackNum];
        } else {
            m_trackNum = 0;
            unk9C.fn_8006CB38_inline("");
        }
        break;
    }
    case 3:
        if (m_trackNum < 0 || ((unsigned long)m_trackNum) >= m_levelData.adventureTracks.size()) {
            m_trackNum = 0;
            unk9C.fn_8006CB38_inline("");
        }
        if (m_levelData.adventureTracks.size()) {
            if (unk94 != 3 && unk94 != 5) {
                m_trackNum = fn_801941FC(0, m_levelData.adventureTracks.size());
            }
#line 208
            ELEM_ASSERT(m_trackNum>=0 && m_trackNum< m_levelData.adventureTracks.size());
            unk9C = m_levelData.adventureTracks[m_trackNum];
        } else {
            m_trackNum = 0;
            unk9C.fn_8006CB38_inline("");
        }
        break;
    case 6: {
        unsigned long n = m_levelData.conflictTracks.size();
        if (n) {
            if ((unsigned long)m_trackNum >= n) {
                m_trackNum = 0;
            }
            if (state != unk94) {
                m_trackNum = fn_801941FC(0, m_levelData.conflictTracks.size());
            }
#line 225
            ELEM_ASSERT(m_trackNum>=0 && m_trackNum< m_levelData.conflictTracks.size());
            unk9C = m_levelData.conflictTracks[m_trackNum];
        } else {
            m_trackNum = 0;
            unk9C.fn_8006CB38_inline("");
        }
        break;
    }
    case 8:
        m_trackNum = fn_8006D2C4_int(lbl_803BFB44);
        unk9C = m_levelData.unk70[m_trackNum];
        break;
    default:
#line 243
        ELEM_ASSERT(!"picking music fell through switch");
        break;
    }
}

void Class_8006EAC4::fn_8006D9DC()
{
    unkEC++;
    unkF0++;
    if (unk94 != 2 && unk94 != 0) {
        fn_801464E8(0.0f);
    } else {
        fn_801465C0(0.25f);
    }
    int s = unk94;
    switch (unk94) {
    case 11:
        s = fn_8006D2C4();
        if (s != 11) {
            fn_801465C0(0.0f);
            unk94 = s;
            return;
        }
        fn_8006D3A4(11);
        if (streaming::queueLength()) {
            return;
        }
        fn_801463C0(unk9C.unk0);
        unkF0 = 0;
        return;
    case 0:
        s = fn_8006D2C4();
        if (!s) {
            return;
        }
        fn_8006D3A4(s);
        fn_801463C0(unk9C.unk0);
        unkF0 = 0;
        unk94 = s;
        return;
    case 1:
        return;
    case 2:
#line 306
        ELEM_ASSERT(!streaming::queueLength());
        s = fn_8006D2C4();
        if (s == 2) {
            return;
        }
        fn_8006D3A4(s);
        fn_801463C0(unk9C.unk0);
        unk94 = s;
        unkF0 = 0;
        return;
    case 3:
        s = fn_8006D2C4();
        if (s == 3) {
            fn_8006D3A4(3);
            fn_801463C0(unk9C.unk0);
            unkF0 = 0;
            return;
        }
        if (s == 2 || s == 0) {
            fn_801465C0(0.0f);
        } else {
            fn_801465C0(unkC);
        }
        unk94 = 4;
        return;
    case 4:
        if (streaming::queueLength()) {
            return;
        }
        s = fn_8006D2C4();
        switch (s) {
        case 0:
        case 2:
            unk94 = s;
            return;
        case 3:
        case 6:
        case 8:
        case 11:
            fn_8006D3A4(s);
            fn_801463C0(unk9C.unk0);
            unk94 = s;
            unkF0 = 0;
            return;
        default:
#line 360
            ELEM_ASSERT(!"fell through adventure fade out state machine");
            return;
        }
    case 6:
        s = fn_8006D2C4();
        if (s != 6) {
            if (s == 2 || s == 0) {
                fn_801465C0(0.0f);
            } else {
                fn_801465C0(unk4);
            }
            unk94 = 7;
            return;
        }
        if (streaming::queueLength()) {
            return;
        }
        fn_801463C0(unk9C.unk0);
        unkF0 = 0;
        return;
    case 7:
        if (streaming::queueLength()) {
            return;
        }
        s = fn_8006D2C4();
        fn_8006D3A4(s);
        fn_801463C0(unk9C.unk0);
        unkF0 = 0;
        unk94 = s;
        return;
    case 8:
        s = fn_8006D2C4();
        if (s == 8) {
            return;
        }
        if (s == 2 || s == 0) {
            fn_801465C0(0.0f);
        } else {
            fn_801465C0(unkC);
        }
        unk94 = 10;
        return;
    case 10:
        s = fn_8006D2C4();
        switch (s) {
        case 3:
        case 6:
        case 8:
        case 11:
            fn_8006D3A4(6);
            fn_801463C0(unk9C.unk0);
            unk94 = s;
            unkF0 = 0;
            break;
        }
        return;
    default:
#line 439
        ELEM_ASSERT(!"fell through Dynamic state machine");
        return;
    }
}

void Class_8006EAC4::fn_8006E99C()
{
    unk94 = 3;
    unkEC = unk0 + 1;
}

inline void fn_8006523C(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

bool Class_8006EAC4::fn_8006EA68()
{
    return unkEC < unk0;
}

void Class_8006EAC4::fn_8006EA80()
{
    fn_801463C0(unk9C.unk0);
    unkF0 = 0;
}

void Class_8006EAC4::fn_8006EAB8()
{
    unkEC = 0;
}

Class_8006EAC4::Class_8006EAC4() : unk10(0)
{
}

// An empty function nothing calls (the original has it here, global)
extern "C" void fn_8006EB04()
{
}

#include "elem/unk_static88.h"
