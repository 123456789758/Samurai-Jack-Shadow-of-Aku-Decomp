#ifndef ELEM_BENT_UNK_8017E22C_H
#define ELEM_BENT_UNK_8017E22C_H
// Axis-aligned and oriented boxes (elem/bent/unk_8017E22C.cpp). All names are placeholders
// (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

// Axis-aligned box; empty when min.x > max.x
class Class_80039DD0 {
public:
    Class_80039DD0() { fn_80039DD0(); }
    Class_80039DD0(const Vec& lo, const Vec& hi) : unk0(lo), unkC(hi) {}
    Class_80039DD0(float lo, float hi)
    {
        unk0.fn_80194800_inline4(lo, lo, lo);
        unkC.fn_80194800_inline4(hi, hi, hi);
    }
    void fn_80039DD0();  // makes it empty
    bool fn_80039DD0_inline() const { return unk0.unk0 > unkC.unk0; }  // empty
    const Vec& fn_80039DD0_inline2() const { return unk0; }  // min
    const Vec& fn_80039DD0_inline3() const { return unkC; }  // max
    void fn_80039DD0_inline4(const Vec& d)  // grows it by d on each side
    {
        unk0 -= d;
        unkC += d;
    }
    bool operator==(const Class_80039DD0& b) const { return unk0 == b.unk0 && unkC == b.unkC; }
    int fn_8017E7B0(const Vec& p) const;                              // contains the point
    int fn_8017E830(const Class_80039DD0& b) const;                   // contains the box
    int fn_8017E8C0(const Class_80039DD0& b) const;                   // overlaps
    int fn_8017E950(const Vec& c, float r, Vec* out) const;           // overlaps the sphere
    void fn_8017EA60(const Vec& p);                                   // takes in the point
    void fn_8017EB0C(const Class_80039DD0& a, const Class_80039DD0& b);  // union
    void fn_8017EBC0(const Mat& m, Class_80039DD0& out) const;        // transformed bounds
    Vec fn_8017EE70(const Vec& p) const;                              // closest point
    Vec fn_8017EF0C(int i) const;                                     // corner or center
    int fn_80180914(const Vec& c, float r) const;                     // overlaps the sphere
    float fn_80180974(const Vec& p) const;                            // distance
    Vec fn_80180A04() const;                                          // random point
    Class_80039DD0& fn_80180A80(float s);                                        // scales it

    Vec unk0;  // min
    Vec unkC;  // max
};

// Defined after the constructor, which therefore calls it (each file that constructs a box has a
// copy; the first one is in jackmain/aicombat.cpp)
inline void Class_80039DD0::fn_80039DD0()
{
    unk0.fn_80194800_inline4(3.4028235e38f, 3.4028235e38f, 3.4028235e38f);
    unkC.fn_80194800_inline4(-3.4028235e38f, -3.4028235e38f, -3.4028235e38f);
}

// Box of 16-bit coordinates (w unused)
class Class_8017E668 {
public:
    int fn_8017E668(const short* p) const;              // outcode of the point
    int fn_8017E70C(const Class_8017E668& b) const;     // outcode of the box

    short unk0[4];  // min
    short unk8[4];  // max
};

// Two boxes of 16-bit coordinates: minimums, then maximums
class Class_8018079C {
public:
    int fn_8018079C(const short* p) const;              // which boxes miss the point
    int fn_80180854(const Class_8017E668& b) const;     // which boxes miss the box

    short unk0[3];   // min 0
    short unk6[3];   // min 1
    short unkC[3];   // max 0
    short unk12[3];  // max 1
};

// Oriented box: axes in the rows, center in the last row, half extents
class Class_8017FBE4 {
public:
    Class_8017FBE4& fn_8017F05C(const Vec& min, const Vec& max);
    Class_8017FBE4& fn_8017F14C(const Vec& a, const Vec& b, float r, float r2);
    int fn_8017F4C8(const Vec& p) const;                // contains the point
    int fn_8017F5A8(const Class_8017FBE4& b) const;     // overlaps
    int fn_8017FBE4(const Class_80039DD0& b) const;     // overlaps
    int fn_80180214(const Class_8018079C& b) const;     // which boxes it overlaps
    Vec fn_80180468(int i) const;                       // corner
    Vec fn_80180658() const;                            // random point

    Mat unk0;
    Vec unk40;  // half extents
};

#endif
