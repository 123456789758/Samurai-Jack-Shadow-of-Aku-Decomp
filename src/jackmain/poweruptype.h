#ifndef JACKMAIN_POWERUPTYPE_H
#define JACKMAIN_POWERUPTYPE_H
// The file name is made up (the original's isn't known).
// The powerup types (jackmain/poweruptype.cpp): read from the Lua table powerup.type, each with a
// behaviour found by name. The names are made up, and the unmatched functions keep their address
// names.

struct PowerupType;
typedef int (*Struct_800BFB80_Fn)(PowerupType* t, void* arg);  // a behaviour

// A powerup type
struct PowerupType {
    PowerupType();  // adds itself to the list of types

    /* 0x00 */ const char* mName;
    /* 0x04 */ const char* mIcon;
    /* 0x08 */ const char* mIcon3d;  // icon3d
    /* 0x0C */ const char* mEffect;
    /* 0x10 */ int mDuration;
    /* 0x14 */ Struct_800BFB80_Fn mBehavior;
};

void registerPowerupBehavior(const char* name, Struct_800BFB80_Fn f);  // registers a behaviour
void readPowerupTypes();  // reads the types
PowerupType* findPowerupType(const char* name);  // a type by name (case-insensitive)
int getPowerupTypeCount();  // how many there are
PowerupType* getPowerupType(int i);

#endif
