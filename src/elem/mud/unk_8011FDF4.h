#ifndef ELEM_MUD_UNK_8011FDF4_H
#define ELEM_MUD_UNK_8011FDF4_H
// The base of the particle system's components (elem/mud/unk_8011FDF4.cpp). All names are
// placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

class Class_8011FDF4 {
public:
    Class_8011FDF4();
    virtual ~Class_8011FDF4() {}  // its only virtual (first copy at 0x8011E6BC)

    void fn_80120374(const Vec& p);
    const Vec& fn_80120394();
    void fn_8012039C(const Mat& m);
    const Mat& fn_801204C4();
    const Mat& fn_801204C8();  // the inverse
    void fn_8012057C(const Vec& d);
    void fn_80120610(const Vec& d);
    void fn_8012069C(const Quat& q);
    void fn_80120754(const Quat& q);

    Mat unk0;
    Mat unk40;  // the inverse
    Vec unk80;  // position
    int unk8C;  // the inverse is out of date
};

// A component (the base of the others); the point component draws a small cross
class Class_801201F0 : public Class_8011FDF4 {
public:
    Class_801201F0() : unk94(1) {}  // inline: elem/mud/pcomponents.cpp inlines it
    virtual ~Class_801201F0() {}
    virtual void fn_v01(const void* color);      // debug draw
    virtual void fn_v02(void* h, void* psys);    // acts on the particles (h: Class_80131D94)
    virtual void fn_v03(void* h, void* psys);    // emits (psys: Class_801320B0)
    virtual void fn_v04(void* h, void* psys);    // kills
    virtual int fn_v05();  // acts on the particles
    virtual int fn_v06();  // emits
    virtual int fn_v07();  // kills
    virtual int fn_v08();  // priority
    void fn_80120260(int on);
    int fn_80120268();

    int unk94;  // enabled
};

#endif
