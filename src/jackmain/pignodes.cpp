#line 2 "c:/ad/jack/src/jackmain/pignodes.cpp"
// The critter generator node ("critterGenerator"): makes characters or pickups at its points, up
// to so many alive and so many in all, at an interval; counts them per point, saves the counts,
// and can drive a path set or a path instead. CritterGenerator is real (an assert's message);
// the other names are made up.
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
CellList getNodeCells(Node* n);  // a node's cells
void* getCellZone(Sim* sim, const CellId* cell);  // a cell's zone
float randomFloat(float lo, float hi);  // random in [lo, hi)
extern std::hash_map<int, Critter*> g_critters;  // the characters (jackmain/critter.cpp)
extern float g_farthestCritterDistance;  // the distance to the farthest character (jackmain/game.cpp)

// What makes characters (the owner a character's spawn description points to; also
// CritterOwner in jackmain/critter.h and PickupOwner in jackmain/pickup.h)
class GeneratorOwner : public RefList {
public:
    GeneratorOwner() {}
    virtual ~GeneratorOwner() { detachAll(); }
    virtual Vec getSpawnPoint(int i) = 0;
    virtual void critterRemoved(int i) = 0;  // its character i was removed
    virtual void critterGone(int i);  // its character i is gone for good
    virtual void getRespawnPlace(int i, Vec& pos, Mat& matrix);
    virtual int respawns();  // whether its characters are made again
    virtual const char* getOwnerName();
};



// The generator's points: a count and a self-relative offset
struct GeneratorPoints {
    /* 0x00 */ int nPoints;
    /* 0x04 */ int mPoints;
    const Vec& pointAt(int i) const { return ((const Vec*)((const char*)&mPoints + mPoints))[i]; }
};

// The node type's data (self-relative offsets)
struct GeneratorDef {
    /* 0x00 */ char unk0[0x28];
    /* 0x28 */ int mMakes;  // what it makes
    /* 0x2C */ int mSpotName;
    /* 0x30 */ GeneratorPoints mPoints;
    const char* makesName() const { return (const char*)&mMakes + mMakes; }
    const char* spotName() const { return (const char*)&mSpotName + mSpotName; }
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
    virtual Vec getSpawnPoint(int i);
    virtual void critterRemoved(int i);
    virtual void critterGone(int index);
    virtual void getRespawnPlace(int i, Vec& pos, Mat& matrix);
    virtual int respawns();
    virtual const char* getOwnerName();
    virtual int getPointCount();
    virtual CellPosition getPathPoint(int i);
    Vec getPoint(int i);  // its i-th point
    void makeCritterAt(int i, int* made);  // makes one at point i
    int makeNextCritter();  // makes one at the next point

    /* 0x48 */ Species* mSpecies;  // the species it makes
    /* 0x4C */ const char* mPickupKind;  // or the pickup kind
    /* 0x50 */ unsigned long mNextTime;  // when it makes the next one
    /* 0x54 */ AICookie** mCookies;  // its points' AI cookies
    /* 0x58 */ int* mMade;  // how many each point has made
    /* 0x5C */ int nPoints;
    /* 0x60 */ int mNextPoint;  // the next point
    /* 0x64 */ int mRightAway;  // makes one right away
    /* 0x68 */ Pickup* mLastPickup;  // the last pickup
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
static inline const GeneratorDef* getGeneratorDef(const CritterGenerator* generator)
{
    return (const GeneratorDef*)generator->mDef;
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)  // transformed
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

// 0x8009FC28
CritterGenerator::CritterGenerator() : mRightAway(1), mLastPickup(0), mSpecies(0), mPickupKind(0), mNextTime(0), mCookies(0), mMade(0), nPoints(0), mNextPoint(0)
{
    
}

// 0x8009FCCC
CritterGenerator::~CritterGenerator()
{
    if (mCookies) {
        AICookieSet* paths = (AICookieSet*)g_sim->mCookies;
        for (int i = 0; i < nPoints; i++) {
            removeCookie(paths, mCookies[i]);
        }
        delete[] mCookies;
    }
    delete[] mMade;
}

// 0x8009FDD0
void CritterGenerator::loadCounts(FILE* file)
{
    fread(&nPoints, 4, 1, file);
    mMade = new int[nPoints];
    if (mMade) {
        fread(mMade, 4, nPoints, file);
    } else {
        for (int i = 0; i < nPoints; i++) {
            int skip;
            fread(&skip, 4, 1, file);
        }
    }
    fread(&mNextPoint, 4, 1, file);
}

// 0x8009FE8C
Vec CritterGenerator::getPoint(int i)
{
    const GeneratorDef* def = getGeneratorDef(this);
    Vec pos = transformedPoint(getFollowedMatrix(), def->mPoints.pointAt(i));
    return pos;
}

SettingHandle g_noCrittersOnLoad("no critters [on load]", 0, 0, 2, 0);

// 0x8009E0B0
int CritterGenerator::init(NodeInitContext* ctx)
{
    // NON-MATCHING: 20 of 160 instructions differ (ours has 4 fewer), starting before the call to
    // FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const GeneratorDef* def = getGeneratorDef(this);
    if (!nPoints) {
        nPoints = def->mPoints.nPoints;
    } else {
        int count = nPoints;
        if (count > def->mPoints.nPoints) {
            count = def->mPoints.nPoints;
        }
        nPoints = count;
        if (!mMade) {
            return 0;
        }
    }
    ELEM_ASSERT_MSG(119, nPoints > 0, "CritterGenerator node with <= 0 gen points");
    if (!mMade) {
        mMade = new int[nPoints];
        if (!mMade) {
            return 0;
        }
        for (int i = 0; i < nPoints; i++) {
            mMade[i] = 0;
        }
    }
    const char* name = def->makesName();
    if (isCookieName(name)) {
        mCookies = new AICookie*[nPoints];
        if (!mCookies) {
            return 0;
        }
        AICookieSet* paths = (AICookieSet*)g_sim->mCookies;
        for (int i = 0; i < nPoints; i++) {
            mCookies[i] = addCookie(paths, def->makesName(), i);
        }
    } else if (!strncmp(name, "path:", 5)) {
        registerPath(name + 5);
    } else {
        mSpecies = loadSpecies(name);
        if (!mSpecies) {
            mPickupKind = findPickupKindName(name);
            if (!mPickupKind) {
                return 1;
            }
        }
        setManager(g_sim->scheduler);
        for (int i = 0; i < nPoints; i++) {
            for (int made = 0; made < mMade[i]; made++) {
                makeCritterAt(i, 0);
            }
        }
    }
    return 1;
}

// 0x8009E330
void CritterGenerator::makeCritterAt(int i, int* made)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 77 of 416 instructions differ (ours has 5 fewer), starting before the call
    // to Node::getAttributeIndex.
    Sim* sim = g_sim;
    const GeneratorDef* def = getGeneratorDef(this);
    int effects = Node::mAttributes[4] != 0.0f;
    float health = Node::mAttributes[11];
    int force = 0;
    int attr = getAttributeIndex("forceSpawn");
    if (attr != -1) {
        force = Node::mAttributes[attr] != 0.0f;
    }
    attr = getAttributeIndex("unspawn");
    if (attr != -1 && Node::mAttributes[attr] != 0.0f) {
        *made = 0;
        return;
    }
    if (mSpecies) {
        CritterDesc desc;
        desc.mSpecies = mSpecies;
        desc.mNoEffects = !effects;
        desc.mOwner = static_cast<GeneratorOwner*>(this);
        desc.mOwnerIndex = i;
        desc.mName = def->spotName();
        desc.mForceSpawn = force;
        desc.mPosition = getPoint(i);
        desc.mPosition -= Vec(0.0f, 0.0f, mSpecies->mAnchorZ * mSpecies->mDefaultScale);
        float jitterX = randomFloat(-0.01f, 0.01f);
        float jitterY = randomFloat(-0.01f, 0.01f);
        float jitterZ = randomFloat(0.0f, 0.01f);
        desc.mPosition += Vec(jitterX, jitterY, jitterZ);
        if (nPoints >= 2) {
            desc.mRotation = rotationFromAngles(randomFloat(0.0f, 6.2831855f), 0.0f, 0.0f);
        } else {
            desc.mRotation.setFromScaledMatrix(getFollowedMatrix());
        }
        float lengthSq = desc.mRotation.lengthSquared();
        float norm = fastRsqrt(lengthSq);
        if (desc.mRotation.mW < 0.0f) {
            norm = -norm;
        }
        desc.mRotation.set(desc.mRotation.mX * norm, desc.mRotation.mY * norm, desc.mRotation.mZ * norm, desc.mRotation.mW * norm);
        {
            CellList cells = getNodeCells(this);
            CellId cell;
            if (cells.mData == cells.mEnd) {
                cell = g_noCell;
            } else {
                cell = cells.mData[0];
            }
            desc.mCell = getCellZone(sim, &cell);
        }
        attr = getAttributeIndex("spawnEffect_off");
        if (attr == -1) {
            desc.mSpawnEffect = 1;
        } else {
            desc.mSpawnEffect = Node::mAttributes[attr] == 0.0f;
        }
        if (force) {
            Critter* critter = desc.make(made);
            if (health == 0.0f) {
                critter->mLeashDistance = 100.0f;
            } else {
                critter->mLeashDistance = fabsf(health);
            }
        } else {
            g_spawnManager->queue(&desc);
            *made = 1;
        }
    } else {
        const char* kind = mPickupKind;
        int cmp = 0;
        if (kind) {
            if (!strcmp(kind, "checkpoint") && g_pMissionTracker->mMission > 1) {
                *made = 1;
                return;
            }
            const char* spot = def->spotName();
            int spotLength = strlen(spot);
            int startLength = strlen(g_gameArgs.mStartSpot);
            if (!spotLength || !startLength || (cmp = strcmp(spot, g_gameArgs.mStartSpot)) != 0) {
                PickupDesc desc;
                desc.mKind = mPickupKind;
                desc.mOwner = (PickupOwner*)static_cast<RefList*>(static_cast<GeneratorOwner*>(this));
                desc.mOwnerIndex = i;
                desc.mSpotName = (int)spot;
                desc.mPosition = getPoint(i);
                desc.mRotation.setFromScaledMatrix(getFollowedMatrix());
                desc.mTellOwner = 1;
                {
                    CellList cells = getNodeCells(this);
                    CellId cell;
                    if (cells.mData == cells.mEnd) {
                        cell = g_noCell;
                    } else {
                        cell = cells.mData[0];
                    }
                    desc.mCell = cell.mIndex;
                }
                CellId id;
                id.set((unsigned short)desc.mCell);
                desc.mZone = (int)getCellZone(sim, &id);
                mLastPickup = new Pickup(desc, made);
                return;
            }
        }
        *made = cmp;
    }
}

// 0x8009E9B0
int CritterGenerator::makeNextCritter()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 96 of 161 instructions differ
    // (ours has 9 more), starting before the call to CritterGenerator::makeCritterAt.
    int made;
    makeCritterAt(mNextPoint, &made);
    if (made) {
        mMade[mNextPoint] += made;
        mNextPoint = (mNextPoint + 1) % nPoints;
        float total = Node::mAttributes[6];
        setAttribute(7, (float)((int)Node::mAttributes[7] + made));
        setAttribute(6, (float)(total + made));
        g_farthestCritterDistance = 0.0f;
        Thing* player = (Thing*)g_sim->playerThing;
        std::hash_map<int, Critter*>::iterator it;
        for (it = g_critters.begin(); it != g_critters.end();
             it++) {
            float dist = fastSqrt(((*it).second->mPosition - player->mPosition).lengthSquared());
            if (dist > g_farthestCritterDistance) {
                g_farthestCritterDistance = dist;
            }
        }
    }
    return made;
}

// 0x8009EC10
void CritterGenerator::critterGone(int index)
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
    mMade[index]--;
    int count = mMade[index];
    int clamped = 0;
    if (clamped < count) {
        clamped = count;
    }
    mMade[index] = clamped;
}

// 0x8009ED94
void CritterGenerator::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; 79 of 340 instructions differ (ours
    // has 3 fewer), starting before the call to transformPoint.
    if (mCookies) {
        if (!(flags & 0x40000000)) {
            return;
        }
        const GeneratorDef* def = getGeneratorDef(this);
        const Mat& matrix = getFollowedMatrix();
        for (int i = 0; i < nPoints; i++) {
            AICookie* path = mCookies[i];
            Vec pos;
            transformPoint(matrix, def->mPoints.pointAt(i), pos);
            moveCookie(path, pos);
        }
        return;
    }
    if (flags == 0x40000000) {
        return;
    }
    int attr = getAttributeIndex("unspawn");
    if (attr != -1 && Node::mAttributes[attr] != 0.0f) {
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
    unsigned int room = 100;
    if (mostAlive) {
        room = mostAlive - alive;
    }
    int matrix = 100;
    if (mostInAll) {
        matrix = mostInAll - total;
    }
    if (room > matrix) {
        room = matrix;
    }
    if (room > 0) {
        if (Node::mAttributes[12] == 0.0f) {
            for (; room; room--) {
                int made = makeNextCritter();
                alive += made;
                total += made;
            }
        } else if (!mNextTime) {
            mNextTime = Task::mManager->mFrame + (int)(Node::mAttributes[12] * 60.0f);
        } else {
            int made;
            if (((unsigned long)Task::mManager->mFrame) > mNextTime) {
                made = makeNextCritter();
                mNextTime = 0;
            } else {
                if (!mRightAway) {
                    goto check;
                }
                made = makeNextCritter();
                mRightAway = 0;
                mNextTime = 0;
            }
            alive += made;
            total += made;
        }
    }
check:
    if (!(mostAlive && alive >= mostAlive) && !(mostInAll && total >= mostInAll)) {
        unsigned long delay = mRightAway ? 0 : mNextTime - Task::mManager->mFrame;
        if ((int)delay >= 2) {
            scheduleInline(this, delay);
        } else {
            markDirty(0x80000000);
        }
    } else {
        mRightAway = 0;
    }
}

// 0x8009F2E4
void CritterGenerator::getRespawnPlace(int i, Vec& pos, Mat& matrix)
{
    pos = getPoint(i);
    matrix = getFollowedMatrix();
    pos -= Vec(0.0f, 0.0f, mSpecies->mAnchorZ * mSpecies->mDefaultScale);
}

// 0x8009F438
CellPosition CritterGenerator::getPathPoint(int i)
{
    // NON-MATCHING: the original builds the result in a temporary at 0x8 and copies it out after
    // the cell list's destruction; ours constructs it in the return slot
    unsigned int count = nPoints;
    int index;
    if (i < 0) {
        int next = i + 1;
        unsigned int back = count - next;
        unsigned int wrapped = back % count + 1;
        index = count - wrapped;
    } else {
        index = (unsigned int)i % count;
    }
    Vec pos = getPoint(index);
    CellList cells = getNodeCells(this);
    CellId cell;
    if (cells.mData == cells.mEnd) {
        cell = g_noCell;
    } else {
        cell = cells.mData[0];
    }
    return CellPosition(pos, cell.mIndex);
}

void CritterGenerator::saveState(std::vector<char>& out)
{
    // NON-MATCHING: register allocation differs near the call to Node::setAttribute.
    int all = 0;
    for (int i = 0; i < nPoints; i++) {
        int count = mMade[i];
        mMade[i] = 0;
        all += count;
    }
    int used = (int)Node::mAttributes[7] - all;
    int total = (int)Node::mAttributes[6] - all;
    setAttribute(7, (float)used);
    setAttribute(6, (float)total);
    int value = total;
    out.insert(out.end(), (char*)&value, (char*)(&value + 1));
}

// 0x8009FF18
void CritterGenerator::saveCounts(FILE* file)
{
    fwrite(&nPoints, 4, 1, file);
    fwrite(mMade, 4, nPoints, file);
    fwrite(&mNextPoint, 4, 1, file);
}

// 0x8009FF80
void CritterGenerator::critterRemoved(int i)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 45 of 63 instructions differ
    // (ours has 8 fewer), starting before the call to Node::setAttribute.
    float killed = Node::mAttributes[8];
    setAttribute(7, (float)((int)Node::mAttributes[7] - 1));
    setAttribute(8, (float)(killed + 1));
    mMade[i]--;
    int count = mMade[i];
    int clamped = 0;
    if (count > 0) {
        clamped = count;
    }
    mMade[i] = clamped;
    if (mLastPickup) {
        mLastPickup = 0;
    }
}

// 0x800A007C
void CritterGenerator::update()
{
    markDirty(0x80000000);
}

// 0x800A00C0
Vec CritterGenerator::getSpawnPoint(int i)
{
    return getPoint(i);
}

// 0x800A0140
int CritterGenerator::respawns()
{
    return Node::mAttributes[4] != 0.0f;
}

// 0x800A0164
int CritterGenerator::getPointCount()
{
    return nPoints;
}

// Reads up to size bytes (the node graph's copy, elem/mud/nodegraph.cpp)
static inline void readBytes(ReadCursor& in, void* dst, unsigned long size)
{
    unsigned long count = size;
    if (count > (unsigned long)(in.mEnd - in.mPos)) {
        count = in.mEnd - in.mPos;
    }
    char* out = (char*)dst;
    const char* end = in.mPos + count;
    while (in.mPos < end) {
        *out++ = *in.mPos++;
    }
}

// 0x800A016C
int CritterGenerator::loadState(ReadCursor& in)
{
    int count = 0;
    readBytes(in, &count, sizeof(count));
    setAttribute(6, (float)count);
    return 1;
}

// 0x800A0214
const char* CritterGenerator::getOwnerName()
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
