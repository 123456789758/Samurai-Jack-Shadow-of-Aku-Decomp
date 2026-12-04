#line 2 "c:/ad/jack/src/jackmain/pignodes.cpp"
// The critter generator node ("critterGenerator"): makes characters or pickups at its points, up
// to so many alive and so many in all, at an interval; counts them per point, saves the counts,
// and can drive a path set or a path instead. CritterGenerator is real (an assert's message);
// the other names are made up, and the unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <stdio.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/angles.h"
#include "elem/mud/locator.h"
#include "elem/twig/restype.h"
class SettingHandle;
extern SettingHandle g_noCrittersOnLoad;  // declared before its class is complete: absolute addressing
#include "elem/settings.h"
#include "jackmain/vecops.h"
#include "jackmain/game.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/missiontracker.h"
#include "jackmain/pickup.h"
#include "jackmain/spawnManager.h"
#include <hash_map>
#include "game/aicookie.h"
#include "game/path.h"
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
void registerNodeType(const char* name, NodeCreateFunc create);
void registerNodeTypes();  // registers the engine's node types
CellList fn_80107BB0(Node* n);  // a node's cells
void* fn_80143410(Sim* sim, const CellId* cell);  // a cell's zone
float randomFloat(float lo, float hi);  // random in [lo, hi)
extern std::hash_map<int, Critter*> g_critters;  // the characters (jackmain/critter.cpp)
extern float g_farthestCritterDistance;  // the distance to the farthest character (jackmain/game.cpp)

// What makes characters (the owner a character's spawn description points to; also
// CritterOwner in jackmain/critter.h and PickupOwner in jackmain/pickup.h)
class GeneratorOwner : public RefList {
public:
    GeneratorOwner() {}
    virtual ~GeneratorOwner() { detachAll(); }
    virtual Vec fn_v01(int i) = 0;  // its i-th point
    virtual void fn_v02(int i) = 0;  // its character i was removed
    virtual void fn_800FCE6C(int i);  // its character i is gone for good
    virtual void fn_800FCE70(int i, Vec& p, Mat& m);  // where character i is made again
    virtual int fn_800FCEE4();  // it makes them again
    virtual const char* fn_800FCEEC();  // its name
};



// The generator's points: a count and a self-relative offset
struct GeneratorPoints {
    /* 0x00 */ int nPoints;
    /* 0x04 */ int mPoints;
    const Vec& fn_8009E0B0_inline3(int i) const { return ((const Vec*)((const char*)&mPoints + mPoints))[i]; }
};

// The node type's data (self-relative offsets)
struct GeneratorDef {
    /* 0x00 */ char unk0[0x28];
    /* 0x28 */ int mMakes;  // what it makes
    /* 0x2C */ int mSpotName;
    /* 0x30 */ GeneratorPoints unk30;
    const char* fn_8009E0B0_inline() const { return (const char*)&mMakes + mMakes; }
    const char* fn_8009E0B0_inline2() const { return (const char*)&mSpotName + mSpotName; }
};

// The generator. Attributes: 4 effects, 6 made in all, 7 alive, 8 killed, 9 most in all, 10 most
// alive (negative: per point), 11 health, 12 interval, 13 on.
class CritterGenerator : public LocatorNode, public Task, public GeneratorOwner, public Path {  // real (assert)
public:
    CritterGenerator();
    ~CritterGenerator();
    virtual int init(NodeInitContext* ctx);
    virtual void saveState(std::vector<char>& out);
    virtual int loadState(ReadCursor& in);
    virtual void updateNode(unsigned long flags);
    virtual void saveCounts(FILE* f);  // saves the counts
    virtual void loadCounts(FILE* f);  // loads them
    virtual void update();
    virtual Vec fn_v01(int i);
    virtual void fn_v02(int i);
    virtual void fn_800FCE6C(int index);
    virtual void fn_800FCE70(int i, Vec& p, Mat& m);
    virtual int fn_800FCEE4();
    virtual const char* fn_800FCEEC();
    virtual int getPointCount();
    virtual CellPosition fn_8009F438(int i);
    Vec getPoint(int i);  // its i-th point
    void fn_8009E330(int i, int* made);  // makes one at point i
    int fn_8009E9B0();  // makes one at the next point

    /* 0x48 */ Species* unk48;  // the species it makes
    /* 0x4C */ const char* unk4C;  // or the pickup kind
    /* 0x50 */ unsigned long unk50;  // when it makes the next one
    /* 0x54 */ AICookie** unk54;  // its points' AI cookies
    /* 0x58 */ int* unk58;  // how many each point has made
    /* 0x5C */ int nPoints;
    /* 0x60 */ int unk60;  // the next point
    /* 0x64 */ int unk64;  // makes one right away
    /* 0x68 */ Pickup* unk68;  // the last pickup
};

// The node registry's allocation and create functions (as in elem/mud/noderegistry.cpp)
// 0x8009FA24 (CritterGenerator)
template <class T>
Node* allocNode(NodeAllocator* alloc)
{
    void* ptr = alloc->fn_v01(sizeof(T));
    if (ptr) {
        return new (ptr) T;
    }
    return 0;
}

// 0x800A02F4 (CritterGenerator)
template <class T>
Node* makeNode(const NodeDef* def, NodeAllocator* alloc)
{
    return allocNode<T>(alloc);
}

// The node type's data. Not a member: the class's vtable is emitted here, which would emit it.
static inline const GeneratorDef* fn_8009FC28_inline(const CritterGenerator* n)
{
    return (const GeneratorDef*)n->mDef;
}

static inline Vec fn_8009F438_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

// 0x8009FC28
CritterGenerator::CritterGenerator() : unk64(1), unk68(0), unk48(0), unk4C(0), unk50(0), unk54(0), unk58(0), nPoints(0), unk60(0)
{
    
}

// 0x8009FCCC
CritterGenerator::~CritterGenerator()
{
    if (unk54) {
        Set_800EC88C* paths = (Set_800EC88C*)g_sim->unk100;
        for (int i = 0; i < nPoints; i++) {
            removeCookie(paths, unk54[i]);
        }
        delete[] unk54;
    }
    delete[] unk58;
}

// 0x8009FDD0
void CritterGenerator::loadCounts(FILE* file)
{
    fread(&nPoints, 4, 1, file);
    unk58 = new int[nPoints];
    if (unk58) {
        fread(unk58, 4, nPoints, file);
    } else {
        for (int i = 0; i < nPoints; i++) {
            int skip;
            fread(&skip, 4, 1, file);
        }
    }
    fread(&unk60, 4, 1, file);
}

// 0x8009FE8C
Vec CritterGenerator::getPoint(int i)
{
    const GeneratorDef* def = fn_8009FC28_inline(this);
    Vec pos = fn_8009F438_inline(getFollowedMatrix(), def->unk30.fn_8009E0B0_inline3(i));
    return pos;
}

SettingHandle g_noCrittersOnLoad("no critters [on load]", 0, 0, 2, 0);

int CritterGenerator::init(NodeInitContext* ctx)
{
    // NON-MATCHING: 20 of 160 instructions differ (ours has 4 fewer), starting before the call to
    // FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const GeneratorDef* def = fn_8009FC28_inline(this);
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
    if (isCookieName(name)) {
        unk54 = new AICookie*[nPoints];
        if (!unk54) {
            return 0;
        }
        Set_800EC88C* paths = (Set_800EC88C*)g_sim->unk100;
        for (int i = 0; i < nPoints; i++) {
            unk54[i] = addCookie(paths, def->fn_8009E0B0_inline(), i);
        }
    } else if (!strncmp(name, "path:", 5)) {
        registerPath(name + 5);
    } else {
        unk48 = loadSpecies(name);
        if (!unk48) {
            unk4C = findPickupKindName(name);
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

void CritterGenerator::fn_8009E330(int i, int* made)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 77 of 416 instructions differ (ours has 5 fewer), starting before the call
    // to Node::getAttributeIndex.
    Sim* sim = g_sim;
    const GeneratorDef* def = fn_8009FC28_inline(this);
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
        CritterDesc d;
        d.mSpecies = unk48;
        d.unk38 = !effects;
        d.mOwner = static_cast<GeneratorOwner*>(this);
        d.mOwnerIndex = i;
        d.mName = def->fn_8009E0B0_inline2();
        d.unk44 = force;
        d.mPosition = getPoint(i);
        d.mPosition -= Vec(0.0f, 0.0f, unk48->mAnchorZ * unk48->mDefaultScale);
        float x = randomFloat(-0.01f, 0.01f);
        float y = randomFloat(-0.01f, 0.01f);
        float z = randomFloat(0.0f, 0.01f);
        d.mPosition += Vec(x, y, z);
        if (nPoints >= 2) {
            d.mRotation = rotationFromAngles(randomFloat(0.0f, 6.2831855f), 0.0f, 0.0f);
        } else {
            d.mRotation.setFromScaledMatrix(getFollowedMatrix());
        }
        float l = d.mRotation.lengthSquared();
        float s = fastRsqrt(l);
        if (d.mRotation.mW < 0.0f) {
            s = -s;
        }
        d.mRotation.set(d.mRotation.mX * s, d.mRotation.mY * s, d.mRotation.mZ * s, d.mRotation.mW * s);
        {
            CellList cells = fn_80107BB0(this);
            CellId cell;
            if (cells.mData == cells.mEnd) {
                cell = g_noCell;
            } else {
                cell = cells.mData[0];
            }
            d.mCell = fn_80143410(sim, &cell);
        }
        a = getAttributeIndex("spawnEffect_off");
        if (a == -1) {
            d.unk40 = 1;
        } else {
            d.unk40 = Node::mAttributes[a] == 0.0f;
        }
        if (force) {
            Critter* c = d.make(made);
            if (health == 0.0f) {
                c->unk220 = 100.0f;
            } else {
                c->unk220 = fabsf(health);
            }
        } else {
            g_spawnManager->queue(&d);
            *made = 1;
        }
    } else {
        const char* kind = unk4C;
        int r = 0;
        if (kind) {
            if (!strcmp(kind, "checkpoint") && g_pMissionTracker->mMission > 1) {
                *made = 1;
                return;
            }
            const char* spot = def->fn_8009E0B0_inline2();
            int a = strlen(spot);
            int b = strlen(g_gameArgs.mStartSpot);
            if (!a || !b || (r = strcmp(spot, g_gameArgs.mStartSpot)) != 0) {
                PickupDesc d;
                d.mKind = unk4C;
                d.unk0 = (PickupOwner*)static_cast<RefList*>(static_cast<GeneratorOwner*>(this));
                d.mOwnerIndex = i;
                d.unk10 = (int)spot;
                d.mPosition = getPoint(i);
                d.mRotation.setFromScaledMatrix(getFollowedMatrix());
                d.mTellOwner = 1;
                {
                    CellList cells = fn_80107BB0(this);
                    CellId cell;
                    if (cells.mData == cells.mEnd) {
                        cell = g_noCell;
                    } else {
                        cell = cells.mData[0];
                    }
                    d.mCell = cell.mIndex;
                }
                CellId id;
                id.set((unsigned short)d.mCell);
                d.unk14 = (int)fn_80143410(sim, &id);
                unk68 = new Pickup(d, made);
                return;
            }
        }
        *made = r;
    }
}

int CritterGenerator::fn_8009E9B0()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 96 of 161 instructions differ
    // (ours has 9 more), starting before the call to CritterGenerator::fn_8009E330.
    int made;
    fn_8009E330(unk60, &made);
    if (made) {
        unk58[unk60] += made;
        unk60 = (unk60 + 1) % nPoints;
        float total = Node::mAttributes[6];
        setAttribute(7, (float)((int)Node::mAttributes[7] + made));
        setAttribute(6, (float)(total + made));
        g_farthestCritterDistance = 0.0f;
        Thing* player = (Thing*)g_sim->playerThing;
        std::hash_map<int, Critter*>::iterator it;
        for (it = g_critters.begin(); it != g_critters.end();
             it++) {
            float d = fastSqrt(((*it).second->mPosition - player->mPosition).lengthSquared());
            if (d > g_farthestCritterDistance) {
                g_farthestCritterDistance = d;
            }
        }
    }
    return made;
}

// 0x8009EC10
void CritterGenerator::fn_800FCE6C(int index)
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
    int count = unk58[index];
    int z = 0;
    if (z < count) {
        z = count;
    }
    unk58[index] = z;
}

void CritterGenerator::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; 79 of 340 instructions differ (ours
    // has 3 fewer), starting before the call to transformPoint.
    if (unk54) {
        if (!(flags & 0x40000000)) {
            return;
        }
        const GeneratorDef* def = fn_8009FC28_inline(this);
        const Mat& m = getFollowedMatrix();
        for (int i = 0; i < nPoints; i++) {
            AICookie* path = unk54[i];
            Vec p;
            transformPoint(m, def->unk30.fn_8009E0B0_inline3(i), p);
            moveCookie(path, p);
        }
        return;
    }
    if (flags == 0x40000000) {
        return;
    }
    int a = getAttributeIndex("unspawn");
    if (a != -1 && Node::mAttributes[a] != 0.0f) {
        std::hash_map<int, Critter*>::iterator it;
        for (it = g_critters.begin(); it != g_critters.end();
             it++) {
            if ((GeneratorOwner*)(*it).second->mOwner.operator->() == static_cast<GeneratorOwner*>(this)) {
                (*it).second->remove();
                return;
            }
        }
    }
    if (Node::mAttributes[13] == 0.0f) {
        return;
    }
    if (g_noCrittersOnLoad.getValue()) {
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

// 0x8009F2E4
void CritterGenerator::fn_800FCE70(int i, Vec& pos, Mat& matrix)
{
    pos = getPoint(i);
    matrix = getFollowedMatrix();
    pos -= Vec(0.0f, 0.0f, unk48->mAnchorZ * unk48->mDefaultScale);
}

CellPosition CritterGenerator::fn_8009F438(int i)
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
    Vec p = getPoint(k);
    CellList cells = fn_80107BB0(this);
    CellId cell;
    if (cells.mData == cells.mEnd) {
        cell = g_noCell;
    } else {
        cell = cells.mData[0];
    }
    return CellPosition(p, cell.mIndex);
}

void CritterGenerator::saveState(std::vector<char>& out)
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

// 0x8009FF18
void CritterGenerator::saveCounts(FILE* file)
{
    fwrite(&nPoints, 4, 1, file);
    fwrite(unk58, 4, nPoints, file);
    fwrite(&unk60, 4, 1, file);
}

void CritterGenerator::fn_v02(int i)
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

// 0x800A007C
void CritterGenerator::update()
{
    markDirty(0x80000000);
}

// 0x800A00C0
Vec CritterGenerator::fn_v01(int i)
{
    return getPoint(i);
}

// 0x800A0140
int CritterGenerator::fn_800FCEE4()
{
    return Node::mAttributes[4] != 0.0f;
}

// 0x800A0164
int CritterGenerator::getPointCount()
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

// 0x800A016C
int CritterGenerator::loadState(ReadCursor& in)
{
    int count = 0;
    fn_8010EB24_read(in, &count, sizeof(count));
    setAttribute(6, (float)count);
    return 1;
}

// 0x800A0214
const char* CritterGenerator::fn_800FCEEC()
{
    return getName();
}

// 0x800A0234
void registerCritterGenerator()  // registers the node type
{
    registerNodeTypes();
    registerNodeType("critterGenerator", makeNode<CritterGenerator>);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA78 = 0;
int lbl_803BEA7C = 0;
int lbl_803BEA80 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
