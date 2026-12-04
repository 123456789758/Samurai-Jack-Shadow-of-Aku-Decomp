#ifndef ELEM_MUD_EFFECTHOST_H
#define ELEM_MUD_EFFECTHOST_H
#pragma interface
// The file name is made up (the original's isn't known).
// What effects attach to: a matrix, bones, the cells it is in, effect control values and
// renderables (elem/mud/effecthost.cpp, which implements this header). The members before
// the destructor and the destructor are inline (derived destructors elsewhere inline it), the
// rest aren't (attachedeffect.cpp calls getBone).
#include "elem/weakref.h"
#include "elem/mud/inplacevector.h"
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"

class Renderable;

struct BoneInfo {
    /* 0x00 */ Mat mMatrix;
    /* 0x40 */ Quat mRotation;
    /* 0x50 */ Vec mPosition;
    /* 0x5C */ float mRadius;
    /* 0x60 */ Vec mScale;
    /* 0x6C */ int mValid;
    /* 0x70 */ int mHasMatrix;
};

// Holds the children list: derived constructors store it before the vptr, so it belongs to a base
// (see CLAUDE.md)
class EffectHostBase {
public:
    /* 0x00 */ ScopedRefList mChildren;  // the weak references to it
};

class EffectHost : public EffectHostBase {
public:
    virtual void getMatrix(Mat& out);
    virtual void fn_v02(CellList& out) = 0;  // the cells it is in
    virtual void getControls(float* out);  // the effect control values
    virtual void setControls(const float* values);
    virtual int findBone(const char* name);
    virtual void getBone(int bone, BoneInfo* out);
    virtual int fn_800FDA70();
    virtual int fn_800FDA78();
    virtual void attachRenderable(Renderable* renderable);
    virtual void detachRenderable(Renderable* renderable);
    virtual ~EffectHost();

    /* 0x04 vtable */
};

// 0x800FDA70
inline int EffectHost::fn_800FDA70()
{
    return 0;
}

// 0x800FDA78
inline int EffectHost::fn_800FDA78()
{
    return 0;
}

// 0x800FDA80
inline void EffectHost::attachRenderable(Renderable* renderable)
{
}

// 0x800FDA84
inline void EffectHost::detachRenderable(Renderable* renderable)
{
}

// 0x800FDA88
inline EffectHost::~EffectHost()
{
}

#endif
