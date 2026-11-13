#ifndef JACKMAIN_UNK_800E0204_H
#define JACKMAIN_UNK_800E0204_H
// A full-screen picture (jackmain/unk_800E0204.cpp): the legal, Sega and title screens of
// jackmain/unk_800C9BB4.cpp, with the start screen music and optionally a glowing "press start".
// All names are placeholders (see CLAUDE.md).

class Class_800E7D00;

class Class_800E0204 {
public:
    Class_800E0204(const char* name, int a);
    ~Class_800E0204();
    void fn_800E0410();  // draws it

    Class_800E7D00* unk0;  // the picture
    void* unk4;  // "press start"
    void* unk8;  // its glow
    int unkC;  // it shows "press start"
    float unk10;  // its rectangle
    float unk14;
    float unk18;
    float unk1C;
    int unk20;  // the frame of the glow
    int unk24;  // the glow's period (frames)
    float unk28;  // the glow's alpha
};

#endif
