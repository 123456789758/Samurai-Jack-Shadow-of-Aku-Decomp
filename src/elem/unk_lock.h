#ifndef ELEM_UNK_LOCK_H
#define ELEM_UNK_LOCK_H
// A scoped interrupt lock: interrupts are disabled while it lives, and the level is kept in the
// object (on the stack, which is where the original keeps it). All names are placeholders (see
// CLAUDE.md).

extern "C" int OSDisableInterrupts();
extern "C" int OSRestoreInterrupts(int level);

struct Struct_80151A6C_Lock {
    Struct_80151A6C_Lock() { unk0 = OSDisableInterrupts(); }
    ~Struct_80151A6C_Lock() { OSRestoreInterrupts(unk0); }

    int unk0;
};

#endif
