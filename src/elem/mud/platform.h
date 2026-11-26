#ifndef ELEM_MUD_PLATFORM_H
#define ELEM_MUD_PLATFORM_H
// A platform (elem/mud/platform.cpp): a simulated object made of level sectors and a collision
// mesh, which follows a matrix and tells a listener when things touch it. Creators for kinds of
// platforms are registered by the first word of the surface name. All names are placeholders (see
// CLAUDE.md).
#include <map>
#include "elem/unk_80149CAC.h"
#include "elem/bent/vallocator.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/mud/unk_801362A4.h"

// What a platform tells its listener
struct Struct_8012988C {
    int unk0;  // type: 0, 1, 2 (touched), 3 (left), 12
    Class_80149CAC* unk4;  // the other object
    float unk8;
    union {
        int i;
        float f;
    } unkC;
    union {
        int i;
        float f;
    } unk10;
    float unk14;
};

// A platform's listener
class Class_80129B78 {
public:
    virtual ~Class_80129B78() {}
    virtual void fn_v01(const Struct_8012988C* e) = 0;
};

// How a platform is made
struct Struct_8012742C {
    const char* unk0;  // the surface's name
    Class_80129B78* unk4;  // listener
    int unk8;  // number of parts
    const void* unkC;  // the parts (0x44 bytes each)
    unsigned long unk10;  // the mask of what it collides with
    const void* unk14;  // the collision mesh
    int unk18;  // it belongs to an instance
    Class_80194548* unk1C;  // what to allocate it from
};

// Its collision settings
struct Struct_8012883C {
    Struct_8012883C() {}
    Struct_8012883C(unsigned long flags) : unk0(flags), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

    unsigned long unk0;  // flags (8: it moves what stands on it)
    Vec unk4;  // the speed it moves them with
    const char* unk10;  // the surface's name
};

// A ray (segment) against a simulated object
struct Struct_80126684_Seg {
    Class_80149CAC* unk0;  // who asks
    float unk4;  // nonzero: it moves with the platforms
    float unk8;  // radius
    char unkC[0x4];
    float unk10;  // the vertical scale of the result
    float unk14;  // the vertical scale of the normal
    unsigned long unk18;  // what it collides with
    Vec unk1C;  // start
    Vec unk28;  // end
    Vec unk34;
    Vec unk40;
};

// A hit
struct Struct_80126684_Hit {
    Vec unk0;  // position
    Vec unkC;  // normal
    float unk18;
    float unk1C;
    Struct_8012883C unk20;  // the surface (its speed is replaced by the velocity there)
    char unk34[0xC];
    Vec unk40;  // the velocity of the hit point
};

// A matrix and its inverse
struct Struct_80126214_Pair {
    Struct_80126214_Pair() {}
    Struct_80126214_Pair(const Mat& a, const Mat& b) : unk0(a), unk40(b) {}

    Mat unk0;
    Mat unk40;  // inverse
};

// Something that keeps lists of renderables (a cell of the level)
class Class_8012653C_Zone : public Class_801960B8 {
public:
    virtual ~Class_8012653C_Zone();
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();
    virtual void fn_v06();
    virtual void fn_v07();
    virtual void fn_v08(Class_80133938* r);  // adds a renderable
    virtual void fn_v09(Class_80133938* r);  // removes it
};

// A reference to a list's owner that unlinks itself
class Class_80126214_Ref : public Class_801960B8_Child {
public:
    Class_80126214_Ref()
    {
        unk0 = 0;
        unk4 = 0;
    }
    ~Class_80126214_Ref()
    {
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
    }
};

class Class_80126214;
typedef Class_80126214* (*Func_80126214)(const Struct_8012742C* p);

class Class_80126214 : public Class_80149CAC {
public:
    Class_80126214(const Struct_8012742C* p);
    virtual ~Class_80126214();
    virtual void fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell);
    virtual Vec fn_8014A8BC(const Vec& p) const;
    virtual Vec fn_8014A8DC(const Vec& p) const;
    virtual Quat fn_8014A354() const;
    virtual Vec fn_8014A37C() const;
    virtual Vec fn_8014A398(const Vec& p) const;
    virtual int fn_8014A3C8();
    virtual int fn_8014A8A4(const void* seg, void* hit);
    virtual int fn_8014A8B4(int a, void* b, int c, void* d);
    virtual int fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out);
    virtual void fn_8014A464(const void* e);
    virtual void fn_8012653C(Class_801960B8* list);  // the zone it is drawn in
    virtual void fn_80128440(float f);
    virtual void fn_80128220(float x, float y, float z, float w);
    virtual void fn_8012883C(const Struct_8012883C* p);
    virtual Struct_8012883C fn_801282C4() const;
    virtual int fn_80128958();

    static Class_80126214* fn_8012742C(const Struct_8012742C* p);  // makes one
    inline void fn_80128204(Class_8013830C*& sectors, int& n) const;
    inline Class_80194548* fn_80128218() const;
    inline void fn_80128258(Mat& m) const;
    inline void fn_801282FC(float f);
    inline float fn_80128304() const;
    void fn_80126F84(const Mat& m);
    void fn_801283A0(const std::map<const void*, void*>& remap, int a);
    void fn_80128408(float f);
    void fn_801284C0(float scale);
    void fn_80128690(const void* zones);
    void fn_8012891C();

    Struct_80126214_Pair unk90;   // its matrix
    Struct_80126214_Pair unk110;  // the one of the frame before
    int unk190;  // the frame unk110 is from
    unsigned long unk194;  // the mask of what it collides with
    Struct_8012883C unk198;
    Class_80129B78* unk1AC;  // listener
    float unk1B0;  // nonzero: it turns what stands on it at this speed
    const void* unk1B4;  // the collision mesh
    Class_80194548* unk1B8;  // what it was allocated from
    int unk1BC;  // number of sectors
    Class_8013830C* unk1C0;
    Class_80126214_Ref unk1C4;  // the zone it is drawn in
    int unk1CC;
};

// The inline members, in the order platform.cpp emits them (after a copy of
// Class_80039DD0::fn_80039DD0)
inline void Class_80126214::fn_80128204(Class_8013830C*& sectors, int& n) const
{
    sectors = unk1C0;
    n = unk1BC;
}

inline Class_80194548* Class_80126214::fn_80128218() const
{
    return unk1B8;
}

inline void Class_80126214::fn_80128220(float x, float y, float z, float w) {}

inline Quat Class_80126214::fn_8014A354() const
{
    return Quat(unk90.unk0);
}

inline void Class_80126214::fn_80128258(Mat& m) const
{
    m = unk90.unk0;
}

inline Struct_8012883C Class_80126214::fn_801282C4() const
{
    // NON-MATCHING: first draft
    return unk198;
}

inline void Class_80126214::fn_801282FC(float f)
{
    unk1B0 = f;
}

inline float Class_80126214::fn_80128304() const
{
    return unk1B0;
}

// Allocates a T from an allocator (first copy in jackmain/unk_8008B878.cpp)
template <class T, class A>
T* fn_8008D688(Class_80194548* a, const A* arg)
{
    void* p = a->allocate(sizeof(T));
    if (!p) {
        return 0;
    }
    return new (p) T(arg);
}

#endif
