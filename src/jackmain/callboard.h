#ifndef JACKMAIN_CALLBOARD_H
#define JACKMAIN_CALLBOARD_H
// The file name is made up (the original's isn't known).
// The board where enemies post rescue calls (jackmain/callboard.cpp): who calls and where to
// come. It is cleared every 30 frames. The names are made up; the functions whose purpose is
// unknown keep their address names.
#include <vector>
#include "elem/bent/taskmanager.h"
#include "elem/bent/vecmath.h"

class CritterAI;
class TaskManager;

struct RescueCall {
    /* 0x00 */ int mId;
    /* 0x04 */ CritterAI* mCaller;  // who calls
    /* 0x08 */ Vec mPoint;  // where to come
};

class CallBoard : public Task {
public:
    // 0x800907B0: the implicit destructor
    CallBoard();
    CallBoard(TaskManager* mgr);
    virtual void update();  // clears it

    void fn_8008F984(CritterAI* ai);  // calls for help behind the player
    void fn_8008FDA0(CritterAI* ai);  // and in front of them
    void post(CritterAI* ai, const RescueCall& call);
    bool isEmpty();
    void rewind();  // rewinds the reading position
    RescueCall* nextCall();
    void removeCurrent();  // removes the current one
    RescueCall* getCurrent();

    /* 0x18 */ std::vector<RescueCall> mCalls;
    /* 0x28 */ RescueCall* mReadPosition;  // the reading position (mCalls.end(): none)
};

#endif
