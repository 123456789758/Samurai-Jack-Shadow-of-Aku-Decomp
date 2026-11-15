#line 2 "c:/ad/jack/src/elem/mud/unk_800FCC7C.cpp"
// Heading/pitch angles of a direction, and an abstract class with a list of children. All names
// are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_801960B8.h"

extern "C" void PSMTX44Identity(float m[4][4]);

// The heading of a rotation's forward (Y) axis
float fn_800FCC7C(const Quat& q)
{
    Vec v = q.fn_8018EF1C();
    return atan2f(-v.unk0, v.unk4);
}

static inline float fn_800FCCB4_inline(float x)  // reciprocal square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    e = (e * lbl_803BF2F4) * (-(e * e * x - lbl_803BF300));
    return e;
}

// The pitch of a direction
float fn_800FCCB4(const Vec& v)
{
    // NON-MATCHING: first draft (register allocation)
    return asinf(v.unk8 * fn_800FCCB4_inline(v.fn_80194800_inline2()));
}

// The pitch of a rotation's forward axis
float fn_800FCD0C(const Quat& q)
{
    // NON-MATCHING: first draft (register allocation)
    return fn_800FCCB4(q.fn_8018EF1C());
}

// The direction for a heading and a pitch
Vec fn_800FCD74(float heading, float pitch)
{
    float x = -sinf(heading);
    float y = cosf(heading);
    float c = cosf(pitch);
    float z = sinf(pitch);
    return Vec(x * c, y * c, z);
}

class Class_800FCE04 : public Class_801960B8 {
public:
    Class_800FCE04();
    virtual ~Class_800FCE04();
    virtual Vec fn_v01(const Vec& p) = 0;
    virtual void fn_v02() = 0;
    virtual void fn_800FCE6C();
    virtual void fn_800FCE70(const Vec& p, Vec& out, float m[4][4]);
    virtual int fn_800FCEE4();
    virtual const char* fn_800FCEEC();
};

Class_800FCE04::Class_800FCE04()
{
}

Class_800FCE04::~Class_800FCE04()
{
    fn_801960B8();
}

void Class_800FCE04::fn_800FCE6C()
{
}

void Class_800FCE04::fn_800FCE70(const Vec& p, Vec& out, float m[4][4])
{
    out = fn_v01(p);
    PSMTX44Identity(m);
}

int Class_800FCE04::fn_800FCEE4()
{
    return 0;
}

const char* Class_800FCE04::fn_800FCEEC()
{
    return "";
}
