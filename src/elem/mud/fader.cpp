#line 2 "c:/ad/jack/src/elem/mud/fader.cpp"
// The file name is made up (the original's isn't known).
// A screen fader: a timer task that moves a color's alpha towards 0 (fade in) or 1 (fade out)
// over a number of seconds. Fader is named after the sim's fader (real (assert), elem/mud/sim.h).
#include <new>
#include "elem/bent/taskmanager.h"
#include "elem/bent/labels.h"

class Fader {
public:
    virtual void fadeIn(float seconds, const LabelColor& color) = 0;
    virtual void fadeOut(float seconds, const LabelColor& color) = 0;
    virtual const LabelColor& getColor() = 0;
    virtual float getAttenuation() = 0;  // for the sound: 0 to -100 dB
    virtual bool isDone() = 0;
    // 0x800FE7E4
    virtual ~Fader() {}

    /* 0x00 vtable */
};

class TaskFader : public Fader, public Task {
public:
    // NON-MATCHING: the original has no out-of-line copy of the constructor
    TaskFader(TaskManager* manager) : Task(manager, 9), mTargetAlpha(0.0f), mStep(0.0f), mColor(0.0f, 0.0f, 0.0f, 0.0f) {}
    virtual ~TaskFader();
    virtual void fadeIn(float seconds, const LabelColor& color);
    virtual void fadeOut(float seconds, const LabelColor& color);
    virtual bool isDone();
    virtual const LabelColor& getColor();
    virtual float getAttenuation();
    virtual void update();

    // (0x04 Task, its vtable at 0x18)
    /* 0x1C */ float mTargetAlpha;  // 0 fading in, 1 fading out
    /* 0x20 */ float mStep;  // per frame
    /* 0x24 */ LabelColor mColor;
    /* 0x34 */ char unk34[0x10];
};

// Task::schedule(0), inlined
static inline void scheduleNowInline(Task* task)
{
    TaskManager* const manager = task->mManager;
    task->mFrame = manager->mFrame;
    if (manager->mRunningPriority < 0) {
        task->linkBefore(manager->mFrameLists + (task->mFrame & 63));
    } else {
        task->linkBefore(manager->mPriorityLists + task->mPriority);
    }
}

// Task::unschedule, inlined
static inline void unscheduleInline(Task* task)
{
    if (task->isScheduled()) {
        task->unlink();
    }
}

// 0x800FE754
// The sim's fader (jackmain/game.cpp)
Fader* createFader(TaskManager* manager)
{
    return new TaskFader(manager);
}

// 0x800FE818
TaskFader::~TaskFader()
{
}

// 0x800FE884
void TaskFader::fadeIn(float seconds, const LabelColor& color)
{
    // NON-MATCHING: 34 of 61 instructions differ.
    mTargetAlpha = 0.0f;
    mColor = color;
    unscheduleInline(this);
    if (seconds > 0.0f) {
        mColor.mAlpha = 1.0f;
        mStep = (-1.0f / 60.0f) / seconds;
        scheduleNowInline(this);
    } else {
        mColor.mAlpha = 0.0f;
    }
}

// 0x800FE978
void TaskFader::fadeOut(float seconds, const LabelColor& color)
{
    // NON-MATCHING: 33 of 61 instructions differ.
    mTargetAlpha = 1.0f;
    mColor = color;
    unscheduleInline(this);
    if (seconds > 0.0f) {
        mColor.mAlpha = 0.0f;
        mStep = (1.0f / 60.0f) / seconds;
        scheduleNowInline(this);
    } else {
        mColor.mAlpha = 1.0f;
    }
}

// 0x800FEA6C
bool TaskFader::isDone()
{
    return mColor.mAlpha == mTargetAlpha;
}

// 0x800FEA84
const LabelColor& TaskFader::getColor()
{
    return mColor;
}

static inline float scaleAdd(float base, float scale, float value)
{
    return base + value * scale;
}

// 0x800FEA8C
float TaskFader::getAttenuation()
{
    return scaleAdd(0.0f, -100.0f, mColor.mAlpha);
}

// 0x800FEAA8
void TaskFader::update()
{
    // NON-MATCHING: ours turns a branch into fsel; 14 of 54 instructions differ (ours has 3 fewer).
    float alpha = mColor.mAlpha + mStep;
    if (alpha > 0.0f) {
        mColor.mAlpha = (alpha < 1.0f ? alpha : 1.0f);
    } else {
        mColor.mAlpha = 0.0f;
    }
    if (mColor.mAlpha == mTargetAlpha) {
        unscheduleInline(this);
    } else {
        scheduleNextFrame(this);
    }
}

#include "elem/unk_static88.h"
