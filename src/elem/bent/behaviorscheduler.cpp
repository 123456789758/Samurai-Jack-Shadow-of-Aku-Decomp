#line 2 "c:/ad/jack/src/elem/bent/behaviorscheduler.cpp"
// The file name is made up (the original's isn't known).
// The AI behavior scheduler (elem/bent/behaviorscheduler.h).
#include <new>
#include "elem/bent/behaviorscheduler.h"

// Moves src's stacks to the end of dst
static inline void moveAllStacks(CircularNode* dst, CircularNode* src)
{
    CircularNode* first = src->next;
    if (first != src) {
        unlinkNode(src);
        insertRingAfter(dst->prev, first);
    }
}

// A behavior holding the suspended stacks of a scheduler; gives them back when it runs
class SuspendedStacks : public BehaviorTask {
public:
    ~SuspendedStacks();
    int step();
    int onEvent(const char* msg);

    /* 0x0C */ BehaviorScheduler* mScheduler;
    /* 0x10 */ ListHead mStacks;
};

// 0x80184D0C
BehaviorStack* BehaviorTask::getStack()
{
    return mStack;
}

// 0x80184D14
void BehaviorTask::onSuspend()
{
}

// 0x80184D18
void BehaviorTask::onResume()
{
}

// 0x80184D1C
int BehaviorTask::onEvent(const char* msg)
{
    return 0;
}

// 0x80184D24
int BehaviorTask::sendEvent(const char* msg)
{
    return sendStackEvent(mStack, msg);
}

// 0x80184D48
BehaviorTask::BehaviorTask()
{
    mNext = 0;
    mStack = 0;
}

// 0x80184D68
BehaviorTask::~BehaviorTask()
{
    if (mStack) {
        BehaviorTask** link = &mStack->mTop;
        while (*link != this) {
            link = &(*link)->mNext;
        }
        *link = mNext;
    }
}

// 0x801844C4
void BehaviorScheduler::step()
{
    ListIterator it;
    for (it = begin(); it != end();) {
        BehaviorStack* node = (BehaviorStack*)it.mNode;
        mCurrent = node;
        BehaviorTask* task = node->mTop;
        if (!task) {
            ++it;
            delete mCurrent;
            continue;
        }
        switch (task->step()) {
        case 1:
            delete task;
            break;
        case 4: {
            ListIterator next = it;
            ++next;
            delete task;
            if (!mCurrent->mTop) {
                delete mCurrent;
            }
            it = next;
            break;
        }
        case 2: {
            BehaviorTask* first = task->mStack->mTop;
            BehaviorTask* prev = first;
            if (task != first) {
                while (prev->mNext != task) {
                    prev = prev->mNext;
                }
                mCurrent->mTop = task;
                prev->mNext = 0;
                BehaviorStack* split = new BehaviorStack(this);
                moveToBack(this, split);
                split->pushChain(first);
            }
            break;
        }
        case 5:
            ++it;
            delete mCurrent;
            break;
        case 3:
            ++it;
            break;
        case 0:
            break;
        }
    }
    mCurrent = 0;
}

// 0x801847B0
void BehaviorScheduler::dropOthers()
{
    ListIterator it;
    for (it = begin(); it != end();) {
        BehaviorStack* node = (BehaviorStack*)it.mNode;
        if (node == mCurrent) {
            ++it;
            continue;
        }
        ++it;
        delete node;
    }
}

// 0x80184894
void BehaviorScheduler::suspendOthers()
{
    ListIterator it;
    for (it = begin(); it != end(); ++it) {
        BehaviorTask* task = ((BehaviorStack*)it.mNode)->mTop;
        if (task) {
            task->onSuspend();
        }
    }
    SuspendedStacks* suspended = new SuspendedStacks;
    suspended->mScheduler = this;
    moveAllStacks(&suspended->mStacks, this);
    moveToBack(this, mCurrent);
    mCurrent->pushChain(suspended);
}

// 0x801849B8
int SuspendedStacks::step()
{
    ListIterator it;
    for (it = mStacks.begin(); it != mStacks.end(); ++it) {
        BehaviorTask* task = ((BehaviorStack*)it.mNode)->mTop;
        if (task) {
            task->onResume();
        }
    }
    moveAllStacks(mScheduler, &mStacks);
    BehaviorStack* node = mStack;
    delete this;
    if (node->mTop) {
        node->mTop->onResume();
    }
    return 0;
}

// 0x80184ABC
SuspendedStacks::~SuspendedStacks()
{
    while (!mStacks.empty()) {
        delete (BehaviorStack*)mStacks.next;
    }
}

// 0x80184BF0
int SuspendedStacks::onEvent(const char* msg)
{
    ListIterator it;
    for (it = mStacks.begin(); it != mStacks.end(); ++it) {
        if (((BehaviorStack*)it.mNode)->mTop) {
            ((BehaviorStack*)it.mNode)->mTop->onResume();
        }
        ((BehaviorStack*)it.mNode)->dispatchEvent(msg);
    }
    moveAllStacks(mScheduler, &mStacks);
    return 0;
}
