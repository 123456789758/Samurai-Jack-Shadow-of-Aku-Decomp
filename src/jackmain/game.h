#ifndef JACKMAIN_GAME_H
#define JACKMAIN_GAME_H
// The file name is made up (the original's isn't known).
// Declarations from jackmain/game.cpp that other files use. The names are made up, and the
// unmatched functions keep their address names.

// What main() sets up from the command line (jackmain/main.cpp writes it through one base
// pointer)
struct GameArgs {
    /* 0x00 */ const char* mRoot;  // the data root ("d:\")
    /* 0x04 */ const char* mPlayerSpecies;  // "jack3", or -player
    /* 0x08 */ const char* mLevel;  // the first argument that isn't an option
    /* 0x0C */ const char* mLocation;  // where to start in it (-loc)
    /* 0x10 */ const char* mStartSpot;
};

extern GameArgs g_gameArgs;

#endif
