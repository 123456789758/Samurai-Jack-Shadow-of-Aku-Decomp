#ifndef ELEM_MUD_PCOMPONENTS_H
#define ELEM_MUD_PCOMPONENTS_H
#pragma interface
// The particle system's components (elem/mud/pcomponents.cpp, which implements this header):
// emitters (fn_v03), forces (fn_v02) and sinks (fn_v04). The particle nodes of
// elem/mud/unk_80116DBC.cpp construct them. All names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_8011FDF4.h"
#include "elem/bent/unk_8017E22C.h"

class Class_801320B0;
class Class_80131D94;

// A range a value is picked from at random
struct Struct_80124E80_Range {
    // a user-written copy constructor makes it BLKmode: assignments are word copies (the original's
    // second word comes first)
    Struct_80124E80_Range() {}
    Struct_80124E80_Range(float a, float b) : unk0(a), unk4(b) {}
    Struct_80124E80_Range(const Struct_80124E80_Range& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;
    float unk4;
};

// An emission rate with the fraction of a particle carried over to the next frame
struct Struct_8012518C_Rate {
    Struct_8012518C_Rate(float rate, float carry) : unk0(rate), unk4(carry) {}
    int fn_8012518C_inline(float dt)  // how many to emit this frame
    {
        unk4 = unk0 * dt + unk4;
        int n = (int)floor(unk4);
        unk4 -= n;
        return n;
    }

    float unk0;  // per second
    float unk4;  // carried over
};

// Emits particles at its position
class Class_80124E80 : public Class_801201F0 {
public:
    Class_80124E80() : unkD8(100.0f, 0.0f), unkE0(0.0f, 0.0f, 0.0f), unkEC(0.0f, 0.0f, 0.0f),
                       unkF8(0.0f, 0.0f, 0.0f), unk104(1.0f, 1.0f), unk10C(0), unk110(0.0f)
    {
    }
    void fn_80124F28(float rate)
    {
        // NON-MATCHING: the original tests rate >= 0 in the bso form (cror + bso) and keeps rate in
        // f1; unsolved (see CLAUDE.md)
        if (rate < 0.0f) {
            rate = 0.0f;
        }
        unkD8.unk0 = rate;
    }
    void fn_80124F48(const Vec& v) { unkE0 = v; }
    void fn_80124F68(const Vec& v) { unkEC = v; }
    void fn_80124F88(const Vec& v) { unkF8 = v; }
    void fn_80124FA8(const Struct_80124E80_Range& r)
    {
        unk104 = r;
    }
    void fn_80124FBC(float k) { unk110 = k; }
    virtual int fn_v06() { return 1; }
    virtual void fn_v01(const void* color);
    virtual void fn_v03(void* h, void* psys);

    Mat unk98;    // its matrix at the last emission
    Struct_8012518C_Rate unkD8;  // particles per second
    Vec unkE0;    // how far from it they start
    Vec unkEC;    // velocity
    Vec unkF8;    // its variation
    Struct_80124E80_Range unk104;  // size
    Class_801320B0* unk10C;  // the system it last emitted into
    float unk110;  // how much of its own velocity they get
};

// What Class_80125000 emits from: a skeleton (its vtable pointer is at 4)
class Class_80125000_Body {
public:
    int unk0;
    virtual ~Class_80125000_Body();
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05(int i, Mat& m);  // a bone's matrix
    virtual int fn_v06();                // number of bones
    virtual int fn_v07();                // the first one
};

// Emits particles at the bones of a skeleton, one after the other
class Class_80125000 : public Class_801201F0 {
public:
    Class_80125000(Class_80125000_Body* body)
        : unkD8(0), unkDC(100.0f, 0.0f), unkE4(0.0f, 0.0f, 0.0f), unkF0(0.0f, 0.0f, 0.0f),
          unkFC(0.0f, 0.0f, 0.0f), unk108(1.0f, 1.0f), unk110(0), unk114(0.0f), unk118(body)
    {
    }
    void fn_801250B4(float rate)
    {
        // NON-MATCHING: the original tests rate >= 0 in the bso form (cror + bso) and keeps rate in
        // f1; unsolved (see CLAUDE.md)
        if (rate < 0.0f) {
            rate = 0.0f;
        }
        unkDC.unk0 = rate;
    }
    void fn_801250D4(const Vec& v) { unkE4 = v; }
    void fn_801250F4(const Vec& v) { unkF0 = v; }
    void fn_80125114(const Vec& v) { unkFC = v; }
    void fn_80125134(const Struct_80124E80_Range& r)
    {
        unk108 = r;
    }
    void fn_80125148(float k) { unk114 = k; }
    virtual int fn_v06() { return 1; }
    virtual void fn_v01(const void* color);
    virtual void fn_v03(void* h, void* psys);

    Mat unk98;
    int unkD8;    // the next bone
    Struct_8012518C_Rate unkDC;  // particles per second
    Vec unkE4;
    Vec unkF0;
    Vec unkFC;
    Struct_80124E80_Range unk108;
    Class_801320B0* unk110;
    float unk114;
    Class_80125000_Body* unk118;
};

// Emits particles along jagged branching lines to its targets
class Class_8012518C : public Class_801201F0 {
public:
    Class_8012518C()
        : unk98(15.0f, 0.0f), unkA0(0.01f), unkA4(100), unkA8(0.0f, 0.0f, 0.0f),
          unkB4(0.0f, 0.0f, 0.0f), unkF0(0), unkF4(0), unkF8(0)
    {
        // NON-MATCHING: the vtable and count stores are scheduled after the float constants' loads in
        // the original
        unkC0.unk0 = 0.0f;
        unkC0.unk4 = 0.0f;
        unkC8.unk0 = 0.0f;
        unkC8.unk4 = 0.0f;
        unkD0.unk0 = 0.0f;
        unkD0.unk4 = 0.0f;
        unkD8.unk0 = 0.0f;
        unkD8.unk4 = 0.0f;
        unkE0.unk0 = 0.0f;
        unkE0.unk4 = 1.0f;
        unkE8.unk0 = 2.0f;
        unkE8.unk4 = 5.0f;
    }
    void fn_80125274(float rate)
    {
        // NON-MATCHING: the original tests rate >= 0 in the bso form (cror + bso) and keeps rate in
        // f1; unsolved (see CLAUDE.md)
        if (rate < 0.0f) {
            rate = 0.0f;
        }
        unk98.unk0 = rate;
    }
    void fn_80125294(float d) { unkA0 = d; }
    void fn_8012529C(int n) { unkA4 = n; }
    void fn_801252A4(const Vec& v) { unkA8 = v; }
    void fn_801252C4(const Vec& v) { unkB4 = v; }
    void fn_801252E4(const Struct_80124E80_Range& r)
    {
        unkC0 = r;
    }
    void fn_801252F8(const Struct_80124E80_Range& r)
    {
        unkC8 = r;
    }
    void fn_8012530C(const Struct_80124E80_Range& r)
    {
        unkD0 = r;
    }
    void fn_80125320(const Struct_80124E80_Range& r)
    {
        unkD8 = r;
    }
    void fn_80125334(const Struct_80124E80_Range& r)
    {
        unkE0 = r;
    }
    void fn_80125348(const Struct_80124E80_Range& r)
    {
        unkE8 = r;
    }
    virtual int fn_v06() { return 1; }
    virtual void fn_v03(void* h, void* psys);
    int fn_80125AC8(int n);                // makes room for n targets
    void fn_80125B24(Class_8011FDF4* t);   // adds a target
    bool fn_80121594(float carry, Class_80131D94* r, int* budget, const Vec& from,
                     Class_8011FDF4** targets, int n, int segments);
    Vec fn_80121F50(int i, int n, const Vec& a, const Vec& b);  // a point of a line
    bool fn_80122240(Class_80131D94* r, int* budget, const Vec& p0, const Vec& t0, const Vec& p1,
                     const Vec& t1, float* carry);  // emits along a curve

    Struct_8012518C_Rate unk98;  // lines per second
    float unkA0;   // the distance between particles
    int unkA4;     // the most particles per line
    Vec unkA8;     // velocity
    Vec unkB4;     // its variation
    Struct_80124E80_Range unkC0;  // segments
    Struct_80124E80_Range unkC8;  // how far the points stray
    Struct_80124E80_Range unkD0;  // how far along they stray
    Struct_80124E80_Range unkD8;  // smoothing
    Struct_80124E80_Range unkE0;  // where the line branches
    Struct_80124E80_Range unkE8;  // branches
    Class_8011FDF4** unkF0;  // targets
    int unkF4;
    int unkF8;
};

// Moves the particles by their velocity
class Class_80125364 : public Class_801201F0 {
public:
    virtual int fn_v05() { return 1; }
    virtual int fn_v08() { return -9; }
    virtual void fn_v02(void* h, void* psys);
};

// Accelerates the particles along its direction, by a strength that changes with the distance
class Class_801253DC : public Class_801201F0 {
public:
    Class_801253DC() : unk98(5.0f), unk9C(5.0f), unkA0(0.0f) {}
    void fn_8012543C(float s)
    {
        unk9C = s;
        unk98 = s;
    }
    void fn_80125448(float s) { unk98 = s; }
    void fn_80125450(float s) { unk9C = s; }
    void fn_80125458(float r) { unkA0 = r; }
    virtual int fn_v05() { return 1; }
    virtual void fn_v02(void* h, void* psys);
    Class_801253DC(float s);
    Class_801253DC(const Vec& a);  // along a, by its length

    float unk98;  // strength at it
    float unk9C;  // at the radius
    float unkA0;  // radius, or 0 for everywhere
};

// Pulls the particles towards it
class Class_8012549C : public Class_801201F0 {
public:
    Class_8012549C() : unk98(5.0f), unk9C(0.0f) {}
    void fn_801254F8(float s) { unk98 = s; }
    void fn_80125500(float r) { unk9C = r; }
    virtual int fn_v05() { return 1; }
    virtual void fn_v02(void* h, void* psys);
    Class_8012549C(float s, const Vec& p);

    float unk98;  // strength
    float unk9C;  // radius, or 0 for everywhere
};

// A plane
struct Struct_80122B64_Plane {
    Vec unk0;  // normal
    float unkC;
    float unk10;  // distance
};

// Bounces the particles off its plane
class Class_80125544 : public Class_801201F0 {
public:
    Class_80125544() : unk98(1.0f), unk9C(1.0f) {}
    Class_80125544(float bounce, float friction) : unk98(bounce), unk9C(friction) {}
    void fn_801255FC(float b) { unk98 = b; }
    void fn_80125604(float f) { unk9C = f; }
    virtual int fn_v05() { return 1; }
    virtual int fn_v08() { return 5; }
    virtual void fn_v02(void* h, void* psys);
    Class_80125544(float bounce, float friction, const Struct_80122B64_Plane& p);

    float unk98;  // bounce
    float unk9C;  // what the velocity along the plane keeps
};

// Bounces the particles off its sphere
class Class_80125650 : public Class_801201F0 {
public:
    Class_80125650() : unk98(0.5f), unk9C(1.0f), unkA0(1.0f) {}
    Class_80125650(float r, float bounce, float friction, const Vec& p)
        : unk98(r), unk9C(bounce), unkA0(friction)
    {
        fn_8012057C(p);
    }
    void fn_80125734(float r) { unk98 = r; }
    void fn_8012573C(float b) { unk9C = b; }
    void fn_80125744(float f) { unkA0 = f; }
    virtual int fn_v05() { return 1; }
    virtual int fn_v08() { return 5; }
    virtual void fn_v02(void* h, void* psys);

    float unk98;  // radius
    float unk9C;
    float unkA0;
};

// Spins the particles around its axis
class Class_80125790 : public Class_801201F0 {
public:
    Class_80125790() : unk98(0.0f) {}
    void fn_801257E0(float r) { unk98 = r; }
    virtual int fn_v05() { return 1; }
    virtual void fn_v02(void* h, void* psys);

    float unk98;  // radius, or 0 for everywhere
};

// Kills the particles older than an age, or only those in its sphere
class Class_80125824 : public Class_801201F0 {
public:
    Class_80125824() : unk98(5.0f), unk9C(0.0f), unkA0(0), unkA4(0) {}
    void fn_8012588C(float a) { unk98 = a; }
    void fn_80125894(float r) { unk9C = r; }
    int fn_8012589C() { return unkA0; }
    int fn_801258A4() { return unkA4; }
    virtual int fn_v07() { return 1; }
    virtual void fn_v04(void* h, void* psys);

    float unk98;  // age
    float unk9C;  // radius, or 0 for everywhere
    unsigned int unkA0;  // killed in the last update
    unsigned int unkA4;  // killed in all
};

// Kills the particles in its box
class Class_801258E8 : public Class_801201F0 {
public:
    Class_801258E8() : unk98(1.0f, 1.0f, 1.0f), unkA4(0), unkA8(0) {}
    void fn_80125950(const Vec& s) { unk98 = s; }
    int fn_80125970() { return unkA4; }
    int fn_80125978() { return unkA8; }
    virtual int fn_v07() { return 1; }
    virtual void fn_v01(const void* color);
    virtual void fn_v04(void* h, void* psys);

    Vec unk98;  // size
    unsigned int unkA4;
    unsigned int unkA8;
};

// Advances a rate's fraction (nothing uses it)
inline int fn_80125988(float* r, float dt)
{
    r[1] = r[0] * dt + r[1];
    int n = (int)floor(r[1]);
    r[1] -= n;
    return n;
}

#endif
