#line 2 "c:/ad/jack/src/jackmain/unk_80065CA8.cpp"
// The characters: a simulated object that is drawn and is the parent of its effects, with a
// species (its parameters), an animation player, a controller, guns and sounds. All characters
// are in a table by id. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <vector>
#include <hash_map>
#include <algorithm>
#include <string.h>
#include <math.h>
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/platform.h"
#include "elem/mud/unk_8013864C.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/unk_801435C8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80078F5C.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/game.h"
#include "jackmain/spawnManager.h"
#include "jackmain/missiontracker.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('tabl', 4, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

// A gun: a timer task (jackmain/unk_800E8328.cpp)
class Class_800E8328 : public Class_80191558 {
};

// What checks whether the player can see a character (jackmain/unk_800654EC.cpp)
class Class_800654EC {
public:
    int fn_80065C74();
};

// The objects that are deleted at the end of the frame, and the sim's object list
class Class_8014AA04 {
public:
    void fn_8014AA04(Class_80149CAC* o);  // takes it out
    void fn_8014B7DC(Class_80149CAC* o);  // puts it in
};

// The camera, as the simulated object it is
class Class_80068980_Camera : public Class_80149CAC {
public:
    virtual float fn_v21();  // its field of view
};

// A self-relative pointer (1: none)
struct Struct_8013FFBC_Ptr {
    const char* fn_8013FFBC_rel() const { return (const char*)this + unk0; }
    const char* fn_8013FFBC_inline() const { return unk0 == 1 ? 0 : fn_8013FFBC_rel(); }
    Struct_8013FFBC_Ptr() {}
    Struct_8013FFBC_Ptr(const char* p) { unk0 = !p ? 1 : p - (const char*)this; }
    Struct_8013FFBC_Ptr(const Struct_8013FFBC_Ptr& o)
    {
        const char* p = o.fn_8013FFBC_inline();
        unk0 = !p ? 1 : p - (const char*)this;
    }
    Struct_8013FFBC_Ptr& operator=(const Struct_8013FFBC_Ptr& o)
    {
        const char* p = o.fn_8013FFBC_inline();
        unk0 = !p ? 1 : p - (const char*)this;
        return *this;
    }

    int unk0;
};

// A shader's texture layer (elem/mud/unk_8013F730.cpp)
struct Struct_8013FFBC {
    Struct_8013FFBC() {}
    void fn_8013FFBC_inline2()  // resets the layer's animation
    {
        unk20 = Struct_80078F5C(0.0f, 0.0f);
        unk28 = unk20;
        unkC = 0.0f;
        unk8 = 0.0f;
        unk18 = 1.0f;
        unk1C = 0.0f;
        unk14 = 0;
        unk34 = 0;
    }

    int unk0;
    Struct_8013FFBC_Ptr unk4;  // the texture
    float unk8;
    float unkC;
    int unk10;
    int unk14;
    float unk18;
    float unk1C;
    Struct_80078F5C unk20;
    Struct_80078F5C unk28;
    float unk30;
    int unk34;
    float unk38[4][4];  // texture matrix (copied element by element)
};

// A shader's colours
struct Struct_8013F730_Colors {
    Vec unk0;
    Vec unkC;
    Vec unk18;
    Vec unk24;
    float unk30;
};

// A shader ('gshd')
struct Struct_8013F730 {
    int unk0;  // references
    int unk4;
    Struct_8013F730_Colors unk8;
    int unk3C;  // flags
    float unk40;
    int unk44;
    float unk48;
    int unk4C;
    int unk50;
    int unk54;  // layers
    Struct_8013FFBC unk58[4];
};

struct Struct_80188E88;
void fn_8016A9DC(const Mat& m, int a);  // sets the model matrix
Quat fn_800FCBB8(const Vec& dir, float roll);
void fn_801953FC(Mat& m, float s);  // scales it
void fn_80195C18(const Mat& m, const Vec& p, Vec& out);
float fn_800FCC50(const Vec& v);  // heading
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
void fn_8014A5B8(Class_80149CAC* o, const Vec& to);  // moves it
void fn_8014A62C(Class_80149CAC* o, const Vec& pos, Struct_80132914_Zone* cell);
unsigned long fn_8014949C(Class_8017D3F8* tree, const Vec& p, float r, Class_8017D3F8_Vec& out);
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Struct_80188E88* out);
Class_80192DE8* fn_80084FB4();
Class_80192DE8* fn_80084FBC();
const Struct_801500D4_Data* fn_800D2588(const Struct_800683D4_Params* p, int anim);  // an animation's sound
int fn_800D4300(int a, int b);  // whether the second animation continues the first
int fn_800D4448(Struct_800683D4_Params* p);  // its health
Class_800E8328* fn_800E94A4(const void* desc, Class_800683D4* c);  // makes a gun
Class_8006BB78* fn_8006C318();  // a new controller
extern "C" void PSMTX44Identity(float m[4][4]);
extern Mat lbl_8038AE7C;  // identity
extern const Vec lbl_80389164;
extern Vec4 lbl_80389154;
extern float lbl_803BE958;
extern float lbl_803BE95C;
extern int lbl_803BEAA4;
extern int lbl_803BE56C;  // god mode
extern int lbl_803BFA40;
extern Class_80183234 lbl_803BFC8C;
extern Class_80183234 lbl_803BFEAC;
extern Class_801053E8 lbl_803BFE98;

int lbl_803BE5E8 = 0;  // the next id
int lbl_803BE5EC = 0;
int lbl_803BE5F0 = 0;
int lbl_803BE5F4 = 0;
int lbl_803BE5F8 = 0;
Vec4 lbl_802CB544(0.25f, 0.25f, 0.25f, 1.0f);
// Not in the original as such: something before the end of the file constructed and destroyed
// such a map, so its hashtable constructor and destructor were instantiated early and call
// _M_next_size and clear() (non-inline templates, deferred to the end); instantiated only by the
// static initialization at the end, both get inlined. See jackmain/game.cpp's fn_80083F48_inline.
inline std::hash_map<int, Class_800683D4*>* fn_8006A2E0_inline(std::hash_map<int, Class_800683D4*>* p)
{
    delete p;
    return new std::hash_map<int, Class_800683D4*>(100);
}

std::hash_map<int, Class_800683D4*> lbl_802CB554(100);  // the characters, by id

// Links a task into the bucket of the frame in delay frames (Class_80191558::fn_80191498)
static inline void fn_80065CA8_inline(Class_80191558* t, unsigned long delay)
{
    Class_80192DE8* mgr = t->unk8;
    int frame = mgr->unk0 + delay;
    t->unkC = frame;
    if (delay == 0) {
        if (0 > mgr->unk8) {
            t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
        } else {
            t->fn_80191558_inline4(mgr->unk1C + t->unk10_b);
        }
    } else if (delay < 64) {
        t->fn_80191558_inline4((frame & 63) + mgr->unk31C);
    } else {
        t->fn_80191558_inline4(&mgr->unk91C);
    }
}

struct Struct_80065CA8_Draw {
    Class_80133938* unk0;
    int unk4;
    float unk8;
};

void Class_800683D4::fn_80133924(int what, void* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 24 of 79 instructions differ
    // (ours has 1 fewer), starting before the call to Class_800683D4::fn_8006ADEC.
    if (!unk138) {
        return;
    }
    Mat m;
    fn_8006ADEC(m);
    fn_8016A9DC(m, 0);
    if (what == 0x800) {
        unk138->fn_800F2F94(this, 1, 1, unk224, 1.0f);
        for (unsigned long i = 0; i < unk1E0.size(); i++) {
            Struct_80065CA8_Draw d;
            d.unk8 = 1.0f;
            d.unk0 = unk1E0[i];
            unsigned long f = d.unk0->unk78_r;
            if (strcmp(unk134->unk0, "jack3") == 0 && (f & 0x808)) {
                d.unk0->unk38 = 0;
                d.unk0->fn_801338EC(0x800, &d);
            }
        }
    } else if (what == 8) {
        floor(unk21C);
    }
}

struct Struct_80065DE4_View {
    char unk0[0x8];
    float unk8;  // how far it is
    float unkC;
};

void Class_800683D4::fn_801338EC(int what, const void* arg)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); ours turns a branch into fsel; the original's stack frame is 0x10 bytes larger;
    // 65 of 259 instructions differ (ours has 8 fewer), starting before the call to
    // Class_800F67EC::fn_800F6838.
    const Struct_80065DE4_View* v = (const Struct_80065DE4_View*)arg;
    if (unk22C < 0) {
        return;
    }
    unk140 = v->unkC;
    if (v->unk8 > unk134->unk108) {
        return;
    }
    if (v->unk8 > (lbl_803BE95C - 15.0f)) {
        return;
    }
    float alpha = unk224;
    if (lbl_803C020C->cameraStack->fn_800F6838()) {
        if (lbl_803C020C->playerCritter == this && lbl_803BEAA4) {
            alpha = 0.0f;
        }
        float far = unk134->unk108;
        if (v->unk8 > (far - 5.0f)) {
            alpha *= (far - v->unk8) / 5.0f;
        }
        for (unsigned long i = 0; i < unk1E0.size(); i++) {
            unk1E0[i]->fn_80133864(alpha);
        }
        float s = alpha;
        if (30.0f < v->unk8) {
            if (35.0f > v->unk8) {
                s = alpha * (1.0f - (v->unk8 - 30.0f) / 5.0f);
            } else {
                s = 0.0f;
            }
        }
        if (unk70) {
            ((Class_80139D7C*)unk70)->unkD0 = s;
        }
    }
    if (alpha <= 0.0f) {
        return;
    }
    if (unk138) {
        Struct_800F4A60* b = unk138->fn_800F4A60(lbl_80065CA8_3);
        if (b && (alpha *= b->unk4.unk0[10]) <= 0.0f) {
            return;
        }
        if (unk138 && (what & 1)) {
            int n = unk138->fn_800F5378() - 1;
            if (n > 4) {
                n = 4;
            }
            int i = 0;
            if (n > 0) {
                for (;;) {
                    if (v->unk8 <= unk134->unk240[i] || ++i >= n) {
                        break;
                    }
                }
            }
            static Class_80183234 lbl_803BFB04("LOD on", 1, 0, 2, 0);
            float lod = 0.0f;
            if (lbl_803BFB04.fn_80183234_inline()) {
                lod = (float)i;
            }
            unk21C = lod;
            float cur = unk218;
            float to = unk21C;
            if (to != cur) {
                float fps = lbl_803BE958;
                if (fps < 1.0f) {
                    fps = 1.0f;
                }
                float step = 1.0f / (fps * 0.5f);
                if (to > cur) {
                    cur += step;
                    float lo = to - 1.0f;
                    if (lo < cur) {
                        unk218 = !(cur < to) ? to : cur;
                    } else {
                        unk218 = lo;
                    }
                } else {
                    cur -= step;
                    float hi = to + 1.0f;
                    unk218 = cur > to ? cur < hi ? cur : hi : to;
                }
            }
        }
    }
    unk210 = 0.0f;
    Mat m;
    fn_8006ADEC(m);
    fn_8016A9DC(m, 0);
    if (what & 1) {
        if (unk138) {
            unk138->fn_800F2F94(this, 0, 0, alpha, unk218);
        }
        if (unk13C) {
            unk13C->fn_8006A800();
        }
    }
    if (unk138 && (what & 4)) {
        unk138->fn_800F2F94(this, 1, 0, alpha, unk218);
    }
}

Class_800683D4::Class_800683D4(const Struct_8006C170* desc)
    : unk134(0), unk138(0), unk13C(0), unk140(0.0f), unk148(0.0f, 0.0f, 0.0f, 1.0f),
      unk158(0.0f, 0.0f, 0.0f), unk17C(static_cast<Class_800683D4_Owner*>(desc->unk0)), unk184(desc->unk4), unk188(lbl_803BE5E8++),
      unk18C(-1), unk190(0), unk194(0), unk1AC(0), unk1B8(0), unk1F0(0.0f, 0.0f, 0.0f),
      unk1FC(0.0f, 1.0f, 0.0f), unk208(0), unk210(0.0f), unk218(0.0f), unk21C(0.0f), unk224(0.0f),
      unk230(0.0f), unk238(0), unk240(0), unk244(0), unk248(0.0f), unk24C(3), unk250(0), unk254(0),
      unk258(0), unk264(10.0f), unk268(0), unk288(0)
{
    // NON-MATCHING: the shadow's constructor is inline in the original; 55 of 359 instructions
    // differ (ours has 4 fewer).
    unk28C = desc->unk48;
    lbl_802CB554[unk188] = this;
    unk144 = desc->unk8->unk100;
    unk258 = desc->unk44;
    unk25C = desc->unk40;
    Class_80133938::unk78_r = 1;
    unk10_b = 6;
    const Struct_800683D4_Params* p = desc->unk8;
    Class_80133938::unk78_r |= 4;
    for (int i = 4; i >= 0; i--) {
        unk198[i] = 0;
    }
    unk134 = desc->unk8;
    fn_8006678C(desc);
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014B7DC(this);
    if (0.0f < p->unk130) {
        Class_80139D7C* s = new Class_80139D7C;
        if (!p->unk610) {
            s->unk1C0 = 0x40;
            s->fn_8013A1D0(this, p->unk610, 35.0f, p->unk130 * unk144, p->unk134);
            unk70 = (int)s;
            Class_80133938::unk78_r |= 0x20000000;
        }
    }
    fn_800684C4(desc->unk14, desc->unk20, (Struct_80132914_Zone*)desc->unk10);
    unk224 = 1.0f;
    if (desc->unk30) {
        unk13C = desc->unk30;
    } else {
        unk13C = fn_8006C318();
    }
    unk13C->fn_80006220(this, desc);
    for (int i = 0; i < 5; i++) {
        fn_8006BBD4(fn_800E94A4(unk134->unk1E4[i], this), i);
    }
    fn_80191558_inline6();
    unk22C = p->unk198;
    if (g_pMissionTracker && strcmp(lbl_802D06FC.unk4, p->unk0)) {
        int h;
        if (g_pMissionTracker->unk4CF0 != 0) {
            if (g_pMissionTracker->unk4CF0 != 1) {
            h = p->unk1A4;
        } else {
            h = p->unk19C;
        }
        } else {
            h = p->unk1A0;
        }
        unk22C = h;
    }
    unk230 = 0.0f;
    unk264 = p->unk1C0;
}

void Class_800683D4::fn_8006678C(const Struct_8006C170* desc)
{
    // NON-MATCHING: 12 of 151 instructions differ (ours has 1 more), starting before the call to
    // fn_80084FBC.
    unk134 = desc->unk8;
    for (int i = 1; i >= 0; i--) {
        unk1B0[i] = 0;
    }
    if (unk134->unk50[0] && unk134->unk250) {
        Class_80192DE8* mgr = fn_80084FBC();
        if (unk134->unk1CC) {
            fn_80191644(fn_80084FB4());
            mgr = fn_80084FB4();
        }
        unk138 = new Class_800F0F28(unk134->unk250, mgr);
    }
    if (desc->unk3C && unk134->unk254[0]) {
        fn_8006AEFC(0, 2);
    } else {
        if (unk134->unk254[2]) {
            fn_8006AEFC(2, 2);
        } else {
            fn_8006AEFC(1, 2);
        }
    }
    fn_8014A8FC(unk134->unk124);
    if (unk138) {
        unk138->fn_800F1F80(0.0f, lbl_8038AE7C);
    }
    fn_v21();
    if (strlen(unk134->unk220)) {
        Class_800FE1A0 fx;
        const char* name = unk134->unk220;
        Class_80107BB0_Vec4 cells(fn_8014A850(this));
        fx.fn_800FE22C(name, &cells, 4, this, 0, Class_80191558::unk8, 8);
    }
}

Class_800683D4::~Class_800683D4()
{
    lbl_802CB554.erase(unk188);
    fn_8014A67C(0);
    for (int i = 0; i < 5; i++) {
        fn_8006BBD4(0, i);
    }
    if (unk70) {
        delete (Class_80139D7C*)unk70;
    }
    if (unk13C) {
        delete unk13C;
    }
    if (unk138) {
        delete unk138;
    }
    if (unk268) {
        unk268->fn_80144B5C();
        unk268->fn_80144BEC();
        unk268 = 0;
    }
    for (int i = 0; i < 5; i++) {
        if (unk198[i]) {
            unk198[i]->fn_80144B5C();
            unk198[i]->fn_80144BEC();
            unk198[i] = 0;
        }
    }
    unk1AC = 0;
    if (unk194) {
        if (unk194->fn_80144960() || unk194->fn_80144B7C()) {
            unk194->fn_80144B5C();
        }
        unk194->fn_80144BEC();
        unk194 = 0;
    }
    if (unk288) {
        delete unk288;
    }
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014AA04(this);
}

void Class_800683D4::fn_v22(int a)
{
    lbl_803BEDE0->fn_800CDE4C(this);
    if (!(unk88 & 4)) {
        fn_8014A8FC(unk88 | 4);
        if (unk17C.fn_801960B8_inline2() && !a) {
            unk17C->fn_v02(unk184);
        }
        unk17C = 0;
    }
    if (0 < lbl_803BFA40) {
        lbl_803BFA40--;
    }
    Class_80149CAC::fn_80149D58();
}

void Class_800683D4::fn_80066E68()
{
    lbl_803BEDE0->fn_800CDE4C(this);
    if (!(unk88 & 4)) {
        fn_8014A8FC(unk88 | 4);
        if (unk17C.fn_801960B8_inline2()) {
            unk17C->fn_v03(unk184);
        }
        unk17C = 0;
    }
    if (0 < lbl_803BFA40) {
        lbl_803BFA40--;
    }
    Class_80149CAC::fn_80149D58();
}

void Class_800683D4::fn_80066F58()
{
    unk1BC.fn_800FDDC8();
    unk1C8.fn_800FDDC8();
    Struct_8006C170 d;
    d.unk0 = unk17C.fn_801960B8_inline2();
    d.unk4 = unk184;
    d.unk8 = unk134;
    d.unk10 = unk78;
    d.unk14 = unk7C;
    d.unk20 = unk148;
    d.unk34 = unk13C ? unk13C->fn_80006208() : 0;
    ((Class_80066F58_Spawner*)lbl_803C020C->unkFC)->fn_v00(&d);
    Class_80149CAC::fn_80149D58();
}

Class_800683D4* Class_800683D4::fn_80067064(int id)
{
    std::hash_map<int, Class_800683D4*>::iterator it = lbl_802CB554.find(id);
    if (it != lbl_802CB554.end()) {
        return (*it).second;
    }
    return 0;
}

Class_800683D4* Class_800683D4::fn_80067120(const char* owner, int i)
{
    std::hash_map<int, Class_800683D4*>::iterator it;
    for (it = lbl_802CB554.begin(); it != lbl_802CB554.end();
         ++it) {
        Class_800683D4* c = (*it).second;
        Class_800683D4_Owner* o = c->unk17C.fn_801960B8_inline2();
        if ((i == -1 || i == c->unk184) && o && strcmp(o->fn_v06(), owner) == 0) {
            return c;
        }
    }
    return 0;
}

static inline void fn_v21_inline(Class_80039DD0& b, const Vec& e)  // grows it by e on each side
{
    b.unk0 -= e;
    b.unkC += e;
}

void Class_800683D4::fn_v21()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 111 of 239 instructions differ
    // (ours has 6 fewer), starting before the call to Class_80039DD0::fn_80039DD0.
    if (unk134->unkF0 && unk138) {
        Class_80039DD0 b;
        unk138->fn_800F3E54(unk144, b);
        if (!(b.unk0.unk0 > b.unkC.unk0)) {
            Mat m;
            unk148.fn_8018DC18(m);
            m.fn_80194C2C_inline2(unk7C);
            fn_801953FC(m, unk144);
            b.fn_8017EBC0(m, b);
        } else {
            float r = fn_8014A3BC();
            float h = r * unk134->unkF8;
            b.fn_8017EA60(unk7C);
            fn_v21_inline(b, Vec(r, r, h));
        }
        ((Class_8017DEF8*)(Struct_80149CAC*)this)->fn_8017DEF8(b);
        float g = unk134->unk104 - fn_8014A3BC();
        if (0.0f < g) {
            fn_v21_inline(b, Vec(g, g, g));
        }
        unk164 = b;
    } else {
        Vec p = unk7C;
        float r = fn_8014A3BC();
        Vec e(r, r, r * unk134->unkF8);
        ((Class_8017DEF8*)(Struct_80149CAC*)this)->fn_8017DEF8(Class_80039DD0(p - e, p + e));
        Vec ge(unk134->unk104, unk134->unk104, unk134->unk104);
        unk164.unk0 = p - ge;
        unk164.unkC = p + ge;
    }
    Class_80133938::unk78_r |= 0x10000;
}

static inline Vec fn_8014A8A4_inline(const Vec& v, float k)  // its height scaled
{
    return Vec(v.unk0, v.unk4, v.unk8 * k);
}

static inline Vec fn_8014A8A4_inline2(const Vec& a, const Vec& b)  // the product of each component
{
    return Vec(a.unk0 * b.unk0, a.unk4 * b.unk4, a.unk8 * b.unk8);
}

int Class_800683D4::fn_8014A8A4(const void* s, void* h)
{
    // NON-MATCHING: the original fills `a` (at the frame base) through an address register
    // after its first field; ours folds every offset
    const Struct_80126684_Seg* seg = (const Struct_80126684_Seg*)s;
    Struct_80126684_Hit* hit = (Struct_80126684_Hit*)h;
    if (unk28C || (seg->unk18 & 0x2000) || !(seg->unk18 & 0x8010)) {
        return 0;
    }
    float r = fn_8014A3BC();
    if (r == 0.0f) {
        return 0;
    }
    float k = (r + seg->unk8) / (r * unk134->unkF8 + *(const float*)seg->unkC);
    Vec a = fn_8014A8A4_inline(seg->unk1C, k);
    Vec b = fn_8014A8A4_inline(seg->unk28, k);
    Vec q = fn_8014A8A4_inline2(fn_8014A2F0(), Vec(1.0f, 1.0f, k));
    if (!fn_80188E88(seg->unk8, r, a, b, q, q, (Struct_80188E88*)hit)) {
        return 0;
    }
    hit->unk20 = Struct_8012883C(0x8011);
    hit->unk0.unk8 *= 1.0f / k;
    hit->unk40.unk8 *= 1.0f / k;
    hit->unkC.unk8 *= k;
    float l = hit->unkC.fn_80194800_inline2();
    if (l != 0.0f) {
        hit->unkC *= fn_80194800_inline(l);
    }
    return 1;
}

static inline Vec fn_8014A8AC_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

int Class_800683D4::fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out)
{
    // NON-MATCHING: an if/else is laid out the other way round; 64 of 247 instructions differ (ours
    // has 1 fewer), starting before the call to Class_800683D4::fn_8006ADEC.
    const Class_80039DD0* box = (const Class_80039DD0*)a;
    Struct_80149624_Hit* hit = (Struct_80149624_Hit*)out;
    if (unk134->unkF0) {
        if (unk138) {
            Mat t;
            fn_8006ADEC(t);
            if (unk138->fn_800F3BB4(t, unk144, box, m, out)) {
                hit->unk20 = Struct_80149624_Mat(0x8011);
                return 1;
            }
        }
    } else {
        Vec lc = fn_8014A8AC_inline(m[1], unk7C);
        float r = fn_8014A3BC();
        Vec pt;
        if (!box->fn_8017E950(lc, r, &pt)) {
            if (unk134->unkF8 <= 1.0f) {
                return 0;
            }
            Vec off = Vec(m[1].unk0[2][0], m[1].unk0[2][1], m[1].unk0[2][2]) * ((unk134->unkF8 - 1.0f) * r);
            if (!box->fn_8017E950(lc + off, r, &pt) && !box->fn_8017E950(lc - off, r, &pt)) {
                return 0;
            }
        }
        Vec dir = ((box->unk0 + box->unkC) * 0.5f - unk7C).fn_80194800_inline3();
        hit->unk0 = fn_8014A8AC_inline(m[0], pt);
        hit->unkC = dir;
        hit->unk18 = 0.0f;
        hit->unk1C = 0.0f;
        hit->unk20 = Struct_80149624_Mat(0x8011);
        return 1;
    }
    return 0;
}

void Class_800683D4::fn_8014A904(Struct_8014A904* out)
{
    Class_80149CAC::fn_8014A904(out);
    Vec h = unk138->fn_800F52B8(lbl_80065CA8_1);
    if (lbl_803BFC8C.fn_80183234_inline()) {
        h = h + Vec(0.0f, 0.0f, -0.5f);
    }
    Mat m;
    fn_8006ADEC(m);
    *(Vec*)out = fn_8014A8AC_inline(m, h);
    if (unk13C) {
        unk13C->fn_8006A804(out);
    }
}

// Into its frame, without the scale
static inline Vec fn_8014A8BC_inline(const Class_800683D4* c, const Vec& v)
{
    Quat q = c->unk148.fn_8018D71C_inline2();
    Vec r;
    q.fn_8018E92C(v, r);
    return r;
}

Vec Class_800683D4::fn_8014A8BC(const Vec& p) const
{
    Vec d = p - unk158;
    return fn_8014A8BC_inline(this, d) * (1.0f / unk144);
}

void Class_800683D4::fn_80067EC0(const Struct_801500D4_Data* sound, int a)
{
    int i = 0;
    if (unk1AC != 4) {
        i = unk1AC + 1;
    }
    unk1AC = i;
    if (unk198[i]) {
        unk198[i]->fn_80144B5C();
        unk198[unk1AC]->fn_80144BEC();
    }
    unk198[unk1AC] = unk194;
    unk194 = 0;
    if (sound) {
        Class_80149CAC* t =
            (Class_80149CAC*)((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A3B4();
        int other = this != t;
        unsigned long f = 0;
        if (a) {
            f = 0x10;
        }
        if (other) {
            f |= 0x20;
        }
        unk194 = fn_8014458C(sound, f, 0);
        if (unk194) {
            if (other) {
                unk194->fn_80144A68(unk134->unk188);
                unk194->fn_80144A94(unk134->unk18C);
                unk194->fn_80144AD0(unk7C);
            }
            unk194->fn_80144B28();
        }
    }
}

static inline float fn_80068070_inline(float x)  // the time of one of x frames a second
{
    return 1.0f / x;
}

void Class_800683D4::fn_80068070()
{
    for (int i = 0; i < 5; i++) {
        if (unk198[i]) {
            static float lbl_803BFB0C = fn_80068070_inline(90.0f);
            float v = unk198[i]->fn_80144A10() - lbl_803BFB0C;
            if (v <= 0.0f || !unk198[i]->fn_80144B7C()) {
                unk198[i]->fn_80144B5C();
                unk198[i]->fn_80144BEC();
                unk198[i] = 0;
            } else {
                if (unk198[i]->fn_80144954()) {
                    unk198[i]->fn_80144AD0(fn_8014A2F0());
                    unk198[i]->fn_80144AFC(fn_8014A37C());
                }
                unk198[i]->fn_801449D4(v);
            }
        }
    }
    if (unk194) {
        if (lbl_803BFE98.fn_80105530() != 0.0f) {
            unk194->fn_80144A18(-0.8f);
        }
        if (!unk194->fn_80144B7C() && !unk194->fn_80144960()) {
            unk194->fn_80144B5C();
            unk194->fn_80144BEC();
            unk194 = 0;
        } else if (unk194->fn_80144954()) {
            unk194->fn_80144AD0(fn_8014A2F0());
            unk194->fn_80144AFC(fn_8014A37C());
        }
    }
}

static inline Vec fn_800683D4_inline()  // the offset of its centre (none)
{
    return Vec(0.0f, 0.0f, 0.0f);
}

static inline void fn_800683D4_inline2(Vec& d, Vec v) { d = v; }  // sets a vector (passed by value)

void Class_800683D4::fn_800683D4(float t, const Vec& pos, const Quat& rot)
{
    // NON-MATCHING: register allocation differs near the call to fn_8014A5B8.
    Vec p(pos.unk0, pos.unk4, pos.unk8 + unk134->unkFC * unk144);
    fn_8014A5B8(this, pos);
    unk148 = rot;
    Vec o = fn_800683D4_inline();
    fn_800683D4_inline2(unk158, p - o);
    fn_v21();
}

void Class_800683D4::fn_800684C4(const Vec& pos, const Quat& rot, Struct_80132914_Zone* cell)
{
    // NON-MATCHING: register allocation differs near the call to fn_8014A62C.
    Vec p(pos.unk0, pos.unk4, pos.unk8 + unk134->unkFC * unk144);
    fn_8014A62C(this, pos, cell);
    unk148 = rot;
    Vec o = fn_800683D4_inline();
    fn_800683D4_inline2(unk158, p - o);
    fn_v21();
}

float Class_800683D4::fn_800685B8(float a, int b)
{
    char scaled = unk134->unk20C;
    char resist = unk134->unk20D;
    if (b >= 0x20) {
        if (resist & 0x20) {
            a *= 0.25f;
        }
        b -= 0x20;
    }
    switch (b) {
    case 1:
        if (resist & 1) {
            a *= 0.25f;
        }
        break;
    case 2:
        if (resist & 2) {
            a *= 0.25f;
        }
        break;
    case 3:
        if (resist & 4) {
            a *= 0.25f;
        }
        break;
    case 4:
        if (resist & 8) {
            a *= 0.25f;
        }
        break;
    case 0:
        if (resist & 0x10) {
            a *= 0.25f;
        }
        break;
    }
    switch (b) {
    case 1:
        if (scaled & 1) {
            return a * g_pMissionTracker->fn_80095BD4();
        }
        break;
    case 2:
        if (scaled & 2) {
            return a * g_pMissionTracker->fn_80095C00();
        }
        break;
    case 3:
        if (scaled & 4) {
            return a * g_pMissionTracker->fn_80095C2C();
        }
        break;
    case 4:
        if (scaled & 8) {
            return a * g_pMissionTracker->fn_80095C58();
        }
        break;
    case 0:
        if (scaled & 0x10) {
            return a;
        }
        break;
    case 0x20:
        if (scaled & 0x20) {
            return a;
        }
        break;
    }
    return a;
}

void Class_800683D4::fn_80068728(const char* fx)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 35 of 67 instructions differ
    // (ours has 3 fewer), starting before the call to PSMTX44Identity.
    Mat m;
    PSMTX44Identity(m.unk0);
    Class_80107BB0_Vec4 cells(fn_8014A850(this));
    unk1C8.fn_800FE22C(fx, &cells, 1, this, &m, fn_80084FBC(), 7);
}

int Class_800683D4::fn_80068834(float r, const Vec& p, const void* msg, int a)
{
    Class_8017D3F8_Vec found(0);
    int n = fn_8014949C((Class_8017D3F8*)lbl_803C020C->things, p, r, found);
    for (int i = 0; i < n; i++) {
        Class_80149CAC* o = (Class_80149CAC*)(Struct_80149CAC*)found[i];
        if (!a) {
            o->fn_8014A464(msg);
        } else if (o->fn_8014A2D8()) {
            o->fn_8014A464(msg);
        }
    }
    return n != 0;
}

static inline float fn_80068980_inline(const Vec& a, const Vec& b)  // the squared distance
{
    float x = a.unk0 - b.unk0;
    float y = a.unk4 - b.unk4;
    float z = a.unk8 - b.unk8;
    return (y * y) + (x * x) + z * z;
}

void Class_800683D4::fn_80068980()
{
    // NON-MATCHING: 20 of 136 instructions differ, starting before the call to fn_800FCC50.
    float a = 1.0f;
    Vec c = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0();
    Vec p = ((Class_80149CAC*)lbl_803C020C->playerCritter)->fn_8014A2F0();
    Vec m = fn_8014A2F0();
    float l = (m - c).fn_80194800_inline2();
    if (l < fn_80068980_inline(p, c)) {
        float h0 = fn_800FCC50(p - c);
        float h1 = fn_800FCC50(m - c);
        float t = fn_80194800_inline7(h1 - h0, -3.1415927f, 3.1415927f);
        float ang = fabs(t);
        float fov = ((Class_80068980_Camera*)lbl_803C020C->cameraStack->fn_800F681C())->fn_v21();
        a = ang * fov * 0.017453292f * 0.5f + 0.5f;
    }
    if (1.0f > a) {
        unk138->unk1B0 |= 0x40000000;
    } else {
        unk138->unk1B0 &= ~0x40000000;
    }
    unk224 = a;
}

void Class_800683D4::fn_801916B8()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 52 of 291 instructions differ (ours has 1 more), starting before the call to
    // Class_800683D4::fn_80068070.
    if (!unk260 && unk134->unk1C8) {
        fn_80068980();
    }
    if (lbl_803BFEAC.fn_80183234_inline() && unk288) {
        unk288->fn_80087B0C(-1);
    }
    switch (fn_80191314()) {
    case 6:
    default: {
        if (unk22C < 99999999) {
            fn_80069340();
        }
        if (unk268) {
            unk268->fn_80144AD0(fn_8014A2F0());
            unk268->fn_80144AFC(fn_8014A37C());
        } else if (unk134->unk614) {
            unk268 = fn_8014458C(unk134->unk614, 0x30, 0);
            float d = unk134->unk190;
            if (5.0f < d) {
                d = 5.0f;
            }
            unk268->fn_80144A68(d);
            unk268->fn_80144A94(unk134->unk190);
            unk268->fn_80144AD0(fn_8014A2F0());
            unk268->fn_80144AFC(fn_8014A37C());
            unk268->fn_80144AC0(0.5f);
            unk268->fn_80144AC8(0.5f);
            unk268->fn_80144B28();
        }
        fn_80068070();
        Vec c = ((Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0();
        Vec m = fn_8014A2F0();
        float r = unk134->unk10C;
        if (r == 0.0f || ((c.unk0 - m.unk0) * (c.unk0 - m.unk0)) + ((c.unk8 - m.unk8) * (c.unk8 - m.unk8)) +
                                  (c.unk4 - m.unk4) * (c.unk4 - m.unk4) <
                              r * r) {
            unk210 = 0.0f;
        } else {
            unk210 += 1.0f / 60.0f;
            if (2.0f <= unk210 && unk1C8.fn_800FE5E0() && unk13C && unk13C->fn_8006A808()) {
                fn_80066F58();
                return;
            }
        }
        unk10_b = 8;
        fn_80065CA8_inline(this, 0);
        break;
    }
    case 8:
        if (unk138) {
            unk138->fn_800F1F80(0.0f, lbl_8038AE7C);
            unk138->fn_800F2A58();
            if (unk134->unkF0) {
                fn_v21();
            }
        }
        unk10_b = 6;
        fn_80065CA8_inline(this, 1);
        break;
    }
}

void Class_800683D4::fn_800FDADC(int bone, Struct_800FDADC* out)
{
    // NON-MATCHING: 33 of 112 instructions differ (ours has 1 fewer), starting before the call to
    // Class_800F0F28::fn_800F40F0.
    switch (bone) {
    default:
        unk138->fn_800F40F0(bone, out);
        break;
    case 0x10001: {
        Vec d;
        Vec* p = new (&out->unk50) Vec;
        if (p) *p = unk1F0;
        d = unk1FC;
        out->unk40 = fn_800FCBB8(d, 0.0f);
        out->unk60.fn_80194800_inline4(1.0f, 1.0f, 1.0f);
        out->unk6C = 1;
        out->unk70 = 0;
        break;
    }
    case 0x10002:
        out->unk50 = unk138->fn_800F52B8(lbl_80065CA8_0);
        out->unk50.unk8 += unk20C;
        out->unk40 = Quat(0.0f, 0.0f, 0.0f, 1.0f);
        out->unk60.fn_80194800_inline4(1.0f, 1.0f, 1.0f);
        out->unk6C = 1;
        out->unk70 = 0;
        break;
    case 0:
        out->unk6C = 0;
        out->unk70 = 0;
        break;
    }
}

void Class_800683D4::fn_800FDA80(Class_80133938* r)
{
    unk1E0.push_back(r);
}

// A self-relative pointer to what it points to
static inline const char* fn_80069340_inline(const void* p)
{
    return (const char*)p + *(const int*)p;
}

void Class_800683D4::fn_80069340()
{
    // NON-MATCHING: 142 of 220 instructions differ (ours has 1 fewer), starting before the call to
    // Class_800F0F28::fn_800F5468.
    if (--unk254 < 0) {
        unk254 = 0;
    }
    if (unk24C == 0) {
        if (unk254) {
            unk24C = 1;
        }
    } else if (unk24C == 1) {
        unsigned int n = *(const int*)fn_80069340_inline(fn_80069340_inline((const char*)unk138->unk40 + 0xC));
        for (int i = 0; i < n; i++) {
            Struct_8013F730* sh = (Struct_8013F730*)unk138->fn_800F5468(i);
            if (!sh) {
                return;
            }
            static Struct_8013F730 lbl_802CB30C;
            lbl_802CB30C.unk0 = 1;
            lbl_802CB30C.unk4 = 3;
            lbl_802CB30C.unk8.unk0 = Vec(lbl_80389154.unk0, lbl_80389154.unk4, lbl_80389154.unk8);
            lbl_802CB30C.unk8.unkC = lbl_802CB30C.unk8.unk18 = lbl_802CB30C.unk8.unk24 = Vec(lbl_80389164);
            lbl_802CB30C.unk8.unk30 = 0.0f;
            lbl_802CB30C.unk8.unk0.unk0 = 1.0f;
            lbl_802CB30C.unk8.unk0.unk4 = 1.0f;
            lbl_802CB30C.unk8.unk0.unk8 = 1.0f;
            lbl_802CB30C.unk3C = 0;
            lbl_802CB30C.unk40 = 1.0f;
            lbl_802CB30C.unk44 = 0;
            lbl_802CB30C.unk48 = 0.5f;
            lbl_802CB30C.unk4C = 0;
            lbl_802CB30C.unk50 = 500;
            lbl_802CB30C.unk54 = 2;
            lbl_802CB30C.unk58[0] = sh->unk58[0];
            lbl_802CB30C.unk58[0].unk10 = 0;
            lbl_802CB30C.unk58[0].unkC = 0.0f;
            (*(lbl_802CB30C.unk58 + 0)).unk8 = 30.0f;
            lbl_802CB30C.unk58[0].unk0 = 0;
            lbl_802CB30C.unk58[0].unk4 = sh->unk58[0].unk4;
            lbl_802CB30C.unk58[1].fn_8013FFBC_inline2();
            (*(lbl_802CB30C.unk58 + 1)).unk10 = 0;
            lbl_802CB30C.unk58[1].unkC = 0.0f;
            lbl_802CB30C.unk58[1].unk8 = 30.0f;
            lbl_802CB30C.unk58[1].unk0 = 1;
            lbl_802CB30C.unk58[1].unk4 = Struct_8013FFBC_Ptr("fx_textures/flash_0000.tif");
            Struct_8013F730* n = new Struct_8013F730(lbl_802CB30C);
            unk138->fn_800F53CC(i, n);
        }
        unk24C++;
    } else if (!unk254) {
        unk138->fn_800F53DC();
        unk24C = 0;
    }
}

void Class_800683D4::fn_800696B0()
{
    if (unk1D4.fn_800FE5E0() && unk134 && strlen(unk134->unk224)) {
        const char* name = unk134->unk224;
        Class_80107BB0_Vec4 cells(fn_8014A850(this));
        unk1D4.fn_800FE22C(name, &cells, 0, this, 0, Class_80191558::unk8, 8);
    }
}

void Class_8006BB78::fn_80006220(Class_800683D4* c, const Struct_8006C170* desc)
{
}

void Class_8006BB78::fn_8006A7FC(const int* msg)
{
}

void Class_8006BB78::fn_8006A800()
{
}

void Class_8006BB78::fn_8006A804(Struct_8014A904* s)
{
}

int Class_8006BB78::fn_8006A808()
{
    return 1;
}

void Class_8006BB78::fn_8006A810()
{
}

void Class_8006BB78::fn_8006A814(const Vec& v)
{
    unk0 = v;
}

Class_80149CAC* Class_8006BB78::fn_80006208()
{
    return 0;
}

int Class_800683D4::fn_8006A838()
{
    return unk188;
}

float Class_800683D4::fn_8006A840()
{
    return unk264;
}

const Class_80039DD0* Class_800683D4::fn_v19()
{
    return &unk164;
}

Struct_800683D4_Params* Class_800683D4::fn_8006A850()
{
    return unk134;
}

Quat Class_800683D4::fn_8014A354() const
{
    return unk148;
}

Class_800F0F28* Class_800683D4::fn_8006A884()
{
    return unk138;
}

Class_800F0F28* Class_800683D4::fn_8006A88C()
{
    return unk138;
}

int Class_800683D4::fn_8006A894()
{
    return unk18C;
}

int Class_800683D4::fn_8006A89C()
{
    return unk190;
}

Vec Class_800683D4::fn_8014A37C() const
{
    if (unk13C) {
        return unk13C->unk0;
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

Class_800E8328* Class_800683D4::fn_8006A8E4(int i)
{
    return unk26C[i].get();
}

int Class_800683D4::fn_8014A3B4()
{
    return (int)unk280.fn_801960B8_inline2();
}

void Class_800683D4::fn_8006A90C(Class_80149CAC* o)
{
    unk280 = o;
}

int Class_800683D4::fn_8006A980()
{
    return unk1B8;
}

void Class_800683D4::fn_8006A988(int a)
{
    unk1B8 = a;
}

int Class_800683D4::fn_8006A990()
{
    return unk250;
}

void Class_800683D4::fn_8006A998(int a)
{
    unk250 = a;
}

int Class_800683D4::fn_8006A9A0()
{
    return unk258;
}

int Class_800683D4::fn_8006A9A8()
{
    return unk25C;
}

void Class_800683D4::fn_8006A9B0(int a)
{
    unk260 = a;
}

int Class_800683D4::fn_8006A9B8()
{
    return unk260;
}

float Class_800683D4::fn_8006A9C0()
{
    return unk144;
}

void Class_800683D4::fn_8006A9C8(float a)
{
    unk20C = a;
}

float Class_800683D4::fn_8006A9D0()
{
    return unk20C;
}

int Class_800683D4::fn_8006A9D8()
{
    return unk23C;
}

void Class_800683D4::fn_8006A9E0(int a)
{
    unk23C = a;
}

void Class_800683D4::fn_8006A9E8(Class_80086B44* a)
{
    unk288 = a;
}

Class_80086B44* Class_800683D4::fn_8006A9F0()
{
    return unk288;
}

float Class_800683D4::fn_8006A9F8()
{
    return unk220;
}

void Class_800683D4::fn_8006AA00(float a)
{
    unk220 = fabs(a);
}

int Class_800683D4::fn_8006AA0C()
{
    return unk214;
}

void Class_800683D4::fn_8006AA14(int a)
{
    unk254 = a;
}

int Class_800683D4::fn_8006AA1C()
{
    if (0 < unk254) {
        return 1;
    }
    return 0;
}

int Class_800683D4::fn_8006AA34()
{
    return unk254;
}

void Class_800683D4::fn_8006AA3C()
{
    unk28C = 1;
}

void Class_800683D4::fn_8006AA48()
{
    unk28C = 0;
}

float Class_800683D4::fn_8006AA54()
{
    return unk228;
}

void Class_800683D4::fn_8006AA5C(int a)
{
    fn_8006B58C(-a);
}

int Class_800683D4::fn_8006AA80()
{
    return unk22C;
}

void Class_800683D4::fn_8006AA88(float a)
{
    unk230 = a;
}

float Class_800683D4::fn_8006AA90()
{
    return unk230;
}

void Class_800683D4::fn_8006AA98(int n)
{
    fn_8006B868(-n);
}

int Class_800683D4::fn_8006AABC()
{
    return unk240;
}

void Class_800683D4::fn_8006AAC4()
{
    unk240 = 0;
}

int Class_800683D4::fn_8006AAD0()
{
    return unk234;
}

void Class_800683D4::fn_8006AAD8(int a)
{
    unk234 = a;
}

float Class_800683D4::fn_8006AAE0()
{
    return unk224;
}

void Class_800683D4::fn_8006AAE8(float a)
{
    unk224 = a;
}

Class_801960B8* Class_800683D4::fn_8006AAF0()
{
    return unk17C.unk0;
}

int Class_800683D4::fn_8006AAF8()
{
    return unk184;
}

void Class_800683D4::fn_8006AB00(int a)
{
    unk208 = a;
}

int Class_800683D4::fn_8006AB08()
{
    return unk208;
}

int Class_800683D4::fn_8014A2D8()
{
    // An empty function
}

int Class_800683D4::fn_80133928()
{
    return 1;
}

void Class_800683D4::fn_v02(Class_80107BB0_Vec4& out)
{
    Struct_800FB90C id = fn_8014A850(this);
    Class_80107BB0_Vec4 cells;
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    out = cells;
}

void Class_800683D4::fn_8006AC28(void* model)
{
    if (!model) {
        return;
    }
    float t = 0.0f;
    int anim = 0;
    unsigned long flags;
    if (unk138) {
        anim = unk190;
        flags = unk138->fn_800F4F2C();
        t = unk138->fn_800F4FBC();
        if (unk138) {
            delete unk138;
        }
    }
    unk138 = new Class_800F0F28(model, Class_80191558::unk8);
    if (unk138) {
        if (anim) {
            unk138->fn_800F13A0(anim, flags);
            Class_800F0F28* a = unk138;
            a->fn_800F4F40(t * a->fn_800F4FF4());
        }
        fn_8006B98C();
    }
}

void Class_800683D4::fn_8006ACF8(Class_8006BB78* c, int a)
{
    unk13C = c;
    if (a) {
        Struct_8006C170 d;
        unk13C->fn_80006220(this, &d);
    }
}

void Class_800683D4::fn_8006AD64(float a)
{
    unk144 = a;
    fn_v21();
}

void Class_800683D4::fn_8006AD9C(Mat& m)
{
    unk148.fn_8018DC18(m);
    const Vec& p = unk158;
    m.unk0[3][0] = p.unk0;
    m.unk0[3][1] = p.unk4;
    m.unk0[3][2] = p.unk8;
}

void Class_800683D4::fn_8006ADEC(Mat& m)
{
    unk148.fn_8018DC18(m);
    const Vec& p = unk158;
    m.unk0[3][0] = p.unk0;
    m.unk0[3][1] = p.unk4;
    m.unk0[3][2] = p.unk8;
    fn_801953FC(m, unk144);
}

// Out of its frame, without the position
static inline Vec fn_8014A8DC_inline(const Class_800683D4* c, const Vec& p)
{
    Vec a = p * c->unk144;
    Vec r;
    c->unk148.fn_8018E92C(a, r);
    return r;
}

Vec Class_800683D4::fn_8014A8DC(const Vec& p) const
{
    return fn_8014A8DC_inline(this, p) + unk158;
}

void Class_800683D4::fn_8006AEFC(int anim, int mode)
{
    if (!unk138) {
        unk18C = anim;
        return;
    }
    bool keep = false;
    float t = 0.0f;
    if (mode & 2) {
        if (unk18C == anim) {
            return;
        }
        if (fn_800D4300(unk18C, anim)) {
            keep = true;
            t = unk138->fn_800F4FBC();
        }
    }
    unk18C = anim;
    int res = unk134->unk254[anim];
    if (res) {
        unk190 = res;
        unk138->fn_800F13A0(res, mode);
        if (keep) {
            Class_800F0F28* a = unk138;
            a->fn_800F4F40(t * a->fn_800F4FF4());
        }
    }
    fn_80067EC0(fn_800D2588(unk134, anim), mode >> 1 & 1);
}

void Class_800683D4::fn_8006AFF4(int anim, int sound, int mode)
{
    if (!unk138) {
        unk18C = 0xAB;
        return;
    }
    bool keep = false;
    float t = 0.0f;
    if (mode & 2) {
        if (unk190 == anim) {
            return;
        }
        t = unk138->fn_800F4FBC();
        keep = true;
    }
    unk18C = 0xAB;
    if (anim) {
        unk190 = anim;
        unk138->fn_800F13A0(anim, mode);
        if (keep) {
            Class_800F0F28* a = unk138;
            a->fn_800F4F40(t * a->fn_800F4FF4());
        }
    }
    fn_80067EC0((const Struct_801500D4_Data*)sound, mode >> 1 & 1);
}

// The position of a bone of its model
static inline Vec fn_8006B0C8_inline(Class_800F0F28* m, const char* bone, int s, float time)
{
    return m->fn_800F0F28(time, bone, s);
}

void Class_800683D4::fn_8006B0C8(const Vec& p, const char* bone, const Vec& to, const Quat& rot,
                                 Struct_80132914_Zone* cell)
{
    // NON-MATCHING: the original has `mr r3, r29` where ours has `addi r3, r1, 0x18` near the call
    // to Class_800F0F28::fn_800F0F28.
    fn_8014A62C(this, p, cell);
    unk148 = rot;
    Vec o;
    if (bone && unk138 && unk190) {
        o = fn_8006B0C8_inline(unk138, bone, unk190, unk138->fn_800F4F54());
        unk148.fn_8018E92C(o, o);
    } else {
        o.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
    unk158 = to - o;
    fn_v21();
}

void Class_800683D4::fn_8006B21C(float t, const Vec& a, const char* bone, const Vec& c, const Quat& rot)
{
    // NON-MATCHING: the original has `mr r3, r29` where ours has `addi r3, r1, 0x18` near the call
    // to Class_800F0F28::fn_800F0F28.
    fn_8014A5B8(this, a);
    unk148 = rot;
    Vec o;
    if (bone && unk138 && unk190) {
        o = fn_8006B0C8_inline(unk138, bone, unk190, unk138->fn_800F4F54() + t * unk138->fn_800F4EC4());
        unk148.fn_8018E92C(o, o);
    } else {
        o.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
    unk158 = c - o;
    fn_v21();
}

void Class_800683D4::fn_8006B390(const Vec& d)
{
    unk158 += d;
    const Vec& q = unk7C;
    fn_8014A5B8(this, q + d);
    fn_v21();
}

void Class_800683D4::fn_8006B444(float damage)
{
    if (damage < 0.0f) {
        unk228 = 0.0f;
        return;
    }
    unk228 = damage;
}

void Class_800683D4::fn_8006B464(int a)
{
    if (this != lbl_803C020C->playerCritter || !lbl_803BE56C) {
        unk22C = a;
        float k = 1.0f;
        if (this == lbl_803C020C->playerCritter) {
            k = g_pMissionTracker->fn_80093A94_inline();
        }
        if (a < 1) {
            unk22C = 0;
        }
        if ((float)unk22C > k * (float)fn_800D4448(unk134)) {
            unk22C = (int)(k * (float)fn_800D4448(unk134));
        }
    }
}

int Class_800683D4::fn_8006B58C(int a)
{
    float k = 1.0f;
    if (this != lbl_803C020C->playerCritter ||
        (k = g_pMissionTracker->fn_80093A94_inline(), !lbl_803BE56C)) {
        unk22C -= a;
        if (unk22C < 1) {
            unk22C = 0;
        }
        if (this == lbl_803C020C->playerCritter) {
            float c = (float)unk22C;
            float m = (float)unk134->unk198 * k;
            if (c > m) {
                unk22C = (int)m;
            }
        }
    }
    return unk22C;
}

void Class_800683D4::fn_8006B668()
{
    float k = 1.0f;
    if (this == lbl_803C020C->playerCritter) {
        k = g_pMissionTracker->fn_80093A94_inline();
    }
    unk22C = (int)((float)unk134->unk198 * k);
}

float Class_800683D4::fn_8006B6E8(float a)
{
    float k = 1.0f;
    if (this == lbl_803C020C->playerCritter) {
        k = g_pMissionTracker->fn_80093A94_inline2();
    }
    float h = unk230 + a;
    unk230 = h;
    if (0.0f > h) {
        unk230 = 0.0f;
    } else {
        float m = (float)unk134->unk1BC * k;
        if (h > m) {
            unk230 = m;
        }
    }
    return unk230;
}

void Class_800683D4::fn_8006B784()
{
    float k = 1.0f;
    if (this == lbl_803C020C->playerCritter) {
        k = g_pMissionTracker->fn_80093A94_inline2();
    }
    unk230 = (float)unk134->unk1BC * k;
}

float Class_800683D4::fn_8006B7F0()
{
    float k = 1.0f;
    if (this == lbl_803C020C->playerCritter) {
        k = g_pMissionTracker->fn_80093A94_inline2();
    }
    return (float)unk134->unk1BC * k;
}

void Class_800683D4::fn_8006B858(int a)
{
    unk238 = a;
}

int Class_800683D4::fn_8006B860()
{
    return unk238;
}

int Class_800683D4::fn_8006B868(int n)
{
    return unk244 += n;
}

void Class_800683D4::fn_8006B87C(int n)
{
    unk244 = n;
}

int Class_800683D4::fn_8006B884()
{
    return unk244;
}

void Class_800683D4::fn_8014A464(const void* e)
{
    if (unk13C) {
        unk13C->fn_8006A7FC((const int*)e);
    }
}

void Class_800683D4::fn_8006B8CC(Vec* p, Vec* d)
{
    if (p) {
        *p = unk1F0;
    }
    if (!d) {
        return;
    }
    *d = unk1FC;
}

void Class_800683D4::fn_8006B918(const Vec* p, const Vec* d)
{
    if (p) {
        unk1F0 = *p;
    }
    if (!d) {
        return;
    }
    unk1FC = *d;
}

void Class_800683D4::fn_8006B964()
{
    unk1C8.fn_800FE3B8(1);
}

void Class_800683D4::fn_8006B98C()
{
    if (unk138) {
        unk138->fn_800F1F80(0.0f, lbl_8038AE7C);
        unk138->fn_800F2A58();
        if (unk134->unkF0) {
            fn_v21();
        }
    }
}

int Class_800683D4::fn_800FDAD4(const char* name)
{
    if (strcmp(name, lbl_80065CA8_6) == 0) {
        return 0x10001;
    }
    if (strcmp(name, lbl_80065CA8_7) == 0) {
        return 0x10002;
    }
    if (unk138) {
        return unk138->fn_800F0768(name);
    }
    return 0;
}

void Class_800683D4::fn_800FDAEC(Mat& m)
{
    unk148.fn_8018DC18(m);
    const Vec& p = unk158;
    m.unk0[3][0] = p.unk0;
    m.unk0[3][1] = p.unk4;
    m.unk0[3][2] = p.unk8;
    fn_801953FC(m, unk144);
}

void Class_800683D4::fn_800FDA84(Class_80133938* r)
{
    std::vector<Class_80133938*>::iterator it = std::find(unk1E0.begin(), unk1E0.end(), r);
    if (it != unk1E0.end()) {
        unk1E0.erase(it);
    }
}

float Class_800683D4::fn_8014A3BC()
{
    return unk144 * unk134->unkF4;
}

float Class_800683D4::fn_8013384C()
{
    return unk134->unk108;
}

Class_8006BB78::Class_8006BB78() : unk0(0.0f, 0.0f, 0.0f)
{
}

Class_8006BB78::~Class_8006BB78()
{
}

void Class_800683D4::fn_8006BBD4(Class_800E8328* gun, int i)
{
    unk26C[i].reset(gun);
}

int Class_800683D4::fn_8006BC38(int a)
{
    unk290 = a;
    return 0;
}

void Class_800683D4::fn_8006BC44()
{
    Class_800FE1A0* fx = &unk1D4;
    if (!fx->fn_800FE5E0()) {
        fx->fn_800FE3B8(0);
        fx->fn_800FDDC8();
    }
}

int Class_800683D4::fn_8006BC90()
{
    if (unk130) {
        return unk130->fn_80065C74();
    }
    return 1;
}

// The animation names, by number, and the animation each one falls back to (-1: none)
// (jackmain/species.cpp looks them up)
struct Struct_80229B04 {
    const char* unk0;
    int unk4;
};

extern const Struct_80229B04 lbl_80229B04[];
const Struct_80229B04 lbl_80229B04[] = {
    {"initial", 0},
    {"idle", 1},
    {"idle_1", 2},
    {"idle_2", 3},
    {"idle_3", 4},
    {"idle_4", 5},
    {"idle_5", 6},
    {"idle_6", 7},
    {"idle_transition", 8},
    {"idle_sword", 9},
    {"idle_damage", 10},
    {"idle_reset_damage", 11},
    {"fidget", 12},
    {"fidget_1", 13},
    {"fidget_2", 14},
    {"fidget_3", 15},
    {"fidget_4", 16},
    {"fidget_5", 17},
    {"fidget_6", 18},
    {"fidget_7", 19},
    {"fidget_8", 20},
    {"fidget_9", 21},
    {"fidget_10", 22},
    {"fidget_11", 23},
    {"fidget_12", 24},
    {"fidget_13", 25},
    {"fidget_14", 26},
    {"fidget_15", 27},
    {"fidget_16", 28},
    {"rare_fidget", 1},
    {"rare_fidget_1", 1},
    {"rare_fidget_2", 1},
    {"rare_fidget_3", 1},
    {"fidget_damage", 1},
    {"fidget_damage_1", 1},
    {"fidget_damage_2", 1},
    {"fidget_damage_3", 1},
    {"walk_sword", 40},
    {"jog_sword", 40},
    {"run_sword", 40},
    {"walk", 40},
    {"jog", 40},
    {"run", 40},
    {"stalk", 40},
    {"jumpland_standing", 44},
    {"jumpland_walk", 45},
    {"jumpland_run", 46},
    {"slide", -1},
    {"walk_backwards", 48},
    {"run_backwards", 48},
    {"tilt_f", 50},
    {"tilt_b", 51},
    {"tilt_l", 52},
    {"tilt_r", 53},
    {"take_off", 54},
    {"stand_up", 55},
    {"birth", 56},
    {"hidden", 57},
    {"burrow", 58},
    {"slash_front_1", 59},
    {"slash_front_2", 60},
    {"slash_front_3", 61},
    {"slash_front_4", 62},
    {"slash_front_03", 63},
    {"slash_front_04", 64},
    {"slash_right_1", 65},
    {"slash_right_2", 66},
    {"slash_left_1", 67},
    {"slash_left_2", 68},
    {"slash_behind_1", 69},
    {"slash_behind_2", 70},
    {"att_djump_begin", 71},
    {"att_djump_idle", 72},
    {"att_djump_end", 73},
    {"att_jump", 74},
    {"att_jump_swipe", 75},
    {"att_jump_chop", 76},
    {"attack_overhead_1", 77},
    {"attack_overhead_2", 78},
    {"attack_overhead_3", 79},
    {"attack_overhead_4", 80},
    {"roll", 81},
    {"guard", 82},
    {"guard_01", 83},
    {"guard_02", 84},
    {"guard_break", 85},
    {"guard_reset", 86},
    {"damage_01", 87},
    {"jump", 88},
    {"jump_standing", 89},
    {"superjump", -1},
    {"fall", 91},
    {"fall_attack", -1},
    {"jump_start", 93},
    {"jump_fall", -1},
    {"jump_fall_idle", 95},
    {"roll", 96},
    {"fall_big", -1},
    {"hover", -1},
    {"death_backward", 99},
    {"death_sudden", 100},
    {"death_ground", 101},
    {"death_fall", 102},
    {"death", 103},
    {"run_begin", -1},
    {"run_end", -1},
    {"sidestep_left", -1},
    {"sidestep_right", -1},
    {"ball", -1},
    {"crash", 109},
    {"crash_idle", 110},
    {"crash_recover", 111},
    {"ouch", 112},
    {"ouch_1", 113},
    {"ouch_2", 114},
    {"ouch_3", 115},
    {"ouch_4", 116},
    {"ouch_5", 117},
    {"ouch_6", 118},
    {"ouch_1r", 119},
    {"ouch_1l", 120},
    {"ouch_1b", -1},
    {"damage_01", 122},
    {"shoot_middle", 123},
    {"shoot_middle_1", 124},
    {"shoot_middle_2", 125},
    {"shoot_middle_3", 126},
    {"shoot_middle_f", 127},
    {"shoot_middle_b", 128},
    {"shoot_middle_l", 129},
    {"shoot_middle_r", 130},
    {"attack_gun_prep", 131},
    {"attack", 132},
    {"attack_1", 133},
    {"attack_2", 134},
    {"attack_3", 135},
    {"attack_4", 136},
    {"attack_5", 137},
    {"attack_6", 138},
    {"attack_7", 139},
    {"attack_8", 140},
    {"attack_9", 141},
    {"attack_10", 142},
    {"attack_11", 143},
    {"attack_12", 144},
    {"attack_idle_1", 145},
    {"attack_idle_2", 146},
    {"attack_idle_3", 147},
    {"attack_recover_1", 148},
    {"attack_recover_2", 149},
    {"attack_recover_3", 150},
    {"attack_prep_1", 151},
    {"attack_prep_2", 152},
    {"attack_prep_3", 153},
    {"open_mouth_idle", 154},
    {"close_mouth", 155},
    {"grow", 156},
    {"shrink", 157},
    {"jump_off", 158},
    {"eject", 159},
    {"float", 160},
    {"fly", 161},
    {"fly_forward", -1},
    {"dive", -1},
    {"use", 164},
    {"celebrate", 165},
    {"celebrate_1", 166},
    {"celebrate_2", 167},
    {"angry", 168},
    {"trance_1", 169},
    {"getup_1", 170},
    {"resource", -1},
    {"recoil", 172},
    {"recoil_l", 173},
    {"recoil_r", 174},
    {"idle_reset", 175},
    {"idle_reset_sword", 176},
    {"sheath", 177},
    {"shuffle", 178},
    {"climb", 179},
    {"climb_mount", 180},
    {"climb_dismount", -1},
    {"climb_idle", -1},
    {"climbdown", 183},
    {"climbdown_mount", -1},
    {"climbdown_dismount", -1},
    {"climbdown_slide", -1},
    {"idle_sh", -1},
    {"idle_sword_sh", -1},
    {"triplejump_begin", -1},
    {"triplejump_idle", -1},
    {"triplejump_end", -1},
    {"bow_idle", -1},
    {"bow_draw", -1},
    {"bow_flex", -1},
    {"bow_aim", -1},
    {"bow_shoot", -1},
    {"bow_putaway", -1},
    {"dodge_back", 198},
    {"dodge_right", -1},
    {"dodge_left", -1},
    {"dodge_forward", -1},
    {"strafe_right", -1},
    {"strafe_left", -1},
    {"strafe_forward", -1},
    {"strafe_back", -1},
    {"strafe_idle", -1},
    {"block", 207},
    {"block_1", -1},
    {"block_2", -1},
    {"block_3", -1},
    {"att_block", 211},
    {"guard_deflect_vert", -1},
    {"guard_deflect_horiz", -1},
    {"guard_deflect_l", -1},
    {"guard_deflect_r", -1},
    {"guard_deflect_lrear", -1},
    {"guard_deflect_rrear", -1},
    {"knockdown", -1},
    {"knockdown_idle", -1},
    {"knockdown_land", -1},
    {"switch", -1},
    {"key", -1},
    {"meditate_begin", -1},
    {"meditate_idle", -1},
    {"meditate_end", -1},
    {"turn", -1},
    {"fidget_hat_begin", -1},
    {"fidget_hat_idle", -1},
    {"fidget_hat_end", -1},
    {"ouch_front", -1},
    {"ouch_front_sword", -1},
    {"ouch_rear", -1},
    {"ouch_rear_sword", -1},
    {"ouch_run", -1},
    {"ouch_run_sword", -1},
    {"charge_up", -1},
    {"charge", -1},
    {"charge_end", -1},
};

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
