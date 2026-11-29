#line 2 "c:/ad/jack/src/elem/mud/gamecube/soundchan.cpp"
// Sound channels on the GameCube: a pool of 64 AX voices with articulators (panning or 3D, volume,
// a volume envelope for fades, pitch), the listener for 3D sounds, a timer task that updates the
// playing channels, and a debug display of them. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/memdebug.h"
void* operator new[](unsigned int size, const char* file, int line);  // elem/bent: the debug heap
#include "elem/bent/circular.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"
#include "elem/mud/unk_800FFE88.h"

// The AX voice and articulation library (declared here: the SDK headers are MWCC-only)
struct AXVPB {
    char unk0[0x14];
    void* unk14;  // user context
    char unk18[0x1B2 - 0x18];
    unsigned short unk1B2;  // current address (high; read as a word with unk1B4)
    unsigned short unk1B4;  // current address (low)
};

struct AXPBADDR {
    unsigned short loopFlag;
    unsigned short format;
    unsigned long loopAddress;
    unsigned long endAddress;
    unsigned long currentAddress;
};

struct AXPBSRC {
    unsigned short ratioHi;
    unsigned short ratioLo;
    unsigned short currentAddressFrac;
    unsigned short last_samples[4];
};

extern "C" {
void AIInit(unsigned char* stack);
void AXInit();
void MIXInit();
void AXARTInit();
unsigned long OSGetSoundMode();
void AXRegisterCallback(void (*cb)());
void MIXSetSoundMode(unsigned long mode);
void AXARTSet3DDistanceScale(float scale);
AXVPB* AXAcquireVoice(unsigned long priority, void (*cb)(void*), unsigned long user);
void AXFreeVoice(AXVPB* v);
#include "elem/unk_lock.h"  // (the original declares the interrupt functions here)
void AXSetVoiceAddr(AXVPB* v, AXPBADDR* addr);
void AXSetVoiceAdpcm(AXVPB* v, const void* adpcm);
void AXSetVoiceSrc(AXVPB* v, AXPBSRC* src);
void AXSetVoiceAdpcmLoop(AXVPB* v, const void* loop);
void AXSetVoiceState(AXVPB* v, unsigned short state);
void AXSetVoiceCurrentAddr(AXVPB* v, unsigned long addr);
void AXARTInitSound(void* sound, AXVPB* v, unsigned long rate);
void AXARTInitArtPanning(void* art);
void AXARTInitArt3D(void* art);
void AXARTInitArtVolume(void* art);
void AXARTInitArtVolumeEnv(void* art);
void AXARTInitArtPitch(void* art);
void AXARTAddArticulator(void* sound, void* art);
void AXARTAddSound(void* sound);
void AXARTRemoveSound(void* sound);
void AXARTServiceSounds();
void MIXUpdateSettings();
float fmodf(float x, float y);
float logf(float x);
float powf(float x, float y);
float log10f(float x);
}

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);

// Sound data (a 'sdta' resource)
struct Struct_801500D4_Data {
    int unk0;  // the name (self-relative)
    unsigned char unk4;  // format: 0 ADPCM, 1 PCM16, 2 PCM8
    unsigned char unk5;  // channels
    unsigned char unk6;  // looped
    unsigned long unk8;  // sample rate
    unsigned long unkC;  // start
    unsigned long unk10;  // loop start
    unsigned long unk14;  // loop end
    unsigned long unk18;  // end
    char unk1C[0x5C];  // per channel: ADPCM parameters (0x28) and loop context
    unsigned long unk78[2];  // per channel: offset
};

#include "game/unk_800F0344.h"  // the bus it plays on

// ARAM memory
struct Struct_8014BEAC {
    char unk0[0x14];
    unsigned long unk14;  // its ARAM address
};

Struct_8014BEAC* fn_8014BEAC(unsigned long size);
void fn_8014C614(unsigned long aram, void* src, unsigned long size);
void fn_801529A0();
class Class_801525B8;
Class_801525B8* fn_8015AD40(Class_801525B8* a, Class_801525B8* b);  // a stereo pair

// A sound channel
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

class Class_80151A6C : public Class_801525B8, public Class_80182020_Node<Class_80151A6C> {
public:
    Class_80151A6C()
    {
        unkC = 0;
        unk14 = 0;
        unk18 = 0;
        unk1C = 0;
        unk20 = 0;
        unk24 = 0;
        unk28 = 0;
        unk2C = 0;
        unk30 = 0;
        released = 1;
        unk3C = 0;
    }
    virtual ~Class_80151A6C() {}
    virtual void fn_80151C50(float in, float attack, float sustain, float out);
    virtual void fn_801508EC();
    virtual void fn_80150B20();
    virtual void fn_80151D74();
    virtual int fn_80151A5C();
    virtual void fn_80151DFC();
    virtual void fn_80151E68();
    virtual int fn_80151A64();
    virtual void fn_80151EF0(float db);
    virtual void fn_80151F7C(float pan);
    virtual void fn_80150C58(float a, float b);
    virtual void fn_80152068(float pitch);
    virtual void fn_801520F4(const Vec& p);
    virtual void fn_8015218C(float d);
    virtual void fn_80152214(float d);
    virtual void fn_8015229C();

    int fn_801500D4(const Struct_801500D4_Data* d, int ch, Class_800F04A4* c, int loop, int is3D);
    void fn_801504C8();  // the 3D articulator
    void fn_801506D8();  // update
    void fn_80150A58();  // envelope: attack
    const Struct_801500D4_Data* fn_80151A54() const;
    void fn_80151B08();  // frees the voice
    void fn_80151B64();  // volume
    void fn_80151BEC();  // pitch
    void fn_80151C68();  // envelope: fade in
    void fn_80151D08();  // envelope: sustain

    const Struct_801500D4_Data* unkC;
    Class_800F04A4* unk10;
    int unk14;  // 3D
    int unk18;  // looped
    unsigned long unk1C;  // start
    unsigned long unk20;  // loop start
    unsigned long unk24;  // loop end
    unsigned long unk28;  // end
    AXVPB* unk2C;
    int unk30;  // playing
    int unk34;  // paused
    int released;
    int unk3C;  // its voice was taken
    float unk40;  // volume (dB)
    float unk44;  // pitch
    int unk48;  // the 3D settings changed
    Vec unk4C;  // position
    float unk58;
    float unk5C;
    float unk60;  // fade in
    float unk64;  // attack
    float unk68;  // sustain
    float unk6C;  // fade out
    int unk70;  // envelope phase
    char unk74[0x14];  // AXART_SOUND
    union {
        struct {
            char unk0[0x8];
            unsigned char unk8;  // pan
            unsigned char unk9;  // span
        } pan;
        struct {
            char unk0[0x8];
            float unk8;  // horizontal angle
            float unkC;
            float unk10;  // attenuation
            float unk14;
            int unk18;  // changed
        } art3d;
    } unk88;
    char unkA4[0x10];
    char unkB4[0x8];  // AXART_VOLUME
    int unkBC;  // attenuation
    char unkC0[0x8];  // AXART_VOLUME_ENV
    int unkC8;  // delta
    int unkCC;  // target
    int unkD0;  // current
    char unkD4[0x8];  // AXART_PITCH
    int unkDC;  // cents
};

// The timer task that updates the channels, and that stops them when their memory goes away
class Class_8015253C : public Class_80191558, public Class_8018C4F8 {
public:
    Class_8015253C();
    virtual ~Class_8015253C();
    virtual void fn_801916B8();
    virtual int fn_8018C664(Class_8018C5B0* obj);
    virtual void fn_8018C66C(Class_8018C5B0* obj);
};

static Class_80182020_Free<Class_80151A6C> lbl_80378F00(64);  // the free channels
Vec lbl_80378F10;  // the listener's position
Quat lbl_80378F1C;  // its orientation
Vec lbl_80378F2C;  // its velocity
Class_8015253C* lbl_803BF1D8 = 0;
Struct_8014BEAC* lbl_803BF1DC = 0;  // silence
int lbl_803BF1E0 = 0;  // the number of playing channels
int lbl_803BF1E4 = 0;  // the listener moved
const char* lbl_803BF1E8[2] = {"linear", "log"};
const char* lbl_802B0D00[7] = {"-20dB", "-25dB", "-30dB", "-35dB", "-40dB", "-45dB", "-50dB"};
float lbl_802B0D1C[7] = {-20.0f, -25.0f, -30.0f, -35.0f, -40.0f, -45.0f, -50.0f};
static Class_80182020 lbl_803C0288;  // the playing channels
static Class_80183234 lbl_803C0290("3d falloff style", 0, 0, 2, lbl_803BF1E8, 0);
static Class_80183234 lbl_803C0294("3d falloff final", 4, 0, 7, lbl_802B0D00, 0);
static int lbl_803C029C;  // mono

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

void fn_80151ACC(void* v);

Class_8015253C::~Class_8015253C()
{
}

inline const Struct_801500D4_Data* Class_80151A6C::fn_80151A54() const
{
    return unkC;
}

inline int Class_80151A6C::fn_80151A5C()
{
    return unk30;
}

inline int Class_80151A6C::fn_80151A64()
{
    return unk34;
}

// AX: the voice was taken
void fn_80151ACC(void* v)
{
    Class_80151A6C* s = (Class_80151A6C*)((AXVPB*)v)->unk14;
    s->unk3C = 1;
    s->unk2C = 0;
    s->unk30 = 0;
    AXARTRemoveSound(s->unk74);
}

inline void Class_80151A6C::fn_80151B08()
{
    if (unk2C) {
        Struct_80151A6C_Lock lock;
        AXFreeVoice(unk2C);
        unk2C = 0;
        AXARTRemoveSound(unk74);
    }
}

inline void Class_80151A6C::fn_80151B64()
{
    int v = (int)floor((unk40 + unk10->fn_800F0518()) * 655360.0f + 0.5);
    int c;
    if (v > -0x3C00000) {
        c = 0;
        if (c > v) {
            c = v;
        }
    } else {
        c = -0x3C00000;
    }
    unkBC = c;
}

inline void Class_80151A6C::fn_80151BEC()
{
    unkDC = (int)floor((unk44 + unk10->fn_800F0540()) * 78643200.0f + 0.5);
}

inline void Class_80151A6C::fn_80151C50(float in, float attack, float sustain, float out)
{
    unk60 = in;
    float* e = &unk60;
    e[1] = attack;
    e[2] = sustain;
    e[3] = out;
}

int Class_80151A6C::fn_801500D4(const Struct_801500D4_Data* d, int ch, Class_800F04A4* c, int loop, int is3D)
{
#line 246
    ELEM_ASSERT(released);
    unkC = d;
    unk10 = c;
    unk14 = is3D;
    unk18 = loop;
    released = 0;
    unk3C = 0;
    unk30 = 0;
    unk48 = 1;
    Vec& r = unk4C;
    r.unk0 = 0.0f;
    r.unk4 = 0.0f;
    r.unk8 = 0.0f;
    unk58 = 1.0f;
    unk5C = 100.0f;
    float* e = &unk60;
    e[0] = 0.0f;
    e[1] = 0.0f;
    e[2] = 0.0f;
    e[3] = 0.0f;
    unsigned long pos = unkC->unk78[ch];
    unsigned long off;
    unsigned short format;
    unsigned long zero;
    switch (unkC->unk4) {
    case 0:
        off = pos << 1;
        format = 0;
        zero = (lbl_803BF1DC->unk14 << 1) + 2;
        break;
    case 1:
        off = pos >> 1;
        format = 10;
        zero = lbl_803BF1DC->unk14 >> 1;
        break;
    case 2:
        off = pos;
        format = 0x19;
        zero = lbl_803BF1DC->unk14;
        break;
    default:
        fn_801969F4("Bogus format for SoundData at 0x%08x", unkC);
    }
    Struct_80151A6C_Lock lock;
    unk2C = AXAcquireVoice(unk18 ? 0x10 : 8, fn_80151ACC, (unsigned long)this);
    if (!unk2C) {
        released = 1;
        return 0;
    }
    unk1C = off + unkC->unkC;
    unk28 = off + unkC->unk18;
    if (unkC->unk6) {
        unk20 = off + unkC->unk10;
        unk24 = off + unkC->unk14;
    } else {
        unk20 = unk1C;
        unk24 = unk28;
    }
    unsigned long ratio = ((unsigned long)unkC->unk8 << 8) / 125;
    AXPBADDR addr;
    addr.format = format;
    addr.loopFlag = (unsigned short)unk18;
    if (unk18) {
        addr.loopAddress = unk20;
        addr.endAddress = unk24;
    } else {
        addr.loopAddress = zero;
        addr.endAddress = unk28;
    }
    addr.currentAddress = unk1C;
    AXSetVoiceAddr(unk2C, &addr);
    if (!unkC->unk4) {
        AXSetVoiceAdpcm(unk2C, unkC->unk1C + ch * 0x2E);
    }
    AXPBSRC src;
    memset(&src, 0, sizeof(src));
    *(unsigned long*)&src.ratioHi = ratio;
    AXSetVoiceSrc(unk2C, &src);
    if (!unkC->unk4) {
        AXSetVoiceAdpcmLoop(unk2C, unkC->unk1C + ch * 0x2E + 0x28);
    }
    AXARTInitSound(unk74, unk2C, unkC->unk8);
    if (unk14) {
        AXARTInitArt3D(&unk88);
        unk88.art3d.unk18 = 1;
        unk88.art3d.unk8 = 0.0f;
        unk88.art3d.unkC = 0.0f;
        unk88.art3d.unk10 = 0.0f;
        unk88.art3d.unk14 = 0.0f;
        AXARTAddArticulator(unk74, &unk88);
    } else {
        AXARTInitArtPanning(&unk88);
        unk88.pan.unk8 = 0x40;
        unk88.pan.unk9 = 0x7F;
        AXARTAddArticulator(unk74, &unk88);
    }
    AXARTInitArtVolume(unkB4);
    unkBC = -0x3880000;
    AXARTAddArticulator(unk74, unkB4);
    AXARTInitArtVolumeEnv(unkC0);
    unkCC = 0;
    unkC8 = 0;
    AXARTAddArticulator(unk74, unkC0);
    AXARTInitArtPitch(unkD4);
    unkDC = 0;
    AXARTAddArticulator(unk74, unkD4);
    AXARTAddSound(unk74);
    return 1;
}

float fn_800FCC7C(const Quat& q);  // heading
float fn_800FCC50(const Vec& v);   // heading

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

void Class_80151A6C::fn_801504C8()
{
    if (!unk14 || (!lbl_803BF1E4 && !unk48)) {
        return;
    }
    Vec d = unk4C - lbl_80378F10;
    float a = fn_80194800_inline7(fn_800FCC7C(lbl_80378F1C) - fn_800FCC50(d), -3.1415927f, 3.1415927f);
    unk88.art3d.unk8 = a;
    unk88.art3d.unkC = 0.0f;
    float dist = fn_80194800_inline6(d.fn_80194800_inline2());
    float final = lbl_802B0D1C[lbl_803C0294.fn_80183234_inline()];
    float db = 0.0f;
    if (dist >= unk5C) {
        db = final;
    } else if (dist > unk58) {
        switch (lbl_803C0290.fn_80183234_inline()) {
        case 0:
            db = (dist - unk58) / (unk5C - unk58) * (final - 0.0f) + 0.0f;
            break;
        case 1:
            db = (logf(dist / unk58) / logf(unk5C / unk58)) * final;
            break;
        }
    }
    // NON-MATCHING: the original's clamp is the cror/bso form (see CLAUDE.md, float clamps)
    float att = db / -6.0f;
    if (att < 0.01f) {
        att = 0.01f;
    }
    unk88.art3d.unk10 = att;
    unk88.art3d.unk14 = 0.0f;
    unk88.art3d.unk18 = 1;
    unk48 = 0;
}

void Class_80151A6C::fn_801506D8()
{
    if (unk30) {
        if (!unk34) {
            if (!*(unsigned short*)((char*)unk2C + 0x146)) {
                unk30 = 0;
                AXSetVoiceCurrentAddr(unk2C, unk1C);
                unk10->fn_800F05AC();
            } else {
                fn_801504C8();
                int v = (int)floor((unk40 + unk10->fn_800F0518()) * 655360.0f + 0.5);
                int c;
                if (v > -0x3C00000) {
                    c = 0;
                    if (c > v) {
                        c = v;
                    }
                } else {
                    c = -0x3C00000;
                }
                unkBC = c;
                unkDC = (int)floor((unk44 + unk10->fn_800F0540()) * 78643200.0f + 0.5);
                switch (unk70) {
                case 0:
                    if (unkD0 == unkCC) {
                        fn_80150A58();
                    }
                    break;
                case 1:
                    if (unkD0 == unkCC) {
                        fn_80151D08();
                    }
                    break;
                case 2:
                    break;
                case 3:
                    if (unkD0 == unkCC) {
                        AXSetVoiceState(unk2C, 0);
                        unk30 = 0;
                        unk10->fn_800F05AC();
                    }
                    break;
                }
            }
        }
        if (unk30) {
            return;
        }
    }
    if (released) {
        fn_80151B08();
        lbl_80378F00.fn_80182020_inline3(this);
        lbl_803BF1E0--;
    }
}

void Class_80151A6C::fn_801508EC()
{
#line 545
    ELEM_ASSERT(!released);
    if (unk3C || unk30) {
        return;
    }
    Struct_80151A6C_Lock lock;
    fn_80151C68();
    fn_801504C8();
    fn_80151B64();
    fn_80151BEC();
    unk30 = 1;
    if (!unk34) {
        AXSetVoiceState(unk2C, 1);
        unk10->fn_800F0588();
    }
}

void Class_80151A6C::fn_80150A58()
{
    int n = (int)floor(unk64 * 1000.0f / 5.0f + 0.5);
    if (n < 0) {
        n = 0;
    }
    int t = (int)floor(unk68 * 655360.0f + 0.5);
    if (n) {
        unk70 = 1;
        unkD0 = 0;
        unkCC = t;
        unkC8 = t / n;
    } else {
        fn_80151D08();
    }
}

void Class_80151A6C::fn_80150B20()
{
#line 602
    ELEM_ASSERT(!released);
    Struct_80151A6C_Lock lock;
    if (unk3C || !unk30) {
        return;
    }
    if (unk34) {
        unk30 = 0;
        return;
    }
    int n = (int)floor(unk6C * 1000.0f / 5.0f + 0.5);
    if (n < 0) {
        n = 0;
    }
    if (n) {
        unkCC = -0x1F40000;
        unk70 = 3;
        unkC8 = (-0x1F40000 - unkD0) / n;
    } else {
        AXSetVoiceState(unk2C, 0);
        unk30 = 0;
        unk10->fn_800F05AC();
    }
}

void Class_80151A6C::fn_80150C58(float a, float b)
{
    if (lbl_803C029C) {
        fn_80151F7C(0.0f);
        fn_80151EF0((a + b) * 0.5f);
    } else {
        float p = powf(10.0f, a - b);
        float pan = (1.0f - p) / (p + 1.0f);
        float g = fn_80194800_inline6((1.0f - pan) * 0.5f);
        float db = a - log10f(g) * 20.0f;
        fn_80151F7C(pan);
        fn_80151EF0(db);
    }
}

// A channel to play a sound's channel ch on, or 0
Class_80151A6C* fn_80150DA0(const Struct_801500D4_Data* d, int ch, Class_800F04A4* c, int loop, int is3D)
{
    Class_80151A6C* s = 0;
    if (!lbl_80378F00.empty()) {
        s = lbl_80378F00.fn_80182020_inline();
        if (s->fn_801500D4(d, ch, c, loop, is3D)) {
            Struct_80151A6C_Lock lock;
            fn_801821CC(&lbl_803C0288, s);
            lbl_803BF1E0++;
        } else {
            s->fn_80151B08();
            lbl_80378F00.fn_80182020_inline3(s);
            s = 0;
        }
    }
    return s;
}

void fn_80152458();

void fn_80150EC8()
{
    AIInit(0);
    AXInit();
    MIXInit();
    AXARTInit();
    lbl_803BF1DC = fn_8014BEAC(0x100);
    if (OSGetSoundMode() == 0) {
        lbl_803C029C = 1;
    } else {
        lbl_803C029C = 0;
    }
    void* buf = fn_8018BA84(0x20, 0x100);
    memset(buf, 0, 0x100);
    fn_8014C614(lbl_803BF1DC->unk14, buf, 0x100);
    fn_8018BAD8(buf);
    AXRegisterCallback(fn_80152458);
    MIXSetSoundMode(1);
    AXARTSet3DDistanceScale(1.0f);
    Class_8015253C* t = new Class_8015253C;
    lbl_803BF1D8 = t;
    Class_80192DE8* mgr = t->unk8;
    t->unkC = mgr->unk0;
    if (mgr->unk8 < 0) {
        t->fn_80191558_inline4(mgr->unk31C + (t->unkC & 63));
    } else {
        t->fn_80191558_inline4(mgr->unk1C + t->unk10_b);
    }
}

int Class_8015253C::fn_8018C664(Class_8018C5B0* obj)
{
    int ok = 1;
    Class_80182020_It it(0);
    for (it = Class_80182020_It(lbl_803C0288.next); it != Class_80182020_It(&lbl_803C0288); ++it) {
        if (static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->fn_80151A5C()) {
            const char* d = (const char*)static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->unkC;
            char* lo = *(char**)((char*)obj + 8);
            if (d >= lo && d < lo + *(int*)((char*)obj + 0xC)) {
                ok = 0;
                static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->fn_80151D74();
            }
        }
    }
    return ok;
}

void Class_8015253C::fn_8018C66C(Class_8018C5B0* obj)
{
    Class_80182020_It it(0);
    for (it = Class_80182020_It(lbl_803C0288.next); it != Class_80182020_It(&lbl_803C0288); ++it) {
        if (static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->fn_80151A5C()) {
            const char* d = (const char*)static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->unkC;
            char* lo = *(char**)((char*)obj + 8);
            if (d >= lo && d < lo + *(int*)((char*)obj + 0xC)) {
                fn_801969F4("sound \"%s\" is still playing but the memory for it is going away.\n",
                            d + *(const int*)d);
            }
        }
    }
}

void Class_8015253C::fn_801916B8()
{
    Struct_80151A6C_Lock lock;
    for (Class_80182020_It it(lbl_803C0288.next); it != Class_80182020_It(&lbl_803C0288);) {
        Class_80151A6C* s = static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2();
        ++it;
        s->fn_801506D8();
    }
    lbl_803BF1E4 = 0;
    fn_80191558_inline7(this);
}

// The debug display (elem/mud: drawing and fonts)
class Class_800FFE88;
// A text cursor (elem/mud/unk_80156398.cpp)
struct Struct_801564CC {
    Struct_801564CC(Class_800FFE88* font, const Vec& p)
        : unk0(font), unk4(p), unk10(p), unk1C(0.0f, 1.0f, 0.0f), unk28(1.0f, 0.0f, 0.0f)
    {
    }

    Class_800FFE88* unk0;
    Vec unk4;   // the start of the line
    Vec unk10;  // the cursor
    Vec unk1C;  // up
    Vec unk28;  // right
};


Class_800FFE88* fn_8014BDB0();
void fn_8015DA50(const Vec4& color, void* b, float a, int c, int d);
void fn_8015E284(float x0, float y0, float x1, float y1);
void fn_8015E4B4(const float* a, const float* b);
void fn_8015E3B8();
void fn_801564CC(Struct_801564CC& t, const char* s);
void fn_801568EC(Struct_801564CC& t, int n);
extern Vec4 lbl_80389154;  // white

void fn_80151240()
{
    // NON-MATCHING: rewritten from the original's structure
    fn_8014BA38(0x21, Struct_8014BD20(1.0f, 1.0f));
    Class_800FFE88* font = fn_8014BDB0();
    float w = 200.0f;
    int n = 0;
    if (lbl_803C0288.empty()) {
        n = 1;
        w = font->fn_801003C8("no active sounds");
    } else {
        for (Class_80182020_It it(lbl_803C0288.next); it != Class_80182020_It(&lbl_803C0288); ++it) {
            const char* d = (const char*)static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->unkC;
            float x = font->fn_801003C8(d + *(const int*)d);
            if (x > w) {
                w = x;
            }
            n++;
        }
    }
    fn_8015DA50(Vec4(0.0f, 0.0f, 0.0f, 0.67f), 0, 0.0f, 0, 0);
    float h = (float)((font->unk4 + font->unk14 + 5) * n);
    fn_8015E284(-5.0f, -h, w + 10.0f, h);
    fn_801002D4(font, &lbl_80389154);
    Vec start(0.0f, (float)-*(int*)((char*)font + 8), 0.0f);
    Struct_801564CC t(font, start);
    if (lbl_803C0288.empty()) {
        fn_801564CC(t, "no active sounds");
    } else {
        for (Class_80182020_It it(lbl_803C0288.next); it != Class_80182020_It(&lbl_803C0288); ++it) {
            const char* d = (const char*)static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2()->unkC;
            fn_801564CC(t, d + *(const int*)d);
            fn_801568EC(t, 1);
            t.unk4 = t.unk10 = Vec(t.unk10) - Vec(0.0f, 2.0f, 0.0f);
        }
    }
    fn_8015DA50(lbl_80389154, 0, 0.0f, 0, 0);
    float y = (float)-font->unk4;
    float a[2];
    float b[2];
    for (Class_80182020_It it(lbl_803C0288.next); it != Class_80182020_It(&lbl_803C0288); ++it) {
        Class_80151A6C* s = static_cast<Class_80182020_Node<Class_80151A6C>*>(it.unk0)->fn_80182020_inline2();
        float f = (float)(*(const unsigned long*)&s->unk2C->unk1B2 - s->unk1C) /
                  (float)(s->unk28 - s->unk1C);
        a[0] = 0.0f;
        a[1] = y - 3.0f;
        b[0] = 200.0f;
        b[1] = y - 3.0f;
        fn_8015E4B4(a, b);
        a[0] = 0.0f;
        a[1] = y;
        b[0] = 0.0f;
        b[1] = y - 5.0f;
        fn_8015E4B4(a, b);
        a[0] = f * 200.0f;
        a[1] = y;
        b[0] = f * 200.0f;
        b[1] = y - 5.0f;
        fn_8015E4B4(a, b);
        a[1] = y;
        b[0] = 200.0f;
        b[1] = y - 5.0f;
        a[0] = 200.0f;
        fn_8015E4B4(a, b);
        y -= (float)(font->unk4 + font->unk14 + 5);
    }
    fn_8015E3B8();
}

inline void Class_80151A6C::fn_80151C68()
{
    int n = (int)floor(unk60 * 1000.0f / 5.0f + 0.5);
    if (n < 0) {
        n = 0;
    }
    if (n) {
        unk70 = 0;
        unkD0 = -0x1F40000;
        unkC8 = 0x1F40000 / n;
        unkCC = 0;
    } else {
        fn_80150A58();
    }
}

inline void Class_80151A6C::fn_80151D08()
{
    int t = (int)floor(unk68 * 655360.0f + 0.5);
    unkD0 = t;
    unkCC = t;
    unk70 = 2;
    unkC8 = 0;
}

inline void Class_80151A6C::fn_80151D74()
{
    Struct_80151A6C_Lock lock;
    if (unk3C || !unk30) {
        return;
    }
    if (unk34) {
            unk30 = 0;
            unk34 = 0;
        } else {
            AXSetVoiceState(unk2C, 0);
            unk30 = 0;
            unk10->fn_800F05AC();
        }
}

inline void Class_80151A6C::fn_80151DFC()
{
    Struct_80151A6C_Lock lock;
    if (!unk34) {
        unk34 = 1;
        if (unk30) {
            AXSetVoiceState(unk2C, 0);
            unk10->fn_800F05AC();
        }
    }
}

inline void Class_80151A6C::fn_80151E68()
{
    Struct_80151A6C_Lock lock;
    if (unk34) {
        unk34 = 0;
        if (unk30) {
            unsigned long a = *(const unsigned long*)&unk2C->unk1B2;
            if (a >= unk1C && a <= unk28) {
                AXSetVoiceState(unk2C, 1);
            }
            unk10->fn_800F0588();
        }
    }
}

inline void Class_80151A6C::fn_80151EF0(float db)
{
#line 677
    ELEM_ASSERT(!released);
    if (!unk3C) {
        unk40 = db;
    }
}

inline void Class_80151A6C::fn_80151F7C(float pan)
{
#line 687
    ELEM_ASSERT(!released);
    if (!unk3C && !unk14 && !lbl_803C029C) {
        int p = (int)floor(pan * 64.0f + 0.5) + 0x40;
        int c;
        if (p > 0) {
            c = 0x7F;
            if (c > p) {
                c = p;
            }
        } else {
            c = 0;
        }
        unk88.pan.unk8 = c;
    }
}

inline void Class_80151A6C::fn_80152068(float pitch)
{
#line 759
    ELEM_ASSERT(!released);
    if (!unk3C) {
        unk44 = pitch;
    }
}

inline void Class_80151A6C::fn_801520F4(const Vec& p)
{
#line 769
    ELEM_ASSERT(!released);
    unk4C = p;
    unk48 = 1;
}

inline void Class_80151A6C::fn_8015218C(float d)
{
#line 777
    ELEM_ASSERT(!released);
    unk58 = d;
    unk48 = 1;
}

inline void Class_80151A6C::fn_80152214(float d)
{
#line 785
    ELEM_ASSERT(!released);
    unk5C = d;
    unk48 = 1;
}

inline void Class_80151A6C::fn_8015229C()
{
#line 793
    ELEM_ASSERT(!released);
    released = 1;
}

int fn_80152480();

// Plays a sound: a channel, or a stereo pair for a stereo sound
Class_801525B8* fn_80152314(const Struct_801500D4_Data* d, Class_800F04A4* c, int loop, int is3D)
{
    if (!fn_80152480()) {
        return 0;
    }
    if (!(is3D || d->unk5 < 2)) {
        Class_801525B8* a = fn_80150DA0(d, 0, c, loop, 0);
        Class_801525B8* b = fn_80150DA0(d, 1, c, loop, 0);
        if (a) {
            if (b) {
                Class_801525B8* r = fn_8015AD40(a, b);
                if (!r) {
                    a->fn_8015229C();
                    b->fn_8015229C();
                }
                return r;
            }
            a->fn_8015229C();
        }
        if (b) {
            b->fn_8015229C();
        }
        return 0;
    }
    return fn_80150DA0(d, 0, c, loop, is3D);
}

// AX: every audio frame
void fn_80152458()
{
    AXARTServiceSounds();
    MIXUpdateSettings();
    fn_801529A0();
}

int fn_80152480()
{
    return lbl_803BF1D8 != 0;
}

// The listener
void fn_80152498(const Vec& p, const Quat& q, const Vec& v)
{
    lbl_80378F10 = p;
    lbl_803BF1E4 = 1;
    lbl_80378F1C.unk0 = q.unk0;
    lbl_80378F1C.unk4 = q.unk4;
    lbl_80378F1C.unk8 = q.unk8;
    lbl_80378F1C.unkC = q.unkC;
    lbl_80378F2C = v;
}

const Vec& fn_8015250C()
{
    return lbl_80378F10;
}

const Quat& fn_80152518()
{
    return lbl_80378F1C;
}

const Vec& fn_80152524()
{
    return lbl_80378F2C;
}

void fn_80152530(int* n)
{
    *n = lbl_803BF1E0;
}

Class_8015253C::Class_8015253C() : Class_80191558(fn_80192DE8(), 0x12)
{
    fn_8018C670(this);
}

Struct_8014BEAC* fn_801525B0()
{
    return lbl_803BF1DC;
}

#include "elem/unk_bittables.h"
