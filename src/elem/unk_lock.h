#ifndef ELEM_UNK_LOCK_H
#define ELEM_UNK_LOCK_H
// A scoped interrupt lock: interrupts are disabled while it lives, and the level is kept in the
// object (on the stack, which is where the original keeps it). The names are made up
// (elem/bent/unk_80180B00.cpp has its own InterruptLock). tools/matchkit/rules.py's scoped-lock rule
// emits this name.

extern "C" int OSDisableInterrupts();
extern "C" int OSRestoreInterrupts(int level);

struct InterruptLock {
    InterruptLock() { mLevel = OSDisableInterrupts(); }
    ~InterruptLock() { OSRestoreInterrupts(mLevel); }

    /* 0x0 */ int mLevel;
};

#endif
