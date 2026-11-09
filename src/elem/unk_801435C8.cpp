#line 2 "c:/ad/jack/src/elem/unk_801435C8.cpp"
// Sound instances: fn_8014458C takes one off the free list for a sound and its volume control,
// and a timer task updates the playing ones every frame: a sound gets a voice while it is
// audible and its settings changed since the last frame are passed on to the voice. A listener
// on movable memory stops sounds whose data is about to move. Also the five volume controls.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/unk_801435C8.h"
#include "elem/bent/circular.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

extern "C" long long OSGetTime();

// Sound data (a 'sdta' resource, elem/mud/gamecube/soundchan.cpp)
struct Struct_801500D4_Data {
    int unk0;
    unsigned char unk4;  // format
    unsigned char unk5;  // channels
};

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

Class_801525B8* fn_80152314(const Struct_801500D4_Data* d, Class_800F0518* c, int loop, int is3D);
int fn_80152480();        // sound is on
const Vec& fn_8015250C();  // the listener's position

// A volume control (elem/mud/audioducking.cpp)
class Class_800F05D8 {
public:
    Class_800F05D8(Class_800F0518* c = 0);
    ~Class_800F05D8();
    void fn_800F0654(Class_800F0518* c);
    void fn_800F06C8(float v);
    float fn_800F0728();

    char unk0[0xC];
};

Class_800F0518* fn_800F03EC(int i);
Class_800F0518* fn_800F0344();

// A stopwatch (elem/bent/timer.cpp)
class Class_80193504 {
public:
    Class_80193504() { unk0 = OSGetTime(); }
    float fn_80193504();  // seconds since it was started

    long long unk0;
};

// A sound instance (the interface is at 0x8)
class Class_80143BA0 : public Class_80182020, public Class_801452A8 {
public:
    virtual int fn_80144954() { return (unk14 >> 15) & 1; }
    virtual int fn_80144960() { return (unk14 >> 17) & 1; }
    virtual void fn_8014496C(float in, float attack, float sustain, float out)
    {
        unk1C.fn_801452DC(in, attack, sustain, out);
        unk14 |= 1;
    }
    virtual Struct_801452DC fn_801449A8()
    {
        // NON-MATCHING: first draft
        return unk1C;
    }
    virtual void fn_801449D4(float db)
    {
        // NON-MATCHING: first draft
        float v = -100.0f;
        if (db > -100.0f) {
            v = 0.0f;
            if (db < 0.0f) {
                v = db;
            }
        }
        unk2C = v;
        unk14 |= 2;
    }
    virtual float fn_80144A10() { return unk2C; }
    virtual void fn_80144A18(float pitch)
    {
        unk30 = pitch;
        unk14 |= 4;
    }
    virtual void fn_80144A2C(float pan)
    {
        // NON-MATCHING: first draft
        float v = -1.0f;
        if (pan > -1.0f) {
            v = 1.0f;
            if (pan < 1.0f) {
                v = pan;
            }
        }
        unk34 = v;
        unk14 |= 0x10;
    }
    virtual void fn_80144A68(float d)
    {
        // NON-MATCHING: first draft
        if (!(d >= 0.0f)) {
            d = 0.0f;
        }
        unk50 = d;
        unk14 |= 0x20;
    }
    virtual void fn_80144A94(float d)
    {
        // NON-MATCHING: first draft
        if (!(d >= 0.0f)) {
            d = 0.0f;
        }
        unk54 = d;
        unk14 |= 0x40;
    }
    virtual void fn_80144AC0(float t) { unk58 = t; }
    virtual void fn_80144AC8(float t) { unk5C = t; }
    virtual void fn_80144AD0(const Vec& p)
    {
        unk38 = p;
        unk14 |= 0x80;
    }
    virtual void fn_80144AFC(const Vec& v)
    {
        unk44 = v;
        unk14 |= 0x100;
    }
    virtual void fn_80144B28()
    {
        unk18 = -1.0f;
        unk14 = (unk14 | 0x1000) & ~0x2000;
    }
    virtual void fn_80144B48(float t)
    {
        unk18 = t;
        unk14 &= ~0x3000;
    }
    virtual void fn_80144B5C()
    {
        unk18 = -1.0f;
        unk14 = (unk14 | 0x2000) & ~0x1000;
    }
    virtual int fn_80144B7C()
    {
        if (unk14 & 0x2000) {
            return 0;
        }
        return unk18 != -1.0f || (unk14 & 0x11000) != 0;
    }
    virtual void fn_80144BC0() { unk14 |= 0x100000; }
    virtual void fn_80144BD0() { unk14 &= ~0x100000; }
    virtual int fn_80144BE0() { return (unk14 >> 20) & 1; }
    virtual void fn_80144BEC() { unk14 |= 0x40000; }

    void fn_80143BA0(float dt);  // update
    void fn_80144430(float dt);  // fades in or out with the distance
    int fn_80144FC0(const Struct_801500D4_Data* d, Class_800F0518* c, int loop, int is3D);
    int fn_80145084();  // in range
    void fn_80145124();  // releases the voice

    const Struct_801500D4_Data* unkC;
    Class_800F0518* unk10;
    // 0x1 envelope, 0x2 volume, 0x4 pitch, 0x10 pan, 0x20/0x40 distances, 0x80 position,
    // 0x100 velocity changed; 0x1000 to start, 0x2000 to stop, 0x8000 3D, 0x10000 started,
    // 0x20000 looped, 0x40000 released when it ends, 0x100000 paused
    unsigned long unk14;
    float unk18;  // the time until it starts, or -1
    Struct_801452DC unk1C;
    float unk2C;  // volume (dB)
    float unk30;  // pitch
    float unk34;  // pan
    Vec unk38;    // position
    Vec unk44;    // velocity
    float unk50;
    float unk54;
    float unk58;  // fade in time
    float unk5C;  // fade out time
    float unk60;  // fade
    Class_801525B8* unk64;
};

// The sound instances: playing ones and free ones
class Class_80143A28 {
        // NON-MATCHING: first draft
public:
    ~Class_80143A28();
    Class_80143BA0* fn_80144E60(const Struct_801500D4_Data* d, Class_800F0518* c, int loop, int is3D);
    void fn_80144F48(Class_80143BA0* s);

    Class_8018BE6C_List unk0;  // playing
    Class_8018BE6C_List unk8;  // free
    int unk10;  // 3D ones
    int unk14;  // others
};

// Updates the sounds every frame
class Class_80144C1C : public Class_80191558 {
public:
    Class_80144C1C();
    virtual void fn_801916B8();

    Class_80193504 unk18;
    float unk20;  // the time of the last update
};

// Holds movable memory while a sound plays from it
class Class_801438F0 : public Class_8018C4F8 {
public:
    virtual int fn_8018C664(Class_8018C5B0* obj);
    virtual ~Class_801438F0()
    {
        // NON-MATCHING: first draft
    }
};

// The volume controls: the master volume and four others
class Class_80144CC0 {
public:
    Class_80144CC0();

    Class_800F05D8 unk0;
    Class_800F05D8 unkC[4];
};

Class_80143A28 lbl_8035C708;
Class_80144C1C lbl_8035C720;
Class_801438F0 lbl_8035C748;
Class_80144CC0 lbl_8035C754;
int lbl_8035C790[20];  // the sounds started this frame
int lbl_803BF16C = 0;

static inline Class_80143BA0* fn_80143A28_inline(Class_80182020* list)  // takes one off a list
{
    Class_80182020* node = list->next;
    if (node->empty()) {
        return 0;
    }
    fn_80182258(node);
    return static_cast<Class_80143BA0*>(node);
}

Class_80144C1C::Class_80144C1C() : Class_80191558(fn_80192DE8(), 0x11) {}

Class_80144CC0::Class_80144CC0()
{
    unk0.fn_800F0654(fn_800F0344());
    for (int i = 0; i <= 3; i++) {
        unkC[i].fn_800F0654(fn_800F03EC(i));
    }
}

void fn_80144D54(float v)
{
    lbl_8035C754.unk0.fn_800F06C8(v);
}

void fn_80144D7C(unsigned long i, float v)
{
    if (i <= 3) {
        lbl_8035C754.unkC[i].fn_800F06C8(v);
    }
}

float fn_80144DB4(unsigned long i)
{
    float v;
    if (i <= 3) {
        v = lbl_8035C754.unkC[i].fn_800F0728();
    } else {
        v = 0.0f;
    }
    return v;
}

void fn_80144DF8(const void* p, unsigned long size)
{
    if (fn_80143878(p, size)) {
        fn_801969F4("That is bad.");
    }
}

void fn_80144E30(int* counts)
{
    // NON-MATCHING: first draft
    int* n3D = counts;
    int* n = counts + 1;
    if (n3D) {
        *n3D = lbl_8035C708.unk10;
    }
    if (n) {
        *n = lbl_8035C708.unk14;
    }
}

Class_80143BA0* Class_80143A28::fn_80144E60(const Struct_801500D4_Data* d, Class_800F0518* c, int loop, int is3D)
{
    Class_80143BA0* s = fn_80143A28_inline(&unk8);
    if (!s) {
        s = new Class_80143BA0;
    }
    if (s->fn_80144FC0(d, c, loop, is3D)) {
        fn_801821CC(&unk0, s);
        if (is3D) {
            unk10++;
        } else {
            unk14++;
        }
        return s;
    }
    fn_801821CC(&unk8, s);
    return 0;
}

void Class_80143A28::fn_80144F48(Class_80143BA0* s)
{
    if (s->fn_80144954()) {
        unk10--;
    } else {
        unk14--;
    }
    fn_801821CC(&unk8, s);
}

void Class_80144C1C::fn_801916B8()
{
    // NON-MATCHING: first draft
    float t = unk18.fn_80193504();
    float dt = t - unk20;
    unk20 = t;
    lbl_803BF16C = 0;
    Class_8018BE6C_It it;
    for (it = lbl_8035C708.unk0.begin(); it != lbl_8035C708.unk0.end();) {
        Class_8018BE6C_It next = it;
        ++next;
        static_cast<Class_80143BA0&>(*it).fn_80143BA0(dt);
        it = next;
    }
    if (lbl_8035C708.unk0.begin() == lbl_8035C708.unk0.end()) {
        fn_80182258(&lbl_8035C748);
    } else {
        unkC = unk8->unk0 + 1;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
}

void fn_801436D0()
{
    Class_8018BE6C_It it;
    for (it = lbl_8035C708.unk0.begin(); it != lbl_8035C708.unk0.end(); ++it) {
        if (static_cast<Class_80143BA0&>(*it).fn_80144B7C()) {
            static_cast<Class_80143BA0&>(*it).fn_80144B5C();
        }
    }
}

void fn_80143778()
{
    Class_8018BE6C_It it;
    for (it = lbl_8035C708.unk0.begin(); it != lbl_8035C708.unk0.end(); ++it) {
        static_cast<Class_80143BA0&>(*it).fn_80144BC0();
    }
}

void fn_801437F8()
{
    Class_8018BE6C_It it;
    for (it = lbl_8035C708.unk0.begin(); it != lbl_8035C708.unk0.end(); ++it) {
        static_cast<Class_80143BA0&>(*it).fn_80144BD0();
    }
}

int fn_80143878(const void* p, unsigned long size)
{
    const char* end = (const char*)p + size;
    Class_8018BE6C_It it;
    for (it = lbl_8035C708.unk0.begin(); it != lbl_8035C708.unk0.end(); ++it) {
        const void* d = static_cast<Class_80143BA0&>(*it).unkC;
        if (d >= p && d < end) {
            return 1;
        }
    }
    return 0;
}

int Class_801438F0::fn_8018C664(Class_8018C5B0* obj)
{
    int ok = 1;
    Class_8018BE6C_It it;
    for (it = lbl_8035C708.unk0.begin(); it != lbl_8035C708.unk0.end(); ++it) {
        unsigned long d = (unsigned long)static_cast<Class_80143BA0&>(*it).unkC;
        if (d >= (unsigned long)obj->fn_8018C5B0_inline2() &&
            d < (unsigned long)obj->fn_8018C5B0_inline2() + obj->fn_8018C5B0_inline3()) {
            if (static_cast<Class_80143BA0&>(*it).fn_80144B7C()) {
                ok = 0;
                Struct_801452DC e = static_cast<Class_80143BA0&>(*it).fn_801449A8();
                static_cast<Class_80143BA0&>(*it).fn_8014496C(e.unk0, e.unk4, e.unk8, 0.0f);
                static_cast<Class_80143BA0&>(*it).fn_80144B5C();
            }
        }
    }
    return ok;
}

Class_80143A28::~Class_80143A28()
{
    Class_8018BE6C_It it;
    for (it = unk0.begin(); it != unk0.end(); ++it) {
    }
    for (it = unk8.begin(); it != unk8.end(); ++it) {
    }
    Class_80143BA0* s;
    while ((s = fn_80143A28_inline(&unk8)) != 0) {
        delete s;
    }
    while ((s = fn_80143A28_inline(&unk0)) != 0) {
        delete s;
    }
}

void Class_80143BA0::fn_80143BA0(float dt)
{
    // NON-MATCHING: first draft
    if (unk14 & 0x2000) {
        unk14 &= ~0x12000;
    }
    if (unk18 >= 0.0f && !fn_80144BE0()) {
        unk18 -= dt;
        if (unk18 <= 0.0f) {
            unk18 = -1.0f;
            unk14 |= 0x1000;
        }
    }
    if (unk14 & 0x1000) {
        if (!(unk14 & 0x10000)) {
            unk60 = fn_80145084() ? 1.0f : 0.0f;
            if (unk60 != 0.0f && !(unk14 & 0x20000)) {
                // a sound that doesn't loop starts at most twice in a frame
                int n = 0;
                for (int i = 0; i < lbl_803BF16C; i++) {
                    if (lbl_8035C790[i] == (int)unkC) {
                        n++;
                    }
                }
                if (n > 1) {
                    unk14 &= ~0x1000;
                    return;
                }
            }
            if (lbl_803BF16C <= 19) {
                lbl_8035C790[lbl_803BF16C++] = (int)unkC;
                unk14 = (unk14 | 0x10000) & ~0x1000;
            }
        } else {
            unk14 &= ~0x1000;
        }
    }
    if (fn_80144BE0()) {
        if (unk64 && !unk64->fn_80151A64()) {
            unk64->fn_80151DFC();
        }
        return;
    }
    if (unk14 & 0x10000) {
        if (unk2C > -100.0f && (unk60 > 0.0f || fn_80145084())) {
            if (unk64) {
                if (!unk64->fn_80151A5C()) {
                    if (!(unk14 & 0x20000)) {
                        fn_80145124();
                        unk14 &= ~0x10000;
                        unk14 &= ~0x1F7;
                        return;
                    }
                    goto start;
                }
                if (fn_80144954()) {
                    fn_80144430(dt);
                }
                if (unk14 & 0x1F7) {
                    if (unk14 & 0x1) {
                        unk64->fn_80151C50(unk1C.unk0, unk1C.unk4, unk1C.unk8, unk1C.unkC);
                    }
                    if (unk14 & 0x10) {
                        unk64->fn_80151F7C(unk34);
                    }
                    if (unk14 & 0x20) {
                        unk64->fn_8015218C(unk50);
                    }
                    if (unk14 & 0x40) {
                        unk64->fn_80152214(unk54);
                    }
                    if (unk14 & 0x80) {
                        unk64->fn_801520F4(unk38);
                    }
                    if (unk14 & 0x2) {
                        if (unk60 != 1.0f) {
                            unk64->fn_80151EF0(log10f(unk60) * 20.0f + unk2C);
                        } else {
                            unk64->fn_80151EF0(unk2C);
                        }
                    }
                    if (unk14 & 0x4) {
                        unk64->fn_80152068(unk30);
                    }
                }
                if (unk64->fn_80151A64()) {
                    unk64->fn_80151E68();
                }
            } else {
                unk64 = fn_80152314(unkC, unk10, fn_80144960(), fn_80144954());
                if (!unk64) {
                    unk14 &= ~0x10000;
                    return;
                }
            start:
                unk64->fn_80151C50(unk1C.unk0, unk1C.unk4, unk1C.unk8, unk1C.unkC);
                if (unk60 != 1.0f) {
                    unk64->fn_80151EF0(log10f(unk60) * 20.0f + unk2C);
                } else {
                    unk64->fn_80151EF0(unk2C);
                }
                unk64->fn_80152068(unk30);
                if (fn_80144954()) {
                    unk64->fn_8015218C(unk50);
                    unk64->fn_80152214(unk54);
                    unk64->fn_801520F4(unk38);
                } else {
                    unk64->fn_80151F7C(unk34);
                }
                if (unk64->fn_80151A64()) {
                    unk64->fn_80151E68();
                }
                unk64->fn_801508EC();
                if (!unk64->fn_80151A5C()) {
                    fn_80145124();
                    unk14 &= ~0x10000;
                }
            }
        } else {
            if (unk64) {
                unk64->fn_80150B20();
                if (unk64->fn_80151A64()) {
                    unk64->fn_80151E68();
                }
                fn_80145124();
            }
            if (!fn_80144960()) {
                unk14 &= ~0x10000;
            }
        }
        unk14 &= ~0x1F7;
    } else {
        if (unk64) {
            if (unk64->fn_80151A64()) {
                unk64->fn_80151E68();
            }
            unk64->fn_80150B20();
            fn_80145124();
        }
        unsigned long flags = unk14;
        unk14 = flags & ~0x1F7;
        if (flags & 0x40000) {
            unkC = 0;
            lbl_8035C708.fn_80144F48(this);
        }
    }
}

void Class_80143BA0::fn_80144430(float dt)
{
    // NON-MATCHING: first draft
    int audible;
    if (fn_80144954()) {
        const Vec& l = fn_8015250C();
        float dx = unk38.unk0 - l.unk0;
        float dy = unk38.unk4 - l.unk4;
        float dz = unk38.unk8 - l.unk8;
        audible = dx * dx + dy * dy + dz * dz < unk54 * unk54;
    } else {
        audible = 1;
    }
    if (audible) {
        if (unk60 < 1.0f) {
            if (unk58 <= 0.01f) {
                unk60 = 1.0f;
            } else {
                unk60 += 1.0f / unk58 * dt;
                if (unk60 >= 1.0f) {
                    unk60 = 1.0f;
                }
            }
            unk14 |= 2;
        }
    } else {
        if (unk60 > 0.0f) {
            if (unk5C <= 0.01f) {
                unk60 = 0.0f;
            } else {
                unk60 -= 1.0f / unk5C * dt;
                if (unk60 <= 0.0f) {
                    unk60 = 0.0f;
                }
            }
            unk14 |= 2;
        }
    }
}

Class_801452A8* fn_8014458C(const Struct_801500D4_Data* d, unsigned long flags, Class_800F0518* c)
{
    if (!fn_80152480()) {
        return 0;
    }
    if (!c) {
        c = fn_800F03EC(flags & 0xF);
    }
    int is3D = (flags >> 5) & 1;
    int loop = (flags >> 4) & 1;
    if (is3D && d->unk5 != 1) {
        return 0;
    }
    if (lbl_8035C708.unk0.begin() == lbl_8035C708.unk0.end()) {
        lbl_8035C720.fn_80191558_inline6();
        fn_8018C670(&lbl_8035C748);
    }
    return lbl_8035C708.fn_80144E60(d, c, loop, is3D);
}

int Class_80143BA0::fn_80144FC0(const Struct_801500D4_Data* d, Class_800F0518* c, int loop, int is3D)
{
    // NON-MATCHING: first draft
    unkC = d;
    unk10 = c;
    unsigned long f = 0;
    if (is3D) {
        f |= 0x8000;
    }
    if (loop) {
        f |= 0x20000;
    }
    unk14 = f;
    unk18 = -1.0f;
    unk1C.unk0 = 0.0f;
    unk1C.unkC = 0.0f;
    unk1C.unk4 = 0.0f;
    unk1C.unk8 = 0.0f;
    unk2C = 0.0f;
    unk34 = 0.0f;
    unk38.unk0 = 0.0f;
    unk38.unk8 = 0.0f;
    unk38.unk4 = 0.0f;
    unk44.unk0 = 0.0f;
    unk44.unk8 = 0.0f;
    unk44.unk4 = 0.0f;
    unk30 = 0.0f;
    unk50 = 15.0f;
    unk54 = 100.0f;
    unk58 = 0.25f;
    unk60 = 1.0f;
    unk64 = 0;
    unk5C = 1.0f;
    return 1;
}

int Class_80143BA0::fn_80145084()
{
    // NON-MATCHING: first draft
    if (!fn_80144954()) {
        return 1;
    }
    const Vec& l = fn_8015250C();
    float dx = unk38.unk0 - l.unk0;
    float dy = unk38.unk4 - l.unk4;
    float dz = unk38.unk8 - l.unk8;
    return dx * dx + dy * dy + dz * dz < unk54 * unk54;
}

void Class_80143BA0::fn_80145124()
{
    unk64->fn_8015229C();
    unk64 = 0;
}

Class_801452A8* fn_80145170(const Struct_801500D4_Data* d, unsigned long flags, Class_800F0518* c, const Vec& p)
{
    Class_801452A8* s = fn_8014458C(d, flags, c);
    if (s) {
        if (s->fn_80144954()) {
            s->fn_80144AD0(p);
        }
        s->fn_80144B28();
    }
    return s;
}

int fn_801451FC(const Struct_801500D4_Data* d, unsigned long flags, Class_800F0518* c, const Vec& p)
{
    Class_801452A8* s = fn_8014458C(d, flags, c);
    if (s) {
        if (s->fn_80144954()) {
            s->fn_80144AD0(p);
        }
        s->fn_80144B28();
        s->fn_80144BEC();
        return 1;
    }
    return 0;
}

void Struct_801452DC::fn_801452DC(float in, float attack, float sustain, float out)
{
    unk0 = in;
    unk4 = attack;
    unk8 = sustain;
    unkC = out;
}
