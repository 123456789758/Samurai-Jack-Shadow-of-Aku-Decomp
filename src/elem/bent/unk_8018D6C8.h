#ifndef ELEM_BENT_UNK_8018D6C8_H
#define ELEM_BENT_UNK_8018D6C8_H
// Quaternions (elem/bent/unk_8018D6C8.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

class Class_8018D71C {
public:
    Class_8018D71C() {}
    Class_8018D71C(float x, float y, float z, float w)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
        unkC = w;
    }
    Class_8018D71C(const Class_8018D71C& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
        unkC = o.unkC;
    }
    Class_8018D71C& operator=(const Class_8018D71C& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
        unkC = o.unkC;
        return *this;
    }
    explicit Class_8018D71C(const Mat& m) { fn_8018D824(m); }  // from a rotation matrix
    float& operator[](int i) { return (&unk0)[i]; }
    bool operator!=(const Class_8018D71C& o) const
    {
        return unk0 != o.unk0 || unk4 != o.unk4 || unk8 != o.unk8 || unkC != o.unkC;
    }
    void fn_8018DD74_inline3(float x, float y, float z, float w)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
        unkC = w;
    }
    void fn_8018DD74_inline4(const Vec& v, float w)
    {
        unk0 = v.unk0;
        unk4 = v.unk4;
        unk8 = v.unk8;
        unkC = w;
    }
    const float& operator[](int i) const { return (&unk0)[i]; }
    float fn_8018D71C_inline() const { return unk0 * unk0 + unk4 * unk4 + unk8 * unk8 + unkC * unkC; }
    Class_8018D71C fn_8018D71C_inline2() const  // inverse
    {
        float s = -(1.0f / fn_8018D71C_inline());
        return Class_8018D71C(unk0 * s, unk4 * s, unk8 * s, -unkC * s);
    }

    Class_8018D71C& operator*=(const Class_8018D71C& b);
    void fn_8018D824(const Mat& m);
    void fn_8018D9FC(const Mat& m);
    void fn_8018DC18(Mat& m) const;
    Vec fn_8018DCDC(int axis) const;
    Class_8018D71C fn_8018DD74(float t) const;
    void fn_8018E92C(const Vec& in, Vec& out) const;
    unsigned long fn_8018EA34() const;
    void fn_8018EBE0(unsigned long packed);
    void fn_8018ED5C(Mat& m) const;
    inline void fn_8018ED5C_inline(Mat& m) const;
    void fn_8018EDFC(const Vec& pos, Mat& m) const;
    Vec fn_8018EECC() const;
    Vec fn_8018EF1C() const;
    Vec fn_8018EF6C() const;
    void fn_8018EFBC(float maxAngle);

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

typedef Class_8018D71C Quat;

Quat operator*(const Quat& a, const Quat& b);

#endif
