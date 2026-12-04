#ifndef JACKMAIN_MOVER_H
#define JACKMAIN_MOVER_H
// The file name is made up (the original's isn't known).
// The mover: moves a character's capsule through the world (jackmain/mover.cpp). The names
// are made up.
#include "elem/sweep.h"

// Not the character header: the mover's file has none of the character header's statics
// (the bone names, the node graph's "NULL") in its .rodata, so it didn't include it. Files that
// need both include the character header in front of this one.

// What the mover works on (jackmain/mover.cpp)
// It has no user constructor: every file that makes one emits a copy of the implicit one (calls
// go to jackmain/movement.cpp's, the first)
struct MoverState {
    // 0x80005F94: the implicit constructor
    void simulate();  // moves it

    /* 0x000 */ Thing* mThing;  // the character, as a sim object
    /* 0x004 */ float mRadius;
    /* 0x008 */ float mHeight;
    /* 0x00C */ float mTime;
    /* 0x010 */ Vec mPosition;
    /* 0x01C */ Vec mVelocity;
    /* 0x028 */ Vec mPush;  // a velocity that slides along what it hits
    /* 0x034 */ int unk34;  // also sweeps against 0x2000 things
    /* 0x038 */ int mGripSlopes;  // friction on steep slopes too
    /* 0x03C */ Thing* mGround;  // what it stands on
    /* 0x040 */ Vec mGroundPoint;  // where, in the world
    /* 0x04C */ Vec mGroundLocal;  // where, on it
    /* 0x058 */ Vec mNewPosition;
    /* 0x064 */ Vec mNewVelocity;
    /* 0x070 */ SurfaceInfo mGroundSurface;
    /* 0x084 */ SweepHit mHits;  // the hit facing up the most (the floor)
    /* 0x0D0 */ SweepHit mWallHit;  // the most upright one
    /* 0x11C */ SweepHit mCeilingHit;  // the one facing down the most
    /* 0x168 */ int mTouched;  // it hit something
};

// What a surface is made of, by its material's name
int isGrass(const SurfaceInfo* s);
int isSand(const SurfaceInfo* s);
int isWater(const SurfaceInfo* s);
int isLethal(const SurfaceInfo* s);

#endif
