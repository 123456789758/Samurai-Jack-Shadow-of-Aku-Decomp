#ifndef ELEM_BENT_TASKMANAGER_H
#define ELEM_BENT_TASKMANAGER_H
// The file name is made up (the original's isn't known).
// The task scheduler (elem/bent/taskmanager.cpp; the global one is in globaltasks.cpp). A task
// waits in the list of the frame it should run in; when that frame comes, it moves to the list of
// its priority and gets its virtual update.
// The inline member functions are emitted (in this order) by taskmanager.cpp, which has the
// classes' vtables.

class TaskManager;
class TaskList;

class Task {
public:
    Task();
    Task(TaskManager* manager, int priority);
    virtual ~Task();
    virtual void update() = 0;
    virtual void onRemoved();  // the manager dropped it (TaskManager::removeAll)
    void schedule(int delay);  // runs it in delay frames
    void unschedule();
    float getFrameTime() const;
    void setManager(TaskManager* manager);
    int isInList(TaskList* list) const;
    void scheduleAt(unsigned long frame);

    // 0x801912F0
    void setMaxId() { mId |= 0xFFFFFF; }  // runs it last among its priority
    // 0x80191304
    TaskManager* getManager() const { return mManager; }
    // 0x8019130C
    TaskManager* getManager() { return mManager; }
    // 0x80191314
    unsigned char getPriority() const { return mPriority; }
    // 0x8019131C
    bool isScheduled() const { return mNext != 0; }
    // 0x80191334
    int getFrame() const { return mFrame; }

    inline void setPriority(unsigned char priority);
    inline void unlink();
    inline void linkBefore(Task* node);
    inline void start();  // this frame if the manager hasn't got past it yet, else the next

    /* 0x00 */ Task* mNext;
    /* 0x04 */ Task* mPrev;
    /* 0x08 */ TaskManager* mManager;
    /* 0x0C */ int mFrame;  // when it runs
    union {
        /* 0x10 */ unsigned long mId;  // the update order within a priority
        /* 0x10 */ unsigned char mPriority;  // the top byte of the id
    };
    /* 0x14 vtable (after the fields, as GCC 2.95 places it) */
};

// A circular list of tasks; the head is a task itself
class TaskList : public Task {
public:
    // 0x8019133C: the implicit destructor
    // 0x8019135C
    TaskList()
    {
        mPrev = this;
        mNext = this;
    }
    virtual void update();
    void sortById();

    // 0x801913A0
    Task* first() const { return mNext; }
    // 0x801913A8
    Task* last() const { return mPrev; }
    // 0x801913B0
    void fn_801913B0() {}
    // 0x801913B4
    bool isEmpty() { return mNext == this; }
    // 0x801913C8
    unsigned long count()
    {
        unsigned long count = 0;
        for (Task* task = mNext; task != this; task = task->mNext) {
            count++;
        }
        return count;
    }
};

class TaskManager {
public:
    TaskManager(int frame) : mBeforePriority(0), mFrameTime(1.0f / 60.0f), mScaledFrameTime(1.0f / 60.0f)
    {
        mFrame = frame;
        mEndFrame = frame;
        mRunningPriority = -1;
        mAfterUpdate = 0;
    }
    ~TaskManager();
    void advance(unsigned long frame, float scale);  // runs the frames up to frame
    void removeAll();
    void removeList(TaskList* list);
    int hasPassed(unsigned long frame, unsigned long priority);
    TaskList* listFor(unsigned long frame, unsigned long priority);

    /* 0x000 */ int mFrame;  // the frame being run
    /* 0x004 */ int mEndFrame;  // run up to here
    /* 0x008 */ int mRunningPriority;  // -1 outside advance
    /* 0x00C */ void (*mAfterUpdate)();  // called after each task
    /* 0x010 */ void (*mBeforePriority)(int priority);  // called before the tasks of a priority
    /* 0x014 */ float mFrameTime;
    /* 0x018 */ float mScaledFrameTime;  // mFrameTime times advance's scale
    /* 0x01C */ TaskList mPriorityLists[32];  // this frame's tasks
    /* 0x31C */ TaskList mFrameLists[64];  // the next 64 frames
    /* 0x91C */ TaskList mLaterList;
};

TaskManager* getTaskManager();

// 0x801913F0
inline void Task::setPriority(unsigned char priority)
{
    mPriority = priority;
}

// 0x801913F8
inline void Task::unlink()
{
    mPrev->mNext = mNext;
    mNext->mPrev = mPrev;
    mNext = 0;
    mPrev = 0;
}

// 0x80191420
inline void Task::linkBefore(Task* node)
{
    mNext = node;
    mPrev = node->mPrev;
    mPrev->mNext = this;
    mNext->mPrev = this;
}

// 0x8019143C
inline void Task::start()
{
    if (mManager->hasPassed(mManager->mFrame, mPriority)) {
        schedule(0);
    } else {
        schedule(1);
    }
}

// Runs the task next frame. Not a member, like scheduleNextFrameIfIdle: the updates that
// reschedule themselves reach the task's fields through the base pointer (`this + 8` in the
// projectiles of jackmain/projectile.cpp), which a write in the derived class doesn't give.
static inline void scheduleNextFrame(Task* task)
{
    task->mFrame = task->getManager()->mFrame + 1;
    task->linkBefore(&task->getManager()->mFrameLists[task->mFrame & 63]);
}

// Runs the task next frame unless it is scheduled. Not a member: taskmanager.cpp would emit it.
static inline void scheduleNextFrameIfIdle(Task* task)
{
    if (!task->isScheduled()) {
        task->mFrame = task->getManager()->mFrame + 1;
        task->linkBefore(&task->getManager()->mFrameLists[task->mFrame & 63]);
    }
}

// Task::schedule with an unlink first, written out in jackmain/pignodes.cpp. Not a member: taskmanager.cpp would emit it.
static inline void scheduleInline(Task* task, int delay)
{
    if (task->isScheduled()) {
        task->unlink();
    }
    TaskManager* manager = task->mManager;
    int frame = manager->mFrame + delay;
    task->mFrame = frame;
    if (delay == 0) {
        if (manager->mRunningPriority < 0) {
            task->linkBefore(manager->mFrameLists + (frame & 63));
        } else {
            task->linkBefore(manager->mPriorityLists + task->mPriority);
        }
    } else if ((unsigned long)delay < 64) {
        task->linkBefore(manager->mFrameLists + (frame & 63));
    } else {
        task->linkBefore(&manager->mLaterList);
    }
}

#endif
