#ifndef ELEM_MUD_PLATFORM_H
#define ELEM_MUD_PLATFORM_H
// A platform (elem/mud/platform.cpp): a thing made of level sectors and a collision mesh, which
// follows a matrix and tells a listener when things touch it. Creators for kinds of platforms
// are registered by the first word of the surface name. Platform is real (the constructor's
// profiler scope); the other names are made up.
#include <map>
#include "elem/unk_80149CAC.h"
#include "elem/bent/vallocator.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/unk_801960B8_list.h"
#include "elem/mud/unk_801362A4.h"

// What a platform tells its listener
struct PlatformEvent {
    /* 0x00 */ int unk0;  // type: 0, 1, 2 (touched), 3 (left), 12
    /* 0x04 */ Thing* unk4;  // the other thing
    /* 0x08 */ float unk8;
    /* 0x0C */ union {
        int i;
        float f;
    } unkC;
    /* 0x10 */ union {
        int i;
        float f;
    } unk10;
    /* 0x14 */ float unk14;
};

// A platform's listener
class PlatformListener {
public:
    // 0x80129B78 (platformnode.cpp's copy)
    virtual ~PlatformListener() {}
    virtual void fn_v01(const PlatformEvent* event) = 0;

    /* 0x00 vtable */
};

// How a platform is made
struct Terrain;  // a collision mesh (elem/unk_8016CF20.cpp)

struct PlatformDesc {
    /* 0x00 */ const char* mName;  // the surface's
    /* 0x04 */ PlatformListener* mListener;
    /* 0x08 */ int mPartCount;
    /* 0x0C */ const void* mParts;  // the sectors (0x44 bytes each)
    /* 0x10 */ unsigned long mCollideMask;  // what it collides with
    /* 0x14 */ const Terrain* mMesh;  // the collision mesh
    /* 0x18 */ int mInInstance;
    /* 0x1C */ VAllocator* mAllocator;  // what to allocate it from
};

// Its collision settings
struct SurfaceInfo {
    SurfaceInfo() {}
    SurfaceInfo(unsigned long flags) : mFlags(flags), mSpeed(0.0f, 0.0f, 0.0f), mName(0) {}

    /* 0x00 */ unsigned long mFlags;  // 8: it moves what stands on it, 0x10: it moves
    /* 0x04 */ Vec mSpeed;  // the speed it moves them with
    /* 0x10 */ const char* mName;  // the surface's
};

// A sweep against a thing (elem/unk_8014928C.cpp has a copy)
struct Struct_80126684_Seg {
    /* 0x00 */ Thing* unk0;  // who asks
    /* 0x04 */ float unk4;  // nonzero: it moves with the platforms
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

// A hit on a collision mesh (elem/unk_8016CF20.cpp has its own copy)
struct Struct_8016D1B0 {
    /* 0x00 */ Vec unk0;  // position
    /* 0x0C */ Vec unkC;  // normal
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ SurfaceInfo unk20;  // the surface (its speed is replaced by the velocity there)
    /* 0x34 */ char unk34[0xC];
};

// A hit
struct Struct_80126684_Hit : Struct_8016D1B0 {
    /* 0x40 */ Vec unk40;  // the velocity of the hit point
};

// A matrix and its inverse
struct MatrixPair {
    MatrixPair() {}
    MatrixPair(const Mat& matrix, const Mat& inverse) : mMatrix(matrix), mInverse(inverse) {}

    /* 0x00 */ Mat mMatrix;
    /* 0x40 */ Mat mInverse;
};

// Something that keeps lists of renderables (a cell of the level)
class Class_8012653C_Zone : public RefList {
public:
    virtual ~Class_8012653C_Zone();
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();
    virtual void fn_v06();
    virtual void fn_v07();
    virtual void fn_v08(Renderable* renderable);  // adds a renderable
    virtual void fn_v09(Renderable* renderable);  // removes it

    // (0x00 RefList; its vtable at 0x04)
};

// A reference to a list's owner that unlinks itself
typedef WeakRef<Class_8012653C_Zone> ZoneRef;

class Platform;
typedef Platform* (*PlatformCreator)(const PlatformDesc* desc);

class Platform : public Thing {
public:
    Platform(const PlatformDesc* desc);
    virtual ~Platform();
    virtual void zoneChanged(LevelCell* old, LevelCell* cell);
    virtual Vec worldToLocal(const Vec& point) const;
    virtual Vec localToWorld(const Vec& point) const;
    virtual Quat getRotation() const;
    virtual Vec getVelocity() const;
    virtual Vec getPointVelocity(const Vec& point) const;
    virtual int isPlatform();
    virtual int testSweep(const void* sweep, void* hit);
    virtual int testContact(int self, void* point, int mask, void* hit);
    virtual int testBox(void* box, const Mat* matrices, unsigned long mask, void* hit);
    virtual void handleMessage(const void* message);  // passed to the listener
    virtual void setDrawZone(RefList* zone);  // the zone its sectors are drawn in
    virtual void fn_80128440(float value);  // the platform node's attribute 9
    virtual void fn_80128220(float x, float y, float z, float w);  // empty
    virtual void setSurface(const SurfaceInfo* surface);
    virtual SurfaceInfo getSurface() const;
    virtual int receivesShadows();

    static Platform* create(const PlatformDesc* desc);  // with the creator for its kind
    inline void getSectors(Sector*& sectors, int& count) const;
    inline VAllocator* getAllocator() const;
    inline void getMatrix(Mat& matrix) const;
    inline void setTurnSpeed(float speed);
    inline float getTurnSpeed() const;
    void setMatrix(const Mat& matrix);
    void remapPointers(const std::map<const void*, void*>& remap, int unused);
    void fn_80128408(float value);  // the platform node's attribute 25
    void fn_801284C0(float scale);
    void setCells(const void* cells);  // a CellList
    void fn_8012891C();

    // (0x00 Thing)
    /* 0x090 */ MatrixPair mTransform;
    /* 0x110 */ MatrixPair mPrevTransform;  // the frame before's
    /* 0x190 */ int mPrevFrame;  // the frame mPrevTransform is from
    /* 0x194 */ unsigned long mCollideMask;  // what it collides with
    /* 0x198 */ SurfaceInfo mSurface;
    /* 0x1AC */ PlatformListener* mListener;
    /* 0x1B0 */ float mTurnSpeed;  // nonzero: it turns what stands on it at this speed
    /* 0x1B4 */ const Terrain* mMesh;  // the collision mesh
    /* 0x1B8 */ VAllocator* mAllocator;  // what it was allocated from
    /* 0x1BC */ int mSectorCount;
    /* 0x1C0 */ Sector* mSectors;
    /* 0x1C4 */ ZoneRef mDrawZone;
    /* 0x1CC */ int unk1CC;
};

// The inline members, in the order platform.cpp emits them (after a copy of
// AABox::makeEmpty)
// 0x80128204
inline void Platform::getSectors(Sector*& sectors, int& count) const
{
    sectors = mSectors;
    count = mSectorCount;
}

// 0x80128218
inline VAllocator* Platform::getAllocator() const
{
    return mAllocator;
}

// 0x80128220
inline void Platform::fn_80128220(float x, float y, float z, float w) {}

// 0x80128224
inline Quat Platform::getRotation() const
{
    return Quat(mTransform.mMatrix);
}

// 0x80128258
inline void Platform::getMatrix(Mat& matrix) const
{
    matrix = mTransform.mMatrix;
}

// 0x801282C4
inline SurfaceInfo Platform::getSurface() const
{
    return mSurface;
}

// 0x801282FC
inline void Platform::setTurnSpeed(float speed)
{
    mTurnSpeed = speed;
}

// 0x80128304
inline float Platform::getTurnSpeed() const
{
    return mTurnSpeed;
}

// Allocates a T from an allocator (first copy in jackmain/unk_8008B878.cpp)
template <class T, class A>
T* fn_8008D688(VAllocator* allocator, const A* arg)
{
    void* block = allocator->allocate(sizeof(T));
    if (block) {
        return new (block) T(arg);
    }
    return 0;
}

#endif
