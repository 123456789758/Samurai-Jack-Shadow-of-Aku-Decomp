#ifndef ELEM_MUD_CELLPORTALGRAPH_H
#define ELEM_MUD_CELLPORTALGRAPH_H
// The level's cells and the portals between them (elem/mud/cellportalgraph.cpp): what is visible
// is gathered by clipping the view frustum through the portals, cell by cell. All names are
// placeholders (see CLAUDE.md); initializeGraph and the parameter names in asserts are real.
#include "elem/mud/unk_8013864C.h"
#include "elem/mud/unk_80133D28.h"
#include "elem/mud/unk_800F9224.h"

// The plane helpers of elem/bent/unk_8018D264.cpp, which has a vector class of its own (same
// layout as Vec)
class Class_8018D264_Vec {
public:
    float unk0;
    float unk4;
    float unk8;
};

Class_8018D264_Vec fn_8018D318(const Struct_8018D264& plane, const Class_8018D264_Vec& a,
                               const Class_8018D264_Vec& b);  // where ab crosses the plane
void fn_8018D3E4(Struct_8018D264& out, const Class_8018D264_Vec& a, const Class_8018D264_Vec& b,
                 const Class_8018D264_Vec& c);  // the plane through a, b and c
float fn_80187F40(const Vec& p, const Vec& v0, const Vec& v1, const Vec& v2, float* st);  // squared distance to a triangle
int fn_80182360(const Struct_8018227C_Planes* planes, const Struct_8018227C_Box* box);  // completely inside

// A portal's record in the level data
struct Struct_800F68DC {
    unsigned short unk0;  // its cells
    unsigned short unk2;
    int unk4;  // number of points
    int unk8;  // offset of the points (from unk8)
    unsigned long unkC;  // flags
    float unk10[4];  // color
    float unk20;  // where it starts to fade
    float unk24;  // where it is opaque
};

// A color, compared with white
struct Struct_800FB684_Color {
    bool operator==(const Struct_800FB684_Color& o) const
    {
        return unk0 == o.unk0 && unk4 == o.unk4 && unk8 == o.unk8 && unkC == o.unkC;
    }

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

// A convex polygon and its plane
struct Struct_800FBB30 {
    float fn_800FBB30(const Vec& p, float min) const;  // its distance from p (stops below min)

    int unk0;  // number of points
    Vec unk4[16];
    Struct_8018D264 unkC4;
};

// A portal, drawn as a fog surface when it is far enough (or an antiportal, flag 0x80)
class Class_800FB5C8 : public Class_80133938 {
public:
    Class_800FB5C8() : unk178(0) { unk78_r = 0x1004; }
    unsigned long fn_800FB628() { return unk178 & 1; }  // being looked through
    unsigned long fn_800FB634() { return unk178 >> 7 & 1; }  // an antiportal
    unsigned long fn_800FB640() { return unk178 & 0x10; }  // always drawn
    unsigned long fn_800FB64C() { return unk178 & 0x20; }  // fog towards unk170
    unsigned long fn_800FB658() { return unk178 & 0x40; }  // fog towards unk16C
    unsigned long fn_800FB664() { return (unk178 ^ 0x200) >> 9 & 1; }  // open
    float fn_800FB674() { return unk18C; }
    float fn_800FB67C() { return unk190; }
    const Struct_800FB684_Color* fn_800FB684() { return &unk17C; }
    float fn_800FB68C() { return unk174; }
    Struct_800FBB30* fn_800FB694() { return &unk98; }
    Struct_80132914_Zone* fn_800FB69C() { return unk16C; }
    Struct_80132914_Zone* fn_800FB6A4() { return unk170; }
    void fn_800FB6AC(int on)
    {
        if (on) {
            unk178 |= 1;
            return;
        }
        unk178 &= ~1;
    }
    void fn_800FB6D4(float d) { unk174 = d; }
    virtual const Class_80039DD0* fn_v19() { return &unk194; }
    Struct_80132914_Zone* fn_800FB6E4() { return unk16C; }
    Struct_80132914_Zone* fn_800FB6EC() { return unk170; }
    Struct_80132914_Zone* fn_800FB6F4(Struct_80132914_Zone* z)  // the other side
    {
        if (z != unk16C) {
            return unk16C;
        }
        return unk170;
    }
    virtual void fn_80133920(int what, const void* arg);  // draws it

    void fn_800F68DC(const Struct_800F68DC* rec, Struct_80132914_Zone* cells);
    int fn_800F8FC0(const Vec& a, const Vec& b, Struct_80132914_Zone** cell, Vec* hit, float* t);

    Struct_800FBB30 unk98;  // its points and plane
    Struct_80132914_Zone* unk16C;  // behind it
    Struct_80132914_Zone* unk170;  // in front of it
    float unk174;  // distance from the eye
    unsigned long unk178;  // flags (the record's, shifted by 4): 1 being looked through
    Struct_800FB684_Color unk17C;
    float unk18C;  // where it is opaque
    float unk190;  // where it starts to fade
    Class_80039DD0 unk194;  // bounds
};

// The id of a cell (0xFFFF: none)
struct Struct_800FB90C {
    bool fn_800FB868_inline() const { return unk0 != 0xFFFF; }  // valid

    unsigned short unk0;
};

class Class_800FB764 {
public:
    Class_800FB764();
    ~Class_800FB764();
    void initializeGraph(const Struct_80133F68* level, int n);
    void fn_800F7428(const Struct_80133F68* level);  // the cells' lights
    void fn_800F760C(Struct_80132914_Zone* cell, const Struct_8018227C_Planes* frustum);  // what is visible in a cell
    void fn_800F7F28(Struct_80132914_Zone* cell, Class_800FB5C8* p, const Struct_8018227C_Planes* frustum);
    void fn_800F8060(Struct_80132914_Zone* cell, Class_800FB5C8* p, const Struct_8018227C_Planes* frustum,
                     int side);  // looks through a portal
    int fn_800F8230(Class_800FB5C8* p, const Struct_8018227C_Planes* in, Struct_8018227C_Planes* out,
                    int side);  // the frustum through a portal
    void fn_800F85D0(const Struct_8018D264& plane, const Struct_800FBB30* in, Struct_800FBB30* out);  // clips a polygon
    void fn_800F8804(Class_800FB5C8* p);  // draws a portal
    void fn_800F8AD4(Class_80133938* r, float d);  // draws a shadow
    void fn_800F9608(int frame, const Vec* eye, const Struct_8018227C_Planes* frustum,
                     Struct_80132914_Zone* cell, Vec_80133D28* opaque, Vec_80133D28* transparent);
    Struct_800FB90C fn_800F97A4();  // adds a cell
    void fn_800FB7C0(Class_80133938* object, const Struct_800FB90C* cell);
    void fn_800FB868(Class_80133938* r, const Struct_800FB90C* cell);
    Struct_80132914_Zone* fn_800FB8C4(unsigned short id);
    Struct_800FB90C fn_800FB90C(Struct_80132914_Zone* cell);
    void fn_800FBA6C(Struct_80132914_Zone* cell, const Struct_8018227C_Planes* frustum);  // draws a cell

    Vec unk0;  // the eye
    Vec_80133D28* unkC;  // opaque
    Vec_80133D28* unk10;  // transparent
    Class_80182020_Free<Struct_800F70E0_Entry>* unk14;
    int unk18;  // frame
    int unk1C;  // portals
    int unk20;  // cells
    Class_800FB5C8* unk24;
    Struct_80132914_Zone* unk28;
    std::vector<Struct_80132914_Zone*> unk2C;  // cells added later
};

#endif
