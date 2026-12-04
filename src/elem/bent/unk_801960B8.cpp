#line 2 "c:/ad/jack/src/elem/bent/unk_801960B8.cpp"
// Controller input: reads the four pads every frame into their state.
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

extern float g_floatHalf;  // 0.5f (elem/bent/unk_8018D6C8.cpp)
extern float g_floatThree;  // 3.0f

// 0x801960B8
void RefList::detachAll()
{
    while (mFirst) {
        mFirst->detach();
    }
}

// One Newton step on the hardware reciprocal square root estimate
static inline float rsqrtStep(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float h = g_floatHalf * e;
    return h * (-(e * e * x - g_floatThree));
}

static inline float clampValue(float x, float lo, float hi)
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// A stick position with the dead zone applied, at most 1 long
static inline PadAxis readStick(int x, int y)
{
    PadAxis in;
    in.set(x, y);
    PadAxis out;
    PadAxis* p = &out;
    fn_801991F8(p, &in, 1.0f / 72.0f, 0.0186078939f);
    float l = p->mX * p->mX + p->mY * p->mY;
    if (l > 1.0f) {
        *p *= rsqrtStep(l);
    }
    return *p;
}

// Reads the pads every frame (a timer task)
class PadReader : public Task {
public:
    // 0x8019675C
    PadReader() : Task(getTaskManager(), 2) {}
    void update();
};

static PadState s_pads[4];
static int s_rumbling[4];
static PadReader* s_padReader = 0;

// 0x80196118
void initPads()
{
    PADSetAnalogMode(3);
    PADInit();
    for (int i = 0; i < ARRAY_SIZE(s_pads); i++) {
        resetPad(&s_pads[i]);
        s_rumbling[i] = 0;
        s_pads[i].mIndex = i;
    }
    if (!s_padReader) {
        s_padReader = new PadReader;
        s_padReader->start();
    }
}

void PadReader::update()
{
    // NON-MATCHING: same instructions apart from scheduling and register choice in the stick and
    // button code (the original keeps the stick result pointer in r28, loads the scaled stick's y
    // before storing x, and reuses the 0.0 of the unk18[8] store for the A button)
    savePrevButtons();
    PADStatus status[4];
    PADRead(status);
    PADClamp(status);
    unsigned long reset = 0;
    for (int i = 0; i <= 3; i++) {
        PadState* pad = &s_pads[i];
        PADStatus* s = &status[i];
        
        switch (s->err) {
        case -1:
            pad->mConnected = 0;
            s_rumbling[i] = 0;
            reset |= 0x80000000 >> i;
            break;
        case 0: {
            
            pad->mConnected = 1;
            pad->mAxes[2].set(((s->button & 1) ? -1 : 0) + ((s->button & 2) ? 1 : 0),
                                             ((s->button & 8) ? 1 : 0) + ((4 & s->button) ? -1 : 0));
            pad->mAxes[0] = readStick(s->stickX, s->stickY);
            pad->mAxes[1] = readStick(s->substickX, s->substickY);
            pad->mButtons[8] = 0.0f;
            pad->mButtons[0] = (s->button & 0x100) ? 1.0f : 0.0f;
            pad->mButtons[1] = (s->button & 0x200) ? 1.0f : 0.0f;
            pad->mButtons[2] = (s->button & 0x400) ? 1.0f : 0.0f;
            pad->mButtons[3] = (s->button & 0x800) ? 1.0f : 0.0f;
            pad->mButtons[4] = (s->button & 0x10) ? 1.0f : 0.0f;
            pad->mButtons[5] = clampValue(s->triggerLeft * 0.00666933414f, 0.0f, 1.0f);
            pad->mButtons[6] = clampValue(s->triggerRight * 0.00666933414f, 0.0f, 1.0f);
            pad->mButtons[7] = (s->button & 0x1000) ? 1.0f : 0.0f;
            float threshold = 0.1f;
            int command = 2;
            if (pad->mRumble[0] > threshold) {
                command = 1;
            } else if (pad->mRumble) {
                command = 0;
            }
            int on = command == 1;
            if (on != s_rumbling[i]) {
                PADControlMotor(i, command);
                s_rumbling[i] = on;
            }
            break;
        }
        }
    }
    if (reset) {
        PADReset(reset);
    }
    updatePadLocks();
    mFrame = getManager()->mFrame + 1;
    linkBefore(&getManager()->mFrameLists[mFrame & 63]);
}

// 0x801967A8
PadState* getPad(int pad)
{
    return &s_pads[pad];
}

#include "elem/unk_static48.h"
