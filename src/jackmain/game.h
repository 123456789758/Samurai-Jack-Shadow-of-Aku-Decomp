#ifndef JACKMAIN_GAME_H
#define JACKMAIN_GAME_H
// Declarations from jackmain/game.cpp that other files use. All names are placeholders (see
// CLAUDE.md).

// What main() sets up from the command line (jackmain/unk_8009166C.cpp writes it through one base
// pointer)
struct Struct_802D06FC {
    const char* unk0;  // the data root ("d:\")
    const char* unk4;  // the player's species ("jack3", -player)
    const char* unk8;  // the level (the first argument that isn't an option)
    const char* unkC;  // where to start in it (-loc)
    const char* unk10;  // the start spot
};

extern Struct_802D06FC lbl_802D06FC;

#endif
