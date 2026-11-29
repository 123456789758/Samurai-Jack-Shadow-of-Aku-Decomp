#ifndef ELEM_MUD_UNK_8013864C_H
#define ELEM_MUD_UNK_8013864C_H
#pragma interface
// A shadow (elem/mud/unk_8013864C.cpp): a caster's shadow, rendered into a texture (or a fixed
// texture) and projected onto the renderables it falls on. All names are placeholders (see
// CLAUDE.md).
#include <string.h>
#include <vector>
#include "elem/mud/unk_80132524.h"

class Class_80139D7C : public Class_80133938 {
public:
    Class_80139D7C();
    virtual ~Class_80139D7C();
    virtual void fn_80133920(int what, const void* arg);  // draws it as a quad
    virtual const Class_80039DD0* fn_v19();

    void fn_8013864C();  // sets up the projection
    Vec4 fn_80138A6C() const;  // the plane it falls on
    void fn_80138CCC(Mat& out);  // the texture matrix
    int fn_80138ED8();  // renders the caster into the texture
    void fn_8013911C(const Mat& m, void* tex, float alpha, int type, int unused);  // a fixed shadow
    int fn_8013935C(const Vec& eye, float& dist);  // close enough to draw
    void fn_80139D70();
    int fn_80139E34();
    void fn_80139E3C();
    int fn_80139E48();
    int fn_80139E5C();
    bool fn_80139E74();
    void fn_80139E90(int size);
    void fn_80139E98(Class_80133938* caster);
    Class_80133938* fn_80139EA0();
    void fn_80139EA8(float a);
    void fn_80139EB0(float h, int a);
    float fn_80139EBC();
    void fn_80139EC4(Class_80133938* r);  // falls on r
    void fn_8013A064();  // falls on nothing
    void fn_8013A0C8(Class_80133938* r);
    const Mat* fn_8013A154();
    const Class_80039DD0* fn_8013A188();
    int fn_8013A190();
    int fn_8013A198();
    int fn_8013A1A0();
    void* fn_8013A1A8();  // the texture
    void fn_8013A1D0(Class_80133938* caster, void* tex, float dist, float radius, float depth);
    void fn_8013A1F0();
    int fn_8013A254(int frame);
    int fn_8013A318();
    int fn_8013A354();
    int renderQuad() const { return unkA8; }  // the name is from an assert in gameshader.cpp

    int unk98;  // the frame it was rendered in
    int unk9C;  // on
    int unkA0;  // fixed
    int unkA4;  // changed
    int unkA8;
    Class_80039DD0 unkAC;  // bounds
    float unkC4;  // height of the quad
    float unkC8;  // radius
    float unkCC;  // depth
    float unkD0;  // opacity
    float unkD4;  // the farthest it is drawn
    int unkD8;  // blend type
    void* unkDC;  // its texture
    void* unkE0;  // a fixed texture
    Mat unkE4;   // projection
    Mat unk124;  // view
    Mat unk164;  // texture matrix
    Class_80133938* unk1A4;  // the caster
    std::vector<Class_80133938*> unk1A8;  // what it falls on
    Class_80139D7C* unk1B8;  // the next one drawn this frame (elem/mud/gameshader.cpp)
    struct Struct_80104F50* unk1BC;  // what it falls on this frame
    int unk1C0;  // texture size
    char unk1C4[4];  // the allocation is 0x1C8 bytes (an 8-aligned member somewhere)
};

extern const int lbl_803C25D0;  // the shadow texture size (elem/mud/unk_80116DBC.cpp)

// Inline in the header: the character constructor inlines it (jackmain/unk_80065CA8.cpp)
inline Class_80139D7C::Class_80139D7C() : unk1B8(0), unk1BC(0)
{
    memset(&unkDC, 0, sizeof(unkDC));
    unk78_r = 4;
    unkA4 = 1;
    unkD4 = 25.0f;
    unk98 = -1;
    unkD0 = 1.0f;
    unkA0 = 0;
    unk1C0 = lbl_803C25D0;
    unkA8 = 0;
    unk9C = 0;
    unk1A4 = 0;
}

#endif
