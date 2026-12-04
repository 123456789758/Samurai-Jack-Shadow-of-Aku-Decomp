#ifndef JACKMAIN_TIMERTASK_H
#define JACKMAIN_TIMERTASK_H
// The file name is made up (the original's isn't known).
// A timer (jackmain/timertask.cpp): a task that adds the scheduler's frame time each frame until
// the duration has passed. The names are made up, and the unmatched functions keep their address
// names.
#include "elem/bent/taskmanager.h"

class FrameTimer : public Task {
public:
    FrameTimer(TaskManager* s, int prio);
    virtual ~FrameTimer();
    virtual void update();

    int isStopped();
    int isRunning();
    int isPaused();
    int isDone();
    float getTime();  // the time passed
    float getFraction();  // the fraction passed
    void startTimer(float t);  // starts it
    void resumeTimer();  // resumes it
    void pauseTimer();  // pauses it
    void stopTimer();  // stops it

    /* 0x18 */ float mDuration;
    /* 0x1C */ float mTime;  // time passed
    /* 0x20 */ int mState;  // 0 stopped, 1 running, 2 paused, 3 done
};

#endif
