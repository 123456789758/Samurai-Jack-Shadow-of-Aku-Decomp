#line 2 "c:/ad/jack/src/jackmain/unk_8004EAC4.cpp"
// The grove's enemies: the kami (fish, leaf and wood, plain and ranged), the termites (flying and
// with a flamethrower), the tree gnome and the grove boss (its top and its treads): behaviour
// tasks of the AI controller, their factories and message handlers. All names are placeholders
// (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/unk_8008D2AC.h"
#include <string>
#include <vector>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "elem/unk_80149624.h"
#include "elem/unk_801435C8.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_8006EC50.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/unk_8000E4D0.h"
#include "elem/unk_atof.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
int randomInt(int lo, int hi);             // random in [lo, hi)
unsigned long randomInt(unsigned long n);  // random in [0, n)
CellId getThingCell(Thing* o);  // its cell
void* fn_8000E418(const char* name, ResourceSet* a);  // a 'node' resource
inline void* fn_8000E4A4(const char* name, ResourceSet* a);  // a 'wave' resource
int fn_800D435C(Struct_800683D4_Params* p);  // its damage (jackmain/species.cpp)
void makeTranslation(Mat& m, const Vec& t);      // translation
unsigned long strlcpy(char* dst, const char* src, unsigned long size);  // strlcpy
extern void* g_pMissionTracker;  // the mission tracker
extern Mat g_identity;    // the identity
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// An attachment point (elem/mud/unk_80107F98.cpp)
class AttachedEffect {
public:
    Vec getNodePosition(const char* bone);  // a bone's position
};

struct Struct_800C1388_At;  // a point and its cell (jackmain/unk_800C1388.h)

// A character's gun (jackmain/unk_800E8328.cpp)
struct Struct_800E8328_Params {
    char unk0[0x30];
    float unk30;  // the projectiles' speed
    char unk34[0x14];
    int unk48;    // frames between shots
};

class Class_800E8328 : public Task {
public:
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();  // fires

    void fn_800E88F0();  // winds up
    void fn_800E8BBC(const Struct_800C1388_At* at);  // fires from a point
    void fn_800E8328(int barrel);

    Struct_800E8328_Params* unk18;
    char unk1C[0x8];
    AttachedEffect* unk24;
    char unk28[0x8];
    Vec unk30;  // the projectile's velocity
    int unk3C;  // lobbed
    int unk40;
};

// Where a character was placed
class Class_8003FBAC_Home {
public:
    int unk0;
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // its position
};

// The mission tracker's stage of the grove fight
static inline int fn_8004EAC4_inline()
{
    return *(int*)((char*)g_pMissionTracker + 0x4CF0);
}

int fn_800581EC()
{
    return 1;
}

// Walks a path back and forth, and when the level variable says so turns on the player, runs at
// it and hits it. "<path> <variable>"
class Class_8004EC18 : public Class_8000E4D0 {
public:
    virtual int step();

    Class_800ECCE8* unk14;  // the path
    SharedVarHandle unk18;
    int unk1C;  // the point it goes to
    int unk20;  // which way, 1 or -1
    int unk24;
    char unk28[0xC];  // the size is 0x34 (new in the original)
};

void fn_8004EAC4(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 44 of 85 instructions differ,
    // starting before the call to __builtin_new.
    Class_8004EC18* t = new Class_8004EC18;
    FixedString<0x104> name(arg);
    char* sp = strchr(name.mText, ' ');
    FixedString<0x104> rest(sp);
    FixedString<0x104> var;
    if (strlen(rest.mText) != 0) {
        strlcpy(var.mText, rest.mText + 1, 0x104);
    }
    t->unk24 = 0;
    t->unk1C = 0;
    (*(name.mText + strlen(name.mText) - strlen(rest.mText))) = 0;
    Class_800ECCE8* path;
    if (strlen(name.mText) != 0) {
        path = fn_800ECCE8(name.mText);
    }
    t->unk20 = 1;
    ai->unk28->unk23C = 0;
    t->unk14 = path;
    t->unk18.bind(var.mText, 0.0f);
    ai->fn_8004E558(t);
}

int Class_8004EC18::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 246 of 690 instructions
    // differ (ours has 2 more), starting before the call to SharedVarHandle::get.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (unk18.get() != 0.0f && c->unk23C == 0) {
        c->unk23C = 1;
        unk24 = 3;
    } else {
        if (unk18.get() == 0.0f && c->unk23C == 1 && unk24 != 6 && unk24 != 8) {
            c->unk23C = 0;
            unk24 = 0;
        }
    }
    Class_800ECCE8* path = unk14;
    if (!path) {
        return 1;
    }
    int done;
    switch (unk24) {
    case 0:
        c->fn_8006AEFC(0x28, 2);
        unk24 = 1;
        return 3;
    case 1:
        if (unk1C < path->fn_v00() && 0 <= unk1C) {
            Struct_8009F438 p = unk14->fn_v01(unk1C);
            ai->fn_800494D0(unkC->unk28->unk134->unk110, 0.4f, p.unk0, 0);
            unk1C += unk20;
            return 0;
        }
        unk24 = 2;
        return 3;
    case 2: {
        if (unk20 < 0) {
            unk1C = 0;
        } else {
            unk1C = path->fn_v00() - 1;
        }
        unk20 = -unk20;
        int s = c->unk23C;
        if (s) {
            c->fn_8006AEFC(0xA8, 4);
            s = 8;
        }
        unk24 = s;
        return 0;
    }
    case 3: {
        Vec f = c->getRotation().getYAxis();
        Vec d = p->mPosition - c->mPosition;
        if (0.0f > fn_vecops_inline(f, d)) {
            if (unk20 >= 1) {
                unk1C--;
            } else {
                unk1C++;
            }
        } else {
            unsigned int n = unk14->fn_v00();
            int i = unk1C;
            if (i < n - 1 && 0 < i) {
                goto turn;
            }
            if (unk20 < 0) {
                i++;
            } else {
                i--;
            }
            unk1C = i;
        }
        unk20 = -unk20;
    turn:
        c->fn_8006AEFC(0x28, 2);
        unk24 = 4;
        return 0;
    }
    case 4: {
        Vec d = p->mPosition - c->mPosition;
        Quat q = fn_8003F3B0(unkC->unk28->unk134->unk120, c->getRotation(), d, &done);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        if (done) {
            c->fn_8006AEFC(0x2A, 2);
            unk24 = 5;
        }
        return 3;
    }
    case 5: {
        Vec pt = path->fn_v01(unk1C).unk0;
        Vec d = pt - c->localToWorld(Vec(0.0f, 0.0f, 0.0f));
        float l = fastSqrt(d.lengthSquared());
        float far = (c->mPosition - pt).lengthSquared();
        if ((pt - p->mPosition).lengthSquared() < far && far > (c->mPosition - p->mPosition).lengthSquared()) {
            d = p->mPosition - c->mPosition;
            l = d.lengthSquared();
        }
        if (l > 0.5f) {
            ai->Class_8006BB78::unk0 = d;
            Vec flat(d.mX, d.mY, 0.0f);
            int turned;
            Quat q = unkC->fn_80044144_inline(c->getRotation(), flat, &turned);
            fn_vecops_inline2(d, unkC->unk28->unk134->unk118);
            ai->fn_80006310(q, d, 1, 0);
        } else {
            int n = unk14->fn_v00();
            if (unk1C < n - 1 && 0 < unk1C) {
                unk1C += unk20;
            } else {
                c->fn_8006AEFC(0xA8, 4);
                unk24 = 8;
            }
        }
        if (fn_vecops_inline3(c->mPosition, p->mPosition) < c->unk134->unk12C) {
            c->fn_8006AEFC(0x84, 4);
            int damage = fn_800D435C(c->unk134);
            p->handleMessage(tempPtr(Struct_80006514_Msg(c, c->getCenter(), 0.8f, damage, -1, 0)));
            Vec v = (p->mPosition - c->mPosition).normalized();
            v = v * 10.0f + Vec(0.0f, 0.0f, fastSqrt(600.0f));
            p->handleMessage(tempPtr(Struct_8000E52C_Push(c, v, damage)));
            unk24 = 6;
            return 3;
        }
        return 3;
    }
    case 6:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk24 = 8;
        c->fn_8006AEFC(0xA5, 4);
        return 0;
    case 7:
    case 8:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk24 = 3;
        ai->fn_80047CFC(randomInt(1, 2) * 60, 0);
        return 3;
    }
    return 3;
}

// The kami's fight: waits for the player, faces it, fights in melee
class Class_8004F6D8 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
    int unk1C;
};

int Class_8004F6D8::step()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        unk14 = 1;
        return 3;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 3:
        unk14 = 4;
    case 4:
        unk14++;
        return 3;
    case 5:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 6:
        ai->fn_80048550(0x28, 0x86);
        unk14++;
        return 2;
    }
    return 1;
}

void fn_80058254(Class_80044144* ai, const char* arg)
{
    Class_8004F6D8* t = new Class_8004F6D8;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// A kami that rises up, then guards
class Class_8004F7D0 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
    float unk1C;
};

int Class_8004F7D0::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_800478DC(0x39);
        unk14++;
        return 3;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 3:
        c->fn_8006AEFC(0x38, 4);
        unk14++;
        return 3;
    case 4:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 5:
        ai->fn_80048258(unk1C, unk18);
        unk14++;
        return 2;
    case 6:
        ai->fn_80047FE4(unk18 + 5.0f);
        unk14++;
        return 0;
    case 7:
        ai->dropOthers();
        ai->fn_80047944();
        unk14++;
        return 0;
    case 8:
        ai->fn_80047E8C(unk18);
        unk14 = 5;
        return 0;
    }
    return 3;
}

// Copies the first word of a factory argument (up to and including the space, at most 0x104)
static inline void fn_8004EAC4_word(char* dst, const char* src, unsigned long len)
{
    unsigned long n = 0x104;
    if (n > len) {
        n = len;
    }
    strlcpy(dst, src, n);
}

void fn_80058314(Class_80044144* ai, const char* arg)
{
    Class_8004F7D0* t = new Class_8004F7D0;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
        const char* sp = strchr(arg, ' ');
        char buf[264];
        fn_8004EAC4_word(buf, arg, sp - arg + 1);
        t->unk1C = atof(sp + 1);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// A kami that climbs out of a tree, then guards
class Class_8004F940 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
    float unk1C;
};

int Class_8004F940::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        c->fn_8006AEFC(0x9E, 4);
        unk14++;
        return 3;
    case 3:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 4: {
        Vec l(0.0f, c->unk144 * 2.05, c->unk144 * -8.0f);
        c->fn_800683D4(0.0f, c->localToWorld(l), c->getRotation());
        unk14++;
        return 3;
    }
    case 5:
        c->fn_8006AEFC(2, 5);
        unk14++;
        return 3;
    case 6:
        ai->fn_80048258(unk1C, unk18);
        unk14++;
        return 2;
    case 7:
        ai->fn_80047FE4(unk18 + 5.0f);
        unk14++;
        return 0;
    case 8:
        ai->dropOthers();
        ai->fn_80047944();
        unk14++;
        return 0;
    case 9:
        ai->fn_80047E8C(unk18);
        unk14 = 5;
        return 0;
    }
    return 1;
}

void fn_80058414(Class_80044144* ai, const char* arg)
{
    Class_8004F940* t = new Class_8004F940;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
        const char* sp = strchr(arg, ' ');
        char buf[264];
        fn_8004EAC4_word(buf, arg, sp - arg + 1);
        t->unk1C = atof(sp + 1);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

void fn_800584E4(Class_80044144* ai, const char* arg)
{
    Class_8004F6D8* t = new Class_8004F6D8;
    t->unk14 = 0;
    t->unk1C = 1;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// A bone's position, by value (as in unk_80006514.cpp)
static inline Vec fn_8000EBC8_inline(Class_800683D4* c, int a)
{
    const Struct_80086B44_Res& r = c->unk288->fn_80087250(a);
    return r.fn_80086B44_inline();
}

// A kami's fist hit something: hurts the player (or knocks it down, at that stage of the fight)
void fn_8004FB50(Class_800683D4* c, int a, SweepHit* h)
{
    Vec pos = fn_8000EBC8_inline(c, a);
    if (h->mThing->asCritter() == (int)fn_8000E4D0_inline()) {
        float k = 0.0f;
        int damage = fn_800D435C(c->unk134);
        if (c->unk23C == 3) {
            if (fn_8004EAC4_inline() == 2) {
                fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_8000E4D0_Msg(0x2A, c)));
            } else {
                fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(c, h->mPoint, k, damage, -1, 0)));
            }
        } else {
            fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(c, h->mPoint, k, damage, -1, 0)));
        }
    }
}

void fn_80058718(Class_80044144* ai);
void fn_80058964(Class_80044144* ai);
void fn_8005866C(Class_80044144* ai);

// A wood kami: waits for the player, faces it, then punches, grabs or dodges
class Class_8004FD10 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
};

int Class_8004FD10::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (c->unk288 == 0) {
        Class_80086B44* w = new Class_80086B44(ai->unk28, fn_8004FB50);
        w->unk2A8[9] = "m_fist";
        w->unk2A8[3] = "R_elbow";
        w->unk2A8[2] = "L_elbow";
        w->unk2A8[1] = "R_hand";
        int i = 0;
        w->unk2A8[i] = "L_hand";  // the original indexes element 0 through a variable
    }
    ai->fn_80005318(c->getRotation());
    switch (unk14) {
    case 0:
        ai->fn_80047E8C(unk18);
        unk14 = 1;
        return 0;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 2: {
        c->unk23C = 0;
        int r = randomInt(15);
        if (r == 1) {
            fn_80058718(ai);
        } else if (r == 2) {
            fn_80058964(ai);
        } else if (fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition) > 3.0f) {
            ai->fn_80048488(0x1E, 0x2A, 2.0f, 1, 0.0f);
        } else {
            fn_8005866C(ai);
        }
        return 0;
    }
    }
    return 1;
}

void fn_800585AC(Class_80044144* ai, const char* arg)
{
    Class_8004FD10* t = new Class_8004FD10;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// A punch: turns towards the player as the animation moves it, hitting with the fists
class Class_80050950 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how long it has rested
};

int Class_80050950::step()
{
    // NON-MATCHING: 37 of 155 instructions differ (ours has 2 fewer), starting before the call to
    // fn_8003F3B0.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (c->unk23C != 1) {
        switch (unk14) {
        case 0: {
            int done = 0;
            Quat q;
            q = ai->fn_80044144_inline(c->getRotation(), p->mPosition - c->mPosition, &done);
            Quat turn;
            Vec mv;
            c->unk138->fn_800F109C(g_sim->scheduler->mScaledFrameTime, &mv, &turn, 0);
            Vec v = mv * 60.0f;
            turn *= q;
            Mat m;
            turn.toMatrix(m);
            transformPoint(m, v, v);
            ai->Class_8006BB78::unk0 = v;
            ai->fn_80006310(q, v, 1, 0);
        }
        case 1:
            if (c->unk288) {
                c->unk288->fn_80086D70(-1, 0);
            }
            if (ai->fn_800063C4()) {
                unk14 = 2;
            }
            return 3;
        case 2:
            unk18 += ai->Task::mManager->mScaledFrameTime;
            if (unk18 > 0.5f) {
                return 1;
            }
            ai->fn_80005318(c->getRotation());
            return 3;
        case 3:
            return 1;
        }
        return 3;
    }
    return 1;
}

void fn_8005866C(Class_80044144* ai)
{
    Class_80050950* t = new Class_80050950;
    t->unk14 = 0;
    ai->unk28->unk23C = 2;
    ai->fn_80006428(0x85, 4);
    ai->unk28->unk288->fn_800871B4(-1);
    t->unk18 = 0.0f;
    ai->fn_8004E558(t);
}

// A grab: drifts at the player for a while, and if its hands catch the player throws it
class Class_80050BBC : public Class_8000E4D0 {
public:
    ~Class_80050BBC();
    virtual int step();

    int unk14;
    Stopwatch unk18;  // since it started
    float unk20;           // how long it tries
    PadAxis unk24;  // its drift
};

int Class_80050BBC::step()
{
    // NON-MATCHING: 77 of 368 instructions differ, starting before the call to
    // Class_80004D5C::fn_80006310.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    Vec unused;  // never used: the original's frame has 16 bytes here
    Vec zero(0.0f, 0.0f, 0.0f);
    if (c->unk23C == 1) {
        return 1;
    }
    if (unk14 != 1) {
        ai->fn_80006310(c->getRotation(), zero, 1, 0);
    }
    switch (unk14) {
    case 0:
        if (!ai->fn_800063C4()) {
            break;
        }
        c->fn_800696B0();
        c->fn_8006AEFC(0x86, 2);
        unk14 = 1;
        unk18.reset();
        unk24.set(randomInt(-1, 1), randomInt(-1, 1));
        break;
    case 1: {
        if (unk18.elapsed() > unk20) {
            c->fn_8006BC44();
            ai->fn_80006428(0x95, 4);
            ai->unk28->unk23C = 3;
            unk14 = 3;
            break;
        }
        unk24.mX += randomInt(-40, 40) / 80.0f;
        unk24.mY += randomInt(-40, 40) / 80.0f;
        Vec d = p->mPosition - c->mPosition;
        fn_vecops_inline6(d);
        zero = ai->Class_8006BB78::unk0;
        zero = zero + d;
        zero.mX += unk24.mX * ai->getManager()->mScaledFrameTime;
        zero.mY += unk24.mY * ai->getManager()->mScaledFrameTime;
        ai->Class_8006BB78::unk0 = zero;
        ai->fn_80006310(c->getRotation(), zero, 1, 0);
    }
    case 2:
        if (c->unk288 && c->unk288->fn_80086D70(-1, 0) && fn_8004EAC4_inline() < 2 && 0 <= fn_8004EAC4_inline()) {
            if (c->unk288->fn_80087A4C(-1, p)) {
                Vec d = p->mPosition - c->mPosition;
                int done;
                Quat q = fn_8003F4E4(760.0f, c->getRotation(), d, &done);
                c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
                c->fn_8006BC44();
                ai->fn_80006428(0x95, 4);
                ai->unk28->unk23C = 3;
                unk14 = 3;
                c->unk288->fn_800871B4(-1);
                break;
            }
            c->unk288->fn_800871B4(-1);
        }
        if ((OSGetTime() - unk18.unk0) % 30 < 7) {
            c->unk288->fn_800871B4(-1);
        }
        break;
    case 3:
        if (!ai->fn_800063C4()) {
            if (c->unk288) {
                c->unk288->fn_80086D70(-1, 1);
            }
            break;
        }
        return 1;
    }
    return 3;
}

void fn_80058718(Class_80044144* ai)
{
    Class_80050BBC* t = new Class_80050BBC;
    t->unk14 = 0;
    ai->fn_80006428(0x98, 4);
    ai->unk28->unk288->fn_800871B4(-1);
    t->unk20 = randomInt(2, 5) * 0.5f;
    ai->fn_8004E558(t);
}

Class_80050BBC::~Class_80050BBC()
{
    unkC->unk28->fn_8006BC44();
}

// A ranged kami: comes near the player, finds a clear shot (moving if it must) and lobs at it
class Class_8005117C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
};

int Class_8005117C::step()
{
    // NON-MATCHING: 101 of 379 instructions differ, starting before the call to
    // Class_80044144::fn_80047944.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (fn_vecops_inline3(Vec(p->mPosition), c->mPosition) > unk18 + 15.0f) {
        return 3;
    }
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14 = 1;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14 = 2;
        return 0;
    case 2:
        ai->fn_80049644(Vec(p->mPosition));
        unk14 = 3;
        return 0;
    case 3: {
        SweepHit hit;
        if (!fn_80047740(c->mPosition, 0.05f, p->mPosition, &hit)) {
            c->fn_8006AEFC(0x7B, 4);
            ai->fn_80049870(0);
            unk14 = 5;
            return 0;
        }
        Vec pos = c->mPosition;
        int found = 0;
        for (int i = 0; i < 3; i++) {
            float a = randomInt(360) * 0.017453292f;
            Vec d(cosf(a), sinf((float)(randomInt(360) * 0.017453292f)), 0.0f);
            fn_vecops_inline2(d, 0.5f);
            pos = c->mPosition;
            pos = pos + d;
            SweepHit h;
            Vec down(pos.mX, pos.mY, pos.mZ - 2.0f);
            if (fn_80047740(pos, 0.01f, down, &h)) {
                found = 1;
                break;
            }
        }
        unk14 = 0;
        if (found) {
            ai->fn_800494D0(c->unk134->unk110, 0.1f, pos, 1);
            return 0;
        }
        return 3;
    }
    case 5: {
        Vec t = p->mPosition;
        Vec m = c->unk26C[0]->unk24->getNodePosition("m_muzzle");
        Vec v((t.mX - m.mX) + randomInt(-100, 100) / 70.0f, (t.mY - m.mY) + randomInt(-100, 100) / 70.0f,
              (t.mZ - m.mZ) + 25.0f + randomInt(-100, 100) / 90.0f);
        Class_800E8328* gun = c->unk26C[0].get();
        gun->unk30 = Vec(v);
        c->unk26C[0]->unk3C = 1;
        gun = c->unk26C[0].get();
        gun->fn_v03();
        gun->fn_v05();
        ai->fn_80049D84();
        unk14 = 6;
        return 0;
    }
    case 6:
        ai->fn_80047CFC(randomInt(3, 5) * 60, 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

void fn_80058884(Class_80044144* ai, const char* arg)
{
    Class_8005117C* t = new Class_8005117C;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 26.0f;
    }
    ai->fn_8004E558(t);
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...);

// Burrows away and comes up again next to the player
class Class_80051768 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how long it stays down
    Vec unk1C;    // where it comes up
    EffectHandle unk28;
};

int Class_80051768::step()
{
    // NON-MATCHING: 159 of 478 instructions differ, starting before the call to randomInt.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Quat q;
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        int found = 0;
        int i = 0;
        do {
            i++;
            float a = randomInt(360) * 0.017453292f;
            Vec d(cosf(a), sinf(randomInt(360) * 0.017453292f), 0.0f);
            fn_vecops_inline2(d, (float)i);
            unk1C = p->mPosition;
            unk1C = unk1C + d;
            unk1C.mZ += 0.5f;
            SweepHit hit;
            Vec down(unk1C.mX, unk1C.mY, unk1C.mZ - 2.5f);
            if (fn_80047740(unk1C, 0.5f, down, &hit)) {
                found = 1;
                break;
            }
        } while (i <= 2);
        if (!found) {
            return 1;
        }
        c->fn_8006AEFC(0x3A, 4);
        Mat m;
        PSMTX44Identity(m.mValues);
        char name[264];
        name[0] = 0;
        fn_8004E8B8(name, "characters/%s/fx/fx_birth", ai->unk28->unk134->unk50);
        {
            CellList cells(getThingCell(c));
            unk28.fn_800FE2E8(name, &cells, 1, static_cast<EffectHost*>(c), &m, -1);
        }
        unk14 = 1;
        return 3;
    }
    case 1:
        if (ai->fn_800063C4()) {
            c->unk224 = 0.0f;
            c->setFlags(c->mFlags | 0x1000);
            c->fn_8006AD64(0.0f);
            int frames = (int)(unk18 * 60.0f);
            unk14 = 2;
            ai->fn_80047CFC(frames, 0);
            return 0;
        }
        ai->fn_80005318(c->getRotation());
        return 3;
    case 2: {
        int done;
        Vec d = p->mPosition - unk1C;
        q = fn_8003F4E4(360.0f, c->getRotation(), d, &done);
        c->fn_8006AD64(c->unk134->unk100);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, unk1C, q);
        c->setFlags(c->mFlags & ~0x1000);
        c->unk224 = 1.0f;
        c->fn_8006AEFC(0x38, 4);
        Mat m;
        PSMTX44Identity(m.mValues);
        char name[264];
        name[0] = 0;
        fn_8004E8B8(name, "characters/%s/fx/fx_birth", ai->unk28->unk134->unk50);
        {
            CellList cells(getThingCell(c));
            unk28.fn_800FE2E8(name, &cells, 1, static_cast<EffectHost*>(c), &m, -1);
        }
        unk14 = 3;
        c->unk23C = 0;
        return 3;
    }
    case 3: {
        if (ai->fn_800063C4()) {
            return 1;
        }
        Vec t(p->mPosition.mX, p->mPosition.mY, unk1C.mZ);
        int done;
        q = fn_8003F4E4(360.0f, c->getRotation(), t - unk1C, &done);
        ai->fn_80006310(q, Vec(0.0f, 0.0f, 20.0f), 1, 0);
        return 3;
    }
    }
    return 3;
}

void fn_80058964(Class_80044144* ai)
{
    Class_80051768* t = new Class_80051768;
    t->unk14 = 0;
    ai->unk28->unk23C = 4;
    t->unk18 = randomInt(1, 3) * 0.5f;
    ai->fn_8004E558(t);
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

// The wood kami's messages: sometimes burrows away when the player blocks near it
void fn_80051EE0(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 161 instructions differ
    // (ours has 6 fewer), starting before the call to randomInt.
    Class_800683D4* c = ai->unk28;
    float d = fn_vecops_inline3(fn_8000E4D0_inline()->mPosition, c->mPosition);
    switch (msg[0]) {
    case 0x1D:
        if (msg[2] && d < 4.0f && c->unk23C != 4 && randomInt(10) == 1) {
            fn_80058964(ai);
        }
        break;
    case 0x1E:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(0);
        }
        break;
    case 3:
        if (c->unk23C != 4) {
            const Struct_80006514_Msg* hit = (const Struct_80006514_Msg*)msg;
            if (c->unk1B8 == 0) {
                c->fn_8006B58C((int)c->fn_800685B8((float)hit->unk18, hit->unk1C));
                c->fn_8006B444(hit->unk14);
            } else {
                c->fn_8006B444(hit->unk14 * 0.25f);
            }
            c->unk23C = 1;
            c->fn_8006BC44();
            fn_8004A328(ai, 0);
        }
        break;
    case 0x28:
        c->fn_8006B444(*(const float*)&msg[2]);
        fn_8004A290(ai, (Class_800683D4*)msg[3]);
        break;
    }
}

void fn_80058F84(Class_80044144* ai);
void fn_80058E30(Class_80044144* ai);
void fn_80058EBC(Class_80044144* ai);

// The leaf kami: waits for the player, then keeps changing between its attacks
class Class_80052164 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
    int unk1C;    // the last attack
};

int Class_80052164::step()
{
    // NON-MATCHING: 32 of 120 instructions differ (ours has 2 fewer), starting before the call to
    // Class_80044144::fn_80047E8C.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    c->fn_8006AD64(0.0f);
    c->unk23C = 0;
    switch (unk14) {
    case 0:
        ai->fn_80047E8C(unk18);
        unk14 = 1;
        unk1C = 7;
        return 0;
    case 1: {
        float d = fn_vecops_inline3(p->mPosition, c->mPosition);
        if (2.0f > d && d > 1.0f) {
            if (unk1C != 2) {
                unk14 = 2;
                return 3;
            }
            if (randomInt(4) != 1) {
                unk14 = 7;
                return 3;
            }
        } else {
            if (d <= 2.0f || unk1C != 2) {
                unk14 = 2;
                return 3;
            }
            if (randomInt(4) != 1) {
                unk14 = 6;
                return 3;
            }
        }
        unk14 = 2;
        return 3;
    }
    case 6:
        unk1C = 6;
        unk14 = 2;
        fn_80058E30(ai);
        return 3;
    case 2:
        fn_80058F84(ai);
        unk1C = 2;
        unk14 = 1;
        return 0;
    case 7:
        fn_80058EBC(ai);
        unk1C = 7;
        unk14 = 2;
        return 0;
    }
    return 3;
}

void fn_80058AFC(Class_80044144* ai, const char* arg)
{
    Class_80052164* t = new Class_80052164;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->unk28->unk224 = 0.0f;
    ai->unk28->setFlags(ai->unk28->mFlags | 0x1000);
    ai->unk28->fn_8006AEFC(1, 2);
    ai->fn_8004E558(t);
}

void fn_80058BEC(Class_80044144* ai);

// The leaf kami's messages: a hit makes it sink and come up somewhere else
void fn_80052344(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 3: {
        const Struct_80006514_Msg* hit = (const Struct_80006514_Msg*)msg;
        if (c->unk23C == 1) {
            c->fn_8006B58C((int)c->fn_800685B8((float)hit->unk18, hit->unk1C));
            if (0 < c->unk22C) {
                c->unk254 = 10;
            } else {
                ai->fn_80046098();
            }
        } else {
            if (c->unk23C == 2) {
                return;
            }
            if (c->unk1B8 == 0) {
                c->fn_8006B58C((int)c->fn_800685B8((float)hit->unk18, hit->unk1C));
                c->fn_8006B444(hit->unk14);
            } else {
                c->fn_8006B444(hit->unk14 * 0.25f);
            }
            if (c->unk22C <= 0) {
                ai->fn_80046098();
            } else {
                c->unk23C = 1;
                fn_80058BEC(ai);
            }
        }
        break;
    }
    case 0x28:
        c->fn_8006B444(*(const float*)&msg[2]);
        fn_8004A290(ai, (Class_800683D4*)msg[3]);
        break;
    }
}

// Reels from a hit, then sinks
class Class_80058C4C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
};

void fn_80058BEC(Class_80044144* ai)
{
    Class_80058C4C* t = new Class_80058C4C;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_80058DA0(Class_80044144* ai);

int Class_80058C4C::step()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->unk28->unk23C = 1;
        fn_8004A328(ai, 0);
        unk14 = 1;
        return 0;
    case 1:
        fn_80058DA0(ai);
        unk14 = 2;
        return 0;
    case 2:
        return 1;
    }
    return 3;
}

// Comes up out of the ground, turning to the player
class Class_800524C0 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
};

int Class_800524C0::step()
{
    // NON-MATCHING: 29 of 292 instructions differ, starting before the call to fn_80149624.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Vec unused;  // never used: the original's frame has 16 bytes here
    Quat q;
    if (c->unk23C == 1) {
        return 1;
    }
    c->unk23C = 0;
    switch (unk14) {
    case 0: {
        Vec d = p->mPosition - c->mPosition;
        d[2] = 0.0f;
        int done = 0;
        q = fn_8003F3B0(360.0f, c->getRotation(), d, &done);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        if (done) {
            c->fn_8006AD64(c->unk134->unk100);
            c->unk224 = 1.0f;
            c->setFlags(c->mFlags & ~0x1000);
            ai->fn_80005318(c->getRotation());
            c->fn_8006AEFC(0x38, 4);
            SweepHit hit;
            if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition + Vec(0.0f, 0.0f, 1.0f), c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &hit)) {
                Mat m;
                makeTranslation(m, hit.mPoint);
                EffectHandle fx;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_birth", (const char*)c->unk134);
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                CellList cells2(getThingCell(c));
                fx.setCells(cells2);
                unk14 = 1;
            }
        }
        break;
    }
    case 1:
        if (ai->fn_800063C4()) {
            return 1;
        }
        ai->fn_80005318(c->getRotation());
        break;
    }
    return 3;
}

void fn_80058D10(Class_80044144* ai)
{
    Class_800524C0* t = new Class_800524C0;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// Sinks into the ground
class Class_80052950 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
};

int Class_80052950::step()
{
    // NON-MATCHING: 19 of 218 instructions differ, starting before the call to sprintf.
    Class_800683D4* c = unkC->unk28;
    Mat unused;  // never used: the original's frame has 64 bytes here
    switch (unk14) {
    case 0: {
        SweepHit hit;
        if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition + Vec(0.0f, 0.0f, 1.0f), c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &hit)) {
            Mat m;
            makeTranslation(m, hit.mPoint);
            EffectHandle fx;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_birth", (const char*)c->unk134);
            {
                CellList cells(getThingCell(c));
                fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
            }
            CellList cells2(getThingCell(c));
            fx.setCells(cells2);
        }
        c->fn_8006AEFC(0x3A, 4);
        c->setFlags(c->mFlags | 0x1000);
        unk14++;
        return 3;
    }
    case 1:
        if (unkC->fn_800063C4()) {
            c->fn_8006AD64(0.0f);
            return 1;
        }
        break;
    }
    return 3;
}

void fn_80058DA0(Class_80044144* ai)
{
    Class_80052950* t = new Class_80052950;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// The leaf kami's shot: comes up, spits at the player (twice) if it is level with it, sinks
class Class_80052CB8 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    int unk18;  // the player stands on something
    SweepHit unk1C;
    SweepHit unk68;
};

int Class_80052CB8::step()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 226 of 595 instructions differ
    // (ours has 1 fewer), starting before the call to fn_800476E4.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        SweepHit hit;
        Vec down = c->mPosition - Vec(0.0f, 0.0f, 1.0f);
        if (fn_800476E4(c, ai->unk28->unk134->unkF4, c->mPosition, down, &hit, 0x10) && hit.mThing->asCritter()) {
            return 1;
        }
        fn_80058D10(ai);
        unk14 = 1;
        return 0;
    }
    case 1: {
        Vec from = p->mPosition + Vec(0.0f, 0.0f, 1.0f);
        Vec to = p->mPosition - Vec(0.0f, 0.0f, 2.0f);
        if (!fn_80149624((BoxTree*)g_sim->things, p, from, to, 0.0f, 0.05f, 0.5f, 0x100, &unk68)) {
            unk14 = 6;
            return 3;
        }
        unk18 = 1;
        if (fabsf(c->mPosition.mZ - p->mPosition.mZ) <= 3.0f) {
            SweepHit hit;
            if (!fn_800476E4(c, 0.01f, c->mPosition, p->mPosition, &hit, 0x10) || hit.mThing == p) {
                c->fn_8006AEFC(0x7C, 4);
                if (c->unk134->unk1F8[0]) {
                    c->unk26C[0]->fn_800E88F0();
                }
                fn_80149624((BoxTree*)g_sim->things, c, c->mPosition, c->mPosition - Vec(0.0f, 0.0f, 1.5f), 0.0f, 0.05f, 0.1f, 0x100, &unk1C);
                unk14 = 2;
                return 0;
            }
        }
        unk14 = 7;
        return 3;
    }
    case 2: {
        int frame = c->unk134->unk1F8[0];
        if (frame && c->unk138->fn_800F4F54() * 60.0f < (float)frame) {
            int done = 0;
            Vec d = p->mPosition - c->mPosition;
            d.mZ = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
            return 3;
        }
        unk14 = 3;
        return 3;
    }
    case 3: {
        Vec m = c->unk26C[0]->unk24->getNodePosition("m_muzzle");
        if (unk18) {
            Vec d = p->mPosition - m;
            fn_vecops_inline2(d, c->unk26C[0]->unk18->unk30);
            d.mZ = 0.0f;
            c->unk26C[0]->unk30 = Vec(d);
            m.mZ = unk1C.mPoint.mZ;
            if (fabs(unk1C.mPoint.mZ) < 7.26294) {
                Class_800E8328* gun = c->unk26C[0].get();
                gun->fn_800E8BBC((const Struct_800C1388_At*)&m);
                gun->fn_v05();
            }
            unk14 = 4;
            return 3;
        }
        unk14 = 7;
        return 3;
    }
    case 4: {
        if (!ai->fn_800063C4()) {
            return 3;
        }
        SweepHit hit;
        if (!(!fn_800476E4(c, 0.01f, c->mPosition, p->mPosition, &hit, 0x10) || hit.mThing == p)) {
            unk14 = 7;
            return 3;
        }
        c->fn_8006AEFC(0x7D, 4);
        unk14 = 5;
        return 3;
    }
    case 5: {
        int frame = c->unk134->unk1F8[1];
        if (frame && c->unk138->fn_800F4F54() * 60.0f < (float)frame) {
            int done = 0;
            Vec d = p->mPosition - c->mPosition;
            d.mZ = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
            return 3;
        }
        Vec m = c->unk26C[0]->unk24->getNodePosition("m_muzzle");
        Vec d = p->mPosition - m;
        fn_vecops_inline2(d, c->unk26C[0]->unk18->unk30);
        d.mZ = 0.0f;
        c->unk26C[0]->unk30 = Vec(d);
        m.mZ = unk1C.mPoint.mZ;
        if (fabs(unk1C.mPoint.mZ) < 7.26294) {
            Class_800E8328* gun = c->unk26C[0].get();
            gun->fn_800E8BBC((const Struct_800C1388_At*)&m);
            gun->fn_v05();
        }
        unk14 = 6;
        return 3;
    }
    case 6:
        if (ai->fn_800063C4()) {
            c->fn_8006AEFC(2, 2);
            ai->fn_80047CFC(randomInt(0x1E, 0x3C), 0);
            unk14 = 7;
            return 0;
        }
        return 3;
    case 7:
        fn_80058DA0(ai);
        unk14 = 8;
        return 0;
    case 8:
        return 1;
    }
    return 3;
}

void fn_80058E30(Class_80044144* ai)
{
    Class_80052CB8* t = new Class_80052CB8;
    t->unk14 = 0;
    ai->unk28->unk23C = 4;
    t->unk18 = 0;
    ai->fn_8004E558(t);
}

// The fish kami: comes up, snaps at the player for a while (rippling the water), sinks
class Class_80053604 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    Stopwatch unk18;  // since the last ripple
};

int Class_80053604::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 183 of 497 instructions differ
    // (ours has 3 more), starting before the call to fn_800476E4.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        SweepHit hit;
        Vec down = c->mPosition - Vec(0.0f, 0.0f, 1.0f);
        if (fn_800476E4(c, ai->unk28->unk134->unkF4, c->mPosition, down, &hit, 0x10) && hit.mThing->asCritter()) {
            Vec d = hit.mPoint - hit.mThing->mPosition;
            fn_vecops_inline2(d, ai->unk28->unk134->unkF4);
            c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition + d, c->getRotation());
        }
        fn_80058D10(ai);
        unk14 = 1;
        return 0;
    }
    case 1:
        unk18.reset();
        c->fn_8006AEFC(0x85, 4);
        unk14 = 3;
        return 3;
    case 3: {
        int done = 0;
        Vec d = p->mPosition - c->mPosition;
        d[2] = 0.0f;
        Quat q = ai->fn_80044144_inline2(c->getRotation(), d, &done);
        c->fn_800683D4(ai->Task::mManager->mScaledFrameTime, c->mPosition, q);
        if (fn_80042154(ai)) {
            int damage = fn_800D435C(c->unk134);
            p->handleMessage(tempPtr(Struct_80006514_Msg(c, c->getCenter(), 0.0f, damage, -1, 0)));
        }
        if (ai->fn_800063C4()) {
            unk14 = 5;
            fn_80058DA0(ai);
            return 0;
        }
        if (fn_vecops_inline3(p->mPosition, c->mPosition) < 7.0f) {
            SweepHit hit;
            Vec from = c->mPosition + Vec(0.0f, 0.0f, 1.0f);
            if (fn_80149624((BoxTree*)g_sim->things, c, from, c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.05f, 0.5f, 0x100, &hit) &&
                unk18.elapsed() > randomInt(15) / 20.0f + 0.5f) {
                unk18.reset();
                Mat m;
                makeTranslation(m, hit.mPoint);
                EffectHandle fx;
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8("fx/fx_ripple", &cells, 0, 0, &m, -1);
                }
                fx.stop(0);
                CellList cells2(getThingCell(c));
                fx.setCells(cells2);
            }
        }
        return 3;
    }
    case 5:
        return 1;
    }
    return 3;
}

void fn_80058EBC(Class_80044144* ai)
{
    Class_80053604* t = new Class_80053604;
    t->unk14 = 0;
    ai->unk28->unk23C = 3;
    ai->fn_8004E558(t);
}

// The leaf kami's swim: drifts about in the water for a while, near the player or back home,
// bubbling
class Class_80053DBC : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    Stopwatch unk18;  // since the last bubbles
    Stopwatch unk20;  // since it started
    float unk28;           // how long it swims
    PadAxis unk2C;  // its drift
    int unk34;             // towards the player (or away)
    EffectHandle unk38;
};

// Clamps x into [-k, k]
static inline void fn_80053DBC_inline(float& x, float k)
{
    float r = -k;
    if (x > -k) {
        r = k;
        if (x < k) {
            r = x;
        }
    }
    x = r;
}

int Class_80053DBC::step()
{
    // NON-MATCHING: the original's first `return 1` jumps into case 1's copy (cross-jumped), and
    // its cell list pushes have no null test
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    Vec unused;  // never used: the original's frame has 16 bytes here
    c->fn_8006AD64(0.0f);
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0:
        unk14 = 1;
        c->unk23C = 0;
        unk20.reset();
        unk18.reset();
        unk2C.set(randomInt(-1, 1) * 0.5f, randomInt(-1, 1) * 0.5f);
        return 3;
    case 1: {
        if (unk20.elapsed() > unk28) {
            return 1;
        }
        unk2C.mX += randomInt(-15, 15) / 30.0f;
        unk2C.mY += randomInt(-15, 15) / 30.0f;
        fn_80053DBC_inline(unk2C.mX, 2.0f);
        fn_80053DBC_inline(unk2C.mY, 2.0f);
        Vec d;
        Vec v;
        SweepHit water;
        if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition + Vec(0.0f, 0.0f, 1.0f), c->mPosition - Vec(0.0f, 0.0f, 2.0f), 0.0f, 0.2f, 0.5f, 0x100, &water)) {
            d = p->mPosition - c->mPosition;
            fn_vecops_inline6(d);
            v = ai->Class_8006BB78::unk0;
            v = v + (unk34 ? d : -d);
            v.mX += unk2C.mX * ai->getManager()->mScaledFrameTime;
            v.mZ = 0.0f;
            v.mY += unk2C.mY * ai->getManager()->mScaledFrameTime;
            if (fn_vecops_inline3(p->mPosition, c->mPosition) < 10.0f &&
                unk18.elapsed() > (randomInt(25) + 2.2f) / (fabsf(v.mX) + fabsf(v.mY) + 1.0f)) {
                unk18.reset();
                Mat m;
                makeTranslation(m, water.mPoint);
                EffectHandle fx;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_bubbles", (const char*)c->unk134);
                {
                    CellList cells(getThingCell(c));
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                CellList cells2(getThingCell(c));
                fx.setCells(cells2);
            }
        } else {
            Class_8003FBAC_Home* h = (Class_8003FBAC_Home*)c->unk17C.mList;
            if (h) {
                d = h->fn_v01(0) - c->mPosition;
            } else {
                d = ai->Class_8006BB78::unk0;
            }
            fn_vecops_inline6(d);
            v = -ai->Class_8006BB78::unk0;
            v = v + d;
            v.mX -= unk2C.mX * ai->getManager()->mScaledFrameTime;
            v.mY -= unk2C.mY * ai->getManager()->mScaledFrameTime;
            v.mZ = 0.0f;
        }
        fn_80053DBC_inline(v.mX, 12.0f);
        fn_80053DBC_inline(v.mY, 12.0f);
        Vec step = v;
        fn_vecops_inline2(step, 0.7f);
        if (fn_80149624((BoxTree*)g_sim->things, c, c->mPosition, c->mPosition + step, 0.0f, 0.7f, 0.1f, 0x2010, &water)) {
            v.set(0.0f, 0.0f, 0.0f);
        }
        ai->Class_8006BB78::unk0 = v;
        ai->fn_80005404(ai->getManager()->mScaledFrameTime, c->getRotation(), v, 1, 0);
        return 3;
    }
    }
    return 3;
}

void fn_80058F84(Class_80044144* ai)
{
    Class_80053DBC* t = new Class_80053DBC;
    t->unk14 = 0;
    t->unk28 = randomInt(2, 5) / 3.0f;
    t->unk34 = randomInt(4) != 0;
    ai->fn_8004E558(t);
}

// Breathes fire from both guns for some frames, with its sound
class Class_8005487C : public Class_8000E4D0 {
public:
    ~Class_8005487C();
    virtual int step();

    int unk14;
    int unk18;  // frames left
    Sound* unk1C;
    void* unk20;
    EffectHandle unk24;
    EffectHandle unk30;
};

int Class_8005487C::step()
{
    // NON-MATCHING: 92 of 330 instructions differ (ours has 3 fewer), starting before the call to
    // PSMTX44Identity.
    Class_800683D4* c = unkC->unk28;
    if (unk14 == 0) {
        Mat m;
        PSMTX44Identity(m.mValues);
        {
            CellList cells(getThingCell(c));
            unk24.fn_800FE2E8("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<EffectHost*>(c), &m, -1);
        }
        {
            CellList cells(getThingCell(c));
            unk30.fn_800FE2E8("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<EffectHost*>(c), &m, -1);
        }
        unk30.setParentBone("m_gun");
        unk24.setParentBone("m_gun_2");
        c->unk26C[0]->fn_800E8328(1);
        c->unk26C[1]->fn_800E8328(2);
        unk14++;
    }
    if (unk14 == 1) {
        if (unk1C) {
            if (unk1C->is3D()) {
                unk1C->setPosition(c->mPosition);
            }
            if (!unk1C->isPlaying()) {
                unk1C->play();
            }
        }
        Vec m = c->unk26C[0]->unk24->getNodePosition("m_muzzle");
        Vec f = c->getRotation().getYAxis();
        fn_vecops_inline2(f, c->unk26C[0]->unk18->unk30);
        c->unk26C[0]->unk30 = Vec(f);
        Class_800E8328* gun = c->unk26C[0].get();
        gun->fn_v03();
        gun->fn_v05();
        m = c->unk26C[1]->unk24->getNodePosition("m_muzzle");
        c->unk26C[1]->unk30 = Vec(f);
        gun = c->unk26C[1].get();
        gun->fn_v03();
        gun->fn_v05();
        if (--unk18 < 0) {
            unk14++;
        }
    } else if (unk14 == 2) {
        unk24.stop(0);
        unk30.stop(0);
        if (unk1C) {
            unk1C->stop();
            unk1C->releaseWhenDone();
        }
        return 1;
    }
    return 3;
}

void fn_80059060(Class_80044144* ai, int frames)
{
    Class_8005487C* t = new Class_8005487C;
    t->unk18 = frames;
    t->unk14 = 0;
    t->unk1C = 0;
    if (strcmp((const char*)ai->unk28->unk134, "termite_flamethrower") == 0) {
        t->unk20 = fn_8000E4A4("characters/termite_flamethrower/sounds/attack_01", 0);
        if (t->unk20) {
            t->unk1C = createSound((const SoundData*)t->unk20, 0x30, 0);
        }
    }
    ai->fn_8004E558(t);
}

Class_8005487C::~Class_8005487C()
{
    if (unk1C) {
        unk1C->stop();
        unk1C->releaseWhenDone();
    }
    unk14 = 0;
}

// "termite_flamethrower": waits for the player, faces it, burns it, now and then runs at it
class Class_80054DA4 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
    int unk1C;    // how long it burns
};

int Class_80054DA4::step()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk14++;
        return 0;
    case 3:
        c->fn_8006AEFC(0x85, 2);
        ai->fn_80047DC0(0x1E, 0x3C);
        unk14++;
        return 3;
    case 4:
        unk1C = randomInt(0xB4, 0x168);
        fn_80059060(ai, unk1C + 0x78);
        unk14++;
        return 2;
    case 5:
        ai->fn_80047CFC(0x78, 0);
        unk14++;
        return 3;
    case 6:
        ai->fn_800483F8(2.0f, 0x86, 1);
        unk14++;
        return 2;
    case 7:
        ai->fn_80047CFC(unk1C, 0);
        unk14++;
        return 3;
    case 8:
        ai->fn_80047CFC(0x3C, 0);
        unk14++;
        return 3;
    case 9:
        ai->dropOthers();
        unk14 = 2;
        return 3;
    }
    return 3;
}

void fn_80059204(Class_80044144* ai, const char* arg)
{
    Class_80054DA4* t = new Class_80054DA4;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// Where an explosion effect plays
struct Struct_80054FE8_At {
    Vec unk0;
    unsigned long unkC;  // its cell
};

// The flamethrower termite's messages: a hit from behind blows its tank up
void fn_80054FE8(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 43 of 199 instructions differ
    // (ours has 2 more), starting before the call to Class_800683D4::fn_8006B858.
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 0x1D:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(1);
        }
        break;
    case 0x1E:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(0);
        }
        break;
    case 3: {
        const Struct_80006514_Msg* hit = (const Struct_80006514_Msg*)msg;
        if (c->fn_8006B860() == 0) {
            if (c->unk1B8 == 0) {
                c->fn_8006B58C((int)c->fn_800685B8((float)hit->unk18, hit->unk1C));
                c->fn_8006B444(hit->unk14);
                Vec f = c->getRotation().getYAxis();
                Vec d = p->mPosition - c->mPosition;
                if (fn_vecops_inline(f, d) < 0.0f) {
                    if (hit->unk1C != 1) {
                        if (c->unk22C) {
                            return;
                        }
                        if (c->mFlags & 0x1000000) {
                            return;
                        }
                    }
                    ai->dropOthers();
                    ai->fn_80046098();
                    char name[256];
                    sprintf(name, "characters/%s/fx/fx_explode", (const char*)c->unk134);
                    Struct_80054FE8_At at;
                    at.unk0 = c->localToWorld(Vec(0.0f, 0.0f, 0.0f));
                    at.unkC = getThingCell(c).mIndex;
                    Class_8006F59C::fn_8006F780(name, (const Struct_8006F56C*)&at, c, 0, g_identity, 10.0f, 0.8f, 1.0f, 1.0f)->fn_8006EC50();
                    return;
                }
                if (c->unk22C == 0 && !(c->mFlags & 0x1000000)) {
                    ai->dropOthers();
                    ai->fn_80046098();
                    return;
                }
            } else {
                c->fn_8006B444(hit->unk14 * 0.25f);
            }
            fn_8004A328(ai, 0);
        } else {
            fn_8003AAAC(ai, ai->fn_80005A98(0xCF, 0), 5, 1.0f);
        }
        break;
    }
    }
}

// "termite_flying": guards, chasing the player when it comes near
class Class_800552FC : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    float unk18;  // how near
};

int Class_800552FC::step()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        ai->fn_80048258(unk18 * 0.5f, unk18);
        unk14++;
        return 2;
    case 3:
        ai->fn_80047FE4(unk18 + 5.0f);
        unk14++;
        return 0;
    case 4:
        ai->dropOthers();
        ai->fn_80047944();
        unk14++;
        return 0;
    case 5:
        ai->fn_80047E8C(unk18);
        unk14 = 2;
        return 0;
    }
    return 3;
}

void fn_800592C4(Class_80044144* ai, const char* arg)
{
    Class_800552FC* t = new Class_800552FC;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 16.0f;
    }
    ai->fn_8004E558(t);
}

// The grove boss's treads: run the player down and throw it aside
class Class_800553FC : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    int unk18;
    int unk1C;
};

int Class_800553FC::step()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 136 of 309 instructions
    // differ (ours has 2 more), starting before the call to fn_800476E4.
    Class_800683D4* c = unkC->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(c->mPosition, p->mPosition);
    if (d < (c->getRadius() + p->getRadius()) + 1.75) {
        SweepHit hit;
        Vec b = c->localToWorld(Vec(-1.24f, 2.657f, 1.568f));
        if (fn_800476E4(c, 1.0f, c->localToWorld(Vec(1.24f, 2.657f, 1.568f)), b, &hit, 0x10)) {
            Class_800683D4* o = (Class_800683D4*)hit.mThing;
            if (o == fn_8000E4D0_inline() && o->unk18C != 99 && o->unk18C != 0x57 && o->unk1B8 == 0) {
                int damage = fn_800D435C(c->unk134);
                fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_8000E4D0_Msg(0x2A, c)));
                fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_80006514_Msg(c, c->getCenter(), 0.8f, damage, -1, 0)));
                Vec v = fn_8000E4D0_inline()->mPosition - c->mPosition;
                v = c->worldToLocal(v);
                v.mY = fabsf(v.mY);
                v = c->localToWorld(v) - c->mPosition;
                v[2] = 0.0f;
                fn_vecops_inline6(v);
                Vec push = v * 16.0f;
                push.mZ = fastSqrt(1000.0f);
                // the knockback names the player as its own sender
                fn_8000E4D0_inline()->handleMessage(tempPtr(Struct_8000E52C_Push(fn_8000E4D0_inline(), push, 0)));
            }
        }
    }
    return 3;
}

void fn_80059384(Class_80044144* ai)
{
    Class_800553FC* t = new Class_800553FC;
    t->unk14 = 0;
    t->unk1C = 3;
    ai->fn_8004E558(t);
}

// The grove boss's top shoots: a straight shot, a sprayed burst, or a shell lobbed where the
// player is going
class Class_800558C8 : public Class_8000E4D0 {
public:
    virtual int step();

    WeakRef<Class_800683D4> unk14;  // the target
    int unk1C;
    int unk20;  // lobs it
    int unk24;  // which gun
    int unk28;  // the animation
    int unk2C;  // its mode
    Vec unk30;  // the shot's velocity
};

int Class_800558C8::step()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 152 of 430 instructions differ
    // (ours has 14 more), starting before the call to Class_800683D4::fn_8006AEFC.
    Class_800683D4* c = unkC->unk28;
    if (unk1C == 0) {
        c->fn_8006AEFC(unk28, unk2C);
        unk1C++;
    }
    if (unk1C == 1) {
        unkC->fn_80049870(0);
        unk1C++;
        return 0;
    }
    if (unk1C == 2) {
        if (unk24 == 1) {
            void* s = fn_8000E4A4("characters/grove_boss_top/sounds/fx_projectile_sfx", 0);
            if (s) {
                playSoundOnce((const SoundData*)s, 0x20, 0, c->mPosition);
            }
        }
        if (c->unk26C[unk24].get()) {
            Vec m = c->unk26C[unk24]->unk24->getNodePosition("m_muzzle");
            Class_800683D4* target = unk14.get();
            if (target) {
                if (unk20 != 0) {
                Vec w = c->localToWorld(Vec(0.0f, 30.0f, 60.0f));
                unk30 = w - m;
                Class_800683D4* p = fn_8000E4D0_inline();
                Vec v = p->getVelocity();
                Vec aim = p->mPosition + v * 2.0f;
                float r = fn_vecops_inline3(aim, c->mPosition);
                fn_vecops_inline2(unk30, fastSqrt(fabsf(r) * 50.0f / 0.95f));
            } else {
                unk30 = unk14.get()->mPosition - m;
                fn_vecops_inline2(unk30, c->unk26C[unk24]->unk18->unk30);
            }
            } else {
                Vec l = c->worldToLocal(m);
                Vec w = c->localToWorld(Vec(l.mX, 30.0f, l.mZ));
                unk30 = w - m;
                fn_vecops_inline2(unk30, c->unk26C[unk24]->unk18->unk30);
            }
            Class_800E8328* gun = c->unk26C[unk24].get();
            gun->unk30 = Vec(unk30);
            if (unk20) {
                c->unk26C[unk24]->unk3C = 1;
            }
            gun = c->unk26C[unk24].get();
            gun->fn_v03();
            gun->fn_v05();
            if (unk20 == 0) {
                unk1C = 3;
            }
        }
    }
    if (11 >= (unk1C - 3)) {
        unk30.mX += randomInt(-300, 300) / 100.0f;
        unk30.mZ += randomInt(-150, 0) / 100.0f;
        Class_800E8328* gun = c->unk26C[unk24].get();
        gun->unk30 = Vec(unk30);
        gun = c->unk26C[unk24].get();
        gun->fn_v03();
        gun->fn_v05();
        unk1C++;
        return 3;
    }
    unkC->fn_80049D84();
    return 1;
}

void fn_80059458(Class_80044144* ai, Class_800683D4* target, int anim, int mode, int gun, int lob)
{
    Class_800558C8* t = new Class_800558C8;
    t->unk14.attach(target);
    t->unk20 = lob;
    t->unk1C = 0;
    t->unk24 = gun;
    t->unk28 = anim;
    t->unk2C = mode;
    ai->fn_8004E558(t);
}

int lbl_803BE474 = 0;  // hits the grove boss took that hurt
int lbl_803BE47C = 0;  // hits on its weak spot
extern EffectHandle lbl_802CACD0;  // the treads' dust, right
extern EffectHandle lbl_802CACDC;  // and left
int lbl_803BFA74;  // where the grove boss fight is
TaskManager* fn_80084FBC();  // the scheduler effects run on

void fn_80059638(Class_80044144* ai, const char* arg);

// The grove boss's messages: a hit (not a fall) knocks sparks off it
void fn_80059554(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3 && msg[7] != 0x20 && c->unk1B8 == 0) {
        c->unk1B8 = 1;
        c->unk230 = (float)msg[6];
        c->fn_8006B444(0.0f);
        c->fn_8006B918((const Vec*)&msg[2], 0);
        fn_80059638(ai, 0);
    }
}

// "grove_boss_ouch": a hit on its weak spot showers sparks and hurts it
class Class_80055F48 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
};

int Class_80055F48::step()
{
    // NON-MATCHING: ours calls Class_80044144::fn_80049D84 where the original inlines it; the
    // original's stack frame is 0x28 bytes smaller; an if/else is laid out the other way round; 76
    // of 183 instructions differ (ours has 8 more), starting before the call to
    // Class_800683D4::fn_8006B8CC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        unk14 = 1;
    case 1: {
        if (c->unk230 < 21.0f) {
            lbl_803BE474++;
        }
        Vec at;
        c->fn_8006B8CC(&at, 0);
        Vec l = c->worldToLocal(at);
        if (l.mY < 1.0f && fabsf(l.mX) < 1.0f) {
            lbl_803BE47C++;
            c->fn_8006AEFC(0x72, 4);
            c->fn_8006B58C(1000);
            Mat t;
            makeTranslation(t, at);
            Quat q = c->getRotation();
            Quat r;
            r.mX = q.mY;
            r.mY = -q.mX;
            r.mZ = q.mW;
            r.mW = -q.mZ;
            Mat m;
            r.toMatrix(m);
            PSMTX44Concat(m.mValues, t.mValues, m.mValues);
            EffectHandle fx;
            {
                CellList cells(getThingCell(c));
                fx.fn_800FE22C("characters/grove_boss_top/fx/fx_spark_shower", &cells, 3, 0, &m, fn_80084FBC(), 5);
            }
            if (lbl_803BE47C < 3) {
                unk14++;
                ai->fn_80049D84();
                unk14++;
                return 0;
            }
            return 1;
        }
        return 1;
    }
    case 2:
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 3:
        c->unk1B8 = 1;
        return 1;
    }
    return 1;
}

void fn_80059638(Class_80044144* ai, const char* arg)
{
    Class_80055F48* t = new Class_80055F48;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// "grove_boss": the boss's top. It brings its treads, rides them, turns and shoots at the
// player, drops its guard to be hit on the trunk, and gives way after three rounds
class Class_8005630C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    char unk18[0x4];
    Class_800ECCE8* unk1C;
    char unk20[0xC];
    int unk2C;          // which side it shoots from
    int unk30;          // lobbed shells left
    char unk34[0x64];   // its engine effect, without the round
    char unk98[0x64];   // and with it
    int unkFC;          // the round
    int unk100;         // frames it stays open
    Class_800683D4* unk104;  // its treads
    SharedVarHandle unk108;
    SharedVarHandle unk10C;
    int unk110;
};

void fn_800597A8(Class_80044144* ai, Class_800683D4* treads);

void fn_80056204(Class_80044144* ai, const char* arg)
{
    Class_8005630C* const t = new Class_8005630C;
    ai->unk28->setFlags(ai->unk28->mFlags | 0x1000);
    t->unk14 = 0;
    t->unk1C = fn_800ECCE8(arg);
    t->unk2C = -1;
    t->unk110 = 500;
    t->unk30 = 0;
    sprintf(t->unk34, "%s", "characters/grove_boss_top/fx/fx_engine_");
    t->unkFC = 1;
    t->unk108.bind("groveenemiesnode", 0.0f);
    t->unk10C.bind("grovestartnode", 0.0f);
    t->unk104 = 0;
    lbl_803BE474 = 0;
    lbl_803BFA74 = 0;
    ai->fn_8004E558(t);
}

static inline Vec fn_8004EAC4_inline4(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

int Class_8005630C::step()
{
    // NON-MATCHING: an if/else is laid out the other way round; 89 of 768 instructions differ (ours
    // has 4 fewer), starting before the call to _._15Struct_8006C170.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (3 < unkFC) {
        goto dead;
    }
    switch (unk14) {
    case 0: {
        c->unk1B8 = 1;
        ai->unk7C = 1;
        sprintf(unk98, "%s%d", unk34, unkFC);
        Struct_8006C170 d;
        d.unk8 = fn_8006C2DC("grove_boss_treads");
        d.unkC = "grove_boss_treads bosspath";
        d.unk0 = c->unk17C.mList;
        d.unk4 = c->unk184;
        d.unk38 = 0;
        d.unk20 = c->getRotation();
        Vec pos = c->getCenter();
        pos.mZ -= 3.9f;
        d.unk14 = pos;
        d.unk10 = c->mZone;
        unk104 = d.fn_8006C204(0);
        unk104->unk1B8 = 1;
        unk14++;
        return 3;
    }
    case 1:
        fn_800597A8(ai, unk104);
        unk14++;
        return 2;
    case 2:
        c->fn_8006AEFC(2, 2);
        ai->fn_80047CFC(300, 0);
        unk14++;
        return 0;
    case 3:
        fn_80059384(ai);
        unk14++;
        return 2;
    case 4:
        if (unk30 != 0) {
            ai->fn_80044144(0.0f, 1.9f, 1);
        } else {
            Class_800683D4* p = fn_8000E4D0_inline();
            float r = fn_vecops_inline3(c->mPosition, p->mPosition);
            Vec d = p->mPosition - c->mPosition;
            float a = asinf(2.0 / r);
            if (unk2C < 0) {
                Quat q = rotationFromAngles(a, 0.0f, 0.0f);
                d = fn_8004EAC4_inline4(q, d);
                ai->fn_80049644(c->mPosition + d);
            } else {
                Quat q = rotationFromAngles(-a, 0.0f, 0.0f);
                d = fn_8004EAC4_inline4(q, d);
                ai->fn_80049644(c->mPosition + d);
            }
        }
        unk14 = 5;
        return 0;
    case 5: {
        int side = unk2C;
        unk2C = -side;
        if (unk30 != 0) {
            unk30--;
            c->unk26C[0]->fn_800E8328(1);
            fn_80059458(ai, fn_8000E4D0_inline(), 0x7C, 4, 0, 1);
        } else {
            if (side >= 1) {
                c->unk26C[1]->fn_800E8328(2);
                fn_80059458(ai, 0, 0x7E, 4, 1, 0);
            } else {
                c->unk26C[1]->fn_800E8328(3);
                fn_80059458(ai, 0, 0x7D, 4, 1, 0);
            }
            if (23.0f < fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition)) {
                unk30 = unkFC;
            }
        }
        unk14++;
        return 3;
    }
    case 6:
        c->fn_8006AEFC(2, 2);
        unk14++;
    case 7:
        if (unk30 != 0) {
            ai->fn_80049D84();
            unk14 = 4;
        } else {
            ai->fn_80047DC0((60 / unkFC) / 2, (4 - unkFC) * 30);
            unk14++;
        }
        return 3;
    case 8:
        if (fn_vecops_inline3(c->mPosition, fn_8000E4D0_inline()->mPosition) < c->unk134->unk12C) {
            lbl_803BFA74 = 1;
            unk14 = 9;
        } else {
            unk14 = 4;
        }
        return 3;
    case 9:
        ai->fn_80044144(270.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 10:
        c->fn_8006AEFC(3, 2);
        if (lbl_803BFA74 != 4) {
            return 3;
        }
        ai->fn_80049D84();
        unk14++;
        return 3;
    case 11:
        lbl_803BFA74 = 5;
        ai->dropOthers();
        fn_800597A8(ai, unk104);
        unk14++;
        return 2;
    case 12:
        fn_80059384(ai);
        unk14++;
        return 2;
    case 13:
        c->fn_8006AEFC(0x2A, 2);
        unk14 = 0x10;
    case 0x10:
        if (lbl_803BFA74 != 6) {
        } else {
            unk14++;
        }
        return 3;
    case 0x11:
        ai->fn_800432F8(c, 0, unk98, 0, "m_trunk", 1, 0xF0);
        unk14++;
        return 2;
    case 0x12:
        c->unk1B8 = 0;
        c->fn_8006AEFC(4, 2);
        unk100 = 180;
        unk14++;
    case 0x13:
        if (c->unk18C == 0x72) {
            unk14 = 0x16;
        }
        if (0 < --unk100) {
        } else {
            unk14 = 0x14;
        }
        return 3;
    case 0x14:
        c->unk1B8 = 1;
        c->fn_8006AEFC(0x37, 4);
        ai->fn_80049D84();
        unk14++;
        return 0;
    case 0x15:
        lbl_803BFA74 = 0;
        unk14 = 4;
        return 0;
    case 0x16: {
        c->unk1B8 = 1;
        if (3 < ++unkFC) {
        dead:
            ai->fn_80046098();
            if (unk104) {
                unk104->fn_v22(1);
            }
            return 0;
        }
        sprintf(unk98, "%s%d", unk34, unkFC);
        if (unk108.get() == 0.0f) {
            unk108.set(1.0f);
        }
        const char* fx;
        if (unkFC == 1) {
            fx = "characters/grove_boss_top/fx/fx_smoke_small";
        } else {
            if (unkFC == 2) {
            fx = "characters/grove_boss_top/fx/fx_smoke_large";
        } else {
            unk14 = 0x14;
            return 3;
        }
        }
        ai->fn_800432F8(c, 0, fx, 0, "m_trunk", 1, 10000);
        unk14 = 0x14;
        return 2;
    }
    }
    return 3;
}

void fn_80057910(Class_80044144* ai, Class_800683D4* c, const char* fx, const char* fx2, const char* bone,
                 const char* bone2, int a, int frames);
void fn_80059840(Class_80044144* ai);

// "grove_boss_treads": drive along their path, chase the player round, and when the top is
// open run at the player
class Class_80056F0C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    char unk18[0x4];
    Vec unk1C;  // where it charges to
    Class_800ECCE8* unk28;  // its path
};

int Class_80056F0C::step()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 221 of 538 instructions
    // differ (ours has 13 fewer), starting before the call to Class_80044144::fn_80047944.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (lbl_803BFA74 == 2) {
        unk14 = 7;
    }
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 1: {
        Struct_8009F438 pt = unk28->fn_v01(0);
        ai->fn_800494D0(unkC->unk28->unk134->unk110, 1.0f, pt.unk0, 0);
        unk14++;
        return 0;
    }
    case 2:
        fn_80059840(ai);
        unk14++;
        return 2;
    case 3:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 4:
        if (lbl_802CACD0.isEmpty() && lbl_802CACDC.isEmpty()) {
            fn_80057910(ai, c, "characters/grove_boss_treads/fx/fx_tread_dust",
                        "characters/grove_boss_treads/fx/fx_tread_dust", "R_tread", "L_tread", 0, 360);
            unk14++;
            return 2;
        }
        unk14++;
    case 5: {
        Vec p = fn_8000E4D0_inline()->mPosition;
        Vec a = p - c->mPosition;
        a[2] = 0.0f;
        const Struct_8009F438& home = unk28->fn_v01(0);
        Vec b = home.unk0 - c->mPosition;
        b[2] = 0.0f;
        fn_vecops_inline2(a, 20.0f);
        fn_vecops_inline2(b, 20.0f);
        SweepHit hit;
        if (fn_80047740(c->mPosition, 0.01f, p, &hit)) {
            ai->fn_80049FC4(3.0f, 2.0f, c->mPosition + b, 1);
        } else {
            ai->fn_80049FC4(3.0f, 2.0f, c->mPosition + a, 1);
        }
        unk14++;
        return 3;
    }
    case 6:
        ai->fn_80044144(0.0f, 0.0f, 1);
        lbl_802CACD0.stop(0);
        lbl_802CACDC.stop(0);
        unk14 = 4;
        return 0;
    case 7:
        ai->fn_80044144(270.0f, 0.0f, 0);
        unk14++;
        lbl_803BFA74 = 3;
        return 2;
    case 8:
        lbl_803BFA74 = 4;
        unk14 = 9;
        return 3;
    case 9:
        if (lbl_803BFA74 == 5) {
            ai->dropOthers();
            fn_80059840(ai);
            unk14++;
            return 2;
        }
        return 3;
    case 10: {
        unk1C = fn_8000E4D0_inline()->mPosition - c->mPosition;
        unk1C.mZ = 0.0f;
        fn_vecops_inline2(unk1C, 200.0f);
        if (fastSqrt(unk1C.lengthSquared()) < 5.0f) {
            Vec w = c->localToWorld(Vec(0.0f, 200.0f, 0.0f));
            unk1C = w - c->mPosition;
            unk1C.mZ = 0.0f;
        }
        ai->fn_8004A098(20.0f, 1.0f, c->mPosition + unk1C, 1);
        unk14++;
        return 2;
    }
    case 11: {
        fn_vecops_inline2(unk1C, 2.0f);
        SweepHit hit;
        Vec to = unk1C + c->mPosition;
        if (!(!fn_800476E4(c, c->getRadius(), c->mPosition, to, &hit, 0x10))) {
            if (hit.mThing->asCritter()) {
                return 3;
            }
            unk14++;
            lbl_803BFA74 = 6;
            return 0;
        }
        return 3;
    }
    case 12:
        ai->dropOthers();
        if (lbl_803BFA74 != 0) {
            return 3;
        }
        unk14 = 2;
        break;
    }
    return 3;
}

void fn_800596F8(Class_80044144* ai, const char* arg)
{
    Class_80056F0C* t = new Class_80056F0C;
    t->unk14 = 0;
    t->unk28 = fn_800ECCE8(arg);
    ai->fn_8004E558(t);
    ai->unk28->setFlags(ai->unk28->mFlags | 0x1000);
}

// The grove boss's top rides on its treads
class Class_80057774 : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    char unk18[0x4];
    Class_800683D4* unk1C;  // the treads
};

int Class_80057774::step()
{
    Class_800683D4* t = unk1C;
    Class_800683D4* c = unkC->unk28;
    if (t) {
        Class_800F0F28* a = t->unk138;
        int anim = t->unk190;
        Vec top = t->localToWorld(a->fn_800F0F28(a->fn_800F4F54(), "m_top", anim));
        c->fn_8006B21C(0.0f, top, 0, top, c->getRotation());
        return 3;
    }
    return 1;
}

void fn_800597A8(Class_80044144* ai, Class_800683D4* treads)
{
    Class_80057774* t = new Class_80057774;
    t->unk14 = 0;
    t->unk1C = treads;
    ai->fn_8004E558(t);
}

// The treads wait for the top to call them over, then drive the boss path
class Class_8005784C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
};

int Class_8005784C::step()
{
    Class_80044144* ai = unkC;
    if (unk14 == 1) {
        ai->dropOthers();
        fn_800596F8(ai, "bosspath");
        lbl_803BFA74 = 2;
        unk14 = 0;
        return 3;
    }
    if (lbl_803BFA74 == 1) {
        unk14 = 1;
    }
    return 3;
}

void fn_80059840(Class_80044144* ai)
{
    Class_8005784C* t = new Class_8005784C;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// Plays the treads' dust on both treads for some frames
class Class_80057B9C : public Class_8000E4D0 {
public:
    virtual int step();

    int unk14;
    const char* unk18;  // the first effect's bone
    const char* unk1C;  // the second's
    int unk20;
    int unk24;  // frames left
    int unk28;  // its health when it started
};

void fn_80057910(Class_80044144* ai, Class_800683D4* c, const char* fx, const char* fx2, const char* bone,
                 const char* bone2, int a, int frames)
{
    // NON-MATCHING: 26 of 163 instructions differ (ours has 1 fewer), starting before the call to
    // EffectHandle::isEmpty.
    if (lbl_802CACD0.isEmpty() && lbl_802CACDC.isEmpty()) {
        Class_80057B9C* t = new Class_80057B9C;
        t->unk14 = 0;
        Mat m;
        PSMTX44Identity(m.mValues);
        t->unk18 = bone;
        t->unk1C = bone2;
        if (fx) {
            CellList cells(getThingCell(c));
            lbl_802CACD0.fn_800FE2E8(fx, &cells, 4, static_cast<EffectHost*>(c), &m, -1);
        }
        if (fx2) {
            CellList cells(getThingCell(c));
            lbl_802CACDC.fn_800FE2E8(fx2, &cells, 4, static_cast<EffectHost*>(c), &m, -1);
        }
        t->unk20 = a;
        t->unk24 = frames;
        t->unk28 = c->unk22C;
        ai->fn_8004E558(t);
    }
}

int Class_80057B9C::step()
{
    Class_800683D4* c = unkC->unk28;
    Mat m;
    char unused[0x60];  // the original's frame has 0x60 bytes of locals after m that no instruction uses
    c->fn_8006ADEC(m);
    if (unk14 == 0) {
        if (unk1C) {
            lbl_802CACDC.setParentBone(unk1C);
        }
        if (unk18) {
            lbl_802CACD0.setParentBone(unk18);
        }
    }
    if (--unk24 < 0 || (c->mFlags & 4)) {
        unk14 = 2;
    }
    if (unk14 == 2) {
        lbl_802CACD0.stop(0);
        lbl_802CACDC.stop(0);
        return 1;
    }
    return 3;
}

void fn_8005F310(Class_80044144* ai, const char* arg);  // the villagers' factory (jackmain/unk_8005AC14.cpp)

JACK_BEHAVIOUR("kamidefault", fn_80058254);
JACK_BEHAVIOUR("kami_ranged", fn_80058314);
JACK_BEHAVIOUR("fish_kami", fn_80058AFC);
JACK_BEHAVIOUR("fish_kami_new", fn_80058AFC);
JACK_BEHAVIOUR("fish_kami_message", fn_80052344);
JACK_BEHAVIOUR("leaf_kami", fn_800584E4);
JACK_BEHAVIOUR("wood_kami", fn_800585AC);
JACK_BEHAVIOUR("wood_kami_new", fn_800585AC);
JACK_BEHAVIOUR("wood_kami_sniper", fn_80058884);
JACK_BEHAVIOUR("wood_kami_new_message", fn_80051EE0);
JACK_BEHAVIOUR("wood_kami_message", fn_80051EE0);
JACK_BEHAVIOUR("fish_kami_lt", fn_80058AFC);
JACK_BEHAVIOUR("leaf_kami_lt", fn_800584E4);
JACK_BEHAVIOUR("wood_kami_lt", fn_800585AC);
JACK_BEHAVIOUR("kami_jump", fn_80058414);
JACK_BEHAVIOUR("kami_2", fn_8004EAC4);
JACK_BEHAVIOUR("wood_kami_new_lt", fn_8004EAC4);
JACK_BEHAVIOUR("termite_flamethrower", fn_80059204);
JACK_BEHAVIOUR("termite_flying", fn_800592C4);
JACK_BEHAVIOUR("termite_flamethrower_message", fn_80054FE8);
JACK_BEHAVIOUR("grove_boss", fn_80056204);
JACK_BEHAVIOUR("grove_boss_treads", fn_800596F8);
JACK_BEHAVIOUR("grove_boss_ouch", fn_80059638);
JACK_BEHAVIOUR("grove_boss_ouch_message", fn_80059554);
JACK_BEHAVIOUR("tree_gnome", fn_8005F310);

EffectHandle lbl_802CACD0;
EffectHandle lbl_802CACDC;

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource

inline void* fn_8000E4A4(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

#include "elem/unk_static88.h"
