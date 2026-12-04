#line 2 "c:/ad/jack/src/jackmain/pignodes.cpp"
// The critter generator node ("critterGenerator"): makes characters or pickups at its points, up
// to so many alive and so many in all, at an interval; counts them per point, saves the counts,
// and can drive a path set or a path instead. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <vector>
#include <stdio.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/unk_8009FC00.h"
#include "elem/twig/restype.h"
class SettingHandle;
extern SettingHandle lbl_803BFE14;  // declared before its class is complete: absolute addressing
#include "elem/unk_80183234.h"
#include "jackmain/vecops.h"
#include "jackmain/game.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/missiontracker.h"
#include "jackmain/pickup.h"
#include "jackmain/spawnManager.h"
#include <hash_map>
#include "game/unk_800EB5EC.h"
#include "game/unk_800ECB38.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

typedef Node* (*NodeCreateFunc)(const NodeDef* def, NodeAllocator* alloc);
void registerNodeType(const char* name, NodeCreateFunc create);  // registers a node type
void registerNodeTypes();  // registers the engine's node types
CellList fn_80107BB0(Node* n);  // a node's cells
void* fn_80143410(Sim* sim, const CellId* cell);  // a cell's zone
float randomFloat(float lo, float hi);  // random in [lo, hi)
extern std::hash_map<int, Class_800683D4*> lbl_802CB554;  // the characters (jackmain/unk_80065CA8.cpp)
extern float lbl_803BE730;  // the distance to the farthest character (jackmain/game.cpp)

// What makes characters (the owner a character's spawn description points to; also
// Class_800683D4_Owner in jackmain/unk_80065CA8.h and Class_8009B8BC_Owner in jackmain/pickup.h)
class Class_800FCE04 : public RefList {
public:
    Class_800FCE04() {}
    virtual ~Class_800FCE04() { detachAll(); }
    virtual Vec fn_v01(int i) = 0;  // its i-th point
    virtual void fn_v02(int i) = 0;  // its character i was removed
    virtual void fn_800FCE6C(int i);  // its character i is gone for good
    virtual void fn_800FCE70(int i, Vec& p, Mat& m);  // where character i is made again
    virtual int fn_800FCEE4();  // it makes them again
    virtual const char* fn_800FCEEC();  // its name
};



// The generator's points: a count and a self-relative offset
struct Struct_8009E0B0_Points {
    int nPoints;
    int unk4;  // the points
    const Vec& fn_8009E0B0_inline3(int i) const { return ((const Vec*)((const char*)&unk4 + unk4))[i]; }
};

// The node type's data (self-relative offsets)
struct Struct_8009E0B0_Def {
    char unk0[0x28];
    int unk28;  // what it makes
    int unk2C;  // its spot's name
    Struct_8009E0B0_Points unk30;
    const char* fn_8009E0B0_inline() const { return (const char*)&unk28 + unk28; }
    const char* fn_8009E0B0_inline2() const { return (const char*)&unk2C + unk2C; }
};

// The generator. Attributes: 4 effects, 6 made in all, 7 alive, 8 killed, 9 most in all, 10 most
// alive (negative: per point), 11 health, 12 interval, 13 on.
class Class_8009FC28 : public LocatorNode, public Task, public Class_800FCE04, public Class_800ECB38 {
public:
    Class_8009FC28();
    ~Class_8009FC28();
    virtual int init(NodeInitContext* ctx);
    virtual void saveState(std::vector<char>& out);
    virtual int loadState(ReadCursor& in);
    virtual void updateNode(unsigned long flags);
    virtual void fn_8009FF18(FILE* f);  // saves the counts
    virtual void fn_8009FDD0(FILE* f);  // loads them
    virtual void update();
    virtual Vec fn_v01(int i);
    virtual void fn_v02(int i);
    virtual void fn_800FCE6C(int index);
    virtual void fn_800FCE70(int i, Vec& p, Mat& m);
    virtual int fn_800FCEE4();
    virtual const char* fn_800FCEEC();
    virtual int fn_800A0164();
    virtual Struct_8009F438 fn_8009F438(int i);
    Vec fn_8009FE8C(int i);  // its i-th point
    void fn_8009E330(int i, int* made);  // makes one at point i
    int fn_8009E9B0();  // makes one at the next point

    Struct_800683D4_Params* unk48;  // the species it makes
    const char* unk4C;  // or the pickup kind
    unsigned long unk50;  // when it makes the next one
    Class_800EC8B4** unk54;  // its points' AI cookies
    int* unk58;  // how many each point has made
    int nPoints;
    int unk60;  // the next point
    int unk64;  // makes one right away
    Class_8009B8BC* unk68;  // the last pickup
};

// The node registry's allocation and create functions (as in elem/mud/unk_801055C0.cpp)
template <class T>
Node* fn_8009FA24(NodeAllocator* alloc)
{
    void* p = alloc->fn_v01(sizeof(T));
    if (p) {
        return new (p) T;
    }
    return 0;
}

template <class T>
Node* fn_800A02F4(const NodeDef* def, NodeAllocator* alloc)
{
    return fn_8009FA24<T>(alloc);
}

// The node type's data. Not a member: the class's vtable is emitted here, which would emit it.
static inline const Struct_8009E0B0_Def* fn_8009FC28_inline(const Class_8009FC28* n)
{
    return (const Struct_8009E0B0_Def*)n->mDef;
}

static inline Vec fn_8009F438_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

Class_8009FC28::Class_8009FC28() : unk64(1), unk68(0), unk48(0), unk4C(0), unk50(0), unk54(0), unk58(0), nPoints(0), unk60(0)
{
    
}

Class_8009FC28::~Class_8009FC28()
{
    if (unk54) {
        Set_800EC88C* paths = (Set_800EC88C*)g_sim->unk100;
        for (int i = 0; i < nPoints; i++) {
            fn_800EB670(paths, unk54[i]);
        }
        delete[] unk54;
    }
    delete[] unk58;
}

void Class_8009FC28::fn_8009FDD0(FILE* f)
{
    fread(&nPoints, 4, 1, f);
    unk58 = new int[nPoints];
    if (unk58) {
        fread(unk58, 4, nPoints, f);
    } else {
        for (int i = 0; i < nPoints; i++) {
            int skip;
            fread(&skip, 4, 1, f);
        }
    }
    fread(&unk60, 4, 1, f);
}

Vec Class_8009FC28::fn_8009FE8C(int i)
{
    const Struct_8009E0B0_Def* def = fn_8009FC28_inline(this);
    Vec p = fn_8009F438_inline(getFollowedMatrix(), def->unk30.fn_8009E0B0_inline3(i));
    return p;
}

SettingHandle lbl_803BFE14("no critters [on load]", 0, 0, 2, 0);

int Class_8009FC28::init(NodeInitContext* ctx)
{
    // NON-MATCHING: 20 of 160 instructions differ (ours has 4 fewer), starting before the call to
    // FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const Struct_8009E0B0_Def* def = fn_8009FC28_inline(this);
    if (!nPoints) {
        nPoints = def->unk30.nPoints;
    } else {
        int n = nPoints;
        if (n > def->unk30.nPoints) {
            n = def->unk30.nPoints;
        }
        nPoints = n;
        if (!unk58) {
            return 0;
        }
    }
    ELEM_ASSERT_MSG(119, nPoints > 0, "CritterGenerator node with <= 0 gen points");
    if (!unk58) {
        unk58 = new int[nPoints];
        if (!unk58) {
            return 0;
        }
        for (int i = 0; i < nPoints; i++) {
            unk58[i] = 0;
        }
    }
    const char* name = def->fn_8009E0B0_inline();
    if (fn_800EC848(name)) {
        unk54 = new Class_800EC8B4*[nPoints];
        if (!unk54) {
            return 0;
        }
        Set_800EC88C* paths = (Set_800EC88C*)g_sim->unk100;
        for (int i = 0; i < nPoints; i++) {
            unk54[i] = fn_800EC8B4(paths, def->fn_8009E0B0_inline(), i);
        }
    } else if (!strncmp(name, "path:", 5)) {
        fn_800ECB38(name + 5);
    } else {
        unk48 = fn_8006C2DC(name);
        if (!unk48) {
            unk4C = fn_8009B7AC(name);
            if (!unk4C) {
                return 1;
            }
        }
        setManager(g_sim->scheduler);
        for (int i = 0; i < nPoints; i++) {
            for (int k = 0; k < unk58[i]; k++) {
                fn_8009E330(i, 0);
            }
        }
    }
    return 1;
}

void Class_8009FC28::fn_8009E330(int i, int* made)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 77 of 416 instructions differ (ours has 5 fewer), starting before the call
    // to Node::getAttributeIndex.
    Sim* sim = g_sim;
    const Struct_8009E0B0_Def* def = fn_8009FC28_inline(this);
    int effects = Node::mAttributes[4] != 0.0f;
    float health = Node::mAttributes[11];
    int force = 0;
    int a = getAttributeIndex("forceSpawn");
    if (a != -1) {
        force = Node::mAttributes[a] != 0.0f;
    }
    a = getAttributeIndex("unspawn");
    if (a != -1 && Node::mAttributes[a] != 0.0f) {
        *made = 0;
        return;
    }
    if (unk48) {
        Struct_8006C170 d;
        d.unk8 = unk48;
        d.unk38 = !effects;
        d.unk0 = static_cast<Class_800FCE04*>(this);
        d.unk4 = i;
        d.unkC = def->fn_8009E0B0_inline2();
        d.unk44 = force;
        d.unk14 = fn_8009FE8C(i);
        d.unk14 -= Vec(0.0f, 0.0f, unk48->unkFC * unk48->unk100);
        float x = randomFloat(-0.01f, 0.01f);
        float y = randomFloat(-0.01f, 0.01f);
        float z = randomFloat(0.0f, 0.01f);
        d.unk14 += Vec(x, y, z);
        if (nPoints >= 2) {
            d.unk20 = rotationFromAngles(randomFloat(0.0f, 6.2831855f), 0.0f, 0.0f);
        } else {
            d.unk20.setFromScaledMatrix(getFollowedMatrix());
        }
        float l = d.unk20.lengthSquared();
        float s = fastRsqrt(l);
        if (d.unk20.mW < 0.0f) {
            s = -s;
        }
        d.unk20.set(d.unk20.mX * s, d.unk20.mY * s, d.unk20.mZ * s, d.unk20.mW * s);
        {
            CellList cells = fn_80107BB0(this);
            CellId cell;
            if (cells.mData == cells.mEnd) {
                cell = g_noCell;
            } else {
                cell = cells.mData[0];
            }
            d.unk10 = fn_80143410(sim, &cell);
        }
        a = getAttributeIndex("spawnEffect_off");
        if (a == -1) {
            d.unk40 = 1;
        } else {
            d.unk40 = Node::mAttributes[a] == 0.0f;
        }
        if (force) {
            Class_800683D4* c = d.fn_8006C204(made);
            if (health == 0.0f) {
                c->unk220 = 100.0f;
            } else {
                c->unk220 = fabsf(health);
            }
        } else {
            lbl_803BEDE0->fn_800CD9F8(&d);
            *made = 1;
        }
    } else {
        const char* kind = unk4C;
        int r = 0;
        if (kind) {
            if (!strcmp(kind, "checkpoint") && g_pMissionTracker->unk4CF0 > 1) {
                *made = 1;
                return;
            }
            const char* spot = def->fn_8009E0B0_inline2();
            int a = strlen(spot);
            int b = strlen(lbl_802D06FC.unk10);
            if (!a || !b || (r = strcmp(spot, lbl_802D06FC.unk10)) != 0) {
                Struct_8009DE14 d;
                d.unkC = unk4C;
                d.unk0 = (Class_8009B8BC_Owner*)static_cast<RefList*>(static_cast<Class_800FCE04*>(this));
                d.unk4 = i;
                d.unk10 = (int)spot;
                d.unk1C = fn_8009FE8C(i);
                d.unk28.setFromScaledMatrix(getFollowedMatrix());
                d.unk8 = 1;
                {
                    CellList cells = fn_80107BB0(this);
                    CellId cell;
                    if (cells.mData == cells.mEnd) {
                        cell = g_noCell;
                    } else {
                        cell = cells.mData[0];
                    }
                    d.unk18 = cell.mIndex;
                }
                CellId id;
                id.set((unsigned short)d.unk18);
                d.unk14 = (int)fn_80143410(sim, &id);
                unk68 = new Class_8009B8BC(d, made);
                return;
            }
        }
        *made = r;
    }
}

int Class_8009FC28::fn_8009E9B0()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 96 of 161 instructions differ
    // (ours has 9 more), starting before the call to Class_8009FC28::fn_8009E330.
    int made;
    fn_8009E330(unk60, &made);
    if (made) {
        unk58[unk60] += made;
        unk60 = (unk60 + 1) % nPoints;
        float total = Node::mAttributes[6];
        setAttribute(7, (float)((int)Node::mAttributes[7] + made));
        setAttribute(6, (float)(total + made));
        lbl_803BE730 = 0.0f;
        Thing* player = (Thing*)g_sim->playerThing;
        std::hash_map<int, Class_800683D4*>::iterator it;
        for (it = lbl_802CB554.begin(); it != lbl_802CB554.end();
             it++) {
            float d = fastSqrt(((*it).second->mPosition - player->mPosition).lengthSquared());
            if (d > lbl_803BE730) {
                lbl_803BE730 = d;
            }
        }
    }
    return made;
}

void Class_8009FC28::fn_800FCE6C(int index)
{
    int alive = (int)Node::mAttributes[7];
    int total = (int)Node::mAttributes[6];
    if (alive > 0) {
        setAttribute(7, (float)(alive - 1));
    }
    if (total > 0) {
        setAttribute(6, (float)(total - 1));
    }
    ELEM_ASSERT(461, index<nPoints);
    ELEM_ASSERT(462, index>=0);
    unk58[index]--;
    int n = unk58[index];
    int z = 0;
    if (z < n) {
        z = n;
    }
    unk58[index] = z;
}

void Class_8009FC28::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; 79 of 340 instructions differ (ours
    // has 3 fewer), starting before the call to transformPoint.
    if (unk54) {
        if (!(flags & 0x40000000)) {
            return;
        }
        const Struct_8009E0B0_Def* def = fn_8009FC28_inline(this);
        const Mat& m = getFollowedMatrix();
        for (int i = 0; i < nPoints; i++) {
            Class_800EC8B4* path = unk54[i];
            Vec p;
            transformPoint(m, def->unk30.fn_8009E0B0_inline3(i), p);
            fn_800EC7F0(path, p);
        }
        return;
    }
    if (flags == 0x40000000) {
        return;
    }
    int a = getAttributeIndex("unspawn");
    if (a != -1 && Node::mAttributes[a] != 0.0f) {
        std::hash_map<int, Class_800683D4*>::iterator it;
        for (it = lbl_802CB554.begin(); it != lbl_802CB554.end();
             it++) {
            if ((Class_800FCE04*)(*it).second->unk17C.operator->() == static_cast<Class_800FCE04*>(this)) {
                (*it).second->fn_80066E68();
                return;
            }
        }
    }
    if (Node::mAttributes[13] == 0.0f) {
        return;
    }
    if (lbl_803BFE14.getValue()) {
        return;
    }
    float most = Node::mAttributes[10];
    float all = Node::mAttributes[9];
    if (most < 0.0f) {
        most *= (float)-nPoints;
    }
    if (all < 0.0f) {
        all *= (float)-nPoints;
    }
    int mostAlive = (int)floor(most);
    int mostInAll = (int)floor(all);
    int alive = (int)Node::mAttributes[7];
    int total = (int)Node::mAttributes[6];
    unsigned int n = 100;
    if (mostAlive) {
        n = mostAlive - alive;
    }
    int m = 100;
    if (mostInAll) {
        m = mostInAll - total;
    }
    if (n > m) {
        n = m;
    }
    if (n > 0) {
        if (Node::mAttributes[12] == 0.0f) {
            for (; n; n--) {
                int k = fn_8009E9B0();
                alive += k;
                total += k;
            }
        } else if (!unk50) {
            unk50 = Task::mManager->mFrame + (int)(Node::mAttributes[12] * 60.0f);
        } else {
            int k;
            if (((unsigned long)Task::mManager->mFrame) > unk50) {
                k = fn_8009E9B0();
                unk50 = 0;
            } else {
                if (!unk64) {
                    goto check;
                }
                k = fn_8009E9B0();
                unk64 = 0;
                unk50 = 0;
            }
            alive += k;
            total += k;
        }
    }
check:
    if (!(mostAlive && alive >= mostAlive) && !(mostInAll && total >= mostInAll)) {
        unsigned long delay = unk64 ? 0 : unk50 - Task::mManager->mFrame;
        if ((int)delay >= 2) {
            scheduleInline(this, delay);
        } else {
            markDirty(0x80000000);
        }
    } else {
        unk64 = 0;
    }
}

void Class_8009FC28::fn_800FCE70(int i, Vec& p, Mat& m)
{
    p = fn_8009FE8C(i);
    m = getFollowedMatrix();
    p -= Vec(0.0f, 0.0f, unk48->unkFC * unk48->unk100);
}

Struct_8009F438 Class_8009FC28::fn_8009F438(int i)
{
    // NON-MATCHING: the original builds the result in a temporary at 0x8 and copies it out after
    // the cell list's destruction; ours constructs it in the return slot
    unsigned int n = nPoints;
    int k;
    if (i < 0) {
        int j = i + 1;
        unsigned int u = n - j;
        unsigned int m = u % n + 1;
        k = n - m;
    } else {
        k = (unsigned int)i % n;
    }
    Vec p = fn_8009FE8C(k);
    CellList cells = fn_80107BB0(this);
    CellId cell;
    if (cells.mData == cells.mEnd) {
        cell = g_noCell;
    } else {
        cell = cells.mData[0];
    }
    return Struct_8009F438(p, cell.mIndex);
}

void Class_8009FC28::saveState(std::vector<char>& out)
{
    // NON-MATCHING: register allocation differs near the call to Node::setAttribute.
    int all = 0;
    for (int i = 0; i < nPoints; i++) {
        int n = unk58[i];
        unk58[i] = 0;
        all += n;
    }
    int used = (int)Node::mAttributes[7] - all;
    int total = (int)Node::mAttributes[6] - all;
    setAttribute(7, (float)used);
    setAttribute(6, (float)total);
    int v = total;
    out.insert(out.end(), (char*)&v, (char*)(&v + 1));
}

void Class_8009FC28::fn_8009FF18(FILE* f)
{
    fwrite(&nPoints, 4, 1, f);
    fwrite(unk58, 4, nPoints, f);
    fwrite(&unk60, 4, 1, f);
}

void Class_8009FC28::fn_v02(int i)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 45 of 63 instructions differ
    // (ours has 8 fewer), starting before the call to Node::setAttribute.
    float killed = Node::mAttributes[8];
    setAttribute(7, (float)((int)Node::mAttributes[7] - 1));
    setAttribute(8, (float)(killed + 1));
    unk58[i]--;
    int n = unk58[i];
    int z = 0;
    if (n > 0) {
        z = n;
    }
    unk58[i] = z;
    if (unk68) {
        unk68 = 0;
    }
}

void Class_8009FC28::update()
{
    markDirty(0x80000000);
}

Vec Class_8009FC28::fn_v01(int i)
{
    return fn_8009FE8C(i);
}

int Class_8009FC28::fn_800FCEE4()
{
    return Node::mAttributes[4] != 0.0f;
}

int Class_8009FC28::fn_800A0164()
{
    return nPoints;
}

// Reads up to size bytes (the node graph's copy, elem/mud/nodegraph.cpp)
static inline void fn_8010EB24_read(ReadCursor& in, void* dst, unsigned long size)
{
    unsigned long n = size;
    if (n > (unsigned long)(in.mEnd - in.mPos)) {
        n = in.mEnd - in.mPos;
    }
    char* d = (char*)dst;
    const char* e = in.mPos + n;
    while (in.mPos < e) {
        *d++ = *in.mPos++;
    }
}

int Class_8009FC28::loadState(ReadCursor& in)
{
    int n = 0;
    fn_8010EB24_read(in, &n, sizeof(n));
    setAttribute(6, (float)n);
    return 1;
}

const char* Class_8009FC28::fn_800FCEEC()
{
    return getName();
}

void fn_800A0234()  // registers the node type
{
    registerNodeTypes();
    registerNodeType("critterGenerator", fn_800A02F4<Class_8009FC28>);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA78 = 0;
int lbl_803BEA7C = 0;
int lbl_803BEA80 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
