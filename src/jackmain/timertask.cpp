#line 2 "c:/ad/jack/src/jackmain/timertask.cpp"
// The file name is made up (the original's isn't known).
// The timer (jackmain/timertask.h). The names are made up, and the unmatched functions keep
// their address names.
#include <new>
#include "elem/bent/taskmanager.h"
#include "jackmain/timertask.h"

// 0x800DFEC0
void FrameTimer::update()
{
    if (mState == 1) {
        mTime += mManager->mScaledFrameTime;
        if (mTime >= mDuration) {
            mState = 3;
        } else {
            mFrame = mManager->mFrame + 1;
            linkBefore(&mManager->mFrameLists[mFrame & 63]);
        }
    }
}

// 0x800DFF34
int FrameTimer::isStopped()
{
    return mState == 0;
}

// 0x800DFF44
int FrameTimer::isRunning()
{
    return mState == 1;
}

// 0x800DFF58
int FrameTimer::isPaused()
{
    return mState == 2;
}

// 0x800DFF6C
int FrameTimer::isDone()
{
    return mState == 3;
}

// 0x800DFF80
float FrameTimer::getTime()
{
    return mTime;
}

// 0x800DFF88
float FrameTimer::getFraction()
{
    return mTime / mDuration;
}

// 0x800DFF98
FrameTimer::FrameTimer(TaskManager* manager, int prio)
    : Task(manager, prio), mDuration(0.0f), mTime(0.0f), mState(0)
{
}

// 0x800DFFEC
FrameTimer::~FrameTimer()
{
    if (isScheduled()) {
        if (isScheduled()) {
            unlink();
        }
    }
}

// 0x800E0068
void FrameTimer::startTimer(float time)
{
    if (mState == 0) {
        mDuration = time;
        mTime = 0.0f;
        if (!isScheduled()) {
            start();
        }
        mState = 1;
    }
}

// 0x800E0104
void FrameTimer::resumeTimer()
{
    if (mState == 2) {
        if (!isScheduled()) {
            start();
        }
        mState = 1;
    }
}

// 0x800E0190
void FrameTimer::pauseTimer()
{
    if (mState == 1) {
        mState = 2;
        if (isScheduled()) {
            if (isScheduled()) {
                unlink();
            }
        }
    }
}

// 0x800E01F8
void FrameTimer::stopTimer()
{
    mState = 0;
}

#include "elem/unk_static48.h"
