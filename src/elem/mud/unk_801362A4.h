#ifndef ELEM_MUD_UNK_801362A4_H
#define ELEM_MUD_UNK_801362A4_H
#pragma interface
// A sector of the level (elem/mud/unk_801362A4.cpp): a mesh with detail levels, drawn with a
// shader that sectors with the same cells, lights and settings share. All names are placeholders
// (see CLAUDE.md).
#include <map>
#include "elem/mud/unk_80132524.h"

class Class_80133C4C;
class Class_801049C8;  // a shader

// The key of a shared shader
struct Struct_801362A4 {
    Struct_801362A4();
    Struct_801362A4(const Struct_801362A4& o);
    ~Struct_801362A4();
    bool fn_801362A4(const Struct_801362A4& o) const;  // equal

    Class_80107BB0_Vec<Class_80139D7C*, 10> unk0;
    int unk2C;
    int unk30;  // lights
    Class_8015EC1C* unk34[5];
    float unk48;
    float unk4C;
    float unk50;
    unsigned long unk54;  // the mesh
    unsigned long unk58;  // frame it was set up in
    unsigned long unk5C;  // frame it was drawn in
    int unk60;  // references
    Class_801049C8* unk64;
};

// A detail level of a sector
struct Struct_80136D00_Level {
    const void* unk0;  // its data
    const void* unk4;  // the mesh
    float unk8;  // the distance it is used up to
};

// What a mesh is drawn with
struct Struct_80137210 {
    short unk0;
    short unk2;
    int unk4;
    int unk8;
    int unkC;
    const void* unk10;
    const void* unk14;
    const Mat* unk18;
    const void* unk1C;
};

class Class_8013830C : public Class_80133938 {
public:
    Class_8013830C();
    virtual ~Class_8013830C();
    virtual int fn_80133928() { return unk104; }
    void fn_801380A0() { unk104 = 1; }
    virtual float fn_8013384C() { return unk138.unk0[unk138.fn_80107BB0_inline4() - 1].unk8; }
    void fn_801380DC(const Mat& m)
    {
        unk78_r |= 0x10000;
        unk98 = m;
        unk100 = 0;
        unk78_r |= 2;
    }
    const Mat& fn_80138164() { return unk98; }
    void fn_8013816C(float f) { unkF8 = f; }
    virtual int fn_80133930() { return unkFC & 1; }
    virtual int fn_801338CC() { return 0; }
    virtual int fn_801338E0()
    {
        if (!unk174) {
            return -2;
        }
        return (int)unk108;
    }
    virtual const Class_80039DD0* fn_v19()
    {
        if (!unk100) {
            unkD8.fn_8017EBC0(unk98, unk7C_r);
            unk100 = 1;
        }
        return &unk7C_r;
    }
    virtual float fn_801338D4() { return unkF8; }
    virtual int fn_80133858(Struct_80132914_Zone**& zones);
    virtual void fn_80133860(float f);
    virtual void fn_80133864(float f);
    virtual void fn_801338E8(const float* view);
    virtual void fn_801338EC(int what, const void* arg);
    virtual void fn_80133924(int what, void* arg);

    void fn_801366E4(const void* data, Class_80133C4C* r, int zones);  // sets it up
    void fn_80136B88(Struct_80132914_Zone** zones, int n);  // sets its zones
    void fn_80138284(const std::map<const void*, void*>& remap);

    Mat unk98;
    Class_80039DD0 unkD8;  // bounds in its own space
    float unkF0;
    float unkF4;
    float unkF8;
    unsigned long unkFC;  // flags: 1 lives in cells
    int unk100;  // the bounds are up to date
    int unk104;
    Struct_801362A4* unk108;  // the shader's key
    int unk10C;
    Class_80107BB0_Vec<Struct_80132914_Zone*, 8> unk110;
    int unk134;
    Class_80107BB0_Vec<Struct_80136D00_Level, 4> unk138;
    int unk16C;
    float unk170;
    const char* unk174;  // the level being drawn
    Struct_80137210 unk178;
};

typedef std::multimap<unsigned long, Struct_801362A4*> Map_801362A4;

// The shared shaders
class Class_801362A4 {
public:
    Class_801362A4();
    ~Class_801362A4() {}
    Struct_801362A4* fn_801363AC(const Struct_801362A4& k);  // finds one
    Struct_801362A4* fn_801364D4(const Struct_801362A4& k);  // makes one

    Map_801362A4 unk0;
    Map_801362A4::iterator unk10;
};

#endif
