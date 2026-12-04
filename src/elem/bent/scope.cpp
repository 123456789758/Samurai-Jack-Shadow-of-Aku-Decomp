#line 2 "c:/ad/jack/src/elem/bent/scope.cpp"
// The file name is made up (the original's isn't known).
// Per-thread stacks of function scope records, and copies of them for stack reports.
#include <new>
#include <string>

#include "elem/bent/scope.h"
#include "elem/bent/heap.h"

struct OSThread;
extern "C" OSThread* OSGetCurrentThread();
extern "C" int OSDisableInterrupts();
extern "C" int OSRestoreInterrupts(int level);

class InterruptLock {
public:
    InterruptLock() { mLevel = OSDisableInterrupts() != 0; }
    ~InterruptLock() { OSRestoreInterrupts(mLevel); }

    /* 0x00 */ int mLevel;
};

struct ThreadScopes {
    /* 0x00 */ OSThread* mThread;
    /* 0x04 */ CallScope* mInnermost;
};

ThreadScopes g_threadScopes[10] = {{0, 0}};
int lbl_802B15A0[32] = {0};

int g_threadScopeCount = 0;  // slots in use
// Unreferenced
int lbl_803BF2D4 = 0;
int lbl_803BF2D8 = 0;
int lbl_803BF2DC = 0;
int lbl_803BF2E0 = 0;
int lbl_803BF2E4 = 0;
int lbl_803BF2E8 = 0;
float lbl_803BF2EC = -1.0f;
float g_floatZero = 0.0f;

// 0x80180B00
// The current thread's innermost scope, or 0 if all slots are taken
CallScope** getScopeTop()
{
    OSThread* thread = OSGetCurrentThread();
    InterruptLock lock;
    int free = -1;
    for (int i = 0; i < g_threadScopeCount; i++) {
        if (g_threadScopes[i].mThread == thread) {
            return &g_threadScopes[i].mInnermost;
        }
        if (free < 0 && g_threadScopes[i].mInnermost == 0) {
            free = i;
        }
    }
    if (free < 0) {
        if (g_threadScopeCount >= 10) {
            return 0;
        }
        free = g_threadScopeCount++;
    }
    g_threadScopes[free].mThread = thread;
    return &g_threadScopes[free].mInnermost;
}

// 0x80180C0C
// One entry of a captured stack; the module is always "???"
bool getCallStackEntry(const CallStack* stack, int index, std::string& module, std::string& func,
                 std::string& file, int& line)
{
    if (stack != 0 && index < stack->mCount) {
        module = "???";
        if (stack->mEntries[index].mFunction != 0) {
            func = stack->mEntries[index].mFunction;
        } else {
            func = "???";
        }
        if (stack->mEntries[index].mFile != 0) {
            file = stack->mEntries[index].mFile;
        } else {
            file = "???";
        }
        line = stack->mEntries[index].mLine;
        return true;
    }
    module = func = file = "";
    line = 0;
    return false;
}

// 0x80181E2C
CallScope::CallScope(const char* file, int line, const char* func)
{
    mFile = file;
    mLine = line;
    mFunction = func;
    CallScope** top = getScopeTop();
    if (top != 0) {
        mOuter = *top;
        mDepth = mOuter != 0 ? mOuter->mDepth + 1 : 0;
        *top = this;
    }
}

// 0x80181E98
CallScope::~CallScope()
{
    CallScope** top = getScopeTop();
    if (top != 0) {
        *top = (*top)->mOuter;
    }
}

// 0x80181EEC
int fn_80181EEC()
{
    return 1;
}

// 0x80181EF4
void fn_80181EF4()
{
}

// 0x80181EF8
CallStack* captureCallStack()
{
    CallScope** top = getScopeTop();
    int count = 0;
    if (top == 0) {
        return 0;
    }
    for (CallScope* scope = *top; scope != 0; scope = scope->mOuter) {
        count++;
    }
    CallStack* stack = (CallStack*)platformMalloc(count * sizeof(CallStackEntry) + 4);
    if (stack != 0) {
        stack->mCount = count;
        int i = 0;
        for (CallScope* scope = *top; scope != 0; scope = scope->mOuter) {
            const char* file = scope->mFile;
            int line = scope->mLine;
            const char* func = scope->mFunction;
            CallStackEntry& entry = stack->mEntries[i];
            entry.mFile = file;
            entry.mLine = line;
            entry.mFunction = func;
            i++;
        }
    }
    return stack;
}

// 0x80181FA4
int getCallStackDepth(const CallStack* stack)
{
    return stack != 0 ? stack->mCount : 0;
}

// 0x80181FBC
void freeCallStack(CallStack* stack)
{
    platformFree(stack);
}
