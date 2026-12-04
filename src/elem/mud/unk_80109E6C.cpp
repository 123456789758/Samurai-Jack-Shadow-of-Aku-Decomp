#line 2 "c:/ad/jack/src/elem/mud/unk_80109E6C.cpp"
// The level's collision mesh as a thing: sweeps and contacts against it inside a fixed box
// (jackmain/game.cpp makes it from the level's collisionSection).
#include "elem/macros.h"
#include <new>
#include "elem/unk_80149CAC.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/mud/sim.h"

ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Scale(float matrix[4][4], float x, float y, float z);


// A sweep (Struct_80126684_Seg in elem/mud/platform.h)
struct Struct_80109E6C {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ float unk8;  // radius
    /* 0x0C */ char unkC[0x4];
    /* 0x10 */ float unk10;  // the vertical scale of the result
    /* 0x14 */ float unk14;  // the vertical scale of the normal
    /* 0x18 */ unsigned long unk18;  // what it collides with
    /* 0x1C */ Vec unk1C;  // start
    /* 0x28 */ Vec unk28;  // end
    /* 0x34 */ Vec unk34;  // start, scaled
    /* 0x40 */ Vec unk40;  // end, scaled
};

// What was hit (SurfaceInfo in elem/mud/platform.h)
struct Struct_80109E6C_Surface {
    Struct_80109E6C_Surface(unsigned long flags) : unk0(flags), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

    /* 0x00 */ unsigned long unk0;  // flags
    /* 0x04 */ Vec unk4;
    /* 0x10 */ const char* unk10;
};

// A hit
struct Struct_80109E6C_Hit {
    /* 0x00 */ Vec unk0;  // position
    /* 0x0C */ Vec unkC;  // normal
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ Struct_80109E6C_Surface unk20;
    /* 0x34 */ char unk34[0xC];
    /* 0x40 */ Vec unk40;  // the velocity of the hit point
};

#include "elem/unk_8014AA04.h"
struct Terrain;  // a collision mesh (elem/unk_8016CF20.cpp)
struct Struct_8016D1B0;  // a hit, like Struct_80109E6C_Hit

// To and from the world
struct MatrixPair {
    /* 0x00 */ Mat mMatrix;
    /* 0x40 */ Mat mInverse;
};

int fn_8016D1B0(const Terrain* mesh, float radius, const Vec& from, const Vec& to,
                const MatrixPair* transform, Struct_8016D1B0* hit, unsigned long flags);
int fn_8016D994(const Terrain* mesh, const AABox& box, const MatrixPair& transform,
                Struct_8016D1B0* out, unsigned long flags);
int fn_8016E138(const Terrain* mesh, const Vec& point, Struct_8016D1B0* hit, unsigned long flags);

// The same in elem/mud/platform.cpp: the constant scales are copied into registers
static inline void scaleMatrix44(float matrix[4][4], float x, float y, float z)
{
    PSMTX44Scale(matrix, x, y, z);
}

// Everything outside it hits
static AABox s_terrainBounds(Vec(-8000.0f, -8000.0f, -8000.0f), Vec(8000.0f, 8000.0f, 8000.0f));

class TerrainThing : public Thing {
public:
    TerrainThing(void* terrain);
    virtual ~TerrainThing();
    virtual Vec getCenter() const;
    virtual Quat getRotation() const;
    virtual int testSweep(const void* sweep, void* hit);
    virtual int testContact(int self, void* point, int mask, void* hit);
    virtual int testBox(void* box, const Mat* matrices, unsigned long mask, void* hit);
    virtual void handleMessage(const void* message);

    // (0x00 Thing)
    /* 0x90 */ const Terrain* mMesh;
    /* 0x94 */ char unk94[0x4];
};

static inline Vec upVector() { return Vec(0.0f, 0.0f, 1.0f); }

int TerrainThing::testSweep(const void* p, void* q)
{
    // NON-MATCHING: the axis scaling loads in another register order
    const Struct_80109E6C* seg = (const Struct_80109E6C*)p;
    Struct_80109E6C_Hit* hit = (Struct_80109E6C_Hit*)q;
    if (!s_terrainBounds.contains(seg->unk1C) || !s_terrainBounds.contains(seg->unk28)) {
        hit->unk0 = seg->unk1C;
        hit->unkC = upVector();
        hit->unk18 = 0.0f;
        hit->unk1C = 0.0f;
        hit->unk20 = Struct_80109E6C_Surface(seg->unk18 | 0x8000);
        hit->unk40.set(0.0f, 0.0f, 0.0f);
        return 1;
    }
    if (!mMesh) {
        return 0;
    }
    MatrixPair x;
    scaleMatrix44(x.mMatrix.mValues, 1.0f, 1.0f, seg->unk14);
    scaleMatrix44(x.mInverse.mValues, 1.0f, 1.0f, seg->unk10);
    if (!fn_8016D1B0(mMesh, seg->unk8, seg->unk34, seg->unk40, &x, (Struct_8016D1B0*)hit, seg->unk18)) {
        return 0;
    }
    hit->unk0.mZ *= seg->unk10;
    hit->unkC.mZ *= seg->unk14;
    float l = hit->unkC.lengthSquared();
    if (l != 0.0f) {
        hit->unkC *= fastRsqrt(l);
    }
    hit->unk40.set(0.0f, 0.0f, 0.0f);
    return 1;
}

// 0x8010A38C
// Among the things to delete at the end of the level
TerrainThing::TerrainThing(void* terrain)
{
    setFlags(mFlags | 0x20000000);
    mMesh = (const Terrain*)terrain;
    ((BoxTreeLeaf*)(ThingLeaf*)this)->setBounds(s_terrainBounds);
    g_sim->thingsToDelete->addThing(this);
}

// 0x8010A400
TerrainThing::~TerrainThing()
{
    g_sim->thingsToDelete->removeThing(this);
}

// 0x8010A454
void TerrainThing::handleMessage(const void* message)
{
}

// 0x8010A458
int TerrainThing::testBox(void* box, const Mat* matrices, unsigned long mask, void* hit)
{
    if (!mMesh) {
        return 0;
    }
    return fn_8016D994(mMesh, *(const AABox*)box, *(const MatrixPair*)matrices, (Struct_8016D1B0*)hit, mask);
}

// 0x8010A498
int TerrainThing::testContact(int self, void* point, int mask, void* hit)
{
    int found = 0;
    if (mMesh) {
        found = fn_8016E138(mMesh, *(const Vec*)point, (Struct_8016D1B0*)hit, mask) > 0;
    }
    return found;
}

// 0x8010A4E4
Quat TerrainThing::getRotation() const
{
    return Quat(0.0f, 0.0f, 0.0f, 1.0f);
}

// 0x8010A50C
// Not its bounds' center
Vec TerrainThing::getCenter() const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

// 0x8010A528
Thing* createTerrainThing(void* terrain)
{
    return new TerrainThing(terrain);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
