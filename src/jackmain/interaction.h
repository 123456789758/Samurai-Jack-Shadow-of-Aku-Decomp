#ifndef JACKMAIN_INTERACTION_H
#define JACKMAIN_INTERACTION_H
// The file name is made up (the original's isn't known).
// The player's interaction task (jackmain/interaction.cpp) and the messages it sends to the object
// it picked. The names are made up, and the unmatched functions keep their address names.
#include "elem/thing.h"
#include "elem/weakref.h"
#include "elem/mud/sim.h"

class AABox;

// A button message
struct ButtonMessage {
    ButtonMessage(Thing* from, float button, int changed)
    {
        mType = 0;
        mFrom = from;
        mButton = button;
        mChanged = changed;
    }

    /* 0x00 */ int mType;  // 0
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ float mButton;
    /* 0x0C */ int mChanged;
};

// A stick message
struct StickMessage {
    StickMessage(Thing* from, float x, float y, int c)
    {
        mType = 1;
        mFrom = from;
        mX = x;
        mY = y;
        unk10 = c;
    }

    /* 0x00 */ int mType;  // 1
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ float mX;
    /* 0x0C */ float mY;
    /* 0x10 */ int unk10;
};

// A point for the sim (sim->unkDC->unk14)
struct Struct_802CABC0 {
    /* 0x00 */ Vec unk0;
    /* 0x0C */ int unkC;
};

class PlayerInteraction : public Task {
public:
    // 0x80004B5C: the implicit destructor
    PlayerInteraction(Sim* sim);
    virtual void update();  // fn_80003E38

    // ordinary functions, defined before the update so that it inlines them
    void setPlayer(Thing* player);
    void setEnabled(int on);
    void fn_80004BC4();
    void sendButton(float button);
    void sendStick(float x, float y, int c);
    void fn_80004CCC(const Vec* p);

    int fn_80003578(const AABox& box, float* out);  // in front of the player
    int fn_80003B8C();  // picks the target

    /* 0x18 */ int mState;
    /* 0x1C */ int mEnabled;
    /* 0x20 */ Sim* mSim;
    /* 0x24 */ Thing* mPlayer;
    /* 0x28 */ WeakRef<Thing> mTarget;
    /* 0x30 */ float mLastButton;  // the previous button
    /* 0x34 */ float mLastStick;  // the previous stick
    /* 0x38 */ float unk38;
};

extern PlayerInteraction* g_playerInteraction;  // the player's (jackmain/gameplatforms.cpp)

#endif
