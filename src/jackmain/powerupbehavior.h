#ifndef JACKMAIN_POWERUPBEHAVIOR_H
#define JACKMAIN_POWERUPBEHAVIOR_H
#pragma interface
// The file name is made up (the original's isn't known).
// A task that keeps a value and a reference to a character, and the call of a powerup type's
// behaviour by name; jackmain/powerupbehavior.cpp implements it (emits its inline members and vtable).
// The names are made up; the functions whose purpose is unknown keep their address names.
#include "elem/bent/taskmanager.h"
#include "elem/mud/sim.h"
#include "jackmain/critter.h"
#include "jackmain/poweruptype.h"


class PowerupTask : public Task {
public:
    // 0x800BF704
    void* fn_800BF704() const { return unk18; }
    // 0x800BF70C
    static int runPowerup(const char* name, void* arg)  // runs a powerup type's behaviour
    {
        PowerupType* powerupType = findPowerupType(name);
        if (powerupType && powerupType->mBehavior) {
            return powerupType->mBehavior(powerupType, arg);
        }
        return 0;
    }
    // 0x800BF760
    PowerupTask(void* arg, Critter* critter) : Task(g_sim->scheduler, 5), unk18(arg), unk1C(critter) {}
    // 0x800BF7EC
    virtual ~PowerupTask() {}
    // 0x800BF850
    virtual void update() {}

    /* 0x18 */ void* unk18;
    /* 0x1C */ WeakRef<Critter> unk1C;
};

#endif
