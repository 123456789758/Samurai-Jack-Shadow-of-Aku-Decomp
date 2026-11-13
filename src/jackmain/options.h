#ifndef JACKMAIN_OPTIONS_H
#define JACKMAIN_OPTIONS_H
// The options (jackmain/options.cpp). All names are placeholders (see CLAUDE.md).
#include "game/unk_800F0344.h"

class Class_80096D80 {
public:
    Class_80096D80();

    float unk0;  // sound volume
    float unk4;  // music volume
    float unk8;  // rumble
    Class_800F05D8 unkC;  // the sound buses' volumes
    Class_800F05D8 unk18;
    Class_800F05D8 unk24;
};

extern Class_80096D80 lbl_802D0F00;

void fn_8009686C(Class_80096D80* o);  // the defaults from the "settings" table
void fn_80096E18(float v, Class_80096D80* o);  // sets the sound volume
void fn_80096E84(float v, Class_80096D80* o);  // sets the music volume

#endif
