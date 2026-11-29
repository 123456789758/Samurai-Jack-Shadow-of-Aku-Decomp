#ifndef JACKMAIN_UNK_8003F26C_H
#define JACKMAIN_UNK_8003F26C_H
// The enemies' AI controller (jackmain/unk_8003F26C.cpp, jackmain/unk_8004A994.cpp): a movement
// controller with a scheduler of behaviour tasks, and the registry of behaviours by name. Only
// what other files use is declared so far; the signatures come from the callers. All names are
// placeholders (see CLAUDE.md).
#include <vector>
#include "elem/twig/restype.h"
#include "elem/bent/unk_801844C4.h"
#include "jackmain/unk_80004D5C.h"

class Class_800ECCE8;

Quat fn_8003F3B0(float rate, const Quat& from, const Vec& dir, int* done);  // turns towards
Quat fn_8003F4E4(float rate, const Quat& from, const Vec& dir, int* done);  // and pitches

// The behaviour tasks' scheduler (at 0x84) is a second base, not a member: the destructor calls
// its destructor with in-charge 0, as GCC does for a base (2 for a member).
class Class_80044144 : public Class_80004D5C, public Class_801844C4 {
public:
    Class_80044144();
    virtual ~Class_80044144();
    virtual void fn_80006220(Class_800683D4* c, const Struct_8006C170* desc);  // sets the character
    virtual void fn_8006A7FC(const int* msg);  // takes a message
    virtual void fn_801916B8();

    void fn_8004AF94(const char* script);  // starts the behaviours of a script
    void fn_8004BC68();                    // fades it in
    void fn_8004E160(unsigned long flags);  // what pauses it
    int fn_8004E18C();                      // paused
    int fn_8004E1AC();                      // the last message
    void fn_8004E1B4();                     // ignores all messages
    void fn_8004E318();                     // takes all messages
    void fn_8004E324(int type);             // takes a message again
    void fn_8004E3B0(int type);             // ignores a message
    void fn_8004E548(int* a);
    int* fn_8004E550();
    void fn_8004E590(Class_80184D48* task);  // adds a behaviour task in a node of its own
    void fn_800416E4(int a);
    void fn_800477C8();                   // waits until it stands on something
    void fn_800479B8();
    void fn_80047A2C(int now);
    void fn_80047F28(float r, const Vec& p);
    void fn_80047FE4(float r);
    void fn_80048080();                   // walks back home
    void fn_80048258(float near, float far);
    void fn_800432F8(Class_800683D4* c, const char* fx, const char* fx2, const char* bone, const char* bone2,
                     int a, int frames);  // plays effects on a character
    void fn_80044144(float a, float b, int c);
    void fn_80046098();
    void fn_800478DC(int anim);           // plays an animation and waits for it
    void fn_80047944();
    void fn_80047BE4(float t, int a);
    void fn_80047CFC(int frames, int a);  // waits
    void fn_80047DC0(int lo, int hi);     // waits a random time
    void fn_80047E8C(float t);
    void fn_80048110(int anim, int gun);  // shoots at the player
    void fn_80048488(int frames, int anim, float near, int dir, float speed);  // runs at the player
    void fn_80048550(int anim, int a);  // fights in melee
    void fn_800485F0();
    void fn_800481B0(float t, int anim);
    void fn_800483F8(float near, int anim, int dir);
    void fn_80048680(float r, int bob, int fly);  // circles the player
    void fn_8004878C(float speed, float near, const Vec& off);  // flies next to the player
    void fn_800489D8(float rate, float to);  // fades in
    void fn_80048ACC(float rate, float to);  // fades out
    void fn_80048DE0(int anim, int mode);
    void fn_800494D0(float speed, float near, const Vec& to, int give_up);  // runs to
    void fn_80049644(const Vec& p);
    void fn_80049798(float rate, int frames);
    void fn_800492B0(Class_800ECCE8* path);  // walks a path round and round
    void fn_800493F4(Class_800ECCE8* path);  // walks a path once
    void fn_800495A4(Class_800ECCE8* path, int glued);
    void fn_800496F0(float rate, int frames);
    void fn_80049870(int a);
    void fn_80049944(Class_800683D4* target, int anim, int mode, int gun, int a, int b);
    void fn_80049B38(float a, float b, float c, Class_800683D4* target, int d);
    void fn_80049D84();
    void fn_80049FC4(float speed, float a, const Vec& to, int b);  // walks to
    void fn_8004A098(float speed, float a, const Vec& to, int b);  // flies to
    void fn_8004A1E4(int anim, int mode, float t);
    void fn_80046CA0();  // sidesteps
    void fn_800488B8(float rate, float hi, float lo);
    void fn_80049CE8();
    void fn_80049E44(float t, int frames);
    void fn_8004A3B8(int a);
    void fn_8004A4B4(int id);
    void fn_8004A618();
    void fn_8004A6A4();
    void fn_8004A730();
    void fn_8004E558(Class_80184D48* task);  // adds a behaviour task
    void fn_8005AB2C();  // waits while the character rides something (jackmain/unk_80059FAC.cpp)
    // jackmain/unk_8005AC14.cpp
    void fn_800606C0();          // the gas plant dies
    void fn_80060B00(float t);   // shoots now and then
    void fn_80060F54(float t);
    void fn_80060FF4();          // blinks
    void fn_800611B0(int* out);
    void fn_80061258();          // the drone falls
    void fn_8006133C();          // the drone dives
    void fn_80061518();
    void fn_800615A8();          // waits until the chicken is hit

    // Turns its character at the character's turning rate. The rate is read after the other
    // arguments are computed, so the calls went through an inline.
    Quat fn_80044144_inline(const Quat& from, const Vec& dir, int* done)
    {
        return fn_8003F3B0(unk28->unk134->unk120, from, dir, done);
    }
    Quat fn_80044144_inline2(const Quat& from, const Vec& dir, int* done)
    {
        return fn_8003F4E4(unk28->unk134->unk120, from, dir, done);
    }
    Quat fn_80044144_inline3(float s, const Quat& from, const Vec& dir, int* done)
    {
        return fn_8003F4E4(unk28->unk134->unk120 * s, from, dir, done);
    }

    std::vector<int> unk90;  // the messages it ignores (just -1: all of them)
    int unkA0;  // the last message it took
    int unkA4;  // paused
    int* unkA8;
    unsigned long unkAC;  // what pauses it
};

// Makes the controller answer a message (if it doesn't already)
static inline void fn_80022380_inline(Class_80044144* ai, int msg)
{
    unsigned long i;
    for (i = 0; i < ai->unk90.size(); i++) {
        if (ai->unk90[i] == msg) {
            return;
        }
    }
    ai->unk90.push_back(msg);
}

void fn_8004E16C(unsigned long flags);  // pauses the AI for these
void fn_8004E17C(unsigned long flags);

// A behaviour task of an AI controller
class Class_8000E4D0 : public Class_80184D48 {
public:
    Class_8000E4D0() : unkC(0), unk10(0) {}
    virtual ~Class_8000E4D0() {}

    Class_80044144* unkC;  // its controller
    int unk10;
};

// The behaviours by name: a factory makes the tasks from an argument string, a handler takes the
// messages
void fn_8004ABA4(const char* name, void (*make)(Class_80044144* ai, const char* arg));
void fn_8004AD9C(const char* name, void (*handle)(Class_80044144* ai, const int* msg));

// Registers a behaviour factory or message handler by name in the static initializer
class Class_8004ABA4_Reg {
public:
    Class_8004ABA4_Reg(const char* name, void (*make)(Class_80044144* ai, const char* arg)) { fn_8004ABA4(name, make); }
    Class_8004ABA4_Reg(const char* name, void (*handle)(Class_80044144* ai, const int* msg)) { fn_8004AD9C(name, handle); }
};

#define JACK_BEHAVIOUR(name, fn) static Class_8004ABA4_Reg ELEM_RESTYPE_CAT(lbl_behaviour_, __LINE__)(name, fn)

// jackmain/aicombat.cpp
void fn_8003AAAC(Class_80044144* ai, int anim, int a, float t);
void fn_8003AD98(float t, Class_80044144* ai, const char* name, int n, int a);

// jackmain/unk_8003F26C.cpp
void fn_8003F26C(Class_80044144* ai, const int* msg);  // the default message handler
Quat fn_800475E0(float heading, float rate, const Quat& from, int* done);   // turns to a heading
int fn_800476E4(Class_800683D4* c, float r, const Vec& from, const Vec& to, Struct_80149624_Hit* hit,
                unsigned long mask);  // sweeps the character
int fn_80047740(const Vec& from, float r, const Vec& to, Struct_80149624_Hit* hit);
int fn_80042154(Class_80044144* ai);  // whether its fist went through the player this frame
void fn_8004A290(Class_80044144* ai, Class_800683D4* from);  // is knocked back
void fn_8004A328(Class_80044144* ai, const char* arg);  // "ouch"

#endif
