#ifndef ELEM_UNK_80183234_H
#define ELEM_UNK_80183234_H
// A handle to a named setting (elem/bent/unk_801831B8.cpp, where the classes are defined; this is
// a declaration for other files). All names are placeholders (see CLAUDE.md).

struct Struct_80184180 {
    const char* unk0;  // name
    int unk4;          // value
};

class Class_80183234 {
public:
    Class_80183234(const char* name);
    Class_80183234(const char* name, int value, int min, int max, void (*callback)(int));
    Class_80183234(const char* name, int value, int min, int max, int flag, void (*callback)(int));
    Class_80183234(const char* name, int value, int min, int max, const char** labels, void (*callback)(int));
    Class_80183234(const char* name, int value, int min, int max, const char** labels, int flag,
                   void (*callback)(int));
    int fn_80183234_inline() const { return unk0->unk4; }

    Struct_80184180* unk0;
};

#endif
