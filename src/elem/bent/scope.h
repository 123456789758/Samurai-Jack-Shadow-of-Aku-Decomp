#ifndef ELEM_BENT_SCOPE_H
#define ELEM_BENT_SCOPE_H
// The file name is made up (the original's isn't known).
// Function scope record (file, line, function), pushed on a per-thread stack while it lives.
// Defined in elem/bent/scope.cpp.

class CallScope {
public:
    CallScope(const char* file, int line, const char* func);
    ~CallScope();

    /* 0x00 */ const char* mFile;
    /* 0x04 */ int mLine;
    /* 0x08 */ const char* mFunction;  // __FUNCTION__
    /* 0x0C */ CallScope* mOuter;
    /* 0x10 */ int mDepth;
};

#define ELEM_SCOPE(line) CallScope scope(__FILE__, line, __FUNCTION__)

// A copy of the current thread's scope stack, innermost first
struct CallStackEntry {
    /* 0x00 */ const char* mFile;
    /* 0x04 */ int mLine;
    /* 0x08 */ const char* mFunction;
};

struct CallStack {
    /* 0x00 */ int mCount;
    /* 0x04 */ CallStackEntry mEntries[1];  // mCount of them
};

#endif
