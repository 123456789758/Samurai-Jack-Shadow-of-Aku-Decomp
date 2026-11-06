#ifndef ELEM_BENT_UNK_80180B00_H
#define ELEM_BENT_UNK_80180B00_H
// Function scope record (file, line, function), pushed on a per-thread stack while it lives.
// Defined in elem/bent/unk_80180B00.cpp. All names are placeholders (see CLAUDE.md).

class Class_80181E2C {
public:
    Class_80181E2C(const char* file, int line, const char* func);
    ~Class_80181E2C();

    const char* unk0;
    int unk4;
    const char* unk8;
    Class_80181E2C* unkC;  // enclosing scope
    int unk10;             // depth
};

#define ELEM_SCOPE() Class_80181E2C scope(__FILE__, __LINE__, __FUNCTION__)

// A copy of the current thread's scope stack, innermost first
struct Class_80181EF8_Entry {
    const char* unk0;  // file
    int unk4;          // line
    const char* unk8;  // function
};

struct Class_80181EF8 {
    int unk0;
    Class_80181EF8_Entry unk4[1];
};

#endif
