#line 2 "c:/ad/jack/src/elem/unk_80145348.cpp"
// Streamed music: tracks ('musc' entries of "streams.res") are queued by name, read in pieces
// into a buffer and copied from there into the stream's ring buffer in ARAM
// (elem/mud/gamecube/streaming-lowlevel.cpp), with a fade in and out. A timer task runs the
// update every frame. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <string.h>
#include <math.h>
void* operator new[](unsigned int size, const char* file, int line);
#include "elem/bent/circular.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_8018BE6C.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('musc', 2, 8);
ELEM_RESTYPE('mdat', 2, 0x1000);
ELEM_RESTYPE('indx', 4, 8);

extern "C" long long OSGetTime();
extern "C" int fn_8013C274(int x, int align);  // rounds x up
void fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
void fn_80192208(std::string& s, const char* fmt, ...);  // appends

class Class_800F0518;
class Class_8018D108;
struct AXPBADPCM;
Class_800F0518* fn_800F03EC(int i);

// What plays the sound (elem/mud/gamecube/soundchan.cpp)
class Class_800F0518 {
public:
    float fn_800F0518();  // volume (dB)
};

// A resource file (elem/mud/ResourceFile.cpp)
class Class_8013A414 {
public:
    virtual ~Class_8013A414();
    virtual int fn_8013B720();  // state: 0 loading, 1 failed, 2 loaded
    virtual const char* fn_8013B728();  // name
    virtual char* fn_8013B86C();  // data
    virtual void* fn_8013B8FC();
    virtual void fn_8013B904(int offset, void* buf, unsigned long n, void* cb);
    virtual void fn_8013AEF0(void* out);
    virtual void fn_8013A50C();  // releases it
};

Class_8013A414* fn_8013A698(const char* name, unsigned long flags, int wait, Class_8018D108* pool);

// An entry of a resource file's directory
struct Struct_8016F43C {
    int unk0;
    unsigned long unk4;  // type
    int unk8;  // the data (self-relative)
};

Struct_8016F43C* fn_8016F43C(char* dir, const char* name);

// The low-level stream (elem/mud/gamecube/streaming-lowlevel.cpp)
int fn_80152644(int a, int b, unsigned long rate, const AXPBADPCM* adpcm);  // opens it
void fn_80152884(float left, float right);  // volume
int fn_80152BAC();  // state
int fn_80152C58(unsigned long* play, unsigned long* end);
int fn_80152FB0();
void fn_80153058();
void fn_801532A8();
unsigned long fn_801532DC();  // the ring buffer's size
void fn_8015338C();
void fn_80153408();  // closes it
int fn_8015353C(void* pos, void* src, unsigned long n);  // copies to ARAM
int fn_801535A0(void* pos, unsigned long n);  // clears
int fn_80153600();  // the copy is done

// A stopwatch (elem/bent/timer.cpp)
class Class_80193504 {
public:
    Class_80193504() { unk0 = OSGetTime(); }
    float fn_80193504();  // seconds since it was started

    long long unk0;
};

// A track's format
struct Struct_80145348_Fmt {
    char unk0[0x5C];
};

struct Struct_80145348_Hdr {
    unsigned short unk0;
    unsigned short unk2;
    unsigned long unk4;  // sample rate
    int unk8;  // size
    int unkC;  // offset
    Struct_80145348_Fmt unk10;
};

// A queued track
struct Struct_80145348 : public Class_80182020 {
    Struct_80145348() { unk8[0] = 0; }

    char unk8[0x104];  // name
    Struct_80145348_Hdr* unk10C;
    int unk110;
    int unk114;  // stopped
    int unk118;  // paused
    int unk11C;  // where it ends in the ring buffer, or -1
};

// Runs the update every frame
class Class_80146E8C : public Class_80191558 {
public:
    Class_80146E8C();
    virtual void fn_801916B8();
};

// The streamer
class Class_80146B78 {
public:
    Class_80146B78() : unk8(16)
    {
        unk0 = fn_800F03EC(2);
        unk100 = 0.0f;
        unkF0 = 0;
        unk4 = 0;
        unk18 = 0;
        unk1C = 0;
        unk28 = 0;
        unk2C = 0;
        unk30 = 0;
        unk34 = 0;
        unk38 = 0;
        unk3C = 0;
        unk40 = 0;
        unk50 = 0;
        unk54 = 0;
        unkB4 = 0;
        unkB8 = 0;
        unkBC = 0;
        unkC0 = 0;
        unkC4 = 0;
        unkC8 = 0;
        unkCC = 0;
        unkD0 = 0;
        unkD4 = 0;
        unkD8 = 0.0f;
        unkDC = 0.0f;
        unkE0 = 0.0f;
        unkE4 = 0.0f;
        unkF4 = 0.0f;
        unkF8 = 0.0f;
        unkFC = 0.0f;
    }

    Class_800F0518* unk0;
    Class_8013A414* unk4;
    Class_80182020_Free<Struct_80145348> unk8;
    int unk18;  // paused
    int unk1C;  // tracks in use
    Class_8018BE6C_List unk20;  // queued
    Struct_80145348* unk28;  // the one being read
    int unk2C;  // read offset
    int unk30;  // left to read
    int unk34;  // a read is pending
    int unk38;  // bytes in the buffer
    int unk3C;  // bytes copied from it
    int unk40;  // ready to play
    Class_8018BE6C_List unk44;  // buffered
    int unk4C;
    int unk50;
    unsigned long unk54;
    Struct_80145348_Fmt unk58;
    int unkB4;  // the format is compatible
    int unkB8;  // a copy is pending
    int unkBC;
    int unkC0;  // the size of the copy
    unsigned long unkC4;  // the ring buffer's size
    int unkC8;  // play position last frame
    int unkCC;  // play position
    int unkD0;  // end
    int unkD4;  // cleared up to here
    float unkD8;  // fade in time
    float unkDC;  // fade
    float unkE0;  // what it fades to
    float unkE4;  // fade time
    Class_80193504 unkE8;
    int unkF0;
    float unkF4;
    float unkF8;
    float unkFC;
    float unk100;
    Class_80146E8C unk104;
};

class Class_80146ED8;
extern Class_80146ED8 lbl_803C0218;

// Told when a read is done
class Class_8013B904_Cb {
public:
    virtual void fn_8013B0B0(int n) = 0;
};

class Class_80146ED8 : public Class_8013B904_Cb {
public:
    virtual void fn_8013B0B0(int n);
};

Class_80146B78 lbl_8035C7E0;
char lbl_8035C900[0x10000] __attribute__((aligned(32)));  // read buffer
Class_80146ED8 lbl_803C0218;

// takes the first one off a list
static inline Struct_80145348* fn_80145348_inline(Class_80182020* list)
{
    Class_80182020* node = list->next;
    if (node->empty()) {
        return 0;
    }
    fn_80182258(node);
    return static_cast<Struct_80145348*>(node);
}

// whether x is in (lo, hi] on the ring
static inline int fn_80145348_inline2(int lo, int hi, int x)
{
    int t = (lo < x) != (hi < x);
    if (hi < lo) {
        return !t;
    }
    return t;
}

// x mod n, for negative x too
static inline int fn_80145348_inline3(int x, unsigned long n)
{
    if (x < 0) {
        return n - ((n - (x + 1)) % n + 1);
    }
    return (unsigned long)x % n;
}

void fn_80145348()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unk28) {
        return;
    }
    if (!s.unk40 && !s.unk20.empty()) {
        while (static_cast<Struct_80145348*>(s.unk20.next)->unk114) {
            Struct_80145348* t = fn_80145348_inline(&s.unk20);
            if (s.unk44.empty()) {
                s.unk8.fn_80182020_inline3(t);
                s.unk1C--;
            } else {
                t->unk110 = 1;
                fn_801821CC(&s.unk44, t);
            }
            if (s.unk20.empty()) {
                break;
            }
        }
    }
    if (!s.unk20.empty()) {
        Struct_80145348* t = fn_80145348_inline(&s.unk20);
        s.unk2C = t->unk10C->unkC;
        s.unk30 = t->unk10C->unk8;
        s.unk28 = t;
        if (s.unkC4) {
            Struct_80145348_Hdr* h = t->unk10C;
            if (h->unk0 == s.unk4C && h->unk2 == s.unk50 && h->unk4 == s.unk54 &&
                memcmp(&h->unk10, &s.unk58, sizeof(Struct_80145348_Fmt)) == 0) {
                s.unkB4 = 1;
            } else {
                s.unkB4 = 0;
            }
        }
    }
}

void fn_801454F8()
{
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unk28 && !s.unk34 && s.unk3C >= s.unk38 && s.unk30) {
        int n = fn_8013C274(s.unk30, 0x800);
        if (n > 0x10000) {
            n = 0x10000;
        }
        s.unk4->fn_8013B904(s.unk2C, lbl_8035C900, n, &lbl_803C0218);
        s.unk34 = 1;
    }
}

void fn_801455AC()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    float db = s.unk0->fn_800F0518();
    if (s.unkDC == 0.0f) {
        db += -100.0f;
    } else {
        db = log10f(s.unkDC) * 20.0f + db;
    }
    float x = s.unkF4 + db;
    float l = -100.0f;
    if (x > -100.0f) {
        l = 0.0f;
        if (x < 0.0f) {
            l = x;
        }
    }
    x = s.unkF8 + db;
    float r = -100.0f;
    if (x > -100.0f) {
        r = 0.0f;
        if (x < 0.0f) {
            r = x;
        }
    }
    if (l != s.unkFC || r != s.unk100) {
        fn_80152884(l, r);
        s.unk100 = r;
        s.unkFC = l;
    }
}

void fn_801456D8()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (!s.unkC4 && s.unk28) {
        Struct_80145348_Hdr* h = s.unk28->unk10C;
        if (!fn_80152644(h->unk0, h->unk2, h->unk4, (const AXPBADPCM*)&h->unk10)) {
            Struct_80145348* t = s.unk28;
            s.unk30 = 0;
            s.unk28 = 0;
            s.unk38 = 0;
            s.unk3C = 0;
            s.unk8.fn_80182020_inline3(t);
            s.unk1C--;
        } else {
            s.unkC4 = fn_801532DC();
            s.unkD4 = 0;
            s.unkC8 = 0;
            s.unkCC = 0;
            s.unkD0 = 0;
            s.unk4C = s.unk28->unk10C->unk0;
            s.unk50 = s.unk28->unk10C->unk2;
            s.unk54 = s.unk28->unk10C->unk4;
            s.unk58 = s.unk28->unk10C->unk10;
            s.unkB4 = 1;
            s.unk28->unk11C = -1;
            fn_801821CC(&s.unk44, s.unk28);
        }
    }
}

void fn_80145848(int* a, int* b)
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    switch (fn_80152BAC()) {
    case 0:
    case 1:
        *a = 0;
        *b = 0;
        break;
    case 2:
        *a = 1;
        *b = 0;
        break;
    case 3:
        while (!s.unk44.empty()) {
            if (static_cast<Struct_80145348*>(s.unk44.next)->unk11C == -1) {
                break;
            }
            s.unk8.fn_80182020_inline3(fn_80145348_inline(&s.unk44));
            s.unk1C--;
        }
        s.unkD4 = 0;
        s.unkCC = 0;
        s.unkD0 = 0;
        if (!fn_80152FB0()) {
            *a = 0;
            *b = 1;
        } else {
            *a = 0;
            *b = 0;
        }
        break;
    }
}

void fn_8014594C()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    unsigned long play;
    unsigned long end;
    if (fn_80152C58(&play, &end)) {
        int old = s.unkCC;
        s.unkCC = play;
        s.unkC8 = old;
        if (fn_80145348_inline2(old, end, s.unkD0)) {
            s.unkD0 = end;
        }
        if (fn_80145348_inline2(s.unkC8, end, s.unkD4)) {
            s.unkD4 = end;
        }
    }
}

void fn_80145A58()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (!s.unk40 && s.unk28 && s.unk28->unk114) {
        if (s.unk34) {
            return;
        }
        if (s.unk28->empty()) {
            fn_801821CC(&s.unk44, s.unk28);
        }
        if (!s.unkB8) {
            s.unkBC = 0;
            s.unk28 = 0;
            s.unk38 = 0;
            s.unk3C = 0;
            s.unk30 = 0;
        } else {
            s.unkBC = 1;
        }
    }
    while (!s.unk44.empty() && s.unk44.next != s.unk28) {
        Struct_80145348* t = static_cast<Struct_80145348*>(s.unk44.next);
        int end = t->unk11C;
        if (!t->unk110 && (!t->unk114 || s.unk40)) {
            if (end == -1) {
                return;
            }
            if (!fn_80145348_inline2(s.unkC8, s.unkCC, end)) {
                return;
            }
        }
        s.unk8.fn_80182020_inline3(fn_80145348_inline(&s.unk44));
        s.unk1C--;
    }
}

void fn_80145BD4()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (!s.unkB8) {
        return;
    }
    if (!fn_80153600()) {
        return;
    }
    s.unkB8 = 0;
    if (!s.unkC0) {
        return;
    }
    int e = fn_80145348_inline3(s.unkD0 + s.unkC0, s.unkC4);
    if (fn_80145348_inline2(s.unkD0 - 1, e, s.unkD4)) {
        s.unkD4 = e;
    }
    s.unk3C += s.unkC0;
    s.unkD0 = e;
}

void fn_80145CE0()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unk34 || s.unkB8 || s.unkBC) {
        return;
    }
    int n = s.unk38 - s.unk3C;
    if (n == 0) {
        if (s.unk28 && !s.unk30) {
            s.unk28->unk11C = s.unkD0;
            s.unk28 = 0;
            s.unk30 = 0;
            s.unk38 = 0;
            s.unk3C = 0;
        }
    } else if (s.unkB4) {
        int free = fn_80145348_inline3(s.unkCC - s.unkD0 - 1, s.unkC4) - 0xFFF;
        if (free > 0) {
            int used = fn_80145348_inline3(s.unkD0 - s.unkCC, s.unkC4);
            int m = n;
            if (n > free) {
                m = free;
            }
            if (n <= free || used < 0x2000 || free > 0x1FFF) {
                if (s.unk28->empty()) {
                    s.unk28->unk11C = -1;
                    fn_801821CC(&s.unk44, s.unk28);
                }
                int w = fn_8015353C((void*)s.unkD0, &lbl_8035C900[s.unk3C], m);
                if (w < 1) {
                    s.unk30 = 0;
                    s.unk38 = 0;
                    s.unk3C = 0;
                } else {
                    s.unkB8 = 1;
                    s.unkC0 = w;
                }
            }
        }
    }
}

void fn_80145EA4()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unkB8) {
        return;
    }
    if (fn_80145348_inline3(s.unkD4 - s.unkCC, s.unkC4) < 0x2000) {
        int n = fn_801535A0((void*)s.unkD4, fn_80145348_inline3(s.unkCC - s.unkD4 - 1, s.unkC4) - 0xFFF);
        if (n > 0) {
            s.unkB8 = 1;
            s.unkC0 = 0;
            s.unkD4 = fn_80145348_inline3(s.unkD4 + n, s.unkC4);
        }
    }
}

void fn_80145FDC()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unkDC != s.unkE0) {
        float step = 1.0f;
        if (s.unkE4 != 0.0f) {
            step = s.unkE8.fn_80193504() / s.unkE4;
        }
        step = copysignf(step, s.unkE0 - s.unkDC);
        s.unkE8.unk0 = OSGetTime();
        float f = s.unkDC + step;
        float v = 0.0f;
        if (f > 0.0f) {
            v = 1.0f;
            if (f < 1.0f) {
                v = f;
            }
        }
        s.unkDC = v;
    }
}

void fn_801460B0()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unkE0 == 0.0f) {
        if (s.unkDC != 0.0f) {
            Struct_80145348* t;
            if (!s.unk44.empty()) {
                t = static_cast<Struct_80145348*>(s.unk44.next);
            } else if (s.unk28) {
                t = s.unk28;
            } else if (!s.unk20.empty()) {
                t = static_cast<Struct_80145348*>(s.unk20.next);
            } else {
                t = 0;
            }
            if (t && t->unk114) {
                return;
            }
            s.unkDC = 0.0f;
        }
        s.unk40 = 0;
    }
}

void fn_80146154()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    fn_80145348();
    fn_801454F8();
    fn_801456D8();
    int b = 0;
    int a = 0;
    fn_80145848(&a, &b);
    if (a) {
        fn_8014594C();
    }
    fn_80145A58();
    fn_80145BD4();
    if (!b) {
        fn_80145CE0();
    }
    if (!s.unk40 && !s.unk44.empty() && !static_cast<Struct_80145348*>(s.unk44.next)->unk114 &&
        static_cast<Struct_80145348*>(s.unk44.next)->unk118) {
        s.unkE4 = s.unkD8;
        s.unkE8.unk0 = OSGetTime();
        s.unkE0 = 1.0f;
        s.unk40 = 1;
    }
    if (!a) {
        if (s.unk40) {
            if (!s.unkC4) {
                goto end;
            }
            if (s.unkD0 != s.unkCC && !s.unk44.empty() && !s.unkF0) {
                fn_80145EA4();
                fn_801455AC();
                fn_80153058();
            }
        }
        if (s.unkC4 && s.unk44.empty()) {
            fn_80153408();
            s.unkC4 = 0;
        }
    } else {
        fn_80145EA4();
        fn_80145FDC();
        fn_801455AC();
        if (s.unk44.empty() || s.unkF0) {
            fn_8015338C();
        }
    }
end:
    fn_801460B0();
}

void fn_801462F4()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    s.unk4 = fn_8013A698("streams.res", 2, 1, 0);
    if (s.unk4->fn_8013B720() == 2) {
        fn_801532A8();
        s.unk104.fn_80191558_inline6();
    } else {
        s.unk4->fn_8013A50C();
        s.unk4 = 0;
    }
}

int fn_801463C0(const char* name)
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (s.unk4) {
        char* dir = s.unk4->fn_8013B86C();
        if (!dir) {
            return 0;
        }
        Struct_8016F43C* e = fn_8016F43C(dir, name);
        if (e && e->unk4 == 'musc' && !s.unk8.empty()) {
            Struct_80145348* t = s.unk8.fn_80182020_inline();
            if (name) {
                fn_80191BC0(t->unk8, name, sizeof(t->unk8));
            } else {
                t->unk8[0] = 0;
            }
            t->unk114 = 0;
            t->unk10C = (Struct_80145348_Hdr*)((char*)&e->unk8 + e->unk8);
            t->unk110 = 0;
            t->unk118 = s.unk18;
            fn_801821CC(&s.unk20, t);
            s.unk1C++;
            return 1;
        }
    }
    return 0;
}

void fn_801464E8(float t)
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    s.unkD8 = t;
    s.unk18 = 1;
    Class_8018BE6C_It it;
    for (it = s.unk20.begin(); it != s.unk20.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk118 = 1;
    }
    if (s.unk28 && !s.unk28->unk114) {
        s.unk28->unk118 = 1;
    }
    for (it = s.unk44.begin(); it != s.unk44.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk118 = 1;
    }
}

void fn_801465C0(float t)
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    s.unk18 = 0;
    s.unkE4 = t;
    if (s.unkE0 != 0.0f) {
        s.unkE8.unk0 = OSGetTime();
        s.unkE0 = 0.0f;
    }
    Class_8018BE6C_It it;
    for (it = s.unk20.begin(); it != s.unk20.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk114 = 1;
    }
    if (s.unk28) {
        s.unk28->unk114 = 1;
    }
    for (it = s.unk44.begin(); it != s.unk44.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk114 = 1;
    }
}

std::string fn_801466D0()
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    int pending = 0;
    Class_8018BE6C_It it;
    for (it = s.unk20.begin(); it != s.unk20.end(); ++it) {
        pending++;
    }
    int buffered = 0;
    for (it = s.unk44.begin(); it != s.unk44.end(); ++it) {
        buffered++;
    }
    std::string str;
    fn_80192208(str, "pending=%d, s.openFile%s0, fmtCompat=%s, buffered=%d\n", pending, s.unk28 ? "!=" : "==",
                s.unkB4 ? "true" : "false", buffered);
    fn_80192208(str, "s.fade=%.2f, s.readyToPlay=%s\n", s.unkDC, s.unk40 ? "true" : "false");
    fn_80192208(str, "bufsize=0x%08x, play=0x%08x, end=0x%08x, cleared=0x%08x", s.unkC4, s.unkCC, s.unkD0,
                s.unkD4);
    return str;
}

Class_80146E8C::Class_80146E8C() : Class_80191558(fn_80192DE8(), 0x14) {}

void Class_80146ED8::fn_8013B0B0(int n)
{
    // NON-MATCHING: first draft
    Class_80146B78& s = lbl_8035C7E0;
    if (n < 1) {
        s.unk38 = 0;
        s.unk30 = 0;
    } else {
        s.unk38 = s.unk30;
        if (n < s.unk30) {
            s.unk38 = n;
        }
        s.unk30 -= s.unk38;
        s.unk2C += s.unk38;
    }
    s.unk3C = 0;
    s.unk34 = 0;
}

void fn_80146F48(Class_800F0518* c)
{
    lbl_8035C7E0.unk0 = c;
}

void fn_80146F54(float left, float right)
{
    lbl_8035C7E0.unkF4 = left;
    lbl_8035C7E0.unkF8 = right;
}

int fn_80146F68()
{
    return lbl_8035C7E0.unk18;
}

void fn_80146F74()
{
    lbl_8035C7E0.unkF0 = 1;
}

void fn_80146F84()
{
    lbl_8035C7E0.unkF0 = 0;
}

int fn_80146F94()
{
    return lbl_8035C7E0.unkF0;
}

int fn_80146FA0()
{
    return lbl_8035C7E0.unk1C;
}

void Class_80146E8C::fn_801916B8()
{
    fn_80146154();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

#include "elem/unk_static48.h"
