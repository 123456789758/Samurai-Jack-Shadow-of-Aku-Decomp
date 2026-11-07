#ifndef ELEM_MUD_CAMERASTACK_H
#define ELEM_MUD_CAMERASTACK_H
// The stack of active cameras (elem/mud/camerastack.cpp). All names are placeholders (see
// CLAUDE.md).
#include <vector>

// The camera class is only known through the stack's calls. GCC 2.95 puts the vtable pointer after
// the data of the class that introduces it: 0x6C here.
class Class_800F60D0_Base {
public:
    char unk0[0x6C];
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
    virtual int fn_vD0();  // nonzero: it can be the active camera
    virtual void fn_v27();
    virtual void fn_v28();
    virtual void fn_v29();
    virtual void fn_vF0(Class_800F60D0_Base* prev);  // it became the active camera
};

class Class_800F60D0_Camera : public Class_800F60D0_Base {
public:
    char unk70[0x40];
    int unkB0;  // on the stack
};

class Class_800F67EC {
public:
    Class_800F67EC();
    virtual ~Class_800F67EC();
    virtual void fn_800F60D0(Class_800F60D0_Camera* cam);  // push (moves it to the top)
    virtual void fn_800F62BC(Class_800F60D0_Camera* cam);  // remove
    Class_800F60D0_Camera* fn_800F681C();                  // top
    int fn_800F6838();
    int fn_800F63D8();

    std::vector<Class_800F60D0_Camera*> activeCameras;
};

#endif
