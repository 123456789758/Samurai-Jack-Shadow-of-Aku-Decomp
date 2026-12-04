#ifndef ELEM_BENT_PAD_H
#define ELEM_BENT_PAD_H
// The file name is made up (the original's isn't known).
// Controller input (elem/bent/pad.cpp; the per-pad helpers are in
// elem/bent/gamecube/system.cpp), and the links behind weak references
// (elem/weakref.h).
#include "elem/macros.h"

class RefList;

// One link in a RefList: a weak reference to the list's owner
class RefLink {
public:
    void detach()
    {
        if (mList) {
            // the list's first link is at its start
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        mList = 0;
        mNext = 0;
    }

    /* 0x00 */ RefList* mList;
    /* 0x04 */ RefLink* mNext;
};

// The links pointing at an object
class RefList {
public:
    RefList() : mFirst(0) {}
    void detachAll();

    /* 0x00 */ RefLink* mFirst;
};

// A stick position
class PadAxis {
public:
    PadAxis() {}
    PadAxis(const PadAxis& other)
    {
        mX = other.mX;
        mY = other.mY;
    }
    PadAxis& operator*=(float scale)
    {
        mX *= scale;
        mY *= scale;
        return *this;
    }
    void set(float x, float y)
    {
        mX = x;
        mY = y;
    }

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
};

enum PadAxisIndex {
    PAD_CONTROL_STICK,
    PAD_C_STICK,
    PAD_DPAD,
    PAD_AXIS_COUNT
};

// mButtons: 0.0 to 1.0 (the triggers are analog)
enum PadButton {
    PAD_A,
    PAD_B,
    PAD_X,
    PAD_Y,
    PAD_Z,
    PAD_L,
    PAD_R,
    PAD_START,
    PAD_UNUSED,  // always 0
    PAD_BUTTON_COUNT
};

// One controller's state (4 of them)
class PadState {
public:
    void reset()
    {
        int i;
        for (i = 0; i < ARRAY_SIZE(mAxes); i++) {
            mAxes[i].set(0.0f, 0.0f);
        }
        for (i = 0; i < ARRAY_SIZE(mButtons); i++) {
            mButtons[i] = 0.0f;
            mPrevButtons[i] = 0.0f;
            mLocked[i] = 0;
        }
        for (i = ARRAY_SIZE(mRumble) - 1; i >= 0; i--) {
            mRumble[i] = 0.0f;
        }
        mConnected = 0;
        mWasConnected = 0;
    }
    int isDown(int button) const { return 0.0f < mButtons[button]; }

    /* 0x00 */ PadAxis mAxes[PAD_AXIS_COUNT];
    /* 0x18 */ float mButtons[PAD_BUTTON_COUNT];
    /* 0x3C */ float mPrevButtons[PAD_BUTTON_COUNT];
    /* 0x60 */ float mRumble[1];  // motor strength; above 0.1 runs it
    /* 0x64 */ int mLocked[PAD_BUTTON_COUNT];  // ignored until released (lockHeldButtons)
    /* 0x88 */ int mConnected;
    /* 0x8C */ int mWasConnected;
    /* 0x90 */ int mIndex;
};

PadState* getPad(int pad);

// elem/bent/gamecube/system.cpp
void updatePadLocks();
void resetPad(PadState* state);
void rescaleStick(PadAxis* out, const PadAxis* in, float lo, float hi);
void savePrevButtons();

#endif
