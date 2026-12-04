#line 2 "c:/ad/jack/src/elem/mud/luacoroutine.cpp"
// The file name is made up (the original's isn't known).
// A timer task that runs a Lua function as a coroutine: it resumes it each time it is due, and the
// coroutine yields the number of frames until the next time.
#include <new>
#include "elem/mud/elua.h"
#include "elem/bent/taskmanager.h"

class ScriptTask : public Task {
public:
    // 0x80109D80
    ScriptTask(TaskManager* manager, int priority)
        : Task(manager, priority), mThread(0), mArgCount(0), mRef(LUA_NOREF)
    {
    }
    virtual ~ScriptTask();
    virtual void update();
    virtual void onRemoved();

    /* 0x18 */ lua_State* mThread;  // the coroutine
    /* 0x1C */ int mArgCount;      // for the next resume
    /* 0x20 */ int mRef;           // the coroutine's registry reference
};

// Task::schedule, inlined
static inline void scheduleTask(Task* task, int delay)
{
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

// Moves the function (and its arguments) on the stack to a new coroutine and starts it next frame
static inline void startCoroutine(lua_State* L, TaskManager* manager, int priority)
{
    ScriptTask* task = new ScriptTask(manager, priority);
    task->mThread = lua_newthread(L);
    task->mRef = luaL_ref(L, LUA_REGISTRYINDEX);
    lua_xmove(L, task->mThread, 1);
    task->mArgCount = lua_gettop(L);
    lua_xmove(L, task->mThread, task->mArgCount);
    task->mFrame = task->mManager->mFrame + 1;
    task->linkBefore(&task->mManager->mFrameLists[task->mFrame & 63]);
}

// 0x801099C4
// Starts the global function name
int startScript(TaskManager* manager, int priority, const char* name)
{
    // NON-MATCHING: file order. The code matches, but both creators are deferred here (about 70
    // RTL insns, the limit is 88), while the original emits them before update
    lua_State* L = g_luaState;
    lua_pushstring(g_luaState, name);
    lua_gettable(L, LUA_GLOBALSINDEX);
    if (lua_type(L, 1) == LUA_TNIL) {
        lua_settop(L, -2);
        return 0;
    }
    startCoroutine(L, manager, priority);
    return 1;
}

// 0x80109AF4
// Starts the function with registry reference ref
int startScriptRef(TaskManager* manager, int priority, int ref)
{
    if (ref != LUA_NOREF) {
        lua_State* L = g_luaState;
        lua_rawgeti(g_luaState, LUA_REGISTRYINDEX, ref);
        if (lua_type(L, 1) != LUA_TNIL) {
            startCoroutine(L, manager, priority);
            return 1;
        }
        lua_settop(L, -2);
    }
    return 0;
}

// 0x80109C20
void ScriptTask::update()
{
    int status = lua_resume(mThread, mArgCount);
    mArgCount = 0;
    if (0 != status) {
        delete this;
    } else {
        if (lua_gettop(mThread) == 1 && lua_isnumber(mThread, 1)) {
            int delay = (int)lua_tonumber(mThread, 1);
            scheduleTask(this, delay < 1 ? 1 : delay);
        } else {
            delete this;
        }
    }
}

// 0x80109DD0
ScriptTask::~ScriptTask()
{
    if (mThread) {
        luaL_unref(mThread, LUA_REGISTRYINDEX, mRef);
    }
}

// 0x80109E2C
void ScriptTask::onRemoved()
{
    delete this;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
