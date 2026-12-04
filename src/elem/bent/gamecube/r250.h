#ifndef ELEM_BENT_GAMECUBE_R250_H
#define ELEM_BENT_GAMECUBE_R250_H
// The file name is made up (the original's isn't known).
// R250 random number generator (elem/bent/gamecube/r250.cpp).

typedef unsigned long u32;

class R250 {
public:
    R250();
    R250(const u32* seed);
    void setSeed(const u32* seed);
    void setIndex(long long seed);
    u32 next();

    /* 0x000 */ u32 mState[250];
    /* 0x3E8 */ int mIndex;  // the next word
};

#endif
