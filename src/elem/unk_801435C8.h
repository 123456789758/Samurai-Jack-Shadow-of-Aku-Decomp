#ifndef ELEM_UNK_801435C8_H
#define ELEM_UNK_801435C8_H
// Sound instances (elem/unk_801435C8.cpp): a sound that is asked to play gets a voice from the
// channel code (elem/mud/gamecube/soundchan.cpp) while it is audible, and its settings are passed
// on to the voice once per frame. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

struct Struct_801500D4_Data;
class Class_800F04A4;

// The envelope: fade in, attack, sustain level, fade out
struct Struct_801452DC {
    Struct_801452DC() {}
    Struct_801452DC(const Struct_801452DC& o) : unk0(o.unk0), unk4(o.unk4), unk8(o.unk8), unkC(o.unkC) {}
    void fn_801452DC(float in, float attack, float sustain, float out);

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

// A playing sound. Every virtual function is inline, so each file that needs the vtable has a
// copy.
class Class_801452A8 {
public:
    virtual ~Class_801452A8() {}
    virtual void fn_8014496C(float in, float attack, float sustain, float out) = 0;  // envelope
    virtual Struct_801452DC fn_801449A8() = 0;  // envelope
    virtual void fn_801449D4(float db) = 0;     // volume
    virtual float fn_80144A10() = 0;            // volume
    virtual void fn_80144A18(float pitch) = 0;  // pitch
    virtual void fn_80144A2C(float pan) = 0;    // pan
    virtual void fn_80144A68(float d) = 0;      // the distance it starts to fade at
    virtual void fn_80144A94(float d) = 0;      // the distance it is gone at
    virtual void fn_80144AC0(float t) = 0;      // fade in time
    virtual void fn_80144AC8(float t) = 0;      // fade out time
    virtual void fn_80144AD0(const Vec& p) = 0;  // position
    virtual void fn_80144AFC(const Vec& v) = 0;  // velocity
    virtual void fn_80144B28() = 0;           // plays
    virtual void fn_80144B48(float t) = 0;    // plays in t seconds
    virtual void fn_80144B5C() = 0;           // stops
    virtual int fn_80144B7C() = 0;            // playing
    virtual void fn_80144BC0() = 0;           // pauses
    virtual void fn_80144BD0() = 0;           // resumes
    virtual int fn_80144BE0() = 0;            // paused
    virtual int fn_80144960() = 0;            // looped
    virtual int fn_80144954() = 0;            // 3D
    virtual void fn_80144BEC() = 0;           // released when it ends
};

// flags: bits 0-3 the volume control, 0x10 looped, 0x20 3D
Class_801452A8* fn_8014458C(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c);
Class_801452A8* fn_80145170(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c, const Vec& p);
int fn_801451FC(const Struct_801500D4_Data* d, unsigned long flags, Class_800F04A4* c, const Vec& p);
void fn_801436D0();  // stops all sounds
void fn_80143778();  // pauses all sounds
void fn_801437F8();  // resumes all sounds
int fn_80143878(const void* p, unsigned long size);  // whether a sound plays data in that range
void fn_80144D54(float v);                // the master volume
void fn_80144D7C(unsigned long i, float v);  // the volume of control i
float fn_80144DB4(unsigned long i);
void fn_80144DF8(const void* p, unsigned long size);  // complains if a sound plays that data

#endif
