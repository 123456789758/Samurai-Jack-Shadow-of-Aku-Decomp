#line 2 "c:/ad/jack/src/game/unk_800F0768.cpp"
// The animation player (game/unk_800F0768.h): a model's joints and attachment points posed by up to
// four blended animation channels (each maps its tracks to joints by name), its detail levels'
// meshes drawn with a material each, its bounds and swept test. All names are placeholders (see
// CLAUDE.md).
// NON-MATCHING: 20 of 57 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include <string.h>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/gameshader.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "game/unk_800F0768.h"

ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
const Struct_8016CC7C_Joint* findSkeletonJoint(const Struct_8016C984* m, const char* name);  // a joint by name
const Struct_8016CA48* findMeshPart(const char* m, const char* name);  // an attachment point by name
void fn_8016CA48(const Struct_8016CA48* p, const Struct_8016CA48_Anim* a, float t, float* out, unsigned int lo,
                 unsigned int hi);  // samples a point's tracks
void fn_8016CC7C(const Struct_8016CC7C_Joint* j, const Struct_8016CC7C* pose, const Vec& parentScale, Mat& m);
void fn_80171F9C(float t, float scale, const ChannelCurve* track, unsigned short* hint, float* out);
void fn_8015EB6C(int n);  // starts a skinned mesh's matrices
void setPaletteProductMirrored(int i, const float (*bind)[4], const float (*m)[4]);  // a matrix, mirrored
void setPaletteProduct(int i, const float (*bind)[4], const float (*m)[4]);  // a matrix
void fn_8015EBE8();
Quat fn_8018DF30(const Quat& a, const Quat& b, int axis, float t);  // slerp
Quat fn_8018E558(const Quat& a, const Quat& b, float t);            // nlerp
void transformPoint(const Mat& m, const Vec& in, Vec& out);  // transforms a point
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
extern SettingHandle g_renderCritters;  // render/critters
extern const float g_channelScales[12];  // the tracks' scales (elem/unk_8016C46C.cpp)
extern const float g_frameRate;      // frames per second

static int lbl_803BEF4C = 0;  // the last joint found by name
static int lbl_803BEF50 = 0;  // the last attachment point found by name

// A self-relative offset (1 is none)
static inline const void* fn_800F0768_rel(const int* p)
{
    return (const char*)p + *p;
}

static inline const void* fn_800F0768_inline(const int* p)
{
    return *p == 1 ? 0 : fn_800F0768_rel(p);
}

static inline const Struct_8016CC7C_Joint* fn_800F0768_inline2(const Struct_8016C984* m, int i)  // a joint
{
    return (const Struct_8016CC7C_Joint*)(m->unk0.fn_8016C984_inline() + i * sizeof(Struct_8016CC7C_Joint));
}

static inline const Struct_8016CA48* fn_800F0768_inline3(const Struct_8016C984* m, int i)  // an attachment point
{
    return (const Struct_8016CA48*)(m->unk10.fn_8016C984_inline() + i * sizeof(Struct_8016CA48));
}

// A self-relative list of offsets: the number, then where they are
struct Struct_800F1768_List {
    const int* fn_800F1768_inline() const { return (const int*)((const char*)&unk4 + unk4); }
    const int& operator[](int i) const { return fn_800F1768_inline()[i]; }

    int unk0;
    int unk4;
};

static inline const Struct_800F32A0_Lod* fn_800F0768_inline4(const Struct_8016C984* m, int i)  // a detail level
{
    return (const Struct_800F32A0_Lod*)fn_800F0768_inline(&(*(const Struct_800F1768_List*)&m->unk8)[i]);
}

// The larger and the smaller of two values (fn_800F13A0's clamps)
static inline float fn_800F13A0_inline(float a, float b)
{
    if (b <= a) {
        return a;
    }
    return b;
}

static inline float fn_800F13A0_inline2(float a, float b)
{
    if (a <= b) {
        return a;
    }
    return b;
}

// A value clamped to a range
static inline float fn_800F0768_inline5(float v, float lo, float hi)
{
    float r = lo;
    if (v > lo) {
        r = hi;
        if (v < hi) {
            r = v;
        }
    }
    return r;
}

// The same clamp with the lower bound in an else (fn_800F4DA4 compiles to that, fn_800F4CA0 not)
static inline float fn_800F0768_inline6(float v, float lo, float hi)
{
    float r;
    if (v > lo) {
        r = hi;
        if (v < hi) {
            r = v;
        }
    } else {
        r = lo;
    }
    return r;
}

// A scratch block of n Ts
template <class T>
class Class_800F0768_Buf : public ScratchBlock {
public:
    Class_800F0768_Buf(unsigned long n) : ScratchBlock(n * sizeof(T))
    {
        T* first = (T*)mStart;
        unsigned long cap = (mEnd - mStart) / sizeof(T);
        unsigned long m = n;
        if (m > cap) {
            m = cap;
        }
        unkC = m;
        for (T* p = first; p != first + m; p++) {
            new (p) T();
        }
    }
    ~Class_800F0768_Buf()
    {
        for (T* p = (T*)mStart + unkC; p != (T*)mStart;) {
            --p;
            p->~T();
        }
    }
    T& operator[](int i) { return ((T*)mStart)[i]; }

    unsigned long unkC;
};

// A channel's sample of a joint (cleared when made)
struct Struct_800F2A58_Sample {
    Struct_800F2A58_Sample() { memset(this, 0, sizeof(*this)); }

    float unk0[12];
};

// A joint's sample and what the channels add up to
struct Struct_800F1F80 {
    Struct_800F1F80() {}

    Struct_8016CC7C unk0;
    Struct_8016CC7C unk30;  // the weights' sum at 0x4C
};

Struct_800F4A60* Class_800F0F28::fn_800F4A60(const char* bone)
{
    for (int i = 0; i < unk40->unk10.unk0; i++) {
        const Struct_8016CA48* p = fn_800F0768_inline3(unk40, i);
        if (!strcmp((const char*)p + p->unk0, bone)) {
            return &unk4C[i];
        }
    }
    return 0;
}

Struct_800F5360* Class_800F0F28::fn_800F4AFC(const char* bone)
{
    for (int i = 0; i < unk40->unk0.unk0; i++) {
        const Struct_8016CC7C_Joint* j = fn_800F0768_inline2(unk40, i);
        if (!strcmp((const char*)j + j->unk0, bone)) {
            return &unk48[i];
        }
    }
    return 0;
}

Struct_800F5360::Struct_800F5360()
{
    unk0 = g_identity;
    unkB0 = 0;
    unkB4 = 0;
    unkB8 = 0;
    unkB9 = 1;
    unkBA = 0;
    unkBB = 1;
    unkBC = 0;
    std::fill_n(unk80.unk0, 12, 0.0f);
}

Struct_800F4A60::Struct_800F4A60()
{
    unk0 = 0;
    std::fill_n(unk4.unk0, 12, 0.0f);
}

void Class_800F0F28::fn_800F4CA0(float t, const char* name, int anim, float* out, unsigned long lo, unsigned long hi)
{
    // NON-MATCHING: 12 of 65 instructions differ (ours has 2 fewer), starting before the call to
    // findMeshPart.
    const Struct_8016CA48_Anim* a = (const Struct_8016CA48_Anim*)anim;
    float c = fn_800F0768_inline5(t, 0.0f, a->unk10);
    fn_8016CA48(findMeshPart((const char*)unk40, name), a, c, out, lo, hi);
    if ((int)unk1B0 < 0) {
        if (lo < 9 && hi > 8) {
            out[8 - lo] = -out[8 - lo];
        }
        if (lo < 2 && hi > 1) {
            out[1 - lo] = -out[1 - lo];
        }
        if (lo < 3 && hi > 2) {
            out[2 - lo] = -out[2 - lo];
        }
    }
}

void Class_800F0F28::fn_800F4DA4(float t, const Struct_800F4A60* p, int anim, float* out, unsigned long lo,
                                 unsigned long hi)
{
    // NON-MATCHING: the original has `lfs f12, lbl_80235D9C@l(r9)` where ours has `lfs f13,
    // [.rodata]+0xcc@l(r9)`; the original has `lfs f13, 0x10(r5)` where ours has `lfs f1, 0x10(r5)`
    // near the call to fn_8016CA48.
    const Struct_8016CA48_Anim* a = (const Struct_8016CA48_Anim*)anim;
    float c = fn_800F0768_inline6(t, 0.0f, a->unk10);
    fn_8016CA48(p->unk0, a, c, out, lo, hi);
    if ((int)unk1B0 < 0) {
        if (lo < 9 && hi > 8) {
            out[8 - lo] = -out[8 - lo];
        }
        if (lo < 2 && hi > 1) {
            out[1 - lo] = -out[1 - lo];
        }
        if (lo < 3 && hi > 2) {
            out[2 - lo] = -out[2 - lo];
        }
    }
}

void Class_800F0F28::fn_800F4E98(float speed)
{
    unk84[unk50].unk1C = speed;
    for (unsigned int i = 0; i < 4; i++) {
        unk84[i].unk1C = speed;
    }
}

float Class_800F0F28::fn_800F4EC4()
{
    return unk84[unk50].unk1C;
}

void Class_800F0F28::fn_800F4ED8(float t, int a)
{
    if (a) {
        for (int i = 0; i < 4; i++) {
            if (unk84[i].unk0 == (const Struct_8016CA48_Anim*)a) {
                unk84[i].unk18 = t;
                unk84[i].unk14 = t;
            }
        }
        return;
    }
    unk84[unk50].unk18 = t;
}

unsigned long Class_800F0F28::fn_800F4F2C()
{
    return unk84[unk50].unk4;
}

void Class_800F0F28::fn_800F4F40(float t)
{
    unk84[unk50].unkC = t;
}

float Class_800F0F28::fn_800F4F54()
{
    return unk84[unk50].unkC;
}

float Class_800F0F28::fn_800F4F68()
{
    return unk84[unk50].unk10;
}

void Class_800F0F28::fn_800F4F7C(float t)
{
    unk84[unk50].unk20 = t;
    unk84[unk50].unk4 |= 0x20;
    unk84[unk50].unk4 &= ~0x40;
}

float Class_800F0F28::fn_800F4FBC()
{
    Struct_800F0768_Channel* c = &unk84[unk50];
    if (!c->unk0) {
        return 0.0f;
    }
    return c->unkC / c->unk0->unk10;
}

float Class_800F0F28::fn_800F4FF4()
{
    const Struct_800F0768_Channel& c = unk84[unk50];
    if (!c.unk0) {
        return 0.0f;
    }
    return c.unk0->unk10;
}

int Class_800F0F28::fn_800F5020(const char* name)
{
    if (lbl_803BEF4C < unk40->unk0.unk0) {
        const Struct_8016CC7C_Joint* j = fn_800F0768_inline2(unk40, lbl_803BEF4C);
        if (!strcmp((const char*)j + j->unk0, name)) {
            return lbl_803BEF4C;
        }
    }
    const Struct_8016C984* m = unk40;
    const Struct_8016CC7C_Joint* j = findSkeletonJoint(m, name);
    int i;
    if (j) {
        i = j - fn_800F0768_inline2(m, 0);
    } else {
        i = -1;
    }
    if (i != -1) {
        lbl_803BEF4C = i;
    }
    return i;
}

int Class_800F0F28::fn_800F50DC(const char* name)
{
    __typeof__(unk40->unk10)& r_unk10 = unk40->unk10;
    if (lbl_803BEF50 < r_unk10.unk0) {
        const Struct_8016CA48* p = fn_800F0768_inline3(unk40, lbl_803BEF50);
        if (!strcmp((const char*)p + p->unk0, name)) {
            return lbl_803BEF50;
        }
    }
    const Struct_8016C984* m = unk40;
    int i;
    const Struct_8016CA48* p = findMeshPart((const char*)m, name);
    if (p) {
        i = p - fn_800F0768_inline3(m, 0);
    } else {
        i = -1;
    }
    if (i != -1) {
        lbl_803BEF50 = i;
    }
    return i;
}

void Class_800F0F28::fn_800F51A0(float s, int joint)
{
    Struct_8016CC7C_Joint* j = const_cast<Struct_8016CC7C_Joint*>(unk48[joint].unkB0);
    j->unk30.unk0[4] = s;
    j->unk30.unk0[5] = s;
    j->unk30.unk0[6] = s;
}

void Class_800F0F28::fn_800F51C0(const char* name, int on)
{
    int i = fn_800F5020(name);
    float s;
    if (on) {
        s = 0.01f;
    } else {
        s = 1.0f;
    }
    Struct_8016CC7C_Joint* j = const_cast<Struct_8016CC7C_Joint*>(unk48[i].unkB0);
    j->unk30.unk0[4] = s;
    j->unk30.unk0[5] = s;
    j->unk30.unk0[6] = s;
}

Vec Class_800F0F28::fn_800F52B8(const char* bone)
{
    int n = unk40->unk10.unk0;
    for (int i = 0; i < n; i++) {
        const Struct_8016CA48* p = unk4C[i].unk0;
        if (!strcmp((const char*)p + p->unk0, bone)) {
            return fn_800F1A54(&unk4C[i]);
        }
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

int Class_800F0F28::fn_800F5360()
{
    return unk40->unk0.unk0;
}

int Class_800F0F28::fn_800F536C()
{
    return unk40->unk10.unk0;
}

int Class_800F0F28::fn_800F5378()
{
    return unk40->unk8.unk0;
}

void Class_800F0F28::fn_800F5384()
{
    for (int i = 0; i < 4; i++) {
        fn_800F1B94(&unk84[i]);
    }
}

void Class_800F0F28::fn_800F53CC(int i, void* a)
{
    unk198[i] = (MaterialDef*)a;
}

void Class_800F0F28::fn_800F53DC()
{
    for (int i = 0; i < (int)unk198.size(); i++) {
        if (unk198[i]) {
            delete unk198[i];
        }
        unk198[i] = 0;
    }
}

void* Class_800F0F28::fn_800F5468(int i)
{
    return unk194[i].mDef;
}

int Class_800F0F28::fn_800F0768(const char* name)
{
    // NON-MATCHING: 31 of 91 instructions differ (ours has 2 fewer), starting before the call to
    // strcmp.
    int n = unk40->unk10.unk0;
    for (int i = 0; i < n; i++) {
        const Struct_8016CA48* p = fn_800F0768_inline3(unk40, i);
        if (!strcmp((const char*)p + p->unk0, name)) {
            return i | 0x8000;
        }
    }
    for (int i = 0; i < unk40->unk0.unk0; i++) {
        const Struct_8016CC7C_Joint* j = fn_800F0768_inline2(unk40, i);
        if (!strcmp((const char*)j + j->unk0, name)) {
            int r = i | 0x4000;
            for (int k = i; k >= 0 && !unk48[k].unkBA; k = unk48[k].unkB0->unk8) {
                unk48[k].unkB9 = 1;
                unk48[k].unkBA = 1;
            }
            return r;
        }
    }
    return 0;
}

void Struct_800F4A60::fn_800F08D4(AABox& box, Mat& m) const
{
    Vec e = Vec(*(const Vec*)&unk4.unk0[4]) * unk4.unk0[11];
    box.mMin = -e;
    box.mMax = e;
    Quat q(*(const Quat*)&unk4.unk0[0]);
    q.toMatrix(m);
    *(Vec*)m.mValues[3] += Vec(*(const Vec*)&unk4.unk0[8]);
}

Class_800F0F28::Class_800F0F28(void* model, TaskManager* mgr)
    : unk40((Struct_8016C984*)model), unk44(mgr), unk50(0), unk54(0.25f), unk58(0),
      unk5C(0.0f, 0.0f, 0.0f, 0.0f), unk6C(0.0f, 0.0f, 0.0f, 0.0f), unk7C(0), unk80(0)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 54 of 329 instructions differ,
    // starting before the call to PSMTX44Identity.
    Struct_8016C984* m = (Struct_8016C984*)model;
    unk1B0 &= 0x3FFFFFFF;
    PSMTX44Identity(unk0.mValues);
    int n = m->unk0.unk0;
    unk48 = new Struct_800F5360[n];
    for (int i = 0; i < n; i++) {
        const Struct_8016CC7C_Joint* j = fn_800F0768_inline2(m, i);
        int p = j->unk8;
        unk48[i].unkB0 = j;
        unk48[i].unkB4 = p >= 0 ? &unk48[p] : 0;
    }
    n = m->unk10.unk0;
    unk4C = new Struct_800F4A60[n];
    for (int i = 0; i < n; i++) {
        unk4C[i].unk0 = fn_800F0768_inline3(m, i);
    }
    for (int i = 0; i < 4; i++) {
        unk84[i].unk8 = 0;
        unk84[i].unk4 = 0;
        unk84[i].unk14 = 0.0f;
    }
    int meshes = 0;
    const int* l = (const int*)m->unk8.fn_8016C984_inline();
    for (int i = 0; i < m->unk8.unk0; i++) {
        const Struct_800F32A0_Lod* d = (const Struct_800F32A0_Lod*)((const char*)&l[i] + l[i]);
        if (meshes < d->unk0) {
            meshes = d->unk0;
        }
    }
    unk194 = new GameShader[meshes];
    unk198.clear();
    for (int i = 0; i < meshes; i++) {
        unk198.push_back(0);
    }
    unk1A8 = 0;
    unk1AC = 0;
}

Vec Class_800F0F28::fn_800F0F28(float t, const char* bone, int anim)
{
    // NON-MATCHING: 13 of 49 instructions differ (ours has 2 fewer), starting before the call to
    // findMeshPart.
    Vec v;
    fn_800F4CA0(t, bone, anim, &v.mX, 8, 11);
    return v;
}

Vec Class_800F0F28::fn_800F0FEC(float t, const Struct_800F4A60* p, int anim)
{
    // NON-MATCHING: the original has `lfs f12, lbl_80235CE0@l(r9)` where ours has `lfs f13,
    // [.rodata]+0xe8@l(r9)`; the original has `lfs f13, 0x10(r6)` where ours has `lfs f1, 0x10(r6)`
    // near the call to fn_8016CA48.
    Vec v;
    fn_800F4DA4(t, p, anim, &v.mX, 8, 11);
    return v;
}

static inline Vec fn_800F0768_inline7(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

void Class_800F0F28::fn_800F109C(float dt, Vec* move, Quat* turn, int anim)
{
    // NON-MATCHING: 103 of 193 instructions differ, starting before the call to
    // Class_800F0F28::fn_800F1B94.
    int k = unk50;
    if (anim) {
        for (int i = 0; i < 4; i++) {
            if (unk84[i].unk4 && unk84[i].unk0 == (const Struct_8016CA48_Anim*)anim) {
                k = i;
            }
        }
    }
    Struct_800F0768_Channel* c = &unk84[k];
    const Struct_8016CA48_Anim* a = c->unk0;
    if (!a) {
        move->mX = 0.0f;
        move->mY = 0.0f;
        move->mZ = 0.0f;
        turn->mW = 1.0f;
        turn->mX = 0.0f;
        turn->mY = 0.0f;
        turn->mZ = 0.0f;
        return;
    }
    fn_800F1B94(c);
    float now = c->unkC;
    float was = fn_800F0768_inline5(now - dt * c->unk1C, 0.0f, a->unk10);
    const Struct_8016CA48* root = (const Struct_8016CA48*)fn_800F0768_inline(&unk40->unk18);
    Struct_8016CC7C p0;
    Struct_8016CC7C p1;
    fn_8016CA48(root, a, was, p0.unk0, 0, 11);
    fn_8016CA48(root, a, now, p1.unk0, 0, 11);
    if ((int)unk1B0 < 0) {
        p0.unk0[8] = -p0.unk0[8];
        p0.unk0[1] = -p0.unk0[1];
        p0.unk0[2] = -p0.unk0[2];
        p1.unk0[8] = -p1.unk0[8];
        p1.unk0[1] = -p1.unk0[1];
        p1.unk0[2] = -p1.unk0[2];
    }
    Vec v0(p0.unk0[8], p0.unk0[9], p0.unk0[10]);
    Vec v1(p1.unk0[8], p1.unk0[9], p1.unk0[10]);
    Quat q0(*(const Quat*)p0.unk0);
    Quat q1(p1.unk0[0], p1.unk0[1], p1.unk0[2], p1.unk0[3]);
    Quat inv = q0.inverse();
    *move = fn_800F0768_inline7(inv, Vec(v1.mX - v0.mX, v1.mY - v0.mY, v1.mZ - v0.mZ));
    *turn = inv * q1;
}

void Class_800F0F28::fn_800F13A0(int anim, int mode)
{
    // NON-MATCHING: an if/else is laid out the other way round; 46 of 245 instructions differ (ours
    // has 3 more), starting before the call to Class_800F0F28::fn_800F1768.
    const Struct_8016CA48_Anim* a = (const Struct_8016CA48_Anim*)anim;
    unsigned long flags = mode;
    unk80 = 0;
    unk54 = 0.25f;
    unk7C = 0;
    if (!(flags & 8)) {
        for (int i = 0; i < 4; i++) {
            if (unk84[i].unk4) {
                (unk84[i]).unk4 = (unk84[i].unk4 & ~0x2000) | 0x4000;
            }
        }
    }
    Struct_800F0768_Channel* cur = &unk84[unk50];
    float start;
    if (cur->unk4 && !(flags & 0x80)) {
        start = cur->unk10;
    } else {
        start = 0.0f;
    }
    int keep;
    if ((flags & 5) == 4) {
        keep = 0;
    } else {
        keep = 1;
    }
    float frac;
    if (cur->unk0) {
        frac = cur->unkC / cur->unk0->unk10;
    } else {
        frac = 0.0f;
    }
    Struct_800F0768_Channel* c = 0;
    float best = 1000.0f;
    for (int i = 0; i < 4; i++) {
        if (unk84[i].unk0 == a && keep) {
            unk50 = i;
            c = &unk84[i];
            break;
        }
        unsigned long f = (unk84[i]).unk4;
        if (!f) {
            best = 0.0f;
            c = &unk84[i];
            unk50 = i;
        } else {
            float w = unk84[i].unk14;
            if (f & 0x2000) {
                w += 100.0f;
            }
            if (w < best) {
                unk50 = i;
                c = &unk84[i];
                best = unk84[i].unk14;
            }
        }
    }
    if (a) {
        int same = 0;
        if (c->unk4) {
            same = c->unk0 == a;
        }
        c->unk4 = (flags & ~0x4000) | 0x3000;
        c->unk1C = 1.0f;
        if (same) {
            c->unk14 = fn_800F13A0_inline(c->unk14, 0.01f);
            if (flags & 4) {
                start = fn_800F13A0_inline2(start, a->unk10);
                c->unk18 = 1.0f;
                c->unkC = start;
                c->unk10 = 0.0f;
            }
        } else {
            c->unk0 = a;
            c->unk8 = unk44->mFrame;
            if (flags & 0x100) {
                start = frac * a->unk10;
            } else {
                start = fn_800F13A0_inline2(start, a->unk10);
            }
            c->unk14 = 0.01f;
            c->unk10 = 0.0f;
            c->unkC = start;
            c->unk24.clear();
            c->unk34.clear();
            c->unk18 = 1.0f;
            c->unk20 = a->unk10;
            fn_800F1768(c);
        }
    } else {
        c->unk0 = 0;
        c->unk4 = 0;
        c->unk24.clear();
        c->unk34.clear();
    }
    if (flags & 1) {
        for (Struct_800F0768_Channel* p = unk84; p != (unk84 + 4); p++) {
            if (p->unk4 & 0x2000) {
                p->unk14 = p->unk18;
            } else {
                p->unk4 = 0;
                p->unk14 = 0.0f;
            }
        }
    }
}

void Class_800F0F28::fn_800F1768(Struct_800F0768_Channel* c)
{
    // NON-MATCHING: register allocation differs near the call to strcmp.
    if (!c->unk4) {
        return;
    }
    const Struct_8016CA48_Anim* a = c->unk0;
    unsigned long n = a->unk0;
    c->unk24.resize(n);
    for (int i = 0; i < (int)n; i++) {
        const int& o = (*(const Struct_800F1768_List*)&c->unk0->unk0)[i];
        const ChannelCurve* t = (const ChannelCurve*)((const char*)&o + o);
        c->unk24[i].unk0 = fn_800F5020((const char*)t + t->mName);
    }
    n = c->unk0->unk8;
    c->unk34.resize(n);
    for (int i = 0; i < (int)n; i++) {
        const int& o = (*(const Struct_800F1768_List*)&c->unk0->unk8)[i];
        const ChannelCurve* t = (const ChannelCurve*)((const char*)&o + o);
        c->unk34[i].unk0 = fn_800F50DC((const char*)t + t->mName);
    }
}

static inline Vec fn_800F1A54_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

Vec Class_800F0F28::fn_800F1A54(const Struct_800F4A60* a)
{
    Vec p(0.0f, 0.0f, 0.0f);
    p = Vec(*(const Vec*)&a->unk4.unk0[8]);
    if ((int)unk1B0 < 0) {
        p.mX = -p.mX;
        p = fn_800F1A54_inline(unk0, p);
        p.mX = -p.mX;
    } else {
        p = fn_800F1A54_inline(unk0, p);
    }
    return p;
}

void Class_800F0F28::fn_800F1B94(Struct_800F0768_Channel* c)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); an if/else is laid out the other way round; 23 of 121 instructions differ (ours
    // has 7 fewer), starting before the call to fmodf.
    unsigned long f = c->unk4;
    if (!f) {
        return;
    }
    int frame = unk44->mFrame;
    unsigned int frames = frame - c->unk8;
    if (!frames) {
        return;
    }
    float dt = (float)frames * unk44->mScaledFrameTime;
    float len = c->unk0->unk10;
    float fade = dt / unk54;
    if (f & 0x2000) {
        float w = c->unk14 + fade;
        float t = c->unk18;
        if (c->unk18 > w) {
            t = w;
        }
        c->unk14 = t;
    } else if (f & 0x4000) {
        float w = c->unk14 - fade;
        float t = 0.0f;
        if (w > 0.0f) {
            t = w;
        }
        c->unk14 = t;
        if (t == 0.0f) {
            c->unk4 = 0;
            return;
        }
    }
    float was = c->unkC;
    float t = dt * c->unk1C + was;
    c->unk8 = frame;
    c->unkC = t;
    c->unk10 = 0.0f;
    if (!(!(c->unk4 & 2))) {
        float r = fmodf(t, len);
        if (r != c->unkC) {
            c->unkC = r;
            c->unk4 |= 0x10;
        }
    } else {
        float r = fn_800F0768_inline5(t, 0.0f, len);
        if (r != c->unkC) {
            c->unk10 = c->unkC - r;
            c->unkC = r;
            c->unk4 |= 0x10;
        }
    }
    if (c->unk4 & 0x20) {
        int before = was < c->unk20;
        int after = c->unkC < c->unk20;
        if (c->unkC >= was ? before != after : before == after) {
            c->unk4 |= 0x40;
        }
    }
}

void Class_800F0F28::fn_800F1D78()
{
    int n = unk40->unk0.unk0;
    int i;
    for (i = 0; i < n; i++) {
        unk48[i].unkB9 = unk48[i].unkBA;
    }
    const Struct_800F32A0_Lod* l = fn_800F0768_inline4(unk40, unk58);
    for (i = 0; i < l->unk0; i++) {
        const Struct_800F32A0_Mesh& m = (*l)[i];
        int count = m.unk4;
        for (int j = 0; j < count; j++) {
            int k = (*(const Struct_800F1768_List*)&m.unk4)[j];
            while (k >= 0 && !unk48[k].unkB9) {
                unk48[k].unkB9 = 1;
                k = unk48[k].unkB0->unk8;
            }
        }
    }
}

void Class_800F0F28::fn_800F1EB0()
{
    // Matches, but at 69 RTL insns it is inlinable (the limit is 72), so fn_800F1F80 and
    // fn_800F2A58 inline it where the original calls it
    int n = fn_800F5360();
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < 12; j++) {
            unk48[i].unk80.unk0[j] = unk48[i].unkB0->unk30.unk0[j];
        }
    }
    int m = fn_800F536C();
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < 12; j++) {
            unk4C[i].unk4.unk0[j] = unk4C[i].unk0->unk4.unk0[j];
        }
    }
    fn_800F28D4();
}

static inline Vec4 operator+(const Vec4& a, const Vec4& b)
{
    return Vec4(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ, a.mW + b.mW);
}

static inline Vec4 operator-(const Vec4& a, const Vec4& b)
{
    return Vec4(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ, a.mW - b.mW);
}

static inline Vec4 operator*(const Vec4& a, float s)
{
    return Vec4(a.mX * s, a.mY * s, a.mZ * s, a.mW * s);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

void Class_800F0F28::fn_800F1F80(float dt, const Mat& m)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; an if/else is laid out the other
    // way round; 308 of 597 instructions differ (ours has 28 fewer), starting before the call to
    // Class_800F0F28::fn_800F2A58.
    if (!unk7C || dt < 0.0f || unk7C + (int)(dt * 60.0f) < (unsigned long)unk44->mFrame) {
        fn_800F2A58();
        unk0 = m;
        if ((int)unk1B0 < 0) {
        unk0.mValues[0][1] = -unk0.mValues[0][1];
        unk0.mValues[1][0] = -unk0.mValues[1][0];
        unk0.mValues[0][2] = -unk0.mValues[0][2];
        unk0.mValues[2][0] = -unk0.mValues[2][0];
        unk0.mValues[3][0] = -unk0.mValues[3][0];
    }
        unk7C = unk44->mFrame;
        for (int i = 0; i < 4; i++) {
        fn_800F1B94(&unk84[i]);
    }
        float total = 0.0f;
        for (int i = 0; i < 4; i++) {
        if (unk84[i].unk4) {
            total += unk84[i].unk14;
        }
    }
        if (total == 0.0f) {
        fn_800F1EB0();
        return;
    }
        int n = unk40->unk0.unk0;
        Class_800F0768_Buf<Struct_800F1F80> buf(n);
        for (int i = 0; i < n; i++) {
        for (int j = 0; j < 12; j++) {
            buf[i].unk30.unk0[j] = 0.0f;
        }
    }
        for (int k = 0; k < 4; k++) {
        Struct_800F0768_Channel* c = &unk84[k];
        if (!c->unk4) {
            continue;
        }
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < 12; j++) {
                buf[i].unk0.unk0[j] = unk48[i].unkB0->unk30.unk0[j];
            }
        }
        int count = c->unk0->unk0;
        for (int i = 0; i < count; i++) {
            int b = c->unk24[i].unk0;
            if (b != -1 && unk48[b].unkB9) {
                const ChannelCurve* t = (const ChannelCurve*)fn_800F0768_inline(
                    (const int*)((const char*)&c->unk0->unk4 + c->unk0->unk4) + i);
                int f = (t->mChannels >> 12) & 15;
                fn_80171F9C(c->unkC * g_frameRate, g_channelScales[f], t, &c->unk24[i].unk2, &buf[b].unk0.unk0[f]);
            }
        }
        float w = c->unk14 / total;
        for (int i = 0; i < n; i++) {
            if (!unk48[i].unkB9) {
                continue;
            }
            float* s = buf[i].unk0.unk0;
            float* acc = buf[i].unk30.unk0;
            float wi = w * s[7];
            if (wi < 0.0f) {
                wi = 0.0f;
            }
            acc[7] += wi;
            float f = wi / acc[7];
            Vec4 p(*(const Vec4*)&s[8]);
            Vec sc(*(const Vec*)&s[4]);
            Quat q(*(const Quat*)&s[0]);
            float r = fastRsqrt(q.lengthSquared());
            if (q.mW < 0.0f) {
                r = -r;
            }
            q.mX *= r;
            q.mZ *= r;
            q.mY *= r;
            q.mW *= r;
            Vec4& ap = *(Vec4*)&acc[8];
            Vec& asc = *(Vec*)&acc[4];
            Quat& aq = *(Quat*)&acc[0];
            if (acc[7] != wi) {
                if (unk48[i].unkB0->unkA) {
                    if (k == unk50) {
                        p = ap;
                        sc = asc;
                        q = aq;
                    }
                } else {
                    p = ap + (p - ap) * f;
                    sc = asc + (sc - asc) * f;
                    q = fn_8018DF30(aq, q, 0, f);
                }
            }
            ap = p;
            asc = sc;
            aq = q;
        }
    }
        for (int i = 0; i < n; i++) {
        unsigned long* a = (unsigned long*)buf[i].unk30.unk0;
        unsigned long* b = (unsigned long*)unk48[i].unk80.unk0;
        unsigned long ds = (b[5] ^ a[5]) | (b[4] ^ a[4]) | (b[6] ^ a[6]);
        if (!((b[10] ^ a[10]) | ((b[9] ^ a[9]) | ((b[1] ^ a[1]) | (b[0] ^ a[0]) | (b[2] ^ a[2]) | (b[3] ^ a[3]) | ds | (b[8] ^ a[8]))) | (b[11] ^ a[11]))) {
            unk48[i].unkBB = 0;
        } else {
            for (int j = 0; j < 12; j++) {
                if (j != 7) {
                    b[j] = a[j];
                }
            }
            unk48[i].unkB8 = 0;
            unk48[i].unkBB = ds != 0;
        }
    }
        fn_800F28D4();
    }
}

void Class_800F0F28::fn_800F28D4()
{
    // NON-MATCHING: 23 of 97 instructions differ (ours has 4 fewer), starting before the call to
    // fn_8016CC7C.
    int n = unk40->unk0.unk0;
    for (int i = 0; n> i; i++) {
        Struct_800F5360* b = &unk48[i];
        if (!b->unkB9) {
            continue;
        }
        const Struct_8016CC7C_Joint* j = b->unkB0;
        if (j->unk8 < 0) {
            static Vec one(1.0f, 1.0f, 1.0f);
            if (!b->unkB8 || (b->unkB4 && b->unkB4->unkBB && j->unkB)) {
                b->unkB8 = 1;
                if (!b->unkBC) {
                    fn_8016CC7C(j, &b->unk80, one, b->unk0);
                }
            }
            PSMTX44Concat(b->unk0.mValues, unk0.mValues, b->unk40.mValues);
        } else {
            Struct_800F5360* p = &unk48[j->unk8];
            if (!b->unkB8 || (b->unkB4 && b->unkB4->unkBB && j->unkB)) {
                b->unkB8 = 1;
                if (!b->unkBC) {
                    fn_8016CC7C(j, &b->unk80, *(const Vec*)&p->unk80.unk0[4], b->unk0);
                }
            }
            PSMTX44Concat(b->unk0.mValues, p->unk40.mValues, b->unk40.mValues);
        }
    }
}

void Class_800F0F28::fn_800F2A58()
{
    // NON-MATCHING: 92 of 335 instructions differ, starting before the call to memset.
    if (unk80 == (unsigned long)unk44->mFrame) {
        return;
    }
    unk80 = unk44->mFrame;
    for (int i = 0; i < 4; i++) {
        fn_800F1B94(&unk84[i]);
    }
    float total = 0.0f;
    for (int i = 0; i < 4; i++) {
        if (unk84[i].unk4) {
            total += unk84[i].unk14;
        }
    }
    if (total == 0.0f) {
        fn_800F1EB0();
        return;
    }
    int n = unk40->unk10.unk0;
    Class_800F0768_Buf<Struct_800F2A58_Sample> buf(n);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < 12; j++) {
            unk4C[i].unk4.unk0[j] = 0.0f;
        }
    }
    float sum = 0.0f;
    for (int k = 0; k < 4; k++) {
        Struct_800F0768_Channel* c = &unk84[k];
        if (!c->unk4) {
            continue;
        }
        float w = 0.0f;
        if (total != 0.0f) {
            w = c->unk14 / total;
        }
        float next = sum + w;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < 12; j++) {
                buf[i].unk0[j] = unk4C[i].unk0->unk4.unk0[j];
            }
        }
        int count = c->unk0->unk8;
        for (int i = 0; i < count; i++) {
            int b = c->unk34[i].unk0;
            if (b != -1) {
                const ChannelCurve* t = (const ChannelCurve*)fn_800F0768_inline(
                    (const int*)((const char*)&c->unk0->unkC + c->unk0->unkC) + i);
                int f = (t->mChannels >> 12) & 15;
                fn_80171F9C(c->unkC * g_frameRate, g_channelScales[f], t, &c->unk34[i].unk2, &buf[b].unk0[f]);
            }
        }
        sum = next;
        for (int i = 0; i < n; i++) {
            float* s = buf[i].unk0;
            float* p = unk4C[i].unk4.unk0;
            p[8] += s[8] * w;
            p[9] += s[9] * w;
            p[10] += s[10] * w;
            p[4] += s[4] * w;
            p[5] += s[5] * w;
            p[6] += s[6] * w;
            p[11] += s[11] * w;
            p[7] += s[7] * w;
            Quat q(s[0], s[1], s[2], s[3]);
            float r = fastRsqrt(q.lengthSquared());
            if (q.mW < 0.0f) {
                r = -r;
            }
            q.mW *= r;
            q.mX *= r;
            q.mY *= r;
            q.mZ *= r;
            if (sum > w) {
                q = fn_8018E558(Quat(p[0], p[1], p[2], p[3]), q, w / sum);
            }
            p[0] = q.mX;
            p[1] = q.mY;
            p[2] = q.mZ;
            p[3] = q.mW;
        }
    }
    if ((int)unk1B0 < 0) {
        for (int i = 0; i < n; i++) {
            unk4C[i].unk4.unk0[8] = -unk4C[i].unk4.unk0[8];
            unk4C[i].unk4.unk0[1] = -unk4C[i].unk4.unk0[1];
            unk4C[i].unk4.unk0[2] = -unk4C[i].unk4.unk0[2];
        }
    }
}

void Class_800F0F28::fn_800F2F94(Renderable* r, int pass, int keep, float alpha, float lod)
{
    // NON-MATCHING: the original calls Class_800F0F28::fn_800F32A0 where ours inlines it; a float
    // test the original has in the bso form (cror + bso; unsolved, see CLAUDE.md); 55 of 195
    // instructions differ (ours has 7 fewer), starting before the call to floor.
    if (!g_renderCritters.getValue() || (alpha < 1.0f && !pass)) {
        return;
    }
    float last = unk40->unk8.unk0 - 1;
    if (lod > last) {
        lod = last;
    }
    int l = (int)floor(lod);
    int cur = unk58;
    int use = l;
    float frac = lod - l;
    if (l < cur) {
        use = cur;
        frac = 0.0f;
    }
    if (l != cur && !keep) {
        unk58 = l;
        fn_800F1D78();
    }
    if (frac <= 0.0f) {
        fn_800F32A0(alpha, r, fn_800F0768_inline4(unk40, use), pass, keep);
    } else {
        if (frac < 0.5f) {
            fn_800F32A0(alpha, r, fn_800F0768_inline4(unk40, use), pass, keep);
            fn_800F32A0((frac + frac) * (alpha - 0.0f) + 0.0f, r, fn_800F0768_inline4(unk40, use + 1), pass, keep);
        } else {
            fn_800F32A0(alpha, r, fn_800F0768_inline4(unk40, use + 1), pass, keep);
            fn_800F32A0(((frac - 0.5f) + (frac - 0.5f)) * (0.0f - alpha) + alpha, r, fn_800F0768_inline4(unk40, use),
                        pass, keep);
        }
    }
}

// A mesh to draw (elem/rancid/gamecube/rancid.cpp's Struct_80166508)
struct Struct_800F32A0_Draw {
    short unk0;
    short unk2;
    int unk4;
    int unk8;
    int unkC;
    const void* unk10;
    const void* unk14;
    int unk18;
    const int* unk1C;
};

// Sets a mesh's joint matrices
static inline void fn_800F32A0_inline(Class_800F0F28* p, const Struct_800F32A0_Mesh* m)
{
    int n = m->unk4;
    fn_8015EB6C(n);
    const int* joints = (const int*)((const char*)&m->unk8 + m->unk8);
    if ((int)p->unk1B0 < 0 && p->unk1A8 != 0 && p->unk1AC == p->unk40->unk0.unk0) {
        for (int j = 0; j < n; j++) {
            Struct_800F5360* b = &p->unk48[p->unk1A8[joints[j]]];
            setPaletteProductMirrored(j, b->unkB0->unk60, (const float(*)[4])b->unk40.mValues);
        }
    } else {
        for (int j = 0; j < n; j++) {
            Struct_800F5360* const b = &p->unk48[joints[j]];
            setPaletteProduct(j, b->unkB0->unk60, (const float(*)[4])b->unk40.mValues);
        }
    }
    fn_8015EBE8();
}

void Class_800F0F28::fn_800F32A0(float alpha, Renderable* r, const Struct_800F32A0_Lod* lod, int pass, int keep)
{
    // NON-MATCHING: an if/else is laid out the other way round; 167 of 279 instructions differ
    // (ours has 6 fewer), starting before the call to Class_800F0F28::fn_800F36FC.
    if (alpha < 1.0f && !pass) {
        return;
    }
    if (alpha < 1.0f && pass && (unk1B0 & 0x40000000) && !keep) {
        fn_800F36FC(r, alpha, lod, pass, keep);
        return;
    }
    if (!lod) {
        return;
    }
    for (int i = 0; lod->unk0 > i; i++) {
        const Struct_800F32A0_Mesh* m =
            (const Struct_800F32A0_Mesh*)((const char*)&lod->unk4 + lod->unk4 + i * sizeof(Struct_800F32A0_Mesh));
        GameShader* sh = &unk194[i];
        if (unk198[i]) {
            sh->setDef(unk198[i], r);
        } else {
            sh->setDef((MaterialDef*)fn_800F0768_inline(&m->unk24), r);
        }
        sh->setAlpha(alpha);
        int draw = !keep;
        int t = sh->isTranslucent();
        if (keep || (pass ? t != 0 : t == 0)) {
            fn_800F32A0_inline(this, m);
            Vec4 c0;
            Vec4 c1;
            Vec4 c2;
            if (!draw) {
                sh->fn_80103608(Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            } else {
                if (unk6C.mW != 0.0f) {
                    c0 = sh->setThirdColor(*(const Vec*)&unk6C);
                }
                if (unk5C.mW != 0.0f) {
                    c1 = sh->setSecondColor(*(const Vec*)&unk5C);
                    c2 = sh->setFirstColor(*(const Vec*)&unk5C);
                }
            }
            Struct_800F32A0_Draw dr;
            dr.unk8 = m->unk14;
            dr.unk4 = m->unkC;
            dr.unk0 = 3;
            dr.unkC = 1;
            dr.unk2 = 5;
            dr.unk10 = (const char*)&m->unk10 + m->unk10;
            dr.unk14 = fn_800F0768_inline(&m->unk18);
            dr.unk1C = &lod->unk8;
            sh->fn_80103ECC((Struct_80166508*)&dr, draw ? r->fn_80133748() : 0);
            if (!draw) {
                sh->mSetUp = 0;
            } else {
                if (unk6C.mW != 0.0f) {
                    sh->setThirdColor(*(const Vec*)&c0);
                }
                if (unk5C.mW != 0.0f) {
                    sh->setSecondColor(*(const Vec*)&c1);
                    sh->setFirstColor(*(const Vec*)&c2);
                }
            }
        }
    }
}

void Class_800F0F28::fn_800F36FC(Renderable* r, float alpha, const Struct_800F32A0_Lod* lod, int pass, int keep)
{
    // NON-MATCHING: an if/else is laid out the other way round; 166 of 302 instructions differ
    // (ours has 7 fewer), starting before the call to GameShader::setDef.
    if (!lod) {
        return;
    }
    int n = lod->unk0;
    for (int i = 0; i < n; i++) {
        const Struct_800F32A0_Mesh* m =
            (const Struct_800F32A0_Mesh*)((const char*)&lod->unk4 + lod->unk4 + i * sizeof(Struct_800F32A0_Mesh));
        GameShader* sh = &unk194[i];
        if (unk198[i]) {
            sh->setDef(unk198[i], r);
        } else {
            sh->setDef((MaterialDef*)fn_800F0768_inline(&m->unk24), r);
        }
        sh->setAlpha(alpha);
        int draw = !keep;
        int t = sh->isTranslucent();
        if (keep || (pass ? t != 0 : t == 0)) {
            fn_800F32A0_inline(this, m);
            Vec4 c0;
            Vec4 c1;
            Vec4 c2;
            if (!draw) {
                sh->fn_80103608(Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            } else {
                if (unk6C.mW != 0.0f) {
                    c0 = sh->setThirdColor(*(const Vec*)&unk6C);
                }
                if (unk5C.mW != 0.0f) {
                    c1 = sh->setSecondColor(*(const Vec*)&unk5C);
                    c2 = sh->setFirstColor(*(const Vec*)&unk5C);
                }
            }
            Struct_800F32A0_Draw dr;
            dr.unk0 = 3;
            dr.unk4 = m->unkC;
            dr.unk8 = m->unk14;
            dr.unkC = 1;
            dr.unk2 = 5;
            dr.unk10 = (const char*)&m->unk10 + m->unk10;
            dr.unk14 = fn_800F0768_inline(&m->unk18);
            int ops = sh->mTev.mAlphaCompare;
            float blend = sh->mTev.mAlphaRef;
            dr.unk1C = &lod->unk8;
            // the depth first, then the color
            sh->setAlpha(0.0f);
            sh->setUp();
            sh->mTev.mAlphaCompare = 0;
            sh->mTev.mAlphaRef = 0.0f;
            sh->mTev.mFlagBits.mDepthUpdate = 1;
            sh->fn_80103ECC((Struct_80166508*)&dr, draw ? r->fn_80133748() : 0);
            sh->mTev.mAlphaRef = blend;
            sh->mTev.mAlphaCompare = ops;
            sh->setAlpha(alpha);
            sh->fn_80103ECC((Struct_80166508*)&dr, draw ? r->fn_80133748() : 0);
            if (!draw) {
                sh->mSetUp = 0;
            } else {
                if (unk6C.mW != 0.0f) {
                    sh->setThirdColor(*(const Vec*)&c0);
                }
                if (unk5C.mW != 0.0f) {
                    sh->setSecondColor(*(const Vec*)&c1);
                    sh->setFirstColor(*(const Vec*)&c1);
                }
            }
        }
    }
}

// What a joint sphere hit
struct Struct_800F3BB4_Hit {
    Vec unk0;   // where
    Vec unkC;   // normal
    float unk18;
    float unk1C;
};

static inline Vec fn_800F3BB4_inline(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    rotateVector(m, v, r);
    return r;
}

int Class_800F0F28::fn_800F3BB4(const Mat& m, float scale, const void* b, const Mat* mats, void* o)
{
    const AABox* box = (const AABox*)b;
    Struct_800F3BB4_Hit* out = (Struct_800F3BB4_Hit*)o;
    int count = unk40->unk0.unk0;
    for (int i = 0; i < count; i++) {
        Struct_800F5360* j = &unk48[i];
        float r = j->unk80.unk0[11] * scale;
        if (r > 0.0f) {
            Vec w = fn_800F1A54_inline(m, Vec(*(const Vec*)j->unk40.mValues[3]));
            Vec l = fn_800F1A54_inline(mats[1], w);
            Vec hit;
            if (box->fn_8017E950(l, r, &hit)) {
                out->unk0 = fn_800F1A54_inline(mats[0], hit);
                out->unkC = fn_800F3BB4_inline(mats[0], (box->mMin + box->mMax) * 0.5f - l);
                float len = out->unkC.lengthSquared();
                if (len != 0.0f) {
                    out->unkC *= fastRsqrt(len);
                }
                out->unk18 = 0.0f;
                out->unk1C = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

// Its position, by value (filled frame-relative; see elem/mud/platform.cpp)
static inline Vec fn_800F3E54_inline(const Mat& m)
{
    return Vec(m.mValues[3][0], m.mValues[3][1], m.mValues[3][2]);
}

void Class_800F0F28::fn_800F3E54(float scale, AABox& out)
{
    out.makeEmpty();
    int n = unk40->unk0.unk0;
    for (int i = 0; n> i; i++) {
        Struct_800F5360* j = &unk48[i];
        float r = j->unk80.unk0[11] * scale;
        if (r > 0.0f) {
            const Mat& m = j->unk40;
            Vec c = fn_800F3E54_inline(m);
            AABox b(c - Vec(r, r, r), c + Vec(r, r, r));
            out.fn_8017EB0C(out, b);
        }
    }
}

Class_800F0F28::~Class_800F0F28()
{
    if (unk48) {
        delete[] unk48;
    }
    if (unk4C) {
        delete[] unk4C;
    }
    if (unk194) {
        delete[] unk194;
    }
}

static inline void fn_800F40F0_inline(Vec& d, const Vec& s)  // a vector copied field by field
{
    d.mX = s.mX;
    d.mY = s.mY;
    d.mZ = s.mZ;
}

void Class_800F0F28::fn_800F40F0(int bone, BoneInfo* out)
{
    int i = bone & 0x3FFF;
    bone &= 0xC000;
    switch (bone) {
    case 0:
    default:
        out->mValid = 0;
        out->mHasMatrix = 0;
        return;
    case 0x4000: {
        Struct_800F5360* b = &unk48[i];
        const float* p = b->unk80.unk0;
        out->mRotation = *(const Quat*)&p[0];
        fn_800F40F0_inline(out->mScale, *(const Vec*)&p[4]);
        fn_800F40F0_inline(out->mPosition, *(const Vec*)&p[8]);
        out->mRadius = b->unk80.unk0[11];
        out->mMatrix = b->unk40;
        if ((int)unk1B0 < 0) {
            out->mRotation.mY = -out->mRotation.mY;
            out->mRotation.mZ = -out->mRotation.mZ;
            out->mPosition.mX = -out->mPosition.mX;
            out->mMatrix.mValues[0][1] = -out->mMatrix.mValues[0][1];
            out->mMatrix.mValues[1][0] = -out->mMatrix.mValues[1][0];
            out->mMatrix.mValues[0][2] = -out->mMatrix.mValues[0][2];
            out->mMatrix.mValues[2][0] = -out->mMatrix.mValues[2][0];
            out->mMatrix.mValues[3][0] = -out->mMatrix.mValues[3][0];
        }
        out->mHasMatrix = 1;
        out->mValid = 1;
        break;
    }
    case 0x8000: {
        Struct_800F4A60* a = &unk4C[i];
        const float* p = a->unk4.unk0;
        Quat q(*(const Quat*)&p[0]);
        q.toMatrix(out->mMatrix);
        scaleRows(out->mMatrix, Vec(*(const Vec*)&p[4]));
        Vec t(*(const Vec*)&p[8]);
        out->mMatrix.mValues[3][0] += t.mX;
        out->mMatrix.mValues[3][1] += t.mY;
        out->mMatrix.mValues[3][2] += t.mZ;
        out->mRotation = *(const Quat*)&p[0];
        fn_800F40F0_inline(out->mScale, *(const Vec*)&p[4]);
        fn_800F40F0_inline(out->mPosition, *(const Vec*)&p[8]);
        out->mRadius = a->unk4.unk0[11];
        out->mHasMatrix = 1;
        out->mValid = 1;
        break;
    }
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
