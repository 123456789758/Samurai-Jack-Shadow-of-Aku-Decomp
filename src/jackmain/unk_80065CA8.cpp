#line 2 "c:/ad/jack/src/jackmain/unk_80065CA8.cpp"
// The characters: a simulated object that is drawn and is the parent of its effects, with a
// species (its parameters), an animation player, a controller, guns and sounds. All characters
// are in a table by id. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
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
#include "elem/mud/material.h"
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

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('t', 'a', 'b', 'l'), 4, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

// A gun: a timer task (jackmain/unk_800E8328.cpp)
class Class_800E8328 : public Task {
};

// What checks whether the player can see a character (jackmain/unk_800654EC.cpp)
class Class_800654EC {
public:
    int fn_80065C74();
};

#include "elem/unk_8014AA04.h"

// The camera, as the simulated object it is
class Class_80068980_Camera : public Thing {
public:
    virtual float fn_v21();  // its field of view
};

struct Contact;
void setModelMatrix(const Mat& m, int a);  // sets the model matrix
Quat rotationFromDirection(const Vec& dir, float roll);
void scaleRows(Mat& m, float s);  // scales it
void transformPoint(const Mat& m, const Vec& p, Vec& out);
float getHeading(const Vec& v);  // heading
CellId getThingCell(Thing* o);  // its cell
void moveThing(Thing* o, const Vec& to);  // moves it
void placeThing(Thing* o, const Vec& pos, LevelCell* cell);
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Contact* out);
TaskManager* fn_80084FB4();
TaskManager* fn_80084FBC();
const SoundData* fn_800D2588(const Struct_800683D4_Params* p, int anim);  // an animation's sound
int fn_800D4300(int a, int b);  // whether the second animation continues the first
int fn_800D4448(Struct_800683D4_Params* p);  // its health
Class_800E8328* fn_800E94A4(const void* desc, Class_800683D4* c);  // makes a gun
Class_8006BB78* fn_8006C318();  // a new controller
extern "C" void PSMTX44Identity(float m[4][4]);
extern Mat g_identity;  // identity
extern const Vec g_blackF;
extern Vec4 g_whiteF;
extern float lbl_803BE958;
extern float lbl_803BE95C;
extern int lbl_803BEAA4;
extern int lbl_803BE56C;  // god mode
extern int lbl_803BFA40;
extern SettingHandle lbl_803BFC8C;
extern SettingHandle lbl_803BFEAC;
extern SharedVarHandle lbl_803BFE98;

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

// Links a task into the bucket of the frame in delay frames (Task::schedule)
static inline void fn_80065CA8_inline(Task* t, unsigned long delay)
{
    TaskManager* mgr = t->mManager;
    int frame = mgr->mFrame + delay;
    t->mFrame = frame;
    if (delay == 0) {
        if (0 > mgr->mRunningPriority) {
            t->linkBefore(mgr->mFrameLists + (frame & 63));
        } else {
            t->linkBefore(mgr->mPriorityLists + t->mPriority);
        }
    } else if (delay < 64) {
        t->linkBefore((frame & 63) + mgr->mFrameLists);
    } else {
        t->linkBefore(&mgr->mLaterList);
    }
}

struct Struct_80065CA8_Draw {
    Renderable* unk0;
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
    setModelMatrix(m, 0);
    if (what == 0x800) {
        unk138->fn_800F2F94(this, 1, 1, unk224, 1.0f);
        for (unsigned long i = 0; i < unk1E0.size(); i++) {
            Struct_80065CA8_Draw d;
            d.unk8 = 1.0f;
            d.unk0 = unk1E0[i];
            unsigned long f = d.unk0->mRenderFlags;
            if (strcmp(unk134->unk0, "jack3") == 0 && (f & 0x808)) {
                d.unk0->mLightCount = 0;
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
    // CameraStack::topIsUsable.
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
    if (g_sim->cameraStack->topIsUsable()) {
        if (g_sim->playerCritter == this && lbl_803BEAA4) {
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
        if (mShadow) {
            ((Shadow*)mShadow)->mOpacity = s;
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
            static SettingHandle lbl_803BFB04("LOD on", 1, 0, 2, 0);
            float lod = 0.0f;
            if (lbl_803BFB04.getValue()) {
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
    setModelMatrix(m, 0);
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
    Renderable::mRenderFlags = 1;
    mPriority = 6;
    const Struct_800683D4_Params* p = desc->unk8;
    Renderable::mRenderFlags |= 4;
    for (int i = 4; i >= 0; i--) {
        unk198[i] = 0;
    }
    unk134 = desc->unk8;
    fn_8006678C(desc);
    g_sim->thingsToDelete->addThing(this);
    if (0.0f < p->unk130) {
        Shadow* s = new Shadow;
        if (!p->unk610) {
            s->mTextureSize = 0x40;
            s->setup(this, p->unk610, 35.0f, p->unk130 * unk144, p->unk134);
            mShadow = (int)s;
            Renderable::mRenderFlags |= 0x20000000;
        }
    }
    fn_800684C4(desc->unk14, desc->unk20, (LevelCell*)desc->unk10);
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
    start();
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
        TaskManager* mgr = fn_80084FBC();
        if (unk134->unk1CC) {
            setManager(fn_80084FB4());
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
    setFlags(unk134->unk124);
    if (unk138) {
        unk138->fn_800F1F80(0.0f, g_identity);
    }
    fn_v21();
    if (strlen(unk134->unk220)) {
        EffectHandle fx;
        const char* name = unk134->unk220;
        CellList cells(getThingCell(this));
        fx.fn_800FE22C(name, &cells, 4, this, 0, Task::mManager, 8);
    }
}

Class_800683D4::~Class_800683D4()
{
    lbl_802CB554.erase(unk188);
    setZone(0);
    for (int i = 0; i < 5; i++) {
        fn_8006BBD4(0, i);
    }
    if (mShadow) {
        delete (Shadow*)mShadow;
    }
    if (unk13C) {
        delete unk13C;
    }
    if (unk138) {
        delete unk138;
    }
    if (unk268) {
        unk268->stop();
        unk268->releaseWhenDone();
        unk268 = 0;
    }
    for (int i = 0; i < 5; i++) {
        if (unk198[i]) {
            unk198[i]->stop();
            unk198[i]->releaseWhenDone();
            unk198[i] = 0;
        }
    }
    unk1AC = 0;
    if (unk194) {
        if (unk194->isLooped() || unk194->isPlaying()) {
            unk194->stop();
        }
        unk194->releaseWhenDone();
        unk194 = 0;
    }
    if (unk288) {
        delete unk288;
    }
    g_sim->thingsToDelete->removeThing(this);
}

void Class_800683D4::fn_v22(int a)
{
    lbl_803BEDE0->fn_800CDE4C(this);
    if (!(mFlags & 4)) {
        setFlags(mFlags | 4);
        if (unk17C.get() && !a) {
            unk17C->fn_v02(unk184);
        }
        unk17C = 0;
    }
    if (0 < lbl_803BFA40) {
        lbl_803BFA40--;
    }
    Thing::fn_80149D58();
}

void Class_800683D4::fn_80066E68()
{
    lbl_803BEDE0->fn_800CDE4C(this);
    if (!(mFlags & 4)) {
        setFlags(mFlags | 4);
        if (unk17C.get()) {
            unk17C->fn_v03(unk184);
        }
        unk17C = 0;
    }
    if (0 < lbl_803BFA40) {
        lbl_803BFA40--;
    }
    Thing::fn_80149D58();
}

void Class_800683D4::fn_80066F58()
{
    unk1BC.release();
    unk1C8.release();
    Struct_8006C170 d;
    d.unk0 = unk17C.get();
    d.unk4 = unk184;
    d.unk8 = unk134;
    d.unk10 = mZone;
    d.unk14 = mPosition;
    d.unk20 = unk148;
    d.unk34 = unk13C ? unk13C->fn_80006208() : 0;
    ((Class_80066F58_Spawner*)g_sim->unkFC)->fn_v00(&d);
    Thing::fn_80149D58();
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
        Class_800683D4_Owner* o = c->unk17C.get();
        if ((i == -1 || i == c->unk184) && o && strcmp(o->fn_v06(), owner) == 0) {
            return c;
        }
    }
    return 0;
}

static inline void fn_v21_inline(AABox& b, const Vec& e)  // grows it by e on each side
{
    b.mMin -= e;
    b.mMax += e;
}

void Class_800683D4::fn_v21()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 111 of 239 instructions differ
    // (ours has 6 fewer), starting before the call to AABox::makeEmpty.
    if (unk134->unkF0 && unk138) {
        AABox b;
        unk138->fn_800F3E54(unk144, b);
        if (!(b.mMin.mX > b.mMax.mX)) {
            Mat m;
            unk148.toMatrix(m);
            m.setTranslation(mPosition);
            scaleRows(m, unk144);
            b.fn_8017EBC0(m, b);
        } else {
            float r = getRadius();
            float h = r * unk134->unkF8;
            b.fn_8017EA60(mPosition);
            fn_v21_inline(b, Vec(r, r, h));
        }
        ((BoxTreeLeaf*)(ThingLeaf*)this)->setBounds(b);
        float g = unk134->unk104 - getRadius();
        if (0.0f < g) {
            fn_v21_inline(b, Vec(g, g, g));
        }
        unk164 = b;
    } else {
        Vec p = mPosition;
        float r = getRadius();
        Vec e(r, r, r * unk134->unkF8);
        ((BoxTreeLeaf*)(ThingLeaf*)this)->setBounds(AABox(p - e, p + e));
        Vec ge(unk134->unk104, unk134->unk104, unk134->unk104);
        unk164.mMin = p - ge;
        unk164.mMax = p + ge;
    }
    Renderable::mRenderFlags |= 0x10000;
}

static inline Vec fn_8014A8A4_inline(const Vec& v, float k)  // its height scaled
{
    return Vec(v.mX, v.mY, v.mZ * k);
}

static inline Vec fn_8014A8A4_inline2(const Vec& a, const Vec& b)  // the product of each component
{
    return Vec(a.mX * b.mX, a.mY * b.mY, a.mZ * b.mZ);
}

int Class_800683D4::testSweep(const void* s, void* h)
{
    // NON-MATCHING: the original fills `a` (at the frame base) through an address register
    // after its first field; ours folds every offset
    const Struct_80126684_Seg* seg = (const Struct_80126684_Seg*)s;
    Struct_80126684_Hit* hit = (Struct_80126684_Hit*)h;
    if (unk28C || (seg->unk18 & 0x2000) || !(seg->unk18 & 0x8010)) {
        return 0;
    }
    float r = getRadius();
    if (r == 0.0f) {
        return 0;
    }
    float k = (r + seg->unk8) / (r * unk134->unkF8 + *(const float*)seg->unkC);
    Vec a = fn_8014A8A4_inline(seg->unk1C, k);
    Vec b = fn_8014A8A4_inline(seg->unk28, k);
    Vec q = fn_8014A8A4_inline2(getCenter(), Vec(1.0f, 1.0f, k));
    if (!fn_80188E88(seg->unk8, r, a, b, q, q, (Contact*)hit)) {
        return 0;
    }
    hit->unk20 = SurfaceInfo(0x8011);
    hit->unk0.mZ *= 1.0f / k;
    hit->unk40.mZ *= 1.0f / k;
    hit->unkC.mZ *= k;
    float l = hit->unkC.lengthSquared();
    if (l != 0.0f) {
        hit->unkC *= fastRsqrt(l);
    }
    return 1;
}

static inline Vec fn_8014A8AC_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

int Class_800683D4::testBox(void* a, const Mat* m, unsigned long mask, void* out)
{
    // NON-MATCHING: an if/else is laid out the other way round; 64 of 247 instructions differ (ours
    // has 1 fewer), starting before the call to Class_800683D4::fn_8006ADEC.
    const AABox* box = (const AABox*)a;
    SweepHit* hit = (SweepHit*)out;
    if (unk134->unkF0) {
        if (unk138) {
            Mat t;
            fn_8006ADEC(t);
            if (unk138->fn_800F3BB4(t, unk144, box, m, out)) {
                hit->mSurface = HitSurface(0x8011);
                return 1;
            }
        }
    } else {
        Vec lc = fn_8014A8AC_inline(m[1], mPosition);
        float r = getRadius();
        Vec pt;
        if (!box->fn_8017E950(lc, r, &pt)) {
            if (unk134->unkF8 <= 1.0f) {
                return 0;
            }
            Vec off = Vec(m[1].mValues[2][0], m[1].mValues[2][1], m[1].mValues[2][2]) * ((unk134->unkF8 - 1.0f) * r);
            if (!box->fn_8017E950(lc + off, r, &pt) && !box->fn_8017E950(lc - off, r, &pt)) {
                return 0;
            }
        }
        Vec dir = ((box->mMin + box->mMax) * 0.5f - mPosition).normalized();
        hit->mPoint = fn_8014A8AC_inline(m[0], pt);
        hit->mNormal = dir;
        hit->mTime = 0.0f;
        hit->mDepth = 0.0f;
        hit->mSurface = HitSurface(0x8011);
        return 1;
    }
    return 0;
}

void Class_800683D4::getState(ThingState* out)
{
    Thing::getState(out);
    Vec h = unk138->fn_800F52B8(lbl_80065CA8_1);
    if (lbl_803BFC8C.getValue()) {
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
    Quat q = c->unk148.inverse();
    Vec r;
    q.rotate(v, r);
    return r;
}

Vec Class_800683D4::worldToLocal(const Vec& p) const
{
    Vec d = p - unk158;
    return fn_8014A8BC_inline(this, d) * (1.0f / unk144);
}

void Class_800683D4::fn_80067EC0(const SoundData* sound, int a)
{
    int i = 0;
    if (unk1AC != 4) {
        i = unk1AC + 1;
    }
    unk1AC = i;
    if (unk198[i]) {
        unk198[i]->stop();
        unk198[unk1AC]->releaseWhenDone();
    }
    unk198[unk1AC] = unk194;
    unk194 = 0;
    if (sound) {
        Thing* t =
            (Thing*)((Thing*)g_sim->cameraStack->top())->getTarget();
        int other = this != t;
        unsigned long f = 0;
        if (a) {
            f = 0x10;
        }
        if (other) {
            f |= 0x20;
        }
        unk194 = createSound(sound, f, 0);
        if (unk194) {
            if (other) {
                unk194->setFalloffStart(unk134->unk188);
                unk194->setFalloffEnd(unk134->unk18C);
                unk194->setPosition(mPosition);
            }
            unk194->play();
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
            float v = unk198[i]->getVolume() - lbl_803BFB0C;
            if (v <= 0.0f || !unk198[i]->isPlaying()) {
                unk198[i]->stop();
                unk198[i]->releaseWhenDone();
                unk198[i] = 0;
            } else {
                if (unk198[i]->is3D()) {
                    unk198[i]->setPosition(getCenter());
                    unk198[i]->setVelocity(getVelocity());
                }
                unk198[i]->setVolume(v);
            }
        }
    }
    if (unk194) {
        if (lbl_803BFE98.get() != 0.0f) {
            unk194->setPitch(-0.8f);
        }
        if (!unk194->isPlaying() && !unk194->isLooped()) {
            unk194->stop();
            unk194->releaseWhenDone();
            unk194 = 0;
        } else if (unk194->is3D()) {
            unk194->setPosition(getCenter());
            unk194->setVelocity(getVelocity());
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
    // NON-MATCHING: register allocation differs near the call to moveThing.
    Vec p(pos.mX, pos.mY, pos.mZ + unk134->unkFC * unk144);
    moveThing(this, pos);
    unk148 = rot;
    Vec o = fn_800683D4_inline();
    fn_800683D4_inline2(unk158, p - o);
    fn_v21();
}

void Class_800683D4::fn_800684C4(const Vec& pos, const Quat& rot, LevelCell* cell)
{
    // NON-MATCHING: register allocation differs near the call to placeThing.
    Vec p(pos.mX, pos.mY, pos.mZ + unk134->unkFC * unk144);
    placeThing(this, pos, cell);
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
    PSMTX44Identity(m.mValues);
    CellList cells(getThingCell(this));
    unk1C8.fn_800FE22C(fx, &cells, 1, this, &m, fn_80084FBC(), 7);
}

int Class_800683D4::fn_80068834(float r, const Vec& p, const void* msg, int a)
{
    BoxTreeLeafVector found(0);
    int n = fn_8014949C((BoxTree*)g_sim->things, p, r, found);
    for (int i = 0; i < n; i++) {
        Thing* o = (Thing*)(ThingLeaf*)found[i];
        if (!a) {
            o->handleMessage(msg);
        } else if (o->asCritter()) {
            o->handleMessage(msg);
        }
    }
    return n != 0;
}

static inline float fn_80068980_inline(const Vec& a, const Vec& b)  // the squared distance
{
    float x = a.mX - b.mX;
    float y = a.mY - b.mY;
    float z = a.mZ - b.mZ;
    return (y * y) + (x * x) + z * z;
}

void Class_800683D4::fn_80068980()
{
    // NON-MATCHING: 20 of 136 instructions differ, starting before the call to getHeading.
    float a = 1.0f;
    Vec c = ((Thing*)g_sim->cameraStack->top())->getCenter();
    Vec p = ((Thing*)g_sim->playerCritter)->getCenter();
    Vec m = getCenter();
    float l = (m - c).lengthSquared();
    if (l < fn_80068980_inline(p, c)) {
        float h0 = getHeading(p - c);
        float h1 = getHeading(m - c);
        float t = wrapValue(h1 - h0, -3.1415927f, 3.1415927f);
        float ang = fabs(t);
        float fov = ((Class_80068980_Camera*)g_sim->cameraStack->top())->fn_v21();
        a = ang * fov * 0.017453292f * 0.5f + 0.5f;
    }
    if (1.0f > a) {
        unk138->unk1B0 |= 0x40000000;
    } else {
        unk138->unk1B0 &= ~0x40000000;
    }
    unk224 = a;
}

void Class_800683D4::update()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 52 of 291 instructions differ (ours has 1 more), starting before the call to
    // Class_800683D4::fn_80068070.
    if (!unk260 && unk134->unk1C8) {
        fn_80068980();
    }
    if (lbl_803BFEAC.getValue() && unk288) {
        unk288->fn_80087B0C(-1);
    }
    switch (getPriority()) {
    case 6:
    default: {
        if (unk22C < 99999999) {
            fn_80069340();
        }
        if (unk268) {
            unk268->setPosition(getCenter());
            unk268->setVelocity(getVelocity());
        } else if (unk134->unk614) {
            unk268 = createSound(unk134->unk614, 0x30, 0);
            float d = unk134->unk190;
            if (5.0f < d) {
                d = 5.0f;
            }
            unk268->setFalloffStart(d);
            unk268->setFalloffEnd(unk134->unk190);
            unk268->setPosition(getCenter());
            unk268->setVelocity(getVelocity());
            unk268->setFadeInTime(0.5f);
            unk268->setFadeOutTime(0.5f);
            unk268->play();
        }
        fn_80068070();
        Vec c = ((Thing*)g_sim->cameraStack->top())->getCenter();
        Vec m = getCenter();
        float r = unk134->unk10C;
        if (r == 0.0f || ((c.mX - m.mX) * (c.mX - m.mX)) + ((c.mZ - m.mZ) * (c.mZ - m.mZ)) +
                                  (c.mY - m.mY) * (c.mY - m.mY) <
                              r * r) {
            unk210 = 0.0f;
        } else {
            unk210 += 1.0f / 60.0f;
            if (2.0f <= unk210 && unk1C8.isEmpty() && unk13C && unk13C->fn_8006A808()) {
                fn_80066F58();
                return;
            }
        }
        mPriority = 8;
        fn_80065CA8_inline(this, 0);
        break;
    }
    case 8:
        if (unk138) {
            unk138->fn_800F1F80(0.0f, g_identity);
            unk138->fn_800F2A58();
            if (unk134->unkF0) {
                fn_v21();
            }
        }
        mPriority = 6;
        fn_80065CA8_inline(this, 1);
        break;
    }
}

void Class_800683D4::getBone(int bone, BoneInfo* out)
{
    // NON-MATCHING: 33 of 112 instructions differ (ours has 1 fewer), starting before the call to
    // Class_800F0F28::fn_800F40F0.
    switch (bone) {
    default:
        unk138->fn_800F40F0(bone, out);
        break;
    case 0x10001: {
        Vec d;
        Vec* p = new (&out->mPosition) Vec;
        if (p) *p = unk1F0;
        d = unk1FC;
        out->mRotation = rotationFromDirection(d, 0.0f);
        out->mScale.set(1.0f, 1.0f, 1.0f);
        out->mValid = 1;
        out->mHasMatrix = 0;
        break;
    }
    case 0x10002:
        out->mPosition = unk138->fn_800F52B8(lbl_80065CA8_0);
        out->mPosition.mZ += unk20C;
        out->mRotation = Quat(0.0f, 0.0f, 0.0f, 1.0f);
        out->mScale.set(1.0f, 1.0f, 1.0f);
        out->mValid = 1;
        out->mHasMatrix = 0;
        break;
    case 0:
        out->mValid = 0;
        out->mHasMatrix = 0;
        break;
    }
}

void Class_800683D4::attachRenderable(Renderable* r)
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
            MaterialDef* sh = (MaterialDef*)unk138->fn_800F5468(i);
            if (!sh) {
                return;
            }
            static MaterialDef lbl_802CB30C;
            lbl_802CB30C.mMoves = 1;
            lbl_802CB30C.mType = 3;
            lbl_802CB30C.mColors.mSecond = Vec(g_whiteF.mX, g_whiteF.mY, g_whiteF.mZ);
            lbl_802CB30C.mColors.mFirst = lbl_802CB30C.mColors.unk18 = lbl_802CB30C.mColors.mThird = Vec(g_blackF);
            lbl_802CB30C.mColors.unk30 = 0.0f;
            lbl_802CB30C.mColors.mSecond.mX = 1.0f;
            lbl_802CB30C.mColors.mSecond.mY = 1.0f;
            lbl_802CB30C.mColors.mSecond.mZ = 1.0f;
            lbl_802CB30C.mFlags = 0;
            lbl_802CB30C.mAlpha = 1.0f;
            lbl_802CB30C.unk44 = 0;
            lbl_802CB30C.unk48 = 0.5f;
            lbl_802CB30C.mOpaqueMode = 0;
            lbl_802CB30C.mBlendMode = 500;
            lbl_802CB30C.mLayerCount = 2;
            lbl_802CB30C.mLayers[0] = sh->mLayers[0];
            lbl_802CB30C.mLayers[0].mCoordMode = 0;
            lbl_802CB30C.mLayers[0].mFrame = 0.0f;
            (*(lbl_802CB30C.mLayers + 0)).mFrameSpeed = 30.0f;
            lbl_802CB30C.mLayers[0].mByName = 0;
            lbl_802CB30C.mLayers[0].mTexture = sh->mLayers[0].mTexture;
            lbl_802CB30C.mLayers[1].resetTransform();
            (*(lbl_802CB30C.mLayers + 1)).mCoordMode = 0;
            lbl_802CB30C.mLayers[1].mFrame = 0.0f;
            lbl_802CB30C.mLayers[1].mFrameSpeed = 30.0f;
            lbl_802CB30C.mLayers[1].mByName = 1;
            lbl_802CB30C.mLayers[1].mTexture = RelativePtr("fx_textures/flash_0000.tif");
            MaterialDef* n = new MaterialDef(lbl_802CB30C);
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
    if (unk1D4.isEmpty() && unk134 && strlen(unk134->unk224)) {
        const char* name = unk134->unk224;
        CellList cells(getThingCell(this));
        unk1D4.fn_800FE22C(name, &cells, 0, this, 0, Task::mManager, 8);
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

void Class_8006BB78::fn_8006A804(ThingState* s)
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

Thing* Class_8006BB78::fn_80006208()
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

const AABox* Class_800683D4::fn_v19()
{
    return &unk164;
}

Struct_800683D4_Params* Class_800683D4::fn_8006A850()
{
    return unk134;
}

Quat Class_800683D4::getRotation() const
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

Vec Class_800683D4::getVelocity() const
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

int Class_800683D4::getTarget()
{
    return (int)unk280.get();
}

void Class_800683D4::fn_8006A90C(Thing* o)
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

RefList* Class_800683D4::fn_8006AAF0()
{
    return unk17C.mList;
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

int Class_800683D4::asCritter()
{
    // An empty function
}

int Class_800683D4::isReflection()
{
    return 1;
}

void Class_800683D4::fn_v02(CellList& out)
{
    CellId id = getThingCell(this);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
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
    unk138 = new Class_800F0F28(model, Task::mManager);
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
    unk148.toMatrix(m);
    const Vec& p = unk158;
    m.mValues[3][0] = p.mX;
    m.mValues[3][1] = p.mY;
    m.mValues[3][2] = p.mZ;
}

void Class_800683D4::fn_8006ADEC(Mat& m)
{
    unk148.toMatrix(m);
    const Vec& p = unk158;
    m.mValues[3][0] = p.mX;
    m.mValues[3][1] = p.mY;
    m.mValues[3][2] = p.mZ;
    scaleRows(m, unk144);
}

// Out of its frame, without the position
static inline Vec fn_8014A8DC_inline(const Class_800683D4* c, const Vec& p)
{
    Vec a = p * c->unk144;
    Vec r;
    c->unk148.rotate(a, r);
    return r;
}

Vec Class_800683D4::localToWorld(const Vec& p) const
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
    fn_80067EC0((const SoundData*)sound, mode >> 1 & 1);
}

// The position of a bone of its model
static inline Vec fn_8006B0C8_inline(Class_800F0F28* m, const char* bone, int s, float time)
{
    return m->fn_800F0F28(time, bone, s);
}

void Class_800683D4::fn_8006B0C8(const Vec& p, const char* bone, const Vec& to, const Quat& rot,
                                 LevelCell* cell)
{
    // NON-MATCHING: the original has `mr r3, r29` where ours has `addi r3, r1, 0x18` near the call
    // to Class_800F0F28::fn_800F0F28.
    placeThing(this, p, cell);
    unk148 = rot;
    Vec o;
    if (bone && unk138 && unk190) {
        o = fn_8006B0C8_inline(unk138, bone, unk190, unk138->fn_800F4F54());
        unk148.rotate(o, o);
    } else {
        o.set(0.0f, 0.0f, 0.0f);
    }
    unk158 = to - o;
    fn_v21();
}

void Class_800683D4::fn_8006B21C(float t, const Vec& a, const char* bone, const Vec& c, const Quat& rot)
{
    // NON-MATCHING: the original has `mr r3, r29` where ours has `addi r3, r1, 0x18` near the call
    // to Class_800F0F28::fn_800F0F28.
    moveThing(this, a);
    unk148 = rot;
    Vec o;
    if (bone && unk138 && unk190) {
        o = fn_8006B0C8_inline(unk138, bone, unk190, unk138->fn_800F4F54() + t * unk138->fn_800F4EC4());
        unk148.rotate(o, o);
    } else {
        o.set(0.0f, 0.0f, 0.0f);
    }
    unk158 = c - o;
    fn_v21();
}

void Class_800683D4::fn_8006B390(const Vec& d)
{
    unk158 += d;
    const Vec& q = mPosition;
    moveThing(this, q + d);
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
    if (this != g_sim->playerCritter || !lbl_803BE56C) {
        unk22C = a;
        float k = 1.0f;
        if (this == g_sim->playerCritter) {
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
    if (this != g_sim->playerCritter ||
        (k = g_pMissionTracker->fn_80093A94_inline(), !lbl_803BE56C)) {
        unk22C -= a;
        if (unk22C < 1) {
            unk22C = 0;
        }
        if (this == g_sim->playerCritter) {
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
    if (this == g_sim->playerCritter) {
        k = g_pMissionTracker->fn_80093A94_inline();
    }
    unk22C = (int)((float)unk134->unk198 * k);
}

float Class_800683D4::fn_8006B6E8(float a)
{
    float k = 1.0f;
    if (this == g_sim->playerCritter) {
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
    if (this == g_sim->playerCritter) {
        k = g_pMissionTracker->fn_80093A94_inline2();
    }
    unk230 = (float)unk134->unk1BC * k;
}

float Class_800683D4::fn_8006B7F0()
{
    float k = 1.0f;
    if (this == g_sim->playerCritter) {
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

void Class_800683D4::handleMessage(const void* e)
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
    unk1C8.stop(1);
}

void Class_800683D4::fn_8006B98C()
{
    if (unk138) {
        unk138->fn_800F1F80(0.0f, g_identity);
        unk138->fn_800F2A58();
        if (unk134->unkF0) {
            fn_v21();
        }
    }
}

int Class_800683D4::findBone(const char* name)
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

void Class_800683D4::getMatrix(Mat& m)
{
    unk148.toMatrix(m);
    const Vec& p = unk158;
    m.mValues[3][0] = p.mX;
    m.mValues[3][1] = p.mY;
    m.mValues[3][2] = p.mZ;
    scaleRows(m, unk144);
}

void Class_800683D4::detachRenderable(Renderable* r)
{
    std::vector<Renderable*>::iterator it = std::find(unk1E0.begin(), unk1E0.end(), r);
    if (it != unk1E0.end()) {
        unk1E0.erase(it);
    }
}

float Class_800683D4::getRadius()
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
    EffectHandle* fx = &unk1D4;
    if (!fx->isEmpty()) {
        fx->stop(0);
        fx->release();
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
