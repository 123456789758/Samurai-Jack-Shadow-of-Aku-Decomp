#line 2 "c:/ad/jack/src/elem/bent/unk_801960B8.cpp"
// Controller input: reads the four pads every frame into their state. All names are placeholders
// (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80190F58.h"

struct PADStatus {
    unsigned short button;
    signed char stickX;
    signed char stickY;
    signed char substickX;
    signed char substickY;
    unsigned char triggerLeft;
    unsigned char triggerRight;
    unsigned char analogA;
    unsigned char analogB;
    signed char err;
};

extern "C" int PADInit(void);
extern "C" unsigned long PADRead(PADStatus* status);
extern "C" void PADClamp(PADStatus* status);
extern "C" int PADReset(unsigned long mask);
extern "C" void PADControlMotor(long chan, unsigned long command);
extern "C" void PADSetAnalogMode(unsigned long mode);

extern float lbl_803BF2F4;  // 0.5f (elem/bent/unk_8018D6C8.cpp)
extern float lbl_803BF300;  // 3.0f

void Class_801960B8::fn_801960B8()
{
    while (unk0) {
        unk0->fn_801960B8_inline();
    }
}

// One Newton step on the hardware reciprocal square root estimate
static inline float fn_801960B8_inline(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float h = lbl_803BF2F4 * e;
    return h * (-(e * e * x - lbl_803BF300));
}

static inline float fn_801960B8_inline2(float x, float lo, float hi)
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// A stick position with the dead zone applied, at most 1 long
static inline Class_801991F8 fn_801960B8_inline3(int x, int y)
{
    Class_801991F8 in;
    in.fn_80199134_inline2(x, y);
    Class_801991F8 out;
    Class_801991F8* p = &out;
    fn_801991F8(p, &in, 1.0f / 72.0f, 0.0186078939f);
    float l = p->unk0 * p->unk0 + p->unk4 * p->unk4;
    if (l > 1.0f) {
        *p *= fn_801960B8_inline(l);
    }
    return *p;
}

// Reads the pads every frame
class Class_8019675C : public Class_80191558 {
public:
    Class_8019675C() : Class_80191558(fn_80192DE8(), 2) {}
    void fn_801916B8();
};

static Class_80199134 lbl_8038AFFC[4];
static int lbl_8038B24C[4];  // rumbling
static Class_8019675C* lbl_803BF3A8 = 0;

void fn_80196118()
{
    PADSetAnalogMode(3);
    PADInit();
    for (int i = 0; i <= 3; i++) {
        fn_80199134(&lbl_8038AFFC[i]);
        lbl_8038B24C[i] = 0;
        lbl_8038AFFC[i].unk90 = i;
    }
    if (!lbl_803BF3A8) {
        lbl_803BF3A8 = new Class_8019675C;
        lbl_803BF3A8->fn_80191558_inline6();
    }
}

void Class_8019675C::fn_801916B8()
{
    // NON-MATCHING: same instructions apart from scheduling and register choice in the stick and
    // button code (the original keeps the stick result pointer in r28, loads the scaled stick's y
    // before storing x, and reuses the 0.0 of the unk18[8] store for the A button)
    fn_80199280();
    PADStatus status[4];
    PADRead(status);
    PADClamp(status);
    unsigned long reset = 0;
    for (int i = 0; i <= 3; i++) {
        Class_80199134* pad = &lbl_8038AFFC[i];
        PADStatus* s = &status[i];
        
        switch (s->err) {
        case -1:
            pad->unk88 = 0;
            lbl_8038B24C[i] = 0;
            reset |= 0x80000000 >> i;
            break;
        case 0: {
            
            pad->unk88 = 1;
            pad->unk0[2].fn_80199134_inline2(((s->button & 1) ? -1 : 0) + ((s->button & 2) ? 1 : 0),
                                             ((s->button & 8) ? 1 : 0) + ((4 & s->button) ? -1 : 0));
            pad->unk0[0] = fn_801960B8_inline3(s->stickX, s->stickY);
            pad->unk0[1] = fn_801960B8_inline3(s->substickX, s->substickY);
            pad->unk18[8] = 0.0f;
            if ((s->button & 0x100)) {
                pad->unk18[0] = 1.0f;
            } else {
                pad->unk18[0] = 0.0f;
            }
            pad->unk18[1] = (s->button & 0x200) ? 1.0f : 0.0f;
            pad->unk18[2] = (s->button & 0x400) ? 1.0f : 0.0f;
            pad->unk18[3] = (s->button & 0x800) ? 1.0f : 0.0f;
            pad->unk18[4] = (s->button & 0x10) ? 1.0f : 0.0f;
            pad->unk18[5] = fn_801960B8_inline2(s->triggerLeft * 0.00666933414f, 0.0f, 1.0f);
            pad->unk18[6] = fn_801960B8_inline2(s->triggerRight * 0.00666933414f, 0.0f, 1.0f);
            pad->unk18[7] = (s->button & 0x1000) ? 1.0f : 0.0f;
            float threshold = 0.1f;
            int command = 2;
            if (pad->unk60[0] > threshold) {
                command = 1;
            } else if (pad->unk60) {
                command = 0;
            }
            int on = command == 1;
            if (on != lbl_8038B24C[i]) {
                PADControlMotor(i, command);
                lbl_8038B24C[i] = on;
            }
            break;
        }
        }
    }
    if (reset) {
        PADReset(reset);
    }
    fn_80198FCC();
    unkC = fn_80191558_inline5()->unk0 + 1;
    fn_80191558_inline4(&fn_80191558_inline5()->unk31C[unkC & 63]);
}

Class_80199134* fn_801967A8(int pad)
{
    return &lbl_8038AFFC[pad];
}

#include "elem/unk_static48.h"
