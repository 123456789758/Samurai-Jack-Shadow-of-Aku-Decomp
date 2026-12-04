#ifndef ELEM_MUD_CAMERASTACK_H
#define ELEM_MUD_CAMERASTACK_H
// The file name is made up (the original's isn't known).
// The stack of active cameras (elem/mud/camerastack.cpp): the top one is the camera used
#include <vector>

// The camera class is only known through the stack's calls. GCC 2.95 puts the vtable pointer after
// the data of the class that introduces it: 0x6C here.
class StackCameraBase {
public:
    /* 0x00 */ char unk0[0x6C];
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();
    virtual void fn_v06();
    virtual void fn_v07();
    virtual void fn_v08();
    virtual void fn_v09();
    virtual void fn_v10();
    virtual void fn_v11();
    virtual void fn_v12();
    virtual void fn_v13();
    virtual void fn_v14();
    virtual void fn_v15();
    virtual void fn_v16();
    virtual void fn_v17();
    virtual void fn_v18();
    virtual void fn_v19();
    virtual void fn_v20();
    virtual void fn_v21();
    virtual void fn_v22();
    virtual void fn_v23();
    virtual void fn_v24();
    virtual void fn_v25();
    virtual int fn_vD0();  // nonzero if it can be the active camera
    virtual void fn_v27();
    virtual void fn_v28();
    virtual void fn_v29();
    virtual void fn_vF0(StackCameraBase* previous);  // it became the active camera

    /* 0x6C vtable */
};

class StackCamera : public StackCameraBase {
public:
    /* 0x70 */ char unk70[0x40];
    /* 0xB0 */ int mOnStack;
};

class CameraStack {
public:
    CameraStack();
    virtual ~CameraStack();
    virtual void push(StackCamera* camera);  // to the top (from where it was, if it was on the stack)
    virtual void remove(StackCamera* camera);
    StackCamera* top();
    int topIsUsable();
    int activateUsable();  // pushes the highest one that can be active, if the top one can't

    /* 0x00 */ std::vector<StackCamera*> activeCameras;  // real (assert)
    /* 0x10 vtable */
};

#endif
