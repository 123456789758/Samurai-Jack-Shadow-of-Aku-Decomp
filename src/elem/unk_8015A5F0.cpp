#line 2 "c:/ad/jack/src/elem/unk_8015A5F0.cpp"
// A stereo sound: a pair of sound channels panned hard left and right, driven together; its pan
// moves their volumes. All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

// A sound channel (elem/mud/gamecube/soundchan.cpp)
class Class_801525B8 {
public:
    virtual ~Class_801525B8() {}
    virtual void fn_80151C50(float in, float attack, float sustain, float out) = 0;  // the envelope
    virtual void fn_801508EC() = 0;  // starts
    virtual void fn_80150B20() = 0;  // fades out
    virtual void fn_80151D74() = 0;  // stops
    virtual int fn_80151A5C() = 0;   // playing
    virtual void fn_80151DFC() = 0;  // pauses
    virtual void fn_80151E68() = 0;  // resumes
    virtual int fn_80151A64() = 0;   // paused
    virtual void fn_80151EF0(float db) = 0;     // volume
    virtual void fn_80151F7C(float pan) = 0;    // pan
    virtual void fn_80150C58(float a, float b) = 0;
    virtual void fn_80152068(float pitch) = 0;  // pitch
    virtual void fn_801520F4(const Vec& p) = 0;  // position
    virtual void fn_8015218C(float d) = 0;  // the distance it starts to fade at
    virtual void fn_80152214(float d) = 0;  // the distance it is gone at
    virtual void fn_8015229C() = 0;  // releases it
};

class Class_8015A680 : public Class_801525B8 {
public:
    Class_8015A680(Class_801525B8* left, Class_801525B8* right);
    virtual void fn_80151C50(float in, float attack, float sustain, float out)
    {
        unk4->fn_80151C50(in, attack, sustain, out);
        unk8->fn_80151C50(in, attack, sustain, out);
    }
    virtual void fn_801508EC()
    {
        unk4->fn_801508EC();
        unk8->fn_801508EC();
    }
    virtual void fn_80150B20()
    {
        unk4->fn_80150B20();
        unk8->fn_80150B20();
    }
    virtual void fn_80151D74()
    {
        unk4->fn_80151D74();
        unk8->fn_80151D74();
    }
    virtual int fn_80151A5C()
    {
        int r = 0;
        if (unk4->fn_80151A5C() || unk8->fn_80151A5C()) {
            r = 1;
        }
        return r;
    }
    virtual void fn_80151DFC()
    {
        unk4->fn_80151DFC();
        unk8->fn_80151DFC();
    }
    virtual void fn_80151E68()
    {
        unk4->fn_80151E68();
        unk8->fn_80151E68();
    }
    virtual int fn_80151A64() { return unk4->fn_80151A64(); }
    virtual void fn_80151EF0(float db)
    {
        unkC = db;
        fn_8015AB80();
    }
    virtual void fn_80151F7C(float pan)
    {
        unk10 = log10f(fn_80194800_inline6((1.0f - pan) * 0.5f)) * 20.0f;
        unk14 = log10f(fn_80194800_inline6((pan + 1.0f) * 0.5f)) * 20.0f;
        fn_8015AB80();
    }
    virtual void fn_80150C58(float a, float b)
    {
        // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
        // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x564`
        // where ours has `bge fn_80150C58__14Class_8015A680ff+0x20` near the call to
        // Class_8015A680::fn_8015AB80.
        float m = a;
        if (a < b) {
            m = b;
        }
        unk10 = a - m;
        unkC = m;
        unk14 = b - m;
        fn_8015AB80();
    }
    virtual void fn_80152068(float pitch)
    {
        unk4->fn_80152068(pitch);
        unk8->fn_80152068(pitch);
    }
    virtual void fn_801520F4(const Vec& p)
    {
        fn_801969F4("Stereo sounds can't be 3d positioned.");
    }
    virtual void fn_8015218C(float d)
    {
        fn_801969F4("Stereo sounds can't be 3d positioned.");
    }
    virtual void fn_80152214(float d)
    {
        fn_801969F4("Stereo sounds can't be 3d positioned.");
    }
    virtual void fn_8015229C()
    {
        unk4->fn_8015229C();
        unk8->fn_8015229C();
        delete this;
    }
    void fn_8015AB80();  // passes the volumes on

    Class_801525B8* unk4;  // left
    Class_801525B8* unk8;  // right
    float unkC;   // volume (dB)
    float unk10;  // the left one's, relative to it
    float unk14;  // the right one's
};

void Class_8015A680::fn_8015AB80()
{
    unk4->fn_80151EF0(unkC + unk10);
    unk8->fn_80151EF0(unkC + unk14);
}

Class_8015A680::Class_8015A680(Class_801525B8* left, Class_801525B8* right) : unk4(left), unk8(right)
{
    left->fn_80151F7C(-1.0f);
    right->fn_80151F7C(1.0f);
}

Class_801525B8* fn_8015AD40(Class_801525B8* left, Class_801525B8* right)
{
    return new Class_8015A680(left, right);
}
