#ifndef ELEM_BENT_BEHAVIORSCHEDULER_H
#define ELEM_BENT_BEHAVIORSCHEDULER_H
// The file name is made up (the original's isn't known).
// The AI behavior scheduler (elem/bent/behaviorscheduler.cpp, and elem/bent/behaviorstacks.cpp). The
// scheduler has a list of stacks; each stack is a chain of behaviors, and only its top one runs.
// The enemies' behaviors (jackmain) derive from BehaviorTask.
#include "elem/bent/staged.h"
#include "elem/bent/pad.h"

class BehaviorScheduler;
class BehaviorStack;

class BehaviorTask {
public:
    BehaviorTask();
    virtual ~BehaviorTask();
    // Runs a step: 0 runs again, 1 ends the task, 2 moves the tasks above it to a stack of their
    // own, 3 goes on to the next stack, 4 ends the task and drops its stack if that is now empty, 5
    // drops its stack
    virtual int step() = 0;
    virtual void onSuspend();  // another stack took over (BehaviorScheduler::suspendOthers)
    virtual void onResume();
    virtual int onEvent(const char* msg);  // a named event (a const char*); nonzero if handled
    BehaviorStack* getStack();
    int sendEvent(const char* msg);

    /* 0x00 */ BehaviorTask* mNext;  // the one below it on its stack
    /* 0x04 */ BehaviorStack* mStack;
    /* 0x08 vtable */
};

extern "C" int sendStackEvent(BehaviorStack* node, const char* msg);  // elem/bent/behaviorstacks.cpp

// One stack of behaviors in the scheduler's list
class BehaviorStack : public CircularNode {
public:
    BehaviorStack(BehaviorScheduler* owner) : mTop(0), mScheduler(owner), unk14(0) {}
    ~BehaviorStack()
    {
        while (mTop) {
            delete mTop;
        }
        mRefs.detachAll();
    }
    void pushChain(BehaviorTask* chain)
    {
        if (chain) {
            BehaviorTask* last = chain;
            while (last->mNext) {
                last->mStack = this;
                last = last->mNext;
            }
            last->mNext = mTop;
            last->mStack = this;
            mTop = chain;
        }
    }
    int dispatchEvent(const char* msg)  // pops behaviors until one handles msg
    {
        while (mTop) {
            BehaviorTask* task = mTop;
            if (task->onEvent(msg)) {
                return 1;
            }
            delete task;
        }
        return 0;
    }

    /* 0x08 */ RefList mRefs;
    /* 0x0C */ BehaviorTask* mTop;
    /* 0x10 */ BehaviorScheduler* mScheduler;
    /* 0x14 */ int unk14;
};

class BehaviorScheduler : public ListHead {
public:
    BehaviorScheduler();
    ~BehaviorScheduler();
    void step();  // runs a step of every stack
    void dropOthers();  // drops all stacks but the current one
    void suspendOthers();  // parks the other stacks behind a behavior on the current one
    BehaviorStack* split(BehaviorTask* task);  // moves the behaviors above task to a stack of their own

    /* 0x08 */ BehaviorStack* mCurrent;  // the stack being run
};

#endif
