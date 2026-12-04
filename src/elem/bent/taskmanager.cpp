#line 2 "c:/ad/jack/src/elem/bent/taskmanager.cpp"
// The file name is made up (the original's isn't known).
// The task scheduler (elem/bent/taskmanager.h).
#include <new>
#include "elem/macros.h"
#include "elem/bent/taskmanager.h"

unsigned long g_lastTaskId = 0;

// 0x80191498
void Task::schedule(int delay)
{
    TaskManager* manager = mManager;
    int frame = manager->mFrame + delay;
    mFrame = frame;
    if (delay == 0) {
        if (manager->mRunningPriority < 0) {
            linkBefore(manager->mFrameLists + (frame & 63));
        } else {
            linkBefore(manager->mPriorityLists + mPriority);
        }
    } else if ((unsigned long)delay < 64) {
        linkBefore(manager->mFrameLists + (frame & 63));
    } else {
        linkBefore(&manager->mLaterList);
    }
}

// 0x8019150C
void Task::unschedule()
{
    if (isScheduled()) {
        unlink();
    }
}

// 0x8019154C
float Task::getFrameTime() const
{
    return mManager->mScaledFrameTime;
}

// 0x80191558
Task::Task() : mNext(0), mPrev(0), mManager(0), mFrame(0), mId(++g_lastTaskId)
{
    mPriority = 0;
}

// 0x80191594
Task::Task(TaskManager* manager, int priority)
    : mNext(0), mPrev(0), mManager(manager), mFrame(0), mId(++g_lastTaskId)
{
    mPriority = priority;
}

// 0x801915D0
Task::~Task()
{
    unschedule();
}

// 0x80191640
void Task::onRemoved()
{
}

// 0x80191644
void Task::setManager(TaskManager* manager)
{
    unschedule();
    mManager = manager;
}

// 0x80191688
int Task::isInList(TaskList* list) const
{
    for (Task* task = list->mNext; task != list; task = task->mNext) {
        if (task == this) {
            return 1;
        }
    }
    return 0;
}

// 0x801916B8
void TaskList::update()
{
}

Task* mergeSortTasks(Task* list, unsigned long count);

// 0x801916BC
void TaskList::sortById()
{
    unsigned long count = 0;
    int sorted = 1;
    unsigned long last = 0;
    for (Task* task = mNext; task != this; task = task->mNext) {
        if (task->mId < last) {
            sorted = 0;
        }
        last = task->mId;
        count++;
    }
    if (!sorted && count > 1) {
        mPrev->mNext = 0;
        mNext = mergeSortTasks(mNext, count);
        Task* prev = this;
        for (Task* task = mNext; task != 0; task = task->mNext) {
            task->mPrev = prev;
            prev = task;
        }
        prev->mNext = this;
        mPrev = prev;
    }
}

// 0x80190F58
// Merge sort of a null-terminated list of count (>= 2) tasks by id
Task* mergeSortTasks(Task* list, unsigned long count)
{
    if (count == 2) {
        Task* second = list->mNext;
        if (list->mId < second->mId) {
            return list;
        }
        second->mNext = list;
        list->mNext = 0;
        return second;
    }
    // Split after the second count / 2
    Task* other = list;
    for (unsigned long i = count / 2 - 1; i != 0; i--) {
        other = other->mNext;
    }
    Task* rest = other->mNext;
    other->mNext = 0;
    other = rest;
    if (count > 3) {
        list = mergeSortTasks(list, count / 2);
    }
    other = mergeSortTasks(other, count - count / 2);
    // Merge, taking runs from either list
    Task* head;
    Task* prev;
    unsigned long key;
    if (list->mId < other->mId) {
        head = list;
    take_list:
        key = other->mId;
        do {
            prev = list;
            list = list->mNext;
            if (list == 0) {
                goto list_end;
            }
        } while (list->mId < key);
        prev->mNext = other;
        goto take_other;
    list_end:
        prev->mNext = other;
        return head;
    } else {
        head = other;
    take_other:
        key = list->mId;
        do {
            prev = other;
            other = other->mNext;
            if (other == 0) {
                goto other_end;
            }
        } while (other->mId < key);
        prev->mNext = list;
        goto take_list;
    other_end:
        prev->mNext = list;
        return head;
    }
}

// 0x80191084
void TaskManager::advance(unsigned long frame, float scale)
{
    mScaledFrameTime = mFrameTime * scale;
    while ((unsigned long)mEndFrame < frame) {
        mFrame = mEndFrame++;
        // The far list's tasks for the frame that now enters the buckets
        int last = mFrame + 63;
        TaskList* bucket = &mFrameLists[last & 63];
        for (Task* task = mLaterList.mNext; task != &mLaterList;) {
            Task* next = task->mNext;
            if (task->mFrame == last) {
                task->unlink();
                task->linkBefore(bucket);
            }
            task = next;
        }
        // The tasks of this frame go to the lists of their priority
        TaskList* current = &mFrameLists[mFrame & 63];
        if (current->mNext != current) {
            Task* next = current->mNext;
            do {
                Task* task = next;
                next = next->mNext;
                TaskList* list = &mPriorityLists[task->mPriority];
                task->mNext = list;
                task->mPrev = list->mPrev;
                task->mPrev->mNext = task;
                list->mPrev = task;
            } while (next != current);
            current->mPrev = current->mNext = current;
            for (mRunningPriority = 0; mRunningPriority < ARRAY_SIZE(mPriorityLists); mRunningPriority++) {
                TaskList* list = &mPriorityLists[mRunningPriority];
                if (list->mNext != list) {
                    if (mBeforePriority) {
                        mBeforePriority(mRunningPriority);
                    }
                    list->sortById();
                    do {
                        Task* task = list->mNext;
                        list->mNext = task->mNext;
                        list->mNext->mPrev = list;
                        task->mNext = 0;
                        task->mPrev = 0;
                        task->update();
                        if (mAfterUpdate) {
                            mAfterUpdate();
                        }
                    } while (list->mNext != list);
                }
            }
        }
    }
    mRunningPriority = -1;
    mFrame = mEndFrame;
}

// 0x8019176C
TaskManager::~TaskManager()
{
    removeAll();
}

// 0x80191838
void TaskManager::removeAll()
{
    for (int i = 0; i < ARRAY_SIZE(mPriorityLists); i++) {
        removeList(&mPriorityLists[i]);
    }
    for (int i = 0; i < ARRAY_SIZE(mFrameLists); i++) {
        removeList(&mFrameLists[i]);
    }
    removeList(&mLaterList);
}

// 0x801918B0
void TaskManager::removeList(TaskList* list)
{
    while (list->mNext != list) {
        Task* task = list->mNext;
        task->mPrev->mNext = task->mNext;
        task->mNext->mPrev = task->mPrev;
        task->mPrev = task->mNext = 0;
        task->onRemoved();
    }
}

// 0x80191930
int TaskManager::hasPassed(unsigned long frame, unsigned long priority)
{
    if (frame < (unsigned long)mFrame) {
        return 0;
    }
    if (frame < (unsigned long)mEndFrame) {
        return (unsigned long)mRunningPriority < priority;
    }
    return 1;
}

// 0x8019196C
TaskList* TaskManager::listFor(unsigned long frame, unsigned long priority)
{
    if (frame < (unsigned long)mEndFrame) {
        return &mPriorityLists[priority];
    }
    if (frame < (unsigned long)mEndFrame + 64) {
        return &mFrameLists[frame & 63];
    }
    return &mLaterList;
}

// 0x801919B4
void Task::scheduleAt(unsigned long frame)
{
    mFrame = frame;
    linkBefore(mManager->listFor(frame, mPriority));
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
