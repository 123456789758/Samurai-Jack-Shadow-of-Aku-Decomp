#line 2 "c:/ad/jack/src/elem/bent/pad.cpp"
// The file name is made up (the original's isn't known).
// Controller input: reads the four pads every frame into their state.
#include <new>
#include "elem/bent/pad.h"
#include "elem/bent/taskmanager.h"

struct PADStatus {
    /* 0x00 */ unsigned short button;
    /* 0x02 */ signed char stickX;
    /* 0x03 */ signed char stickY;
    /* 0x04 */ signed char substickX;
    /* 0x05 */ signed char substickY;
    /* 0x06 */ unsigned char triggerLeft;
    /* 0x07 */ unsigned char triggerRight;
    /* 0x08 */ unsigned char analogA;
    /* 0x09 */ unsigned char analogB;
    /* 0x0A */ signed char err;
};

extern "C" int PADInit(void);
extern "C" unsigned long PADRead(PADStatus* status);
extern "C" void PADClamp(PADStatus* status);
extern "C" int PADReset(unsigned long mask);
extern "C" void PADControlMotor(long chan, unsigned long command);
extern "C" void PADSetAnalogMode(unsigned long mode);

// The SDK's pad constants (dolphin/pad.h)
#define PAD_MODE_3 3
#define PAD_MOTOR_STOP 0
#define PAD_MOTOR_RUMBLE 1
#define PAD_MOTOR_STOP_HARD 2
#define PAD_CHAN0_BIT 0x80000000
#define PAD_ERR_NONE 0
#define PAD_ERR_NO_CONTROLLER -1
#define PAD_BUTTON_LEFT 0x0001
#define PAD_BUTTON_RIGHT 0x0002
#define PAD_BUTTON_DOWN 0x0004
#define PAD_BUTTON_UP 0x0008
#define PAD_TRIGGER_Z 0x0010
#define PAD_TRIGGER_R 0x0020
#define PAD_TRIGGER_L 0x0040
#define PAD_BUTTON_A 0x0100
#define PAD_BUTTON_B 0x0200
#define PAD_BUTTON_X 0x0400
#define PAD_BUTTON_Y 0x0800
#define PAD_BUTTON_START 0x1000

extern float g_floatHalf;  // 0.5f (elem/bent/quat.cpp)
extern float g_floatThree;  // 3.0f

// 0x801960B8
void RefList::detachAll()
{
    while (mFirst) {
        mFirst->detach();
    }
}

// One Newton step on the hardware reciprocal square root estimate
static inline float rsqrtStep(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float half = g_floatHalf * estimate;
    return half * (-(estimate * estimate * value - g_floatThree));
}

static inline float clampValue(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

// A stick position with the dead zone applied, at most 1 long
static inline PadAxis readStick(int rawX, int rawY)
{
    PadAxis in;
    in.set(rawX, rawY);
    PadAxis out;
    PadAxis* axis = &out;
    rescaleStick(axis, &in, 1.0f / 72.0f, 0.0186078939f);
    float lengthSq = axis->mX * axis->mX + axis->mY * axis->mY;
    if (lengthSq > 1.0f) {
        *axis *= rsqrtStep(lengthSq);
    }
    return *axis;
}

// Reads the pads every frame (a timer task)
class PadReader : public Task {
public:
    // 0x8019673C: the implicit destructor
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
    PADSetAnalogMode(PAD_MODE_3);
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

// 0x80196200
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
        PADStatus* padStatus = &status[i];
        
        switch (padStatus->err) {
        case PAD_ERR_NO_CONTROLLER:
            pad->mConnected = 0;
            s_rumbling[i] = 0;
            reset |= PAD_CHAN0_BIT >> i;
            break;
        case PAD_ERR_NONE: {
            
            pad->mConnected = 1;
            pad->mAxes[PAD_DPAD].set(((padStatus->button & PAD_BUTTON_LEFT) ? -1 : 0) + ((padStatus->button & PAD_BUTTON_RIGHT) ? 1 : 0),
                                             ((padStatus->button & PAD_BUTTON_UP) ? 1 : 0) + ((PAD_BUTTON_DOWN & padStatus->button) ? -1 : 0));
            pad->mAxes[PAD_CONTROL_STICK] = readStick(padStatus->stickX, padStatus->stickY);
            pad->mAxes[PAD_C_STICK] = readStick(padStatus->substickX, padStatus->substickY);
            pad->mButtons[PAD_UNUSED] = 0.0f;
            pad->mButtons[PAD_A] = (padStatus->button & PAD_BUTTON_A) ? 1.0f : 0.0f;
            pad->mButtons[PAD_B] = (padStatus->button & PAD_BUTTON_B) ? 1.0f : 0.0f;
            pad->mButtons[PAD_X] = (padStatus->button & PAD_BUTTON_X) ? 1.0f : 0.0f;
            pad->mButtons[PAD_Y] = (padStatus->button & PAD_BUTTON_Y) ? 1.0f : 0.0f;
            pad->mButtons[PAD_Z] = (padStatus->button & PAD_TRIGGER_Z) ? 1.0f : 0.0f;
            pad->mButtons[PAD_L] = clampValue(padStatus->triggerLeft * 0.00666933414f, 0.0f, 1.0f);
            pad->mButtons[PAD_R] = clampValue(padStatus->triggerRight * 0.00666933414f, 0.0f, 1.0f);
            pad->mButtons[PAD_START] = (padStatus->button & PAD_BUTTON_START) ? 1.0f : 0.0f;
            float threshold = 0.1f;
            int command = PAD_MOTOR_STOP_HARD;
            if (pad->mRumble[0] > threshold) {
                command = PAD_MOTOR_RUMBLE;
            } else if (pad->mRumble) {
                command = PAD_MOTOR_STOP;
            }
            int on = command == PAD_MOTOR_RUMBLE;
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
