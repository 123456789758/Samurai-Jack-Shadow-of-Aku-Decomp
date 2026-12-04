#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H
// The file name is made up (the original's isn't known).
// The cameras (game/camera.cpp): the base camera, a sim object with a position, a rotation
// and a field of view that goes on the sim's camera stack when started, and the level's camera node
// camera, which can turn to look at the player. The names are made up; the functions whose purpose
// is unknown keep their address names.
#include <math.h>
#include "elem/thing.h"
#include "elem/screen.h"

struct CellId;

// The near plane's half width for half a field of view (in radians; callers convert the degrees)
inline float nearHalfWidth(const Size2D& aspect, float halfFov)  // aspect: the screen's aspect ratio
{
    return fastSqrt(aspect.mWidth * aspect.mWidth + aspect.mHeight * aspect.mHeight) * 0.11f * tanf(halfFov);
}

// A camera
class Camera : public Thing {
public:
    Camera();
    // 0x800F5978
    virtual ~Camera() { popOffStack(); }
    // 0x800F59C0
    virtual Vec getCenter() const { return mEye; }
    virtual int getTarget() = 0;  // what it looks at
    virtual float getFov();
    // 0x800F59E4
    virtual Vec getEye() { return mEye; }  // where it is
    // 0x800F5A08
    virtual Quat getRotation() const { return mRotation; }
    // 0x800F5A34
    virtual void setRotation(const Quat& rot) { mRotation = rot; }  // turns to it
    virtual void updateCamera(float timeStep) = 0;  // update
    virtual int fn_800704B4() = 0;
    // 0x800F5A5C
    virtual int fn_800F5A5C() { return 0; }
    virtual int fn_800704BC() = 0;
    virtual void getListener(Vec& pos, Quat& rot);  // where sounds are heard from
    // 0x800F5A64
    virtual void fn_800F5A64() {}
    virtual void pushOnStack();  // goes on the camera stack
    virtual void popOffStack();  // comes off it
    // 0x800F5A68
    int isOnStack() { return mOnStack; }  // on the camera stack

    void updateBounds();  // its bounds
    void place(const Vec& p, const Quat& rot, LevelCell* cell);  // places it
    void setActive(int on);  // starts or stops it

    /* 0x90 */ Vec mEye;  // position
    /* 0x9C */ Quat mRotation;
    /* 0xAC */ float mFov;
    /* 0xB0 */ int mOnStack;  // on the camera stack
    /* 0xB4 */ char unkB4[0x4];
};

// A camera node's camera
class NodeCamera : public Camera {
public:
    // 0x800F5A70: the implicit destructor
    NodeCamera(int a);
    // 0x800F5AB8
    void setFov(float fov) { mFov = fov; }
    // 0x800F5AC0
    void fn_800F5AC0(int arg) { unkB8 = arg; }
    // 0x800F5AC8
    void setLooksAtPlayer(int arg) { mLooksAtPlayer = arg; }
    // 0x800F5AD0
    virtual int fn_800704B4() { return 0; }
    // 0x800F5AD8
    virtual int fn_800704BC() { return unkB8; }
    virtual int getTarget();
    virtual void updateCamera(float timeStep);

    void moveToCell(const CellId& cell);  // moves it to a cell
    void moveTo(const Vec& p, const Quat& rot);  // moves it

    /* 0xB8 */ int unkB8;
    /* 0xBC */ int mLooksAtPlayer;  // it looks at the player
    /* 0xC0 */ int mKeepsCell;  // it keeps its cell when moved
    /* 0xC4 */ char unkC4[0x4];  // the original's size is 0xC8 (see Thing)
};

#endif
