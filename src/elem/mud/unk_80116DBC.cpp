#pragma implementation "unk_80116DBC.h"
#line 2 "c:/ad/jack/src/elem/mud/unk_80116DBC.cpp"
// The engine's node types (see elem/mud/unk_80116DBC.h). Nodes read their attributes from unk8
// and mark themselves dirty when they change an output; most follow a transform. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include <algorithm>
#include "elem/mud/unk_80116DBC.h"
#include "elem/mud/unk_80119DF0.h"
#include "elem/unk_8015EC1C.h"
#include "elem/mud/unk_8011FDF4.h"
#include "elem/mud/pcomponents.h"
#include "elem/mud/unk_8013864C.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/unk_80149CAC.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"

// The shadow texture size (elem/mud/unk_8013864C.h), and an unreferenced zero word after it
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const int lbl_803C25D0 = 0x10;
extern const int lbl_803C25D4 = 0;

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void PSMTX44Identity(float m[4][4]);

// What a node's init gets
struct Struct_80110F74 {
    void* unk0;  // a body (for body emitters)
    char unk4[0x4];
    Class_80107BB0_Vec4 unk8;  // the cells
    char unk14[0x4];
    Class_80111804* unk18;   // the allocator
};

// The sim (elem/mud/sim.h): what the nodes use of it
struct Struct_80116DBC_Sim {
    char unk0[0x5C];
    char unk5C[0x58];  // the level name
    class Class_800F67EC* unkB4;  // the camera stack
    char unkB8[0xC];
    Class_80149CAC* unkC4;  // the player
    char unkC8[0x4];
    Class_80182020 unkCC;   // the puppet masters
    class Class_800FE7E4* unkD4;  // the fader
    struct {
        char unk0[0x60];
        void* unk60;  // the cell graph
    }* unkD8;
    struct {
        char unk0[0x8];
        void* unk8;   // where the player starts
        char unkC[0x4];
        void* unk10;  // where the level switch goes
    }* unkDC;
    char unkE0[0x4];
    class Class_8011E3A0_Help* unkE4;
};

extern Struct_80116DBC_Sim* lbl_803C020C;
Class_80107BB0_Vec4 fn_80107BB0(Class_80110DEC* n);  // the cells a node is in (elem/mud/unk_80107BB0.cpp)
void fn_80195D10(const Mat& m, const Vec& in, Vec4& out);

// The transform expressions (elem/unk_8016F4A0.cpp)
void fn_8016F504(const Struct_80110DEC_Type* type, const float* pos, const float* rot, const float* scale, void* out);
void fn_8016F6C4(const Struct_80110DEC_Type* type, Class_8011BA24_Base* ctx, const float* pos, const float* rot,
                 const float* scale, void* out);
void fn_8016F7FC(const Struct_80110DEC_Type* type, Class_8011BA24_Base* ctx, const float* attrs, Mat& out);
Quat fn_80185EF4(const Vec& euler, int order);  // a rotation from angles
Vec& fn_80186538(Vec& out, const Vec4& q, int order);       // angles from a rotation
int fn_80196058(const Mat& a, const Mat& b);                // equal
float fn_8019412C(float lo, float hi);                      // a random number
void fn_8018A2F8(const int* ops, const Vec* in, int nIn, Vec* out, int nOut);  // an expression
void fn_80186864(int n, float* values, int a, float* out, float* out2, int flag);    // combines

class Class_800F60D0_Camera;
class Class_800F67EC {
public:
    Class_800F60D0_Camera* fn_800F681C();  // the top camera
};

// Shared variables (elem/mud/unk_80140190.cpp)
struct Struct_80141108 {
    float unk0;  // value
    char unk4[0x4];
    Class_80182020* unk8;  // the handles on it
};
Struct_80141108* fn_80141108(const char* name);
void fn_801425D4(Struct_80141108* v, Class_8011B670_Base* h);
void fn_80140F24(Struct_80141108* v, void* h);
void fn_80140FD8(Struct_80141108* v);  // tells the handles


// Animations (elem/unk_8014458C.cpp)
class Class_8014458C {
public:
    virtual void fn_v01();
    virtual void fn_v02(float a, float b, float c, float d);  // color
    virtual void fn_v03();
    virtual void fn_v04(float a);
    virtual void fn_v05();
    virtual void fn_v06(float speed);
    virtual void fn_v07(float a);
    virtual void fn_v08(float t);
    virtual void fn_v09(float t);
    virtual void fn_v0A(float a);
    virtual void fn_v0B(float a);
    virtual void fn_v0C(const Vec& p);
    virtual void fn_v0D();
    virtual void fn_v0E();
    virtual void fn_v0F(float t);
    virtual void fn_v10();  // stops
    virtual int fn_v11();   // playing
    virtual void fn_v12();
    virtual void fn_v13();
    virtual void fn_v14();
    virtual void fn_v15();
    virtual void fn_v16();
    virtual void fn_v17();  // deletes it
};
struct Struct_801500D4_Data;
class Class_800F04A4;
Class_8014458C* fn_8014458C(const Struct_801500D4_Data* anim, unsigned long flags, Class_800F04A4* c);
class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long type, Class_8013EA5C* a);  // a resource
inline void* fn_8006CAE0(const char* name, Class_8013EA5C* a);  // a sound (defined at the end)

// A self-relative pointer, and one that can be null (1)
static inline const char* fn_8011D84C_inline2(const int* off)
{
    return (const char*)off + *off;
}

static inline const char* fn_8011D84C_inline(const int* off)
{
    return *off == 1 ? 0 : fn_8011D84C_inline2(off);
}

Struct_80132914_Zone* fn_80143410(Struct_80116DBC_Sim* sim, const Struct_800FB90C* cell);

// The particle system and what it draws with (elem/mud/particlething.cpp, unk_80130518.cpp)
class Class_80130DB4;
class Class_801320B0 {
public:
    Class_801320B0(void* graph);
    int fn_8013214C(int a, int n);
    void fn_801321D0(Class_801201F0* c);
    void fn_801321EC();
    void fn_801322C4(Class_801201F0* c);

    char unk0[0x90];
    struct {
        short unk0[4];
        short unk8;
        short unkA;
        void (*unkC)(void*, int);
    }* unk90;
};

class Class_8011F1C0 : public Class_80149CAC, public Class_80133938 {
public:
    Class_8011F1C0(Class_801320B0* psys);
    virtual ~Class_8011F1C0();
    virtual const Class_80039DD0* fn_v19();
    void fn_8011F664(float t);
    void fn_8011F76C(float t);
    void fn_8011F874(const Class_80107BB0_Vec4& cells);
    void fn_8011FD4C(const Mat& m);

    Class_801320B0* unk128;
    char unk12C[0x10];
    float unk13C;
    int unk140;
    char unk144[0x2C];
};

// The particle renderers (elem/mud/unk_8012E604.cpp)
class Class_8012E604_Base {
public:
    int unk0;  // on
    virtual void fn_v01();
    virtual void fn_v02();
    virtual ~Class_8012E604_Base();
};

class Class_8012E604 : public Class_8012E604_Base {
public:
    Class_8012E604();
    void fn_8012E66C(const char* texture, const char* shader);
    void fn_8012E674(const Vec4& a, const Vec4& b);
    void fn_8012E6C0(float a, float b);
    void fn_8012E6E8(float a, float b);
    void fn_8012E6F8(float a, float b);
    void fn_8012E708(float a, float b);
    void fn_8012E718(int a);
    void fn_8012E780(int a);

    char unk8[0x4C];
    unsigned long unk54;  // the axes it faces
    int unk58;
};

// Poly trails (elem/mud/unk_80129D5C.cpp)
class Class_80129D5C : public Class_8014A6C8 {
public:
    Class_80129D5C();
    virtual ~Class_80129D5C();
    void fn_8012B4C8();
    void fn_8012B8D0(const Class_80107BB0_Vec4& cells);
    void fn_8012D310(void* shader);
    void fn_8012D338(const Mat& m);
    void fn_8012D3FC(int n);

    char unk128[0xD4];
    float unk1FC;
    float unk200;
    float unk204;
    Vec unk208;
    Vec unk214;
    char unk220[0x19];
    char unk239;
    unsigned char unk23A;
    char unk23B[0x475];
};
void* fn_80140264(void* graph, const char* name);

// The fader and the help display
class Class_800FE7E4 {  // (elem/mud/unk_800FE754.cpp)
public:
    virtual void fn_800FE884(float t, const float* color);  // fade in
    virtual void fn_800FE978(float t, const float* color);  // fade out
};

class Class_8011E3A0_Help {
public:
    virtual void fn_v01();
    virtual void fn_v02(void* text);  // shows
    virtual void fn_v03(void* text);  // hides
};

// Allocates a T from a graph's allocator (templates: their copies come at the end of the file,
// so the nodes call them)
// The original instantiates STLport's find over a vector of pointers here (its copy at 8011ADC4,
// unreferenced): an inline that searches one. Which element type it was is unknown.
static inline bool fn_8011ADC4_inline(std::vector<Class_80139D7C*>& v, Class_80139D7C* p)
{
    return std::find(v.begin(), v.end(), p) != v.end();
}

template <class T>
T* fn_8011E51C_alloc(Class_80111804* alloc)
{
    // NON-MATCHING: the emitters' copies, whose inline constructors are scheduled differently, and
    // the shadow's, which calls its constructor instead of inlining it.
    void* p = alloc->fn_v01(sizeof(T));
    if (p) {
        return new (p) T;
    }
    return 0;
}

template <class T, class A>
T* fn_8011E51C_alloc(Class_80111804* alloc, const A& a)
{
    void* p = alloc->fn_v01(sizeof(T));
    if (p) {
        return new (p) T(a);
    }
    return 0;
}

// Destroys a T and gives it back to the allocator
template <class T>
void fn_8011E620_free(Class_80111804* alloc, T* p)
{
    if (p) {
        p->~T();
        alloc->fn_v03(p);
    }
}

Class_80183234 lbl_803C00F8("lod/Crossfade transitions", 1, 0, 2, 0);

static inline void fn_80116DBC_inline(Class_80110DEC* n, unsigned long flags)  // marks the node dirty
{
    n->fn_80110D58(flags);
}

static inline Vec fn_80116DBC_inline2(const float* p)
{
    return Vec((*(p + 0)), p[1], p[2]);
}

// The transform ("transform")

Class_8011BA24::Class_8011BA24()
{
    unk78 = 1;
    unk74 = 0;
    unk7C = 0;
}

int Class_8011BA24::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    fn_v23(&unk80);
    fn_8011BD8C();
    return 1;
}

int Class_8011BA24::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F7C(ctx)) {
        return 0;
    }
    unk78 = fn_801110B4(4) || fn_801110B4(5) || fn_801110B4(6);
    return 1;
}

int Class_8011BA24::fn_8011BB8C()
{
    if (unk14->unk52) {
        return 1;
    }
    return 0;
}

void Class_8011BA24::fn_v06(unsigned long flags)
{
    // NON-MATCHING: 14 of 78 instructions differ (ours has 1 fewer), starting before the call to
    // Class_8011BA24::fn_8011BD8C.
    if ((flags & 0x3FE) && !unk74) {
        fn_v23(&unk80);
    }
    if (flags & 0x400003FE) {
        char kind = unk14->unk20[0x30];
        bool update;
        if (kind < 9) {
            if (kind < 7 && (kind > 5 || kind < 3)) {
                update = true;
            } else {
                fn_80110D58(0x40000000);
                update = true;
            }
        } else if (kind == 9) {
            update = (flags & 0x3FE) != 0;
            unk7C = 1;
        } else {
            update = true;
        }
        if (update) {
            fn_8011BD8C();
        }
    }
    if (flags & 1) {
        fn_800FD408(fn_800FD568());
    }
}

// A transform's state
struct Struct_800FDADC {
    Mat unk0;
    Quat unk40;
    Vec unk50;
    float unk5C;
    Vec unk60;
    int unk6C;  // has the attributes
    int unk70;  // has the matrix
};

void Class_8011BA24::fn_80116EF4(Struct_800FDADC* out)
{
    Vec euler(unk8[4], unk8[5], unk8[6]);
    Quat q = fn_80185EF4(euler, unk14->unk20[0x31]);
    out->unk40 = q;
    out->unk60.unk0 = unk8[7];
    out->unk60.unk4 = unk8[8];
    out->unk60.unk8 = unk8[9];
    out->unk50.unk0 = unk8[1];
    out->unk50.unk4 = unk8[2];
    out->unk50.unk8 = unk8[3];
    out->unk5C = 1.0f;
    out->unk0 = unk80;
    out->unk70 = 1;
    out->unk6C = 1;
}

void Class_8011BA24::fn_80117044(const Struct_800FDADC* in)
{
    if (in->unk6C) {
        const Vec& t = in->unk50;
        fn_80111008(1, t.unk0);
        fn_80111008(2, t.unk4);
        fn_80111008(3, t.unk8);
        const Vec& s = in->unk60;
        fn_80111008(7, s.unk0);
        fn_80111008(8, s.unk4);
        fn_80111008(9, s.unk8);
        if (!unk78 && in->unk70) {
            fn_8011BBA8(in->unk0);
            return;
        } else {
            Vec e;
            fn_80186538(e, (const Vec4&)in->unk40, unk14->unk20[0x31]);
            fn_80111008(4, e.unk0);
            fn_80111008(5, e.unk4);
            fn_80111008(6, e.unk8);
        }
    }
    if (in->unk70) {
        fn_8011BBA8(in->unk0);
    } else {
        unk74 = 0;
    }
}

void Class_8011BA24::fn_8011BBA8(const Mat& m)
{
    unk74 = 1;
    if (fn_80196058(unk80, m) != 1) {
        unk80 = m;
        fn_80110D58(0x40000000);
    }
}

void Class_8011BA24::fn_8011BC98(const Mat& m)
{
    unk7C = 1;
    unk74 = 1;
    if (fn_80196058(unk80, m) != 1) {
        unk80 = m;
        fn_80110D58(0x40000000);
    }
}

void Class_8011BA24::fn_8011BD8C()
{
    // NON-MATCHING: 12 of 31 instructions differ (ours has 1 more), starting before the call to
    // Class_800FD1E0::fn_800FD30C.
    if (unk7C) {
        fn_800FD30C(unk80);
    } else {
        Mat m;
        Mat r;
        fn_8016F7FC(unk14, this, &unk8[1], m);
        PSMTX44Concat(unk80.unk0, m.unk0, r.unk0);
        fn_800FD30C(r);
    }
}

Vec Class_8011BA24::fn_800FD474() const
{
    return Vec(*(const Vec*)(unk8 + 7));
}

int Class_8011BA24::fn_800FD490()
{
    return (int)this;
}

int Class_8011BA24::fn_801109C4()
{
    Class_800FD498* p = unk40;
    if (!p || p->unk20) {
        return 0;
    }
    return p->fn_801109C4();
}

void Class_8011BA24::fn_v23(void* out)
{
    fn_8016F504(unk14, &unk8[1], &unk8[4], &unk8[7], out);
}

void Class_8011BA24::fn_8011BEBC(Mat& out)
{
    out = fn_800FD588();
}

void Class_8011BA24::fn_8011BF4C(Vec& out)
{
    Class_800FD1E0* t = unk1C;
    if (t) {
        out = t->fn_800FD474();
    } else {
        out.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
}

void Class_8011BA24::fn_8011BFD0(Vec& out)
{
    Class_800F5AE0* c = (Class_800F5AE0*)lbl_803C020C->unkB4->fn_800F681C();
    if (c) {
        out = c->fn_800F59E4();
    } else {
        out.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
}

void Class_8011BA24::fn_8011C05C(Quat& out)
{
    Class_80149CAC* c = (Class_80149CAC*)lbl_803C020C->unkB4->fn_800F681C();
    if (c) {
        out = c->fn_8014A354();
    } else {
        out.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
    }
}

void Class_8011BA24::fn_8011C0FC(Vec& out)
{
    Class_80149CAC* p = lbl_803C020C->unkC4;
    if (p) {
        out = p->fn_8014A2F0();
    } else {
        out.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
}

void Class_8011BA24::fn_8011C184(Quat& out)
{
    Class_80149CAC* p = lbl_803C020C->unkC4;
    if (p) {
        out = p->fn_8014A354();
    } else {
        out.fn_8018DD74_inline3(0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// The joint ("joint")

void Class_8011B508::fn_v23(void* out)
{
    fn_8016F6C4(unk14, this, &unk8[1], &unk8[4], &unk8[7], out);
}

void Class_8011B508::fn_v06(unsigned long flags)
{
    if (unk14->unk20[0x34] && (flags & 0x40000000)) {
        flags |= 0x3FE;
    }
    Class_8011BA24::fn_v06(flags);
}

// The level of detail switch ("lod")

Class_8011C298::Class_8011C298() : unkC0(Vec(0.0f, 0.0f, 0.0f)), unkCC(-1.0f), unkD0(0.0f)
{
    
}

int Class_8011C298::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_8011BA24::fn_80110F74(ctx)) {
        return 0;
    }
    unkCC = 1.0f;
    unkC0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    unkD0 = 0.0f;
    for (int i = 0; i < 9; i++) {
        fn_80110D9C(11 + i, 0.0f);
    }
    unk8[20] = 1.0f;
    return 1;
}

static inline Vec fn_8011C298_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

void Class_8011C298::fn_v06(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); ours turns a branch into fsel; an if/else is laid out the other way round; 47 of
    // 267 instructions differ (ours has 7 fewer), starting before the call to fn_80195C18.
    fn_80110D58(0x80000000);
    float step;
    if (lbl_803C00F8.fn_80183234_inline()) {
        step = 0.1f;
    } else {
        step = 1.0f;
    }
    if ((flags & 0x7FFFFFFF) && (Class_8011BA24::fn_v06(flags), (flags & 0x400003FE))) {
        Vec& r = unkC0;
        r = fn_8011C298_inline(Class_800FD1E0::unk0, *(const Vec*)((char*)unk14 + 0x38));
    }
    if (!lbl_803C020C) {
        return;
    }
    Class_800F5AE0* cam = (Class_800F5AE0*)lbl_803C020C->unkB4->fn_800F681C();
    if (!cam) {
        return;
    }
    const float* dists = (const float*)((char*)unk14 + 0x54);
    Vec d = cam->fn_800F59E4() - unkC0;
    float dist = fn_80194800_inline6(d.fn_80194800_inline2());
    unk8[10] = dist;
    float level = 9.0f;
    for (int i = 0; i < 9; i++) {
        if (dist <= dists[i] || dists[i] == 0.0f) {
            level = (float)i;
            break;
        }
    }
    float last = unkD0;
    float cur = unkCC;
    unkD0 = dist;
    bool jump = fabsf(dist - last) > 10.0f;
    float to = level;
    if (cur < level) {
        if (!(cur < level - 1.0f || jump || (to = cur + step) >= level)) {
            to = level;
        }
    } else {
        if (cur <= level) {
            return;
        }
        if (!(cur > (level + 1.0f) || jump || (to = cur - step) <= level)) {
            to = level;
        }
    }
    fn_80110D9C(11 + (int)floor(unkCC), 0.0f);
    fn_80110D9C(11 + (int)ceil(unkCC), 0.0f);
    unkCC = to;
    int lo = (int)floor(to);
    float a = 1.0f - (to - (float)lo);
    if (!(a < 0.0f)) {
        if (a > 1.0f) {
        a = 1.0f;
    }
    } else {
        a = 0.0f;
    }
    fn_80110D9C(11 + lo, a);
    int hi = (int)ceil(to);
    float b = 1.0f - ((float)hi - to);
    if (!(b < 0.0f)) {
        if (b > 1.0f) {
        b = 1.0f;
    }
    } else {
        b = 0.0f;
    }
    fn_80110D9C(11 + hi, b);
}

// The combiner ("combiner")

void Class_8011B5C0::fn_v06(unsigned long flags)
{
    float* a = unk8;
    fn_80186864(*(int*)((char*)unk14 + 0x20), a, *(int*)((char*)unk14 + 0x1C), a + 16, a + 17, flags >> 16 & 1);
}

// The maths node ("mathNode")

void Class_80117588::fn_v06(unsigned long flags)
{
    int op = (int)unk8[0];
    Vec in[2];
    in[0] = *(const Vec*)&unk8[1];
    in[1] = *(const Vec*)&unk8[4];
    Vec out;
    fn_8018A2F8(&op, in, 2, &out, 1);
    fn_80110D9C(7, out.unk0);
    fn_80110D9C(8, out.unk4);
    fn_80110D9C(9, out.unk8);
}

// The audio bus manipulator ("audioBusManipulator")

void Class_80117658::fn_v06(unsigned long flags)
{
    // NON-MATCHING: ours turns a branch into fsel; an if/else is laid out the other way round; 7 of
    // 114 instructions differ (ours has 3 more).
    float* a = unk8;
    if (a[0] != 0.0f) {
        return;
    }
    float dt = unk0->fn_80191558_inline5()->unk18;
    float target = a[8];
    float cur = a[7];
    if (a[4] == 0.0f) {
        if (a[1] != 0.0f) {
            target = 1.0f;
        } else if (a[2] != 0.0f) {
            target = 0.0f;
        } else if ((flags & 8) && a[3] != 0.0f) {
            target = 1.0f - target;
        }
        unk8[8] = target;
    } else if (cur == target) {
        if ((flags & 8) && a[3] != 0.0f) {
            target = 1.0f - target;
        } else if (unk8[1] != 0.0f) {
            target = 1.0f;
        } else if (unk8[2] != 0.0f) {
            target = 0.0f;
        }
        unk8[8] = target;
    }
    if (cur != target) {
        if (target > 0.5f) {
            if (unk8[5] > 0.0f) {
                cur += dt / unk8[5];
                if (cur > target) {
                    cur = target;
                }
            } else {
                cur = target;
            }
        } else if (unk8[6] > 0.0f) {
            cur -= dt / unk8[6];
            if (cur < target) {
                cur = target;
            }
        } else {
            cur = target;
        }
        fn_80110D58(0x80000000);
        unk8[7] = cur;
    }
    if (cur == target) {
        unk8[9] = target;
        unk8[10] = 1.0f;
    } else {
        unk8[10] = 0.0f;
    }
}

// The latch ("latch")

Class_8011B670::~Class_8011B670()
{
    if (unk20) {
        fn_8011C5AC();
    }
}

int Class_8011B670::fn_80110F74(Struct_80110F74* ctx)
{
    const int* p = &unk14->unk1C;
    if (strlen((const char*)p + *p)) {
        unk20 = fn_80141108((const char*)p + *p);
        fn_801425D4(unk20, this);
        unk8[2] = unk20->unk0;
    }
    return 1;
}

void Class_8011B670::fn_v06(unsigned long flags)
{
    float* a = unk8;
    if (a[1] != 0.0f) {
        a[2] = a[0];
        Struct_80141108* v = unk20;
        if (v) {
            v->unk0 = a[0];
            if (v->unk8->next != v->unk8) {
                fn_80140FD8(v);
            }
        }
    }
}

void Class_8011B670::fn_8011C580()
{
    fn_80111008(2, unk20->unk0);
}

void Class_8011B670::fn_8011C5AC()
{
    fn_80140F24(unk20, (Class_8011B670_Base*)this);
    unk20 = 0;
}

// The light ("light")

Class_8011C5E8::Class_8011C5E8() : unk24(0)
{
}

Class_8011C5E8::~Class_8011C5E8()
{
    if (unk24) {
        fn_8015F2A8(unk24);
    }
}

int Class_8011C5E8::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: an if/else is laid out the other way round; 38 of 88 instructions differ (ours
    // has 8 fewer), starting before the call to fn_8015EF9C.
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    const unsigned char* t = (const unsigned char*)unk14;
    unk24 = fn_8015EF9C(*(const unsigned short*)(t + 0x2C), ctx->unk0 != 0);
    if (!unk24) {
        return 1;
    }
    int type = t[0x28];
    if (type != 1) {
        if (type >= 2) {
        if (type != 2) {
            return 1;
        }
        type = 1;
    } else {
        if (type != 0) {
            return 1;
        }
    }
    } else {
        type = 2;
    }
    *(unsigned int*)unk24 = type;
    int falloff = 0;
    switch (t[0x29]) {
    case 2:
        falloff = 3;
        break;
    case 1:
        falloff = 1;
        break;
    case 3:
        falloff = 2;
        break;
    }
    fn_8015F998(unk24, falloff);
    unsigned long* f = (unsigned long*)((char*)unk24 + 0x2C);
    if (!t[0x2A]) {
        *f &= ~4;
    } else {
        *f |= 4;
    }
    f = (unsigned long*)((char*)unk24 + 0x2C);
    if (t[0x2B]) {
        *f |= 8;
    } else {
        *f &= ~8;
    }
    return 1;
}

void Class_8011C5E8::fn_v06(unsigned long flags)
{
    if (!unk24) {
        return;
    }
    if (flags & 0x40000000) {
        const Mat& m = fn_800FD588();
        Quat q;
        q.fn_8018D9FC(m);
        fn_8015F7D0(unk24, q);
        fn_8015F904(unk24, (const Vec&)Vec4(*(const Vec4*)m.unk0[3]));
    }
    if (flags & 0x80) {
        fn_8015ECBC(unk8[7], unk24);
    }
    fn_8015EE88(unk24, Vec4(unk8[4], unk8[5], unk8[6], 1.0f));
}

// The sequencer ("sequencer")

class Class_8011C680 : public Class_8009FC00 {
public:
    Class_8011C680();
    virtual ~Class_8011C680();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    void* unk24;  // the animation
    unsigned long unk28;  // flags
    int unk2C;
    float unk30;
    float unk34;
    float unk38;
    Class_8014458C* unk3C;
};

Class_8011C680::Class_8011C680() : unk3C(0)
{
}

Class_8011C680::~Class_8011C680()
{
    if (unk3C) {
        unk3C->fn_v10();
        unk3C->fn_v17();
    }
}

int Class_8011C680::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    const char* t = (const char*)unk14;
    unsigned short f = *(const unsigned short*)(t + 0x2C);
    if (f & 8) {
        unk24 = fn_8006CAE0(fn_8011D84C_inline2((const int*)(t + 0x28)), 0);
    } else {
        unk24 = (void*)fn_8011D84C_inline((const int*)(t + 0x28));
    }
    unsigned short loop = *(const unsigned short*)(t + 0x2C) >> 1;
    unk2C = loop & 1;
    unk28 = *(const unsigned short*)(t + 0x2E);
    if ((loop & 1) == 0 && (*(const unsigned short*)(t + 0x2C) & 1)) {
        unk28 |= 0x10;
    }
    if (*(const unsigned short*)(t + 0x2C) & 4) {
        unk28 |= 0x20;
    }
    unk30 = *(const float*)(t + 0x30);
    unk34 = *(const float*)(t + 0x34);
    unk38 = *(const float*)(t + 0x38);
    return 1;
}

void Class_8011C680::fn_v06(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; the original copies a struct
    // field by field where ours copies words; 140 of 327 instructions differ (ours has 20 fewer),
    // starting before the call to fn_8014458C.
    if (!unk24) {
        return;
    }
    float* a = unk8;
    if (a[4] != 0.0f) {
        if (!unk3C) {
        unk3C = fn_8014458C((const Struct_801500D4_Data*)unk24, unk28, 0);
        if (unk3C) {
            unk3C->fn_v04(a[5]);
            unk3C->fn_v02(a[10], a[11], a[12], a[13]);
            unk3C->fn_v06(a[7] / 30.0f);
            if (unk28 & 0x20) {
                float t = a[9];
                if (t < 0.0f) {
                    t = 0.0f;
                }
                unk3C->fn_v08(t);
                if (t < a[8]) {
                    t = a[8];
                }
                unk3C->fn_v09(t);
                unk3C->fn_v0A(unk30);
                unk3C->fn_v0B(unk34);
                unk3C->fn_v0C(fn_8011B99C(fn_800FD588(), Vec(*(const Vec*)(a + 1))));
            } else {
                unk3C->fn_v07(a[6]);
            }
            unk3C->fn_v0F(unk38);
        }
    } else if (!unk2C) {
        if (flags & 0x20) {
            unk3C->fn_v04(a[5]);
        }
        if (flags & 0x80) {
            unk3C->fn_v06(a[7] / 30.0f);
        }
        if (flags & 0x3C00) {
            unk3C->fn_v02(a[10], a[11], a[12], a[13]);
        }
        if (unk28 & 0x20) {
            if (flags & 0x300) {
                float t = a[9];
                if (t < 0.0f) {
                    t = 0.0f;
                }
                unk3C->fn_v08(t);
                if (t < a[8]) {
                    t = a[8];
                }
                unk3C->fn_v09(t);
            }
            if (flags & 0x4000000E) {
                unk3C->fn_v0C(fn_8011B99C(fn_800FD588(), Vec(*(const Vec*)(a + 1))));
            }
        } else {
            if (flags & 0x40) {
                unk3C->fn_v07(a[6]);
            }
        }
    }
    } else {
        if (unk3C) {
            if (!unk2C) {
                unk3C->fn_v10();
            }
            unk3C->fn_v17();
            unk3C = 0;
        }
    }
    if (unk3C && unk3C->fn_v11()) {
        unk8[14] = 1.0f;
        fn_80110D58(0x80000000);
        return;
    }
    unk8[14] = 0.0f;
}

// The audio shader ("shader")


int Class_8011B688::fn_80110F74(Struct_80110F74* ctx)
{
    unk1C[0].fn_800F0654(fn_800F0344());
    unk1C[1].fn_800F0654(fn_800F03EC(0));
    unk1C[2].fn_800F0654(fn_800F03EC(1));
    unk1C[3].fn_800F0654(fn_800F03EC(2));
    unk1C[4].fn_800F0654(fn_800F03EC(3));
    int j = 0;
    for (int i = 0; i < 5; i++) {
        unk1C[i].fn_800F06C8(fn_80110990(j++));
        unk1C[i].fn_800F0730(fn_80110990(j++) / 100.0f);
    }
    return 1;
}

void Class_8011B688::fn_v06(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 38 of 47 instructions differ
    // (ours has 3 more), starting before the call to Class_800F05D8::fn_800F06C8.
    for (int i = 0; i < 5; i++) {
        if (flags & (1 << (i * 2))) {
            unk1C[i].fn_800F06C8(unk8[i * 2]);
        }
        if (flags & (1 << (i * 2 + 1))) {
            unk1C[i].fn_800F0730(unk8[i * 2 + 1] / 100.0f);
        }
    }
}

// The camera ("camera")

Class_8011C8F8::Class_8011C8F8() : unk24(0)
{
}

Class_8011C8F8::~Class_8011C8F8()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

void Class_8011C8F8::fn_801109C0(const void* arg)
{
    const Class_80107BB0_Vec4& cells = *(const Class_80107BB0_Vec4*)arg;
    Struct_800FB90C id;
    if (cells.unk0 == cells.unk8) {
        id = lbl_803C0364;
    } else {
        id = cells.unk0[0];
    }
    unk24->fn_800F5EAC(id);
}

int Class_8011C8F8::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: 51 of 120 instructions differ (ours has 5 fewer), starting before the call to
    // Class_800FD498::fn_80110F74.
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    int active = unk0->fn_80110CDC() != 0;
    unk24 = fn_8011E51C_alloc<Class_800F5DFC>(ctx->unk18, active);
    if (!unk24) {
        return 0;
    }
    Struct_800FB90C id;
    {
        Class_80107BB0_Vec4 cells = fn_80107BB0(this);
        if (cells.unk8 == cells.unk0) {
            id = lbl_803C0364;
        } else {
            id = cells.unk0[0];
        }
    }
    const Mat& m = fn_800FD588();
    Vec p;
    fn_80195C18(m, Vec(*(const Vec*)(unk8 + 1)), p);
    Quat q(m);
    unk24->fn_800F5B70(p, Quat(-0.70710677f, 0.0f, 0.0f, 0.70710677f) * q, fn_80143410(lbl_803C020C, &id));
    return 1;
}

void Class_8011C8F8::fn_v06(unsigned long flags)
{
    // NON-MATCHING: 40 of 92 instructions differ (ours has 5 fewer), starting before the call to
    // Class_800F5AE0::fn_800F5DA0.
    unk24->fn_800F5AC0(unk8[5] != 0.0f);
    unk24->fn_800F5AC8(unk8[6] != 0.0f);
    unk24->fn_800F5AB8(unk8[7] * 0.017453292f);
    if (flags & 0x10) {
        unk24->fn_800F5DA0(unk8[4] != 0.0f);
    }
    if (flags & 0x4000000E) {
        const Mat& m = fn_800FD588();
        Vec p;
        fn_80195C18(m, Vec(*(const Vec*)(unk8 + 1)), p);
        Quat q(m);
        unk24->fn_800F5F1C(p, Quat(-0.70710677f, 0.0f, 0.0f, 0.70710677f) * q);
    }
}

// The sound effect ("sndfx")

void Class_801183AC::fn_v06(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; 54 of 107 instructions differ,
    // starting before the call to fmodf.
    float* a = unk8;
    float start = a[0];
    if (a[5] != 0.0f) {
        a[6] = a[0];
        return;
    }
    if (a[3] == 0.0f) {
        return;
    }
    float speed = a[2];
    float end = a[1];
    float t = speed * unk0->fn_80191558_inline5()->unk18 + a[6];
    float v = start;
    if (start < end) {
        if (a[4] != 0.0f) {
            float r;
            if (fabsf(start - end) < 0.001f) {
                r = (start + end) * 0.5f;
            } else {
                float m = fmodf(t - start, end - start);
                if (m < 0.0f) {
                    m += end - start;
                }
                r = m + start;
            }
            fn_80110D58(0x80000000);
            v = r;
        } else {
            if (!(speed <= 0.0f)) {
                v = end;
                if (t >= end) {
                    goto done;
                }
            } else {
                v = t;
                if (speed >= 0.0f || t <= start) {
                    goto done;
                }
            }
            fn_80110D58(0x80000000);
            v = t;
        }
    }
done:
    unk8[6] = v;
}

// The damper ("damper")

void Class_80118558::fn_v06(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 16 of 53 instructions differ (ours has 2 fewer).
    float* a = unk8;
    if (a[0] == 0.0f) {
        return;
    }
    float target = a[1];
    float v = a[4];
    float dt = unk0->fn_80191558_inline5()->unk18;
    if (target > v) {
        v = a[2] * dt + v;
        if (v > target) {
            v = target;
        }
    } else if (target < v) {
        v = v - a[2] * dt;
        if (v < target) {
            v = target;
        }
    }
    unk8[4] = v;
    unk8[5] = v - target;
    if (v - target != 0.0f) {
        fn_80110D58(0x80000000);
    }
}

// The particle system ("pSystem")

class Class_8011C9D8 : public Class_8009FC00 {
public:
    Class_8011C9D8();
    virtual ~Class_8011C9D8();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_801109C0(const void* arg);

    Class_801320B0* fn_8011CA70();

    Class_8011F1C0* unk24;
};

Class_8011C9D8::Class_8011C9D8() : unk24(0)
{
}

Class_8011C9D8::~Class_8011C9D8()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

Class_801320B0* Class_8011C9D8::fn_8011CA70()
{
    return !unk24 ? 0 : unk24->unk128;
}

int Class_8011C9D8::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: the original calls __14Class_801320B0P21Struct_801320B0_Clock where ours
    // inlines it; ours calls __14Class_801320B0Pv where the original inlines it; 36 of 81
    // instructions differ (ours has 7 fewer), starting before the call to
    // Class_800FD498::fn_80110F74.
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    const char* t = (const char*)unk14;
    Class_801320B0* psys = new Class_801320B0(*(void**)((char*)unk0 + 8));
    if (!psys) {
        return 0;
    }
    unk24 = fn_8011E51C_alloc<Class_8011F1C0>(ctx->unk18, psys);
    if (!(unk24)) {
        if (psys) {
            delete psys;
        }
        return 0;
    }
    unk24->fn_8011FD4C(fn_800FD588());
    Class_80107BB0_Vec4 cells = fn_80107BB0(this);
    unk24->fn_8011F874(cells);
    unk24->unk140 = *(const int*)(t + 0x30);
    return 1;
}

// A self-relative list of cell ids: the number, then where they are
struct Struct_8011A4F0_Cells {
    const Struct_800FB90C* fn_8011A4F0_inline() const { return (const Struct_800FB90C*)((const char*)&unk4 + unk4); }
    const Struct_800FB90C& operator[](int i) const { return fn_8011A4F0_inline()[i]; }

    int unk0;
    int unk4;
};

// A self-relative list of node ids: the number, then where they are
struct Struct_8011D320_Ids {
    const int* fn_8011D320_inline() const { return (const int*)((const char*)&unk4 + unk4); }
    const int& operator[](int i) const { return fn_8011D320_inline()[i]; }

    int unk0;
    int unk4;
};

int Class_8011C9D8::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F7C(ctx)) {
        return 0;
    }
    const char* t = (const char*)unk14;
    Class_801320B0* psys = unk24->unk128;
    if (!psys->fn_8013214C(*(const int*)(t + 0x28), *(const int*)(t + 0x34) + 1)) {
        return 0;
    }
    for (int i = 0; i < *(const int*)(t + 0x34); i++) {
        Class_8011B738* n = (Class_8011B738*)unk0->fn_80111374((*(const Struct_8011D320_Ids*)(t + 0x34))[i]);
        psys->fn_801321D0(n->fn_v23());
    }
    static Class_80125364 lbl_8035AA88;
    psys->fn_801321D0(&lbl_8035AA88);
    psys->fn_801321EC();
    if (*(const int*)(t + 0x2C) != -1) {
        Class_8011B738* n = (Class_8011B738*)unk0->fn_80111374(*(const int*)(t + 0x2C));
        psys->fn_801322C4(n->fn_v23());
    }
    return 1;
}

void Class_8011C9D8::fn_801109C0(const void* arg)
{
    unk24->fn_8011F874(*(const Class_80107BB0_Vec4*)arg);
}

// The determinant of the rotation part
static inline float fn_8011C9D8_det(const Mat& m)
{
    return m.unk0[2][0] * (m.unk0[0][1] * m.unk0[1][2] - m.unk0[0][2] * m.unk0[1][1]) +
           m.unk0[0][0] * (m.unk0[1][1] * m.unk0[2][2] - m.unk0[2][1] * m.unk0[1][2]) +
           m.unk0[1][0] * (m.unk0[2][1] * m.unk0[0][2] - m.unk0[0][1] * m.unk0[2][2]);
}

void Class_8011C9D8::fn_v06(unsigned long flags)
{
    // NON-MATCHING: 39 of 124 instructions differ, starting before the call to fn_80195D10.
    *(int*)((char*)unk24->unk128 + 0xD4) = unk8[4] > 0.0f;
    if (flags & 0x4000000E) {
        Mat m = fn_800FD588();
        fn_80195D10(m, Vec(*(const Vec*)(unk8 + 1)), *(Vec4*)m.unk0[3]);
        unk24->fn_8011FD4C(m);
        if (fn_8011C9D8_det(m) == 0.0f) {
            PSMTX44Identity(m.unk0);
            unk24->fn_8011FD4C(m);
        }
    }
    if (flags & 0x60) {
        if (unk8[5] > 0.0f) {
            unk24->fn_8011F664(1.0f / unk8[5]);
        }
        if (unk8[6] > 0.0f) {
            unk24->fn_8011F76C(1.0f / unk8[6]);
        }
    }
    unk24->unk13C = unk8[7];
}

// The component nodes. Each evaluate starts like the null node's.

class Class_8011DA64 : public Class_8011B738 {  // "pNull"
public:
    Class_8011DA64();
    virtual ~Class_8011DA64();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_801201F0* fn_v23();

    Class_80125364* unk24;
};

// The larger
static inline float fn_8011D124_inline(float a, float b)
{
    if (a >= b) {
        return a;
    }
    return b;
}

static inline Class_801201F0* fn_8011CAC0_inline(Class_8011B738* n, unsigned long flags)
{
    Class_801201F0* c = n->fn_v23();
    c->unk94 = n->unk8[4] > 0.0f;
    if (0x40000000 & flags) {
        c->fn_8012039C(n->fn_800FD588());
    }
    if (flags & 0xE) {
        c->fn_80120374(Vec(*(const Vec*)&n->unk8[1]));
    }
    return c;
}

void Class_8011DA64::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
}

#define ELEM_PNODE(cls, comp)                                           \
    class cls : public Class_8011B738 {                                 \
    public:                                                             \
        cls();                                                          \
        virtual ~cls();                                                 \
        virtual int fn_80110F74(Struct_80110F74* ctx);                  \
        virtual void fn_v06(unsigned long flags);                       \
        virtual Class_801201F0* fn_v23();                               \
                                                                        \
        comp* unk24;                                                    \
    };                                                                  \
    cls::cls() : unk24(0) {}                                            \
    cls::~cls() { fn_8011E620_free(unk0->unk44, unk24); }               \
    int cls::fn_80110F74(Struct_80110F74* ctx)                          \
    {                                                                   \
        if (!Class_800FD498::fn_80110F74(ctx)) {                        \
            return false;                                               \
        }                                                               \
        unk24 = fn_8011E51C_alloc<comp>(ctx->unk18);                    \
        return unk24 != 0;                                              \
    }

// The accelerator ("pAccelerator")
ELEM_PNODE(Class_8011CB74, Class_801253DC)

void Class_8011CB74::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = unk8[5];
    unk24->unk9C = unk8[6];
    unk24->unkA0 = unk8[7];
}

Class_801201F0* Class_8011CB74::fn_v23()
{
    return unk24;
}

// The attractor ("pGravity")
ELEM_PNODE(Class_8011CC70, Class_8012549C)

void Class_8011CC70::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = unk8[5];
    unk24->unk9C = unk8[6];
}

Class_801201F0* Class_8011CC70::fn_v23()
{
    return unk24;
}

// The vortex ("pVortex")
ELEM_PNODE(Class_8011CD6C, Class_80125790)

void Class_8011CD6C::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = unk8[5];
}

Class_801201F0* Class_8011CD6C::fn_v23()
{
    return unk24;
}

// The plane deflector ("pPlaneDeflector")
ELEM_PNODE(Class_8011CF2C, Class_80125544)

void Class_8011CF2C::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = unk8[5];
    unk24->unk9C = unk8[6];
}

Class_801201F0* Class_8011CF2C::fn_v23()
{
    return unk24;
}

// The sphere deflector ("pSphereDeflector")
ELEM_PNODE(Class_8011D028, Class_80125650)

void Class_8011D028::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = unk8[7];
    unk24->unk9C = unk8[5];
    unk24->unkA0 = unk8[6];
}

Class_801201F0* Class_8011D028::fn_v23()
{
    return unk24;
}

// The point emitter ("pEmitter")
ELEM_PNODE(Class_8011D124, Class_80124E80)

void Class_8011D124::fn_v06(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x2134` where ours has `bns fn_v06__14Class_8011D124Ul+0xc4`.
    fn_8011CAC0_inline(this, flags);
    float& r = unk24->unkD8.unk0;
    r = fn_8011D124_inline(unk8[5], 0.0f);
    unk24->unkE0 = *(const Vec*)&unk8[6];
    unk24->unkEC = *(const Vec*)&unk8[9];
    unk24->unkF8 = *(const Vec*)&unk8[12];
    unk24->unk104 = *(const Struct_80124E80_Range*)&unk8[15];
    unk24->unk110 = unk8[17];
}

Class_801201F0* Class_8011D124::fn_v23()
{
    return unk24;
}

// The body emitter ("pBodyEmitter")
class Class_8011D220 : public Class_8011B738 {
public:
    Class_8011D220();
    virtual ~Class_8011D220();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_801201F0* fn_v23();

    Class_80125000* unk24;
};

Class_8011D220::Class_8011D220() : unk24(0)
{
}

Class_8011D220::~Class_8011D220()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

int Class_8011D220::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return false;
    }
    unk24 = fn_8011E51C_alloc<Class_80125000>(ctx->unk18, (Class_80125000_Body*)ctx->unk0);
    return unk24 != 0;
}

void Class_8011D220::fn_v06(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x22b0` where ours has `bns fn_v06__14Class_8011D220Ul+0xc4`.
    fn_8011CAC0_inline(this, flags);
    float& r = unk24->unkDC.unk0;
    r = fn_8011D124_inline(unk8[5], 0.0f);
    unk24->unkE4 = *(const Vec*)&unk8[6];
    unk24->unkF0 = *(const Vec*)&unk8[9];
    unk24->unkFC = *(const Vec*)&unk8[12];
    unk24->unk108 = *(const Struct_80124E80_Range*)&unk8[15];
    unk24->unk114 = unk8[17];
}

Class_801201F0* Class_8011D220::fn_v23()
{
    return unk24;
}

// The burst emitter ("pBurstEmitter")
class Class_8011D320 : public Class_8011B738 {
public:
    Class_8011D320();
    virtual ~Class_8011D320();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_801201F0* fn_v23();

    Class_8012518C* unk24;
};

Class_8011D320::Class_8011D320() : unk24(0)
{
}

Class_8011D320::~Class_8011D320()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

int Class_8011D320::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return false;
    }
    unk24 = fn_8011E51C_alloc<Class_8012518C>(ctx->unk18);
    return unk24 != 0;
}

int Class_8011D320::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F7C(ctx)) {
        return 0;
    }
    const char* t = (const char*)unk14;
    if (!unk24->fn_80125AC8(*(const int*)(t + 0x28))) {
        return 0;
    }
    for (int i = 0; i < *(const int*)(t + 0x28); i++) {
        Class_8011B738* n = (Class_8011B738*)unk0->fn_80111374((*(const Struct_8011D320_Ids*)(t + 0x28))[i]);
        Class_801201F0* c = n->fn_v23();
        unk24->fn_80125B24(c);
    }
    return 1;
}

void Class_8011D320::fn_v06(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x242c` where ours has `bns fn_v06__14Class_8011D320Ul+0xc4`.
    fn_8011CAC0_inline(this, flags);
    float& r = unk24->unk98.unk0;
    r = fn_8011D124_inline(unk8[5], 0.0f);
    unk24->unkA0 = unk8[6];
    unk24->unkA4 = (int)unk8[7];
    unk24->unkA8 = *(const Vec*)&unk8[8];
    unk24->unkB4 = *(const Vec*)&unk8[11];
    unk24->unkC0 = *(const Struct_80124E80_Range*)&unk8[14];
    unk24->unkC8 = *(const Struct_80124E80_Range*)&unk8[16];
    unk24->unkD0 = *(const Struct_80124E80_Range*)&unk8[18];
    unk24->unkD8 = *(const Struct_80124E80_Range*)&unk8[20];
    unk24->unkE0 = *(const Struct_80124E80_Range*)&unk8[22];
    unk24->unkE8 = *(const Struct_80124E80_Range*)&unk8[24];
}

Class_801201F0* Class_8011D320::fn_v23()
{
    return unk24;
}

// The sink ("pSink")
class Class_8011D4DC : public Class_8011B738 {
public:
    Class_8011D4DC();
    virtual ~Class_8011D4DC();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_801201F0* fn_v23();

    Class_80125824* unk24;
    unsigned long unk28;  // outputs to update
};

Class_8011D4DC::Class_8011D4DC() : unk24(0), unk28(0)
{
}

Class_8011D4DC::~Class_8011D4DC()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

int Class_8011D4DC::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return false;
    }
    unk24 = fn_8011E51C_alloc<Class_80125824>(ctx->unk18);
    return unk24 != 0;
}

int Class_8011D4DC::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F7C(ctx)) {
        return 0;
    }
    if (fn_801110B4(7) || fn_801110B4(8)) {
        unk28 = 0x80000000;
    }
    return 1;
}

void Class_8011D4DC::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = unk8[5];
    unk24->unk9C = unk8[6];
    fn_80111008(7, (float)unk24->unkA0);
    fn_80111008(8, (float)unk24->unkA4);
    if (unk28) {
        fn_80110D58(unk28);
    }
}

Class_801201F0* Class_8011D4DC::fn_v23()
{
    return unk24;
}

// The box sink ("pBoxSink")
class Class_8011D648 : public Class_8011B738 {
public:
    Class_8011D648();
    virtual ~Class_8011D648();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_801201F0* fn_v23();

    Class_801258E8* unk24;
    unsigned long unk28;
};

Class_8011D648::Class_8011D648() : unk24(0), unk28(0)
{
}

Class_8011D648::~Class_8011D648()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

int Class_8011D648::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return false;
    }
    unk24 = fn_8011E51C_alloc<Class_801258E8>(ctx->unk18);
    return unk24 != 0;
}

int Class_8011D648::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F7C(ctx)) {
        return 0;
    }
    if (fn_801110B4(8) || fn_801110B4(9)) {
        unk28 = 0x80000000;
    }
    return 1;
}

void Class_8011D648::fn_v06(unsigned long flags)
{
    fn_8011CAC0_inline(this, flags);
    unk24->unk98 = *(const Vec*)&unk8[5];
    fn_80111008(8, (float)unk24->unkA4);
    fn_80111008(9, (float)unk24->unkA8);
    if (unk28) {
        fn_80110D58(unk28);
    }
}

Class_801201F0* Class_8011D648::fn_v23()
{
    return unk24;
}

// The renderers ("pRenderer", "pRendererB")
class Class_8011D7B4 : public Class_80110DEC {
public:
    Class_8011D7B4();
    virtual ~Class_8011D7B4();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_8012E604* fn_v23();

    Class_8012E604* unk1C;
};

class Class_8011D90C : public Class_80110DEC {
public:
    Class_8011D90C();
    virtual ~Class_8011D90C();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual Class_8012E604* fn_v23();

    Class_8012E604* unk1C;
};

void Class_8011D7B4::fn_v06(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 58 of 95 instructions differ
    // (ours has 4 fewer), starting before the call to Class_8012E604::fn_8012E674.
    Class_8012E604* r = unk1C;
    r->unk0 = unk8[0] > 0.0f;
    Vec4 a(unk8[6], unk8[7], unk8[8], unk8[12]);
    Vec4 b(unk8[9], unk8[10], unk8[11], unk8[13]);
    r->fn_8012E674(a, b);
    r->fn_8012E6C0(unk8[14], unk8[15]);
    r->fn_8012E6E8(unk8[4], unk8[5]);
    r->fn_8012E6F8(unk8[4], unk8[5]);
    r->fn_8012E708(unk8[4], unk8[5]);
    if (flags & 0x1000E) {
        unsigned long axes = unk8[1] != 0.0f;
        if (unk8[2] != 0.0f) {
            axes |= 2;
        }
        if (unk8[3] != 0.0f) {
            axes |= 4;
        }
        unk1C->unk54 = axes;
        unk1C->fn_8012E780((int)unk8[16]);
    }
}

void Class_8011D90C::fn_v06(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 41 of 98 instructions differ,
    // starting before the call to Class_8012E604::fn_8012E674.
    Class_8012E604* r = unk1C;
    r->unk0 = unk8[0] > 0.0f;
    Vec4 a(unk8[5], unk8[6], unk8[7], unk8[13]);
    Vec4 b(unk8[8], unk8[9], unk8[10], unk8[14]);
    r->fn_8012E674(a, b);
    r->fn_8012E6C0(unk8[17], unk8[18]);
    r->fn_8012E6E8(unk8[11], unk8[12]);
    r->fn_8012E6F8(unk8[15], unk8[16]);
    r->fn_8012E708(unk8[19], unk8[20]);
    if (flags & 0x20001E) {
        unsigned long axes = unk8[1] != 0.0f;
        if (unk8[2] != 0.0f) {
            axes |= 2;
        }
        if (unk8[3] != 0.0f) {
            axes |= 4;
        }
        unk1C->unk54 = axes;
        unk1C->fn_8012E718((int)unk8[4]);
        unk1C->fn_8012E780((int)unk8[21]);
    }
}

// The renderers' small functions

Class_8011D7B4::Class_8011D7B4() : unk1C(0)
{
}

Class_8011D7B4::~Class_8011D7B4()
{
    fn_8011E620_free(unk0->unk44, unk1C);
}

int Class_8011D7B4::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    const Struct_80110DEC_Type* t = unk14;
    unk1C = fn_8011E51C_alloc<Class_8012E604>(ctx->unk18);
    if (!unk1C) {
        return 0;
    }
    unk1C->fn_8012E66C(fn_8011D84C_inline(&t->unk1C), fn_8011D84C_inline(&t->unk1C + 1));
    fn_v06(0xFFFFFFFF);
    return 1;
}

Class_8012E604* Class_8011D7B4::fn_v23()
{
    return unk1C;
}

Class_8011D90C::Class_8011D90C() : unk1C(0)
{
}

Class_8011D90C::~Class_8011D90C()
{
    fn_8011E620_free(unk0->unk44, unk1C);
}

int Class_8011D90C::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    const Struct_80110DEC_Type* t = unk14;
    unk1C = fn_8011E51C_alloc<Class_8012E604>(ctx->unk18);
    if (!unk1C) {
        return 0;
    }
    unk1C->fn_8012E66C(fn_8011D84C_inline(&t->unk1C), fn_8011D84C_inline(&t->unk1C + 1));
    fn_v06(0xFFFFFFFF);
    return 1;
}

Class_8012E604* Class_8011D90C::fn_v23()
{
    return unk1C;
}

// The null node's small functions

Class_8011DA64::Class_8011DA64() : unk24(0)
{
}

Class_8011DA64::~Class_8011DA64()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

int Class_8011DA64::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return false;
    }
    unk24 = fn_8011E51C_alloc<Class_80125364>(ctx->unk18);
    return unk24 != 0;
}

Class_801201F0* Class_8011DA64::fn_v23()
{
    return unk24;
}

// The player's start ("playerLocation")

struct Struct_80119AD8 {
    Struct_80119AD8() : unk1C(0xFFFF) {}

    Vec unk0;
    Quat unkC;
    unsigned short unk1C;
};

void Class_80119924::fn_v06(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x2c38` where
    // ours has `bge fn_v06__14Class_80119924Ul+0xcc` near the call to ceil.
    if (unk24) {
        if (--unk24 == 0) {
        fn_v23();
    } else {
        fn_80110D58(0x80000000);
    }
    } else {
        if ((flags & 0x10) && unk8[4] != 0.0f) {
            float t = *(float*)((char*)unk14 + 0x28);
            float d = 0.0f;
            if (d < t) {
                d = t;
            }
            if (d > 0.0f) {
                lbl_803C020C->unkD4->fn_800FE978(d, (const float*)((char*)unk14 + 0x2C));
                unk24 = (int)ceil(d * 30.0f);
                fn_80110D58(0x80000000);
            } else {
                fn_v23();
            }
        }
    }
    if (unk8[6] != 0.0f) {
        fn_80111008(5, 0.0f);
    }
}

static inline Vec fn_80119924_inline(const Mat& m, const Vec& p)  // a point transformed
{
    Vec w;
    fn_80195C18(m, p, w);
    return w;
}

void Class_80119924::fn_v23()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 31 of 114 instructions differ (ours has 2 fewer), starting before the call to
    // Class_800FD498::fn_800FD588.
    static Struct_80119AD8 lbl_8035AB20;
    const Mat& m = fn_800FD588();
    lbl_8035AB20.unk0 = fn_80119924_inline(m, Vec(*(const Vec*)&unk8[1]));
    lbl_8035AB20.unkC.fn_8018D9FC(m);
    {
        Class_80107BB0_Vec4 cells = fn_80107BB0(this);
        lbl_8035AB20.unk1C = cells.unk0 == cells.unk8 ? lbl_803C0364.unk0 : cells.unk0[0].unk0;
    }
    lbl_803C020C->unkDC->unk8 = &lbl_8035AB20;
    fn_80111008(5, 1.0f);
    float t = *(float*)((char*)unk14 + 0x3C);
    float d = 0.0f;
    if (t > 0.0f) {
        d = t;
    }
    lbl_803C020C->unkD4->fn_800FE884(d, (const float*)((char*)unk14 + 0x40));
    unk24 = 0;
}

// The player's start's init

int Class_80119924::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    return 1;
}

// The level switch ("levelSwitch")

void Class_80119CA0::fn_v06(unsigned long flags)
{
    if (unk1C) {
        if (--unk1C == 0) {
        fn_80119DF0();
    } else {
        fn_80110D58(0x80000000);
    }
    } else {
        if ((flags & 1) && unk8[0] != 0.0f) {
            char* d = (char*)unk14;
            if (*(float*)(d + 0x28) > 0.0f) {
                lbl_803C020C->unkD4->fn_800FE978(*(float*)(d + 0x28), (const float*)(d + 0x2C));
                unk1C = (int)ceil(*(float*)(d + 0x28) * 30.0f);
                fn_80110D58(0x80000000);
            } else {
                fn_80119DF0();
            }
        }
    }
}


static inline const char* fn_80119DF0_inline(const int* off)
{
    const char* s = (const char*)off + *off;
    if (*s) {
        return s;
    }
    return 0;
}

void Class_80119CA0::fn_80119DF0()
{
    static Struct_80119DF0 lbl_8035AB40;
    lbl_8035AB40.unk0.fn_80119DF0_inline2(fn_80119DF0_inline(&unk14->unk1C));
    lbl_8035AB40.unk104.fn_80119DF0_inline2(fn_80119DF0_inline(&unk14->unk1C + 1));
    lbl_8035AB40.unk208.fn_80119DF0_inline2(fn_80119DF0_inline(&unk14->unk1C + 2));
    lbl_803C020C->unkDC->unk10 = &lbl_8035AB40;
    unk1C = 0;
}

const char* Class_80119CA0::fn_8011DB90()  // the level
{
    const int* const off = &unk14->unk1C;
    const char* s = (const char*)off + *off;
    if (*s) {
        return s;
    }
    return 0;
}

const char* Class_80119CA0::fn_8011DBB4()  // the entrance
{
    const int* const off = &unk14->unk1C + 1;
    const char* s = (const char*)off + *off;
    if (*s) {
        return s;
    }
    return 0;
}

const char* Class_80119CA0::fn_8011DBD8()
{
    const int* const off = &unk14->unk1C + 2;
    const char* s = (const char*)off + *off;
    if (*s) {
        return s;
    }
    return 0;
}

// The random number ("randomNumber")

int Class_80119F28::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    unk1C = fn_8019412C(unk8[1], unk8[2]);
    float v = fn_8019412C(unk8[1], unk8[2]);
    unk20 = v;
    if (unk8[4] == 0.0f) {
        v = unk1C;
    }
    unk8[5] = v;
    unk24 = 0.0f;
    return 1;
}

void Class_80119F28::fn_v06(unsigned long flags)
{
    // NON-MATCHING: ours has an extra `li r8, 0x1`; ours has an extra `li r6, 0x0`.
    float* a = unk8;
    if (a[0] == 0.0f) {
        return;
    }
    unk24 += unk0->fn_80191558_inline5()->unk18;
    float period = a[3];
    if (unk24 >= period) {
        unk20 = unk1C;
        unk1C = fn_8019412C(a[1], a[2]);
        unk24 = 0.0f;
    }
    float v;
    if (period > 0.0f && unk8[4] != 0.0f) {
        v = unk24 / period * (unk1C - unk20) + unk20;
    } else {
        v = unk1C;
    }
    unk8[5] = v;
    fn_80110D58(0x80000000);
}

// The weighted blend ("blendWeighted")

Class_8011DBFC::Class_8011DBFC() : unk1C(0)
{
}

int Class_8011DBFC::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    unk1C = unk14->unk1C;
    return 1;
}

void Class_8011DBFC::fn_v06(unsigned long flags)
{
    float sum = 0.0f;
    for (int i = 0; i < unk1C; i++) {
        sum += unk8[i] * unk8[i + 10];
    }
    unk8[20] = sum;
}

// The game save control ("gameSaveControl")

Class_8011DCC8::Class_8011DCC8()
{
    unk24 = 0xFFFF;
    unk78 = 0;
}

int Class_8011DCC8::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    const int* p = (const int*)((const char*)unk14 + 0x28);
    strncpy(unk26, (const char*)p + *p, 0x51);
    if (!strcmp(lbl_803C020C->unk5C, unk26)) {
        unk8[5] = 1.0f;
    }
    return 1;
}

void Class_8011DCC8::fn_v06(unsigned long flags)
{
}

// The game state ("gameState")

Class_8011DDA0::Class_8011DDA0()
{
    for (int i = 9; i >= 0; i--) {
        unk20[i] = 0;
    }
}

Class_8011DDA0::~Class_8011DDA0()
{
    fn_8011DFE0();
}

int Class_8011DDA0::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    const Struct_80110DEC_Type* t = unk14;
    for (int i = 0; i < 10; i++) {
        const int* off = &t->unk1C + i;
        if (*((const char*)off + *off)) {
            unk20[i] = fn_80141108((const char*)off + *off);
            fn_801425D4(unk20[i], (Class_8011B670_Base*)(Class_8011DDA0_Base*)this);
        }
    }
    return 1;
}

void Class_8011DDA0::fn_v06(unsigned long flags)
{
    if ((long)flags < 0) {
        for (int i = 0; i < 10; i++) {
            if (unk20[i]) {
                unk8[i] = unk20[i]->unk0;
            }
        }
        return;
    }
    for (int i = 0; i < 10; i++) {
        Struct_80141108* v = unk20[i];
        if (v && (flags & (1 << i))) {
            v->unk0 = unk8[i];
            if (v->unk8->next != v->unk8) {
                fn_80140FD8(v);
            }
        }
    }
}

void Class_8011DDA0::fn_8011DF9C()
{
    fn_80110D58(0x80000000);
}

void Class_8011DDA0::fn_8011DFE0()
{
    for (int i = 0; i < 10; i++) {
        if (unk20[i]) {
            fn_80140F24(unk20[i], (Class_8011DDA0_Base*)this);
            unk20[i] = 0;
        }
    }
}

Struct_80141108* Class_8011DDA0::fn_8011E03C(unsigned long i)
{
    if (!(i > 9)) {
        return unk20[i];
    }
    return 0;
}

// The poly trail ("polyTrail")

class Class_8011E05C : public Class_8009FC00 {
public:
    Class_8011E05C();
    virtual ~Class_8011E05C();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_801109C0(const void* arg);

    Class_80129D5C* unk24;
};

int Class_8011E05C::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    unk24 = fn_8011E51C_alloc<Class_80129D5C>(ctx->unk18);
    if (!unk24) {
        return 0;
    }
    Class_80107BB0_Vec4 cells(ctx->unk8);
    if (cells.begin() == cells.fn_80107BB0_inline5()) {
        const Struct_8011A4F0_Cells& l = *(const Struct_8011A4F0_Cells*)((const char*)unk14 + 0x24);
        cells.fn_80107BB0_inline7(l.fn_8011A4F0_inline(), l.fn_8011A4F0_inline() + l.unk0);
    }
    unk24->fn_8012B8D0(cells);
    return 1;
}

void Class_8011E05C::fn_v06(unsigned long flags)
{
    if ((flags & 0x40000000) && unk8[1] != 0.0f) {
        unk24->fn_8012D338(fn_800FD588());
        unk24->fn_8012B4C8();
    }
    if (flags & 0xBFFFFFFF) {
        unk24->unk1FC = unk8[2] * 30.0f;
        unk24->unk200 = unk8[3];
        unk24->unk204 = unk8[4];
        unk24->unk208 = *(const Vec*)&unk8[5];
        unk24->unk214 = *(const Vec*)&unk8[8];
        unk24->unk239 = (char)(int)unk8[11];
        unk24->fn_8012D3FC((int)unk8[13]);
        unk24->unk23A = unk8[12] != 0.0f;
    }
}

// The poly trail's small functions

Class_8011E05C::Class_8011E05C() : unk24(0)
{
}

Class_8011E05C::~Class_8011E05C()
{
    fn_8011E620_free(unk0->unk44, unk24);
}

int Class_8011E05C::fn_80110F7C(Struct_80110F74* ctx)
{
    if (unk24) {
        const char* name = fn_8011D84C_inline((const int*)((const char*)unk14 + 0x20));
        void* v = fn_80140264((char*)unk0 + 0x48, name);
        unk24->fn_8012D310(v);
    }
    return 1;
}

void Class_8011E05C::fn_801109C0(const void* arg)
{
    unk24->fn_8012B8D0(*(const Class_80107BB0_Vec4*)arg);
}

// The point transform

void Class_8011A384::fn_v06(unsigned long flags)
{
    if (flags & 0x4000000E) {
        Vec p = fn_8011B99C(fn_800FD588(), Vec(*(const Vec*)(unk8 + 1)));
        fn_80110D9C(4, p.unk0);
        fn_80110D9C(5, p.unk4);
        fn_80110D9C(6, p.unk8);
    }
}

// The rumble ("rumble")

void Class_8011A410::fn_v06(unsigned long flags)
{
    float s = unk8[4];
    unk24.fn_80190C88(unk8[5] * s, unk8[6] * s);
    unk24.fn_80190CB4(unk8[7] * s, unk8[8] * s);
    if (unk8[9] != 0.0f) {
        Vec p = fn_8011B99C(fn_800FD588(), Vec(*(const Vec*)(unk8 + 1)));
        unk24.fn_80190CE0(p, unk8[10], unk8[11]);
    } else {
        unk24.fn_80190D34();
    }
}

// The puppet master ("puppetMaster")

void Class_8011B95C::fn_v06(unsigned long flags)
{
    if (flags & 0x4000000E) {
        Vec p = fn_8011B99C(fn_800FD588(), Vec(*(const Vec*)(unk8 + 1)));
        unk2C = p;
    }
    if (flags & 0x10) {
        if (unk8[4] != 0.0f) {
            fn_80182200(&lbl_803C020C->unkCC, &unk24);
        } else {
            fn_80182258(&unk24);
        }
    }
}

// The help node ("helpnode")

class Class_8011E250 : public Class_80110DEC {
public:
    Class_8011E250();
    virtual ~Class_8011E250();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    char* unk1C;  // its text
    int unk20;    // shown
};

Class_8011E250::Class_8011E250() : unk1C(0)
{
}

Class_8011E250::~Class_8011E250()
{
    unk0->unk44->fn_v03(unk1C);
}

int Class_8011E250::fn_80110F74(Struct_80110F74* ctx)
{
    if (Class_80110DEC::fn_80110F74(ctx)) {
        Class_80111804* alloc = ctx->unk18;
        const int* off = &unk14->unk1C;
        char* p = (char*)alloc->fn_v01(strlen((const char*)off + *off) + 1);
        if (p) {
            strcpy(p, (const char*)off + *off);
            unk1C = p;
            unk20 = 0;
            return 1;
        }
    }
    return 0;
}

void Class_8011E250::fn_v06(unsigned long flags)
{
    Class_8011E3A0_Help* h = lbl_803C020C->unkE4;
    if (h && (flags & 1)) {
        bool on = unk8[0] != 0.0f;
        if (on) {
            if (!unk20) {
                h->fn_v02(unk1C);
            }
        } else if (unk20) {
            h->fn_v03(unk1C);
        }
        unk20 = on;
    }
}

// The projector ("projector"): a fixed shadow

class Class_8011A4F0 : public Class_800FD498 {
public:
    Class_8011A4F0();
    virtual ~Class_8011A4F0();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    void* unk24;  // the texture
    int unk28;
    Class_80139D7C* unk2C;
    std::vector<Struct_800FB90C> unk30;  // its cells
};

Class_8011A4F0::~Class_8011A4F0()
{
    for (unsigned int i = 0; i < unk30.size(); i++) {
        Struct_80132914_Zone* z =
            ((Class_800FB764*)lbl_803C020C->unkD8->unk60)->fn_800FB8C4(unk30[i].unk0);
        z->fn_800F9558(unk2C);
    }
    fn_8011E620_free(unk0->unk44, unk2C);
}

int Class_8011A4F0::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 368 instructions differ
    // (ours has 1 fewer), starting before the call to Class_800FD498::fn_80110F74.
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    const char* t = (const char*)unk14;
    unk24 = (void*)fn_8011D84C_inline((const int*)(t + 0x20));
    unk28 = *(const int*)(t + 0x24);
    unk2C = fn_8011E51C_alloc<Class_80139D7C>(ctx->unk18);
    if (!unk2C) {
        return 0;
    }
    unk2C->fn_8013911C(fn_800FD588(), unk24, unk8[2], unk28, (int)unk8[1]);
    int n = *(const int*)(t + 0x28);
    unk30.reserve(n);
    for (int i = 0; i < n; i++) {
        unk30.push_back((*(const Struct_8011A4F0_Cells*)(t + 0x28))[i]);
    }
    if (unk30.begin() == unk30.end()) {
        unk30.assign(ctx->unk8.unk0, ctx->unk8.unk8);
    }
    for (unsigned int i = 0; i < unk30.size(); i++) {
        Struct_80132914_Zone* z =
            ((Class_800FB764*)lbl_803C020C->unkD8->unk60)->fn_800FB8C4(unk30[i].unk0);
        z->unk44.push_back(unk2C);
    }
    return 1;
}

// The projector's update

void Class_8011A4F0::fn_v06(unsigned long flags)
{
    if (flags & 0x40000006) {
        unk2C->fn_8013911C(fn_800FD588(), unk24, unk8[2], unk28, (int)unk8[1]);
    }
}

#include "elem/unk_static48.h"

Vec fn_8011B99C(const Mat& m, const Vec& p)
{
    // NON-MATCHING: its callers call it, as here, but the original emits it among the header's
    // inline functions (after the puppet master's destructor), not last
    Vec r;
    fn_80195C18(m, p, r);
    return r;
}

inline void* fn_8006CAE0(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

#include "elem/unk_static88.h"
