#ifndef ELEM_BENT_GAMECUBE_UNK_801992F4_H
#define ELEM_BENT_GAMECUBE_UNK_801992F4_H
// R250 random number generator (elem/bent/gamecube/unk_801992F4.cpp).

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
