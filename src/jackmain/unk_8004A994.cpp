#line 2 "c:/ad/jack/src/jackmain/unk_8004A994.cpp"
// The enemies' AI controller (Class_80044144): the registry of behaviours by name, the scripts
// that start them ("name arg;name arg"), the messages it passes to its handler, the scheduler
// update (and the pause while "suspendCritterAI" or the game says so), and the spawn-in effect.
// All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/unk_8008D2AC.h"
#include <map>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/unk_801435C8.h"
#include "elem/unk_80183234.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_8000E4D0.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
inline void* fn_8000E418(const char* name, ResourceSet* a);  // a 'node' resource
inline void* fn_8000E4A4(const char* name, ResourceSet* a);  // a 'wave' resource
void pushOnCurrent(BehaviorScheduler* s, BehaviorTask* chain);  // elem/bent/unk_80184DD0.cpp
BehaviorStack* addStack(BehaviorScheduler* s, BehaviorTask* chain);

// Gives a scheduler a current node while it lives, if it has none (elem/bent/unk_80184DD0.cpp)
class CurrentStackScope {
public:
    CurrentStackScope(BehaviorScheduler* s);
    ~CurrentStackScope();

    BehaviorScheduler* unk0;
    BehaviorStack* unk4;
};

typedef void (*Class_80044144_Make)(Class_80044144* ai, const char* arg);
typedef void (*Class_80044144_Handle)(Class_80044144* ai, const int* msg);

extern SettingHandle lbl_803BFA38;  // "suspendCritterAI"
unsigned long lbl_803BE43C = 0;      // what the AI is paused for
Sound* lbl_803BE440 = 0;    // the spawn vortex's sound
void* lbl_803BE444 = 0;
int lbl_803BFA40;  // how many critters were set up
int lbl_803BFA44;

// The factories by name
std::map<std::string, Class_80044144_Make>& fn_8004AA10()
{
    static std::map<std::string, Class_80044144_Make> m;
    return m;
}

// The message handlers by name
std::map<std::string, Class_80044144_Handle>& fn_8004AB18()
{
    static std::map<std::string, Class_80044144_Handle> m;
    return m;
}

void fn_8004ABA4(const char* name, Class_80044144_Make make)
{
    fn_8004AA10()[name] = make;
}

void fn_8004AD9C(const char* name, Class_80044144_Handle handle)
{
    fn_8004AB18()[name] = handle;
}

// Starts the behaviours of a script, "name arg;name arg;...". A species with a prefix gets
// "prefix_name" if there is one.
void Class_80044144::fn_8004AF94(const char* script)
{
    // NON-MATCHING: an if/else is laid out the other way round; 54 of 339 instructions differ (ours
    // has 6 fewer), starting before the call to BehaviorScheduler::dropOthers.
    Class_80044144_Make make = 0;
    dropOthers();
    const char* arg = "";
    char buf[264];
    buf[0] = 0;
    CurrentStackScope lock(this);
    const char* p = script;
    if (script) {
        do {
            const char* semi = strchr(p, ';');
            if (!semi) {
                if (p) {
                    strlcpy(buf, p, 0x104);
                } else {
                    buf[0] = 0;
                }
            } else {
                unsigned long n = 0x104;
                if ((unsigned long)(semi + 1 - p) < 0x104) {
                    n = semi + 1 - p;
                }
                strlcpy(buf, p, n);
            }
            char* sp = strchr(buf, ' ');
            if (sp) {
                unsigned long n = 0x104;
                if ((unsigned long)(sp + 1 - buf) < 0x104) {
                    n = sp + 1 - buf;
                }
                strlcpy(buf, buf, n);
                arg = sp + 1;
                script = buf;
            }
            const char* prefix = unk28->unk134->unk21C;
            if (prefix) {
                char full[264];
                strlcpy(full, prefix, 0x104);
                size_t l = strlen(full);
                if ((int)(l + 1) < 0x104) {
                    full[l] = '_';
                    full[l + 1] = 0;
                }
                if (script) {
                    strlcat(full, script, 0x104);
                }
                make = fn_8004AA10()[full];
            }
            if (make || (make = fn_8004AA10()[script]) != 0) {
                make(this, arg);
            }
            if (!semi) {
                break;
            }
            p = semi + 1;
        } while (p);
    }
}

void Class_80044144::fn_8004E160(unsigned long flags)
{
    unkAC = flags | 0x1000;
}

void fn_8004E16C(unsigned long flags)
{
    lbl_803BE43C |= flags;
}

void fn_8004E17C(unsigned long flags)
{
    lbl_803BE43C &= ~flags;
}

int Class_80044144::fn_8004E18C()
{
    return (unkAC & ~lbl_803BE43C) != unkAC;
}

int Class_80044144::fn_8004E1AC()
{
    return unkA0;
}

// Ignores all messages
inline void Class_80044144::fn_8004E1B4()
{
    unk90.clear();
    unk90.push_back(-1);
}

// Takes all messages
void Class_80044144::fn_8004E318()
{
    unk90.clear();
}

// Takes a message again
void Class_80044144::fn_8004E324(int type)
{
    for (int* p = unk90.begin(); p != unk90.end(); p++) {
        if (*p == type) {
            unk90.erase(p);
            return;
        }
    }
}

// Ignores a message
void Class_80044144::fn_8004E3B0(int type)
{
    int* p = unk90.begin();
    for (unsigned long i = 0; i < (unsigned long)(unk90.size()); i++) {
        if (*p++ == type) {
            return;
        }
    }
    unk90.push_back(type);
}

void Class_80044144::fn_8004E548(int* a)
{
    unkA8 = a;
}

int* Class_80044144::fn_8004E550()
{
    return unkA8;
}

void Class_80044144::fn_8004E558(BehaviorTask* task)
{
    if (task) {
        ((Class_8000E4D0*)task)->unkC = this;
        pushOnCurrent(this, task);
    }
}

// Adds a behaviour task in a node of its own
void Class_80044144::fn_8004E590(BehaviorTask* task)
{
    if (task) {
        ((Class_8000E4D0*)task)->unkC = this;
        addStack(this, task);
    }
}

Class_80044144::Class_80044144() : unkA4(0), unkA8(0)
{
}

// Waits while the AI is paused, idling
class Class_8004E664 : public Class_8000E4D0 {
public:
    virtual int step();
};

int Class_8004E664::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk10 == 0) {
        c->fn_8006AEFC(ai->fn_80005A98(1, 1), 2);
        unk10++;
    }
    return ai->fn_8004E18C() ? 3 : 1;
}

Class_80044144::~Class_80044144()
{
}

// Runs a step of the behaviours, unless the AI is paused, then runs again next frame
void Class_80044144::update()
{
    if (lbl_803BFA38.getValue() != 0) {
        if (!(lbl_803BE43C & 0x1000)) {
        lbl_803BE43C |= 0x1000;
    }
    } else {
        if (lbl_803BE43C & 0x1000) {
            lbl_803BE43C &= ~0x1000;
        }
    }
    if (fn_8004E18C() && unkA4 == 0) {
        CurrentStackScope lock(this);
        suspendOthers();
        fn_8004E558(new Class_8004E664);
        unkA4 = 1;
    } else if (!fn_8004E18C() && unkA4) {
        unkA4 = 0;
    }
    step();
    scheduleNextFrame(this);
}

// Passes a message to the species' handler ("prefix_message") or the default one ("message"),
// unless it is one it ignores; message 0x27 starts a script
void Class_80044144::fn_8006A7FC(const int* msg)
{
    // NON-MATCHING: 23 of 329 instructions differ (ours has 4 fewer), starting before the call to
    // Class_80044144::fn_8004AF94.
    int* v = unk90.begin();
    unsigned long n = unk90.size();
    if (n == 1 && *v == -1) {
        return;
    }
    int type = *msg;
    for (unsigned long i = 0; i < n; i++) {
        if (type == v[i]) {
            return;
        }
    }
    if (type == 3 && unk28->unk134->unk1B4) {
        return;
    }
    if (type == 0x27) {
        fn_8004AF94((const char*)msg[2]);
        return;
    }
    Class_80044144_Handle handle = 0;
    const char* prefix = unk28->unk134->unk21C;
    if (prefix) {
        FixedString<0x104> name(prefix);
        size_t l = strlen(name.mText);
        if ((int)(l + 1) < 0x104) {
            name.mText[l] = '_';
            name.mText[l + 1] = 0;
        }
        name += "message";
        handle = fn_8004AB18()[name.mText];
    }
    if (!handle) {
        FixedString<0x104> name("message");
        handle = fn_8004AB18()[name.mText];
        if (!handle) {
            return;
        }
    }
    unkA0 = *msg;
    CurrentStackScope lock(this);
    suspendOthers();
    handle(this, msg);
}

// Fades a new character in (with its birth effect, or the spawn vortex and its sound)
class Class_8004C17C : public Class_8000E4D0 {
public:
    ~Class_8004C17C();
    virtual int step();

    float unk14;  // fade per frame
    int unk18;    // has a birth effect
};

inline void fn_8004E8B8(char* buf, const char* fmt, ...);

void Class_80044144::fn_8004BC68()
{
    // NON-MATCHING: the original has `addi r30, r1, 0x8` where ours has `addi r23, r1, 0x8`; the
    // original has an extra `mr r23, r30` near the call to __builtin_new.
    Class_8004C17C* t = new Class_8004C17C;
    FixedString<0x104> name;
    char* p = name.mText;
    t->unk14 = 1.0f / 60.0f;
    fn_8004E8B8(name.mText, "characters/%s/fx/fx_birth", unk28->unk134->unk50);
    t->unk18 = 1;
    if (!fn_8000E418(name.mText, 0)) {
        fn_8004E8B8(p, "fx/spawn_effects/fx_spawn_vortex");
        if (unk28->unk25C && 2 < lbl_803BFA44 && unk28->unk134->unk1B4 == 0 && lbl_803BE440 == 0) {
            std::string s;
            s = "fx/sounds/fx_spawn_vortex_sfx";
            lbl_803BE444 = fn_8000E4A4(s.c_str(), 0);
            if (lbl_803BE444) {
                lbl_803BE440 = createSound((const SoundData*)lbl_803BE444, 0, 0);
            }
        }
        t->unk18 = 0;
    }
    fn_8004E1B4();
    unk28->unk224 = 0.0f;
    unk28->unk260 = 1;
    unk28->fn_80068728(p);
    unk28->fn_8006AEFC(0x38, 5);
    unk28->setFlags(unk28->mFlags | 0x1000);
    fn_8004E558(t);
}

int Class_8004C17C::step()
{
    Class_800683D4* c = unkC->unk28;
    unk10++;
    if (c->unk25C != 0) {
        if (lbl_803BE440) {
            if (lbl_803BE440->is3D()) {
                lbl_803BE440->setPosition(c->mPosition);
            }
            if (!lbl_803BE440->isPlaying()) {
                lbl_803BE440->play();
                lbl_803BE440->releaseWhenDone();
            }
            lbl_803BE440 = 0;
        }
        if (unk18 == 0) {
            c->unk224 = (float)unk10 * unk14;
            c->fn_8006AD64((float)unk10 * unk14 * unkC->unk28->unk134->unk100);
        } else {
            c->unk224 = 1.0f;
            c->fn_8006AD64(unkC->unk28->unk134->unk100);
        }
    } else {
        c->unk224 = 1.0f;
        c->fn_8006AD64(unkC->unk28->unk134->unk100);
    }
    int flag = unk18;
    if (flag != 0) {
        if (unkC->fn_800063C4()) {
            if (c->unk134->unk1B4 == 0) {
                unkC->unkAC = 0x1001;
            }
            Class_800683D4* me = unkC->unk28;
            me->setFlags(me->mFlags & ~0x1000);
            c->unk260 = 0;
            return 1;
        }
    } else if (unk10 > 59) {
        if (c->unk134->unk1B4 == 0) {
            unkC->unkAC = 0x1001;
        }
        Class_800683D4* me = unkC->unk28;
        me->setFlags(me->mFlags & ~0x1000);
        c->unk260 = 0;
        return 1;
    }
    return 3;
}

SettingHandle lbl_803BFA38("suspendCritterAI", 0, 0, 2, 0);


// Sets the character up: starts its script (from the spawn, or its species'), fades it in if it
// was born, and starts running this frame or the next
void Class_80044144::fn_80006220(Class_800683D4* c, const Struct_8006C170* desc)
{
    Class_80004D5C::fn_80006220(c, desc);
    unkAC = 0x1002;
    if (c->unk134->unk1B4 == 0 && desc->unk40 == 0) {
        unkAC = 0x1001;
    }
    const char* script = desc->unkC;
    if (!script || !*script) {
        script = c->unk134->unk218;
    }
    if (script) {
        fn_8004AF94(script);
        if (c->unk258 == 0) {
            lbl_803BFA40++;
        }
        if (desc->unk40) {
            CurrentStackScope lock(this);
            suspendOthers();
            fn_8004BC68();
        }
        start();
    }
}

Class_8004C17C::~Class_8004C17C()
{
    if (lbl_803BE440) {
        lbl_803BE440->stop();
        lbl_803BE440->releaseWhenDone();
        lbl_803BE440 = 0;
        lbl_803BE444 = 0;
    }
    unkC->fn_8004E318();
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource

inline void* fn_8000E418(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), a);
}

inline void* fn_8000E4A4(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

#include "elem/unk_static88.h"
