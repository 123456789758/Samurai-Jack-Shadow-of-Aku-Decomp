#ifndef ELEM_MUD_EFFECTGRAPH_H
#define ELEM_MUD_EFFECTGRAPH_H
// An effect graph (elem/mud/effectGraph.cpp): a node graph instance that follows a parent object
// (or one of its bones) and drives its nodes' transforms. All names are placeholders (see
// CLAUDE.md).
#include <vector>
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/unk_801960B8_list.h"

struct Struct_80156C58 {
    Class_8011BA24* unk0;  // a node that follows a bone
    int unk4;              // the bone
};

class Class_80156C58 : public Class_8011127C {
public:
    Class_80156C58(Class_80192DE8* mgr, int priority);
    virtual ~Class_80156C58();
    virtual void fn_801916B8();
    virtual void* fn_80110CDC();

    int fn_80156F3C(void* res, const Class_80107BB0_Vec4* cells, Class_800FDA70* parent, void* scene,
                    const Mat* m);
    void fn_8015710C(const Class_80107BB0_Vec4& cells);
    void fn_801571D4();
    void fn_801574F0();
    Class_801960B8* fn_80157AA8();
    Class_80107BB0_Vec4 fn_80157AB0();
    float fn_80157AEC();
    void fn_80157AF4(float s);
    void fn_80157B88(int now);  // stops it
    void fn_80157BDC(Class_800FDA70* parent);
    void fn_80157C70(const Mat& m);
    Class_800FD1E0* fn_80157C94();
    void fn_80157C9C(const char* bone);
    void fn_80157CE4();

    Class_80107BB0_Vec4 unk58;    // cells
    char unk64[0x4];
    Class_801960B8_Ref<Class_800FDA70> unk68;  // the parent (in its list)
    Class_80110DEC* unk70;        // the effect control node
    Class_800FD1E0 unk74;         // transform
    int unkC0;                    // the parent's bone
    std::vector<Struct_80156C58> unkC4;
    char unkD4[0x4];  // the size is 0xD8 (new in the original)
};

#endif
