#ifndef GAME_UNK_800F0344_H
#define GAME_UNK_800F0344_H
// The sound buses and their volume controls (game/unk_800F0344.cpp). All names are placeholders
// (see CLAUDE.md).

// A bus: a volume and pitch offset that also applies to the buses under it
class Class_800F04A4 {
public:
    Class_800F04A4(Class_800F04A4* parent = 0);
    void fn_800F04C4(Class_800F04A4* parent);  // moves it under another bus
    float fn_800F0518();  // volume (dB), with its parents'
    float fn_800F0540();  // pitch (semitones), with its parents'
    void fn_800F0568(float v);  // adds to the volume
    void fn_800F0578(float v);  // adds to the pitch
    void fn_800F0588();  // a sound started on it
    void fn_800F05AC();  // a sound stopped
    int fn_800F05D0();   // sounds playing on it and the buses under it

    Class_800F04A4* unk0;  // parent
    float unk4;  // volume (dB)
    float unk8;  // pitch
    int unkC;    // sounds playing
};

Class_800F04A4* fn_800F0344();         // the master bus
Class_800F04A4* fn_800F03EC(int bus);  // one of the four under it

// A volume control: an offset it adds to a bus
class Class_800F05D8 {
public:
    Class_800F05D8(Class_800F04A4* bus = 0);
    ~Class_800F05D8();
    void fn_800F0654(Class_800F04A4* bus);
    void fn_800F06C8(float v);  // in dB
    float fn_800F0728();
    void fn_800F0730(float v);  // pitch
    float fn_800F0760();

    Class_800F04A4* unk0;  // bus
    float unk4;  // volume (dB)
    float unk8;  // pitch
};

#endif
