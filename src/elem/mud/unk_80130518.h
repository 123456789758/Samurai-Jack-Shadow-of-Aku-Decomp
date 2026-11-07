#ifndef ELEM_MUD_UNK_80130518_H
#define ELEM_MUD_UNK_80130518_H
#pragma interface
// The particle system (elem/mud/unk_80130518.cpp): its particles live in ranges of one shared
// pool, which is shrunk and compacted from time to time. All names are placeholders (see
// CLAUDE.md).
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/bent/circular.h"
#include "elem/mud/unk_8011FDF4.h"

// A particle
struct Struct_80130518 {
    Vec unk0;  // position
    float unkC;
    Vec unk10;  // velocity
    float unk1C;
    float unk20;  // age
    float unk24;  // size
    float unk28;
    int unk2C;
};

// The clock the particle system runs on
struct Struct_801320B0_Clock {
    unsigned long unk0;  // frame
    char unk4[0x14];
    float unk18;  // seconds per frame
};

// What draws the particles
class Class_801320B0_Renderer {
public:
    virtual int fn_v01(float t, float s, Struct_80130518* begin, Struct_80130518* end, const Vec& eye) = 0;
    virtual void fn_v02(Struct_80130518* begin, Struct_80130518* end) = 0;  // sorts them
    virtual ~Class_801320B0_Renderer();
    virtual int fn_v04() = 0;  // sorted
    virtual float fn_v05() = 0;  // the largest size

    int unk0;
};

// A range of the pool: on the pool's list while it has storage
class Class_80131D94 : public Class_80182020 {
public:
    Class_80131D94();
    ~Class_80131D94();
    void fn_80130518(int n, Struct_80130518*& begin, Struct_80130518*& end);  // allocates n more
    void fn_80131EAC();
    void fn_80131EC0(int max);

    Struct_80130518* unk8;   // begin
    Struct_80130518* unkC;   // end
    Struct_80130518* unk10;  // end of the storage
    int unk14;  // the most particles it may hold
    int unk18;  // the most it held since the last shrink
};

// The shared pool of particles
class Class_80131EE4 {
public:
    Class_80131EE4(unsigned long size);
    ~Class_80131EE4();
    void fn_801306A4(Class_80131D94* h, int n);  // sets the capacity of a range
    void fn_80130A00();  // shrinks the ranges
    void fn_80130ADC();  // compacts the ranges
    void fn_80132020(float dt);

    Struct_80130518* unk0;  // storage
    Struct_80130518* unk4;  // end of the storage
    Class_80182020 unk8;    // the ranges, in storage order
    float unk10;  // time since the last compaction
    float unk14;  // time since the last shrink
};

// The particle system
class Class_801320B0 : public Class_8011FDF4 {
public:
    Class_801320B0(Struct_801320B0_Clock* clock);
    virtual ~Class_801320B0();

    int fn_8013214C(int max, int ncomponents);
    void fn_801321D0(Class_801201F0* c);  // adds a component
    void fn_801321EC();  // sorts the components
    void fn_80132228(const Vec& p, const Vec& v);  // emits one particle
    void fn_801322C4(Class_801320B0_Renderer* r);
    void fn_80130DB4();  // emits
    void fn_801322CC();  // updates
    void fn_80132380();  // draws
    void fn_80130F34(Class_80039DD0& out);  // bounds
    float fn_80132440();  // time since the update
    float fn_80132484();  // time since the emission
    void fn_80131CCC(float f) { unkF4 = f; }
    void fn_80131CD4(int on) { unkD4 = on; }
    int fn_80131CDC() { return unkD4; }
    Class_80131D94* fn_80131CE4() { return &unk98; }
    Struct_801320B0_Clock* fn_80131CEC() { return unk94; }

    Struct_801320B0_Clock* unk94;
    Class_80131D94 unk98;  // the particles
    Class_801201F0** unkB4;  // components
    int unkB8;
    int unkBC;
    Class_801320B0_Renderer* unkC0;
    int unkC4;
    unsigned long unkC8;  // frame of the update
    unsigned long unkCC;  // frame of the emission
    int unkD0;  // frames since it was drawn
    int unkD4;  // enabled
    Class_80039DD0 unkD8;  // bounds
    int unkF0;  // the bounds are up to date
    float unkF4;
};

extern float lbl_803BF0A8;  // seconds between shrinks
extern float lbl_803BF0AC;  // seconds between compactions
extern int lbl_803BF0B0;    // the most particles one compaction moves
extern int lbl_803BF0B4;    // the frames a system runs without being drawn
extern int lbl_803BF0B8;    // the particles all ranges can hold

inline int fn_80131CF4()
{
    return lbl_803BF0B8;
}

static inline Class_80131EE4& fn_80131D28_inline()
{
    static Class_80131EE4 lbl_8035AE7C(0x12C00);
    return lbl_8035AE7C;
}

inline void fn_80131D28(float dt)
{
    fn_80131D28_inline().fn_80132020(dt);
}

inline Class_80131D94::Class_80131D94() : unk18(0)
{
    unk8 = 0;
    unkC = 0;
    unk10 = 0;
    unk14 = 0;
}

inline Class_80131D94::~Class_80131D94()
{
    // NON-MATCHING: first draft
    if (!empty()) {
        Class_80131EE4& pool = fn_80131D28_inline();
        lbl_803BF0B8 -= unk10 - unk8;
        pool.fn_801306A4(this, 0);
        lbl_803BF0B8 += unk10 - unk8;
    }
}

inline void Class_80131D94::fn_80131EAC()
{
    // NON-MATCHING: first draft (store order)
    unk10 = 0;
    unk8 = 0;
    unkC = 0;
}

inline void Class_80131D94::fn_80131EC0(int max)
{
    // NON-MATCHING: first draft (store order)
    unk10 = 0;
    unk8 = 0;
    unkC = 0;
    if (max < 0) {
        max = 0;
    }
    unk14 = max;
}

inline Class_80131EE4::Class_80131EE4(unsigned long size)
{
    // NON-MATCHING: first draft
    unk4 = 0;
    unk0 = 0;
    unk14 = unk10 = 0.0f;
    unsigned long n = size / sizeof(Struct_80130518);
    if (n) {
        unk0 = new Struct_80130518[n];
        unk4 = unk0 + n;
    }
}

inline Class_80131EE4::~Class_80131EE4()
{
    // NON-MATCHING: first draft
    for (;;) {
        Class_80182020* node = unk8.next;
        Class_80131D94* h = 0;
        if (!node->empty()) {
            fn_80182258(node);
            h = static_cast<Class_80131D94*>(node);
        }
        if (!h) {
            break;
        }
        h->unk10 = 0;
        h->unk8 = 0;
        h->unkC = 0;
    }
    if (unk0) {
        delete[] unk0;
    }
}

inline void Class_80131EE4::fn_80132020(float dt)
{
    unk14 += dt;
    if (unk14 >= lbl_803BF0A8) {
        unk14 = 0.0f;
        fn_80130A00();
    }
    unk10 += dt;
    if (unk10 >= lbl_803BF0AC) {
        unk10 = 0.0f;
        fn_80130ADC();
    }
}

#endif
