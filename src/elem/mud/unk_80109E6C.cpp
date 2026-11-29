#line 2 "c:/ad/jack/src/elem/mud/unk_80109E6C.cpp"
// The terrain as a simulated object: raycasts against the terrain inside a fixed box. All names
// are placeholders (see CLAUDE.md).
#include <new>
#include "elem/unk_80149CAC.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "elem/bent/unk_8017CF2C.h"

ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);

struct Struct_803C020C {
    char unk0[0xF8];
    void* unkF8;  // the simulation
};

extern Struct_803C020C* lbl_803C020C;

// A ray (segment)
struct Struct_80109E6C {
    char unk0[0x8];
    float unk8;
    char unkC[0x4];
    float unk10;
    float unk14;
    unsigned long unk18;
    Vec unk1C;  // start
    Vec unk28;  // end
    Vec unk34;
    Vec unk40;
};

// What was hit (Struct_8012883C in elem/mud/platform.h)
struct Struct_80109E6C_Surface {
    Struct_80109E6C_Surface(unsigned long flags) : unk0(flags), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

    unsigned long unk0;  // flags
    Vec unk4;
    const char* unk10;
};

// A hit
struct Struct_80109E6C_Hit {
    Vec unk0;     // position
    Vec unkC;     // normal
    float unk18;
    float unk1C;
    Struct_80109E6C_Surface unk20;
    char unk34[0xC];
    Vec unk40;  // the velocity of the hit point
};

// The objects that are deleted at the end of the frame (elem/unk_8014AA04.cpp)
class Class_8014AA04 {
public:
    void fn_8014AA04(Class_80149CAC* o);  // takes it out
    void fn_8014B7DC(Class_80149CAC* o);  // puts it in
};
struct Struct_8016CF20;  // a collision mesh (elem/unk_8016CF20.cpp)
struct Struct_8016D1B0;  // a hit, like Struct_80109E6C_Hit

// To and from the world
struct Struct_8016D1B0_Xform {
    Mat unk0;
    Mat unk40;
};

int fn_8016D1B0(const Struct_8016CF20* mesh, float r, const Vec& a, const Vec& b, const Struct_8016D1B0_Xform* m,
                Struct_8016D1B0* hit, unsigned long flags);
int fn_8016D994(const Struct_8016CF20* mesh, const Class_80039DD0& box, const Struct_8016D1B0_Xform& m, Struct_8016D1B0* out,
                unsigned long flags);
int fn_8016E138(const Struct_8016CF20* mesh, const Vec& p, Struct_8016D1B0* hit, unsigned long flags);

// The same in elem/mud/platform.cpp: the constant scales are copied into registers
static inline void fn_8014A8A4_inline(float m[4][4], float x, float y, float z)
{
    PSMTX44Scale(m, x, y, z);
}

static Class_80039DD0 lbl_8035AA44(Vec(-8000.0f, -8000.0f, -8000.0f), Vec(8000.0f, 8000.0f, 8000.0f));

class Class_8010A38C : public Class_80149CAC {
public:
    Class_8010A38C(void* terrain);
    virtual ~Class_8010A38C();
    virtual Vec fn_8014A2F0() const;
    virtual Quat fn_8014A354() const;
    virtual int fn_8014A8A4(const void* seg, void* hit);
    virtual int fn_8014A8B4(int a, void* b, int c, void* d);
    virtual int fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out);
    virtual void fn_8014A464(const void* e);

    const Struct_8016CF20* unk90;  // terrain
    char unk94[0x4];
};

static inline Vec fn_8014A8A4_inline2() { return Vec(0.0f, 0.0f, 1.0f); }  // up

int Class_8010A38C::fn_8014A8A4(const void* p, void* q)
{
    // NON-MATCHING: the axis scaling loads in another register order
    const Struct_80109E6C* seg = (const Struct_80109E6C*)p;
    Struct_80109E6C_Hit* hit = (Struct_80109E6C_Hit*)q;
    if (!lbl_8035AA44.fn_8017E7B0(seg->unk1C) || !lbl_8035AA44.fn_8017E7B0(seg->unk28)) {
        hit->unk0 = seg->unk1C;
        hit->unkC = fn_8014A8A4_inline2();
        hit->unk18 = 0.0f;
        hit->unk1C = 0.0f;
        hit->unk20 = Struct_80109E6C_Surface(seg->unk18 | 0x8000);
        hit->unk40.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
        return 1;
    }
    if (!unk90) {
        return 0;
    }
    Struct_8016D1B0_Xform x;
    fn_8014A8A4_inline(x.unk0.unk0, 1.0f, 1.0f, seg->unk14);
    fn_8014A8A4_inline(x.unk40.unk0, 1.0f, 1.0f, seg->unk10);
    if (!fn_8016D1B0(unk90, seg->unk8, seg->unk34, seg->unk40, &x, (Struct_8016D1B0*)hit, seg->unk18)) {
        return 0;
    }
    hit->unk0.unk8 *= seg->unk10;
    hit->unkC.unk8 *= seg->unk14;
    float l = hit->unkC.fn_80194800_inline2();
    if (l != 0.0f) {
        hit->unkC *= fn_80194800_inline(l);
    }
    hit->unk40.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    return 1;
}

Class_8010A38C::Class_8010A38C(void* terrain)
{
    fn_8014A8FC(unk88 | 0x20000000);
    unk90 = (const Struct_8016CF20*)terrain;
    ((Class_8017DEF8*)(Struct_80149CAC*)this)->fn_8017DEF8(lbl_8035AA44);
    ((Class_8014AA04*)lbl_803C020C->unkF8)->fn_8014B7DC(this);
}

Class_8010A38C::~Class_8010A38C()
{
    ((Class_8014AA04*)lbl_803C020C->unkF8)->fn_8014AA04(this);
}

void Class_8010A38C::fn_8014A464(const void* e)
{
}

int Class_8010A38C::fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out)
{
    if (!unk90) {
        return 0;
    }
    return fn_8016D994(unk90, *(const Class_80039DD0*)a, *(const Struct_8016D1B0_Xform*)m, (Struct_8016D1B0*)out, mask);
}

int Class_8010A38C::fn_8014A8B4(int a, void* b, int c, void* d)
{
    int r = 0;
    if (unk90) {
        r = fn_8016E138(unk90, *(const Vec*)b, (Struct_8016D1B0*)d, c) > 0;
    }
    return r;
}

Quat Class_8010A38C::fn_8014A354() const
{
    return Quat(0.0f, 0.0f, 0.0f, 1.0f);
}

Vec Class_8010A38C::fn_8014A2F0() const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

Class_80149CAC* fn_8010A528(void* terrain)
{
    return new Class_8010A38C(terrain);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
