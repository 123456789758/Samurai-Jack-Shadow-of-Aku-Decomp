#line 2 "c:/ad/jack/src/jackmain/unk_8004EAC4.cpp"
// The grove's enemies: the kami (fish, leaf and wood, plain and ranged), the termites (flying and
// with a flamethrower), the tree gnome and the grove boss (its top and its treads): behaviour
// tasks of the AI controller, their factories and message handlers. All names are placeholders
// (see CLAUDE.md).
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
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_8006EC50.h"
#include "jackmain/unk_8000E4D0.h"
#include "elem/unk_atof.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_8013EA5C;
int fn_801941FC(int lo, int hi);             // random in [lo, hi)
unsigned long fn_801941C0(unsigned long n);  // random in [0, n)
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
void* fn_8000E418(const char* name, Class_8013EA5C* a);  // a 'node' resource
inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource
int fn_800D435C(Struct_800683D4_Params* p);  // its damage (jackmain/species.cpp)
void fn_801952B0(Mat& m, const Vec& t);      // translation
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
extern void* g_pMissionTracker;  // the mission tracker
extern Mat lbl_8038AE7C;    // the identity
extern "C" void PSMTX44Identity(float m[4][4]);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// An attachment point (elem/mud/unk_80107F98.cpp)
class Class_801089B0 {
public:
    Vec fn_801084EC(const char* bone);  // a bone's position
};

struct Struct_800C1388_At;  // a point and its cell (jackmain/unk_800C1388.h)

// A character's gun (jackmain/unk_800E8328.cpp)
struct Struct_800E8328_Params {
    char unk0[0x30];
    float unk30;  // the projectiles' speed
    char unk34[0x14];
    int unk48;    // frames between shots
};

class Class_800E8328 : public Class_80191558 {
public:
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();  // fires

    void fn_800E88F0();  // winds up
    void fn_800E8BBC(const Struct_800C1388_At* at);  // fires from a point
    void fn_800E8328(int barrel);

    Struct_800E8328_Params* unk18;
    char unk1C[0x8];
    Class_801089B0* unk24;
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
    virtual int fn_801849B8();

    Class_800ECCE8* unk14;  // the path
    Class_801053E8 unk18;
    int unk1C;  // the point it goes to
    int unk20;  // which way, 1 or -1
    int unk24;
    char unk28[0xC];  // the size is 0x34 (new in the original)
};

void fn_8004EAC4(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
    Class_8004EC18* t = new Class_8004EC18;
    Class_8008D2AC<0x104> name(arg);
    char* sp = strchr(name.unk0, ' ');
    Class_8008D2AC<0x104> rest(sp);
    Class_8008D2AC<0x104> var;
    if (strlen(rest.unk0) != 0) {
        fn_80191BC0(var.unk0, rest.unk0 + 1, 0x104);
    }
    t->unk24 = 0;
    t->unk1C = 0;
    (*(name.unk0 + strlen(name.unk0) - strlen(rest.unk0))) = 0;
    Class_800ECCE8* path;
    if (strlen(name.unk0) != 0) {
        path = fn_800ECCE8(name.unk0);
    }
    t->unk20 = 1;
    ai->unk28->unk23C = 0;
    t->unk14 = path;
    t->unk18.fn_80105488(var.unk0, 0.0f);
    ai->fn_8004E558(t);
}

int Class_8004EC18::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (unk18.fn_80105530() != 0.0f && c->unk23C == 0) {
        c->unk23C = 1;
        unk24 = 3;
    } else {
        if (unk18.fn_80105530() == 0.0f && c->unk23C == 1 && unk24 != 6 && unk24 != 8) {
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
        Vec f = c->fn_8014A354().fn_8018EF1C();
        Vec d = p->unk7C - c->unk7C;
        if (0.0f > fn_vecops_inline(f, d)) {
            if (unk20 >= 1) {
                unk1C--;
            } else {
                unk1C++;
            }
        } else {
            unsigned int n = unk14->fn_v00();
            unsigned int i = unk1C;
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
        Vec d = p->unk7C - c->unk7C;
        Quat q = fn_8003F3B0(unkC->unk28->unk134->unk120, c->fn_8014A354(), d, &done);
        c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
        if (done) {
            c->fn_8006AEFC(0x2A, 2);
            unk24 = 5;
        }
        return 3;
    }
    case 5: {
        Vec pt = path->fn_v01(unk1C).unk0;
        Vec d = pt - c->fn_8014A8DC(Vec(0.0f, 0.0f, 0.0f));
        float l = fn_80194800_inline6(d.fn_80194800_inline2());
        float far = (c->unk7C - pt).fn_80194800_inline2();
        if ((pt - p->unk7C).fn_80194800_inline2() < far && far > (c->unk7C - p->unk7C).fn_80194800_inline2()) {
            d = p->unk7C - c->unk7C;
            l = d.fn_80194800_inline2();
        }
        if (l > 0.5f) {
            ai->Class_8006BB78::unk0 = d;
            Vec flat(d.unk0, d.unk4, 0.0f);
            int turned;
            Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), flat, &turned);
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
        if (fn_vecops_inline3(c->unk7C, p->unk7C) < c->unk134->unk12C) {
            c->fn_8006AEFC(0x84, 4);
            int damage = fn_800D435C(c->unk134);
            p->fn_8014A464(&Struct_80006514_Msg(c, c->fn_8014A2F0(), 0.8f, damage, -1, 0));
            Vec v = (p->unk7C - c->unk7C).fn_80194800_inline3();
            v = v * 10.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(600.0f));
            p->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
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
        ai->fn_80047CFC(fn_801941FC(1, 2) * 60, 0);
        return 3;
    }
    return 3;
}

// The kami's fight: waits for the player, faces it, fights in melee
class Class_8004F6D8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
    int unk1C;
};

int Class_8004F6D8::fn_801849B8()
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
    // NON-MATCHING: first draft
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
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
    float unk1C;
};

int Class_8004F7D0::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_800478DC(0x39);
        unk14++;
        return 3;
    case 1:
        ai->fn_80047E8C(unk18);
        break;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        break;
    case 3:
        ai->unk28->fn_8006AEFC(0x38, 4);
        unk14++;
        return 3;
    case 4:
        ai->fn_80049D84();
        break;
    case 5:
        ai->fn_80048258(unk1C, unk18);
        unk14++;
        return 2;
    case 6:
        ai->fn_80047FE4(unk18 + 5.0f);
        break;
    case 7:
        ai->unk84.fn_801847B0();
        ai->fn_80047944();
        break;
    default:
        return 3;
    case 8:
        ai->fn_80047E8C(unk18);
        unk14 = 5;
        return 0;
    }
    unk14++;
    return 0;
}

void fn_80058314(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
    Class_8004F7D0* t = new Class_8004F7D0;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
        const char* sp = strchr(arg, ' ');
        char buf[264];
        unsigned long n = 0x104;
        if ((unsigned long)(sp + 1 - arg) < 0x104) {
            n = sp + 1 - arg;
        }
        fn_80191BC0(buf, arg, n);
        t->unk1C = atof(sp + 1);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// A kami that climbs out of a tree, then guards
class Class_8004F940 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
    float unk1C;
};

int Class_8004F940::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        break;
    case 1:
        ai->fn_80047E8C(unk18);
        break;
    case 2:
        c->fn_8006AEFC(0x9E, 4);
        unk14++;
        return 3;
    case 3:
        ai->fn_80049D84();
        break;
    case 4: {
        Vec l(0.0f, c->unk144 * 2.05, c->unk144 * -8.0f);
        c->fn_800683D4(0.0f, c->fn_8014A8DC(l), c->fn_8014A354());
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
        break;
    case 8:
        ai->unk84.fn_801847B0();
        ai->fn_80047944();
        break;
    default:
        return 1;
    case 9:
        ai->fn_80047E8C(unk18);
        unk14 = 5;
        return 0;
    }
    unk14++;
    return 0;
}

void fn_80058414(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
    Class_8004F940* t = new Class_8004F940;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
        const char* sp = strchr(arg, ' ');
        char buf[264];
        unsigned long n = 0x104;
        if ((unsigned long)(sp + 1 - arg) < 0x104) {
            n = sp + 1 - arg;
        }
        fn_80191BC0(buf, arg, n);
        t->unk1C = atof(sp + 1);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

void fn_800584E4(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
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

// A kami's fist hit something: hurts the player (or knocks it down, at that stage of the fight)
void fn_8004FB50(Class_800683D4* c, int a, Struct_80149624_Hit* h)
{
    // NON-MATCHING: first draft
    Vec pos = c->unk288->fn_80087250(a).unk0;
    if (h->unk3C->fn_8014A2D8() == (int)fn_8000E4D0_inline()) {
        int damage = fn_800D435C(c->unk134);
        if (c->unk23C == 3) {
            if (fn_8004EAC4_inline() == 2) {
                Struct_8000E4D0_Msg m(0x2A, c);
                fn_8000E4D0_inline()->fn_8014A464(&m);
            } else {
                fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, h->unk0, 0.0f, damage, -1, 0));
            }
        } else {
            fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, h->unk0, 0.0f, damage, -1, 0));
        }
    }
}

void fn_80058718(Class_80044144* ai);
void fn_80058964(Class_80044144* ai);
void fn_8005866C(Class_80044144* ai);

// A wood kami: waits for the player, faces it, then punches, grabs or dodges
class Class_8004FD10 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
};

int Class_8004FD10::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (c->unk288 == 0) {
        Class_80086B44* w = new Class_80086B44(ai->unk28, fn_8004FB50);
        w->unk2A8[9] = "m_fist";
        w->unk2A8[3] = "R_elbow";
        w->unk2A8[2] = "L_elbow";
        w->unk2A8[1] = "R_hand";
        w->unk2A8[0] = "L_hand";
        c->unk288 = w;
    }
    ai->fn_80005318(c->fn_8014A354());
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
        int r = fn_801941C0(15);
        if (r == 1) {
            fn_80058718(ai);
        } else if (r == 2) {
            fn_80058964(ai);
        } else if (fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C) > 3.0f) {
            ai->fn_80048488(2.0f, 0.0f, 0x1E, 0x2A, 1);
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
    // NON-MATCHING: first draft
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
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how long it has rested
};

int Class_80050950::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        int done = 0;
        Quat q;
        q = ai->fn_80044144_inline(c->fn_8014A354(), p->unk7C - c->unk7C, &done);
        Quat turn;
        Vec mv;
        c->unk138->fn_800F109C(lbl_803C020C->scheduler->unk18, &mv, &turn, 0);
        Vec v = mv * 60.0f;
        turn *= q;
        Mat m;
        turn.fn_8018DC18(m);
        fn_80195C18(m, v, v);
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
        unk18 += ai->Class_80191558::unk8->unk18;
        if (unk18 > 0.5f) {
            return 1;
        }
        ai->fn_80005318(c->fn_8014A354());
        return 3;
    case 3:
        return 1;
    }
    return 3;
}

void fn_8005866C(Class_80044144* ai)
{
    // NON-MATCHING: first draft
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
    virtual int fn_801849B8();

    int unk14;
    Class_80193504 unk18;  // since it started
    float unk20;           // how long it tries
    Class_801991F8 unk24;  // its drift
};

int Class_80050BBC::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    Vec unused;  // never used: the original's frame has 16 bytes here
    Vec zero(0.0f, 0.0f, 0.0f);
    if (c->unk23C == 1) {
        return 1;
    }
    if (unk14 != 1) {
        ai->fn_80006310(c->fn_8014A354(), zero, 1, 0);
    }
    switch (unk14) {
    case 0:
        if (!ai->fn_800063C4()) {
            break;
        }
        c->fn_800696B0();
        c->fn_8006AEFC(0x86, 2);
        unk14 = 1;
        unk18.fn_80193504_inline();
        unk24.fn_80199134_inline2(fn_801941FC(-1, 1), fn_801941FC(-1, 1));
        break;
    case 1: {
        if (unk18.fn_80193504() > unk20) {
            c->fn_8006BC44();
            ai->fn_80006428(0x95, 4);
            ai->unk28->unk23C = 3;
            unk14 = 3;
            break;
        }
        unk24.unk0 += fn_801941FC(-40, 40) / 80.0f;
        unk24.unk4 += fn_801941FC(-40, 40) / 80.0f;
        Vec d = p->unk7C - c->unk7C;
        fn_vecops_inline2(d, 1.0f);
        zero = ai->Class_8006BB78::unk0;
        zero = zero + d;
        zero.unk0 += unk24.unk0 * ai->fn_80191558_inline5()->unk18;
        zero.unk4 += unk24.unk4 * ai->fn_80191558_inline5()->unk18;
        ai->Class_8006BB78::unk0 = zero;
        ai->fn_80006310(c->fn_8014A354(), zero, 1, 0);
    }
    case 2:
        if (c->unk288 && c->unk288->fn_80086D70(-1, 0) && fn_8004EAC4_inline() < 2 && 0 <= fn_8004EAC4_inline()) {
            if (c->unk288->fn_80087A4C(-1, p)) {
                Vec d = p->unk7C - c->unk7C;
                int done;
                Quat q = fn_8003F4E4(760.0f, c->fn_8014A354(), d, &done);
                c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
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
    // NON-MATCHING: first draft
    Class_80050BBC* t = new Class_80050BBC;
    t->unk14 = 0;
    ai->fn_80006428(0x98, 4);
    ai->unk28->unk288->fn_800871B4(-1);
    t->unk20 = fn_801941FC(2, 5) * 0.5f;
    ai->fn_8004E558(t);
}

Class_80050BBC::~Class_80050BBC()
{
    // NON-MATCHING: first draft
    unkC->unk28->fn_8006BC44();
}

// A ranged kami: comes near the player, finds a clear shot (moving if it must) and lobs at it
class Class_8005117C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
};

int Class_8005117C::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (fn_vecops_inline3(Vec(p->unk7C), c->unk7C) > unk18 + 15.0f) {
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
        ai->fn_80049644(Vec(p->unk7C));
        unk14 = 3;
        return 0;
    case 3: {
        Struct_80149624_Hit hit;
        if (!fn_80047740(0.05f, c->unk7C, p->unk7C, &hit)) {
            c->fn_8006AEFC(0x7B, 4);
            ai->fn_80049870(0);
            unk14 = 5;
            return 0;
        }
        Vec pos = c->unk7C;
        int found = 0;
        for (unsigned int i = 0; i < 3; i++) {
            float a = fn_801941C0(360) * 0.017453292f;
            Vec d(cosf(a), sinf((float)(fn_801941C0(360) * 0.017453292f)), 0.0f);
            fn_vecops_inline2(d, 0.5f);
            pos = c->unk7C;
            pos = pos + d;
            Struct_80149624_Hit h;
            Vec down(pos.unk0, pos.unk4, pos.unk8 - 2.0f);
            if (fn_80047740(0.01f, pos, down, &h)) {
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
        Vec t = p->unk7C;
        Vec m = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
        Vec v((t.unk0 - m.unk0) + fn_801941FC(-100, 100) / 70.0f, (t.unk4 - m.unk4) + fn_801941FC(-100, 100) / 70.0f,
              (t.unk8 - m.unk8) + 25.0f + fn_801941FC(-100, 100) / 90.0f);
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
        ai->fn_80047CFC(fn_801941FC(3, 5) * 60, 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

void fn_80058884(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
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
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how long it stays down
    Vec unk1C;    // where it comes up
    Class_800FE1A0 unk28;
};

int Class_80051768::fn_801849B8()
{
    // NON-MATCHING: first draft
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
            float a = fn_801941C0(360) * 0.017453292f;
            Vec d(cosf(a), sinf(fn_801941C0(360) * 0.017453292f), 0.0f);
            fn_vecops_inline2(d, (float)i);
            unk1C = p->unk7C;
            unk1C = unk1C + d;
            unk1C.unk8 += 0.5f;
            Struct_80149624_Hit hit;
            Vec down(unk1C.unk0, unk1C.unk4, unk1C.unk8 - 2.5f);
            if (fn_80047740(0.5f, unk1C, down, &hit)) {
                found = 1;
                break;
            }
        } while (i <= 2);
        if (!found) {
            return 1;
        }
        c->fn_8006AEFC(0x3A, 4);
        Mat m;
        PSMTX44Identity(m.unk0);
        char name[264];
        name[0] = 0;
        fn_8004E8B8(name, "characters/%s/fx/fx_birth", ai->unk28->unk134->unk50);
        {
            Struct_800FB90C id = fn_8014A850(c);
            Class_80107BB0_Vec4 cells;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            unk28.fn_800FE2E8(name, &cells, 1, static_cast<Class_800FDA70*>(c), &m, -1);
        }
        unk14 = 1;
        return 3;
    }
    case 1:
        if (ai->fn_800063C4()) {
            c->unk224 = 0.0f;
            c->fn_8014A8FC(c->unk88 | 0x1000);
            c->fn_8006AD64(0.0f);
            int frames = (int)(unk18 * 60.0f);
            unk14 = 2;
            ai->fn_80047CFC(frames, 0);
            return 0;
        }
        ai->fn_80005318(c->fn_8014A354());
        return 3;
    case 2: {
        int done;
        Vec d = p->unk7C - unk1C;
        q = fn_8003F4E4(360.0f, c->fn_8014A354(), d, &done);
        c->fn_8006AD64(c->unk134->unk100);
        c->fn_800683D4(ai->Class_80191558::unk8->unk18, unk1C, q);
        c->fn_8014A8FC(c->unk88 & ~0x1000);
        c->unk224 = 1.0f;
        c->fn_8006AEFC(0x38, 4);
        Mat m;
        PSMTX44Identity(m.unk0);
        char name[264];
        name[0] = 0;
        fn_8004E8B8(name, "characters/%s/fx/fx_birth", ai->unk28->unk134->unk50);
        {
            Struct_800FB90C id = fn_8014A850(c);
            Class_80107BB0_Vec4 cells;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            unk28.fn_800FE2E8(name, &cells, 1, static_cast<Class_800FDA70*>(c), &m, -1);
        }
        unk14 = 3;
        c->unk23C = 0;
        return 3;
    }
    case 3: {
        if (ai->fn_800063C4()) {
            return 1;
        }
        Vec t(p->unk7C.unk0, p->unk7C.unk4, unk1C.unk8);
        int done;
        q = fn_8003F4E4(360.0f, c->fn_8014A354(), t - unk1C, &done);
        ai->fn_80006310(q, Vec(0.0f, 0.0f, 20.0f), 1, 0);
        return 3;
    }
    }
    return 3;
}

void fn_80058964(Class_80044144* ai)
{
    // NON-MATCHING: first draft
    Class_80051768* t = new Class_80051768;
    t->unk14 = 0;
    ai->unk28->unk23C = 4;
    t->unk18 = fn_801941FC(1, 3) * 0.5f;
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
    // NON-MATCHING: first draft
    Class_800683D4* c = ai->unk28;
    float d = fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C);
    switch (msg[0]) {
    case 0x1D:
        if (msg[2] && d < 4.0f && c->unk23C != 4 && fn_801941C0(10) == 1) {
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
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
    int unk1C;    // the last attack
};

int Class_80052164::fn_801849B8()
{
    // NON-MATCHING: first draft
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
        float d = fn_vecops_inline3(p->unk7C, c->unk7C);
        if (2.0f > d && d > 1.0f) {
            if (unk1C != 2) {
                unk14 = 2;
                return 3;
            }
            if (fn_801941C0(4) != 1) {
                unk14 = 7;
                return 3;
            }
        } else {
            if (d <= 2.0f || unk1C != 2) {
                unk14 = 2;
                return 3;
            }
            if (fn_801941C0(4) != 1) {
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
    // NON-MATCHING: first draft
    Class_80052164* t = new Class_80052164;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->unk28->unk224 = 0.0f;
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x1000);
    ai->unk28->fn_8006AEFC(1, 2);
    ai->fn_8004E558(t);
}

void fn_80058BEC(Class_80044144* ai);

// The leaf kami's messages: a hit makes it sink and come up somewhere else
void fn_80052344(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: first draft
    Class_800683D4* c = ai->unk28;
    if (msg[0] == 3) {
        const Struct_80006514_Msg* hit = (const Struct_80006514_Msg*)msg;
        if (c->unk23C == 1) {
            c->fn_8006B58C((int)c->fn_800685B8((float)hit->unk18, hit->unk1C));
            if (0 < c->unk22C) {
                c->unk254 = 10;
                return;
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
            if (0 < c->unk22C) {
                c->unk23C = 1;
                fn_80058BEC(ai);
                return;
            }
        }
        ai->fn_80046098();
    } else if (msg[0] == 0x28) {
        c->fn_8006B444(*(const float*)&msg[2]);
        fn_8004A290(ai, (Class_800683D4*)msg[3]);
    }
}

// Reels from a hit, then sinks
class Class_80058C4C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

void fn_80058BEC(Class_80044144* ai)
{
    Class_80058C4C* t = new Class_80058C4C;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

void fn_80058DA0(Class_80044144* ai);

int Class_80058C4C::fn_801849B8()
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
    virtual int fn_801849B8();

    int unk14;
};

int Class_800524C0::fn_801849B8()
{
    // NON-MATCHING: first draft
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
        Vec d(p->unk7C.unk0 - c->unk7C.unk0, p->unk7C.unk4 - c->unk7C.unk4, 0.0f);
        int done = 0;
        q = fn_8003F3B0(360.0f, c->fn_8014A354(), d, &done);
        c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
        if (done) {
            c->fn_8006AD64(c->unk134->unk100);
            c->unk224 = 1.0f;
            c->fn_8014A8FC(c->unk88 & ~0x1000);
            ai->fn_80005318(c->fn_8014A354());
            c->fn_8006AEFC(0x38, 4);
            Struct_80149624_Hit hit;
            if (fn_80149624(0.0f, 0.2f, 0.5f, (Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C + Vec(0.0f, 0.0f, 1.0f),
                            c->unk7C - Vec(0.0f, 0.0f, 2.0f), 0x100, &hit)) {
                Mat m;
                fn_801952B0(m, hit.unk0);
                Class_800FE1A0 fx;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_birth", (const char*)c->unk134);
                {
                    Struct_800FB90C id = fn_8014A850(c);
                    Class_80107BB0_Vec4 cells;
                    if (id.fn_800FB868_inline()) {
                        cells.fn_80107BB0_inline2(id);
                    }
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                Struct_800FB90C id2 = fn_8014A850(c);
                Class_80107BB0_Vec4 cells2;
                if (id2.fn_800FB868_inline()) {
                    cells2.fn_80107BB0_inline2(id2);
                }
                fx.fn_800FE4A0(cells2);
                unk14 = 1;
            }
        }
        break;
    }
    case 1:
        if (ai->fn_800063C4()) {
            return 1;
        }
        ai->fn_80005318(c->fn_8014A354());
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
    virtual int fn_801849B8();

    int unk14;
};

int Class_80052950::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_800683D4* c = unkC->unk28;
    Mat unused;  // never used: the original's frame has 64 bytes here
    switch (unk14) {
    case 0: {
        Struct_80149624_Hit hit;
        if (fn_80149624(0.0f, 0.2f, 0.5f, (Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C + Vec(0.0f, 0.0f, 1.0f),
                        c->unk7C - Vec(0.0f, 0.0f, 2.0f), 0x100, &hit)) {
            Mat m;
            fn_801952B0(m, hit.unk0);
            Class_800FE1A0 fx;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_birth", (const char*)c->unk134);
            {
                Struct_800FB90C id = fn_8014A850(c);
                Class_80107BB0_Vec4 cells;
                if (id.fn_800FB868_inline()) {
                    cells.fn_80107BB0_inline2(id);
                }
                fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
            }
            Struct_800FB90C id2 = fn_8014A850(c);
            Class_80107BB0_Vec4 cells2;
            if (id2.fn_800FB868_inline()) {
                cells2.fn_80107BB0_inline2(id2);
            }
            fx.fn_800FE4A0(cells2);
        }
        c->fn_8006AEFC(0x3A, 4);
        c->fn_8014A8FC(c->unk88 | 0x1000);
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
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // the player stands on something
    Struct_80149624_Hit unk1C;
    Struct_80149624_Hit unk68;
};

int Class_80052CB8::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        Struct_80149624_Hit hit;
        Vec down = c->unk7C - Vec(0.0f, 0.0f, 1.0f);
        if (fn_800476E4(ai->unk28->unk134->unkF4, c, c->unk7C, down, &hit, 0x10) && hit.unk3C->fn_8014A2D8()) {
            return 1;
        }
        fn_80058D10(ai);
        unk14 = 1;
        return 0;
    }
    case 1: {
        Vec from = p->unk7C + Vec(0.0f, 0.0f, 1.0f);
        Vec to = p->unk7C - Vec(0.0f, 0.0f, 2.0f);
        if (!fn_80149624(0.0f, 0.05f, 0.5f, (Class_8017D3F8*)lbl_803C020C->things, p, from, to, 0x100, &unk68)) {
            unk14 = 6;
            return 3;
        }
        unk18 = 1;
        if (fabsf(c->unk7C.unk8 - p->unk7C.unk8) <= 3.0f) {
            Struct_80149624_Hit hit;
            if (!fn_800476E4(0.01f, c, c->unk7C, p->unk7C, &hit, 0x10) || hit.unk3C == p) {
                c->fn_8006AEFC(0x7C, 4);
                if (c->unk134->unk1F8[0]) {
                    c->unk26C[0]->fn_800E88F0();
                }
                fn_80149624(0.0f, 0.05f, 0.1f, (Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C, c->unk7C - Vec(0.0f, 0.0f, 1.5f), 0x100, &unk1C);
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
            Vec d = p->unk7C - c->unk7C;
            d.unk8 = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->fn_8014A354(), d, &done);
            c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
            return 3;
        }
        unk14 = 3;
        return 3;
    }
    case 3: {
        Vec m = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
        if (unk18) {
            Vec d = p->unk7C - m;
            fn_vecops_inline2(d, c->unk26C[0]->unk18->unk30);
            d.unk8 = 0.0f;
            c->unk26C[0]->unk30 = Vec(d);
            m.unk8 = unk1C.unk0.unk8;
            if (fabs(unk1C.unk0.unk8) < 7.26294) {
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
        Struct_80149624_Hit hit;
        if (!(!fn_800476E4(0.01f, c, c->unk7C, p->unk7C, &hit, 0x10) || hit.unk3C == p)) {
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
            Vec d = p->unk7C - c->unk7C;
            d.unk8 = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->fn_8014A354(), d, &done);
            c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
            return 3;
        }
        Vec m = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
        Vec d = p->unk7C - m;
        fn_vecops_inline2(d, c->unk26C[0]->unk18->unk30);
        d.unk8 = 0.0f;
        c->unk26C[0]->unk30 = Vec(d);
        m.unk8 = unk1C.unk0.unk8;
        if (fabs(unk1C.unk0.unk8) < 7.26294) {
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
            ai->fn_80047CFC(fn_801941FC(0x1E, 0x3C), 0);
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
    virtual int fn_801849B8();

    int unk14;
    Class_80193504 unk18;  // since the last ripple
};

int Class_80053604::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    Vec unused;  // never used: the original's frame has 16 bytes here
    if (c->unk23C == 1) {
        return 1;
    }
    switch (unk14) {
    case 0: {
        Struct_80149624_Hit hit;
        Vec down = c->unk7C - Vec(0.0f, 0.0f, 1.0f);
        if (fn_800476E4(ai->unk28->unk134->unkF4, c, c->unk7C, down, &hit, 0x10) && hit.unk3C->fn_8014A2D8()) {
            Vec d = hit.unk0 - hit.unk3C->unk7C;
            fn_vecops_inline2(d, ai->unk28->unk134->unkF4);
            c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C + d, c->fn_8014A354());
        }
        fn_80058D10(ai);
        unk14 = 1;
        return 0;
    }
    case 1:
        unk18.fn_80193504_inline();
        c->fn_8006AEFC(0x85, 4);
        unk14 = 3;
        return 3;
    case 3: {
        int done = 0;
        Vec d(p->unk7C.unk0 - c->unk7C.unk0, p->unk7C.unk4 - c->unk7C.unk4, 0.0f);
        Quat q = ai->fn_80044144_inline2(c->fn_8014A354(), d, &done);
        c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
        if (fn_80042154(ai)) {
            int damage = fn_800D435C(c->unk134);
            p->fn_8014A464(&Struct_80006514_Msg(c, c->fn_8014A2F0(), 0.0f, damage, -1, 0));
        }
        if (ai->fn_800063C4()) {
            unk14 = 5;
            fn_80058DA0(ai);
            return 0;
        }
        if (fn_vecops_inline3(p->unk7C, c->unk7C) < 7.0f) {
            Struct_80149624_Hit hit;
            Vec from = c->unk7C + Vec(0.0f, 0.0f, 1.0f);
            if (fn_80149624(0.0f, 0.05f, 0.5f, (Class_8017D3F8*)lbl_803C020C->things, c, from, c->unk7C - Vec(0.0f, 0.0f, 2.0f), 0x100, &hit) &&
                unk18.fn_80193504() > fn_801941C0(15) / 20.0f + 0.5f) {
                unk18.fn_80193504_inline();
                Mat m;
                fn_801952B0(m, hit.unk0);
                Class_800FE1A0 fx;
                {
                    Struct_800FB90C id = fn_8014A850(c);
                    Class_80107BB0_Vec4 cells;
                    if (id.fn_800FB868_inline()) {
                        cells.fn_80107BB0_inline2(id);
                    }
                    fx.fn_800FE2E8("fx/fx_ripple", &cells, 0, 0, &m, -1);
                }
                fx.fn_800FE3B8(0);
                Struct_800FB90C id2 = fn_8014A850(c);
                Class_80107BB0_Vec4 cells2;
                if (id2.fn_800FB868_inline()) {
                    cells2.fn_80107BB0_inline2(id2);
                }
                fx.fn_800FE4A0(cells2);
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
    virtual int fn_801849B8();

    int unk14;
    Class_80193504 unk18;  // since the last bubbles
    Class_80193504 unk20;  // since it started
    float unk28;           // how long it swims
    Class_801991F8 unk2C;  // its drift
    int unk34;             // towards the player (or away)
    Class_800FE1A0 unk38;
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

int Class_80053DBC::fn_801849B8()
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
        unk20.fn_80193504_inline();
        unk18.fn_80193504_inline();
        unk2C.fn_80199134_inline2(fn_801941FC(-1, 1) * 0.5f, fn_801941FC(-1, 1) * 0.5f);
        break;
    case 1: {
        if (unk20.fn_80193504() > unk28) {
            return 1;
        }
        unk2C.unk0 += fn_801941FC(-15, 15) / 30.0f;
        unk2C.unk4 += fn_801941FC(-15, 15) / 30.0f;
        fn_80053DBC_inline(unk2C.unk0, 2.0f);
        fn_80053DBC_inline(unk2C.unk4, 2.0f);
        Vec d;
        Vec v;
        Struct_80149624_Hit water;
        if (fn_80149624(0.0f, 0.2f, 0.5f, (Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C + Vec(0.0f, 0.0f, 1.0f),
                        c->unk7C - Vec(0.0f, 0.0f, 2.0f), 0x100, &water)) {
            d = p->unk7C - c->unk7C;
            fn_vecops_inline2(d, 1.0f);
            v = ai->Class_8006BB78::unk0;
            v = v + (unk34 ? d : -d);
            v.unk0 += unk2C.unk0 * ai->fn_80191558_inline5()->unk18;
            v.unk8 = 0.0f;
            v.unk4 += unk2C.unk4 * ai->fn_80191558_inline5()->unk18;
            if (fn_vecops_inline3(p->unk7C, c->unk7C) < 10.0f &&
                unk18.fn_80193504() > (fn_801941C0(25) + 2.2f) / (fabsf(v.unk0) + fabsf(v.unk4) + 1.0f)) {
                unk18.fn_80193504_inline();
                Mat m;
                fn_801952B0(m, water.unk0);
                Class_800FE1A0 fx;
                char name[256];
                sprintf(name, "characters/%s/fx/fx_bubbles", (const char*)c->unk134);
                {
                    Struct_800FB90C id = fn_8014A850(c);
                    Class_80107BB0_Vec4 cells;
                    if (id.fn_800FB868_inline()) {
                        cells.fn_80107BB0_inline2(id);
                    }
                    fx.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
                }
                Struct_800FB90C id2 = fn_8014A850(c);
                Class_80107BB0_Vec4 cells2;
                if (id2.fn_800FB868_inline()) {
                    cells2.fn_80107BB0_inline2(id2);
                }
                fx.fn_800FE4A0(cells2);
            }
        } else {
            Class_8003FBAC_Home* h = (Class_8003FBAC_Home*)c->unk17C.unk0;
            if (h) {
                d = h->fn_v01(0) - c->unk7C;
            } else {
                d = ai->Class_8006BB78::unk0;
            }
            fn_vecops_inline2(d, 1.0f);
            v = -ai->Class_8006BB78::unk0;
            v = v + d;
            v.unk0 -= unk2C.unk0 * ai->fn_80191558_inline5()->unk18;
            v.unk4 -= unk2C.unk4 * ai->fn_80191558_inline5()->unk18;
            v.unk8 = 0.0f;
        }
        fn_80053DBC_inline(v.unk0, 12.0f);
        fn_80053DBC_inline(v.unk4, 12.0f);
        Vec step = v;
        fn_vecops_inline2(step, 0.7f);
        if (fn_80149624(0.0f, 0.7f, 0.1f, (Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C, c->unk7C + step, 0x2010, &water)) {
            v.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
        }
        ai->Class_8006BB78::unk0 = v;
        ai->fn_80005404(ai->fn_80191558_inline5()->unk18, c->fn_8014A354(), v, 1, 0);
        break;
    }
    }
    return 3;
}

void fn_80058F84(Class_80044144* ai)
{
    // NON-MATCHING: first draft
    Class_80053DBC* t = new Class_80053DBC;
    t->unk14 = 0;
    t->unk28 = fn_801941FC(2, 5) / 3.0f;
    t->unk34 = fn_801941C0(4) != 0;
    ai->fn_8004E558(t);
}

// Breathes fire from both guns for some frames, with its sound
class Class_8005487C : public Class_8000E4D0 {
public:
    ~Class_8005487C();
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // frames left
    Class_801452A8* unk1C;
    void* unk20;
    Class_800FE1A0 unk24;
    Class_800FE1A0 unk30;
};

int Class_8005487C::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_800683D4* c = unkC->unk28;
    if (unk14 == 0) {
        Mat m;
        PSMTX44Identity(m.unk0);
        {
            Struct_800FB90C id = fn_8014A850(c);
            Class_80107BB0_Vec4 cells;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            unk24.fn_800FE2E8("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<Class_800FDA70*>(c), &m, -1);
        }
        {
            Struct_800FB90C id = fn_8014A850(c);
            Class_80107BB0_Vec4 cells;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            unk30.fn_800FE2E8("characters/termite_flamethrower/fx/fx_flame_stream", &cells, 0xC,
                              static_cast<Class_800FDA70*>(c), &m, -1);
        }
        unk30.fn_800FE4EC("m_gun");
        unk24.fn_800FE4EC("m_gun_2");
        c->unk26C[0]->fn_800E8328(1);
        c->unk26C[1]->fn_800E8328(2);
        unk14++;
    }
    if (unk14 == 1) {
        if (unk1C) {
            if (unk1C->fn_80144954()) {
                unk1C->fn_80144AD0(c->unk7C);
            }
            if (!unk1C->fn_80144B7C()) {
                unk1C->fn_80144B28();
            }
        }
        Vec m = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
        Vec f = c->fn_8014A354().fn_8018EF1C();
        fn_vecops_inline2(f, c->unk26C[0]->unk18->unk30);
        c->unk26C[0]->unk30 = Vec(f);
        Class_800E8328* gun = c->unk26C[0].get();
        gun->fn_v03();
        gun->fn_v05();
        m = c->unk26C[1]->unk24->fn_801084EC("m_muzzle");
        c->unk26C[1]->unk30 = Vec(f);
        gun = c->unk26C[1].get();
        gun->fn_v03();
        gun->fn_v05();
        if (--unk18 < 0) {
            unk14++;
        }
    } else if (unk14 == 2) {
        unk24.fn_800FE3B8(0);
        unk30.fn_800FE3B8(0);
        if (unk1C) {
            unk1C->fn_80144B5C();
            unk1C->fn_80144BEC();
        }
        return 1;
    }
    return 3;
}

void fn_80059060(Class_80044144* ai, int frames)
{
    // NON-MATCHING: first draft
    Class_8005487C* t = new Class_8005487C;
    t->unk18 = frames;
    t->unk14 = 0;
    t->unk1C = 0;
    if (strcmp((const char*)ai->unk28->unk134, "termite_flamethrower") == 0) {
        t->unk20 = fn_8000E4A4("characters/termite_flamethrower/sounds/attack_01", 0);
        if (t->unk20) {
            t->unk1C = fn_8014458C((const Struct_801500D4_Data*)t->unk20, 0x30, 0);
        }
    }
    ai->fn_8004E558(t);
}

Class_8005487C::~Class_8005487C()
{
    // NON-MATCHING: first draft
    if (unk1C) {
        unk1C->fn_80144B5C();
        unk1C->fn_80144BEC();
    }
    unk14 = 0;
}

// "termite_flamethrower": waits for the player, faces it, burns it, now and then runs at it
class Class_80054DA4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
    int unk1C;    // how long it burns
};

int Class_80054DA4::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        break;
    case 1:
        ai->fn_80047E8C(unk18);
        break;
    case 2:
        ai->fn_80044144(0.0f, 0.0f, 1);
        break;
    case 3:
        ai->unk28->fn_8006AEFC(0x85, 2);
        ai->fn_80047DC0(0x1E, 0x3C);
        unk14++;
        return 3;
    case 4:
        unk1C = fn_801941FC(0xB4, 0x168);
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
    default:
        return 3;
    case 9:
        ai->unk84.fn_801847B0();
        unk14 = 2;
        return 3;
    }
    unk14++;
    return 0;
}

void fn_80059204(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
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
                Vec f = c->fn_8014A354().fn_8018EF1C();
                Vec d = p->unk7C - c->unk7C;
                if (fn_vecops_inline(f, d) < 0.0f) {
                    if (hit->unk1C != 1) {
                        if (c->unk22C) {
                            return;
                        }
                        if (c->unk88 & 0x1000000) {
                            return;
                        }
                    }
                    ai->unk84.fn_801847B0();
                    ai->fn_80046098();
                    char name[256];
                    sprintf(name, "characters/%s/fx/fx_explode", (const char*)c->unk134);
                    Struct_80054FE8_At at;
                    at.unk0 = c->fn_8014A8DC(Vec(0.0f, 0.0f, 0.0f));
                    at.unkC = fn_8014A850(c).unk0;
                    Class_8006F59C::fn_8006F780(name, (const Struct_8006F56C*)&at, c, 0, lbl_8038AE7C, 10.0f, 0.8f, 1.0f, 1.0f)->fn_8006EC50();
                    return;
                }
                if (c->unk22C == 0 && !(c->unk88 & 0x1000000)) {
                    ai->unk84.fn_801847B0();
                    ai->fn_80046098();
                    return;
                }
            } else {
                c->fn_8006B444(hit->unk14 * 0.25f);
            }
            fn_8004A328(ai, 0);
        } else {
            fn_8003AAAC(1.0f, ai, ai->fn_80005A98(0xCF, 0), 5);
        }
        break;
    }
    }
}

// "termite_flying": guards, chasing the player when it comes near
class Class_800552FC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
};

int Class_800552FC::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        break;
    case 1:
        ai->fn_80047E8C(unk18);
        break;
    case 2:
        ai->fn_80048258(unk18 * 0.5f, unk18);
        unk14++;
        return 2;
    case 3:
        ai->fn_80047FE4(unk18 + 5.0f);
        break;
    case 4:
        ai->unk84.fn_801847B0();
        ai->fn_80047944();
        break;
    default:
        return 3;
    case 5:
        ai->fn_80047E8C(unk18);
        unk14 = 2;
        return 0;
    }
    unk14++;
    return 0;
}

void fn_800592C4(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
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
    virtual int fn_801849B8();

    int unk14;
    int unk18;
    int unk1C;
};

int Class_800553FC::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_800683D4* c = unkC->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(c->unk7C, p->unk7C);
    if (d < (c->fn_8014A3BC() + p->fn_8014A3BC()) + 1.75) {
        Struct_80149624_Hit hit;
        Vec b = c->fn_8014A8DC(Vec(-1.24f, 2.657f, 1.568f));
        if (fn_800476E4(1.0f, c, c->fn_8014A8DC(Vec(1.24f, 2.657f, 1.568f)), b, &hit, 0x10)) {
            Class_800683D4* o = (Class_800683D4*)hit.unk3C;
            if (o == fn_8000E4D0_inline() && o->unk18C != 99 && o->unk18C != 0x57 && o->unk1B8 == 0) {
                int damage = fn_800D435C(c->unk134);
                fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E4D0_Msg(0x2A, c));
                fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, c->fn_8014A2F0(), 0.8f, damage, -1, 0));
                Vec v = fn_8000E4D0_inline()->unk7C - c->unk7C;
                v = c->fn_8014A8BC(v);
                v.unk4 = fabsf(v.unk4);
                v = c->fn_8014A8DC(v) - c->unk7C;
                v[2] = 0.0f;
                fn_vecops_inline2(v, 1.0f);
                Vec push = v * 16.0f;
                push.unk8 = fn_80194800_inline6(1000.0f);
                // the knockback names the player as its own sender
                fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(fn_8000E4D0_inline(), push, 0));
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
    virtual int fn_801849B8();

    Class_801960B8_Ref<Class_800683D4> unk14;  // the target
    int unk1C;
    int unk20;  // lobs it
    int unk24;  // which gun
    int unk28;  // the animation
    int unk2C;  // its mode
    Vec unk30;  // the shot's velocity
};

int Class_800558C8::fn_801849B8()
{
    // NON-MATCHING: first draft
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
                fn_801451FC((const Struct_801500D4_Data*)s, 0x20, 0, c->unk7C);
            }
        }
        if (c->unk26C[unk24].get()) {
            Vec m = c->unk26C[unk24]->unk24->fn_801084EC("m_muzzle");
            Class_800683D4* target = unk14.fn_801960B8_inline2();
            if (target) {
                if (unk20 != 0) {
                Vec w = c->fn_8014A8DC(Vec(0.0f, 30.0f, 60.0f));
                unk30 = w - m;
                Class_800683D4* p = fn_8000E4D0_inline();
                Vec v = p->fn_8014A37C();
                Vec aim = p->unk7C + v * 2.0f;
                float r = fn_vecops_inline3(aim, c->unk7C);
                fn_vecops_inline2(unk30, fn_80194800_inline6(fabsf(r) * 50.0f / 0.95f));
            } else {
                unk30 = unk14.fn_801960B8_inline2()->unk7C - m;
                fn_vecops_inline2(unk30, c->unk26C[unk24]->unk18->unk30);
            }
            } else {
                Vec l = c->fn_8014A8BC(m);
                Vec w = c->fn_8014A8DC(Vec(l.unk0, 30.0f, l.unk8));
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
        unk30.unk0 += fn_801941FC(-300, 300) / 100.0f;
        unk30.unk8 += fn_801941FC(-150, 0) / 100.0f;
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
    t->unk14.fn_801960B8_inline3(target);
    t->unk20 = lob;
    t->unk1C = 0;
    t->unk24 = gun;
    t->unk28 = anim;
    t->unk2C = mode;
    ai->fn_8004E558(t);
}

int lbl_803BE474 = 0;  // hits the grove boss took that hurt
int lbl_803BE47C = 0;  // hits on its weak spot
extern Class_800FE1A0 lbl_802CACD0;  // the treads' dust, right
extern Class_800FE1A0 lbl_802CACDC;  // and left
int lbl_803BFA74;  // where the grove boss fight is
Class_80192DE8* fn_80084FBC();  // the scheduler effects run on

void fn_80059638(Class_80044144* ai, const char* arg);

// The grove boss's messages: a hit (not a fall) knocks sparks off it
void fn_80059554(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: first draft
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
    virtual int fn_801849B8();

    int unk14;
};

int Class_80055F48::fn_801849B8()
{
    // NON-MATCHING: first draft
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
        Vec l = c->fn_8014A8BC(at);
        if (l.unk4 < 1.0f && fabsf(l.unk0) < 1.0f) {
            lbl_803BE47C++;
            c->fn_8006AEFC(0x72, 4);
            c->fn_8006B58C(1000);
            Mat t;
            fn_801952B0(t, at);
            Quat q = c->fn_8014A354();
            Quat r;
            r.unk0 = q.unk4;
            r.unk4 = -q.unk0;
            r.unk8 = q.unkC;
            r.unkC = -q.unk8;
            Mat m;
            r.fn_8018DC18(m);
            PSMTX44Concat(m.unk0, t.unk0, m.unk0);
            Class_800FE1A0 fx;
            {
                Struct_800FB90C id = fn_8014A850(c);
                Class_80107BB0_Vec4 cells;
                if (id.fn_800FB868_inline()) {
                    cells.fn_80107BB0_inline2(id);
                }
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
    virtual int fn_801849B8();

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
    Class_801053E8 unk108;
    Class_801053E8 unk10C;
    int unk110;
};

void fn_800597A8(Class_80044144* ai, Class_800683D4* treads);

void fn_80056204(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: first draft
    Class_8005630C* t = new Class_8005630C;
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x1000);
    t->unk14 = 0;
    t->unk1C = fn_800ECCE8(arg);
    t->unk110 = 500;
    t->unk2C = -1;
    t->unk30 = 0;
    sprintf(t->unk34, "%s", "characters/grove_boss_top/fx/fx_engine_");
    t->unkFC = 1;
    t->unk108.fn_80105488("groveenemiesnode", 0.0f);
    t->unk10C.fn_80105488("grovestartnode", 0.0f);
    t->unk104 = 0;
    lbl_803BE474 = 0;
    lbl_803BFA74 = 0;
    ai->fn_8004E558(t);
}

static inline Vec fn_8004EAC4_inline4(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.fn_8018E92C(v, r);
    return r;
}

int Class_8005630C::fn_801849B8()
{
    // NON-MATCHING: first draft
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
        d.unk0 = c->unk17C.unk0;
        d.unk4 = c->unk184;
        d.unk38 = 0;
        d.unk20 = c->fn_8014A354();
        Vec pos = c->fn_8014A2F0();
        pos.unk8 -= 3.9f;
        d.unk14 = pos;
        d.unk10 = c->unk78;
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
            float r = fn_vecops_inline3(c->unk7C, p->unk7C);
            Vec d = p->unk7C - c->unk7C;
            float a = asinf(2.0 / r);
            if (unk2C < 0) {
                Quat q = fn_800FC630(a, 0.0f, 0.0f);
                d = fn_8004EAC4_inline4(q, d);
                ai->fn_80049644(c->unk7C + d);
            } else {
                Quat q = fn_800FC630(-a, 0.0f, 0.0f);
                d = fn_8004EAC4_inline4(q, d);
                ai->fn_80049644(c->unk7C + d);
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
            if (23.0f < fn_vecops_inline3(c->unk7C, fn_8000E4D0_inline()->unk7C)) {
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
            return 3;
        }
        ai->fn_80047DC0((60 / unkFC) / 2, (4 - unkFC) * 30);
        unk14++;
        return 3;
    case 8:
        if (fn_vecops_inline3(c->unk7C, fn_8000E4D0_inline()->unk7C) < c->unk134->unk12C) {
            lbl_803BFA74 = 1;
            unk14 = 9;
            return 3;
        }
        unk14 = 4;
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
        ai->unk84.fn_801847B0();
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
            return 3;
        }
        unk14++;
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
            return 3;
        }
        unk14 = 0x14;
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
        if (unk108.fn_80105530() == 0.0f) {
            unk108.fn_80105550(1.0f);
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
    virtual int fn_801849B8();

    int unk14;
    char unk18[0x4];
    Vec unk1C;  // where it charges to
    Class_800ECCE8* unk28;  // its path
};

int Class_80056F0C::fn_801849B8()
{
    // NON-MATCHING: first draft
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
        if (lbl_802CACD0.fn_800FE5E0() && lbl_802CACDC.fn_800FE5E0()) {
            fn_80057910(ai, c, "characters/grove_boss_treads/fx/fx_tread_dust",
                        "characters/grove_boss_treads/fx/fx_tread_dust", "R_tread", "L_tread", 0, 360);
            unk14++;
            return 2;
        }
        unk14++;
    case 5: {
        Vec p = fn_8000E4D0_inline()->unk7C;
        Vec a(p.unk0 - c->unk7C.unk0, p.unk4 - c->unk7C.unk4, 0.0f);
        Vec home = unk28->fn_v01(0).unk0;
        Vec b(home.unk0 - c->unk7C.unk0, home.unk4 - c->unk7C.unk4, 0.0f);
        fn_vecops_inline2(a, 20.0f);
        fn_vecops_inline2(b, 20.0f);
        Struct_80149624_Hit hit;
        if (fn_80047740(0.01f, c->unk7C, p, &hit)) {
            ai->fn_80049FC4(3.0f, 2.0f, c->unk7C + b, 1);
        } else {
            ai->fn_80049FC4(3.0f, 2.0f, c->unk7C + a, 1);
        }
        unk14++;
        return 3;
    }
    case 6:
        ai->fn_80044144(0.0f, 0.0f, 1);
        lbl_802CACD0.fn_800FE3B8(0);
        lbl_802CACDC.fn_800FE3B8(0);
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
            ai->unk84.fn_801847B0();
            fn_80059840(ai);
            unk14++;
            return 2;
        }
        return 3;
    case 10: {
        unk1C = fn_8000E4D0_inline()->unk7C - c->unk7C;
        unk1C.unk8 = 0.0f;
        fn_vecops_inline2(unk1C, 200.0f);
        if (fn_80194800_inline6(unk1C.fn_80194800_inline2()) < 5.0f) {
            Vec w = c->fn_8014A8DC(Vec(0.0f, 200.0f, 0.0f));
            unk1C = w - c->unk7C;
            unk1C.unk8 = 0.0f;
        }
        ai->fn_8004A098(20.0f, 1.0f, c->unk7C + unk1C, 1);
        unk14++;
        return 2;
    }
    case 11: {
        fn_vecops_inline2(unk1C, 2.0f);
        Struct_80149624_Hit hit;
        Vec to = unk1C + c->unk7C;
        if (!(!fn_800476E4(c->fn_8014A3BC(), c, c->unk7C, to, &hit, 0x10))) {
            if (hit.unk3C->fn_8014A2D8()) {
                return 3;
            }
            unk14++;
            lbl_803BFA74 = 6;
            return 0;
        }
        return 3;
    }
    case 12:
        ai->unk84.fn_801847B0();
        if (lbl_803BFA74 != 0) {
            return 3;
        }
        unk14 = 2;
        return 3;
    }
    return 3;
}

void fn_800596F8(Class_80044144* ai, const char* arg)
{
    Class_80056F0C* t = new Class_80056F0C;
    t->unk14 = 0;
    t->unk28 = fn_800ECCE8(arg);
    ai->fn_8004E558(t);
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x1000);
}

// The grove boss's top rides on its treads
class Class_80057774 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    char unk18[0x4];
    Class_800683D4* unk1C;  // the treads
};

int Class_80057774::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_800683D4* t = unk1C;
    Class_800683D4* c = unkC->unk28;
    if (t) {
        Class_800F0F28* a = t->unk138;
        int anim = t->unk190;
        Vec top = t->fn_8014A8DC(a->fn_800F0F28(a->fn_800F4F54(), "m_top", anim));
        c->fn_8006B21C(0.0f, top, 0, top, c->fn_8014A354());
        return 3;
    }
    return 1;
}

void fn_800597A8(Class_80044144* ai, Class_800683D4* treads)
{
    // NON-MATCHING: first draft
    Class_80057774* t = new Class_80057774;
    t->unk14 = 0;
    t->unk1C = treads;
    ai->fn_8004E558(t);
}

// The treads wait for the top to call them over, then drive the boss path
class Class_8005784C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_8005784C::fn_801849B8()
{
    // NON-MATCHING: first draft
    Class_80044144* ai = unkC;
    if (unk14 == 1) {
        ai->unk84.fn_801847B0();
        fn_800596F8(ai, "bosspath");
        lbl_803BFA74 = 2;
        unk14 = 0;
    } else if (lbl_803BFA74 == 1) {
        unk14 = 1;
    }
    return 3;
}

void fn_80059840(Class_80044144* ai)
{
    // NON-MATCHING: first draft
    Class_8005784C* t = new Class_8005784C;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// Plays the treads' dust on both treads for some frames
class Class_80057B9C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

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
    // NON-MATCHING: first draft
    if (lbl_802CACD0.fn_800FE5E0() && lbl_802CACDC.fn_800FE5E0()) {
        Class_80057B9C* t = new Class_80057B9C;
        t->unk14 = 0;
        Mat m;
        PSMTX44Identity(m.unk0);
        t->unk18 = bone;
        t->unk1C = bone2;
        if (fx) {
            Struct_800FB90C id = fn_8014A850(c);
            Class_80107BB0_Vec4 cells;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            lbl_802CACD0.fn_800FE2E8(fx, &cells, 4, static_cast<Class_800FDA70*>(c), &m, -1);
        }
        if (fx2) {
            Struct_800FB90C id = fn_8014A850(c);
            Class_80107BB0_Vec4 cells;
            if (id.fn_800FB868_inline()) {
                cells.fn_80107BB0_inline2(id);
            }
            lbl_802CACDC.fn_800FE2E8(fx2, &cells, 4, static_cast<Class_800FDA70*>(c), &m, -1);
        }
        t->unk20 = a;
        t->unk24 = frames;
        t->unk28 = c->unk22C;
        ai->fn_8004E558(t);
    }
}

int Class_80057B9C::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    Mat m;
    char unused[0x60];  // the original's frame has 0x60 bytes of locals after m that no instruction uses
    c->fn_8006ADEC(m);
    if (unk14 == 0) {
        if (unk1C) {
            lbl_802CACDC.fn_800FE4EC(unk1C);
        }
        if (unk18) {
            lbl_802CACD0.fn_800FE4EC(unk18);
        }
    }
    if (--unk24 < 0 || (c->unk88 & 4)) {
        unk14 = 2;
    }
    if (unk14 == 2) {
        lbl_802CACD0.fn_800FE3B8(0);
        lbl_802CACDC.fn_800FE3B8(0);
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

Class_800FE1A0 lbl_802CACD0;
Class_800FE1A0 lbl_802CACDC;

// The resource lookups' copies (the calls go to the first ones)
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource

inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}
